#include "setup_page.h"
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <tune.h>
#include "lamp.h"
#include "page.h"
#include "store.h"
#include "vision_task.h"

namespace {
constexpr size_t kImageBytes = kColorWidth * kColorHeight * 2;
constexpr uint32_t kIdleMs = 60000;
constexpr uint32_t kPreviewMs = 3000;  // a preview ends this long after the last picture

WebServer server(80);
uint8_t* image = nullptr;  // the last picture sent, which is the one being taught from
Results shown;             // what was found in that picture
bool haveImage = false, running = false, stopSoon = false;
uint32_t busyMs = 0, viewedMs = 0;
Signature sigs[kSignatures];
uint8_t* scratch = nullptr;  // colour table for trying out tolerances
BlobFinder finder;

void text(int code, const char* words) { server.send(code, "text/plain", words); }

void sendFrame() {
  viewedMs = millis();
  haveImage = visionSnapshot(image, shown);
  if (!haveImage) return text(503, "No image yet");
  uint8_t* jpg = nullptr;
  size_t size = 0;
  if (!fmt2jpg(image, kImageBytes, kColorWidth, kColorHeight, PIXFORMAT_RGB565, 80, &jpg, &size))
    return text(500, "Could not compress the image");
  server.setContentLength(size);
  server.send(200, "image/jpeg", "");
  server.client().write(jpg, size);
  free(jpg);
}

void sendState() {
  char part[80];
  snprintf(part, sizeof part, "{\"fps\":%u,\"mode\":\"%s\",\"blocks\":[", shown.fps, shown.mode == Mode::Color ? "colour" : "line");
  String out = part;
  for (int i = 0; i < shown.blockCount; ++i) {
    const Block& b = shown.blocks[i];
    snprintf(part, sizeof part, "%s[%u,%u,%u,%u,%u,%u]", i ? "," : "", b.signature, b.x, b.y, b.width, b.height, b.index);
    out += part;
  }
  out += "],\"used\":[";
  for (int i = 0; i < kSignatures; ++i) {
    if (i) out += ",";
    out += sigs[i].used ? "true" : "false";
  }
  out += "],\"tol\":[";
  for (int i = 0; i < kSignatures; ++i) {
    snprintf(part, sizeof part, "%s%u", i ? "," : "", sigs[i].tolerance);
    out += part;
  }
  snprintf(part, sizeof part, "],\"lamp\":%d", lampPercent());
  out += part;
  if (shown.hasLine) {
    snprintf(part, sizeof part, ",\"line\":[%u,%u,%u,%u]", shown.line.x0, shown.line.y0, shown.line.x1, shown.line.y1);
    out += part;
  }
  out += "}";
  server.send(200, "application/json", out);
}

int number(const char* name) { return server.arg(name).toInt(); }

void saveAndUse(const char* done) {
  visionSetSignatures(sigs);
  text(200, saveSignatures(sigs) ? done : "It works now, but could not be saved. It will be lost at power-off.");
}

void doTeach() {
  const int sig = number("sig");
  if (sig < 1 || sig > kSignatures || !haveImage) return text(400, "Not ready. Try again.");
  const FrameView view = {image, kColorWidth, kColorHeight, kColorWidth * 2};
  const int x = number("x"), y = number("y"), w = number("w"), h = number("h");
  Signature& s = sigs[sig - 1];
  switch (teach(view, x, y, w, h, 12, s)) {
    case TeachResult::Ok: {
      const Tuned t = tuneTolerance(view, x, y, w, h, s, scratch, finder);
      s.tolerance = t.tolerance;
      if (t.spreads)
        return saveAndUse("Learned and saved, but it is hard to tell apart from what is around it. "
                          "Use a plainer background or a stronger colour.");
      if (t.elsewhere == 0) return saveAndUse("Colour learned and saved.");
      char words[180];
      snprintf(words, sizeof words, "Learned and saved, but it also matches %d other place%s in the picture. "
               "If those are not the same kind of object, use a stronger colour or a plainer background.",
               t.elsewhere, t.elsewhere == 1 ? "" : "s");
      return saveAndUse(words);
    }
    case TeachResult::NotColorful: return text(200, "Not learned: that is too close to white, grey or black. Use a stronger colour.");
    case TeachResult::TooDark: return text(200, "Not learned: too dark. Add light or move closer.");
    case TeachResult::TooBright: return text(200, "Not learned: too pale or too brightly lit. Use a stronger colour, or tilt it away from the light.");
    case TeachResult::BoxTooSmall: return text(200, "Not learned: the box is too small. Move closer or draw a bigger one.");
  }
}

void doView() {
  const int view = number("view");  // 0 colours, 1 dark line, 2 light line
  visionPreview(view == 0 ? Mode::Color : Mode::Line, view == 2);
  viewedMs = millis();
  text(200, view == 0 ? "Showing colours." : "Looking for a line. It should run from the bottom of the picture upwards.");
}

void doTolerance() {
  const int sig = number("sig");
  if (sig < 1 || sig > kSignatures || !sigs[sig - 1].used) return text(400, "Teach this colour first.");
  sigs[sig - 1].tolerance = constrain(number("value"), 0, 40);
  saveAndUse("Tolerance changed.");
}

void doClear() {
  const int sig = number("sig");
  if (sig < 1 || sig > kSignatures) return text(400, "Unknown colour number");
  sigs[sig - 1] = Signature();
  saveAndUse("Colour cleared.");
}

void doLock() {
  char words[120];
  const float seconds = visionLock();
  viewedMs = millis();
  if (seconds >= 0) snprintf(words, sizeof words, "Locked. Colours settled in %.1f seconds.", seconds);
  else snprintf(words, sizeof words, "Locked, but the colours were still changing. Try again.");
  text(200, words);
}

void doLamp() {
  if (lampPercent() < 0) return text(400, "This board has no lamp.");
  const bool kept = lampSet(number("value"));
  const float seconds = visionLock();  // the old lock was for different light
  viewedMs = millis();
  char words[160];
  snprintf(words, sizeof words, "Lamp at %d%%%s. %s Teach colours again if they no longer match.", lampPercent(),
           kept ? "" : ", but not saved", seconds >= 0 ? "Locked to the new light." : "Colours were still changing: press Lock.");
  text(200, words);
}

void stop() {
  visionEndPreview();
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  running = false;
  Serial.println("Setup Wi-Fi is off. Reset the board to use it again.");
}
}  // namespace

