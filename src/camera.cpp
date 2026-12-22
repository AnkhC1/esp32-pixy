#include "camera.h"
#include <results.h>
#include "board_pins.h"

bool cameraBegin() {
  camera_config_t c = {};
  c.pin_pwdn = kCam.pwdn;
  c.pin_reset = kCam.reset;
  c.pin_xclk = kCam.xclk;
  c.pin_sccb_sda = kCam.sda;
  c.pin_sccb_scl = kCam.scl;
  c.pin_d7 = kCam.d7;
  c.pin_d6 = kCam.d6;
  c.pin_d5 = kCam.d5;
  c.pin_d4 = kCam.d4;
  c.pin_d3 = kCam.d3;
  c.pin_d2 = kCam.d2;
  c.pin_d1 = kCam.d1;
  c.pin_d0 = kCam.d0;
  c.pin_vsync = kCam.vsync;
  c.pin_href = kCam.href;
  c.pin_pclk = kCam.pclk;
  c.xclk_freq_hz = kCameraMHz * 1000000;
  c.ledc_timer = LEDC_TIMER_0;
  c.ledc_channel = LEDC_CHANNEL_0;
  c.pixel_format = PIXFORMAT_RGB565;
  c.frame_size = FRAMESIZE_QVGA;
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  if (esp_camera_init(&c) != ESP_OK) return false;
  if (kClockDivider) cameraSetClockDivider(kClockDivider);  // other sensors keep the default
  return true;
}

camera_fb_t* cameraGrab() { return esp_camera_fb_get(); }
void cameraRelease(camera_fb_t* fb) { esp_camera_fb_return(fb); }

FrameView cameraCrop(const camera_fb_t* fb) {
  const int stride = fb->width * 2;
  const int left = ((int)fb->width - kColorWidth) / 2;
  const int top = ((int)fb->height - kColorHeight) / 2;
  return {fb->buf + top * stride + left * 2, kColorWidth, kColorHeight, stride};
}

static ColorGains gains;
static bool haveCard = false;

ColorGains cameraGains() { return gains; }

static void skipFrames(int n) {
  while (n-- > 0) {
    camera_fb_t* fb = cameraGrab();
    if (fb) cameraRelease(fb);
  }
}

static ColorAverage look(int x, int y, int w, int h) {
  ColorAverage a;
  camera_fb_t* fb = cameraGrab();
  if (!fb) return a;
  a = averageColor(cameraCrop(fb), x, y, w, h);
  cameraRelease(fb);
  return a;
}

static void autoExposure(sensor_t* s, bool on) {
  s->set_exposure_ctrl(s, on);
  s->set_gain_ctrl(s, on);
}

// OV2640: bit 6 of 0xC7 swaps automatic white balance for the gains in 0xCC-0xCE.
static void fixedGains(sensor_t* s, bool on) {
  if (on) {
    s->set_reg(s, 0xCC, 0xFF, gains.r);
    s->set_reg(s, 0xCD, 0xFF, gains.g);
    s->set_reg(s, 0xCE, 0xFF, gains.b);
  }
  s->set_reg(s, 0xC7, 0x40, on ? 0x40 : 0);
}

static void aimGains(sensor_t* s, float wantRG, float wantBG, int x, int y, int w, int h) {
  gains = ColorGains();
  for (int i = 0; i < 12; ++i) {
    fixedGains(s, true);
    skipFrames(3);  // a change takes a few frames to appear
    gains = nextGains(gains, look(x, y, w, h), wantRG, wantBG);
  }
  fixedGains(s, true);
}

void cameraLock(CameraLock how) {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  const bool canFix = s->id.PID == OV2640_PID;
  autoExposure(s, true);
  s->set_whitebal(s, 1);
  if (canFix) fixedGains(s, haveCard && how == CameraLock::Matched);
  skipFrames(40);
  if (how == CameraLock::Auto) return;

  if (how == CameraLock::Matched && canFix && !haveCard) {
    ColorAverage a = look(0, 0, kColorWidth, kColorHeight);
    if (a.pixels > 1000) {
      autoExposure(s, false);
      aimGains(s, a.r / a.g, a.b / a.g, 0, 0, kColorWidth, kColorHeight);
      autoExposure(s, true);  // the new gains change the brightness
      skipFrames(20);
    }
  }
  autoExposure(s, false);
  if (how == CameraLock::FreezeAwb || !canFix) s->set_whitebal(s, 0);
}

bool cameraUseWhiteCard() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s || s->id.PID != OV2640_PID) return false;
  const int w = 80, h = 60, x = (kColorWidth - w) / 2, y = (kColorHeight - h) / 2;
  gains = ColorGains();
  fixedGains(s, true);
  autoExposure(s, true);
  skipFrames(30);
  if (look(x, y, w, h).pixels < w * h / 2) { haveCard = false; return false; }  // too dark or washed out
  autoExposure(s, false);
  aimGains(s, 1, 1, x, y, w, h);
  haveCard = true;
  return true;
}

bool cameraSetClockDivider(int divider) {
  sensor_t* s = esp_camera_sensor_get();
  if (!s || s->id.PID != OV2640_PID || divider < 1 || divider > 64) return false;
  // 0x100 selects the sensor register bank; 0x11 is CLKRC, low 6 bits = divider - 1.
  return s->set_reg(s, 0x111, 0x3F, divider - 1) >= 0;
}

bool cameraExposure(int& exposure, int& gain) {
  sensor_t* s = esp_camera_sensor_get();
  if (!s || s->id.PID != OV2640_PID) return false;
  // The exposure is split over REG45 (high), AEC (middle) and REG04 (low).
  exposure = (s->get_reg(s, 0x145, 0x3F) << 10) | (s->get_reg(s, 0x110, 0xFF) << 2) | s->get_reg(s, 0x104, 0x03);
  gain = s->get_reg(s, 0x100, 0xFF);
  return true;
}
