// The camera: finds taught colours and reports them as a Pixy2 would.
#if !defined(APP_CAMERA_SPEED) && !defined(APP_FAKE_CAMERA)
#include <Arduino.h>
#include "board_pins.h"
#include "pixy_uart.h"
#include "setup_page.h"
#include "status_light.h"
#include "store.h"
#include "vision_task.h"

class Camera : public Device {
 public:
  const Results& results() override { copy_ = visionLatest(); return copy_; }
  void setMode(Mode m) override { visionSetMode(m); }
  void setWhiteLine(bool) override {}  // line mode is not built yet
  void setLamp(bool on) override { if (kLampPin >= 0) digitalWrite(kLampPin, on); }
  uint32_t nowMs() override { return millis(); }

 private:
  Results copy_;
};

static Camera camera;

void setup() {
  Serial.begin(115200);
  if (kLampPin >= 0) { pinMode(kLampPin, OUTPUT); digitalWrite(kLampPin, LOW); }
  statusLightBegin();
  Serial.printf("\nesp32-pixy on %s\n", kBoardName);

  const bool ok = visionBegin();
  pixyUartBegin(camera, PIXY_BAUD);  // even without a camera, so the robot gets an error and not silence
  if (!ok) {
    Serial.println("Camera did not start: check the ribbon cable, power and PSRAM.");
    return;
  }
  static Signature sigs[kSignatures];
  loadSignatures(sigs);
  visionSetSignatures(sigs);
  setupPageBegin(sigs);
}

void loop() {
  statusLightUpdate();
  setupPageUpdate();
  static uint32_t printedMs = 0;
  if (millis() - printedMs > 5000) {
    printedMs = millis();
    const Results r = visionLatest();
    Serial.printf("%u fps, %u found\n", r.fps, r.blockCount);
  }
  delay(2);
}
#endif
