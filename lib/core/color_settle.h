#pragma once
#include <stdint.h>
#include "frame.h"

struct ColorAverage {
  float r = 0, g = 0, b = 0;  // 0-255
  int pixels = 0;             // how many were usable
};

// Average colour of a region, ignoring pixels too dark or too bright to trust.
ColorAverage averageColor(const FrameView& f, int x, int y, int w, int h);

// Decides when automatic white balance has finished adjusting. Feed it regular
// samples. It compares each with one from kSpan samples ago, not the previous
// one, so a slow drift is not mistaken for being finished.
class ColorSettle {
 public:
  static constexpr int kSpan = 6;
  bool add(const ColorAverage& a);  // true once settled

 private:
  float rg_[kSpan] = {}, bg_[kSpan] = {};
  int count_ = 0, steady_ = 0;
};
