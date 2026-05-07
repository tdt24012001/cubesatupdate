# Sơ đồ hệ thống điều khiển Servo

## Kiến trúc tổng quan

```
┌─────────────────────────────────────────────────────────────────┐
│                         GCS Dashboard                            │
│                      (Next.js Web App)                           │
│                                                                   │
│  ┌──────────────────────────────────────────────────────────┐  │
│  │  Servo Control Panel                                      │  │
│  │  - Slider: 0-180°                                         │  │
│  │  - Visual gauge                                           │  │
│  │  - Quick presets (0°, 90°, 180°)                         │  │
│  │  - Send button                                            │  │
│  └──────────────────────────────────────────────────────────┘  │
└───────────────────────────┬─────────────────────────────────────┘
                            │ WebSocket
                            │ ws://192.168.x.x:81
                            │ CMD:SERVO:<angle>
                            ▼
┌─────────────────────────────────────────────────────────────────┐
│                         ESP32 DevKit                             │
│                                                                   │
│  ┌─────────────┐         ┌──────────────┐                       │
│  │  WebSocket  │────────▶│ UART Serial2 │                       │
│  │   Server    │         │  TX: GPIO17  │                       │
│  │   Port 81   │         │  RX: GPIO16  │                       │
│  └─────────────┘         └──────┬───────┘                       │
│                                  │                                │
│  ┌─────────────┐                │                                │
│  │  NRF24L01   │                │ 115200 baud                   │
│  │  Receiver   │                │ CMD:SERVO:<angle>\n           │
│  │  (Telemetry)│                │                                │
│  └─────────────┘                │                                │
└─────────────────────────────────┼────────────────────────────────┘
                                  │
                                  │ UART
                                  │
                                  ▼
┌─────────────────────────────────────────────────────────────────┐
│                      STM32F103C8T6                               │
│                                                                   │
│  ┌──────────────┐         ┌──────────────┐                      │
│  │   USART1     │────────▶│  Command     │                      │
│  │   PA10 (RX)  │         │  Parser      │                      │
│  │   PA9  (TX)  │         └──────┬───────┘                      │
│  └──────────────┘                │                               │
│                                  │                               │
│                                  ▼                               │
│                         ┌─────────────────┐                      │
│                         │   TIM3_CH4      │                      │
│                         │   PWM 50Hz      │                      │
│                         │   PB1 output    │                      │
│                         └────────┬────────┘                      │
│                                  │                               │
│  ┌──────────────┐                │                               │
│  │  NRF24L01    │                │                               │
│  │  Transmitter │                │                               │
│  │  (Telemetry) │                │                               │
│  └──────────────┘                │                               │
└─────────────────────────────────┼────────────────────────────────┘
                                  │ PWM Signal
                                  │ 1-2ms pulse
                                  │ 20ms period
                                  ▼
                         ┌─────────────────┐
                         │   Servo SG90    │
                         │   0-180°        │
                         │   Signal: PB1   │
                         │   VCC: 5V       │
                         │   GND: GND      │
                         └─────────────────┘
```

## Luồng dữ liệu chi tiết

### 1. Lệnh điều khiển (GCS → Servo)

```
User action (slider/button)
    ↓
ServoControl component
    ↓
onSendCommand("CMD:SERVO:90")
    ↓
WebSocket.send()
    ↓
ESP32 WebSocket Server (port 81)
    ↓
webSocketEvent() handler
    ↓
Parse command: "CMD:SERVO:90"
    ↓
Serial2.print("CMD:SERVO:90\n")
    ↓
STM32 USART1_IRQHandler()
    ↓
Buffer until '\n'
    ↓
ProcessCommand()
    ↓
atoi() → angle = 90
    ↓
Servo_SetAngle(90)
    ↓
Calculate pulse: 1500µs
    ↓
TIM3->CCR4 = 1500
    ↓
PWM output on PB1
    ↓
Servo rotates to 90°
```

### 2. Telemetry (STM32 → GCS)

```
STM32 sensors
    ↓
NRF24L01 TX (STM32)
    ↓
RF 2.4GHz
    ↓
NRF24L01 RX (ESP32)
    ↓
radio.read()
    ↓
WebSocket.broadcastTXT()
    ↓
GCS Dashboard
    ↓
Display telemetry
```

## Timing diagram

```
Time (ms)    GCS          ESP32         STM32         Servo
─────────────────────────────────────────────────────────────
0            Click 90°
             │
1            └──WS──────▶ Receive
                          │
2                         └──UART────▶ Parse
                                       │
3                                      └──PWM────▶ Start move
                                                   │
4                                                  │ Moving...
...                                                │
50                                                 └─ Reach 90°
```