void setupPageBegin(const Signature (&saved)[kSignatures]) {
  for (int i = 0; i < kSignatures; ++i) sigs[i] = saved[i];
  image = (uint8_t*)ps_malloc(kImageBytes);
  scratch = (uint8_t*)ps_malloc(kTableSize);
  if (!image || !scratch) { Serial.println("No PSRAM for the setup page."); return; }

  const uint64_t mac = ESP.getEfuseMac();
  const unsigned a = (mac >> 32) & 0xFF, b = (mac >> 40) & 0xFF;
  char name[16], password[16];
  snprintf(name, sizeof name, "PixyESP-%02X%02X", a, b);
  snprintf(password, sizeof password, "pixy-%02X%02X", a, b);
  WiFi.mode(WIFI_AP);
  // Spread a room full of boards over the three channels that do not overlap.
  const int channels[] = {1, 6, 11};
  if (!WiFi.softAP(name, password, channels[b % 3])) { Serial.println("Could not start Wi-Fi."); return; }

  server.on("/", HTTP_GET, [] {
    visionEndPreview();  // a fresh page starts without one
    server.send(200, "text/html", kPage);
  });
  server.on("/frame.jpg", HTTP_GET, sendFrame);
  server.on("/state", HTTP_GET, sendState);
  server.on("/teach", HTTP_POST, doTeach);
  server.on("/view", HTTP_POST, doView);
  server.on("/tolerance", HTTP_POST, doTolerance);
  server.on("/clear", HTTP_POST, doClear);
  server.on("/lamp", HTTP_POST, doLamp);
  server.on("/lock", HTTP_POST, doLock);
  server.on("/done", HTTP_POST, [] {
    text(200, "Wi-Fi is off. Your colours are saved. Reset the board to open this page again.");
    stopSoon = true;
  });
  server.begin();
  running = true;
  busyMs = millis();
  Serial.printf("Wi-Fi name: %s\nPassword:   %s\nThen open:  http://192.168.4.1\n", name, password);
}

void setupPageUpdate() {
  if (!running) return;
  server.handleClient();
  if (WiFi.softAPgetStationNum() > 0) busyMs = millis();
  if (millis() - viewedMs > kPreviewMs) visionEndPreview();  // the page was closed
  if (stopSoon) {
    delay(500);  // let the reply reach the page
    stop();
  } else if (millis() - busyMs > kIdleMs) {
    stop();
  }
}
