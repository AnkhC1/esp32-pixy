#pragma once
#include <esp_camera.h>
#include <frame.h>

bool cameraBegin();
camera_fb_t* cameraGrab();  // nullptr if no image arrives
void cameraRelease(camera_fb_t* fb);
FrameView cameraCrop(const camera_fb_t* fb);  // 316x208, matching the Pixy2
void cameraLockExposure();  // blocks for about 30 frames

// OV2640 only. The driver divides the sensor clock by 4 for RGB565 on the
// original ESP32, which caps it at 12.5 fps. Smaller dividers run faster, but
// may corrupt images. Lock the exposure again after changing this.
bool cameraSetClockDivider(int divider);

// Reads the sensor's current exposure and gain, to prove the lock is holding.
// OV2640 only; returns false on other sensors.
bool cameraExposure(int& exposure, int& gain);
