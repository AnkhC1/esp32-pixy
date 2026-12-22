#include "check.h"
#include "image.h"
#include "../lib/core/blobs.h"
#include "../lib/core/signatures.h"
#include "../lib/core/tracker.h"

static const Rgb kRed{248, 0, 0}, kBlue{0, 0, 248};
static std::vector<uint8_t> table() {
  std::vector<uint8_t> t(kTableSize, 0); t[tableIndex(31 << 11)] = 1; t[tableIndex(31)] = 2; return t;
}
static BlobFinder finder;
struct Out { Block b[18]; int n; };
static Out find(const Image& im, int minArea = 40, int max = 18) { Out o; auto t = table(); o.n = finder.find(im.view(), t.data(), minArea, o.b, max); return o; }

TEST(one_rectangle_exact) {
  Image im(316, 208); im.rect(100, 50, 40, 20, kRed); Out o = find(im);
  CHECK_EQ(o.n, 1); CHECK_EQ(o.b[0].signature, 1);
  CHECK_EQ(o.b[0].x, 120); CHECK_EQ(o.b[0].y, 60); CHECK_EQ(o.b[0].width, 40); CHECK_EQ(o.b[0].height, 20);
}
TEST(joined_shapes_are_one_blob) {
  Image u(316, 208); u.rect(50, 50, 10, 60, kRed); u.rect(100, 50, 10, 60, kRed); u.rect(50, 100, 60, 10, kRed);
  Out o = find(u); CHECK_EQ(o.n, 1); CHECK_EQ(o.b[0].width, 60); CHECK_EQ(o.b[0].height, 60);
  Image w(316, 208); for (int i = 0; i < 5; ++i) w.rect(20 + i * 20, 30 + (i % 2) * 5, 6, 50, kRed); w.rect(20, 80, 86, 6, kRed);
  o = find(w); CHECK_EQ(o.n, 1); CHECK_EQ(o.b[0].width, 86);
}
TEST(nearby_pieces_join) {
  Image im(316, 208); im.rect(50, 50, 30, 20, kRed); im.rect(50, 73, 30, 20, kRed); im.rect(83, 60, 20, 20, kRed);  // 3 px gaps
  Out o = find(im); CHECK_EQ(o.n, 1); CHECK_EQ(o.b[0].width, 53); CHECK_EQ(o.b[0].height, 43); CHECK_EQ(o.b[0].x, 76);
  Image far(316, 208); far.rect(50, 50, 30, 20, kRed); far.rect(90, 50, 30, 20, kRed); CHECK_EQ(find(far).n, 2);  // 10 px apart
  Image mix(316, 208); mix.rect(50, 50, 30, 20, kRed); mix.rect(82, 50, 30, 20, kBlue); CHECK_EQ(find(mix).n, 2);
}
TEST(joined_pieces_are_ranked_by_total) {
  Image im(316, 208); im.rect(10, 10, 30, 30, kRed); im.rect(200, 50, 25, 25, kRed); im.rect(200, 78, 25, 25, kRed);
  Out o = find(im); CHECK_EQ(o.n, 2); CHECK_EQ(o.b[0].height, 53);
}
TEST(touching_different_colors_are_two) {
  Image im(316, 208); im.rect(50, 50, 30, 30, kRed); im.rect(80, 50, 20, 30, kBlue); Out o = find(im);
  CHECK_EQ(o.n, 2); CHECK_EQ(o.b[0].signature, 1); CHECK_EQ(o.b[1].signature, 2); CHECK_EQ(o.b[1].width, 20);
}
TEST(largest_first_and_limited) {
  Image im(316, 208); for (int i = 0; i < 25; ++i) im.rect(5 + (i % 10) * 30, 5 + (i / 10) * 40, 8 + i % 13, 10, kRed);
  Out o = find(im); CHECK_EQ(o.n, 18);
  for (int i = 1; i < o.n; ++i) CHECK(o.b[i - 1].width >= o.b[i].width);
  CHECK_EQ(find(im, 40, 3).n, 3);
}
TEST(specks_removed_empty_and_full) {
  Image im(316, 208); im.rect(10, 10, 5, 5, kRed); CHECK_EQ(find(im).n, 0);
  CHECK_EQ(find(Image(316, 208)).n, 0);
  Out o = find(Image(316, 208, kRed)); CHECK_EQ(o.n, 1); CHECK_EQ(o.b[0].width, 316); CHECK_EQ(o.b[0].height, 208);
}
TEST(noise_does_not_hide_an_object) {
  std::srand(5);
  Image im(316, 208);
  for (int y = 0; y < 208; ++y) for (int x = 0; x < 316; ++x) { int k = std::rand() % 12; if (k < 1) im.set(x, y, kBlue); }
  im.rect(200, 180, 30, 20, kRed);  // near the bottom, after thousands of specks
  Out o = find(im); bool hit = false;
  for (int i = 0; i < o.n; ++i) hit |= o.b[i].signature == 1 && o.b[i].x == 215 && o.b[i].y == 190;
  CHECK(hit);
}
TEST(random_images_stay_in_bounds) {
  for (int seed = 0; seed < 60; ++seed) {
    std::srand(seed); Image im(316, 208); int d = 1 + seed % 6;
    for (int y = 0; y < 208; ++y) for (int x = 0; x < 316; ++x) { int k = std::rand() % (d + 2); if (k == 0) im.set(x, y, kRed); if (k == 1) im.set(x, y, kBlue); }
    Out o = find(im, 1); CHECK(o.n >= 0 && o.n <= 18);
    for (int i = 0; i < o.n; ++i) CHECK(o.b[i].width >= 1 && o.b[i].width <= 316 && o.b[i].x < 316 && o.b[i].y < 208);
  }
  Image c(316, 208); for (int y = 0; y < 208; ++y) for (int x = 0; x < 316; ++x) c.set(x, y, (x + y) % 2 ? kRed : kBlue);
  CHECK(find(c, 1).n >= 0);
}
static Block at(int x, int y, int sig = 1) { Block b = {}; b.signature = sig; b.x = x; b.y = y; b.width = b.height = 20; return b; }
TEST(moving_blob_keeps_index_and_ages) {
  Tracker t; int index = -1;
  for (int i = 0; i < 300 / 5; ++i) { Block b = at(10 + i * 5, 50); t.update(&b, 1); if (i) CHECK_EQ(b.index, index); index = b.index; CHECK_EQ(b.age, i); }
  for (int i = 0; i < 300; ++i) { Block b = at(305, 50); t.update(&b, 1); if (i == 299) CHECK_EQ(b.age, 255); }
}
TEST(new_blob_gets_new_index_and_flicker_is_forgiven) {
  Tracker t; Block a[2] = {at(50, 50), at(200, 50)}; t.update(a, 2);
  CHECK(a[0].index != a[1].index);
  Block one = at(200, 50); t.update(&one, 1); t.update(&one, 1);
  Block back[3] = {at(52, 50), at(200, 50), at(60, 150)}; int old = a[0].index; t.update(back, 3);
  CHECK_EQ(back[0].index, old); CHECK(back[2].index != old && back[2].index != back[1].index);
  Block other = at(200, 50, 2); t.update(&other, 1); CHECK(other.index != one.index);
}
int main() { return runTests(); }
