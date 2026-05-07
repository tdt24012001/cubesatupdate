
# 🛰️ CUBESAT GROUND CONTROL STATION - HƯỚNG DẪN HOÀN CHỈNH

## PHẦN 1: CHUẨN BỊ CỦA VĂN BẢN

### Bước 1: Chuẩn Bị Phần Cứng

#### A. Arduino UNO + Servo SG90 (Đơn Giản Nhất)

**Linh kiện cần:**
- Arduino UNO hoặc MEGA
- Servo SG90 (1 chiếc)
- Cáp USB để kết nối Arduino
- Dây nhảy (jumper wires)

**Kết nối:**
```
Arduino UNO       SG90 Servo
-----------       ----------
Pin 9  -------->  Signal (Orange)
5V     -------->  VCC (Red)
GND    -------->  GND (Brown)
```

#### B. ESP32 + Servo SG90 (Có WiFi)

**Linh kiện cần:**
- ESP32 DevKit v1
- Servo SG90
- Cáp Micro USB
- Dây nhảy

**Kết nối:**
```
ESP32           SG90 Servo
-----           ----------
GPIO13 ------>  Signal (Orange)
5V     ------>  VCC (Red)
GND    ------>  GND (Brown)
```

---

## PHẦN 2: SETUP GCS DASHBOARD (WEB)

### Bước 1: Chạy Web App

Web app đã chạy sẵn ở:
```
http://localhost:3000
```

Nếu chưa chạy, gõ trong terminal:
```bash
cd /vercel/share/v0-project
pnpm dev
```

Mở browser: `http://localhost:3000` → GCS Dashboard sẽ hiển thị

---

## PHẦN 3: UPLOAD CODE LÊN ARDUINO

### Phương Án A: Arduino UNO (Serial Control)

**Bước 1:** Mở Arduino IDE

**Bước 2:** Copy code từ file:
```
arduino-firmware/antenna_control.ino
```

**Bước 3:** Dán vào Arduino IDE (Ctrl+A, rồi Delete, rồi Ctrl+V)

**Bước 4:** Chọn Board và Port:
- Tools > Board > Arduino UNO
- Tools > Port > COM3 (hoặc port của bạn)

**Bước 5:** Upload
- Nhấn Upload (Ctrl+U)
- Chờ "Done uploading"

**Bước 6:** Test bằng Serial Monitor
- Tools > Serial Monitor
- Baud rate: 115200
- Gửi lệnh: `DEPLOY` hoặc `RETRACT` hoặc `SET:45`
- Servo sẽ quay!

---

## PHẦN 4: UPLOAD CODE LÊN ESP32

### Bước 1: Cài đặt Arduino IDE cho ESP32

1. File > Preferences
2. Paste vào "Additional boards manager URLs":
   ```
   https://dl.espressif.com/dl/package_esp32_index.json
   ```
3. Click OK

4. Tools > Board > Board Manager
5. Tìm "esp32" bởi Espressif Systems
6. Click Install (chọn phiên bản mới nhất)

### Bước 2: Upload Firmware

1. Copy code từ file:
   ```
   esp32-firmware/simple_test.ino
   ```

2. Arduino IDE > Dán code

3. Chỉnh sửa WiFi credentials (dòng 19-20):
   ```cpp
   const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
   const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";
   ```

4. Tools > Board > ESP32 > ESP32 Dev Module

5. Tools > Port > COM (tìm port của ESP32)

6. Upload (Ctrl+U)

7. Khi upload xong, mở Serial Monitor (115200 baud)
   - Xem IP của ESP32
   - VD: `192.168.1.100`

---

## PHẦN 5: KẾT NỐI GCS VỚI ARDUINO/ESP32

### Với Arduino UNO (Serial):

GCS Dashboard tự động phát hiện cổng Serial:
1. Mở GCS Dashboard: `http://localhost:3000`
2. Chọn cổng COM từ dropdown
3. Click "Connect"
4. Thử gửi lệnh từ dashboard

### Với ESP32 (WiFi):

