# 🛰️ CubeSat Ground Control Station (GCS)

Hệ thống giám sát và điều khiển vệ tinh CubeSat theo thời gian thực.

![Status](https://img.shields.io/badge/status-active-success.svg)
![Platform](https://img.shields.io/badge/platform-STM32%20%7C%20ESP32-blue.svg)
![License](https://img.shields.io/badge/license-MIT-blue.svg)

---

## 📋 Mục Lục

- [Tổng Quan](#-tổng-quan)
- [Tính Năng](#-tính-năng)
- [Kiến Trúc Hệ Thống](#-kiến-trúc-hệ-thống)
- [Yêu Cầu](#-yêu-cầu)
- [Cài Đặt](#-cài-đặt)
- [Sử Dụng](#-sử-dụng)
- [Format Dữ Liệu](#-format-dữ-liệu)
- [Screenshots](#-screenshots)
- [Troubleshooting](#-troubleshooting)
- [Đóng Góp](#-đóng-góp)

---

## 🎯 Tổng Quan

GCS (Ground Control Station) là hệ thống trạm mặt đất để giám sát và điều khiển vệ tinh CubeSat. Hệ thống nhận dữ liệu telemetry từ vệ tinh qua truyền thông RF (NRF24L01) và hiển thị trên giao diện web real-time.

### Đặc Điểm Chính

- ✅ Hiển thị telemetry real-time (~1Hz)
- ✅ Biểu đồ thời gian thực
- ✅ Điều khiển antenna servo
- ✅ Lưu trữ packet log
- ✅ Giao diện responsive (desktop/mobile)
- ✅ Demo mode (không cần phần cứng)

---

## 🚀 Tính Năng

### 1. Hiển Thị Telemetry

**Power System:**
- Bus Voltage (V)
- Current (mA)
- System Uptime

**Environmental:**
- Temperature (°C)
- Humidity (%)
- Pressure (hPa)
- CO Level (raw ADC)

**GPS:**
- Latitude / Longitude
- Altitude (m)
- Number of Satellites

**IMU (MPU6050):**
- Accelerometer X/Y/Z (m/s²)
- Gyroscope X/Y/Z (°/s)

### 2. Real-time Charts

- GPS Altitude
- Temperature
- Voltage & Current
- Pressure & Humidity

### 3. Antenna Control

- Điều chỉnh góc servo (0-90°)
- Deploy / Retract buttons
- Hiển thị trạng thái

### 4. Packet Log

- Lịch sử packets nhận được
- Timestamp
- Export CSV (planned)

---

## 🏗️ Kiến Trúc Hệ Thống

```
┌──────────────┐
│   STM32      │  ← Sensors (I2C, SPI, UART, Analog)
│  (CubeSat)   │
└──────┬───────┘
       │ SPI
       ↓
┌──────────────┐
│  NRF24L01    │  ← RF Transmitter (2.4GHz)
│ (Transmitter)│
└──────┬───────┘
       │ RF 2.4GHz (~50m)
       ↓
┌──────────────┐
│  NRF24L01    │  ← RF Receiver
│  (Receiver)  │
└──────┬───────┘
       │ SPI
       ↓
┌──────────────┐
│    ESP32     │  ← WebSocket Server (Port 81)
│ (Ground Stn) │
└──────┬───────┘
       │ WiFi WebSocket
       ↓
┌──────────────┐
│     GCS      │  ← Next.js + React + Tailwind
│  Dashboard   │
└──────────────┘
```

---

## 📦 Yêu Cầu

### Phần Cứng

**CubeSat (STM32):**
- STM32F103C8T6 Blue Pill
- NRF24L01 Module
- INA219 (Power monitor)
- MPU6050 (IMU)
- AHT20 (Temp/Humidity)
- BMP280 (Pressure)
- MQ7 (CO sensor)
- GPS NEO-6M
- microSD Card Module

**Ground Station:**
- ESP32 DevKit V1
- NRF24L01 Module
- WiFi Router (2.4GHz)

**Development:**
- Máy tính (Windows/Mac/Linux)
- Arduino IDE
- Node.js 18+
- pnpm

### Phần Mềm

**Arduino Libraries:**
- `RF24` by TMRh20
- `WebSockets` by Markus Sattler
- `Adafruit_Sensor`
- `Adafruit_MPU6050`
- `Adafruit_BMP280`
- `Adafruit_INA219`
- `TinyGPS++`

**Web Stack:**
- Next.js 14
- React 18
- TypeScript
- Tailwind CSS
- shadcn/ui
- Recharts

---

## 🔧 Cài Đặt

### 1. Clone Repository

```bash
git clone <repository-url>
cd cubesat-gcs
```

### 2. Cài Đặt Dependencies

```bash
pnpm install
```

### 3. Upload Firmware ESP32

1. Mở `esp32-firmware/cubesat_gcs_receiver.ino` trong Arduino IDE
2. Sửa WiFi credentials:
   ```cpp
   const char* WIFI_SSID = "YourWiFi";
   const char* WIFI_PASSWORD = "YourPassword";
   ```
3. Chọn Board: **ESP32 Dev Module**
4. Upload

### 4. Ghi Nhớ IP ESP32

Mở Serial Monitor (115200 baud), tìm dòng:
```
[WIFI] IP Address: 192.168.1.100
```

---

## 🎮 Sử Dụng

### Bước 1: Chạy GCS Dashboard

```bash
pnpm dev
```

Mở browser: **http://localhost:3000**

### Bước 2: Kết Nối ESP32

1. Trong panel "ESP32 Connection"
2. Nhập: `ws://192.168.1.100:81` (thay IP của bạn)
3. Click **Connect**

### Bước 3: Chạy STM32 CubeSat

Upload code STM32, bật nguồn. Dữ liệu sẽ tự động hiển thị trên GCS.

### Demo Mode (Không Cần Phần Cứng)

1. Click **Start Demo** trong panel "Demo Mode"
2. GCS sẽ tự động tạo dữ liệu giả để test

---

## 📊 Format Dữ Liệu

### Telemetry Packet (CSV)

```
TIME_MS,BUS_V,CURRENT,TEMP,HUMI,PRESS,AX,AY,AZ,GX,GY,GZ,CO_RAW,LAT,LON,ALT,SATS
```

### Ví Dụ

```
1000,3.70,150.5,22.5,55.2,1013.25,0.05,-0.02,9.81,0.5,-0.3,0.1,350,21.0285,105.8542,15.5,8
```

### Giải Thích

| Field    | Unit  | Description                |
|----------|-------|----------------------------|
| TIME_MS  | ms    | System uptime              |
| BUS_V    | V     | Bus voltage                |
| CURRENT  | mA    | Current consumption        |
| TEMP     | °C    | Temperature                |
| HUMI     | %     | Humidity                   |
| PRESS    | hPa   | Atmospheric pressure       |
| AX/AY/AZ | m/s²  | Accelerometer X/Y/Z        |
| GX/GY/GZ | °/s   | Gyroscope X/Y/Z            |
| CO_RAW   | -     | CO sensor raw ADC value    |
| LAT      | °     | GPS Latitude               |
| LON      | °     | GPS Longitude              |
| ALT      | m     | GPS Altitude               |
| SATS     | -     | Number of GPS satellites   |

---

## 📸 Screenshots

### Dashboard Overview
![Dashboard](docs/screenshots/dashboard.png)

### Telemetry Grid
![Telemetry](docs/screenshots/telemetry.png)

### Real-time Charts
![Charts](docs/screenshots/charts.png)

### Antenna Control
![Antenna](docs/screenshots/antenna.png)

---

## 🔍 Troubleshooting

### ESP32 không kết nối WiFi

**Giải pháp:**
- Kiểm tra SSID/Password
- Dùng WiFi 2.4GHz (ESP32 không hỗ trợ 5GHz)
- Reset ESP32

### GCS không kết nối WebSocket

**Giải pháp:**
- Kiểm tra IP đúng
- Đảm bảo cùng mạng WiFi
- Tắt firewall tạm thời
- Thử `ws://` thay vì `wss://`

### Không nhận được dữ liệu từ STM32

**Giải pháp:**
- Kiểm tra NRF24L01 kết nối đúng
- Đảm bảo địa chỉ pipe giống nhau: `"00001"`
- Giảm khoảng cách < 10m để test
- Thêm tụ 10µF cho NRF24L01

### Dữ liệu hiển thị sai

**Giải pháp:**
- Kiểm tra format CSV đúng
- Đảm bảo đủ 17 trường
- Kiểm tra Serial Monitor của ESP32

---

## 📚 Tài Liệu

- [Hướng Dẫn Kết Nối GCS](HUONG_DAN_KET_NOI_GCS.md)
- [Sơ Đồ Kết Nối Phần Cứng](SO_DO_KET_NOI_PHAN_CUNG.md)
- [ESP32 Upload Guide](ESP32_UPLOAD_GUIDE.md)
- [Arduino Guide](ARDUINO_GUIDE.md)

---

## 🛠️ Tech Stack

**Frontend:**
- Next.js 14 (App Router)
- React 18
- TypeScript
- Tailwind CSS
- shadcn/ui components
- Recharts (charts)
- Lucide Icons

**Backend:**
- WebSocket (real-time communication)
- ESP32 WebSocket Server

**Hardware:**
- STM32F103C8T6
- ESP32 DevKit V1
- NRF24L01 (2.4GHz RF)

---

## 📈 Roadmap

- [x] Real-time telemetry display
- [x] Charts & graphs
- [x] Antenna control
- [x] Demo mode
- [ ] Data export (CSV/JSON)
- [ ] Historical data playback
- [ ] Map view (GPS tracking)
- [ ] Alert system
- [ ] Multi-satellite support
- [ ] Mobile app

---

## 🤝 Đóng Góp

Contributions are welcome! Please feel free to submit a Pull Request.

1. Fork the project
2. Create your feature branch (`git checkout -b feature/AmazingFeature`)
3. Commit your changes (`git commit -m 'Add some AmazingFeature'`)
4. Push to the branch (`git push origin feature/AmazingFeature`)
5. Open a Pull Request

---

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 👥 Authors

- **Trường** - *GCS Dashboard Development*
- **Minh** - *Communication System (NRF24L01)*
- **Thơi** - *STM32 Firmware & Sensors*
- **Bình** - *CFD Simulation*

---

## 🙏 Acknowledgments

- Inspired by real CubeSat missions
- Built with modern web technologies
- Thanks to the open-source community

---

## 📞 Contact

For questions or support, please open an issue on GitHub.

---

**Made with ❤️ for CubeSat enthusiasts**

🚀 Happy satellite tracking! 🛰️
