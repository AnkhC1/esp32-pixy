# Quick start

A camera that finds coloured objects or follows a line, and works with the Pixy2 Arduino library.

## 1. Install the library (once per computer)

1. Download the **Pixy2** Arduino library from pixycam.com. The library for the original Pixy does not work.
2. In the Arduino IDE: **Sketch > Include Library > Add .ZIP Library**.
3. In `Documents/Arduino/libraries/Pixy2`, delete `ZumoBuzzer.cpp`, `ZumoBuzzer.h`, `ZumoMotors.cpp` and `ZumoMotors.h`. They do not build for the UNO R4.

## 2. Teach a colour

1. Power the camera and point it at the place where the robot will work. It sets itself for the light it sees when it starts, so do not stand in front of it.
2. Within 60 seconds, join the Wi-Fi network `PixyESP-XXXX`. The password is `pixy-` followed by the same four characters.
3. Open `http://192.168.4.1`. The picture can take 15 seconds.
4. Choose a number, then drag a box inside the object.
5. Press **Done**. Colours are saved when the power is off.

**Pick bright, solid colours.** White, grey, black and pale colours do not work well. Two objects of the same colour that nearly touch count as one.

If the light changes a lot, restart the camera so that it adjusts.

## 3. Wire it to the robot

See [wiring.md](wiring.md).

## 4. Read it from your sketch

```cpp
#include <Pixy2UART.h>
Pixy2UART pixy;

void setup() {
  Serial.begin(115200);
  while (pixy.init() < 0) delay(500);   // the camera needs time to start
  pixy.changeProg("color");             // in case the last sketch followed a line
}

void loop() {
  if (pixy.ccc.getBlocks() > 0) {
    Serial.print("x ");
    Serial.print(pixy.ccc.blocks[0].m_x);          // 0 left, 315 right
    Serial.print("  width ");
    Serial.println(pixy.ccc.blocks[0].m_width);    // bigger means closer
  }
}
```

Blocks are sorted largest first. `getBlocks()` waits for the next picture, so the loop runs about 20 times a second. It also clears the old list, so copy any value you want to keep into your own variable.

**Examples**, for the SnappyXO Motor Shield (install **SnappyXOShield** 0.4.0 or later from the Library Manager):
- `examples/follow_object` drives to an object and stops when its box is tall enough.
- `examples/motor_check` runs each motor alone. Try it first if the robot drives oddly.
- `examples/line_follow` follows a line. A narrow shadow, such as a table leg's, can look like a line.

**Already have Pixy2 code?** Change `#include <Pixy2.h>` to `#include <Pixy2UART.h>`, and `Pixy2 pixy;` to `Pixy2UART pixy;`. If your sketch does not call `changeProg`, add `pixy.changeProg("color");` after `init()`. Uploading a sketch does not restart the camera, so it stays in the mode the last sketch chose. Distances and steering will need adjusting, because the lens is different.

**Not supported:** junctions, barcodes, colour codes, pan/tilt and raw video.

## Loading the camera program

Only needed if the camera does not have it yet. Put the ESP32-CAM on its programmer, install [PlatformIO](https://platformio.org/install), then in this folder run `pio run -e esp32cam -t upload`.
