// Live view over the board's own Wi-Fi, for aiming the camera and checking images.
// The full setup page (Task 8) will grow from this.
#ifdef APP_CAMERA_VIEW
#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <results.h>
#include "board_pins.h"
#include "camera.h"

static WebServer server(80);
static uint8_t* cropped;
static ColorAverage whole, box;  // from the last image sent
static constexpr size_t kCroppedBytes = kColorWidth * kColorHeight * 2;

static const char kPage[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Camera view</title>
<style>body{font:16px system-ui,sans-serif;margin:16px;max-width:660px}
.v{position:relative}.v img{width:100%;display:block;background:#ddd;aspect-ratio:316/208}
.v i{position:absolute;left:37%;top:36%;width:26%;height:28%;border:2px dashed #000;outline:2px dashed #fff}
button{font:inherit;padding:10px 14px;margin:4px 4px 4px 0;min-height:44px}</style>
<h1>Camera view</h1><div class="v"><img id="im" alt="Live camera image"><i></i></div>
<p id="m">Mode: new lock</p>
<button data-h="auto">1. Automatic (not locked)</button><button data-h="old">2. Old lock</button><button data-h="new">3. New lock</button>
<p>Optional: fill the dashed box with white paper, press the button below, take the paper away, then press 3 again.</p>
<button data-h="card">4. Balance on white paper</button><p id="s">Connecting...</p>
<script>
const $=q=>document.querySelector(q),im=$('#im'),s=$('#s'),m=$('#m'),bs=[...document.querySelectorAll('button')];
const wait=ms=>new Promise(r=>setTimeout(r,ms));let next=null;
bs.forEach(b=>b.onclick=()=>{next=b;bs.forEach(x=>x.disabled=true);m.textContent='Working, about 5 seconds. Keep the camera still.'});
(async()=>{for(;;){try{
 if(next){const r=await fetch('/lock?how='+next.dataset.h,{method:'POST'});m.textContent=await r.text();next=null;bs.forEach(x=>x.disabled=false)}
 const r=await fetch('/frame.jpg',{cache:'no-store'});if(!r.ok)throw 0;
 const old=im.src;im.src=URL.createObjectURL(await r.blob());if(old)URL.revokeObjectURL(old);
 const t=await(await fetch('/state')).json();
 s.textContent=`Whole view R ${t.r} G ${t.g} B ${t.b}. Box R ${t.br} G ${t.bg} B ${t.bb}. Exposure ${t.exposure}, gain ${t.gain}. Colour gains ${t.gains}.`;
 await wait(150)}catch(e){s.textContent='No image. Retrying...';await wait(1000)}}})();
</script></html>)HTML";

static void sendFrame() {
  camera_fb_t* fb = cameraGrab();
  if (!fb) return server.send(503, "text/plain", "No image from the camera");
  FrameView v = cameraCrop(fb);
  for (int y = 0; y < v.height; ++y) memcpy(cropped + y * v.width * 2, v.data + y * v.stride, v.width * 2);
  cameraRelease(fb);
  FrameView c = {cropped, kColorWidth, kColorHeight, kColorWidth * 2};
  whole = averageColor(c, 0, 0, c.width, c.height);
  box = averageColor(c, 118, 74, 80, 60);
  uint8_t* jpg = nullptr;
  size_t size = 0;
  if (!fmt2jpg(cropped, kCroppedBytes, kColorWidth, kColorHeight, PIXFORMAT_RGB565, 80, &jpg, &size))
    return server.send(500, "text/plain", "Could not compress the image");
  server.setContentLength(size);
  server.send(200, "image/jpeg", "");
  server.client().write(jpg, size);
  free(jpg);
}

static void sendState() {
  int exposure = -1, gain = -1;
  cameraExposure(exposure, gain);
  ColorGains k = cameraGains();
  char json[220];
  snprintf(json, sizeof json,
           "{\"r\":%d,\"g\":%d,\"b\":%d,\"br\":%d,\"bg\":%d,\"bb\":%d,\"exposure\":%d,\"gain\":%d,\"gains\":\"%d/%d/%d\"}",
           (int)whole.r, (int)whole.g, (int)whole.b, (int)box.r, (int)box.g, (int)box.b, exposure, gain, k.r, k.g, k.b);
  server.send(200, "application/json", json);
}

static void doLock() {
  String how = server.arg("how");
  if (how == "auto") {
    cameraLock(CameraLock::Auto);
    server.send(200, "text/plain", "Mode: automatic (not locked)");
  } else if (how == "old") {
    cameraLock(CameraLock::FreezeAwb);
    server.send(200, "text/plain", "Mode: old lock");
  } else if (how == "new") {
    cameraLock(CameraLock::Matched);
    server.send(200, "text/plain", "Mode: new lock");
  } else if (how == "card") {
    server.send(200, "text/plain", cameraUseWhiteCard()
        ? "Balanced. Take the paper away, then press 3."
        : "Could not use the paper: too dark, too bright, or not supported by this sensor.");
  } else {
    server.send(400, "text/plain", "Unknown mode");
  }
}

static void halt(const char* why) {
  for (;;) { Serial.println(why); delay(2000); }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.printf("\nCamera view on %s\n", kBoardName);
  cropped = (uint8_t*)ps_malloc(kCroppedBytes);
  if (!cropped) halt("No PSRAM found: wrong board setting, or a board without it.");
  if (!cameraBegin()) halt("Camera did not start: check the ribbon cable and power.");
  cameraLock(CameraLock::Matched);

  uint64_t mac = ESP.getEfuseMac();
  char name[16], password[16];
  unsigned a = (mac >> 32) & 0xFF, b = (mac >> 40) & 0xFF;
  snprintf(name, sizeof name, "PixyESP-%02X%02X", a, b);
  snprintf(password, sizeof password, "pixy-%02X%02X", a, b);
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(name, password)) halt("Could not start Wi-Fi.");

  server.on("/", HTTP_GET, [] { server.send(200, "text/html", kPage); });
  server.on("/frame.jpg", HTTP_GET, sendFrame);
  server.on("/state", HTTP_GET, sendState);
  server.on("/lock", HTTP_POST, doLock);
  server.begin();
  Serial.printf("Wi-Fi name: %s\nPassword:   %s\nThen open:  http://192.168.4.1\n", name, password);
}

void loop() {
  server.handleClient();
  delay(1);
}
#endif
