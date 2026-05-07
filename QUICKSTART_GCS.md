# ⚡ QUICKSTART - Chạy GCS Trong 5 Phút

## 🎯 Mục Tiêu

Chạy GCS Dashboard và xem dữ liệu telemetry ngay lập tức (không cần phần cứng).

---

## 📋 Các Bước

### 1️⃣ Cài Đặt Dependencies (1 phút)

```bash
pnpm install
```

### 2️⃣ Chạy Development Server (30 giây)

```bash
pnpm dev
```

### 3️⃣ Mở Browser (10 giây)

Truy cập: **http://localhost:3000**

### 4️⃣ Bật Demo Mode (10 giây)

1. Tìm panel **"Demo Mode"** (bên trái)
2. Click nút **"Start Demo"**
3. ✅ Done! Dữ liệu sẽ hiển thị ngay!

---

## 🎉 Kết Quả

Bạn sẽ thấy:

- ✅ Telemetry cards cập nhật mỗi giây
- ✅ Biểu đồ vẽ đường real-time
- ✅ IMU data (accelerometer, gyroscope)
- ✅ GPS coordinates
- ✅ Power system (voltage, current)
- ✅ Environmental data (temp, humidity, pressure)

---

## 🔌 Kết Nối Với ESP32 Thật

### Bước 1: Upload Code ESP32

1. Mở `esp32-firmware/cubesat_gcs_receiver.ino`
2. Sửa WiFi:
   ```cpp
   const char* WIFI_SSID = "YourWiFi";
   const char* WIFI_PASSWORD = "YourPassword";
   ```
3. Upload lên ESP32
4. Mở Serial Monitor → Ghi nhớ IP (ví dụ: `192.168.1.100`)

### Bước 2: Kết Nối GCS

1. Trong GCS Dashboard
2. Panel **"ESP32 Connection"**
3. Nhập: `ws://192.168.1.100:81`
4. Click **"Connect"**
5. ✅ Done!

---

## 📊 Các Tính Năng

### Telemetry Display
- System Time
- Bus Voltage & Current
- Temperature, Humidity, Pressure
- CO Level
- GPS (Lat, Lon, Alt, Satellites)

### Real-time Charts
- GPS Altitude
- Temperature
- Voltage & Current
- Pressure & Humidity

### IMU Panel
- Accelerometer X/Y/Z
- Gyroscope X/Y/Z

### Antenna Control
- Điều chỉnh góc servo (0-90°)
- Deploy / Retract buttons

### Packet Log
- Lịch sử packets
- Timestamp

---

## 🔧 Commands

```bash
# Development
pnpm dev

# Build for production
pnpm build

# Start production server
pnpm start

# Lint
pnpm lint
```

---

## 📚 Tài Liệu Chi Tiết

- [README_GCS.md](README_GCS.md) - Tổng quan đầy đủ
- [HUONG_DAN_KET_NOI_GCS.md](HUONG_DAN_KET_NOI_GCS.md) - Hướng dẫn kết nối
- [SO_DO_KET_NOI_PHAN_CUNG.md](SO_DO_KET_NOI_PHAN_CUNG.md) - Sơ đồ phần cứng

---

## ❓ Troubleshooting

### Port 3000 đã được sử dụng?

```bash
# Dùng port khác
pnpm dev -- -p 3001
```

### Không thấy dữ liệu?

1. Kiểm tra Demo Mode đã bật chưa
2. Hoặc kiểm tra ESP32 đã kết nối chưa

### WebSocket không kết nối?

1. Kiểm tra IP đúng
2. Đảm bảo cùng WiFi
3. Thử refresh browser

---

## 🎯 Next Steps

1. ✅ Chạy Demo Mode → Xem giao diện
2. 🔌 Upload ESP32 → Kết nối thật
3. 🛰️ Upload STM32 → Nhận dữ liệu từ sensors
4. 📊 Phân tích dữ liệu → Export CSV

---

## 🚀 That's It!

Bạn đã có một Ground Control Station hoàn chỉnh!

**Thời gian:** < 5 phút  
**Độ khó:** ⭐ (Rất dễ)  
**Kết quả:** 🎉 Professional GCS Dashboard

---

**Happy tracking!** 🛰️
