# Code review before the first merge, 22 December 2026

An independent review found no critical faults. Fixed before merging, each with a test where it could run on a computer:

- A line preview left open could tell a robot "no line" when it was following the other kind of line.
- Teaching could report success while matching the whole picture.
- Glare at the bottom of the picture could make it jump to another line.
- A colour sketch got nothing if the sketch before it followed a line.
- The Colours button showed nothing while the robot was in line mode.
- Every board used the same Wi-Fi channel.

## Known limits, not fixed

- Some very dark objects with a slight tint can be taught, though they will not be reliable.
- A narrow shadow with bright floor on both sides counts as a line.
- With two phones on one setup page, a picture loaded by one can replace the picture the other is teaching from.
- If the camera chip itself stops, the robot gets errors, and the board must be restarted.
