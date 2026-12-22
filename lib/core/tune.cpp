#include "tune.h"

Tuned tuneTolerance(const FrameView& f, int x, int y, int w, int h, const Signature& taught,
                    uint8_t* scratch, BlobFinder& finder) {
  Signature sigs[kSignatures];
  sigs[0] = taught;
  Tuned best = {taught.tolerance, -1};
  const uint8_t tries[] = {12, 8, 5, 2};
  for (uint8_t tolerance : tries) {
    sigs[0].tolerance = tolerance;
    buildTable(sigs, scratch);
    Block found[kMaxBlocks];
    const int count = finder.find(f, scratch, 40, found, kMaxBlocks);
    int elsewhere = 0;
    for (int i = 0; i < count; ++i) {
      const Block& b = found[i];
      const int left = b.x - b.width / 2, top = b.y - b.height / 2;
      const bool overlaps = left < x + w && left + b.width > x && top < y + h && top + b.height > y;
      if (!overlaps) ++elsewhere;
    }
    if (best.elsewhere < 0 || elsewhere < best.elsewhere) best = {tolerance, elsewhere};
    if (elsewhere == 0) break;
  }
  return best;
}
