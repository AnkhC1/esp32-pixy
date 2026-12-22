// Task 1: how fast is the camera, and does locking the exposure hold?
#ifdef APP_CAMERA_SPEED
#include <Arduino.h>
#include <initializer_list>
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

struct Speed { float fps; unsigned worstMs; int missed; };

// Times 100 frames, reading every pixel of each.
static Speed measure() {
  static volatile uint32_t sink;
  uint32_t start = micros(), previous = start, worst = 0;
  int missed = 0, got = 0;
  while (got < 100 && missed < 3) {
    camera_fb_t* fb = cameraGrab();
    if (!fb) { ++missed; continue; }
    FrameView v = cameraCrop(fb);
    uint32_t sum = 0;
    for (int y = 0; y < v.height; ++y)
      for (int x = 0; x < v.width; ++x) sum += pixelAt(v, x, y);
    sink = sink + sum;
    cameraRelease(fb);
    ++got;
    uint32_t now = micros();
    if (now - previous > worst) worst = now - previous;
    previous = now;
  }
  return {got * 1e6f / (micros() - start), (unsigned)(worst / 1000), missed};
}

static bool differs(uint16_t a, uint16_t b) {
  return abs((a >> 11) - (b >> 11)) > 6 || abs(((a >> 5) & 63) - ((b >> 5) & 63)) > 12 || abs((a & 31) - (b & 31)) > 6;
}

// The sensor can draw vertical colour bars, which make every row the same.
// Rows that do not match mean image data was lost. Returns the worst frame's
// percentage of mismatched pixels, or -1 if frames stopped arriving.
static float corruption() {
  sensor_t* s = esp_camera_sensor_get();
  s->set_colorbar(s, 1);
  float worst = 0;
  for (int i = 0; i < 40; ++i) {
    camera_fb_t* fb = cameraGrab();
    if (!fb) { worst = -1; break; }
    if (i >= 10) {  // let the bars settle
      FrameView v = cameraCrop(fb);
      int bad = 0, n = 0;
      for (int y = 1; y < v.height; y += 3)
        for (int x = 0; x < v.width; x += 3, ++n) bad += differs(pixelAt(v, x, y), pixelAt(v, x, v.height / 2));
      float percent = 100.0f * bad / n;
      if (percent > worst) worst = percent;
    }
    cameraRelease(fb);
  }
  s->set_colorbar(s, 0);
  return worst;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nCamera speed test on %s\n", kBoardName);
  if (!psramFound()) halt("No PSRAM found: wrong board setting, or a board without it.");
  if (!cameraBegin()) halt("Camera did not start: check the ribbon cable and power.");
  Serial.printf("Sensor ID 0x%02x, free internal RAM %u\n", esp_camera_sensor_get()->id.PID,
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

void loop() {
  static int round = 0;
  Serial.printf("\nRound %d\n", ++round);
  for (int divider : {4, 3, 2, 1}) {
    if (!cameraSetClockDivider(divider)) Serial.println("Could not change the clock on this sensor.");
    cameraLockExposure();
    Speed s = measure();
    Serial.printf("clock / %d:  %5.1f fps, worst frame %u ms, missed %d", divider, s.fps, s.worstMs, s.missed);
    Serial.printf(", mismatched rows %.1f%%\n", corruption());
    printLeftColor();
  }
}
#endif
