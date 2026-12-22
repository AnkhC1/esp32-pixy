# esp32-pixy

A low-cost stand-in for the Pixy2 camera, built on an ESP32 camera board. It finds taught colours and follows lines on the board itself, and answers in the Pixy2's serial protocol, so robots use the official Pixy2 Arduino library.

**Status:** planning. No firmware yet.

Moving Pixy2 code over takes two changed lines, plus serial wiring:

```cpp
#include <Pixy2UART.h>   // was: #include <Pixy2.h>
Pixy2UART pixy;          // was: Pixy2 pixy;
```

The robot board needs a `Serial1` port. The UNO R4 WiFi has one on pins 0 and 1; the older UNO R3 does not.

- [Design](docs/superpowers/specs/2026-12-22-esp32-pixy-design.md)
- [Build plan](docs/superpowers/plans/2026-12-22-esp32-pixy.md)
