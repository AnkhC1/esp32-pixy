# esp32-pixy design

## Why
A Pixy2 costs about $75, too much to give one to each of about 30 teams per cohort. This project provides the parts of a Pixy2 the class needs on an ESP32 camera board. Collecting ducks is the final check, not the target: nothing may be tuned to ducks.

## Goals
- Detect up to seven taught colours and report them as Pixy2 blocks.
- Follow one line and report it as a Pixy2 vector.
- Work with the official Pixy2 Arduino library over serial, with two changed lines in the robot sketch.
- Let a student teach a colour from a phone or laptop without installing anything.

## Not included
Junctions, barcodes, colour codes, pan/tilt, raw video over serial, SPI, and (for now) I2C.

## What would make it a failure
- A robot freezing because the camera stopped.
- Only working on the objects or lighting it was developed with.
- Thirty boards crowding the classroom Wi-Fi.

## Approaches considered
1. **Pixy2 protocol over serial (chosen).** The Arduino library already exists. The cost is matching its messages exactly.
2. **Our own protocol.** Easier to debug, but we would own a library and its docs, and existing code would need rewriting. This is the fallback if the fake-data test fails.
3. **Exact drop-in over SPI.** Needs near-instant replies while images are processed. Too hard for the two lines it saves.
4. **Stream to a laptop.** Too much Wi-Fi traffic for 30 teams, and every robot depends on a laptop.

## Behaviour
**Hardware.** Two boards are supported: AI-Thinker ESP32-CAM and ESP32-S3-CAM (ESP32-S3-EYE camera pinout). Measurements decide which one to recommend. The UNO R4 uses 5 V signals, so a two-way level shifter is required.

**Image.** 320x240 RGB565, centre-cropped to 316x208 so coordinates match the Pixy2 exactly. Exposure, gain and white balance settle at start-up, then lock; the setup page can relock them.

**Colour mode (default at power-up).** Pixels are matched on brightness-normalised colour, grouped into blobs, filtered by size and reported largest first, with a tracking index and age. At most 18 blocks fit in one reply. Objects with little colour (black, white, grey) cannot be taught, and the page says so.

**Line mode.** The image is averaged down to 79x52, the Pixy2's own line resolution. The tracer starts near the bottom, works upward, and reports a vector from the near end `(x0,y0)` to the far end `(x1,y1)`. Dark-on-light is the default; the library's white-line flag reverses it. It reports nothing when unsure. Lines running nearly sideways across the image are not detected.

**One mode at a time**, selected with `changeProg()`.

**Setup.** At power-up the board opens its own Wi-Fi network, `PixyESP-XXXX`, for 60 seconds. It stays up while someone is connected and switches off when they press Done, or 60 seconds after the last one leaves. The page has a live view, drag-a-box teaching for signatures 1-7, a tolerance slider, a line preview, and the frame rate. Signatures survive a reboot.

**When something fails.** If the camera produces no frame for 500 ms, requests get an error reply rather than "busy", because the library retries "busy" forever.

## Acceptance
| Check | Target |
|---|---|
| Colour mode, Wi-Fi off | at least 15 fps |
| Line mode, Wi-Fi off | at least 15 fps |
| Compatibility | official `ccc_i2c_uart`, `line_hello_world` and `line_get_all` run over serial |
| Line following | 10 laps of straights and gentle curves |
| Generality | tuned without ducks, then tested on ducks once |

The 15 fps targets are estimates until Task 1 measures the boards.
