// Checks the camera's fake-data firmware from an Arduino UNO R4 WiFi.
// Uses the official Pixy2 library. See docs/bench-tests.md for setup.
#include <Pixy2UART.h>

const uint32_t BAUD = 19200;  // must match PIXY_BAUD in platformio.ini
const uint32_t TEST_MS = 10UL * 60UL * 1000UL;

Pixy2UART pixy;
uint32_t good = 0, bad = 0, startMs = 0, lastPrintMs = 0;
bool finished = false;

void count(bool ok, const char* what) {
  if (ok) { good++; return; }
  bad++;
  Serial.print("  problem: ");
  Serial.println(what);
}

bool blockIs(const Block& b, int sig, int x, int y, int w, int h, int index, int age) {
  return b.m_signature == sig && b.m_x == x && b.m_y == y && b.m_width == w && b.m_height == h &&
         b.m_index == index && b.m_age == age;
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  Serial.println("Looking for the camera...");
  while (pixy.init(BAUD) < 0) Serial.println("No answer yet. Check power, ground and the two signal wires.");
  Serial.println("Camera found. Testing for 10 minutes.");
  startMs = millis();
}

void loop() {
  count(pixy.changeProg("color") >= 0 && pixy.frameWidth == 316 && pixy.frameHeight == 208, "switch to colour mode");
  for (int i = 0; i < 20; i++) {
    int n = pixy.ccc.getBlocks();
    count(n == 2 && blockIs(pixy.ccc.blocks[0], 1, 158, 104, 60, 40, 7, 12) &&
          blockIs(pixy.ccc.blocks[1], 2, 40, 180, 300, 9, 8, 255), "colour blocks");
  }
  count(pixy.changeProg("line") >= 0 && pixy.frameWidth == 79 && pixy.frameHeight == 52, "switch to line mode");
  for (int i = 0; i < 20; i++) {
    int n = pixy.line.getMainFeatures();
    count(n == 1 && pixy.line.vectors->m_x0 == 39 && pixy.line.vectors->m_y0 == 50 &&
          pixy.line.vectors->m_x1 == 45 && pixy.line.vectors->m_y1 == 3, "line");
  }
  if (millis() - lastPrintMs > 5000) {
    lastPrintMs = millis();
    Serial.print((millis() - startMs) / 1000);
    Serial.print(" s   good: "); Serial.print(good);
    Serial.print("   bad: "); Serial.println(bad);
  }
  if (!finished && millis() - startMs > TEST_MS) {
    finished = true;
    Serial.println(bad == 0 ? "PASSED: 10 minutes, no errors" : "FAILED: see the problems listed");
  }
}
