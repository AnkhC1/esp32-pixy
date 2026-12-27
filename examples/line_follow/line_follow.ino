// Follows a line. Start slowly, then adjust SPEED and STEER.
// Needs the Pixy2 library and SnappyXOShield 0.4.0 or later.
#include <Pixy2UART.h>
#include <SnappyXOShield.h>

SnappyXOShield shield(SnappyXOShield::V3);  // V2 for the older shield

const int SPEED = 110;                   // 0 to 255
const float STEER = 3.0;                 // higher turns harder
const int CENTER_X = 39;                 // middle of the picture, which is 79 wide in line mode
const unsigned long LOST_AFTER_MS = 500;
const bool LIGHT_LINE = false;           // true for a light line on a dark floor

Pixy2UART pixy;
unsigned long lastSeenMs = 0;
bool ready = false;

void setup() {
  shield.begin();
  Serial.begin(115200);
}

// Also runs again if the camera restarts, because it wakes up in colour mode.
bool startLineMode() {
  if (pixy.init() < 0 || pixy.changeProg("line") < 0) return false;
  return pixy.line.setMode(LIGHT_LINE ? LINE_MODE_WHITE_LINE : 0) >= 0;
}

void loop() {
  if (!ready) {
    shield.stop();
    ready = startLineMode();
    lastSeenMs = millis();
    if (!ready) Serial.println("Waiting for the camera");
    return;
  }

  int result = pixy.line.getMainFeatures();
  if (result > 0 && (result & LINE_VECTOR)) {
    lastSeenMs = millis();
    // Steer towards the far end of the line.
    int error = (int)pixy.line.vectors->m_x1 - CENTER_X;
    shield.drive(SPEED, (int)(error * STEER), false, false);  // positive turns right
    Serial.print("error ");
    Serial.println(error);
  } else if (millis() - lastSeenMs > LOST_AFTER_MS) {
    shield.stop();
    if (result < 0) ready = false;
  }
}
