#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "img_converters.h"
#include <WiFiClientSecure.h>

// Use board_config.h and the camera pin definitions from your working project.
#include "board_config.h"

// Enter your Wi-Fi details before uploading.
const char *ssid = "TranHuy 5G";
const char *password = "TranHuy1607hh2a";
const char *BOT_TOKEN = "MTU3ODc4MjgzNTg0OTA0NDA3OA.GxEl_6.3EPXGyoFb6RCI-Iz228Ce-U5n8E-2QftHgPMdU";
const char *CHANNEL_ID = "1538516703724576890";

// ================= USER SETTINGS =================
// This caps the outgoing stream; it does not force the sensor to reach this FPS.
// Use 15, 20, 30, etc. Set 0 to disable the software FPS limit.
uint32_t TARGET_FPS = 30;
const framesize_t STREAM_RESOLUTION = FRAMESIZE_VGA;

// For OV-series sensors: lower values give higher quality / larger JPEGs.
// 10 keeps the quality used by your original sketch when PSRAM was present.
const int JPEG_QUALITY = 10;
// ================================================
uint8_t *prev = nullptr;
void startCameraServer();
void setupLedFlash();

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

  // bìa phong bì
  client.print(String("POST /api/v10/channels/") + CHANNEL_ID + "/messages HTTP/1.1\r\n");
  client.print("Host: discord.com\r\n");
  client.print(String("Authorization: Bot ") + BOT_TOKEN + "\r\n");
  client.print("Content-Type: multipart/form-data; boundary=ESP32BOUNDARY\r\n");
  client.print(String("Content-Length: ") + total + "\r\n");
  client.print("\r\n");

  // ruột phong bì: đầu, ảnh, cuối
  client.print(head);
  client.write(jpg, jpg_len);
  client.print(tail);

  // đọc dòng trả lời đầu tiên của Discord
  String status = client.readStringUntil('\n');
  Serial.println(status);
  client.stop();
}
void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.printf("Flash: %.2f MB\n", ESP.getFlashChipSize() / 1048576.0);
  Serial.printf("PSRAM: %.2f MB\n", ESP.getPsramSize() / 1048576.0);

  // Zero-initialize optional fields as well as the fields assigned below.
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
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = JPEG_QUALITY;
  config.fb_count = 1;

  if (psramFound()) {
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
    Serial.println("PSRAM not found: using a single frame buffer in DRAM.");
  }

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return;
  }

  sensor_t *s = esp_camera_sensor_get();
  if (s == nullptr) {
    Serial.println("Camera sensor not found.");
    return;
  }
  Serial.printf("Camera sensor PID: 0x%04X\n", s->id.PID);

  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);
    s->set_brightness(s, 1);
    s->set_saturation(s, -2);
  }

  if (s->set_framesize(s, STREAM_RESOLUTION) != 0) {
    Serial.println("Could not set the requested camera resolution.");
    return;
  }

#if defined(CAMERA_MODEL_M5STACK_WIDE) || defined(CAMERA_MODEL_M5STACK_ESP32CAM)
  s->set_vflip(s, 1);
  s->set_hmirror(s, 1);
#endif

#if defined(CAMERA_MODEL_ESP32S3_EYE)
  s->set_vflip(s, 1);
#endif

#if defined(LED_GPIO_NUM)
  setupLedFlash();
#endif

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

  if (TARGET_FPS == 0) {
    Serial.println("Stream FPS limit: disabled");
  } else {
    Serial.printf("Stream FPS limit: %lu\n", (unsigned long)TARGET_FPS);
  }
  Serial.print("Camera page: http://");
  Serial.println(WiFi.localIP());
  Serial.print("Python stream URL: http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");
prev = (uint8_t *) ps_malloc(307200);
if(prev == nullptr){
  Serial.println("Ko du bo nho");
  return;
}
}

void loop() {
camera_fb_t *fb = esp_camera_fb_get();   // mượn 1 ảnh
Serial.println(fb->len);                 // in số byte của ảnh
int changed = 0;
for(int i=0;i<307200;i++){
  uint8_t cur = fb->buf[i];
  if(abs(cur-prev[i]) > 25)
  {
    changed++;
  }
}
if(changed >15360 && changed<184320)
{
uint8_t *jpg = nullptr;   // con trỏ tới ảnh JPEG
size_t jpg_len = 0;       // kích thước ảnh JPEG
bool ok = frame2jpg(fb, 90, &jpg, &jpg_len);
if(ok){
  Serial.println(jpg_len);
  sendtodiscord(jpg,jpg_len);
  free(jpg);
}
}
memcpy(prev, fb->buf, 307200);
Serial.println(changed);
esp_camera_fb_return(fb);                // trả ảnh lại
delay(250);                              // nghỉ nửa giây
}
