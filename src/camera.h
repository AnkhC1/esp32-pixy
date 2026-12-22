#pragma once
#include <esp_camera.h>
#include <frame.h>
#include <white_balance.h>

bool cameraBegin();
camera_fb_t* cameraGrab();  // nullptr if no image arrives
void cameraRelease(camera_fb_t* fb);
FrameView cameraCrop(const camera_fb_t* fb);  // 316x208, matching the Pixy2

enum class CameraLock : uint8_t {
  Auto,       // nothing locked
  FreezeAwb,  // exposure locked, automatic white balance switched off
  Matched,    // exposure locked, colour held by fixed gains (the normal choice)
};
// Settles on the current scene, then locks. Blocks for up to about 5 seconds.
// Matched copies the automatic colour, unless a white card has been used.
void cameraLock(CameraLock how);
// Sets the colour gains from white paper filling the middle of the view.
// Lock again afterwards, with the paper gone, to set the exposure.
bool cameraUseWhiteCard();
ColorGains cameraGains();  // last fixed gains

// OV2640 only. The driver divides the sensor clock by 4 for RGB565 on the
// original ESP32, which caps it at 12.5 fps. Smaller dividers run faster, but
// may corrupt images. Lock the exposure again after changing this.
bool cameraSetClockDivider(int divider);

// Reads the sensor's current exposure and gain, to prove the lock is holding.
// OV2640 only; returns false on other sensors.
bool cameraExposure(int& exposure, int& gain);
