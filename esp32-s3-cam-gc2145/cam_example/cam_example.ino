// ESP32-S3-CAM (GC2145) – MJPEG stream + snímek přes WiFi, RGB LED
//
// Arduino IDE / arduino-cli nastavení:
//   Board: ESP32S3 Dev Module, PSRAM: OPI PSRAM, Flash Size: 16MB,
//   USB CDC On Boot: Enabled (Serial jde přes nativní USB), Partition: 16MB
//
// WiFi: v sériovém terminálu (115200) zadejte   wifi NAZEV_SITE HESLO
//       Údaje se uloží do flash. Bez nich deska vytvoří AP "ESP32-S3-CAM" (heslo 12345678).
// Web:  http://<ip>/  (stránka)   /stream (MJPEG)   /jpg (jeden snímek)   /led?c=ff0000
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "esp_camera.h"
#include "pins.h"

static bool camOk = false;
WebServer server(80);
Preferences prefs;

static bool initCamera() {
  camera_config_t c = {};
  c.ledc_channel = LEDC_CHANNEL_0;
  c.ledc_timer = LEDC_TIMER_0;
  c.pin_d0 = Y2_GPIO_NUM; c.pin_d1 = Y3_GPIO_NUM; c.pin_d2 = Y4_GPIO_NUM; c.pin_d3 = Y5_GPIO_NUM;
  c.pin_d4 = Y6_GPIO_NUM; c.pin_d5 = Y7_GPIO_NUM; c.pin_d6 = Y8_GPIO_NUM; c.pin_d7 = Y9_GPIO_NUM;
  c.pin_xclk = XCLK_GPIO_NUM; c.pin_pclk = PCLK_GPIO_NUM;
  c.pin_vsync = VSYNC_GPIO_NUM; c.pin_href = HREF_GPIO_NUM;
  c.pin_sccb_sda = SIOD_GPIO_NUM; c.pin_sccb_scl = SIOC_GPIO_NUM;
  c.pin_pwdn = PWDN_GPIO_NUM; c.pin_reset = RESET_GPIO_NUM;
  c.xclk_freq_hz = 20000000;
  c.pixel_format = PIXFORMAT_RGB565; // GC2145 nemá HW JPEG v ovladači -> JPEG se dělá softwarově (frame2jpg)
  c.frame_size = FRAMESIZE_SVGA;     // 800x600
  c.jpeg_quality = 12;  // (u RGB565 se nepoužije)
  c.fb_count = 2;
  c.fb_location = CAMERA_FB_IN_PSRAM;
  c.grab_mode = CAMERA_GRAB_LATEST;
  esp_err_t e = esp_camera_init(&c);
  if (e != ESP_OK) { Serial.printf("Camera init FAILED: 0x%x\n", e); return false; }
  sensor_t *s = esp_camera_sensor_get();
  Serial.printf("Camera OK, sensor PID=0x%04x\n", s->id.PID);
  return true;
}

static void handleJpg() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { server.send(500, "text/plain", "capture failed"); return; }
  uint8_t *jpg = nullptr; size_t jl = 0;
  bool ok = frame2jpg(fb, 80, &jpg, &jl);
  esp_camera_fb_return(fb);
  if (!ok) { server.send(500, "text/plain", "jpeg failed"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "image/jpeg", (const char *)jpg, jl);
  free(jpg);
}

static void handleStream() {
  WiFiClient cl = server.client();
  cl.print("HTTP/1.1 200 OK\r\nContent-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n");
  while (cl.connected()) {
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) break;
    uint8_t *jpg = nullptr; size_t jl = 0;
    bool ok = frame2jpg(fb, 70, &jpg, &jl);
    esp_camera_fb_return(fb);
    if (!ok) break;
    cl.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", jl);
    cl.write(jpg, jl);
    cl.print("\r\n");
    free(jpg);
  }
}

static void handleLed() {  // /led?c=rrggbb
  long v = strtol(server.arg("c").c_str(), nullptr, 16);
  rgbLedWrite(LED_RGB_PIN, (v >> 16) & 255, (v >> 8) & 255, v & 255);
  server.send(200, "text/plain", "ok");
}

static void startWifi() {
  prefs.begin("wifi", false);
  String ssid = prefs.getString("ssid", ""), pass = prefs.getString("pass", "");
  if (ssid.length()) {
    Serial.printf("Připojuji k %s ...\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid.c_str(), pass.c_str());
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("Otevři: http://%s/\n", WiFi.localIP().toString().c_str());
    rgbLedWrite(LED_RGB_PIN, 0, 20, 0);
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32-S3-CAM", "12345678");
    Serial.printf("AP 'ESP32-S3-CAM' (12345678): http://%s/\n", WiFi.softAPIP().toString().c_str());
    rgbLedWrite(LED_RGB_PIN, 20, 10, 0);
  }
}

static void serialCmd() {
  if (!Serial.available()) return;
  String l = Serial.readStringUntil('\n'); l.trim();
  if (l.startsWith("wifi ")) {
    int sp = l.indexOf(' ', 5);
    String ssid = sp < 0 ? l.substring(5) : l.substring(5, sp);
    String pass = sp < 0 ? "" : l.substring(sp + 1);
    prefs.putString("ssid", ssid); prefs.putString("pass", pass);
    Serial.println("Uloženo, restartuji..."); delay(300); ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.printf("\nESP32-S3-CAM example | PSRAM: %u B\n", ESP.getPsramSize());
  pinMode(LED_FLASH_PIN, OUTPUT); digitalWrite(LED_FLASH_PIN, LOW);
  rgbLedWrite(LED_RGB_PIN, 0, 0, 20);
  camOk = initCamera();
  if (!camOk) { rgbLedWrite(LED_RGB_PIN, 40, 0, 0); return; }
  startWifi();
  server.on("/", []() {
    server.send(200, "text/html",
      "<h2>ESP32-S3-CAM</h2><img src='/stream' style='max-width:100%'>"
      "<p><a href='/jpg'>snímek</a> | <a href='/led?c=ff00ff'>LED</a> | <a href='/led?c=000000'>LED off</a></p>");
  });
  server.on("/jpg", handleJpg);
  server.on("/stream", handleStream);
  server.on("/led", handleLed);
  server.begin();
}

void loop() {
  server.handleClient(); serialCmd();
  static uint32_t t = 0;
  if (millis() - t > 5000) {   // každých 5 s krátký status do sériové linky
    t = millis();
    camera_fb_t *fb = camOk ? esp_camera_fb_get() : nullptr;
    if (fb) { Serial.printf("[status] snimek %ux%u, %u B raw\n", fb->width, fb->height, fb->len); esp_camera_fb_return(fb); }
    else { Serial.println("[status] kamera nedostupna, zkousim znovu"); esp_camera_deinit(); camOk = initCamera(); }
  }
}
