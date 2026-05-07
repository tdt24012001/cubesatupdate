/*
 * =====================================================
 * CUBESAT ANTENNA CONTROL - ESP32 FIRMWARE
 * =====================================================
 * 
 * Hardware:
 * - ESP32 DevKit
 * - SG90 Servo Motor (PWM on GPIO 13)
 * - MPU6050 IMU (I2C on GPIO 21/22)
 * - BMP280 Pressure Sensor (I2C on GPIO 21/22)
 * 
 * WiFi: Thay thế WiFi SSID và Password ở dưới
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BMP280.h>
#include <ArduinoJson.h>

// ========== WIFI CONFIGURATION ==========
const char* WIFI_SSID = "YOUR_WIFI_SSID";          // TODO: Thay WiFi SSID
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";  // TODO: Thay WiFi Password

// ========== HARDWARE PINS ==========
#define SERVO_PIN 13
#define SDA_PIN 21
#define SCL_PIN 22

// ========== SERVO CONFIGURATION ==========
Servo antennaServo;
int currentAngle = 0;
int targetAngle = 0;
unsigned long lastServoUpdate = 0;
const int SERVO_UPDATE_INTERVAL = 15; // ms

// ========== SENSORS ==========
Adafruit_MPU6050 mpu;
Adafruit_BMP280 bmp;
bool mpu_ok = false;
bool bmp_ok = false;

// ========== WEBSOCKET ==========
WebSocketsServer webSocket = WebSocketsServer(81);
bool clientConnected = false;

// ========== TELEMETRY DATA ==========
struct TelemetryData {
  float accelX, accelY, accelZ;
  float gyroX, gyroY, gyroZ;
  float temp, pressure;
  int antennaAngle;
  long uptime;
};
TelemetryData telemetry;
unsigned long lastTelemetrySend = 0;
const int TELEMETRY_INTERVAL = 100; // 100ms = 10Hz

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n=====================");
  Serial.println("CubeSat ESP32 Starting");
  Serial.println("=====================\n");
  
  // Init I2C
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Scan I2C devices for debugging
  scanI2C();
  
  // Init Servo
  initServo();
  
  // Init Sensors
  initMPU6050();
  initBMP280();
  
  // Connect WiFi
  connectWiFi();
  
  // Start WebSocket
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  
  Serial.println("Setup complete!\n");
}

// ========== MAIN LOOP ==========
void loop() {
  webSocket.loop();
  
  // Update servo smoothly
  updateServo();
  
  // Read sensors
  if (millis() % 50 == 0) { // Every 50ms
    readSensors();
  }
  
  // Send telemetry
  if (millis() - lastTelemetrySend >= TELEMETRY_INTERVAL) {
    lastTelemetrySend = millis();
    if (clientConnected) {
      sendTelemetry();
    }
  }
}

// ========== SERVO FUNCTIONS ==========
void initServo() {
  Serial.print("[SERVO] Initializing SG90... ");
  ESP32PWM::allocateTimer(0);
  antennaServo.setPeriodHertz(50); // 50Hz for SG90
  antennaServo.attach(SERVO_PIN, 500, 2400); // 500-2400us
  antennaServo.write(0); // Start at 0 degrees
  delay(500);
  Serial.println("OK");
}

void updateServo() {
  if (millis() - lastServoUpdate >= SERVO_UPDATE_INTERVAL) {
    lastServoUpdate = millis();
    
    if (currentAngle < targetAngle) {
      currentAngle++;
      antennaServo.write(currentAngle);
    } else if (currentAngle > targetAngle) {
      currentAngle--;
      antennaServo.write(currentAngle);
    }
  }
}

void setAntennaAngle(int angle) {
  targetAngle = constrain(angle, 0, 180);
  Serial.printf("[ANTENNA] Setting angle to %d degrees\n", targetAngle);
}

// ========== SENSOR FUNCTIONS ==========
void initMPU6050() {
  Serial.print("[MPU6050] Initializing... ");
  if (!mpu.begin(0x68)) {
    Serial.println("FAILED!");
    mpu_ok = false;
    return;
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  mpu_ok = true;
  Serial.println("OK");
}

void initBMP280() {
  Serial.print("[BMP280] Initializing... ");
  
  // Try I2C address 0x76 (primary)
  if (!bmp.begin(0x76)) {
    // Try I2C address 0x77 (secondary)
    Serial.println("Address 0x76 failed, trying 0x77...");
    if (!bmp.begin(0x77)) {
      Serial.println("FAILED! Check wiring and I2C addresses (0x76 or 0x77)");
      bmp_ok = false;
      return;
    }
  }
  
  bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,     // Operating Mode
                  Adafruit_BMP280::SAMPLING_X2,     // Temp. oversampling
                  Adafruit_BMP280::SAMPLING_X16,    // Pressure oversampling
                  Adafruit_BMP280::FILTER_X16,      // Filtering
                  Adafruit_BMP280::STANDBY_MS_500); // Standby time
  bmp_ok = true;
  Serial.println("OK");
}

void readSensors() {
  telemetry.uptime = millis();
  telemetry.antennaAngle = currentAngle;
  
  if (mpu_ok) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    telemetry.accelX = a.acceleration.x;
    telemetry.accelY = a.acceleration.y;
    telemetry.accelZ = a.acceleration.z;
    telemetry.gyroX = g.gyro.x;
    telemetry.gyroY = g.gyro.y;
    telemetry.gyroZ = g.gyro.z;
  }
  
  if (bmp_ok) {
    telemetry.temp = bmp.readTemperature();
    telemetry.pressure = bmp.readPressure() / 100.0F; // hPa
  }
}

// ========== WEBSOCKET FUNCTIONS ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client %u connected\n", num);
      clientConnected = true;
      sendSystemMessage("Connected to CubeSat Ground Station");
      break;
      
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client %u disconnected\n", num);
      clientConnected = false;
      break;
      
    case WStype_TEXT:
      handleWebSocketMessage(payload, length);
      break;
      
    default:
      break;
  }
}

void handleWebSocketMessage(uint8_t * payload, size_t length) {
  char message[length + 1];
  memcpy(message, payload, length);
  message[length] = '\0';
  
  Serial.printf("[WS] Received: %s\n", message);
  
  // Parse command
  String cmd(message);
  
  if (cmd.startsWith("CMD:ANTENNA:SET:")) {
    int angle = cmd.substring(16).toInt();
    setAntennaAngle(angle);
  } 
  else if (cmd == "CMD:ANTENNA:DEPLOY:90") {
    setAntennaAngle(90);
  } 
  else if (cmd == "CMD:ANTENNA:RETRACT:0") {
    setAntennaAngle(0);
  }
  else if (cmd == "CMD:STATUS") {
    sendSystemMessage("System OK. Antenna: " + String(currentAngle) + "°");
  }
}

void sendTelemetry() {
  if (!clientConnected) return;
  
  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();
  
  obj["type"] = "TELEMETRY";
  obj["accelX"] = telemetry.accelX;
  obj["accelY"] = telemetry.accelY;
  obj["accelZ"] = telemetry.accelZ;
  obj["gyroX"] = telemetry.gyroX;
  obj["gyroY"] = telemetry.gyroY;
  obj["gyroZ"] = telemetry.gyroZ;
  obj["temp"] = telemetry.temp;
  obj["pressure"] = telemetry.pressure;
  obj["antenna"] = telemetry.antennaAngle;
  obj["uptime"] = telemetry.uptime;
  
  String json;
  serializeJson(doc, json);
  webSocket.broadcastTXT(json);
}

void sendSystemMessage(String msg) {
  if (!clientConnected) return;
  
  JsonDocument doc;
  JsonObject obj = doc.to<JsonObject>();
  obj["type"] = "SYSTEM";
  obj["message"] = msg;
  
  String json;
  serializeJson(doc, json);
  webSocket.broadcastTXT(json);
}

// ========== WIFI FUNCTIONS ==========
void connectWiFi() {
  Serial.print("[WIFI] Connecting to ");
  Serial.print(WIFI_SSID);
  Serial.println("...");
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  Serial.println();
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("[WIFI] Connected!");
    Serial.print("[WIFI] IP: ");
    Serial.println(WiFi.localIP());
    Serial.println("[WIFI] WebSocket: ws://" + WiFi.localIP().toString() + ":81");
  } else {
    Serial.println("[WIFI] Failed to connect!");
  }
}

// ========== I2C SCAN ==========
void scanI2C() {
  Serial.println("[I2C] Scanning I2C devices...");
  byte nDevices = 0;
  
  for (byte i = 1; i < 127; i++) {
    Wire.beginTransmission(i);
    byte error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.print("[I2C] Found device at address 0x");
      if (i < 16) Serial.print("0");
      Serial.println(i, HEX);
      nDevices++;
    }
  }
  
  if (nDevices == 0) {
    Serial.println("[I2C] No I2C devices found! Check wiring!");
  } else {
    Serial.printf("[I2C] Found %d device(s)\n\n", nDevices);
  }
}
