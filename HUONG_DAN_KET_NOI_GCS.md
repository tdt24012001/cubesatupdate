# 🛰️ HƯỚNG DẪN KẾT NỐI GCS VỚI ESP32

## 📋 TỔNG QUAN HỆ THỐNG

```
STM32 (CubeSat)
    ↓ (SPI)
NRF24L01 (Transmitter)
    ↓ (RF 2.4GHz)
NRF24L01 (Receiver)
    ↓ (SPI)
ESP32 (Ground Station)
    ↓ (WiFi WebSocket)
GCS Dashboard (Browser)
```

---

## 🔧 BƯỚC 1: UPLOAD CODE LÊN ESP32

### 1.1 Cài Đặt Thư Viện

Mở Arduino IDE, vào **Tools > Manage Libraries**, cài các thư viện:

- `WebSockets` by Markus Sattler
- `RF24` by TMRh20

### 1.2 Mở File Firmware

Mở file: `esp32-firmware/cubesat_gcs_receiver.ino`

### 1.3 Sửa WiFi Credentials

Tìm dòng 30-31, sửa thành WiFi của bạn:

```cpp
const char* WIFI_SSID = "TenWiFiCuaBan";
const char* WIFI_PASSWORD = "MatKhauWiFi";
```

### 1.4 Cấu Hình Arduino IDE

```
Tools Menu:
├─ Board: ESP32 Dev Module
├─ Upload Speed: 115200
├─ CPU Frequency: 240MHz
├─ Flash Size: 4MB
└─ Port: COM3 (hoặc port của bạn)
```

### 1.5 Upload

1. Kết nối ESP32 vào máy tính qua USB
2. Nhấn **Upload** (Ctrl+U)
3. Chờ "Done uploading"

### 1.6 Kiểm Tra Kết Nối

1. Mở **Serial Monitor** (Ctrl+Shift+M)
2. Baud rate: **115200**
3. Xem log:

```
=====================
CubeSat GCS Receiver
ESP32 + NRF24L01
=====================

[NRF24] Initializing... OK
[NRF24] Listening on pipe 00001
[WIFI] Connecting to YourWiFi...
[WIFI] Connected!
[WIFI] IP Address: 192.168.1.100
[WIFI] WebSocket URL: ws://192.168.1.100:81

[SYSTEM] Ready to receive telemetry!
=====================
```

**GHI NHỚ IP NÀY!** (Ví dụ: `192.168.1.100`)

---

## 🖥️ BƯỚC 2: CHẠY GCS DASHBOARD

### 2.1 Mở Terminal

Trong thư mục project, chạy:

```bash
pnpm dev
```

### 2.2 Mở Browser

Truy cập: **http://localhost:3000**

Bạn sẽ thấy giao diện GCS Dashboard!

---

## 🔌 BƯỚC 3: KẾT NỐI GCS VỚI ESP32

### 3.1 Trong GCS Dashboard

1. Tìm panel **"ESP32 Connection"** (bên trái)
2. Trong ô **"WebSocket URL"**, nhập:
   ```
   ws://192.168.1.100:81
   ```
   (Thay `192.168.1.100` bằng IP của ESP32 bạn)

3. Nhấn nút **"Connect"**

### 3.2 Kiểm Tra Kết Nối

- Nếu thành công:
  - Trạng thái chuyển sang **"ONLINE"** (màu xanh)
  - Serial Monitor của ESP32 hiện: `[WS] Client #0 connected`

- Nếu thất bại:
  - Kiểm tra IP đúng chưa
  - Kiểm tra ESP32 và máy tính cùng WiFi
  - Thử refresh browser

---

## 📡 BƯỚC 4: CHẠY STM32 (CUBESAT)

### 4.1 Upload Code STM32

1. Mở code STM32 của bạn (có NRF24L01 transmitter)
2. Đảm bảo format dữ liệu:
   ```
   TIME_MS,BUS_V,CURRENT,TEMP,HUMI,PRESS,AX,AY,AZ,GX,GY,GZ,CO_RAW,LAT,LON,ALT,SATS
   ```
3. Upload lên STM32

### 4.2 Kiểm Tra Truyền Dữ Liệu

Khi STM32 chạy:

