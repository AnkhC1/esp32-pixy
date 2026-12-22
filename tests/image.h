#pragma once
#include "../lib/core/frame.h"
#include <cstdint>
#include <cstdlib>
#include <vector>

struct Rgb { int r, g, b; };

// A test picture in the camera's format.
struct Image {
  int w, h;
  std::vector<uint8_t> px;
  Image(int w, int h, Rgb c = {0, 0, 0}) : w(w), h(h), px(w * h * 2) { rect(0, 0, w, h, c); }
  static int clamp(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
  void set(int x, int y, Rgb c) {
    if (x < 0 || y < 0 || x >= w || y >= h) return;
    uint16_t p = (clamp(c.r) >> 3) << 11 | (clamp(c.g) >> 2) << 5 | clamp(c.b) >> 3;
    px[(y * w + x) * 2] = p >> 8; px[(y * w + x) * 2 + 1] = p & 255;
  }
  void rect(int x0, int y0, int rw, int rh, Rgb c, int noise = 0) {
    auto n = [&] { return noise ? std::rand() % (2 * noise + 1) - noise : 0; };
    for (int y = y0; y < y0 + rh; ++y) for (int x = x0; x < x0 + rw; ++x) set(x, y, {c.r + n(), c.g + n(), c.b + n()});
  }
  FrameView view() const { return {px.data(), w, h, w * 2}; }
};
