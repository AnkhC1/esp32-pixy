# Wiring: ESP32-CAM to UNO R4

Unplug everything first. The two boards use different voltages, so the signal wires must go through a level shifter. These are the pins on a TXS0108E module.

| Level shifter | Connect to |
|---|---|
| VA | ESP32-CAM **3V3** |
| OE | ESP32-CAM **3V3** as well (join it to VA) |
| VB | R4 **5V** |
| GND | R4 GND and ESP32-CAM GND |
| A1 | ESP32-CAM **13** |
| B1 | R4 **1** (TX) |
| A2 | ESP32-CAM **14** |
| B2 | R4 **0** (RX) |

Also connect R4 **5V** to ESP32-CAM **5V**.

- Use the ESP32-CAM GND next to its 5V pin. A pin marked GND/R is a reset on some boards.
- Leave the ESP32-CAM's **VCC** pin and SD card slot empty.
- Never connect R4 pin 1 straight to the ESP32-CAM.
- Keep the signal wires under about 15 cm.

## Power

The ESP32-CAM needs about 4.7 V or more on its 5V pin while it is running. Measured there on one robot, with the camera powered from the R4's 5V pin:

| R4 powered by | ESP32-CAM 5V pin | Camera |
|---|---|---|
| Laptop USB only | 4.3 to 4.45 V | Fails: no Wi-Fi, and the sketch prints `error: no response` |
| 9 V battery in the barrel jack | 4.7 to 4.8 V | Works |

The motors ran from their own 6 V pack.

- Run the robot from its battery. To read the serial monitor, switch the battery on first and then plug in USB as well, with the wheels off the ground.
- Keep the 5V and GND wires to the camera short, and avoid thin or loose jumpers.
- A small 9 V battery will not last long. If the camera starts failing after working, change the battery first.

## The red light on the back

| Light | Meaning | Check |
|---|---|---|
| Off | No power | 5V and GND |
| Slow blink | Running, hears nothing | OE and VA, then R4 1 to B1 and A1 to 13. The robot's program must be running |
| Fast blink | Hears signals it cannot read | GND shared by all three boards, short wires |
| Steady | Answering the robot | If the robot still gets nothing: 14 to A2, and B2 to R4 0 |
