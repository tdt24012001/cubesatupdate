# Hướng Dẫn Upload Code Vào ESP32

## Yêu Cầu
- ESP32 DevKit (hoặc tương tự)
- Cáp USB để kết nối ESP32 với máy tính
- Arduino IDE phiên bản 1.8.13 trở lên
- Driver CH340 (nếu cần)

## BƯỚC 1: Cài Đặt Arduino IDE

### 1.1 Tải Arduino IDE
- Tải từ: https://www.arduino.cc/en/software
- Cài đặt bình thường

### 1.2 Cài Đặt Board Manager cho ESP32

1. Mở Arduino IDE
2. Vào **File > Preferences**
3. Tìm "Additional boards manager URLs"
4. Paste URL này vào:
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
5. Click OK

### 1.3 Cài Board ESP32

1. Vào **Tools > Board > Boards Manager**
2. Tìm "ESP32"
3. Nhấn **Install** (chọn phiên bản mới nhất)
4. Chờ tải xong

## BƯỚC 2: Cài Đặt Các Thư Viện Cần Thiết

1. Vào **Tools > Manage Libraries**
2. Cài các thư viện sau (tìm > Install):
   - `WebSockets` by Markus Sattler
   - `ESP32Servo` by Kevin Harrington
   - `Adafruit MPU6050` by Adafruit
   - `Adafruit BMP280 Library` by Adafruit
   - `ArduinoJson` by Benoit Blanchon

## BƯỚC 3: Chuẩn Bị Code

### 3.1 Copy Code

Có 2 lựa chọn:

**A. Code Đơn Giản (Test Nhanh):**
- Copy từ file: `esp32-firmware/simple_test.ino`

**B. Code Đầy Đủ (Có Telemetry + IMU):**
- Copy từ file: `esp32-firmware/cubesat_full_firmware.ino`

### 3.2 Sửa WiFi Credentials

Tìm các dòng này trong code:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
```

Thay bằng WiFi của bạn:

```cpp
const char* WIFI_SSID = "Viettel_5G";           // Tên WiFi
const char* WIFI_PASSWORD = "123456789";        // Mật khẩu
```

## BƯỚC 4: Cấu Hình Arduino IDE

### 4.1 Chọn Board

1. Vào **Tools > Board**
2. Chọn: **ESP32 > ESP32 Dev Module**

### 4.2 Cấu Hình Port

1. Kết nối ESP32 vào máy tính bằng cáp USB
2. Vào **Tools > Port**
3. Chọn port mới xuất hiện (thường là COM3, COM4, v.v.)

### 4.3 Cấu Hình Upload Settings

```
Tools Menu:
├─ Board: ESP32 Dev Module
├─ Upload Speed: 115200
├─ CPU Frequency: 80 MHz
├─ Flash Frequency: 40MHz
├─ Flash Mode: DIO
├─ Flash Size: 4MB (32Mb)
├─ Partition Scheme: Default
└─ Port: COM3 (hoặc của bạn)
```

## BƯỚC 5: Upload Code

1. Mở file code (**.ino**) trong Arduino IDE
2. Click **Verify** (kiểm tra lỗi)
3. Nếu OK, click **Upload**
4. Chờ dòng "Leaving... Hard resetting via RTS pin..."

## BƯỚC 6: Kiểm Tra Kết Nối

### 6.1 Xem Serial Monitor

1. Vào **Tools > Serial Monitor**
2. Chọn baud rate: **115200**
3. Chờ xem các dòng log

### 6.2 Tìm IP ESP32

Trong Serial Monitor sẽ xuất hiện:
```
WiFi connecting...
WiFi connected!
IP address: 192.168.1.100
WebSocket server started on ws://192.168.1.100:81
```

**Ghi lại IP này** (ví dụ: `192.168.1.100`)

## BƯỚC 7: Kết Nối GCS Dashboard

1. Mở GCS Dashboard: `http://localhost:3000`
2. Trong **Connection Form**, nhập:
   ```
   ws://192.168.1.100:81
   ```
   (Thay IP theo IP của ESP32)

3. Click **Connect**
4. Chờ hiển thị "Connected" ✓

## BƯỚC 8: Điều Khiển Antenna

Trong GCS Dashboard:
1. Kéo slider antenna hoặc nhấn **Deploy/Retract**
2. Servo SG90 sẽ quay!

---

## Khắc Phục Sự Cố

### Problem: "COM port không xuất hiện"
- Cài driver CH340: https://www.wch.cn/downloads/CH341SER_EXE.html
- Hoặc dùng cáp USB khác

### Problem: "Upload failed"
- Kiểm tra baud rate: 115200
- Nhấn nút BOOT trên ESP32 trong lúc upload
- Chọn lại Port

### Problem: "WiFi connecting... nhưng không connect"
- Kiểm tra SSID/Password đúng chưa
- Thử WiFi 2.4GHz (ESP32 không hỗ trợ 5GHz tốt)

### Problem: "Servo không quay"
- Kiểm tra GPIO 13 kết nối đúng chưa
- Kiểm tra servo có nguồn điện chưa
- Nếu servo rung rẩy → Dùng nguồn 5V riêng

---

## Kiểm Tra Servo SG90

Sau khi upload, trong Serial Monitor gửi lệnh test:
```
Send: SERVO_TEST
```

Servo sẽ quay từ 0° → 90° → 0° để kiểm tra.
