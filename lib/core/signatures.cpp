#include "signatures.h"
#include <math.h>
#include <string.h>

namespace {
constexpr int kRange = 256;       // u and v lie between -256 and 256
constexpr float kMinChroma = 18;  // less than this is close to white, grey or black

struct Color { int u, v, brightness, high; };

Color colorAt(int index) {
  const int r = ((index >> 10) & 31) * 255 / 31, g = ((index >> 5) & 31) * 255 / 31, b = (index & 31) * 255 / 31;
  const int sum = r + g + b;
  int high = r > g ? r : g;
  if (b > high) high = b;
  if (!sum) return {0, 0, 0, 0};
  return {kRange * (r - g) / sum, kRange * (b - g) / sum, sum / 3, high};
}

float chroma(float u, float v) { return sqrtf(u * u + v * v); }

int percentile(const uint16_t* counts, int size, int total, int percent) {
  int seen = 0;
  const int want = total * percent / 100;
  for (int i = 0; i < size; ++i) {
    seen += counts[i];
    if (seen > want) return i;
  }
  return size - 1;
}
}  // namespace

TeachResult teach(const FrameView& f, int x, int y, int w, int h, uint8_t tolerance, Signature& out) {
  int x1 = x + w, y1 = y + h;
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x1 > f.width) x1 = f.width;
  if (y1 > f.height) y1 = f.height;
  if (x1 - x < 8 || y1 - y < 8) return TeachResult::BoxTooSmall;

  uint16_t us[2 * kRange + 1] = {}, vs[2 * kRange + 1] = {}, light[256] = {};
  int total = 0, dark = 0, bright = 0, good = 0;
  // Skip pixels in a big box so the counts fit in 16 bits.
  const int step = (x1 - x) * (y1 - y) > 20000 ? 2 : 1;
  for (int py = y; py < y1; py += step) {
    for (int px = x; px < x1; px += step) {
      const Color c = colorAt(tableIndex(pixelAt(f, px, py)));
      ++total;
      if (c.brightness < 25) { ++dark; continue; }
      if (c.high >= 250 && c.brightness > 215) { ++bright; continue; }  // washed out
      ++us[c.u + kRange];
      ++vs[c.v + kRange];
      ++light[c.brightness];
      ++good;
    }
  }
  if (good < total / 4) return dark >= bright ? TeachResult::TooDark : TeachResult::TooBright;

  const int size = 2 * kRange + 1;
  const float u = percentile(us, size, good, 50) - kRange, v = percentile(vs, size, good, 50) - kRange;
  if (chroma(u, v) < kMinChroma) return TeachResult::NotColorful;

  const int u0 = percentile(us, size, good, 10) - kRange, u1 = percentile(us, size, good, 90) - kRange;
  const int v0 = percentile(vs, size, good, 10) - kRange, v1 = percentile(vs, size, good, 90) - kRange;
  // If the box's own spread includes pure grey, it is noise on something grey.
  if (u0 <= 0 && u1 >= 0 && v0 <= 0 && v1 >= 0) return TeachResult::NotColorful;

  out.uMin = u0;
  out.uMax = u1;
  out.vMin = v0;
  out.vMax = v1;
  out.tolerance = tolerance;
  const int low = percentile(light, 256, good, 10) * 42 / 100;  // still match in shadow
  out.minBrightness = low < 24 ? 24 : low;
  out.used = true;
  return TeachResult::Ok;
}

void buildTable(const Signature (&sigs)[kSignatures], uint8_t* table) {
  memset(table, 0, kTableSize);
  for (int i = 0; i < kTableSize; ++i) {
    const Color c = colorAt(i);
    const float strength = chroma(c.u, c.v);
    // Colours are stored in steps of 8, which shifts dark ones the most.
    const float slack = fminf(10.0f, 400.0f / (c.brightness + 1));
    float nearest = 1e9f;
    for (int s = 0; s < kSignatures; ++s) {
      const Signature& g = sigs[s];
      if (!g.used || c.brightness < g.minBrightness) continue;
      const float room = slack + g.tolerance;
      if (c.u < g.uMin - room || c.u > g.uMax + room || c.v < g.vMin - room || c.v > g.vMax + room) continue;
      const float cu = (g.uMin + g.uMax) / 2.0f, cv = (g.vMin + g.vMax) / 2.0f;
      if (strength < chroma(cu, cv) * 0.65f) continue;  // keeps wide tolerances from reaching grey
      const float distance = chroma(c.u - cu, c.v - cv);
      if (distance < nearest) {
        nearest = distance;
        table[i] = s + 1;
      }
    }
  }
}
