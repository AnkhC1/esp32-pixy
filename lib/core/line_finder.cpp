#include "line_finder.h"
#include <math.h>

namespace {
constexpr int kContrast = 30;   // how much darker than the floor, 0-255
constexpr int kReach = 16;      // cells searched for floor on each side
constexpr int kMaxWidth = 20;   // cells
constexpr int kMaxStep = 4;     // sideways cells per row
constexpr int kMaxGap = 3;      // rows in a row that may be missing
constexpr int kMinRows = 12;
constexpr int kStartRows = 26;  // the near end must be in the lower half
constexpr int kSameLine = 10;   // cells the near end may move between pictures
constexpr int kForget = 5;      // pictures
}  // namespace

// Lists the centres of dark runs that have brighter floor on both sides. Needing
// both sides is what rejects the edges of shadows.
int LineFinder::spotsInRow(int y, Spot* out) const {
  const uint8_t* g = grid_[y];
  int count = 0, start = -1;
  for (int x = 0; x <= kLineWidth; ++x) {
    bool dark = false;
    if (x < kLineWidth) {
      int left = 0, right = 0;
      for (int i = x - 1; i >= 0 && i >= x - kReach; --i) if (g[i] > left) left = g[i];
      for (int i = x + 1; i < kLineWidth && i <= x + kReach; ++i) if (g[i] > right) right = g[i];
      const int floor = left < right ? left : right;
      dark = floor - g[x] >= kContrast && g[x] * 4 < floor * 3;
    }
    if (dark && start < 0) start = x;
    if (!dark && start >= 0) {
      const int width = x - start;
      if (width >= 2 && width <= kMaxWidth && count < kMaxSpots) out[count++] = {(int8_t)((start + x - 1) / 2)};
      start = -1;
    }
  }
  return count;
}

// Climbs from one spot. Fills `out` if it finds enough of a line.
bool LineFinder::trace(int y0, int spot, LineVector& out) {
  // Climb row by row to the spot nearest where the line is heading.
  float x = spots_[y0][spot].x, slope = 0;
  int rows = 1, top = y0;
  float sy = y0, sx = x, syy = (float)y0 * y0, sxy = y0 * x;
  for (int y = y0 - 1; y >= 0 && top - y <= kMaxGap + 1; --y) {
    const int step = top - y;
    int best = -1;
    float bestOff = 1e9f;
    for (int i = 0; i < counts_[y]; ++i) {
      const float sx1 = spots_[y][i].x;
      if (fabsf(sx1 - x) > kMaxStep * step) continue;
      const float off = fabsf(sx1 - (x + slope * step));
      if (off < bestOff) { bestOff = off; best = i; }
    }
    if (best < 0) continue;
    const float next = spots_[y][best].x;
    slope = slope * 0.7f + (next - x) / step * 0.3f;
    x = next;
    top = y;
    ++rows;
    sy += y; sx += x; syy += (float)y * y; sxy += y * x;
  }
  if (rows < kMinRows) return false;

  const float d = rows * syy - sy * sy;
  const float a = (rows * sxy - sy * sx) / d, b = (sx - a * sy) / rows;
  auto at = [&](int y) {
    const float v = roundf(a * y + b);
    return (uint8_t)(v < 0 ? 0 : v > kLineWidth - 1 ? kLineWidth - 1 : v);
  };
  if (lastX_ < 0) ++index_;
  lastX_ = at(y0);
  lastY_ = y0;
  lastSlope_ = a;
  lostFor_ = 0;
  out = {(uint8_t)lastX_, (uint8_t)y0, at(top), (uint8_t)top, index_, 0};
  return true;
}

bool LineFinder::find(const FrameView& f, bool whiteLine, LineVector& out) {
  if (f.width < kColorWidth || f.height < kColorHeight) return false;
  for (int gy = 0; gy < kLineHeight; ++gy) {
    uint16_t sums[kLineWidth] = {};
    for (int y = gy * 4; y < gy * 4 + 4; ++y) {
      const uint8_t* p = f.data + y * f.stride;
      for (int x = 0; x < kLineWidth * 4; ++x, p += 2) {
        const int c = (p[0] << 8) | p[1];
        // Brightness, 0-255, weighted towards green.
        sums[x >> 2] += (((c >> 11) & 31) * 16 + ((c >> 5) & 63) * 20 + (c & 31) * 8) >> 3;
      }
    }
    for (int x = 0; x < kLineWidth; ++x) {
      const int v = sums[x] / 16;
      const int b = v > 255 ? 255 : v;
      grid_[gy][x] = whiteLine ? 255 - b : b;
    }
    counts_[gy] = spotsInRow(gy, spots_[gy]);
  }

  // Try each possible near end, lowest row first, then closest to where the line
  // should be. While following a line, ignore spots that are not on it.
  for (int y0 = kLineHeight - 1; y0 >= kLineHeight - kStartRows; --y0) {
    const float hope = lastX_ >= 0 ? lastX_ + lastSlope_ * (y0 - lastY_) : kLineWidth / 2;
    uint32_t tried = 0;
    for (int n = 0; n < counts_[y0]; ++n) {
      int pick = -1;
      for (int i = 0; i < counts_[y0]; ++i) {
        if (tried & (1u << i)) continue;
        if (pick < 0 || fabsf(spots_[y0][i].x - hope) < fabsf(spots_[y0][pick].x - hope)) pick = i;
      }
      tried |= 1u << pick;
      if (lastX_ >= 0 && fabsf(spots_[y0][pick].x - hope) > kSameLine) break;
      if (trace(y0, pick, out)) return true;
    }
  }
  if (lastX_ >= 0 && ++lostFor_ >= kForget) lastX_ = -1;
  return false;
}
