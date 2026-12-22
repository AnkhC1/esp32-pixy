// Task 1: how fast is the camera, and does locking the exposure hold?
#ifdef APP_CAMERA_SPEED
#include <Arduino.h>
#include "board_pins.h"
#include "camera.h"

static void halt(const char* why) {
  for (;;) { Serial.println(why); delay(2000); }
}

struct Rgb { int r, g, b; };

// Average colour of the left half of the image.
static bool leftColor(Rgb& out) {
  camera_fb_t* fb = cameraGrab();
  if (!fb) return false;
  FrameView v = cameraCrop(fb);
  uint32_t r = 0, g = 0, b = 0, n = 0;
  for (int y = 0; y < v.height; y += 2)
    for (int x = 0; x < v.width / 2; x += 2, ++n) {
      uint16_t p = pixelAt(v, x, y);
      r += (p >> 11) << 3; g += ((p >> 5) & 63) << 2; b += (p & 31) << 3;
    }
  cameraRelease(fb);
  out = {(int)(r / n), (int)(g / n), (int)(b / n)};
  return true;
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

static void measureFor(const char* name) {
  cameraLockExposure();
  Serial.printf("\n%s\n", name);
  for (int i = 0; i < 3; ++i) {
    Speed s = measure();
    Serial.printf("  %5.1f fps, worst frame %u ms, missed %d\n", s.fps, s.worstMs, s.missed);
  }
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
  sensor_t* s = esp_camera_sensor_get();
  measureFor("Normal setting");
#ifdef BOARD_ESP32CAM
  // Halfway between the safe setting and the one that overran the driver.
  s->set_xclk(s, LEDC_TIMER_0, 16);
  cameraSetClockDivider(2);
  measureFor("Trial setting: 16 MHz, clock / 2");
  s->set_xclk(s, LEDC_TIMER_0, 20);
  cameraSetClockDivider(kClockDivider);
#endif

  Serial.println("\nExposure test at the normal setting. Keep still for 30 seconds.");
  cameraLockExposure();
  Rgb first = {}, now = {};
  leftColor(first);
  for (int t = 2; t <= 60; t += 2) {
    delay(2000);
    if (t == 32) Serial.println("  NOW cover the RIGHT half of the view with white paper.");
    if (leftColor(now))
      Serial.printf("  %2d s  left half R %3d G %3d B %3d   change %+d %+d %+d\n", t, now.r, now.g, now.b,
                    now.r - first.r, now.g - first.g, now.b - first.b);
  }
  Serial.println("\nDone. Press reset to run again.");
  for (;;) delay(1000);
}
#endif
