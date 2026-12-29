# Quick start

A camera that finds coloured objects or follows a line, and works with the Pixy2 Arduino library.

You need a camera board with the program already on it ([how to load it](#loading-the-camera-program)), an Arduino UNO R4 WiFi, a TXS0108E level shifter, a battery for the R4, and a phone or laptop with Wi-Fi.

## 1. Install the library (once per computer)

1. Download the **Pixy2** Arduino library from pixycam.com. The library for the original Pixy does not work.
2. In the Arduino IDE: **Sketch > Include Library > Add .ZIP Library**. Do not unzip it first.
3. Open the `Pixy2` folder inside your Arduino `libraries` folder. **File > Preferences** shows where that is; it is often `Documents/Arduino/libraries`.
4. Delete `ZumoBuzzer.cpp`, `ZumoBuzzer.h`, `ZumoMotors.cpp` and `ZumoMotors.h`. They do not build for the UNO R4.

## 2. Wire it

Follow [wiring.md](wiring.md). The ESP32-CAM has no USB port of its own, so it gets its power from the R4. Use the R4's battery: USB alone may not be enough.

## 3. Teach a colour

1. Point the camera at the place where the robot will work, then switch the battery on. The camera sets itself for the light it sees as it starts, so do not stand in front of it.
2. Within 60 seconds, join the Wi-Fi network `PixyESP-XXXX`. The password is `pixy-` followed by the same four characters. The network has no internet, so choose to stay connected if asked.
3. Open `http://192.168.4.1`. The picture can take 15 seconds.
4. Choose a number from 1 to 7, then drag a box inside the object. A labelled box should now follow the object.
5. Press **Done**. Colours are saved when the power is off. To open the page again, restart the camera.

**Choosing objects.** Bright, solid colours work best. White, grey, black and pale colours do not work well. Two objects of the same colour that nearly touch count as one.

**If it misses parts of the object, or loses it as it turns,** raise the tolerance slider. **If it matches the background,** lower it, or use a stronger colour. The camera picks a starting value when you teach a colour.

**If the light changes,** restart the camera, or press **Lock to this lighting** with a clear view.

**The lamp** slider sets the white LED's brightness, and the camera then locks to the new light. It is saved and comes on before the camera locks at power-up. It helps most within about 60 cm, such as for line following, and does little for distant objects. It uses extra power and can get hot, so use the lowest setting that helps. Do not look straight at it.

**Before driving,** press **Done** or close the page. With it open, the camera drops from 20 pictures a second to between 10 and 20.

## 4. Read colours from a sketch

```cpp
#include <Pixy2UART.h>
Pixy2UART pixy;

void setup() {
  Serial.begin(115200);
  while (pixy.init() < 0) delay(500);   // the camera needs time to start
  pixy.changeProg("color");             // in case the last sketch followed a line
}

void loop() {
  int count = pixy.ccc.getBlocks();
  for (int i = 0; i < count; i++) {
    Serial.print("colour ");
    Serial.print(pixy.ccc.blocks[i].m_signature);
    Serial.print("  x ");
    Serial.print(pixy.ccc.blocks[i].m_x);
    Serial.print("  y ");
    Serial.print(pixy.ccc.blocks[i].m_y);
    Serial.print("  width ");
    Serial.print(pixy.ccc.blocks[i].m_width);
    Serial.print("  height ");
    Serial.println(pixy.ccc.blocks[i].m_height);
  }
}
```

| Value | Meaning |
|---|---|
| `m_signature` | the number the colour was taught as, 1 to 7 |
| `m_x`, `m_y` | centre of the object. `x` runs from 0 (left) to 315 (right), `y` from 0 (top) to 207 (bottom) |
| `m_width`, `m_height` | size of its box in pixels. Bigger usually means closer |
| `m_index` | stays the same while the camera keeps seeing the same object |
| `m_age` | pictures it has been seen for, up to 255 |

- `getBlocks()` returns how many objects were found: 0 for none, or a negative number if the camera has a problem. Check it before reading `blocks[0]`.
- Objects are sorted largest first.
- It waits for the next picture, so the loop runs about 20 times a second.
- It clears the old list each time, so copy any value you want to keep into your own variable.
- To ask for one colour only, use `pixy.ccc.getBlocks(true, CCC_SIG1)`. For two, use `CCC_SIG1 | CCC_SIG2`.
- An object partly out of the picture has a smaller box, which can look like one that is farther away.

## 5. Read a line from a sketch

Use tape about 1 to 2 cm wide, dark on a light floor or the reverse. Tilt the camera down so that the line runs from the bottom of the picture upwards. The setup page's **Dark line** and **Light line** buttons show what the camera finds.

```cpp
#include <Pixy2UART.h>
Pixy2UART pixy;

void setup() {
  Serial.begin(115200);
  while (pixy.init() < 0) delay(500);
  pixy.changeProg("line");
  pixy.line.setMode(0);                 // LINE_MODE_WHITE_LINE for a light line on a dark floor
}

void loop() {
  int result = pixy.line.getMainFeatures();
  if (result > 0 && (result & LINE_VECTOR)) {
    Serial.print("near end x ");
    Serial.print(pixy.line.vectors->m_x0);
    Serial.print("  far end x ");
    Serial.println(pixy.line.vectors->m_x1);
  }
}
```

- The near end is `m_x0`, `m_y0` and the far end is `m_x1`, `m_y1`.
- **Line mode uses a smaller picture:** `x` runs from 0 to 78 with the middle at 39, and `y` from 0 (top) to 51 (bottom).
- If the camera restarts, it wakes up in colour mode, so call `changeProg("line")` again.
- A narrow shadow, such as a table leg's, can look like a line.

## Using existing Pixy2 code

1. Change `#include <Pixy2.h>` to `#include <Pixy2UART.h>`, and `Pixy2 pixy;` to `Pixy2UART pixy;`.
2. If the sketch does not call `changeProg`, add `pixy.changeProg("color");` after `init()`. Uploading a sketch does not restart the camera, so it stays in the mode the last sketch chose.
3. Adjust distances and steering, because the lens is different.

**Not supported:** junctions, barcodes, colour codes, pan/tilt and raw video.

## Example sketches

For the SnappyXO Motor Shield. Install **SnappyXOShield** 0.4.0 or later from the Library Manager, and set `V2` or `V3` near the top of each sketch.

- `examples/motor_check` runs each motor alone. Try it first if the robot drives oddly.
- `examples/follow_object` drives to an object and stops when its box is tall enough.
- `examples/line_follow` follows a line. It has not been driven on a robot yet.

Do the first run with the wheels off the ground.

## Troubleshooting

| What you see | Check |
|---|---|
| Sketch does not build, with errors about `Zumo` | Delete the four files in step 1 |
| `PixyESP` network never appears | Battery on, not just USB. Restart the camera and join within 60 seconds. Then check its ribbon cable |
| `error: no response`, or `init()` keeps failing | Battery charged, then the wiring. The [red light](wiring.md#the-red-light-on-the-back) shows which part |
| `getBlocks()` always returns a negative number | The camera is still in line mode: call `changeProg("color")`. If it still fails, restart the camera |
| Nothing found, or only up close | Light. Restart the camera with a clear view, then teach the colour again |
| Finds things in the background | Lower the tolerance, or use a stronger colour |
| Works, then stops after a while | Battery level, then loose 5V and GND wires |
| Serial monitor shows nothing | Speed set to 115200, and the right port under **Tools > Port** |
| Robot turns the wrong way or one wheel is weak | Run `examples/motor_check` |

## Loading the camera program

Only needed if the camera does not have it yet.

1. Install [PlatformIO](https://platformio.org/install).
2. Put the ESP32-CAM on its programmer and connect it with a USB cable that carries data.
3. In this folder, run `pio run -e esp32cam -t upload`.

If it stops at "Connecting...", hold the programmer's IO0 button and press reset.
