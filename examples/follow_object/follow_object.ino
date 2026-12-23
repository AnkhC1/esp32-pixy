// Drives towards a taught object and stops when it is close enough, using the
// height of its box as the distance.
// Needs the Pixy2 library and SnappyXOShield 0.4.0 or later.
#include <Pixy2UART.h>
#include <SnappyXOShield.h>

SnappyXOShield shield(SnappyXOShield::V3);  // V2 for the older shield
Pixy2UART pixy;

// Hold the object where the robot should stop, read "height" in the Serial
// Monitor, and put that number here.
const int STOP_HEIGHT = 90;
const int GO_HEIGHT = 75;   // smaller, so it does not twitch at the stopping point
const int SPEED = 130;      // 0 to 255
const float STEER = 0.6;    // higher turns harder
const unsigned long LOST_AFTER_MS = 300;

// The latest reading. Copied out of the library, which clears its own list
// every time it asks for a new one.
int height = 0;
int x = 0;
unsigned long lastSeenMs = 0;
bool seen = false;
bool arrived = false;

void setup() {
  shield.begin();
  Serial.begin(115200);
  // changeProg matters if the last sketch followed a line: uploading a new
  // sketch does not restart the camera.
  while (pixy.init() < 0 || pixy.changeProg("color") < 0) Serial.println("Waiting for the camera");
}

void loop() {
  // Waits for the next picture, so this runs about 20 times a second.
  // Asks only for colour 1, and only for the largest match.
  int count = pixy.ccc.getBlocks(true, CCC_SIG1, 1);

  if (count > 0) {
    height = pixy.ccc.blocks[0].m_height;
    x = pixy.ccc.blocks[0].m_x;
    lastSeenMs = millis();
    seen = true;
  } else if (count < 0 || millis() - lastSeenMs > LOST_AFTER_MS) {
    // The camera has a problem, or the object has been gone for a while.
    seen = false;
  }

  if (!seen) {
    arrived = false;
    shield.stop();
    return;
  }

  if (height >= STOP_HEIGHT) arrived = true;
  if (height < GO_HEIGHT) arrived = false;

  Serial.print("height ");
  Serial.print(height);
  Serial.println(arrived ? "  arrived" : "  driving");

  if (arrived) {
    shield.stop();
  } else {
    int steering = (x - pixy.frameWidth / 2) * STEER;  // positive turns right
    shield.drive(SPEED, steering, false, false);
  }
}
