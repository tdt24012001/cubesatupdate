# HUONG DAN TRIEN KHAI CUBESAT GCS

## TONG QUAN HE THONG

```
[CubeSat/ESP32] ---(WiFi/LoRa)---> [Ground Station PC] ---(Web)---> [GCS Dashboard]
```

---

## PHAN 1: TRIEN KHAI GROUND CONTROL STATION (WEB APP)

### Cach 1: Deploy len Vercel (Khuyen nghi)

1. **Nhan nut "Publish"** o goc tren ben phai cua v0
2. Vercel se tu dong deploy va cap cho ban URL (vd: `https://cubesat-gcs.vercel.app`)
3. Truy cap URL do tu bat ky thiet bi nao co internet

### Cach 2: Chay tren may tinh local

```bash
# Clone hoac download code
git clone <your-repo>
cd cubesat-gcs

# Cai dat dependencies
pnpm install

# Chay development server
pnpm dev

# Hoac build production
pnpm build
pnpm start
```

Truy cap: `http://localhost:3000`

---

## PHAN 2: CAU HINH ESP32

### Buoc 1: Cai dat Arduino IDE

1. Download Arduino IDE: https://www.arduino.cc/en/software
2. Vao **File > Preferences**, them URL:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
3. Vao **Tools > Board > Boards Manager**, tim "esp32" va cai dat

### Buoc 2: Cai dat thu vien

Vao **Sketch > Include Library > Manage Libraries**, cai dat:
- `WebSockets` by Markus Sattler
- `ESP32Servo` by Kevin Harrington
- `Adafruit MPU6050`
- `Adafruit BMP280`
- `ArduinoJson`

### Buoc 3: Ket noi phan cung

```
ESP32 DevKit V1
===============

      3.3V  [1]  [2]  GND
       EN  [3]  [4]  GPIO23
   GPIO36  [5]  [6]  GPIO22 ---> MPU6050/BMP280 SCL
   GPIO39  [7]  [8]  GPIO1
   GPIO34  [9]  [10] GPIO3
   GPIO35  [11] [12] GPIO21 ---> MPU6050/BMP280 SDA
   GPIO32  [13] [14] GND
   GPIO33  [15] [16] GPIO19
   GPIO25  [17] [18] GPIO18
   GPIO26  [19] [20] GPIO5
   GPIO27  [21] [22] GPIO17
   GPIO14  [23] [24] GPIO16
   GPIO12  [25] [26] GPIO4
   GND     [27] [28] GPIO0
   GPIO13  [29] [30] GPIO2   ---> Built-in LED
   GPIO9   [31] [32] GPIO15
   GPIO10  [33] [34] GPIO8
   GPIO11  [35] [36] GPIO7
    5V     [37] [38] GPIO6


KET NOI CAM BIEN:
-----------------

MPU6050 (IMU):
  VCC -> 3.3V
  GND -> GND
  SCL -> GPIO22
  SDA -> GPIO21

BMP280 (Pressure/Temp):
  VCC -> 3.3V
  GND -> GND
  SCL -> GPIO22
  SDA -> GPIO21

SG90 Servo (Antenna):
  Orange (Signal) -> GPIO13
  Red (VCC)       -> 5V
  Brown (GND)     -> GND

Battery Monitor:
  Pin duong (+) qua dien tro 100k -> GPIO34 -> dien tro 100k -> GND
```

### Buoc 4: Sua code firmware

Mo file `esp32-firmware/cubesat_full_firmware.ino`:

```cpp
// THAY DOI WIFI CREDENTIALS
const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";

// THAY DOI TEAM ID
#define TEAM_ID 1234
```

### Buoc 5: Upload code

1. Ket noi ESP32 vao may tinh bang cap USB
2. Chon **Tools > Board > ESP32 Dev Module**
3. Chon **Tools > Port > COM... (hoac /dev/ttyUSB0)**
4. Nhan **Upload**

### Buoc 6: Lay IP cua ESP32

1. Mo **Serial Monitor** (Ctrl+Shift+M)
2. Chon Baud rate: 115200
3. Nhan nut Reset tren ESP32
4. Tim dong: `[WIFI] IP Address: 192.168.x.x`

---

## PHAN 3: KET NOI GCS VOI ESP32

### Truong hop 1: Cung mang WiFi (LAN)

1. Mo GCS Dashboard tren trinh duyet
2. Nhap WebSocket URL: `ws://192.168.x.x:81` (thay IP tu Serial Monitor)
3. Nhan **Connect**

### Truong hop 2: ESP32 o AP Mode (Khong can router)

1. ESP32 se tao WiFi: `CubeSat-XXXX` (password: `cubesat123`)
2. May tinh ket noi vao WiFi do
3. Mo GCS tai `http://192.168.4.1:81` hoac `http://localhost:3000`
4. WebSocket URL: `ws://192.168.4.1:81`

### Truong hop 3: Ket noi qua Internet (Port Forwarding)

1. Vao router cua ban, setup Port Forwarding:
   - External Port: 81
   - Internal IP: IP cua ESP32
   - Internal Port: 81
2. Lay IP Public cua ban: https://whatismyip.com
3. WebSocket URL: `ws://YOUR_PUBLIC_IP:81`

---

## PHAN 4: CAC CHE DO HOAT DONG

### Mode 1: Ground Testing (Thu nghiem mat dat)

```
[ESP32 + Sensors] ---(WiFi)---> [Laptop chay GCS]
```

