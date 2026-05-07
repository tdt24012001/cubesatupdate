# Hướng dẫn STM32 điều khiển Servo SG90 qua UART

## Tổng quan hệ thống

```
GCS (Browser) → WebSocket → ESP32 → UART → STM32 → PWM → Servo SG90
```

## Sơ đồ kết nối phần cứng

### STM32F103C8T6 (Blue Pill)

#### Servo SG90 → STM32
```
Servo SG90          STM32
----------          -----
Signal (vàng/cam) → PB1 (TIM3_CH4 PWM)
VCC (đỏ)          → 5V (từ nguồn ngoài, KHÔNG dùng 3.3V STM32)
GND (nâu/đen)     → GND
```

**⚠️ LƯU Ý:** Servo cần nguồn 5V riêng (adapter hoặc pin), không nối vào 3.3V của STM32!

#### ESP32 → STM32 (UART)
```
ESP32              STM32
-----              -----
GPIO17 (TX2)     → PA10 (USART1_RX)
GPIO16 (RX2)     ← PA9  (USART1_TX) [optional, để debug]
GND              → GND (chung)
```

## Cấu hình PWM

- **Tần số:** 50Hz (chu kỳ 20ms)
- **Pulse width:**
  - 0° → 1ms (1000µs)
  - 90° → 1.5ms (1500µs)
  - 180° → 2ms (2000µs)

## Format lệnh UART

### Từ ESP32 → STM32
```
CMD:SERVO:<angle>\n
```

Ví dụ:
- `CMD:SERVO:0\n` → Quay về 0°
- `CMD:SERVO:90\n` → Quay về 90°
- `CMD:SERVO:180\n` → Quay về 180°

### Từ STM32 → ESP32 (phản hồi)
```
SERVO:<angle>\r\n
```

## Compile và Upload

### Sử dụng STM32CubeIDE

1. Tạo project mới: STM32F103C8Tx
2. Copy code từ `stm32-firmware/servo_control_uart.c`
3. Cấu hình:
   - System Clock: 72MHz (HSE 8MHz)
   - USART1: 115200 baud
   - TIM3_CH4: PWM 50Hz
4. Build và flash qua ST-Link

### Sử dụng Keil µVision

1. Tạo project STM32F103C8
2. Add file `servo_control_uart.c`
3. Add CMSIS library
4. Build và flash

### Sử dụng PlatformIO

Tạo `platformio.ini`:
```ini
[env:bluepill_f103c8]
platform = ststm32
board = bluepill_f103c8
framework = cmsis
upload_protocol = stlink
```

## Test hệ thống

### 1. Test STM32 standalone (qua Serial Monitor)

Kết nối USB-TTL:
```
USB-TTL    STM32
-------    -----
TX       → PA10
RX       ← PA9
GND      → GND
```

Mở Serial Monitor (115200 baud), gửi:
```
CMD:SERVO:0
CMD:SERVO:90
CMD:SERVO:180
```

### 2. Test toàn bộ hệ thống

1. Upload firmware ESP32 (`esp32-firmware/cubesat_gcs_receiver/`)
2. Upload firmware STM32 (`stm32-firmware/servo_control_uart.c`)
3. Kết nối UART giữa ESP32 và STM32
4. Mở GCS Dashboard (http://localhost:3000)
5. Kết nối WebSocket tới ESP32
6. Dùng Servo Control panel để điều khiển

## Troubleshooting

### Servo không quay
- ✅ Kiểm tra nguồn 5V cho servo (đủ dòng, ít nhất 500mA)
- ✅ Kiểm tra GND chung giữa STM32, ESP32, và nguồn servo
- ✅ Kiểm tra chân PB1 có xuất PWM (dùng oscilloscope hoặc LED)

### Không nhận lệnh từ ESP32
- ✅ Kiểm tra kết nối UART: ESP32 TX2 → STM32 PA10
- ✅ Kiểm tra baud rate: 115200 (cả 2 bên)
- ✅ Kiểm tra GND chung
- ✅ Dùng Serial Monitor để test trực tiếp STM32

### Servo rung hoặc không ổn định
- ✅ Thêm tụ 100µF-470µF song song với nguồn servo
- ✅ Dùng nguồn riêng cho servo, không dùng chung với STM32
- ✅ Kiểm tra dây tín hiệu không quá dài (< 30cm)

## Mở rộng

### Điều khiển nhiều servo

Thêm các chân PWM khác:
- PB0 → TIM3_CH3
- PA6 → TIM3_CH1
- PA7 → TIM3_CH2

### Thêm feedback vị trí

Nếu dùng servo có encoder, đọc vị trí thực tế và gửi về GCS qua telemetry.

### Smooth motion

Thêm ramping để servo di chuyển mượt mà:
```c
void Servo_SmoothMove(uint16_t targetAngle, uint16_t speed) {
    // Implement gradual angle change
}
```
