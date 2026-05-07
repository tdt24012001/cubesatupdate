# Arduino Serial Bridge

Cầu nối giữa Arduino (Serial USB) và Web Dashboard (WebSocket).

## Cài đặt

```bash
cd serial-bridge
npm install
```

## Sử dụng

### Windows
```bash
npm run start:windows
# hoặc
node arduino-bridge.js COM3 115200 8080
```

### Linux
```bash
npm run start:linux
# hoặc
node arduino-bridge.js /dev/ttyUSB0 115200 8080
```

### Mac
```bash
npm run start:mac
# hoặc
node arduino-bridge.js /dev/tty.usbserial 115200 8080
```

## Tham số

```
node arduino-bridge.js <SERIAL_PORT> <BAUD_RATE> <WS_PORT>
```

- `SERIAL_PORT`: COM3 (Windows), /dev/ttyUSB0 (Linux), /dev/tty.usbserial (Mac)
- `BAUD_RATE`: 115200 (mặc định)
- `WS_PORT`: 8080 (mặc định)

## Kết nối Web Dashboard

1. Chạy Serial Bridge:
   ```bash
   npm start
   ```

2. Mở Web Dashboard: http://localhost:3000

3. Trong Connection Form, nhập:
   ```
   ws://localhost:8080
   ```

4. Click "Connect"

## Kiểm tra

Sau khi chạy, bạn sẽ thấy:

```
========================================
ARDUINO SERIAL BRIDGE
========================================
Serial Port: COM3
Baud Rate:   115200
WebSocket:   ws://localhost:8080
========================================

[SERIAL] Connected to Arduino ✓
[WEBSOCKET] Server started on ws://localhost:8080 ✓

[INFO] Waiting for Web Dashboard connection...
```

## Giao thức

### Arduino → Web Dashboard
```
[STATUS] Antenna: 45 deg (target: 90) | Mode: Serial | Ready: YES
Servo target: 90 degrees
ANTENNA: Deploying to 90 degrees
```

### Web Dashboard → Arduino
```
CMD:ANTENNA:DEPLOY:90
CMD:ANTENNA:RETRACT:0
CMD:ANTENNA:SET:45
CMD:ANTENNA:STATUS
```

## Khắc phục sự cố

### Lỗi: "Port COM3 not found"

Kiểm tra port có sẵn:
```bash
node -e "require('serialport').SerialPort.list().then(ports => console.log(ports))"
```

### Lỗi: "Permission denied" (Linux/Mac)

Thêm user vào group dialout:
```bash
sudo usermod -a -G dialout $USER
# Logout và login lại
```

Hoặc chạy với sudo:
```bash
sudo node arduino-bridge.js /dev/ttyUSB0
```

### Lỗi: "EADDRINUSE"

Port 8080 đã được sử dụng. Đổi port khác:
```bash
node arduino-bridge.js COM3 115200 8081
```
