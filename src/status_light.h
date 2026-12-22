#pragma once
// Slow blink: running, but nothing heard from the robot.
// Fast blink: signals arrive but make no sense. Steady: answering requests.
void statusLightBegin();
void statusLightUpdate();  // call often; never waits