1. **Serial Monitor ESP32** sẽ hiện:
   ```
   [RX #1] 1000,3.70,150.5,22.5,55.2,1013.25,0.05,-0.02,9.81,0.5,-0.3,0.1,350,21.0285,105.8542,15.5,8
   [RX #2] 2000,3.71,151.2,22.6,55.1,1013.30,0.06,-0.01,9.80,0.4,-0.2,0.2,352,21.0286,105.8543,15.6,8
   ```

2. **GCS Dashboard** sẽ cập nhật real-time:
   - Telemetry cards hiển thị giá trị
   - Biểu đồ vẽ đường
   - Packet log ghi lại

---

## 🎯 BƯỚC 5: TEST DEMO MODE (KHÔNG CẦN PHẦN CỨNG)

Nếu chưa có STM32/ESP32, bạn có thể test GCS:

1. Trong GCS Dashboard
2. Tìm panel **"Demo Mode"**
3. Nhấn **"Start Demo"**
4. GCS sẽ tự động tạo dữ liệu giả để test giao diện

---

## 🔍 KHẮC PHỤC SỰ CỐ

### Lỗi: ESP32 không kết nối WiFi

**Nguyên nhân:**
- SSID/Password sai
- WiFi 5GHz (ESP32 chỉ hỗ trợ 2.4GHz)

**Giải pháp:**
- Kiểm tra lại SSID/Password
- Dùng WiFi 2.4GHz

---

### Lỗi: GCS không kết nối được WebSocket

**Nguyên nhân:**
- IP sai
- ESP32 và máy tính khác mạng
- Firewall chặn port 81

**Giải pháp:**
- Kiểm tra IP từ Serial Monitor
- Đảm bảo cùng WiFi
- Tắt firewall tạm thời

---

### Lỗi: ESP32 không nhận được dữ liệu từ STM32

**Nguyên nhân:**
- NRF24L01 kết nối sai
- Địa chỉ pipe không khớp
- Khoảng cách quá xa

**Giải pháp:**
- Kiểm tra kết nối SPI
- Đảm bảo địa chỉ pipe giống nhau: `"00001"`
- Giảm khoảng cách xuống < 10m để test

---

### Lỗi: Dữ liệu hiển thị sai trên GCS

**Nguyên nhân:**
- Format dữ liệu từ STM32 không đúng
- Thiếu dấu phẩy

**Giải pháp:**
- Kiểm tra format: `TIME_MS,BUS_V,CURRENT,...`
- Đảm bảo đủ 17 trường dữ liệu

---

## 📊 KIỂM TRA HỆ THỐNG HOẠT ĐỘNG

### ✅ Checklist

- [ ] ESP32 kết nối WiFi thành công
- [ ] Serial Monitor hiện IP của ESP32
- [ ] GCS Dashboard mở được trên browser
- [ ] GCS kết nối WebSocket thành công (ONLINE)
- [ ] STM32 gửi dữ liệu qua NRF24L01
- [ ] ESP32 nhận được dữ liệu (Serial Monitor hiện [RX])
- [ ] GCS hiển thị telemetry real-time
- [ ] Biểu đồ vẽ đường
- [ ] Packet log cập nhật

---

## 🎉 HOÀN THÀNH!

Khi tất cả hoạt động:

1. **STM32** đọc cảm biến → gửi qua NRF24L01
2. **ESP32** nhận RF → chuyển tiếp qua WebSocket
3. **GCS Dashboard** hiển thị real-time (~1Hz)

Bạn đã có một hệ thống Ground Control Station hoàn chỉnh! 🚀

---

## 📝 GHI CHÚ

- Tần suất telemetry: **1 Hz** (1 packet/giây)
- Khoảng cách RF: **~50m** (trong nhà), **~100m** (ngoài trời)
- WebSocket port: **81**
- Format dữ liệu: **CSV** (17 trường)

---

## 🆘 HỖ TRỢ

Nếu gặp vấn đề:

1. Kiểm tra Serial Monitor của ESP32
2. Kiểm tra Console của Browser (F12)
3. Đọc lại hướng dẫn từng bước
4. Test Demo Mode trước để đảm bảo GCS hoạt động

