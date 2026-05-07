# CubeSat Ground Control Station - Deployment Guide

## System Architecture

```
┌─────────────────────────────────────────────────────────────────────────┐
│                         GROUND STATION (Web App)                        │
│                    Vercel / Local Server / Raspberry Pi                 │
│                         http://your-domain.com                          │
└─────────────────────────────────────────────────────────────────────────┘
                                    │
                                    │ WebSocket (ws://)
                                    │
┌─────────────────────────────────────────────────────────────────────────┐
│                         ESP32 ON CUBESAT                                │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐    │
│  │   MPU6050   │  │   BMP280    │  │    Servo    │  │   Battery   │    │
│  │  IMU Sensor │  │  Pressure   │  │   Antenna   │  │   Monitor   │    │
│  └─────────────┘  └─────────────┘  └─────────────┘  └─────────────┘    │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Part 1: Hardware Setup

### Required Components

| Component | Model | Quantity | Purpose |
|-----------|-------|----------|---------|
| Microcontroller | ESP32 DevKit V1 | 1 | Main controller |
| IMU Sensor | MPU6050 | 1 | Acceleration & Gyroscope |
| Pressure Sensor | BMP280 | 1 | Temperature, Pressure, Altitude |
| Servo Motor | SG90 or MG996R | 1 | Antenna deployment |
| Battery | 18650 LiPo 3.7V | 1-2 | Power supply |
| Voltage Regulator | AMS1117 3.3V | 1 | Stable 3.3V for ESP32 |
| Resistors | 100kΩ | 2 | Battery voltage divider |

### Wiring Diagram

```
                    ESP32 DevKit V1
                   ┌───────────────┐
                   │               │
    MPU6050 SDA ───┤ GPIO 21  3V3 ├─── MPU6050 VCC, BMP280 VCC
    MPU6050 SCL ───┤ GPIO 22  GND ├─── All GND
    BMP280 SDA  ───┤ GPIO 21      │
    BMP280 SCL  ───┤ GPIO 22      │
                   │               │
    Servo Signal ──┤ GPIO 13  5V  ├─── Servo VCC (external recommended)
                   │               │
    Battery+ ──────┤ GPIO 34      │    (via 100k/100k voltage divider)
                   │               │
                   └───────────────┘
```

### Voltage Divider for Battery Monitoring

```
Battery+ ────┬──── 100kΩ ────┬──── 100kΩ ──── GND
             │               │
             │          GPIO 34 (ADC)
             │
    Max 8.4V (2S) → Max 4.2V at ADC → Safe for ESP32
```

---

## Part 2: ESP32 Firmware Upload

### Step 1: Install Arduino IDE
Download from: https://www.arduino.cc/en/software

### Step 2: Add ESP32 Board Support
1. Open Arduino IDE
2. Go to `File` → `Preferences`
3. Add to "Additional Boards Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to `Tools` → `Board` → `Boards Manager`
5. Search "ESP32" and install "esp32 by Espressif Systems"

### Step 3: Install Required Libraries
Go to `Sketch` → `Include Library` → `Manage Libraries`, install:
- `WebSockets` by Markus Sattler
- `ESP32Servo` by Kevin Harrington
- `Adafruit MPU6050`
- `Adafruit BMP280`
- `ArduinoJson` by Benoit Blanchon

### Step 4: Configure and Upload
1. Open `esp32-firmware/cubesat_full_firmware.ino`
2. Edit WiFi credentials:
   ```cpp
   const char* WIFI_SSID = "YOUR_WIFI_SSID";
   const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
   ```
3. Select board: `Tools` → `Board` → `ESP32 Dev Module`
4. Select port: `Tools` → `Port` → `COMx` (Windows) or `/dev/ttyUSBx` (Linux)
5. Click Upload

### Step 5: Verify
1. Open Serial Monitor (115200 baud)
2. You should see:
   ```
   =============================================
      CUBESAT GROUND CONTROL SYSTEM - ESP32
   =============================================
   [SERVO] Initializing antenna servo... OK
   [MPU6050] Initializing IMU... OK
   [BMP280] Initializing pressure sensor... OK
   [WIFI] Connecting to YourNetwork... Connected!
   [WIFI] IP Address: 192.168.1.xxx
   [WEBSOCKET] Server started on port 81
   ```

---

## Part 3: Ground Station Deployment

### Option A: Deploy to Vercel (Recommended for Remote Access)
1. Click "Publish" button in v0
2. Your GCS will be live at: `https://your-project.vercel.app`

