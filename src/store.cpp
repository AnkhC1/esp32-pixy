#include "store.h"
#include <Preferences.h>

namespace {
constexpr uint32_t kFormat = 2;  // change whenever Signature or the camera's colour settings change
struct Saved { uint32_t format; Signature sigs[kSignatures]; };
}  // namespace

void loadSignatures(Signature (&sigs)[kSignatures]) {
  for (Signature& s : sigs) s = Signature();
  Preferences p;
  if (!p.begin("pixy", true)) return;
  Saved saved;
  const bool ok = p.getBytesLength("sigs") == sizeof saved && p.getBytes("sigs", &saved, sizeof saved) == sizeof saved;
  p.end();
  if (!ok || saved.format != kFormat) return;
  for (int i = 0; i < kSignatures; ++i) sigs[i] = saved.sigs[i];
}

bool saveSignatures(const Signature (&sigs)[kSignatures]) {
  Preferences p;
  if (!p.begin("pixy", false)) return false;
  Saved saved;
  saved.format = kFormat;
  for (int i = 0; i < kSignatures; ++i) saved.sigs[i] = sigs[i];
  const bool ok = p.putBytes("sigs", &saved, sizeof saved) == sizeof saved;
  p.end();
  return ok;
}
