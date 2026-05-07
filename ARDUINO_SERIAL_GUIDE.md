# HƯỚNG DẪN ARDUINO - PHIÊN BẢN SERIAL

## Tổng quan
Phiên bản này chạy trên Arduino Uno/Mega/Nano và giao tiếp với máy tính qua Serial USB.

## Phần cứng cần thiết
1. **Arduino Uno/Mega/Nano**
2. **Servo SG90**
3. **Cáp USB** (để kết nối Arduino với máy tính)
4. **Breadboard và dây cắm** (tùy chọn)

## Sơ đồ kết nối

```
┌─────────────────────────────────────────────────────────┐
│ SERVO SG90          │  ARDUINO                           │
├─────────────────────────────────────────────────────────┤
│ Orange (Signal)     │  Pin 9 (PWM)                       │
│ Red (VCC)           │  5V                                │
│ Brown (GND)         │  GND                               │
└─────────────────────────────────────────────────────────┘
```

⚠️ **LƯU Ý**: SG90 có thể tiêu thụ tới 650mA khi quay. Nếu Arduino bị reset, dùng nguồn 5V riêng cho servo (chỉ chia chung GND).

---

## BƯỚC 1: Cài đặt Arduino IDE

1. Tải Arduino IDE: https://www.arduino.cc/en/software
2. Cài đặt (Windows/Mac/Linux)
3. Mở Arduino IDE

---

## BƯỚC 2: Mở code

1. Mở file: `arduino-firmware/cubesat_arduino_serial.ino`
2. Hoặc copy toàn bộ code vào Arduino IDE

---

## BƯỚC 3: Cấu hình Board

1. Kết nối Arduino qua USB vào máy tính
2. Arduino IDE → Tools:
   ```
   Board: Arduino Uno (hoặc Mega/Nano)
   Port: COM3 (Windows) hoặc /dev/ttyUSB0 (Linux/Mac)
   ```

3. Để tìm COM port:
   - **Windows**: Device Manager → COM & LPT Ports
   - **Mac**: Terminal → `ls /dev/tty.*`
   - **Linux**: Terminal → `ls /dev/ttyUSB*`

---

## BƯỚC 4: Upload code

1. Click nút **Upload** (→) hoặc Ctrl+U
2. Chờ "Done uploading" ✓
3. Mở **Serial Monitor** (Ctrl+Shift+M)
4. Đặt baud rate: **115200**

---

## BƯỚC 5: Kiểm tra hoạt động

Trong Serial Monitor, bạn sẽ thấy:

```
===========================
CubeSat Arduino Antenna System
===========================

[SERVO] Initializing SG90 on Pin 9... OK
[SYSTEM] Startup complete!
[INFO] Waiting for commands via Serial...
[INFO] Connect to Web Dashboard via Serial Bridge

[STATUS] Antenna: 0 deg (target: 0) | Mode: Serial | Ready: YES
```

✓ Nếu thấy "OK" → Arduino đã sẵn sàng!

---

## BƯỚC 6: Test thủ công qua Serial Monitor

Gõ các lệnh sau trong Serial Monitor:

### Test 1: Deploy antenna
```
CMD:ANTENNA:DEPLOY:90
```
→ Servo quay tới 90 độ

### Test 2: Retract antenna
```
CMD:ANTENNA:RETRACT:0
```
→ Servo quay về 0 độ

### Test 3: Set góc tùy ý
```
CMD:ANTENNA:SET:45
```
→ Servo quay tới 45 độ

### Test 4: Kiểm tra trạng thái
```
CMD:ANTENNA:STATUS
```
→ Hiển thị góc hiện tại

### Test 5: Ping
```
PING
```
→ Phản hồi: `PONG`

---

## BƯỚC 7: Kết nối với Web Dashboard (Tùy chọn)

Để điều khiển Arduino từ Web Dashboard, bạn cần một **Serial Bridge** (chương trình trung gian).

### Cách 1: Dùng Node.js Serial Bridge

1. Tạo file `serial-bridge.js`:

\`\`\`javascript
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');
const WebSocket = require('ws');

// Cấu hình
const SERIAL_PORT = 'COM3';  // Thay đổi theo port của bạn
const BAUD_RATE = 115200;
const WS_PORT = 8080;

// Mở Serial Port
const port = new SerialPort({
  path: SERIAL_PORT,
  baudRate: BAUD_RATE
});

const parser = port.pipe(new ReadlineParser({ delimiter: '\n' }));

// Tạo WebSocket Server
const wss = new WebSocket.Server({ port: WS_PORT });

console.log(\`Serial Bridge started on ws://localhost:\${WS_PORT}\`);
console.log(\`Connected to Arduino on \${SERIAL_PORT}\`);

// WebSocket connection
wss.on('connection', (ws) => {
  console.log('Web Dashboard connected');
  
  // Nhận từ Arduino → Gửi tới Web
  parser.on('data', (data) => {
    console.log('Arduino:', data);
    ws.send(data);
  });
  
  // Nhận từ Web → Gửi tới Arduino
  ws.on('message', (message) => {
    console.log('Web:', message.toString());
    port.write(message.toString() + '\n');
  });
  
  ws.on('close', () => {
    console.log('Web Dashboard disconnected');
  });
});
\`\`\`

2. Cài dependencies:
```bash
npm install serialport ws
```

3. Chạy bridge:
```bash
node serial-bridge.js
```

4. Mở Web Dashboard và kết nối tới: `ws://localhost:8080`

