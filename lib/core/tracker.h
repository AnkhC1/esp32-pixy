#pragma once
#include "results.h"

// Gives each block an index that stays with it from frame to frame, and an age.
class Tracker {
 public:
  void update(Block* blocks, int count);
  void reset() { count_ = 0; }

 private:
  struct Seen { Block block; uint8_t missing; };
  Seen seen_[2 * kMaxBlocks];
  int count_ = 0;
  uint8_t next_ = 0;
};
