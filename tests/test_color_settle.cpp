#include "check.h"
#include "../lib/core/color_settle.h"
#include <cmath>
#include <vector>

static ColorAverage sample(float r, float g, float b) { ColorAverage a; a.r = r; a.g = g; a.b = b; a.pixels = 5000; return a; }
// Sample number at which it reports settled, or -1.
template <class F> static int settledAt(F colorAt, int limit = 200) {
  ColorSettle s;
  for (int i = 0; i < limit; ++i) if (s.add(colorAt(i))) return i;
  return -1;
}

TEST(steady_color_settles_quickly) {
  int n = settledAt([](int) { return sample(129, 134, 129); });
  CHECK(n >= 0 && n <= 15);
}
TEST(small_noise_still_settles) {
  int n = settledAt([](int i) { return sample(129 + (i % 2) * .5f, 134, 129 - (i % 3) * .3f); });
  CHECK(n >= 0 && n <= 20);
}
TEST(waits_for_purple_to_clear) {
  // Drifts from the purple seen on a real board to its corrected colour.
  auto color = [](int i) { float k = std::exp(-i / 12.f); return sample(129 + 6 * k, 134 - 23 * k, 129 + 30 * k); };
  int n = settledAt(color);
  CHECK(n > 0);
  ColorAverage c = color(n);
  CHECK(std::fabs(c.b / c.g - 129 / 134.f) < .03f);
}
TEST(slow_drift_is_not_settled) {
  // One brightness step every two samples: neighbours look the same.
  CHECK_EQ(settledAt([](int i) { return sample(130, 130, 200 - (i / 2)); }, 100), -1);
}
TEST(unusable_images_do_not_count) {
  CHECK_EQ(settledAt([](int) { return ColorAverage(); }), -1);
}
TEST(average_skips_dark_and_clipped_pixels) {
  std::vector<uint8_t> px;
  auto add = [&](int r, int g, int b) { uint16_t p = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; px.push_back(p >> 8); px.push_back(p & 255); };
  add(128, 64, 160); add(255, 255, 255); add(0, 0, 0); add(128, 64, 160);
  ColorAverage c = averageColor({px.data(), 4, 1, 8}, 0, 0, 4, 1);
  CHECK_EQ(c.pixels, 2); CHECK(std::fabs(c.r - 128) < 9); CHECK(std::fabs(c.g - 64) < 5); CHECK(std::fabs(c.b - 160) < 9);
}
int main() { return runTests(); }
