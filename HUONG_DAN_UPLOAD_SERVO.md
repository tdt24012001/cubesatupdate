# Hướng dẫn Upload Firmware - Servo SG90 Control

## Tổng quan luồng hoạt động

```
GCS (Web) → WebSocket → ESP32 → UART → STM32 → PWM PB1 → Servo SG90
```

---

## BƯỚC 1: Upload firmware ESP32

### File cần upload
`esp32-firmware/cubesat_gcs_receiver/cubesat_gcs_receiver.ino`

### Cài đặt Arduino IDE
1. Mở **Arduino IDE**
2. Vào **File → Preferences**, thêm vào "Additional Board URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Vào **Tools → Board → Boards Manager**, tìm `esp32`, cài vào

### Cài thư viện cần thiết
Vào **Tools → Manage Libraries**, cài:
- `WebSockets` by Markus Sattler
- `RF24` by TMRh20

### Sửa WiFi trước khi upload
Mở file, sửa 2 dòng:
```cpp
const char* WIFI_SSID     = "Tên_WiFi_của_bạn";
const char* WIFI_PASSWORD = "Mật_khẩu_WiFi";
```

### Upload
1. Cắm ESP32 vào máy tính qua USB
2. **Tools → Board** → chọn `ESP32 Dev Module`
3. **Tools → Port** → chọn cổng COM của ESP32
4. Nhấn **Upload** (→)
5. Mở **Serial Monitor** (115200 baud), thấy IP address là thành công

### Kết nối phần cứng ESP32
```
ESP32 GPIO17 (TX2) ──────→ STM32 PA10 (RX)
ESP32 GPIO16 (RX2) ←────── STM32 PA9  (TX)
ESP32 GND          ──────→ STM32 GND
```

---

## BƯỚC 2: Upload firmware STM32

### File cần upload
`stm32-firmware/servo_control_uart.c`

### Dùng STM32CubeIDE (khuyến nghị)

1. Mở **STM32CubeIDE**
2. **File → New → STM32 Project**
3. Tìm board: `STM32F103C8T6` → Next → Finish
4. Trong project, mở `Core/Src/main.c`
5. **Xóa toàn bộ nội dung** `main.c` và paste code từ `stm32-firmware/servo_control_uart.c` vào
6. **Project → Build** (Ctrl+B)
7. Cắm ST-Link vào STM32 và máy tính
8. **Run → Debug** hoặc **Run → Run** để flash

### Dùng PlatformIO (VS Code)

Tạo file `platformio.ini` trong thư mục `stm32-firmware/`:
```ini
[env:bluepill_f103c8]
platform = ststm32
board = bluepill_f103c8
framework = cmsis
upload_protocol = stlink
```
Rồi chạy: **PlatformIO: Upload**

### Kết nối ST-Link → STM32
```
ST-Link    STM32
-------    -----
SWDIO   → PA13
SWDCLK  → PA14
GND     → GND
3.3V    → 3.3V
```

---

## BƯỚC 3: Kết nối phần cứng Servo SG90

```
Servo SG90          STM32 Blue Pill
----------          ---------------
Signal (vàng) ───→ PB1
VCC (đỏ)      ───→ Nguồn 5V NGOÀI (không dùng 3.3V STM32!)
GND (nâu)     ───→ GND chung
```

> ⚠️ Servo SG90 cần nguồn 5V riêng ít nhất 500mA.
> GND của nguồn 5V phải nối chung với GND của STM32 và ESP32.

---

## BƯỚC 4: Chạy GCS Dashboard

```bash
npm run dev
```

Mở trình duyệt: `http://localhost:3000`

1. Nhập địa chỉ WebSocket: `ws://<IP_ESP32>:81`
   (IP lấy từ Serial Monitor của ESP32)
2. Nhấn **Connect**
3. Dùng panel **Servo SG90 (STM32 PB1)** để điều khiển

---

## Kiểm tra hoạt động

| Bước | Kiểm tra | Kết quả mong đợi |
|------|----------|-----------------|
| 1 | Serial Monitor ESP32 | Hiện IP, "Ready!" |
| 2 | Serial Monitor STM32 | Hiện "STM32 Servo Ready" |
| 3 | GCS Connect | Badge chuyển ONLINE |
| 4 | Kéo slider → Send | Servo quay đúng góc |
| 5 | Serial Monitor ESP32 | `[SERVO] Forwarded to STM32: angle=90` |
| 6 | Serial Monitor STM32 | `SERVO:90` |

---

## Lỗi thường gặp

**Servo không quay**
- Kiểm tra nguồn 5V cho servo
- Kiểm tra GND chung 3 thiết bị
- Đo chân PB1 bằng đồng hồ: phải có xung PWM ~50Hz

**STM32 không nhận lệnh**
- Kiểm tra dây: ESP32 TX2 (GPIO17) → STM32 PA10
- Baud rate phải là 115200 cả 2 bên
- Test trực tiếp: dùng USB-TTL gửi `CMD:SERVO:90` vào PA10

**GCS không kết nối được ESP32**
- Kiểm tra ESP32 và máy tính cùng WiFi
- Kiểm tra IP đúng chưa (xem Serial Monitor)
- Tắt firewall Windows tạm thời
