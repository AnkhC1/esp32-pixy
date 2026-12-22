#include "tracker.h"

void Tracker::update(Block* blocks, int count) {
  constexpr int kReach = 40;    // farthest a block may move between frames
  constexpr int kPatience = 3;  // frames a block may vanish and keep its index
  bool taken[2 * kMaxBlocks] = {};
  Seen now[2 * kMaxBlocks];
  int kept = 0;

  for (int i = 0; i < count && i < kMaxBlocks; ++i) {
    Block& b = blocks[i];
    int best = -1, bestDistance = kReach * kReach + 1;
    for (int j = 0; j < count_; ++j) {
      const Block& s = seen_[j].block;
      if (taken[j] || s.signature != b.signature) continue;
      const int dx = (int)s.x - b.x, dy = (int)s.y - b.y, d = dx * dx + dy * dy;
      if (d < bestDistance) { bestDistance = d; best = j; }
    }
    if (best >= 0) {
      taken[best] = true;
      b.index = seen_[best].block.index;
      b.age = seen_[best].block.age < 255 ? seen_[best].block.age + 1 : 255;
    } else {
      b.index = next_++;
      b.age = 0;
    }
    now[kept++] = {b, 0};
  }
  for (int j = 0; j < count_ && kept < 2 * kMaxBlocks; ++j)
    if (!taken[j] && seen_[j].missing < kPatience) now[kept++] = {seen_[j].block, (uint8_t)(seen_[j].missing + 1)};

  count_ = kept;
  for (int i = 0; i < kept; ++i) seen_[i] = now[i];
}
