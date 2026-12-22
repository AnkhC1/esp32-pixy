#pragma once
#include <esp_camera.h>
#include <frame.h>

bool cameraBegin();
camera_fb_t* cameraGrab();  // nullptr if no image arrives
void cameraRelease(camera_fb_t* fb);
FrameView cameraCrop(const camera_fb_t* fb);  // 316x208, matching the Pixy2
void cameraLockExposure();  // blocks for about 30 frames