1. Mở Serial Monitor (baud 115200)
2. Tìm dòng: `[WiFi] Connected! IP: 192.168.1.100`
3. Ghi nhớ IP này

4. Mở GCS Dashboard
5. Nhập: `ws://192.168.1.100:81`
6. Click "Connect"

---

## PHẦN 6: ĐIỀU KHIỂN ANTENNA TỪ DASHBOARD

### Các tính năng:

1. **Antenna Control Panel** (phía trái)
   - Slider điều chỉnh góc (0-90 độ)
   - Nút "Deploy" (90°) / "Retract" (0°)
   - Nút "Send" gửi lệnh
   - Hiển thị trạng thái antenna

2. **Status Panel**
   - Kết nối WiFi
   - Điện áp pin
   - Thời gian kết nối

3. **Telemetry Charts** (nếu có cảm biến)
   - Gia tốc X/Y/Z
   - Nhiệt độ/Áp suất (nếu có BMP280)

---

## PHẦN 7: LỆNH ĐIỀU KHIỂN

### Arduino UNO (qua Serial Monitor):

```
DEPLOY      → Mở antenna (90°)
RETRACT     → Đóng antenna (0°)
SET:45      → Đặt góc 45°
STATUS      → Kiểm tra trạng thái
TEST        → Quay servo thử
```

### ESP32 (qua WebSocket):

Dashboard gửi tự động:
```
CMD:ANTENNA:DEPLOY:90
CMD:ANTENNA:RETRACT:0
CMD:ANTENNA:SET:45
```

---

## PHẦN 8: KHẮC PHỤC SỰ CỐ

### Servo không quay

**Kiểm tra:**
1. Pin 9 (Arduino) hoặc GPIO13 (ESP32) có xung PWM không?
2. Servo có nhận điện không? (LED đỏ trên servo sáng?)
3. Thử lệnh `TEST` để quay servo tay

### Arduino không phát hiện

**Giải pháp:**
1. Cài đặt CH340 driver (nếu dùng clone Arduino)
2. Chọn đúng Board và Port
3. Kiểm tra cable USB

### ESP32 kết nối WiFi không được

**Giải pháp:**
1. Kiểm tra SSID và password đúng không
2. Xem Serial Monitor để xem lỗi
3. Reset ESP32 (nhấn nút RESET)

### Dashboard kết nối WebSocket lỗi

**Giải pháp:**
1. Kiểm tra IP của ESP32 đúng không
2. Đảm bảo ESP32 và máy tính cùng WiFi
3. Thử `ws://` thay vì `http://`

---

## PHẦN 9: TIẾN HÀNH CHẠY HỆ THỐNG

### Các bước theo thứ tự:

```
1. Chuẩn bị phần cứng (nối dây)
   ↓
2. Upload code lên Arduino/ESP32
   ↓
3. Chạy GCS Dashboard (http://localhost:3000)
   ↓
4. Kết nối dashboard với Arduino/ESP32
   ↓
5. Kiểm tra status → nếu "Connected" là OK!
   ↓
6. Điều khiển antenna từ dashboard
   → Servo sẽ quay!
   ↓
7. Xem telemetry trên dashboard
```

---

## PHẦN 10: TIẾP THEO

### Nâng cấp:
- Thêm cảm biến IMU (MPU6050) để xem dữ liệu gia tốc
- Thêm cảm biến nhiệt độ/áp suất (BMP280)
- Kết nối LoRa để liên lạc xa
- Lưu dữ liệu vào database

### Deploy lên production:
- Nhấn "Publish" trong v0 để deploy GCS lên Vercel
- Sẽ nhận URL công cộng để điều khiển từ bất kỳ đâu

---

## THAM KHẢO

- **Đặc tính SG90:** 0.1s/60°, 1.8kg/cm, 4.8-6V
- **Arduino Pins:** PWM pins: 3,5,6,9,10,11
- **ESP32 Pins:** Bất kỳ GPIO (9-16 bit PWM)

**Thành công rồi!** 🎉
