# esp32-pixy

A low-cost stand-in for the Pixy2 camera, built on an ESP32 camera board. It finds taught colours and follows lines on the board itself, and answers in the Pixy2's serial protocol, so robots use the official Pixy2 Arduino library.

**Status:** early build. The robot link passed 10 minutes on real hardware with no errors. Colour detection runs on the camera at 20 fps and works best with strong colours. Line following is written and passes computer tests, but has not run on the camera yet.

Run the computer tests with `make test`. Hardware tests are in [docs/bench-tests.md](docs/bench-tests.md).

Moving Pixy2 code over takes two changed lines, plus serial wiring:

```cpp
#include <Pixy2UART.h>   // was: #include <Pixy2.h>
Pixy2UART pixy;          // was: Pixy2 pixy;
```

The Pixy2 library also contains drivers that only build on older AVR boards. For a UNO R4, delete its four `Zumo*` files once after installing it.

The robot board needs a `Serial1` port. The UNO R4 WiFi has one on pins 0 and 1; the older UNO R3 does not.

- [Design](docs/superpowers/specs/2026-12-22-esp32-pixy-design.md)
- [Build plan](docs/superpowers/plans/2026-12-22-esp32-pixy.md)
