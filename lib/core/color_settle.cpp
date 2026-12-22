#include "color_settle.h"
#include <math.h>

ColorAverage averageColor(const FrameView& f, int x0, int y0, int w, int h) {
  uint32_t r = 0, g = 0, b = 0;
  int n = 0;
  for (int y = y0; y < y0 + h; ++y) {
    for (int x = x0; x < x0 + w; ++x) {
      uint16_t p = pixelAt(f, x, y);
      int pr = (p >> 11) * 255 / 31, pg = ((p >> 5) & 63) * 255 / 63, pb = (p & 31) * 255 / 31;
      int high = pr > pg ? pr : pg;
      if (pb > high) high = pb;
      if (high > 245 || high < 24) continue;
      r += pr; g += pg; b += pb;
      ++n;
    }
  }
  ColorAverage a;
  if (n) { a.r = (float)r / n; a.g = (float)g / n; a.b = (float)b / n; a.pixels = n; }
  return a;
}

bool ColorSettle::add(const ColorAverage& a) {
  if (a.pixels < 1000 || a.r < 1 || a.g < 1 || a.b < 1) {
    count_ = steady_ = 0;
    return false;
  }
  const float rg = a.r / a.g, bg = a.b / a.g;
  const int slot = count_ % kSpan;
  const bool same = count_ >= kSpan && fabsf(rg - rg_[slot]) < 0.015f && fabsf(bg - bg_[slot]) < 0.015f;
  rg_[slot] = rg;
  bg_[slot] = bg;
  ++count_;
  steady_ = same ? steady_ + 1 : 0;
  return steady_ >= 4;
}
