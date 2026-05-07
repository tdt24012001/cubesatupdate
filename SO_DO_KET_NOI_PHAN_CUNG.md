# 🔌 SƠ ĐỒ KẾT NỐI PHẦN CỨNG

## 📡 HỆ THỐNG HOÀN CHỈNH

```
┌─────────────────────────────────────────────────────────────┐
│                    CUBESAT (STM32F103C8T6)                  │
│                                                             │
│  Sensors:                    Communication:                │
│  - INA219 (I2C)             - NRF24L01 (SPI)              │
│  - MPU6050 (I2C)            - CH340 (UART Debug)          │
│  - AHT20 (I2C)                                            │
│  - BMP280 (I2C)                                           │
│  - MQ7 (Analog)                                           │
│  - GPS NEO-6M (UART)                                      │
│  - microSD (SPI)                                          │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ RF 2.4GHz
                              │ (NRF24L01)
                              ↓
┌─────────────────────────────────────────────────────────────┐
│              GROUND STATION (ESP32 DevKit V1)               │
│                                                             │
│  - NRF24L01 Receiver (SPI)                                 │
│  - WiFi Module (Built-in)                                  │
│  - WebSocket Server (Port 81)                              │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ WiFi
                              │ WebSocket
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                  GCS DASHBOARD (Browser)                    │
│                                                             │
│  - Real-time Telemetry Display                             │
│  - Charts & Graphs                                         │
│  - Antenna Control                                         │
│  - Packet Log                                              │
└─────────────────────────────────────────────────────────────┘
```

---

## 🛰️ CUBESAT - STM32F103C8T6

### Kết Nối I2C (Sensors)

| Thiết Bị | SDA Pin | SCL Pin | Địa Chỉ I2C |
|----------|---------|---------|-------------|
| INA219   | PB7     | PB6     | 0x40        |
| MPU6050  | PB7     | PB6     | 0x68        |
| AHT20    | PB7     | PB6     | 0x38        |
| BMP280   | PB7     | PB6     | 0x76/0x77   |

**Lưu ý:** Tất cả cảm biến I2C dùng chung bus (PB7/PB6)

### Kết Nối SPI

| Thiết Bị   | CS Pin | CE Pin | SCK Pin | MISO Pin | MOSI Pin |
|------------|--------|--------|---------|----------|----------|
| microSD    | PA4    | -      | PA5     | PA6      | PA7      |
| NRF24L01   | PB12   | PB10   | PB13    | PB14     | PB15     |

### Kết Nối UART

| Thiết Bị    | TX Pin | RX Pin | Baud Rate |
|-------------|--------|--------|-----------|
| GPS NEO-6M  | PA3    | PA2    | 9600      |
| CH340 Debug | PA10   | PA9    | 115200    |

### Kết Nối Analog

| Cảm Biến | Pin  | Ghi Chú                    |
|----------|------|----------------------------|
| MQ7 (CO) | PA0  | Qua mạch chia áp 0-3.3V   |
| GP2Y1014 | PA1  | Cảm biến bụi (optional)   |

### Kết Nối GPIO

| Chức Năng | Pin  | Ghi Chú           |
|-----------|------|-------------------|
| LED Ctrl  | PB0  | Điều khiển LED    |

---

## 📡 GROUND STATION - ESP32 DevKit V1

### Kết Nối NRF24L01

```
ESP32 Pin    NRF24L01 Pin    Ghi Chú
---------    ------------    -------
GPIO5        CSN             Chip Select
GPIO4        CE              Chip Enable
GPIO18       SCK             SPI Clock
GPIO19       MISO            Master In Slave Out
GPIO23       MOSI            Master Out Slave In
3.3V         VCC             Nguồn 3.3V
GND          GND             Ground
```

**⚠️ QUAN TRỌNG:**
- NRF24L01 chỉ hoạt động với **3.3V**, KHÔNG dùng 5V!
- Nếu tín hiệu yếu, dùng module NRF24L01+ có LDO và tụ lọc
- Hoặc thêm tụ 10µF giữa VCC và GND

### Sơ Đồ Kết Nối Chi Tiết

```
         ESP32 DevKit V1
    ┌─────────────────────┐
    │                     │
    │  3V3 ●──────────────┼──● VCC
    │  GND ●──────────────┼──● GND      NRF24L01
    │                     │  │ CE  ●────┼──● GPIO4
    │ GPIO5 ●─────────────┼──● CSN
    │GPIO18 ●─────────────┼──● SCK
    │GPIO19 ●─────────────┼──● MISO
    │GPIO23 ●─────────────┼──● MOSI
    │                     │
    │  USB ●──────────────┼──→ PC (Upload & Debug)
    │                     │
    └─────────────────────┘
```

---

## 🔧 HƯỚNG DẪN LẮP RÁP

### Bước 1: Chuẩn Bị Linh Kiện

**CubeSat (STM32):**
- [ ] STM32F103C8T6 Blue Pill
- [ ] NRF24L01 Module (Transmitter)
- [ ] INA219 (Đo điện áp/dòng)
- [ ] MPU6050 (IMU)
- [ ] AHT20 (Nhiệt độ/Độ ẩm)
- [ ] BMP280 (Áp suất)
- [ ] MQ7 (CO sensor)
- [ ] GPS NEO-6M
- [ ] microSD Card Module
- [ ] Dây nhảy

