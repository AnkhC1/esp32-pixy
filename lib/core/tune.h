#pragma once
#include "blobs.h"
#include "signatures.h"

struct Tuned {
  uint8_t tolerance;
  int elsewhere;  // matching areas away from the taught box
  bool spreads;   // the object could not be separated from what is around it
};

// Picks the widest tolerance that matches nothing else in the picture. If
// something always matches, picks the one with the fewest other matches.
// `scratch` needs kTableSize bytes.
Tuned tuneTolerance(const FrameView& f, int x, int y, int w, int h, const Signature& taught,
                    uint8_t* scratch, BlobFinder& finder);
