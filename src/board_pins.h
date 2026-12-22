#pragma once

struct CameraPins { int pwdn, reset, xclk, sda, scl, d7, d6, d5, d4, d3, d2, d1, d0, vsync, href, pclk; };

#if defined(BOARD_ESP32CAM)  // AI-Thinker ESP32-CAM
constexpr const char* kBoardName = "ESP32-CAM";
constexpr CameraPins kCam = {32, -1, 0, 26, 27, 35, 34, 39, 36, 21, 19, 18, 5, 25, 23, 22};
// Shared with the SD card slot, so leave the slot empty.
constexpr int kPixyRx = 13, kPixyTx = 14, kLampPin = 4;
constexpr int kStatusPin = 33;  // small red LED on the back; lights when LOW
// 20 fps. The driver's own setting gives 12.5; 20 MHz / 2 overruns the driver.
// See docs/results/camera-speed.md.
constexpr int kCameraMHz = 16, kClockDivider = 2;
#elif defined(BOARD_ESP32S3CAM)  // boards using the ESP32-S3-EYE camera pinout
constexpr const char* kBoardName = "ESP32-S3-CAM";
constexpr CameraPins kCam = {-1, -1, 15, 4, 5, 16, 17, 18, 12, 10, 8, 9, 11, 6, 7, 13};
constexpr int kPixyRx = 21, kPixyTx = 14, kLampPin = -1;
constexpr int kStatusPin = -1;
constexpr int kCameraMHz = 20, kClockDivider = 0;  // 0 keeps the driver's setting; not measured yet
#else
#error "Choose a board environment in platformio.ini"
#endif
