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
static constexpr size_t kCroppedBytes = kColorWidth * kColorHeight * 2;

static const char kPage[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Camera view</title>
<style>body{font:16px system-ui,sans-serif;margin:16px;max-width:660px}
.v{position:relative}.v img{width:100%;display:block;background:#ddd;aspect-ratio:316/208}
.v i{position:absolute;left:50%;top:0;bottom:0;border-left:2px dashed #f0f}
button{font:inherit;padding:10px 16px;margin:12px 0}</style>
<h1>Camera view</h1><div class="v"><img id="im" alt="Live camera image"><i></i></div>
<button id="b">Lock exposure to this scene</button><p id="s">Connecting...</p>
<script>
const im=document.getElementById('im'),s=document.getElementById('s'),b=document.getElementById('b');
const wait=ms=>new Promise(r=>setTimeout(r,ms));let lock=false;
b.onclick=()=>{lock=true;b.disabled=true;s.textContent='Locking...'};
(async()=>{for(;;){try{
 if(lock){await fetch('/relock',{method:'POST'});lock=false;b.disabled=false}
 const r=await fetch('/frame.jpg',{cache:'no-store'});if(!r.ok)throw 0;
 const old=im.src;im.src=URL.createObjectURL(await r.blob());if(old)URL.revokeObjectURL(old);
 const t=await(await fetch('/state')).json();
 s.textContent=t.known?`Exposure ${t.exposure}, gain ${t.gain}`:'Exposure readout is not available for this sensor';
 await wait(150)}catch(e){s.textContent='No image. Retrying...';await wait(1000)}}})();
</script></html>)HTML";

static void sendFrame() {
  camera_fb_t* fb = cameraGrab();
  if (!fb) return server.send(503, "text/plain", "No image from the camera");
  FrameView v = cameraCrop(fb);
  for (int y = 0; y < v.height; ++y) memcpy(cropped + y * v.width * 2, v.data + y * v.stride, v.width * 2);
  cameraRelease(fb);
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
  int exposure = 0, gain = 0;
  bool known = cameraExposure(exposure, gain);
  char json[80];
  snprintf(json, sizeof json, "{\"known\":%s,\"exposure\":%d,\"gain\":%d}", known ? "true" : "false", exposure, gain);
  server.send(200, "application/json", json);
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
  cameraLockExposure();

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
  server.on("/relock", HTTP_POST, [] { cameraLockExposure(); server.send(204); });
  server.begin();
  Serial.printf("Wi-Fi name: %s\nPassword:   %s\nThen open:  http://192.168.4.1\n", name, password);
}

void loop() {
  server.handleClient();
  delay(1);
}
#endif
