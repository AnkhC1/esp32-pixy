#include "status_light.h"
#include <Arduino.h>
#include "board_pins.h"
#include "pixy_uart.h"

void statusLightBegin() {
  if (kStatusPin >= 0) pinMode(kStatusPin, OUTPUT);
}

void statusLightUpdate() {
  static uint32_t checkedMs = 0, lastBytes = 0, lastReplies = 0;
  static bool heard = false, answered = false;
  const uint32_t now = millis();
  if (now - checkedMs >= 1000) {
    checkedMs = now;
    const uint32_t bytes = pixyUartBytesIn(), replies = pixyUartReplies();
    heard = bytes != lastBytes;
    answered = replies != lastReplies;
    lastBytes = bytes;
    lastReplies = replies;
  }
  const bool on = answered || (now / (heard ? 100 : 500)) % 2 == 0;
  if (kStatusPin >= 0) digitalWrite(kStatusPin, on ? LOW : HIGH);
}
