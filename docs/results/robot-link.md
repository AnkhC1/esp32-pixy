# Link to the robot

22 December 2026. ESP32-CAM to UNO R4 WiFi through a TXS0108E level shifter, official Pixy2 library, fake data.

| Check | Result |
|---|---|
| 10 minutes at 19200 baud | **Passed**: over 12,000 checks, 0 errors |
| Recovers after the camera loses power | not checked yet |
| 10 minutes at 115200 baud | not checked yet |

Two setup mistakes to warn students about: OE must be connected to 3.3 V, and the wrong program on the camera looks the same as bad wiring.