### Cách 2: Dùng Python Serial Bridge

1. Tạo file `serial_bridge.py`:

\`\`\`python
import serial
import asyncio
import websockets

SERIAL_PORT = 'COM3'  # Thay đổi theo port của bạn
BAUD_RATE = 115200
WS_PORT = 8080

# Mở Serial
ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=1)
print(f"Connected to Arduino on {SERIAL_PORT}")

async def handle_websocket(websocket, path):
    print("Web Dashboard connected")
    
    async def read_serial():
        while True:
            if ser.in_waiting:
                data = ser.readline().decode('utf-8').strip()
                print(f"Arduino: {data}")
                await websocket.send(data)
            await asyncio.sleep(0.01)
    
    async def read_websocket():
        async for message in websocket:
            print(f"Web: {message}")
            ser.write((message + '\n').encode('utf-8'))
    
    await asyncio.gather(read_serial(), read_websocket())

# Start WebSocket Server
start_server = websockets.serve(handle_websocket, "localhost", WS_PORT)
print(f"Serial Bridge started on ws://localhost:{WS_PORT}")

asyncio.get_event_loop().run_until_complete(start_server)
asyncio.get_event_loop().run_forever()
\`\`\`

2. Cài dependencies:
```bash
pip install pyserial websockets
```

3. Chạy bridge:
```bash
python serial_bridge.py
```

---

## Giao thức Serial

### Lệnh nhận (từ máy tính → Arduino)

| Lệnh | Mô tả | Ví dụ |
|------|-------|-------|
| `CMD:ANTENNA:DEPLOY:90` | Mở antenna tới 90° | Deploy |
| `CMD:ANTENNA:RETRACT:0` | Đóng antenna về 0° | Retract |
| `CMD:ANTENNA:SET:45` | Đặt góc tùy ý (0-180°) | Set 45° |
| `CMD:ANTENNA:STATUS` | Lấy trạng thái hiện tại | Status |
| `PING` | Test kết nối | Ping/Pong |
| `HELP` | Hiển thị trợ giúp | Help |

### Phản hồi (từ Arduino → máy tính)

```
[STATUS] Antenna: 45 deg (target: 90) | Mode: Serial | Ready: YES
Servo target: 90 degrees
ANTENNA: Deploying to 90 degrees
PONG
```

---

## Khắc phục sự cố

### ❌ Lỗi: "Port COM3 not found"
✓ **Cách fix**:
1. Kiểm tra Arduino đã kết nối USB chưa
2. Kiểm tra driver CH340/FTDI đã cài chưa
3. Thử port khác (COM4, COM5...)

### ❌ Lỗi: "Upload failed"
✓ **Cách fix**:
1. Đóng Serial Monitor trước khi upload
2. Chọn đúng Board (Uno/Mega/Nano)
3. Reset Arduino và thử lại

### ❌ Servo không quay
✓ **Cách fix**:
1. Kiểm tra kết nối Pin 9
2. Kiểm tra nguồn 5V cho servo
3. Thử lệnh `CMD:ANTENNA:SET:45` để test

### ❌ Serial Monitor không hiển thị gì
✓ **Cách fix**:
1. Kiểm tra baud rate = 115200
2. Chọn "Both NL & CR" ở cuối dòng
3. Reset Arduino (nút reset trên board)

---

## So sánh với ESP32

| Tính năng | ESP32 | Arduino |
|-----------|-------|---------|
| WiFi | ✓ Có | ✗ Không |
| WebSocket | ✓ Trực tiếp | ✓ Qua Serial Bridge |
| Giá | ~$5-10 | ~$3-5 |
| Dễ dùng | Trung bình | Dễ |
| Kết nối Web | Trực tiếp | Cần bridge |

---

## Hoàn tất!

Bây giờ bạn có:
- ✓ Arduino điều khiển Servo SG90
- ✓ Giao tiếp qua Serial (115200 baud)
- ✓ Có thể kết nối Web Dashboard qua Serial Bridge

**Hệ thống CubeSat Arduino đã sẵn sàng!**
