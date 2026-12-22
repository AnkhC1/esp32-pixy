#pragma once
#include "../lib/core/pixy_protocol.h"

struct FakeDevice : Device {
  Results r;
  uint32_t now = 1000;
  bool stalled = false, autoFrames = true, white = false, lamp = false;

  FakeDevice() {
    r.fps = 20;
    r.blockCount = 2;
    r.blocks[0] = {1, 158, 104, 60, 40, 0, 7, 12};
    r.blocks[1] = {2, 40, 180, 300, 9, 0, 8, 255};
    r.hasLine = true;
    r.line = {39, 50, 45, 3, 5, 0};
    frame();
  }
  void frame() { ++r.frameId; r.capturedMs = now; }
  // A new image every 50 ms unless stalled.
  const Results& results() override {
    if (autoFrames && !stalled && now - r.capturedMs >= 50) frame();
    return r;
  }
  void setMode(Mode m) override { r.mode = m; if (!stalled) frame(); }
  void setWhiteLine(bool w) override { white = w; }
  void setLamp(bool on) override { lamp = on; }
  uint32_t nowMs() override { return now; }
};
