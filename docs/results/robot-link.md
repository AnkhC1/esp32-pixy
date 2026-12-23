# Link to the robot

22 December 2026. ESP32-CAM to UNO R4 WiFi through a TXS0108E level shifter, official Pixy2 library, 19200 baud.

| Check | Result |
|---|---|
| Fake data for 10 minutes | **Passed**: over 12,000 checks, 0 errors |
| Real colour detections with the official `ccc_i2c_uart` example | **Passed**: blocks listed, height grows as the camera moves closer |
| Camera loses power and returns | **Passed**: working again after about 30 seconds |
| Official line examples | not checked yet |
| 115200 baud | not checked yet |

The 30 seconds is mostly the camera settling its exposure and colours before locking them.

Two setup mistakes to warn students about: OE must be connected to 3.3 V, and the wrong program on the camera looks the same as bad wiring.