**Ground Station (ESP32):**
- [ ] ESP32 DevKit V1
- [ ] NRF24L01 Module (Receiver)
- [ ] Tụ 10µF (optional, cho NRF24)
- [ ] Dây nhảy
- [ ] Cáp USB

### Bước 2: Kết Nối STM32

1. **Kết nối I2C Bus:**
   - Nối tất cả SDA → PB7
   - Nối tất cả SCL → PB6
   - Nối VCC → 3.3V
   - Nối GND → GND

2. **Kết nối NRF24L01:**
   - Theo bảng SPI ở trên
   - **Lưu ý:** Dùng 3.3V, không dùng 5V!

3. **Kết nối GPS:**
   - GPS TX → STM32 RX (PA2)
   - GPS RX → STM32 TX (PA3)

4. **Kết nối MQ7:**
   - AOUT → PA0 (qua chia áp nếu cần)

### Bước 3: Kết Nối ESP32

1. **Kết nối NRF24L01:**
   - Theo sơ đồ ở trên
   - Thêm tụ 10µF giữa VCC-GND (gần module)

2. **Kết nối USB:**
   - Cắm vào máy tính để upload code

### Bước 4: Kiểm Tra Kết Nối

**STM32:**
```cpp
// Test I2C Scanner
Wire.begin();
for (byte i = 1; i < 127; i++) {
  Wire.beginTransmission(i);
  if (Wire.endTransmission() == 0) {
    Serial.print("Found: 0x");
    Serial.println(i, HEX);
  }
}
```

**ESP32:**
```cpp
// Test NRF24L01
if (!radio.begin()) {
  Serial.println("NRF24 FAILED!");
} else {
  Serial.println("NRF24 OK!");
}
```

---

## ⚡ NGUỒN ĐIỆN

### STM32 CubeSat

**Tùy chọn 1: USB (Development)**
- Cắm USB vào máy tính
- Điện áp: 5V → LDO → 3.3V

**Tùy chọn 2: Pin Li-ion (Thực tế)**
- Pin 3.7V Li-ion
- Qua INA219 để đo
- Cấp cho STM32 và sensors

### ESP32 Ground Station

**Tùy chọn 1: USB**
- Cắm USB vào máy tính hoặc adapter 5V

**Tùy chọn 2: Pin**
- Pin 3.7V Li-ion qua VIN pin

---

## 🧪 KIỂM TRA HOẠT ĐỘNG

### Test 1: STM32 Sensors

```
[I2C] Found device at 0x40 (INA219)
[I2C] Found device at 0x68 (MPU6050)
[I2C] Found device at 0x38 (AHT20)
[I2C] Found device at 0x76 (BMP280)
[GPS] Satellites: 8
[NRF24] TX OK
```

### Test 2: ESP32 Receiver

```
[NRF24] Initializing... OK
[WIFI] Connected! IP: 192.168.1.100
[RX #1] 1000,3.70,150.5,22.5,55.2,1013.25,...
```

### Test 3: GCS Dashboard

- Mở http://localhost:3000
- Kết nối ws://192.168.1.100:81
- Thấy dữ liệu real-time

---

## 🔍 TROUBLESHOOTING

### NRF24L01 không hoạt động

**Triệu chứng:**
- `radio.begin()` trả về false
- Không nhận/gửi được dữ liệu

**Giải pháp:**
1. Kiểm tra nguồn 3.3V (KHÔNG dùng 5V!)
2. Thêm tụ 10µF gần module
3. Kiểm tra kết nối SPI
4. Thử module khác (NRF24 dễ hỏng)
5. Giảm khoảng cách xuống < 5m để test

### I2C Sensors không phát hiện

**Triệu chứng:**
- I2C Scanner không thấy địa chỉ

**Giải pháp:**
1. Kiểm tra SDA/SCL đúng chân
2. Kiểm tra nguồn 3.3V
3. Thử pull-up resistor 4.7kΩ (nếu cần)
4. Test từng sensor riêng lẻ

### GPS không có tín hiệu

**Triệu chứng:**
- Satellites = 0

**Giải pháp:**
1. Đặt GPS gần cửa sổ/ngoài trời
2. Chờ 2-5 phút để GPS lock
3. Kiểm tra TX/RX đúng chân

---

## 📐 KÍCH THƯỚC & LAYOUT

### CubeSat PCB (Đề xuất)

```
10cm × 10cm × 10cm (1U CubeSat)

Layer 1: STM32 + Sensors
Layer 2: NRF24L01 + GPS
Layer 3: Battery + Power Management
Layer 4: microSD + Antenna Deploy
```

### Ground Station Box

```
15cm × 10cm × 5cm

- ESP32 + NRF24L01
- Antenna (external)
- USB Power
```

---

## ✅ CHECKLIST HOÀN THÀNH

- [ ] Tất cả sensors kết nối đúng
- [ ] NRF24L01 hoạt động (TX/RX)
- [ ] STM32 đọc được sensors
- [ ] ESP32 nhận được RF
- [ ] WiFi kết nối thành công
- [ ] GCS hiển thị telemetry
- [ ] Biểu đồ vẽ đường
- [ ] Khoảng cách RF > 10m

**Chúc bạn lắp ráp thành công!** 🚀
