# Colour detection

## First run on the camera, 22 December 2026 (ESP32-CAM, no ducks used)

| Check | Result |
|---|---|
| Frame rate, page closed | **20 fps**, steady (target 15) |
| Frame rate, page open | 11 to 13 fps |
| Colours from a cold start | natural, no purple cast |
| Red bin lid | found reliably, no false matches in the best view |
| Navy box | found, plus 5 or more false matches on a black screen |
| Pale yellow handle | found, plus about 17 false matches on grey plastic |

## What changed because of it

The camera images were recovered from the screenshots and used to measure each fix.

- **Navy:** sensor noise in near-black areas counted as blue. The darkest brightness that can match went from 16 to 24. False matches in that image fell from 6 to 0, with 99% of the taught area still matched.
- **Pale yellow:** too close to grey for any cutoff to separate cleanly. The board now picks the tolerance itself by checking the rest of the picture, and warns when a colour also matches elsewhere.
- **Sensor settings:** exposure target one step lower and saturation at maximum, so colours are less washed out. The second run below shows the effect.
- Tolerance now adjusts a colour that is already taught, without teaching it again.

## Second run, same day

- **Red and navy:** each found as one block, with no false matches seen, beside the same black screen.
- **Pale yellow:** no false matches at tolerance 0, but the handle split into four pieces.
- **Change:** pieces of the same colour within 4 pixels now count as one block. Two objects of the same colour that nearly touch will also be reported as one.
