#pragma once
#include <stdint.h>

// A window onto an RGB565 big-endian image. It does not own the pixels.
struct FrameView {
  const uint8_t* data;
  int width;
  int height;
  int stride;  // bytes from one row to the next
};

inline uint16_t pixelAt(const FrameView& f, int x, int y) {
  const uint8_t* p = f.data + y * f.stride + x * 2;
  return (uint16_t)((p[0] << 8) | p[1]);
}
