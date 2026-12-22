#pragma once
#include <stdint.h>
#include "frame.h"

struct ColorAverage {
  float r = 0, g = 0, b = 0;  // 0-255
  int pixels = 0;             // how many were usable
};

// Average colour of a region, ignoring pixels too dark or too bright to trust.
ColorAverage averageColor(const FrameView& f, int x, int y, int w, int h);

// Camera colour gains; 0x40 means 1x.
struct ColorGains { uint8_t r = 0x40, g = 0x40, b = 0x40; };

// One correction step towards the wanted red/green and blue/green ratios.
// Repeat with fresh measurements; about 10 steps settles. The smallest gain
// stays at 1x or above, so overexposed white does not pick up a tint.
ColorGains nextGains(ColorGains now, const ColorAverage& seen, float wantRG, float wantBG);
