// Runs the real Pixy2 Arduino library against our protocol code.
#include "check.h"
#include "Arduino.h"
// The library defines its own Block; ours is already in use.
#define Block PixyBlock
#include "Pixy2UART.h"
#undef Block

struct Rig { Sim s; Rig() { sim() = &s; } };

TEST(starts_up) {
  Rig rig; Pixy2UART pixy;
  CHECK_EQ(pixy.init(), 0);
  CHECK_EQ(pixy.frameWidth, 316); CHECK_EQ(pixy.frameHeight, 208);
}
TEST(reads_every_block_field) {
  Rig rig; Pixy2UART pixy; pixy.init();
  CHECK_EQ(pixy.ccc.getBlocks(), 2);
  for (int i = 0; i < pixy.ccc.numBlocks; ++i) {
    auto& got = pixy.ccc.blocks[i]; auto& want = rig.s.device.r.blocks[i];
    CHECK_EQ(got.m_signature, want.signature);
    CHECK_EQ(got.m_x, want.x); CHECK_EQ(got.m_y, want.y);
    CHECK_EQ(got.m_width, want.width); CHECK_EQ(got.m_height, want.height);
    CHECK_EQ(got.m_angle, want.angle); CHECK_EQ(got.m_index, want.index); CHECK_EQ(got.m_age, want.age);
  }
}
TEST(waits_for_new_frames) {
  Rig rig; Pixy2UART pixy; pixy.init(); pixy.ccc.getBlocks();
  uint32_t t = millis();
  for (int i = 0; i < 10; ++i) CHECK_EQ(pixy.ccc.getBlocks(), 2);
  CHECK(millis() - t >= 400);
  CHECK_EQ(pixy.ccc.getBlocks(false), -2);
}
TEST(follows_a_line) {
  Rig rig; Pixy2UART pixy; pixy.init();
  CHECK_EQ(pixy.changeProg("line"), 0);
  CHECK_EQ(pixy.frameWidth, 79); CHECK_EQ(pixy.frameHeight, 52);
  CHECK_EQ(pixy.line.getMainFeatures(), 1);
  CHECK_EQ(pixy.line.numVectors, 1);
  CHECK(pixy.line.vectors->m_y0 > pixy.line.vectors->m_y1);
  CHECK_EQ(pixy.line.vectors->m_x1, 45);
  CHECK_EQ(pixy.line.getAllFeatures(), 1);
  CHECK_EQ(pixy.line.numIntersections, 0);
  CHECK_EQ(pixy.changeProg("color"), 0);
  CHECK_EQ(pixy.ccc.getBlocks(), 2);
}
TEST(stalled_camera_does_not_freeze_the_robot) {
  Rig rig; Pixy2UART pixy; pixy.init(); pixy.ccc.getBlocks();
  rig.s.device.stalled = true;
  uint32_t t = millis(); int r = 0;
  while (r >= 0 && millis() - t < 3000) r = pixy.ccc.getBlocks();
  CHECK(r < 0); CHECK(millis() - t < 1000);
}
TEST(unplugged_camera_returns_and_recovers) {
  Rig rig; Pixy2UART pixy; pixy.init();
  rig.s.unplugged = true;
  CHECK(pixy.ccc.getBlocks() < 0);
  rig.s.unplugged = false;
  CHECK_EQ(pixy.ccc.getBlocks(), 2);
}
TEST(color_sketch_after_a_line_sketch) {
  Rig rig; { Pixy2UART pixy; pixy.init(); pixy.changeProg("line"); }
  Pixy2UART pixy; CHECK_EQ(pixy.init(), 0);  // a new sketch, but the camera did not restart
  CHECK_EQ(pixy.changeProg("color"), 0); CHECK_EQ(pixy.frameWidth, 316); CHECK_EQ(pixy.ccc.getBlocks(), 2);
}
TEST(unsupported_calls_return) {
  Rig rig; Pixy2UART pixy; pixy.init();
  CHECK(pixy.changeProg("video") < 0);
  CHECK(pixy.setServos(500, 500) < 0);
  CHECK_EQ(pixy.setLamp(1, 1), 0); CHECK_EQ(pixy.setLED(1, 2, 3), 0);
  CHECK_EQ(pixy.setCameraBrightness(80), 0); CHECK_EQ(pixy.getFPS(), 20);
}
int main() { return runTests(); }
