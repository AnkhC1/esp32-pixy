#include "camera.h"
#include <Arduino.h>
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
  // Slightly darker and more saturated than normal: overexposure washes colours
  // out, and pale ones are otherwise hard to tell from grey.
  sensor_t* s = esp_camera_sensor_get();
  s->set_ae_level(s, -1);
  s->set_saturation(s, 2);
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

void cameraAuto() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return;
  s->set_exposure_ctrl(s, 1);
  s->set_gain_ctrl(s, 1);
  s->set_wb_mode(s, 0);  // automatic, not a preset
  s->set_whitebal(s, 1);
}

float cameraLock() {
  sensor_t* s = esp_camera_sensor_get();
  if (!s) return -1;
  cameraAuto();
  ColorSettle settle;
  const uint32_t start = millis();
  bool settled = false;
  int frames = 0;
  while (!settled && millis() - start < 15000) {
    camera_fb_t* fb = cameraGrab();
    if (!fb) continue;
    // Skip the first second, while the exposure is still moving. Then sample 4 times a second.
    if (++frames > 20 && frames % 5 == 0)
      settled = settle.add(averageColor(cameraCrop(fb), 0, 0, kColorWidth, kColorHeight));
    cameraRelease(fb);
  }
  s->set_exposure_ctrl(s, 0);
  s->set_gain_ctrl(s, 0);
  s->set_whitebal(s, 0);  // keeps the correction it had reached
  return settled ? (millis() - start) / 1000.0f : -1;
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
