# Driving a robot

## Follow an object, 27 December 2026

SnappyXO robot, UNO R4 WiFi, shield v2, ESP32-CAM, `examples/follow_object`. The object was a red bin lid. Judged from a phone video and a recording of the setup page, sampled once a second for 35 seconds.

| Check | Result |
|---|---|
| Drives across the room to the lid | **Passed** |
| Follows it when moved by hand | **Passed** |
| Stops near it | **Passed**: box about 94 high at rest, with `STOP_HEIGHT` 90 |
| Lid found | 30 of 35 samples |
| False matches | 0 of 35, with maroon chairs and a brown box in view |

The 5 misses were one blurred picture as the robot moved off, and one stretch of about 4 seconds when the lid was out of view behind a foot. The setup page was open, so detection ran at 10 to 20 fps instead of a steady 20.

**Lighting matters.** Range was poor until the camera was locked with a clear view of the driving area. It locks at power-up, so start it with nobody standing in front.

**Fault found on the way:** with the object centred, only the left wheel turned. The motors matched when tested alone (`examples/motor_check`; both start at about 60). The sketch was changed to use a fixed picture centre instead of the width the library reads at start-up, and that fixed it. A lost width gives the same symptoms in simulation, but the robot has only been seen reporting the correct 316, so **the original cause is not confirmed**. The likely cause is low voltage: the robot was on USB power at the time, where the camera was later measured at a borderline 4.3 to 4.45 V. The new sketch also ran on USB, so it works either way.

## Follow a line

Not driven yet.
