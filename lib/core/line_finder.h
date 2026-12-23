#pragma once
#include <stdint.h>
#include "frame.h"
#include "results.h"

// Follows one line from the bottom of the picture upwards. Once it has a line it
// keeps to it, and takes a different one only after losing it for 5 pictures.
class LineFinder {
 public:
  // Returns true and fills `out` if it is confident there is a line.
  bool find(const FrameView& f, bool whiteLine, LineVector& out);
  void reset() { lastX_ = -1; }

 private:
  struct Spot { int8_t x; };
  static constexpr int kMaxSpots = 26;  // widest useful packing of 3-cell steps
  int spotsInRow(int y, Spot* out) const;
  bool trace(int y0, int spot, LineVector& out);

  uint8_t grid_[kLineHeight][kLineWidth];
  Spot spots_[kLineHeight][kMaxSpots];
  int8_t counts_[kLineHeight];
  int lastX_ = -1;     // near end in the last picture with a line, or -1
  int lastY_ = 0;
  float lastSlope_ = 0;  // sideways cells per row
  int lostFor_ = 0;
  uint8_t index_ = 0;
};
