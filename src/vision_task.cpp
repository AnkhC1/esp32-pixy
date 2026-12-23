#include "vision_task.h"
#include <Arduino.h>
#include <blobs.h>
#include <line_finder.h>
#include <tracker.h>
#include "camera.h"

namespace {
constexpr int kMinArea = 40;  // pixels

SemaphoreHandle_t mutex;     // guards everything in this group
Results latest;
Signature signatures[kSignatures];
bool signaturesChanged = true;
Mode mode = Mode::Color, previewMode = Mode::Color;
bool whiteLine = false, previewWhite = false, previewing = false;
uint8_t* snapshotTo = nullptr;
Results* snapshotResults = nullptr;
bool lockWanted = false;
float lockSeconds = 0;

SemaphoreHandle_t snapshotDone, lockDone;
uint8_t* table;
BlobFinder finder;
Tracker tracker;
LineFinder lines;

struct Guard {
  Guard() { xSemaphoreTake(mutex, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(mutex); }
};

void visionTask(void*) {
  uint32_t frameId = 0, windowStart = millis();
  int windowFrames = 0;
  uint8_t fps = 0;
  Mode lastMode = Mode::Color;
  for (;;) {
    bool lockNow, rebuild;
    Mode now;
    bool white;
    static Signature sigs[kSignatures];
    {
      Guard g;
      lockNow = lockWanted;
      lockWanted = false;
      rebuild = signaturesChanged;
      signaturesChanged = false;
      if (rebuild) for (int i = 0; i < kSignatures; ++i) sigs[i] = signatures[i];
      now = previewing ? previewMode : mode;
      white = previewing ? previewWhite : whiteLine;
    }
    if (rebuild) { buildTable(sigs, table); tracker.reset(); }
    if (lockNow) {
      const float seconds = cameraLock();
      { Guard g; lockSeconds = seconds; }
      xSemaphoreGive(lockDone);
    }
    if (now != lastMode) { tracker.reset(); lines.reset(); lastMode = now; }

    camera_fb_t* fb = cameraGrab();
    if (!fb) continue;  // results go stale, and the robot is told so
    static Results r;
    r = Results();
    r.mode = now;
    r.capturedMs = millis();
    const FrameView view = cameraCrop(fb);
    if (now == Mode::Color) {
      r.blockCount = finder.find(view, table, kMinArea, r.blocks, kMaxBlocks);
      tracker.update(r.blocks, r.blockCount);
    } else {
      r.hasLine = lines.find(view, white, r.line);
    }
    if (++windowFrames == 20) {
      const uint32_t t = millis();
      fps = (uint8_t)((20000 + (t - windowStart) / 2) / (t - windowStart));
      windowStart = t;
      windowFrames = 0;
    }
    r.fps = fps;
    r.frameId = ++frameId;

    uint8_t* copyTo;
    Results* copyResults;
    {
      Guard g;
      // Only what the robot asked for. Checked now, because it may have just changed.
      if (now == mode && (now == Mode::Color || white == whiteLine)) latest = r;
      copyTo = snapshotTo;
      copyResults = snapshotResults;
      snapshotTo = nullptr;
    }
    if (copyTo) {  // outside the lock, so replies to the robot are not held up
      for (int y = 0; y < view.height; ++y)
        memcpy(copyTo + y * view.width * 2, view.data + y * view.stride, view.width * 2);
      *copyResults = r;
    }
    cameraRelease(fb);
    if (copyTo) xSemaphoreGive(snapshotDone);
  }
}
}  // namespace

bool visionBegin() {
  table = (uint8_t*)heap_caps_malloc(kTableSize, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  mutex = xSemaphoreCreateMutex();
  snapshotDone = xSemaphoreCreateBinary();
  lockDone = xSemaphoreCreateBinary();
  if (!table || !mutex || !snapshotDone || !lockDone || !cameraBegin()) return false;
  lockWanted = true;  // lock to the first scene it sees
  return xTaskCreatePinnedToCore(visionTask, "vision", 8192, nullptr, 2, nullptr, 1) == pdPASS;
}

Results visionLatest() {
  if (!mutex) return Results();
  Guard g;
  return latest;
}

void visionSetMode(Mode m) {
  if (!mutex) return;
  Guard g;
  mode = m;
}

void visionSetWhiteLine(bool white) {
  if (!mutex) return;
  Guard g;
  whiteLine = white;
}

void visionPreview(Mode m, bool white) {
  Guard g;
  previewing = true;
  previewMode = m;
  previewWhite = white;
}

void visionEndPreview() {
  if (!mutex) return;
  Guard g;
  previewing = false;
}

void visionSetSignatures(const Signature (&sigs)[kSignatures]) {
  Guard g;
  for (int i = 0; i < kSignatures; ++i) signatures[i] = sigs[i];
  signaturesChanged = true;
}

bool visionSnapshot(uint8_t* pixels, Results& results) {
  xSemaphoreTake(snapshotDone, 0);  // clear a late one
  {
    Guard g;
    snapshotTo = pixels;
    snapshotResults = &results;
  }
  if (xSemaphoreTake(snapshotDone, pdMS_TO_TICKS(1000)) == pdTRUE) return true;
  {
    Guard g;
    if (snapshotTo) {  // not started: cancel it
      snapshotTo = nullptr;
      return false;
    }
  }
  return xSemaphoreTake(snapshotDone, pdMS_TO_TICKS(1000)) == pdTRUE;  // copying right now
}

float visionLock() {
  xSemaphoreTake(lockDone, 0);
  { Guard g; lockWanted = true; }
  if (xSemaphoreTake(lockDone, pdMS_TO_TICKS(25000)) != pdTRUE) return -1;
  Guard g;
  return lockSeconds;
}
