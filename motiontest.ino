#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "img_converters.h"
#include <WiFiClientSecure.h>
#include "board_config.h"

const char *ssid = "TranHuy 5G";
const char *password = "TranHuy1607hh2a";
const char *BOT_TOKEN = "MTU3ODc4MjgzNTg0OTA0NDA3OA.GZiQV0.aZytVS5whY7fWHs1WOrnKoPNZapCAC65PIRcm0";
const char *CHANNEL_ID = "1538516703724576890";

const int JPEG_QUALITY = 10;
uint8_t *prev = nullptr;

void sendtodiscord(uint8_t *jpg, size_t jpg_len) {
  Serial.println("Dang gui anh...");
  WiFiClientSecure client;
  client.setInsecure();

  bool ok = client.connect("discord.com", 443);
  if (ok) {
    Serial.println("Da ket noi");
  } else {
    Serial.println("Ket noi that bai");
    return;
  }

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
  config.pixel_format = PIXFORMAT_GRAYSCALE;
  config.grab_mode = CAMERA_GRAB_LATEST;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = JPEG_QUALITY;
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
    s->set_saturation(s, -2);
    s->set_exposure_ctrl(s, 0);   // tắt tự động phơi sáng
    s->set_aec_value(s, 150);     // phơi sáng ngắn (0 đến 1200, càng nhỏ càng ít nhòe nhưng càng tối)
    s->set_gain_ctrl(s, 1);       // để camera tự tăng gain bù sáng
  }
  s->set_framesize(s, FRAMESIZE_VGA);

  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("WiFi connected");

  prev = (uint8_t *) ps_malloc(307200);
  if (prev == nullptr) {
    Serial.println("Ko du bo nho");
    return;
  }
}

void loop() {
  camera_fb_t *fb = esp_camera_fb_get();
  int changed = 0;
  for (int i = 0; i < 307200; i++) {
    uint8_t cur = fb->buf[i];
    if (abs(cur - prev[i]) > 25) {
      changed++;
    }
  }
  if (changed > 15360 && changed < 184320) {
    uint8_t *jpg = nullptr;
    size_t jpg_len = 0;
    bool ok = frame2jpg(fb, 90, &jpg, &jpg_len);
    if (ok) {
      Serial.println(jpg_len);
      sendtodiscord(jpg, jpg_len);
      free(jpg);
    }
  }
  memcpy(prev, fb->buf, 307200);
  Serial.println(changed);
  esp_camera_fb_return(fb);
  delay(250);
}
