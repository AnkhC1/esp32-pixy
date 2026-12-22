#pragma once
#include <stdint.h>
#include "frame.h"
#include "results.h"

// Finds areas of taught colours, largest first. Pieces of the same colour within
// a few pixels of each other count as one. Needs a fixed amount
// of memory however noisy the image is, because finished blobs are recycled.
class BlobFinder {
 public:
  // `table` comes from buildTable. Returns the number of blocks written.
  int find(const FrameView& f, const uint8_t* table, int minArea, Block* out, int max);

 private:
  static constexpr int kMaxRuns = kColorWidth;
  static constexpr int kMaxAreas = 2 * kColorWidth + 2;
  struct Run { int16_t x0, x1, area; uint8_t sig; };
  struct Area { int32_t pixels; int16_t parent, x0, x1, y0, y1, lastRow; uint8_t sig; };
  struct Found { int32_t pixels; int16_t x0, x1, y0, y1; uint8_t sig; };

  int root(int i) const { while (areas_[i].parent != i) i = areas_[i].parent; return i; }
  void keep(const Area& a, int minArea);
  void joinNearby();

  Run runs_[2][kMaxRuns];
  Area areas_[kMaxAreas];
  int16_t free_[kMaxAreas], merged_[kMaxAreas];
  static constexpr int kMaxFound = 3 * kMaxBlocks;  // before pieces are joined
  Found found_[kMaxFound];
  int foundCount_ = 0;
};
