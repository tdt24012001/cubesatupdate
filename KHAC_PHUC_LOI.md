# CubeSat ESP32 - Khắc Phục Lỗi

## Vấn đề

ESP32 hiển thị lỗi:
- `[MPU6050] FAILED!`
- `[BMP280] FAILED!`
- `[WIFI] FAILED!`

## Nguyên nhân

1. **Sensors không phản hồi**: Có thể cáp nối lỏng, đó không phải I2C hoặc sai địa chỉ
2. **WiFi sai mật khẩu**: Tên hoặc mật khẩu WiFi không đúng
3. **Chúng ta chỉ cần servo**: Nếu bạn chỉ muốn điều khiển antenna, không cần sensors

## Giải pháp

### Dùng Code Đơn Giản (Khuyên dùng)

File: `esp32-firmware/WORKING_SIMPLE.ino`

**Ưu điểm:**
- Chỉ điều khiển servo (GPIO 13)
- Bỏ qua sensors nếu chúng không kết nối
- Tự động AP mode nếu WiFi fail
- Dễ debug

### Cách Upload

1. **Mở Arduino IDE**
2. **File > Open** → Chọn `WORKING_SIMPLE.ino`
3. **Sửa WiFi (dòng 16-17):**
   ```cpp
   const char* WIFI_SSID = "OCH 175 Tran Quoc Hoan";
   const char* WIFI_PASSWORD = "123456789";
   ```
4. **Tools > Board: ESP32 Dev Module**
5. **Tools > Port: COM3** (thay bằng port của bạn)
6. **Sketch > Upload**

### Kết quả kỳ vọng

Serial Monitor sẽ hiển thị:
```
===========================
CubeSat ESP32 Antenna System
===========================

[SERVO] Initializing SG90 on GPIO 13... OK
[I2C] Scanning I2C bus...
[I2C] No I2C devices found (this is OK for antenna-only mode)

[WIFI] Connecting to 'OCH 175 Tran Quoc Hoan'...
[WIFI] Connected!
[WIFI] IP: 192.168.1.100
[WIFI] WebSocket: ws://192.168.1.100:81

[SYSTEM] Startup complete!
```

### Kết nối Dashboard

1. Mở: `http://localhost:3000`
2. Nhập: `ws://192.168.1.100:81` (thay IP của bạn)
3. Click **Connect**
4. Điều khiển antenna

## Nếu WiFi vẫn fail

Nó sẽ tự động chuyển sang **AP Mode**:
- Tìm WiFi: `CubeSat-ESP32`
- Password: `12345678`
- IP: `192.168.4.1`
- WebSocket: `ws://192.168.4.1:81`

## Khắc phục Sensor (nếu cần)

### MPU6050
- Kiểm tra I2C wiring: SDA (GPIO 21), SCL (GPIO 22)
- Địa chỉ mặc định: `0x68`

### BMP280
- Kiểm tra I2C wiring: SDA (GPIO 21), SCL (GPIO 22)
- Địa chỉ: `0x76` hoặc `0x77`
- Hàn lại chân nếu lỏng

## Test Servo riêng

Gửi lệnh qua WebSocket:
- `CMD:ANTENNA:DEPLOY` → Quay 90 độ
- `CMD:ANTENNA:RETRACT` → Quay 0 độ
- `CMD:ANTENNA:SET:45` → Quay 45 độ
- `CMD:ANTENNA:STATUS` → Xem status

---

**Dùng `WORKING_SIMPLE.ino` - nó sẽ hoạt động ngay!**
