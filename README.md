## Camera an ninh ESP32-S3: stream video, phát hiện chuyển động và gửi ảnh về Discord

<img width="400" height="232" alt="ScreenRecording2026-12-11014416online-video-cutter com-ezgif com-video-to-gif-converter" src="https://github.com/user-attachments/assets/52ecf496-889d-4272-a054-3fd9d1867282" />

## Phần cứng
- Board ESP32-S3 có PSRAM, camera OV3660
- Cáp USB

## Setup
1. Cài Arduino IDE và gói board **esp32** (Espressif).
2. Chọn board **ESP32S3 Dev Module**, bật **PSRAM: OPI PSRAM**.
3. Tạo Discord bot (quyền Send Messages + Attach Files), mời vào server, copy Channel ID.

## Chạy
1. Mở `motiontest/motiontest.ino`, điền WiFi, `BOT_TOKEN` và `CHANNEL_ID`.
2. Upload, mở Serial Monitor để xem địa chỉ IP.
3. Mở IP đó trên trình duyệt (cùng mạng WiFi) để xem stream trực tiếp.
4. Khi có chuyển động, ảnh màu sẽ được gửi vào kênh Discord.

## Cách hoạt động
- Camera chụp ảnh **JPEG VGA (640x480)** bằng bộ nén phần cứng, dùng chung cho stream và cảnh báo.
- Mỗi khung được giải nén thu nhỏ còn **160x120** (`jpg2rgb565`), đổi sang ảnh xám rồi so với khung trước.
- Pixel lệch > 25 được tính là thay đổi.
- Nếu 5% đến 60% số pixel thay đổi (960 đến 11520) thì báo chuyển động và gửi ảnh JPEG gốc lên Discord qua Bot API.

## Hạn chế
- Chưa có thời gian chờ giữa các lần gửi.
- Dễ báo nhầm khi ánh sáng thay đổi đột ngột.
- Chỉ xem được stream trong mạng nội bộ.

> Không đưa token bot và mật khẩu WiFi lên GitHub.
