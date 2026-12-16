#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "img_converters.h"
#include <WiFiClientSecure.h>
#include "board_config.h"

const char *ssid = "TranHuy 5G";
const char *password = "TranHuy1607hh2a";
const char *BOT_TOKEN = "MTU3ODc4MjgzNTg0OTA0NDA3OA.GUhXfU.cOlMatYlXvmN1rOdFrBMfEs92H-sWJDKkyPIDg";
const char *CHANNEL_ID = "1538516703724576890";

// Anh nho de so sanh: VGA (640x480) thu nho 4 lan = 160x120
const int SMALL_W = 160;
const int SMALL_H = 120;
const int SMALL_PIXELS = SMALL_W * SMALL_H;      // 19200
const int MIN_CHANGED = SMALL_PIXELS * 5 / 100;  // 5%  = 960
const int MAX_CHANGED = SMALL_PIXELS * 60 / 100; // 60% = 11520

uint8_t *rgb  = nullptr;  // anh nho dang RGB565 (2 byte/diem)
uint8_t *cur  = nullptr;  // do sang khung hien tai
uint8_t *prev = nullptr;  // do sang khung truoc
bool firstFrame = true;
bool ready = false;

void startCameraServer();

void sendtodiscord(uint8_t *jpg, size_t jpg_len) {
  Serial.println("Dang gui anh...");
  WiFiClientSecure client;
  client.setInsecure();

  if (!client.connect("discord.com", 443)) {
    Serial.println("Ket noi that bai");
    return;
  }
  Serial.println("Da ket noi");

  String head = "--ESP32BOUNDARY\r\n"
    "Content-Disposition: form-data; name=\"files[0]\"; filename=\"motion.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--ESP32BOUNDARY--\r\n";
  size_t total = head.length() + jpg_len + tail.length();

  client.print(String("POST /api/v10/channels/") + CHANNEL_ID + "/messages HTTP/1.1\r\n");
  client.print("Host: discord.com\r\n");
  client.print(String("Authorization: Bot ") + BOT_TOKEN + "\r\n");
  client.print("Content-Type: multipart/form-data; boundary=ESP32BOUNDARY\r\n");
  client.print(String("Content-Length: ") + total + "\r\n");
  client.print("\r\n");

  client.print(head);
  client.write(jpg, jpg_len);
  client.print(tail);

  String status = client.readStringUntil('\n');
  Serial.println(status);
  client.stop();
}

void setup() {
  Serial.begin(115200);
  Serial.println();

  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_VGA;
  config.pixel_format = PIXFORMAT_JPEG;   // camera tu nen JPEG -> stream muot
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 2;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }

  sensor_t *s = esp_camera_sensor_get();
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);
    s->set_brightness(s, 1);
    s->set_exposure_ctrl(s, 0);
    s->set_aec_value(s, 150);
    s->set_gain_ctrl(s, 1);
  }
  s->set_framesize(s, FRAMESIZE_VGA);

  rgb  = (uint8_t *) ps_malloc(SMALL_PIXELS * 2);
  cur  = (uint8_t *) ps_malloc(SMALL_PIXELS);
  prev = (uint8_t *) ps_malloc(SMALL_PIXELS);
  if (!rgb || !cur || !prev) {
    Serial.println("Ko du bo nho");
    return;
  }

  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");

  startCameraServer();
  Serial.print("Stream: http://");
  Serial.println(WiFi.localIP());

  ready = true;
}

void loop() {
  if (!ready) {            // setup loi thi khong chay
    delay(1000);
    return;
  }

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    delay(100);
    return;
  }

  // 1. Giai nen JPEG ra anh nho 160x120 (RGB565)
  bool ok = jpg2rgb565(fb->buf, fb->len, rgb, JPG_SCALE_4X);
  if (!ok) {
    esp_camera_fb_return(fb);
    delay(100);
    return;
  }

  // 2. Doi tung diem RGB565 sang do sang 0-255
  for (int i = 0; i < SMALL_PIXELS; i++) {
    uint8_t lo = rgb[i * 2];
    uint8_t hi = rgb[i * 2 + 1];
    uint8_t r = hi & 0xF8;
    uint8_t g = ((hi & 0x07) << 5) | ((lo & 0xE0) >> 3);
    uint8_t b = (lo & 0x1F) << 3;
    cur[i] = (r * 3 + g * 6 + b) / 10;   // xanh la trong so cao nhat
  }

  // 3. So sanh voi khung truoc
  int changed = 0;
  for (int i = 0; i < SMALL_PIXELS; i++) {
    if (abs(cur[i] - prev[i]) > 25) {
      changed++;
    }
  }
  memcpy(prev, cur, SMALL_PIXELS);

  // 4. Neu co chuyen dong: copy anh JPEG mau ra de gui
  uint8_t *jpg = nullptr;
  size_t jpg_len = 0;
  if (changed > MIN_CHANGED && changed < MAX_CHANGED) {
    jpg = (uint8_t *) ps_malloc(fb->len);
    if (jpg) {
      memcpy(jpg, fb->buf, fb->len);
      jpg_len = fb->len;
    }
  }

  esp_camera_fb_return(fb);   // tra bo dem ngay cho stream

  // 5. Gui Discord
  Serial.println(changed);
  if (jpg) {
    Serial.println("Motion detected!");
    sendtodiscord(jpg, jpg_len);
    free(jpg);
  }
  delay(250);
}