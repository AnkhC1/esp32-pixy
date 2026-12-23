#include "tune.h"

Tuned tuneTolerance(const FrameView& f, int x, int y, int w, int h, const Signature& taught,
                    uint8_t* scratch, BlobFinder& finder) {
  const uint8_t tries[] = {12, 8, 5, 2};
  constexpr int kTries = sizeof tries;
  int elsewhere[kTries] = {}, area[kTries] = {};
  Signature sigs[kSignatures];
  sigs[0] = taught;
  for (int t = 0; t < kTries; ++t) {
    sigs[0].tolerance = tries[t];
    buildTable(sigs, scratch);
    Block found[kMaxBlocks];
    const int count = finder.find(f, scratch, 40, found, kMaxBlocks);
    for (int i = 0; i < count; ++i) {
      const Block& b = found[i];
      const int left = b.x - b.width / 2, top = b.y - b.height / 2;
      const bool overlaps = left < x + w && left + b.width > x && top < y + h && top + b.height > y;
      if (!overlaps) ++elsewhere[t];
      else if (b.width * b.height > area[t]) area[t] = b.width * b.height;
    }
  }

  // The object has melted into its surroundings if its block fills much of the
  // picture, or shrinks sharply when the tolerance drops one step.
  const int frame = f.width * f.height;
  Tuned best = {taught.tolerance, -1, false};
  int bestScore = 0;
  for (int t = 0; t < kTries; ++t) {
    const bool fills = area[t] > frame / 2 && w * h < frame / 4;
    const bool bursts = t + 1 < kTries && area[t + 1] > 0 && area[t] > 4 * area[t + 1];
    const bool spreads = fills || bursts;
    const int score = elsewhere[t] + (spreads ? 100 : 0);
    if (best.elsewhere < 0 || score < bestScore) {
      best = {tries[t], elsewhere[t], spreads};
      bestScore = score;
    }
  }
  return best;
}
