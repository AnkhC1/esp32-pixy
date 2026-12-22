# Camera speed

320x240 RGB565, 20 MHz camera clock, Wi-Fi off.

## First run, 22 December 2026: ESP32-CAM, OV2640 (sensor ID 0x26)

| | Result |
|---|---|
| Capture only | 12.5 fps, worst frame 79 ms |
| Capture + read every pixel | 12.5 fps, worst frame 87 ms |
| Missed frames | 0 |

The sensor sets this limit, not the ESP32. For RGB565 on the original ESP32, Espressif's `ov2640.c` divides the sensor clock by 4 (`clk_div = 3`).

## Faster clock settings, same board

Two runs of one round each, reading every pixel.

| Clock | fps | Worst frame | Missed | Driver errors |
|---|---|---|---|---|
| / 4 (driver default) | 12.5 | 98 ms | 0 | none |
| **/ 3 (chosen)** | **16.6** | 80 ms | 0 | none |
| / 2 | 24.4 | 119 ms | 0 | `EV-VSYNC-OVF`: the driver could not keep up |
| / 1 | no result | | | constant `EV-VSYNC-OVF` or `FB-SIZE: 149760 != 153600` (incomplete images) |

The colour-bar "mismatched rows" check was dropped. At the same / 4 setting it gave 7.6% in one run and 33.4% in the next, so it was measuring something other than lost data, probably the scene showing through the bars. The driver's own error messages are the evidence used here. Images still need checking by eye once the setup page exists.

## Exposure lock

Not checked yet.
