#include "lamp.h"
#include <Arduino.h>
#include <Preferences.h>
#include "board_pins.h"

namespace {
// The camera clock uses PWM channel 0 and timer 0. Channel 7 has its own timer.
constexpr int kChannel = 7;
// Far faster than one picture row is exposed, so dimming cannot show up as stripes.
constexpr int kHertz = 20000;
int saved = 0;

void shine(int percent) {
  if (kLampPin >= 0) ledcWrite(kChannel, percent * 255 / 100);
}
}  // namespace

void lampBegin() {
  if (kLampPin < 0) return;
  ledcSetup(kChannel, kHertz, 8);
  ledcAttachPin(kLampPin, kChannel);
  Preferences p;
  if (p.begin("pixy", true)) {
    saved = constrain((int)p.getUChar("lamp", 0), 0, 100);
    p.end();
  }
  shine(saved);
}

int lampPercent() { return kLampPin < 0 ? -1 : saved; }

bool lampSet(int percent) {
  if (kLampPin < 0) return false;
  saved = constrain(percent, 0, 100);
  shine(saved);
  Preferences p;
  if (!p.begin("pixy", false)) return false;
  const bool ok = p.putUChar("lamp", (uint8_t)saved) == 1;
  p.end();
  return ok;
}

void lampFromRobot(bool on) { shine(!on ? 0 : saved > 0 ? saved : 100); }
