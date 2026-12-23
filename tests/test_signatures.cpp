#include "check.h"
#include "image.h"
#include "../lib/core/signatures.h"
#include "../lib/core/tune.h"

static const Rgb kHues[6] = {{200, 40, 45}, {230, 120, 30}, {215, 195, 45}, {50, 160, 70}, {40, 80, 190}, {120, 60, 170}};

static double matchPercent(const Image& im, const std::vector<uint8_t>& t, int sig) {
  int n = 0; FrameView f = im.view();
  for (int y = 0; y < im.h; ++y) for (int x = 0; x < im.w; ++x) n += t[tableIndex(pixelAt(f, x, y))] == sig;
  return 100.0 * n / (im.w * im.h);
}
static Image patch(Rgb c, int noise = 8) { Image im(60, 60); im.rect(0, 0, 60, 60, c, noise); return im; }

TEST(teaches_each_of_six_hues) {
  std::srand(1);
  Signature sigs[7]; std::vector<uint8_t> t(kTableSize);
  for (int i = 0; i < 6; ++i) CHECK(teach(patch(kHues[i]).view(), 10, 10, 40, 40, 12, sigs[i]) == TeachResult::Ok);
  buildTable(sigs, t.data());
  for (int i = 0; i < 6; ++i) for (int s = 0; s < 6; ++s) {
    double p = matchPercent(patch(kHues[i]), t, s + 1);
    if (i == s) CHECK(p >= 90); else CHECK(p <= 2);
  }
}
TEST(half_brightness_still_matches) {
  std::srand(2);
  for (Rgb c : kHues) {
    Signature sigs[7]; std::vector<uint8_t> t(kTableSize);
    teach(patch(c, 6).view(), 5, 5, 50, 50, 12, sigs[0]); buildTable(sigs, t.data());
    CHECK(matchPercent(patch({c.r / 2, c.g / 2, c.b / 2}, 3), t, 1) >= 85);
  }
}
TEST(rejects_white_grey_black) {
  std::srand(3); Signature s;
  CHECK(teach(patch({220, 222, 215}).view(), 5, 5, 50, 50, 12, s) == TeachResult::NotColorful);
  CHECK(teach(patch({120, 118, 122}).view(), 5, 5, 50, 50, 12, s) == TeachResult::NotColorful);
  CHECK(teach(patch({174, 175, 163}).view(), 5, 5, 50, 50, 12, s) == TeachResult::NotColorful);  // cream wall
  CHECK(teach(patch({10, 9, 11}, 3).view(), 5, 5, 50, 50, 12, s) == TeachResult::TooDark);
  CHECK(teach(patch({255, 255, 255}, 0).view(), 5, 5, 50, 50, 12, s) == TeachResult::TooBright);
  CHECK(!s.used);
}
TEST(rejects_small_or_outside_box) {
  Signature s; Image im = patch(kHues[0]);
  CHECK(teach(im.view(), 5, 5, 7, 30, 12, s) == TeachResult::BoxTooSmall);
  CHECK(teach(im.view(), 55, 55, 40, 40, 12, s) == TeachResult::BoxTooSmall);  // only 5x5 is inside
  CHECK(teach(im.view(), -500, -500, 20, 20, 12, s) == TeachResult::BoxTooSmall);
  CHECK(teach(im.view(), -10, -10, 40, 40, 12, s) == TeachResult::Ok);
}
TEST(unused_signature_never_matches) {
  Signature sigs[7]; std::vector<uint8_t> t(kTableSize, 9); buildTable(sigs, t.data());
  int n = 0; for (uint8_t v : t) n += v != 0;
  CHECK_EQ(n, 0);
}
TEST(pale_color_does_not_swallow_grey) {
  std::srand(4);
  Signature sigs[7]; std::vector<uint8_t> t(kTableSize);
  CHECK(teach(patch({225, 165, 180}).view(), 5, 5, 50, 50, 40, sigs[0]) == TeachResult::Ok);  // widest tolerance
  buildTable(sigs, t.data());
  CHECK(matchPercent(patch({150, 150, 150}, 5), t, 1) <= 2);
}
TEST(rejects_noisy_dark_grey) {
  std::srand(6); Signature s;
  CHECK(teach(patch({52, 42, 42}, 14).view(), 5, 5, 50, 50, 12, s) == TeachResult::NotColorful);
  CHECK(teach(patch({60, 48, 50}, 16).view(), 5, 5, 50, 50, 12, s) == TeachResult::NotColorful);
}
TEST(dark_blue_ignores_near_black_noise) {
  // Levels from a real scene: a navy box beside a black screen.
  std::srand(7);
  Signature sigs[7]; std::vector<uint8_t> t(kTableSize);
  CHECK(teach(patch({22, 34, 110}, 10).view(), 5, 5, 50, 50, 12, sigs[0]) == TeachResult::Ok);
  buildTable(sigs, t.data());
  CHECK(matchPercent(patch({22, 34, 110}, 10), t, 1) >= 90);
  CHECK(matchPercent(patch({10, 11, 20}, 9), t, 1) <= 2);
}
static BlobFinder finder;
static Tuned tune(const Image& im, int x, int y, int w, int h) {
  Signature s; std::vector<uint8_t> t(kTableSize);
  CHECK(teach(im.view(), x, y, w, h, 12, s) == TeachResult::Ok);
  return tuneTolerance(im.view(), x, y, w, h, s, t.data(), finder);
}
TEST(tolerance_stays_wide_when_nothing_else_matches) {
  std::srand(8); Image im(316, 208, {140, 145, 138}); im.rect(100, 60, 60, 50, {200, 40, 45}, 8);
  Tuned r = tune(im, 110, 70, 40, 30); CHECK_EQ(r.tolerance, 12); CHECK_EQ(r.elsewhere, 0);
}
TEST(tolerance_narrows_to_avoid_a_similar_background) {
  std::srand(9); Image im(316, 208, {140, 145, 138});
  im.rect(100, 60, 60, 50, {215, 195, 45}, 4); im.rect(220, 120, 60, 50, {220, 182, 55}, 4);  // yellow, and a slightly deeper yellow
  Tuned r = tune(im, 110, 70, 40, 30); CHECK(r.tolerance < 12); CHECK_EQ(r.elsewhere, 0);
}
TEST(tolerance_narrows_when_the_object_melts_into_its_background) {
  std::srand(11); Image im(316, 208, {220, 182, 55}); im.rect(100, 60, 60, 50, {215, 195, 45}, 2);
  Tuned r = tune(im, 110, 70, 40, 30); CHECK(r.tolerance < 12); CHECK_EQ(r.elsewhere, 0); CHECK(!r.spreads);
}
TEST(warns_when_it_cannot_be_separated) {
  std::srand(12); Image im(316, 208, {200, 40, 45}); im.rect(0, 0, 316, 208, {200, 40, 45}, 6);
  CHECK(tune(im, 110, 70, 40, 30).spreads);
}
TEST(second_identical_object_is_reported_not_squeezed_out) {
  std::srand(10); Image im(316, 208, {140, 145, 138});
  im.rect(100, 60, 60, 50, {200, 40, 45}, 6); im.rect(220, 120, 60, 50, {200, 40, 45}, 6);
  Tuned r = tune(im, 110, 70, 40, 30); CHECK_EQ(r.tolerance, 12); CHECK_EQ(r.elsewhere, 1);
}
int main() { return runTests(); }