- ESP32 va laptop ket noi cung WiFi
- Phu hop de debug va test

### Mode 2: Field Testing (Thu nghiem thuc dia)

```
[ESP32 + Sensors] ---(WiFi AP)---> [Laptop/Phone]
```

- ESP32 tao WiFi rieng (AP Mode)
- Khong can router
- Tam hoat dong: ~50-100m

### Mode 3: Long Range (Tam xa - Can them module)

```
[ESP32 + LoRa] ---(LoRa 433MHz)---> [ESP32 + LoRa] ---(USB)---> [PC + GCS]
```

- Can 2 module LoRa SX1276/SX1278
- Tam: 1-10km (tuy dieu kien)
- Toc do: 300bps - 37.5kbps

---

## PHAN 5: DINH DANG DU LIEU TELEMETRY

### Packet format gui tu ESP32:

```
TEAM_ID,MSG_ID,STATUS,BAT_V,TEMP1,TEMP2,PRES,ALT,VEL,ACC,ROLL,PITCH,YAW,GX,GY,GZ,AX,AY,AZ,LAT,LON,LEN
```

### Vi du:

```
1234,1,1,4.2,25.5,26.0,101325,100,5.2,9.8,0.5,-1.2,45.0,0.01,0.02,-0.01,0.1,0.2,9.8,21.028,105.853,22
```

### Giai thich cac truong:

| Field  | Mo ta                      | Don vi |
|--------|----------------------------|--------|
| TEAM_ID| Ma doi                     | -      |
| MSG_ID | So thu tu goi tin          | -      |
| STATUS | Trang thai (1=OK, 0=Error) | -      |
| BAT_V  | Dien ap pin                | V      |
| TEMP1  | Nhiet do 1                 | C      |
| TEMP2  | Nhiet do 2                 | C      |
| PRES   | Ap suat                    | Pa     |
| ALT    | Do cao                     | m      |
| VEL    | Van toc                    | m/s    |
| ACC    | Gia toc tong               | m/s2   |
| ROLL   | Goc nghieng ngang          | deg    |
| PITCH  | Goc nghieng doc            | deg    |
| YAW    | Goc dinh huong             | deg    |
| GX,GY,GZ| Gyroscope                 | rad/s  |
| AX,AY,AZ| Accelerometer             | m/s2   |
| LAT    | Vi do                      | deg    |
| LON    | Kinh do                    | deg    |
| LEN    | Do dai packet              | bytes  |

---

## PHAN 6: LENH DIEU KHIEN

### Gui tu GCS den ESP32:

```
CMD:ANTENNA:DEPLOY:90    -> Mo antenna 90 do
CMD:ANTENNA:RETRACT:0    -> Dong antenna
CMD:ANTENNA:SET:45       -> Dat goc 45 do
CMD:SYSTEM:REBOOT        -> Khoi dong lai ESP32
CMD:SYSTEM:STATUS        -> Yeu cau bao cao trang thai
CMD:SYSTEM:SERVO_TEST    -> Test servo
```

---

## PHAN 7: XU LY LOI THUONG GAP

### Loi: Khong ket noi duoc WebSocket

1. Kiem tra ESP32 da ket noi WiFi chua (xem Serial Monitor)
2. Kiem tra IP dung chua
3. Kiem tra firewall may tinh
4. Thu ping IP cua ESP32

### Loi: ESP32 reset khi servo hoat dong

1. SG90 tieu thu nhieu dong (650mA)
2. Dung nguon 5V rieng cho servo
3. Them tu 100uF giua VCC va GND cua servo

### Loi: Du lieu khong chinh xac

1. Kiem tra ket noi cam bien
2. Chay calibration cho MPU6050
3. Kiem tra dien ap nguon

### Loi: Khong doc duoc cam bien

1. Kiem tra chan I2C (SDA=21, SCL=22)
2. Them dien tro keo len 4.7k neu can
3. Kiem tra dia chi I2C (chay I2C Scanner)

---

## PHAN 8: NANG CAP HE THONG

### Them GPS Module (NEO-6M):

```cpp
#include <TinyGPS++.h>
TinyGPSPlus gps;

// Ket noi: TX->GPIO16, RX->GPIO17
HardwareSerial GPSSerial(2);

void setup() {
  GPSSerial.begin(9600, SERIAL_8N1, 16, 17);
}

void loop() {
  while (GPSSerial.available()) {
    gps.encode(GPSSerial.read());
  }
  lat = gps.location.lat();
  lon = gps.location.lng();
}
```

### Them LoRa (SX1276):

```cpp
#include <LoRa.h>

// Ket noi SPI: SCK=18, MISO=19, MOSI=23, CS=5, RST=14, DIO0=2
void setup() {
  LoRa.setPins(5, 14, 2);
  LoRa.begin(433E6);
}

void sendLoRa(String data) {
  LoRa.beginPacket();
  LoRa.print(data);
  LoRa.endPacket();
}
```

### Them SD Card (Luu du lieu):

```cpp
#include <SD.h>

File dataFile;

void setup() {
  SD.begin(5); // CS pin
  dataFile = SD.open("telemetry.csv", FILE_WRITE);
}

void logData(String data) {
  dataFile.println(data);
  dataFile.flush();
}
```

---

## LIEN HE HO TRO

Neu gap van de, kiem tra:
1. Serial Monitor de xem log
2. Console cua trinh duyet (F12) de xem loi JavaScript
3. Kiem tra ket noi mang

Chuc ban thanh cong voi du an CubeSat!
