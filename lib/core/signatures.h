#pragma once
#include <stdint.h>
#include "frame.h"

constexpr int kSignatures = 7;
constexpr int kTableSize = 32768;  // one entry per RGB555 colour

// A taught colour, as a range of colour balance that ignores brightness:
// u = 256 (r - g) / (r + g + b),  v = 256 (b - g) / (r + g + b)
struct Signature {
  int16_t uMin = 0, uMax = 0, vMin = 0, vMax = 0;  // as seen in the taught box
  uint8_t tolerance = 12;                          // widens the range on every side
  uint8_t minBrightness = 0;
  bool used = false;
};

enum class TeachResult : uint8_t { Ok, NotColorful, TooDark, TooBright, BoxTooSmall };

// Learns the colour inside a box. `out` changes only if the result is Ok.
TeachResult teach(const FrameView& f, int x, int y, int w, int h, uint8_t tolerance, Signature& out);

// Fills in, for every RGB555 colour, which signature it matches: 0 for none, or 1-7.
void buildTable(const Signature (&sigs)[kSignatures], uint8_t* table);

inline int tableIndex(uint16_t rgb565) { return ((rgb565 >> 1) & 0x7FE0) | (rgb565 & 0x1F); }
