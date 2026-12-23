#pragma once
#include <results.h>
#include <signatures.h>

// Runs the camera and detection in the background on core 1.
bool visionBegin();                  // false if the camera or memory is missing
Results visionLatest();              // safe to call from any task
void visionSetMode(Mode m);          // what the robot asked for
void visionSetWhiteLine(bool white);
// Shows a mode on the setup page without changing what the robot asked for.
// While the two differ the robot gets errors, never results it did not ask for.
void visionPreview(Mode m, bool white);
void visionEndPreview();
void visionSetSignatures(const Signature (&sigs)[kSignatures]);

// Copies the next image and the results found in that same image.
// `pixels` must hold kColorWidth * kColorHeight * 2 bytes.
bool visionSnapshot(uint8_t* pixels, Results& results);

// Settles and locks exposure and colour. See cameraLock.
float visionLock();
