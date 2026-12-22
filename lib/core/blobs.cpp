#include "blobs.h"
#include "signatures.h"

void BlobFinder::keep(const Area& a, int minArea) {
  if (a.pixels < minArea) return;
  int at = foundCount_;
  while (at > 0 && found_[at - 1].pixels < a.pixels) --at;
  if (at >= kMaxFound) return;
  if (foundCount_ < kMaxFound) ++foundCount_;
  for (int i = foundCount_ - 1; i > at; --i) found_[i] = found_[i - 1];
  found_[at] = {a.pixels, a.x0, a.x1, a.y0, a.y1, a.sig};
}

// Shadows, stripes and highlights split one object into pieces.
void BlobFinder::joinNearby() {
  constexpr int kGap = 4;  // pixels between boxes
  for (int i = 0; i < foundCount_; ++i) {
    for (int j = i + 1; j < foundCount_; ++j) {
      Found& a = found_[i];
      const Found& b = found_[j];
      if (a.sig != b.sig || b.x0 > a.x1 + kGap || a.x0 > b.x1 + kGap || b.y0 > a.y1 + kGap || a.y0 > b.y1 + kGap) continue;
      a.pixels += b.pixels;
      if (b.x0 < a.x0) a.x0 = b.x0;
      if (b.x1 > a.x1) a.x1 = b.x1;
      if (b.y0 < a.y0) a.y0 = b.y0;
      if (b.y1 > a.y1) a.y1 = b.y1;
      found_[j] = found_[--foundCount_];
      i = -1;  // the box grew, so start again
      break;
    }
  }
  for (int i = 1; i < foundCount_; ++i) {
    const Found f = found_[i];
    int at = i;
    for (; at > 0 && found_[at - 1].pixels < f.pixels; --at) found_[at] = found_[at - 1];
    found_[at] = f;
  }
}

int BlobFinder::find(const FrameView& f, const uint8_t* table, int minArea, Block* out, int max) {
  if (max > kMaxBlocks) max = kMaxBlocks;
  if (max < 1) return 0;
  const int width = f.width < kMaxRuns ? f.width : kMaxRuns;
  foundCount_ = 0;
  int freeCount = 0;
  for (int i = kMaxAreas - 1; i >= 0; --i) free_[freeCount++] = i;

  Run* above = runs_[0];
  Run* row = runs_[1];
  int aboveCount = 0;

  // Reports and recycles areas that did not continue into row y.
  auto close = [&](int y) {
    for (int i = 0; i < aboveCount; ++i) {
      const int r = root(above[i].area);
      Area& a = areas_[r];
      if (a.lastRow == y) continue;
      keep(a, minArea);
      a.lastRow = y;  // several runs can share one area
      free_[freeCount++] = r;
    }
  };

  for (int y = 0; y < f.height; ++y) {
    // 1. Split the row into runs of one colour, ignoring single missing pixels.
    int count = 0;
    const uint8_t* p = f.data + y * f.stride;
    for (int x = 0; x < width; ++x, p += 2) {
      const uint8_t sig = table[tableIndex((uint16_t)((p[0] << 8) | p[1]))];
      if (!sig) continue;
      Run* last = count ? &row[count - 1] : nullptr;
      if (last && last->sig == sig && x - last->x1 <= 2) last->x1 = x;
      else row[count++] = {(int16_t)x, (int16_t)x, -1, sig};
    }

    // 2. Join runs that touch the row above, diagonals included.
    int mergedCount = 0, first = 0;
    for (int i = 0; i < count; ++i) {
      Run& r = row[i];
      while (first < aboveCount && above[first].x1 < r.x0 - 1) ++first;
      for (int j = first; j < aboveCount && above[j].x0 <= r.x1 + 1; ++j) {
        if (above[j].sig != r.sig) continue;
        const int a = root(above[j].area);
        if (r.area < 0) { r.area = a; continue; }
        const int mine = root(r.area);
        if (a == mine) continue;
        Area& to = areas_[mine];
        Area& from = areas_[a];
        to.pixels += from.pixels;
        if (from.x0 < to.x0) to.x0 = from.x0;
        if (from.x1 > to.x1) to.x1 = from.x1;
        if (from.y0 < to.y0) to.y0 = from.y0;
        from.parent = mine;
        merged_[mergedCount++] = a;
      }
      if (r.area < 0) {
        r.area = free_[--freeCount];
        areas_[r.area] = {0, r.area, r.x0, r.x1, (int16_t)y, (int16_t)y, (int16_t)y, r.sig};
      }
      Area& a = areas_[root(r.area)];
      a.pixels += r.x1 - r.x0 + 1;
      if (r.x0 < a.x0) a.x0 = r.x0;
      if (r.x1 > a.x1) a.x1 = r.x1;
      a.y1 = a.lastRow = y;
    }

    // 3. Finish areas that ended, then recycle the ones that were merged away.
    for (int i = 0; i < count; ++i) row[i].area = root(row[i].area);
    close(y);
    for (int i = 0; i < mergedCount; ++i) free_[freeCount++] = merged_[i];

    Run* t = above;
    above = row;
    row = t;
    aboveCount = count;
  }
  close(f.height);
  joinNearby();
  if (foundCount_ > max) foundCount_ = max;

  for (int i = 0; i < foundCount_; ++i) {
    const Found& a = found_[i];
    const int w = a.x1 - a.x0 + 1, h = a.y1 - a.y0 + 1;
    out[i] = {a.sig, (uint16_t)(a.x0 + w / 2), (uint16_t)(a.y0 + h / 2), (uint16_t)w, (uint16_t)h, 0, 0, 0};
  }
  return foundCount_;
}
