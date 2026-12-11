<img width="800" height="464" alt="ScreenRecording2026-12-11014416online-video-cutter com-ezgif com-video-to-gif-converter" src="https://github.com/user-attachments/assets/8efeb7b6-c7aa-4775-8103-5f92f8114a51" /># ESP32-S3 Motion Detection Camera

Phát hiện chuyển động bằng camera OV3660 trên ESP32-S3 và gửi ảnh về Discord qua bot.

<img width="800" height="464" alt="ScreenRecording2026-12-11014416online-video-cutter com-ezgif com-video-to-gif-converter" src="https://github.com/user-attachments/assets/52ecf496-889d-4272-a054-3fd9d1867282" />


## Phần cứng
- Board ESP32-S3 với camera OV3660 
- Cáp USB

## Setup
1. Cài Arduino IDE và gói board **esp32** (Espressif).
2. Chọn board **ESP32S3 Dev Module**, bật **PSRAM: OPI PSRAM**.
3. Tạo Discord bot, thêm vào server.

## Chạy
1. Mở `motiontest/motiontest.ino`, điền WiFi, Thêm `BOT_TOKEN`và`CHANNEL_ID`.
2. Upload.
3. Nếu có chuyển động, ảnh sẽ được gửi vào kênh Discord.

## Cách hoạt động
- Chụp ảnh xám VGA (640x480), so sánh từng pixel với khung trước.
- Pixel lệch > 25 được tính là thay đổi.
- Nếu 5% đến 60% số pixel thay đổi thì báo chuyển động, chuyển sang JPEG và gửi lên Discord.

## Hạn chế
- Chưa có thời gian chờ giữa các lần gửi.
- Ảnh gửi đi là ảnh xám.
