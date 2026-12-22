#include "white_balance.h"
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

ColorGains nextGains(ColorGains now, const ColorAverage& seen, float wantRG, float wantBG) {
  if (!seen.pixels || seen.r < 1 || seen.g < 1 || seen.b < 1) return now;
  // Brightness rises more slowly than gain, so push harder than the plain ratio.
  const float push = 1.6f;
  float r = now.r * powf(wantRG * seen.g / seen.r, push);
  float g = now.g;
  float b = now.b * powf(wantBG * seen.g / seen.b, push);
  float low = fminf(r, fminf(g, b));
  auto fit = [low](float v) { return (uint8_t)fminf(255.0f, roundf(v * 64.0f / low)); };
  return {fit(r), fit(g), fit(b)};
}
