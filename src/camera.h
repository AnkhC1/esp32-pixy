#pragma once
#include <esp_camera.h>
#include <frame.h>
#include <color_settle.h>

bool cameraBegin();
camera_fb_t* cameraGrab();  // nullptr if no image arrives
void cameraRelease(camera_fb_t* fb);
FrameView cameraCrop(const camera_fb_t* fb);  // 316x208, matching the Pixy2

// Turns automatic exposure and white balance on.
void cameraAuto();
// Lets both adjust to the current scene, waits for the colours to settle, then
// holds them. Returns the seconds taken, or -1 if they were still changing after
// 15 seconds (it locks anyway).
float cameraLock();

// OV2640 only. The driver divides the sensor clock by 4 for RGB565 on the
// original ESP32, which caps it at 12.5 fps. Smaller dividers run faster, but
// may corrupt images. Lock the exposure again after changing this.
bool cameraSetClockDivider(int divider);

// Reads the sensor's current exposure and gain, to prove the lock is holding.
// OV2640 only; returns false on other sensors.
bool cameraExposure(int& exposure, int& gain);
