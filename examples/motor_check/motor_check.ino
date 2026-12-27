// Tests each motor on its own, without the camera. Keep the wheels off the ground.
// Needs SnappyXOShield 0.4.0 or later.
#include <SnappyXOShield.h>

SnappyXOShield shield(SnappyXOShield::V3);  // V2 for the older shield

const int POWERS[] = {40, 60, 80, 100, 130, 160, 200, 255};

void test(const char* name, bool left, int direction) {
  for (int power : POWERS) {
    Serial.print(name);
    Serial.println(power);
    shield.setMotors(left ? power * direction : 0, left ? 0 : power * direction);
    delay(1500);
  }
  shield.stop();
  delay(1500);
}

void setup() {
  shield.begin();
  Serial.begin(115200);
  delay(3000);  // time to open the Serial Monitor
}

void loop() {
  test("LEFT  forward  ", true, 1);
  test("RIGHT forward  ", false, 1);
  test("LEFT  backward ", true, -1);
  test("RIGHT backward ", false, -1);

  Serial.println("BOTH  forward  130: the wheels should match");
  shield.setMotors(130, 130);
  delay(4000);
  shield.stop();
  Serial.println("Starting again in 5 seconds");
  delay(5000);
}
