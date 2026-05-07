# UPLOAD ESP32 - HƯỚNG DẪN NGAY BÂY GIỜ

## 1. Chuẩn bị

### Cài Arduino IDE + ESP32 Board
1. Tải https://www.arduino.cc/en/software
2. Mở Arduino IDE
3. **File > Preferences**
4. Dán vào "Additional boards manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
5. **Tools > Board > Boards Manager**
6. Tìm `esp32` > Cài "ESP32 by Espressif Systems"

### Cài Thư Viện
**Tools > Manage Libraries** - Cài những thư viện này:
- `WebSockets` by Markus Sattler
- `ESP32Servo` by Kevin Harrington  
- `Adafruit MPU6050` by Adafruit
- `Adafruit BMP280 Library` by Adafruit
- `ArduinoJson` by Benoit Blanchon

## 2. Tải Code

Copy file: **`esp32-firmware/cubesat_ready_to_upload.ino`**

## 3. Sửa WiFi

Mở file vừa copy, tìm dòng 15-16:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";          // TODO: Thay WiFi SSID
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";  // TODO: Thay WiFi Password
```

Sửa thành WiFi nhà bạn:
```cpp
const char* WIFI_SSID = "TP-Link_12345";
const char* WIFI_PASSWORD = "matkhauWifi";
```

## 4. Ket noi ESP32

- Kết nối ESP32 qua USB vào máy tính
- Chờ driver cài xong

## 5. Chon Board va Port

**Tools > Board > ESP32 Dev Module**

**Tools > Port > COM3** (hoặc port khác mà ESP32 kết nối)

## 6. Upload

Nhấn **Sketch > Upload** (hoặc Ctrl+U)

Chờ thấy:
```
Leaving... Hard resetting via RTS pin...
```

## 7. Kiểm Tra Serial Monitor

**Tools > Serial Monitor** (115200 baud)

Sẽ thấy:
```
=====================
CubeSat ESP32 Starting
=====================

[I2C] Scanning I2C devices...
[I2C] Found device at address 0x68   <- MPU6050
[I2C] Found device at address 0x76   <- BMP280
[I2C] Found 2 device(s)

[SERVO] Initializing SG90... OK
[MPU6050] Initializing... OK
[BMP280] Initializing... OK
[WIFI] Connecting to TP-Link_12345...
[WIFI] Connected!
[WIFI] IP: 192.168.1.100
[WIFI] WebSocket: ws://192.168.1.100:81
Setup complete!
```

## 8. Nếu Lỗi

### "Port not found"
- Kết nối lại USB
- Cài driver CH340: https://sparks.gogo.co.nz/ch340.html

### "[BMP280] FAILED"
- Kiểm tra dây nối I2C (SDA/SCL)
- Thử thay address 0x77 nếu 0x76 không hoạt động

### WiFi không kết nối
- Kiểm tra SSID và Password
- ESP32 chỉ hỗ trợ WiFi 2.4GHz (không 5GHz)

### Servo không quay
- Kiểm tra dây nối GPIO 13
- Chắc chắn có nguồn 5V cho servo

## 9. Kết Nối với Dashboard

Giờ mở dashboard: `http://localhost:3000`

Điền: `ws://192.168.1.100:81` (thay IP của bạn)

Nhấn **Connect** ✓

Giờ có thể điều khiển servo từ Web!

---

**Cần help? Xem phần "[I2C] Found device" để debug sensor connections.**
