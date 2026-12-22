# Camera speed

320x240 RGB565, 20 MHz camera clock, Wi-Fi off.

## First run, 22 December 2026: ESP32-CAM, OV2640 (sensor ID 0x26)

| | Result |
|---|---|
| Capture only | 12.5 fps, worst frame 79 ms |
| Capture + read every pixel | 12.5 fps, worst frame 87 ms |
| Missed frames | 0 |

The sensor sets this limit, not the ESP32. For RGB565 on the original ESP32, Espressif's `ov2640.c` divides the sensor clock by 4 (`clk_div = 3`).

## Faster clock settings

"Mismatched rows" compares rows of the sensor's colour-bar pattern. A setting is usable if it stays close to the "clock / 4" figure and misses no frames.

| Clock | ESP32-CAM fps | Worst frame | Missed | Mismatched rows |
|---|---|---|---|---|
| / 4 (driver default) | | | | |
| / 3 | | | | |
| / 2 | | | | |
| / 1 | | | | |

## Exposure lock

Not checked yet.
