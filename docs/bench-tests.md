# Bench tests 1 and 2

You need [PlatformIO](https://platformio.org/install) (the VS Code extension or `pip install platformio`), the camera board and its programmer. Test 2 also needs a UNO R4 WiFi and a two-way 3.3 V/5 V level shifter.

## Test 1: camera speed (about 10 minutes)

1. Get the code: `git clone -b build-v1 https://github.com/AnkhC1/esp32-pixy && cd esp32-pixy`
2. Connect the camera board by USB and run `pio run -e esp32cam_speed -t upload -t monitor`. For the S3 board use `esp32s3cam_speed`.
3. Keep the camera still. It measures speed, then checks for 60 seconds that colours hold steady. Copy the output into `docs/results/camera-speed.md`.

If the monitor opens but stays blank, press the reset button on the board.

If the ESP32-CAM will not upload, hold the programmer's IO0 button, press reset, then try again.

## Live view

1. Run `pio run -e esp32cam_view -t upload -t monitor`. Press reset if nothing appears.
2. Join the Wi-Fi network it prints, then open `http://192.168.4.1`. The network has no internet, so choose to stay connected if asked. On a phone, turn off mobile data if the page does not load.
3. Point the camera at a normal scene and press **Lock to this scene**. Colours should look natural, and the exposure and gain numbers must not change afterwards.

## Test 2: talk to the robot (about 30 minutes)

### Install the Pixy2 library on your computer
1. Download the Arduino library from pixycam.com and add it in the Arduino IDE.
2. In `Documents/Arduino/libraries/Pixy2`, delete `ZumoBuzzer.cpp`, `ZumoBuzzer.h`, `ZumoMotors.cpp` and `ZumoMotors.h`. They drive a different robot and do not build for the UNO R4. A real Pixy2 needs this too.

### Load both boards
1. Camera: `pio run -e esp32cam -t upload` (or `esp32s3cam`).
2. R4: open `examples/r4_check/r4_check.ino` in the Arduino IDE and upload.

### Wire them, with everything unplugged
| UNO R4 | Level shifter | Camera board |
|---|---|---|
| 5V | HV | 5V |
| GND | GND (both sides) | GND |
| | LV | 3V3 |
| pin 1 (TX) | HV1 to LV1 | RX: **13** on ESP32-CAM, **21** on S3 |
| pin 0 (RX) | HV2 to LV2 | TX: **14** on both |

**With a TXS0108E module** (pins marked VA, VB, OE, A1-A8, B1-B8), the A side is 3.3 V and the B side is 5 V:

| TXS0108E | Connect to |
|---|---|
| VA | camera board 3V3 |
| OE | camera board 3V3 as well (join it to VA). Without this the module stays off |
| VB | R4 5V |
| GND | R4 GND and camera GND |
| B1 | R4 pin 1 (TX) |
| A1 | camera RX: **13** on ESP32-CAM, **21** on S3 |
| B2 | R4 pin 0 (RX) |
| A2 | camera TX: **14** |

The camera board's 5V still goes to R4 5V. Keep the signal wires under about 15 cm, because this chip can misbehave with long ones.

- Do not connect R4 pin 1 straight to the camera board. It is 5 V and can damage it.
- Lift the ESP32-CAM off its programmer first, and leave its SD card slot empty.
- On the S3 board, check that pins 14 and 21 are labelled and free. If not, change them in `src/board_pins.h`.
- Power the camera from one place only: either the R4's 5V pin or its own USB, not both. With its own USB, leave out the 5V wire but keep GND.

### Run it
1. Open the R4's serial monitor at 115200. It should say "Camera found".
2. Leave it for 10 minutes. It should end with `PASSED`.
3. Remove the camera's power. The R4 should keep printing problems rather than freeze. Restore power, and "good" should start rising again.
4. Repeat at 115200 baud: change `PIXY_BAUD` in `platformio.ini` and `BAUD` in `r4_check.ino`, then upload both.

### If the R4 says "No answer yet"
The ESP32-CAM has no power light. Look at the small red LED on its back:

| Red LED | Meaning | Check |
|---|---|---|
| Off | No power, or the wrong program | 5V and GND wires; load `esp32cam` again |
| Slow blink, once a second | Running, but hears nothing | OE and VA, then R4 pin 1 to B1 and A1 to pin 13 |
| Fast blink | Hears signals it cannot read | Both baud settings match; common GND |
| Steady | Answering | Pin 14 to A2, and B2 to R4 pin 0 |

## What to send back
The camera speed table, the final line of each 10-minute run, and whether step 3 recovered.
