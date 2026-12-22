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
| / 3 | 16.6 | 80 ms | 0 | none |
| / 2 | 24.4 | 119 ms | 0 | `EV-VSYNC-OVF`: the driver could not keep up |
| / 1 | no result | | | constant `EV-VSYNC-OVF` or `FB-SIZE: 149760 != 153600` (incomplete images) |

The colour-bar "mismatched rows" check was dropped. At the same / 4 setting it gave 7.6% in one run and 33.4% in the next, so it was measuring something other than lost data, probably the scene showing through the bars. The driver's own error messages are the evidence used here. Images still need checking by eye once the setup page exists.

## Chosen setting: 16 MHz, clock / 2

| Setting | fps, three passes | Worst frame | Missed | Driver errors |
|---|---|---|---|---|
| 20 MHz, / 3 | 16.6, 16.7, 16.7 | 70 ms | 0 | none |
| **16 MHz, / 2** | **20.0, 20.0, 20.0** | 61 ms | 0 | none |

## Exposure lock

- **Still scene:** the left-half average moved by at most 1 in any channel over 30 seconds.
- **Paper over part of the view: inconclusive.** The left half fell by about 7, and by up to 25 while the paper moved. A shadow was seen, and the view could not be aimed, but automatic exposure would also darken the image. All three channels fell by nearly the same proportion, so colour balance held.
- **Confirmed with the live view:** exposure 335 and gain 7 did not change with white paper over half the view.
- Images at 20 fps showed no torn or shifted rows.

## White balance: problem found

With the exposure locked, a cream wall read R 180, G 147, B 203, a strong purple cast. The suspected cause is `set_whitebal(0)`: it may drop the automatic correction rather than hold it. Not yet confirmed.

The replacement holds colour with the sensor's fixed gains (registers 0xC7 and 0xCC-0xCE), set to match either automatic white balance or white paper. Results of comparing the modes:

| Mode | Whole view R / G / B | Looks right? |
|---|---|---|
| Automatic | | |
| Old lock | | |
| New lock | | |
| New lock after white paper | | |