## Kết nối phần cứng

### ESP32 Pinout
```
                    ┌─────────────┐
                    │   ESP32     │
                    │             │
    NRF24 CE  ◄─────┤ GPIO4       │
    NRF24 CSN ◄─────┤ GPIO5       │
    NRF24 SCK ◄─────┤ GPIO18      │
    NRF24 MISO ─────┤ GPIO19      │
    NRF24 MOSI ◄────┤ GPIO23      │
                    │             │
    STM32 RX  ◄─────┤ GPIO17 (TX2)│
    STM32 TX  ──────┤ GPIO16 (RX2)│
                    │             │
                    └─────────────┘
```

### STM32 Pinout
```
                    ┌─────────────┐
                    │   STM32     │
                    │   F103C8    │
                    │             │
    ESP32 TX  ──────┤ PA10 (RX1)  │
    ESP32 RX  ◄─────┤ PA9  (TX1)  │
                    │             │
    Servo SIG ◄─────┤ PB1 (TIM3CH4)│
                    │             │
    NRF24 CE  ◄─────┤ PA4         │
    NRF24 CSN ◄─────┤ PA3         │
    NRF24 SCK ◄─────┤ PA5         │
    NRF24 MISO ─────┤ PA6         │
    NRF24 MOSI ◄────┤ PA7         │
                    │             │
                    └─────────────┘
```

### Nguồn điện
```
┌──────────┐
│ 5V Power │ (Adapter hoặc pin)
│  Supply  │
└────┬─────┘
     │
     ├──────────▶ Servo VCC (đỏ)
     │
     └──────────▶ (Optional) ESP32 VIN
                 (nếu không dùng USB)

GND chung: STM32 - ESP32 - Servo - Power Supply
```

## Protocol format

### WebSocket messages (GCS ↔ ESP32)

#### Command (GCS → ESP32)
```json
"CMD:SERVO:90"
```

#### Acknowledgment (ESP32 → GCS)
```json
{
  "type": "SERVO_ACK",
  "angle": 90
}
```

#### Telemetry (ESP32 → GCS)
```
TIME_MS,BUS_V,CURRENT,TEMP,HUMI,PRESS,AX,AY,AZ,GX,GY,GZ,CO_RAW,LAT,LON,ALT,SATS
```

### UART messages (ESP32 ↔ STM32)

#### Command (ESP32 → STM32)
```
CMD:SERVO:90\n
```

#### Response (STM32 → ESP32)
```
SERVO:90\r\n
```

## PWM Signal details

```
Servo SG90 PWM (50Hz = 20ms period)

0° position:
  ┌─┐                                        ┌─┐
  │ │                                        │ │
──┘ └────────────────────────────────────────┘ └──
  |←1ms→|                                    
  |←────────────── 20ms ──────────────────→|

90° position:
  ┌──┐                                       ┌──┐
  │  │                                       │  │
──┘  └───────────────────────────────────────┘  └──
  |←1.5ms→|
  |←────────────── 20ms ──────────────────→|

180° position:
  ┌───┐                                      ┌───┐
  │   │                                      │   │
──┘   └──────────────────────────────────────┘   └──
  |←2ms→|
  |←────────────── 20ms ──────────────────→|
```

## Latency analysis

| Stage | Time | Notes |
|-------|------|-------|
| User click → WebSocket send | ~10ms | Browser processing |
| WebSocket transmission | ~5-20ms | WiFi latency |
| ESP32 processing | ~1ms | Parse + UART send |
| UART transmission | ~1ms | 115200 baud, ~15 bytes |
| STM32 processing | ~1ms | Parse + PWM update |
| Servo response | ~50-200ms | Mechanical movement |
| **Total** | **~70-230ms** | End-to-end |

## Error handling

```
GCS                ESP32              STM32
 │                  │                  │
 │──CMD:SERVO:90──▶│                  │
 │                  │──CMD:SERVO:90──▶│
 │                  │                  │
 │                  │◀──SERVO:90──────│ (ACK)
 │◀─SERVO_ACK:90───│                  │
 │                  │                  │
 │                  │                  │
 │──CMD:SERVO:999─▶│                  │ (Invalid)
 │                  │──CMD:SERVO:180─▶│ (Clamped)
 │                  │                  │
 │◀─SERVO_ACK:180──│                  │
```

Constraints:
- Angle clamped to 0-180° at ESP32
- Invalid commands ignored at STM32
- Timeout: 5s (no response → connection lost)
