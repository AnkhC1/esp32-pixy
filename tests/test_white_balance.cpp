#include "check.h"
#include "../lib/core/white_balance.h"
#include <cmath>
#include <vector>

// A pretend camera: linear light times gain, then the usual brightness curve.
static ColorAverage camera(float r, float g, float b, ColorGains k) {
  auto out = [](float light, uint8_t gain) { return 255 * std::pow(std::fmin(1.f, light * gain / 64), 1 / 2.2f); };
  return {out(r, k.r), out(g, k.g), out(b, k.b), 1000};
}
static ColorGains settle(float r, float g, float b, float rg, float bg) {
  ColorGains k;
  for (int i = 0; i < 12; ++i) k = nextGains(k, camera(r, g, b, k), rg, bg);
  return k;
}
static bool near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

TEST(removes_a_purple_cast) {
  // Light levels that give R 180, G 147, B 203, as measured on a real board.
  ColorGains k = settle(.465f, .298f, .605f, 1, 1);
  ColorAverage c = camera(.465f, .298f, .605f, k);
  CHECK(near(c.r / c.g, 1, .04f)); CHECK(near(c.b / c.g, 1, .04f));
}
TEST(can_aim_for_a_warm_scene) {
  ColorGains k = settle(.2f, .12f, .25f, 1.15f, .8f);
  ColorAverage c = camera(.2f, .12f, .25f, k);
  CHECK(near(c.r / c.g, 1.15f, .04f)); CHECK(near(c.b / c.g, .8f, .04f));
}
TEST(smallest_gain_is_one) {
  ColorGains k = settle(.465f, .298f, .605f, 1, 1);
  CHECK_EQ(std::fmin(k.r, std::fmin(k.g, k.b)), 0x40);
}
TEST(extreme_or_missing_color_stays_in_range) {
  ColorGains k = settle(.5f, .001f, .5f, 1, 1);
  CHECK(k.r >= 0x40 && k.g >= 0x40 && k.b >= 0x40);
  ColorGains same = nextGains({70, 80, 90}, {0, 0, 0, 0}, 1, 1);
  CHECK(same.r == 70 && same.g == 80 && same.b == 90);
}
TEST(average_skips_dark_and_clipped_pixels) {
  std::vector<uint8_t> px;
  auto add = [&](int r, int g, int b) { uint16_t p = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; px.push_back(p >> 8); px.push_back(p & 255); };
  add(128, 64, 160); add(255, 255, 255); add(0, 0, 0); add(128, 64, 160);
  ColorAverage c = averageColor({px.data(), 4, 1, 8}, 0, 0, 4, 1);
  CHECK_EQ(c.pixels, 2); CHECK(near(c.r, 128, 8)); CHECK(near(c.g, 64, 4)); CHECK(near(c.b, 160, 8));
}
int main() { return runTests(); }
