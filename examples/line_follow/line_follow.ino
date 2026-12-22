// Follows a line using the official Pixy2 library. Fill in the two motor
// functions for your robot, then adjust SPEED and STEER.
#include <Pixy2UART.h>

const int SPEED = 60;                    // forward speed, 0 to 100
const float STEER = 1.2;                 // higher turns harder
const unsigned long LOST_AFTER_MS = 500;
const bool LIGHT_LINE = false;           // true for a light line on a dark floor

Pixy2UART pixy;
unsigned long lastSeenMs = 0;
bool ready = false;

// left and right run from -100 (full reverse) to 100 (full forward).
void drive(int left, int right) {
  // TODO: set your motor pins here.
}

void stopMotors() {
  // TODO: stop both motors here.
}

void setup() {
  Serial.begin(115200);
  stopMotors();
}

// Also runs again if the camera restarts, because it wakes up in colour mode.
bool startLineMode() {
  if (pixy.init() < 0 || pixy.changeProg("line") < 0) return false;
  return pixy.line.setMode(LIGHT_LINE ? LINE_MODE_WHITE_LINE : 0) >= 0;
}

void loop() {
  if (!ready) {
    stopMotors();
    ready = startLineMode();
    lastSeenMs = millis();
    if (!ready) Serial.println("Waiting for the camera");
    return;
  }

  int result = pixy.line.getMainFeatures();
  if (result > 0 && (result & LINE_VECTOR)) {
    lastSeenMs = millis();
    // Steer towards the far end of the line.
    int error = (int)pixy.line.vectors->m_x1 - (int)pixy.frameWidth / 2;
    int turn = (int)(error * STEER);
    drive(constrain(SPEED + turn, -100, 100), constrain(SPEED - turn, -100, 100));
    Serial.print("error ");
    Serial.println(error);
  } else if (millis() - lastSeenMs > LOST_AFTER_MS) {
    stopMotors();
    if (result < 0) ready = false;
  }
}
