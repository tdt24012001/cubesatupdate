# HƯỚNG DẪN LẬP TRÌNH ARDUINO

## 1. HAI PHƯƠNG ÁN LỰA CHỌN

### Phương án A: Arduino với Serial Connection (ĐỎ NHẤT)
- **Ưu điểm**: Đơn giản, không cần WiFi Shield
- **Nhược điểm**: Cần USB cable hoặc Bluetooth module để điều khiển
- **File sử dụng**: `antenna_control.ino`

### Phương án B: Arduino + WiFi Shield  
- **Ưu điểm**: Kết nối mạng không dây, điều khiển từ xa
- **Nhược điểm**: Cần WiFi Shield, phức tạp hơn
- **File sử dụng**: `antenna_control_wifi.ino`

---

## 2. PHƯƠNG ÁN A: ARDUINO SERIAL (ĐỀ NGHỊ)

### Kết nối phần cứng

```
Arduino Uno/Mega          SG90 Servo
─────────────────         ──────────
Pin 9 (PWM) ──────────> Orange (Signal)
5V ─────────────────────> Red (VCC)
GND ────────────────────> Brown (GND)
```

### Các bước thực hiện

**1. Upload code:**
- Mở Arduino IDE
- Copy nội dung `antenna_control.ino` vào IDE
- Chọn Board: Tools > Board > Arduino Uno (hoặc model bạn dùng)
- Chọn Com Port: Tools > Port
- Nhan Upload (Ctrl+U)

**2. Kiểm tra thành công:**
```
=======================================
CUBESAT ANTENNA CONTROL - ARDUINO
=======================================
[SERVO] Khởi tạo SG90... OK ✓
[INFO] Servo ở vị trí: RETRACTED (0°)
```

**3. Gửi lệnh qua Serial Monitor:**
- Mở Tools > Serial Monitor
- Baud rate: **115200**
- Gửi các lệnh:

```
DEPLOY      → Mở antenna (90°)
RETRACT     → Đóng antenna (0°)
SET:45      → Đặt góc 45°
STATUS      → Xem trạng thái
TEST        → Quét servo (kiểm tra)
HELP        → Xem các lệnh
```

### Ví dụ gửi lệnh:

```
> DEPLOY
[CMD] Nhận: DEPLOY
[ANTENNA] Mở antenna...
[SERVO] Di chuyển tới 90°
[STATUS] Góc: 0° → 90° | MOVING | DEPLOYED ◄

> RETRACT  
[CMD] Nhận: RETRACT
[ANTENNA] Đóng antenna...
[SERVO] Di chuyển tới 0°
[STATUS] Góc: 90° → 0° | MOVING | RETRACTED ►

> SET:45
[CMD] Nhận: SET:45
[SERVO] Di chuyển tới 45°
[STATUS] Góc: 0° → 45° | MOVING
```

---

## 3. PHƯƠNG ÁN B: ARDUINO + WiFi SHIELD

### Kết nối phần cứng

```
Arduino Uno + WiFi Shield
Arduino Pin 9 (PWM) ──────> SG90 Signal (Orange)
Arduino 5V ────────────────> SG90 VCC (Red)
Arduino GND ───────────────> SG90 GND (Brown)

(WiFi Shield gắn vào phía trên Arduino)
```

### Các bước thực hiện

**1. Cài đặt library:**
- Tools > Manage Libraries
- Tìm và cài: `WiFi101` (cho Arduino MKR WiFi 1010)

**2. Chỉnh sửa WiFi credentials:**
```cpp
const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";
const char* WS_HOST = "192.168.1.100";  // IP của GCS
```

**3. Upload code:**
- Copy nội dung `antenna_control_wifi.ino`
- Upload như bình thường

**4. Theo dõi:**
```
[WiFi] Kết nối đến MY_WIFI
....................
[WiFi] Kết nối thành công!
[WiFi] IP Address: 192.168.1.50
[WebSocket] Kết nối đến ws://192.168.1.100:8080
[WebSocket] Handshake thành công!
```

---

## 4. KẾT NỐI VỚI GROUND STATION

### Nếu dùng Phương án A (Serial):

1. Kết nối Arduino qua USB với máy tính
2. Tạo Python script để gửi lệnh:

```python
import serial
import time

# Kết nối
ser = serial.Serial('/dev/ttyUSB0', 115200)  # Thay COM3 nếu Windows
time.sleep(2)

# Gửi lệnh
ser.write(b'DEPLOY\n')
time.sleep(2)

ser.write(b'RETRACT\n')
time.sleep(2)

ser.close()
```

### Nếu dùng Phương án B (WiFi):

1. Truy cập WebSocket endpoint từ GCS
2. Gửi lệnh: `CMD:ANTENNA:DEPLOY:90`
3. Lệnh được truyền qua WiFi tới Arduino

---

## 5. KHẮC PHỤC SỰ CỐ

### Arduino không nhận lệnh qua Serial

**Kiểm tra:**
1. Baud rate = 115200?
2. Chọn đúng COM port?
3. Arduino có phải là Uno/Mega không?
4. Code upload thành công không?

**Giải pháp:**
```
- Rút USB, đợi 2 giây, cắm lại
- Ấn nút RESET trên Arduino
- Upload code lại
```

### Servo không quay

**Kiểm tra:**
1. Pin 9 có kết nối tới Signal (Orange)?
2. 5V có kết nối tới VCC (Red)?
3. GND có kết nối tới GND (Brown)?
4. Power 5V có đủ? (Servo SG90 cần 500mA+)

**Giải pháp:**
```
- Dùng external 5V power supply cho servo
- Không lấy 5V từ Arduino (sẽ reset)
- Kiểm tra dây: chìa chập được chưa?
```

### WiFi không kết nối được

1. Kiểm tra WiFi SSID/Password
2. Kiểm tra IP address
3. Ấn RESET trên Arduino
4. Mở Serial Monitor xem chi tiết lỗi

---

## 6. THÔNG SỐ KỸ THUẬT SG90

| Thông số | Giá trị |
|---------|--------|
| Điện áp | 4.8V - 6V |
| Tác dụng | 1.8 kg/cm (4.8V) |
| Tốc độ | 0.1 sec/60° (4.8V) |
| Góc quay | 0 - 180° |
| PWM | 50Hz |
| Pulse (0°) | 500μs |
| Pulse (180°) | 2400μs |
| Dòng điện | 5mA (không tải), 650mA (tải) |

---

## 7. CẤP ĐỘ DIFFICULTY

- **Dễ**: Phương án A (Serial) - Chỉ cần USB cable
- **Trung bình**: Phương án B (WiFi) - Cần WiFi Shield
- **Khó**: Tích hợp với ESP32 - Cần UART Serial

---

## 8. TIẾP THEO

Sau khi Arduino hoạt động:

1. **Kết nối với GCS:**
   - Chạy GCS Web App
   - Kết nối qua Serial hoặc WiFi
   - Kiểm soát antenna từ giao diện

2. **Ghi nhân dữ liệu:**
   - Lưu vị trí antenna
   - Ghi góc quay
   - Theo dõi thời gian

3. **Nâng cấp hệ thống:**
   - Thêm cảm biến nhiệt độ
   - Thêm cảm biến góc quay
   - Thêm module LoRa cho liên lạc xa

