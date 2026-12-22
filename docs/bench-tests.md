# Bench tests

You need [PlatformIO](https://platformio.org/install) (the VS Code extension or `pip install platformio`), the camera board and its programmer. Test 2 also needs a UNO R4 WiFi and a two-way 3.3 V/5 V level shifter.

## Test 1: camera speed (about 10 minutes)

1. Get the code: `git clone -b build-v1 https://github.com/AnkhC1/esp32-pixy && cd esp32-pixy`
2. Connect the camera board by USB and run `pio run -e esp32cam_speed -t upload -t monitor`. For the S3 board use `esp32s3cam_speed`.
3. Keep the camera still. It measures speed, then checks for 60 seconds that colours hold steady. Copy the output into `docs/results/camera-speed.md`.

If the monitor opens but stays blank, press the reset button on the board.

If the ESP32-CAM will not upload, hold the programmer's IO0 button, press reset, then try again.

## Test 2: talk to the robot (about 30 minutes)

### Install the Pixy2 library on your computer
1. Download the Arduino library from pixycam.com and add it in the Arduino IDE.
2. In `Documents/Arduino/libraries/Pixy2`, delete `ZumoBuzzer.cpp`, `ZumoBuzzer.h`, `ZumoMotors.cpp` and `ZumoMotors.h`. They drive a different robot and do not build for the UNO R4. A real Pixy2 needs this too.

### Load both boards
1. Camera: `pio run -e esp32cam_fake -t upload` (or `esp32s3cam_fake`).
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
| Off | No power, or the wrong program | 5V and GND wires; load `esp32cam_fake` again |
| Slow blink, once a second | Running, but hears nothing | OE and VA, then R4 pin 1 to B1 and A1 to pin 13 |
| Fast blink | Hears signals it cannot read | Both baud settings match; common GND |
| Steady | Answering | Pin 14 to A2, and B2 to R4 pin 0 |

## Test 3: teach a colour (about 10 minutes)

Do not use ducks yet. They are kept for the final test.

1. Put the camera on its programmer and run `pio run -e esp32cam -t upload -t monitor`. Press reset if nothing appears.
2. Face the camera at the scene. Join the Wi-Fi network it prints, then open `http://192.168.4.1`. The network has no internet, so choose to stay connected. It turns off after 60 seconds if nobody joins; press reset to bring it back.
3. The picture can take 15 seconds to start. Colours should look natural. This also checks the cold start.
4. Drag a box inside a strongly coloured object. A box labelled 1 should follow it as you move it.
5. Choose 2 and teach a second colour. If it says the colour also matches other places, note how many.
6. Try to teach a white or grey object. It should refuse and say why.
7. Press reset. After it restarts, both colours should still work.
8. Press **Done**, then read the frame rate in the serial monitor. Target: at least 15 fps.

## Test 4: the robot reads real detections (about 15 minutes)

1. Load the camera: `pio run -e esp32cam -t upload`. Teach a strong colour or two and press **Done**.
2. Wire it to the R4 as in test 2.
3. In the Arduino IDE, open **File > Examples > Pixy2 > ccc_i2c_uart**. Change the include to `Pixy2UART.h` and the object to `Pixy2UART pixy;`. Remove any I2C lines above them. Upload it.
4. Open the serial monitor at the speed the sketch uses. It should list a block for each taught object. `x` rises from 0 to 315 as the object moves right, and `y` rises from 0 to 207 as it moves down.
5. Pull the camera's 5V wire for 10 seconds, then reconnect it. The R4 should keep running, and blocks should return after about 20 seconds.

## Test 5: find a line (about 10 minutes)

You need dark tape on a light floor or paper, 1 to 2 cm wide.

1. With the camera on USB, open the setup page and press **Dark line**.
2. Hold the camera about 15 cm up, tilted down, so the tape runs from the bottom of the picture upwards. A blue line should cover the tape, with a dot at the far end.
3. Move sideways and tilt. The blue line should stay on the tape.
4. Try a gentle curve, a shadow across the tape, and plain floor. Plain floor should say **No line**.
5. Press **Done** and note the fps in the serial monitor. It returns to colour mode until the robot asks for lines.

`examples/line_follow` drives a robot from this. Fill in its two motor functions first.

## What to send back
The numbers each test asks for, plus anything that did not behave as described.
