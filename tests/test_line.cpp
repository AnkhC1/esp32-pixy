#include "check.h"
#include "image.h"
#include "../lib/core/line_finder.h"
#include <cmath>
#include <functional>

static const Rgb kFloor{190, 185, 175}, kTape{35, 35, 38};
// Draws a line whose centre at each row y is x(y), all in picture pixels.
static Image drawn(std::function<double(int)> x, int width = 20, Rgb floor = kFloor, Rgb tape = kTape, int noise = 10) {
  Image im(316, 208, floor); im.rect(0, 0, 316, 208, floor, noise);
  for (int y = 0; y < 208; ++y) im.rect((int)x(y) - width / 2, y, width, 1, tape, noise);
  return im;
}
static bool near(int a, double b, double t) { return std::fabs(a - b) <= t; }
struct Got { bool ok; LineVector v; };
static Got look(const Image& im, bool white = false) { LineFinder f; Got g{}; g.ok = f.find(im.view(), white, g.v); return g; }

TEST(vertical_line) {
  Got g = look(drawn([](int) { return 160; })); CHECK(g.ok);
  CHECK(near(g.v.x0, 39.5, 1)); CHECK(near(g.v.x1, 39.5, 1)); CHECK(g.v.y0 >= 48 && g.v.y1 <= 3);
}
TEST(slanted_line) {
  Got g = look(drawn([](int y) { return 250 - (208 - y) * .7; })); CHECK(g.ok);
  CHECK(near(g.v.x0, 62, 2)); CHECK(near(g.v.x1, 26, 2)); CHECK(g.v.y0 > g.v.y1);
}
TEST(gentle_curve_points_the_right_way) {
  Got r = look(drawn([](int y) { double t = (208 - y) / 208.; return 150 + 90 * t * t; })); CHECK(r.ok); CHECK(r.v.x1 > r.v.x0 + 8);
  Got l = look(drawn([](int y) { double t = (208 - y) / 208.; return 150 - 90 * t * t; })); CHECK(l.ok); CHECK(l.v.x1 + 8 < l.v.x0);
}
TEST(thin_and_wide_tape) {
  for (int w : {10, 20, 40, 56}) { Got g = look(drawn([](int) { return 160; }, w)); CHECK(g.ok); CHECK(near(g.v.x0, 39.5, 1.5)); }
}
TEST(white_line_needs_flag) {
  Image im = drawn([](int) { return 120; }, 20, {50, 48, 45}, {230, 230, 225});
  CHECK(!look(im).ok); Got g = look(im, true); CHECK(g.ok); CHECK(near(g.v.x0, 29.5, 1));
  CHECK(!look(drawn([](int) { return 120; }), true).ok);
}
TEST(survives_brightness_gradient) {
  Image im(316, 208);
  for (int y = 0; y < 208; ++y) for (int x = 0; x < 316; ++x) {
    double k = 1 - .5 * x / 316; bool t = std::abs(x - 210) < 10; int b = (t ? 40 : 200) * k; im.set(x, y, {b, b, b}); }
  Got g = look(im); CHECK(g.ok); CHECK(near(g.v.x0, 52, 1.5));
}
TEST(ignores_a_gap_and_a_speck) {
  Image im = drawn([](int) { return 160; }); im.rect(120, 90, 80, 10, kFloor, 10); im.rect(60, 190, 16, 12, kTape, 5);
  Got g = look(im); CHECK(g.ok); CHECK(near(g.v.x0, 39.5, 1)); CHECK(g.v.y1 <= 3);
}
TEST(nothing_there) {
  for (int seed = 0; seed < 100; ++seed) { std::srand(seed); Image im(316, 208, kFloor); im.rect(0, 0, 316, 208, kFloor, 60); CHECK(!look(im).ok); CHECK(!look(im, true).ok); }
  CHECK(!look(Image(316, 208, kFloor)).ok); CHECK(!look(Image(316, 208)).ok);
}
TEST(shadow_edge_is_not_a_line) {
  Image a(316, 208, kFloor); a.rect(150, 0, 166, 208, {80, 78, 74}, 8); CHECK(!look(a).ok); CHECK(!look(a, true).ok);
  Image b(316, 208, kFloor); b.rect(0, 100, 316, 108, {80, 78, 74}, 8); CHECK(!look(b).ok);
}
TEST(short_mark_is_not_a_line) { Image im(316, 208, kFloor); im.rect(150, 160, 20, 40, kTape, 8); CHECK(!look(im).ok); }
TEST(keeps_following_the_first_of_two) {
  LineFinder f; LineVector v; int index = -1;
  for (int i = 0; i < 25; ++i) {  // the followed line drifts left while another nears the centre
    Image im = drawn([&](int) { return 150 - i * 4; }); im.rect(240 - i * 3, 0, 20, 208, kTape, 8);
    CHECK(f.find(im.view(), false, v)); CHECK(near(v.x0, (150 - i * 4) / 4. - .5, 1.5));
    if (i) CHECK_EQ(v.index, index);
    index = v.index;
  }
}
TEST(glare_at_the_bottom_does_not_switch_lines) {
  auto both = [](bool glare) {
    Image im = drawn([](int y) { return 156 + (208 - y) * .3; }); im.rect(270, 0, 20, 208, kTape, 8);
    if (glare) im.rect(130, 192, 60, 16, kFloor, 8);
    return im;
  };
  LineFinder f; LineVector v; CHECK(f.find(both(false).view(), false, v)); CHECK(near(v.x0, 38.5, 1.5)); int index = v.index;
  CHECK(f.find(both(true).view(), false, v)); CHECK(near(v.x0, 40, 2)); CHECK_EQ(v.index, index);
}
TEST(waits_before_taking_a_different_line) {
  LineFinder f; LineVector v; CHECK(f.find(drawn([](int) { return 80; }).view(), false, v)); int index = v.index;
  Image other = drawn([](int) { return 250; }); int misses = 0;
  while (misses < 20 && !f.find(other.view(), false, v)) ++misses;
  CHECK(misses >= 3 && misses <= 6); CHECK(v.index != index); CHECK(near(v.x0, 62, 1));
}
TEST(finds_a_new_line_after_losing_one) {
  LineFinder f; LineVector v; CHECK(f.find(drawn([](int) { return 60; }).view(), false, v)); int old = v.index;
  Image none(316, 208, kFloor); for (int i = 0; i < 10; ++i) CHECK(!f.find(none.view(), false, v));
  CHECK(f.find(drawn([](int) { return 250; }).view(), false, v)); CHECK(v.index != old);
}
int main() { return runTests(); }
