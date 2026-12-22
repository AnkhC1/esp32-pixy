#pragma once
#include <stdint.h>

// Field order and sizes match what the Pixy2 Arduino library reads.
struct Block {
  uint16_t signature, x, y, width, height;  // x, y are the centre
  int16_t angle;
  uint8_t index, age;
};
static_assert(sizeof(Block) == 14, "Block must match the wire format");

struct LineVector {
  uint8_t x0, y0;  // near end
  uint8_t x1, y1;  // far end
  uint8_t index, flags;
};
static_assert(sizeof(LineVector) == 6, "LineVector must match the wire format");

enum class Mode : uint8_t { Color, Line };

constexpr int kMaxBlocks = 18;  // 18 * 14 = 252, the most that fits in one reply
constexpr int kColorWidth = 316, kColorHeight = 208;
constexpr int kLineWidth = 79, kLineHeight = 52;

struct Results {
  Mode mode = Mode::Color;
  uint32_t frameId = 0;  // 0 means no frame yet
  uint32_t capturedMs = 0;
  Block blocks[kMaxBlocks] = {};
  uint8_t blockCount = 0;
  LineVector line = {};
  bool hasLine = false;
  uint8_t fps = 0;
};