### Option B: Run Locally
```bash
# Clone or download the project
npm install
npm run dev
# Open http://localhost:3000
```

### Option C: Deploy on Raspberry Pi (Field Station)
```bash
# Install Node.js
curl -fsSL https://deb.nodesource.com/setup_18.x | sudo -E bash -
sudo apt-get install -y nodejs

# Clone project and run
git clone <your-repo>
cd cubesat-gcs
npm install
npm run build
npm start
# Access via Raspberry Pi IP: http://raspberrypi.local:3000
```

---

## Part 4: Connecting GCS to CubeSat

1. Power on the CubeSat (ESP32)
2. Wait for WiFi connection (check Serial Monitor for IP)
3. Open Ground Control Station in browser
4. Enter ESP32 IP address (e.g., `192.168.1.105`)
5. Enter WebSocket port: `81`
6. Click "Connect"

---

## Part 5: Communication Protocol

### Telemetry Format (ESP32 → GCS)
```json
{
  "type": "telemetry",
  "id": 12345,
  "timestamp": 1234567890,
  "callsign": "VN1SAT",
  "imu": {
    "ax": 0.12, "ay": -0.05, "az": 9.81,
    "gx": 0.5, "gy": -0.3, "gz": 0.1,
    "roll": 2.5, "pitch": -1.2, "yaw": 45.0
  },
  "env": {
    "temp": 25.5,
    "pressure": 1013.25,
    "altitude": 150.0
  },
  "power": {
    "voltage": 3.85,
    "percent": 75
  },
  "antenna": {
    "angle": 90,
    "deployed": true
  },
  "sys": {
    "uptime": 3600,
    "rssi": -65,
    "heap": 180000
  }
}
```

### Command Format (GCS → ESP32)
```
CMD:ANTENNA:DEPLOY:90     # Deploy antenna to 90°
CMD:ANTENNA:RETRACT:0     # Retract antenna to 0°
CMD:ANTENNA:SET:45        # Set antenna to 45°
CMD:SYSTEM:REBOOT         # Reboot ESP32
CMD:SYSTEM:STATUS         # Request status report
CMD:TELEMETRY:REQUEST     # Request immediate telemetry
```

---

## Part 6: Long-Range Communication (Optional)

For actual satellite missions, replace WiFi with:

### Option 1: LoRa (Recommended for 1-10km range)
- Add SX1276/SX1278 LoRa module
- Use RadioLib library
- Frequency: 433MHz or 915MHz (check local regulations)

### Option 2: Amateur Radio (For orbit)
- Use 70cm band (430-440 MHz)
- Requires amateur radio license
- Use AX.25 packet protocol

### Option 3: Iridium Satellite Modem
- Global coverage
- Use RockBLOCK module
- Higher cost but reliable

---

## Troubleshooting

| Issue | Solution |
|-------|----------|
| ESP32 not detected | Install CP210x or CH340 drivers |
| WiFi not connecting | Check SSID/password, move closer to router |
| Sensors not working | Check I2C wiring, run I2C scanner sketch |
| WebSocket disconnects | Check firewall, use stable power supply |
| Servo jittering | Use external 5V power, add capacitor |

---

## Safety Notes

1. **Power**: Always use proper voltage regulators
2. **Battery**: Use protected LiPo cells with BMS
3. **Testing**: Test all systems on ground before flight
4. **Frequency**: Comply with local radio regulations
5. **Documentation**: Keep detailed logs of all tests
