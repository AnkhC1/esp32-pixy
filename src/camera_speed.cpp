// Task 1: how fast is the camera, and does locking the exposure hold?
#ifdef APP_CAMERA_SPEED
#include <Arduino.h>
#include "board_pins.h"
#include "camera.h"

static void halt(const char* why) {
  for (;;) { Serial.println(why); delay(2000); }
}

// Average colour of the left half of the image.
static void printLeftColor() {
  camera_fb_t* fb = cameraGrab();
  if (!fb) return;
  FrameView v = cameraCrop(fb);
  uint32_t r = 0, g = 0, b = 0, n = 0;
  for (int y = 0; y < v.height; y += 2)
    for (int x = 0; x < v.width / 2; x += 2, ++n) {
      uint16_t p = pixelAt(v, x, y);
      r += (p >> 11) << 3; g += ((p >> 5) & 63) << 2; b += (p & 31) << 3;
    }
  cameraRelease(fb);
  Serial.printf("    left half average: R %u  G %u  B %u\n", (unsigned)(r / n), (unsigned)(g / n), (unsigned)(b / n));
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nCamera speed test on %s\n", kBoardName);
  if (!psramFound()) halt("No PSRAM found: wrong board setting, or a board without it.");
  if (!cameraBegin()) halt("Camera did not start: check the ribbon cable and power.");
  Serial.printf("Sensor ID 0x%02x, free internal RAM %u\n", esp_camera_sensor_get()->id.PID,
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  cameraLockExposure();
  Serial.println("Exposure locked. Send 'l' to lock again.");
}

void loop() {
  static bool readPixels = false;
  static volatile uint32_t sink;
  uint32_t start = micros(), previous = start, worst = 0;
  int missed = 0;
  for (int i = 0; i < 100; ++i) {
    camera_fb_t* fb = cameraGrab();
    if (!fb) { ++missed; continue; }
    if (readPixels) {
      FrameView v = cameraCrop(fb);
      uint32_t sum = 0;
      for (int y = 0; y < v.height; ++y)
        for (int x = 0; x < v.width; ++x) sum += pixelAt(v, x, y);
      sink = sum;
    }
    cameraRelease(fb);
    uint32_t now = micros();
    if (now - previous > worst) worst = now - previous;
    previous = now;
  }
  Serial.printf("%-22s %5.1f fps, worst frame %u ms, missed %d\n", readPixels ? "capture + read pixels:" : "capture only:",
                100e6f / (micros() - start), (unsigned)(worst / 1000), missed);
  readPixels = !readPixels;
  printLeftColor();
  while (Serial.available())
    if (Serial.read() == 'l') { cameraLockExposure(); Serial.println("Exposure locked."); }
}
#endif
