#pragma once
// The bright white LED on the ESP32-CAM, dimmed with PWM.

void lampBegin();            // turns on at the saved brightness. Call before the camera locks.
int lampPercent();           // saved brightness, 0-100, or -1 if this board has no lamp
bool lampSet(int percent);   // changes and saves it. Lock the exposure again afterwards.
void lampFromRobot(bool on); // the Pixy2 setLamp command: off, or the saved brightness (full if none)
