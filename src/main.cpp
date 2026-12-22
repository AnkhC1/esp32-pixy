// Task 2: answer the Pixy2 library with fixed fake data. The camera is not used yet.
#if !defined(APP_CAMERA_SPEED) && !defined(APP_CAMERA_VIEW)
#include <Arduino.h>
#include "board_pins.h"
#include "pixy_uart.h"

class FakeCamera : public Device {
 public:
  FakeCamera() {
    r_.fps = 20;
    r_.blockCount = 2;
    r_.blocks[0] = {1, 158, 104, 60, 40, 0, 7, 12};  // r4_check.ino expects these values
    r_.blocks[1] = {2, 40, 180, 300, 9, 0, 8, 255};
    r_.hasLine = true;
    r_.line = {39, 50, 45, 3, 5, 0};
  }
  const Results& results() override {
    if (r_.frameId == 0 || millis() - r_.capturedMs >= 50) newFrame();
    return r_;
  }
  void setMode(Mode m) override { r_.mode = m; newFrame(); }
  void setWhiteLine(bool) override {}
  void setLamp(bool on) override { if (kLampPin >= 0) digitalWrite(kLampPin, on); }
  uint32_t nowMs() override { return millis(); }

 private:
  void newFrame() { ++r_.frameId; r_.capturedMs = millis(); }
  Results r_;
};

static FakeCamera fake;

void setup() {
  Serial.begin(115200);
  if (kLampPin >= 0) { pinMode(kLampPin, OUTPUT); digitalWrite(kLampPin, LOW); }
  if (kStatusPin >= 0) pinMode(kStatusPin, OUTPUT);
  pixyUartBegin(fake, PIXY_BAUD);
  Serial.printf("\n%s: answering as a Pixy2 with fake data, RX %d, TX %d, %d baud\n", kBoardName, kPixyRx, kPixyTx, PIXY_BAUD);
}

// Status light. Slow blink: running, but nothing heard from the robot.
// Fast blink: signals arrive but make no sense. Steady: answering requests.
void loop() {
  static uint32_t lastBytes = 0, lastReplies = 0;
  const uint32_t bytes = pixyUartBytesIn(), replies = pixyUartReplies();
  const bool heard = bytes != lastBytes, answered = replies != lastReplies;
  lastBytes = bytes;
  lastReplies = replies;
  const int halfPeriod = heard ? 100 : 500;
  for (int t = 0; t < 1000; t += halfPeriod) {
    const bool on = answered || (t / halfPeriod) % 2 == 0;
    if (kStatusPin >= 0) digitalWrite(kStatusPin, on ? LOW : HIGH);
    delay(halfPeriod);
  }
}
#endif
