/*
 * =====================================================
 * CUBESAT TELEMETRY & CONTROL SYSTEM - FULL FIRMWARE
 * =====================================================
 * 
 * Hardware Requirements:
 * - ESP32 DevKit v1 or similar
 * - MPU6050 IMU Sensor (I2C)
 * - BMP280 Pressure/Temperature Sensor (I2C)
 * - SG90 Micro Servo Motor (for antenna deployment)
 * - Optional: GPS Module (Serial)
 * - Optional: LoRa Module (SPI) for long-range communication
 * 
 * SG90 Servo Specifications:
 * - Operating Voltage: 4.8V - 6V (recommend 5V)
 * - Stall Torque: 1.8 kg/cm (4.8V)
 * - Operating Speed: 0.1 sec/60 degrees (4.8V)
 * - Rotation Range: 0 - 180 degrees
 * - PWM Frequency: 50Hz
 * - Pulse Width: 500us (0 deg) to 2400us (180 deg)
 * - Wire Colors: Orange=Signal, Red=VCC, Brown=GND
 * 
 * Wiring:
 * - MPU6050 SDA    -> GPIO 21
 * - MPU6050 SCL    -> GPIO 22
 * - BMP280 SDA     -> GPIO 21 (shared I2C bus)
 * - BMP280 SCL     -> GPIO 22 (shared I2C bus)
 * - SG90 Signal (Orange) -> GPIO 13
 * - SG90 VCC (Red)       -> 5V from ESP32 or external 5V
 * - SG90 GND (Brown)     -> GND
 * 
 * IMPORTANT: SG90 can draw up to 650mA under load!
 * If ESP32 resets when servo moves, use external 5V power for servo.
 * 
 * Libraries Required (install via Arduino Library Manager):
 * - WebSockets by Markus Sattler
 * - ESP32Servo by Kevin Harrington
 * - Adafruit MPU6050
 * - Adafruit BMP280
 * - ArduinoJson
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BMP280.h>
#include <ArduinoJson.h>

// ==================== CONFIGURATION ====================
// WiFi Configuration
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// Hardware Pins
#define SERVO_PIN 13
#define I2C_SDA 21
#define I2C_SCL 22
#define BATTERY_PIN 34  // ADC pin for battery voltage monitoring

// SG90 Servo Configuration
#define SG90_MIN_PULSE 500    // Minimum pulse width in microseconds (0 degrees)
#define SG90_MAX_PULSE 2400   // Maximum pulse width in microseconds (180 degrees)
#define SG90_FREQ 50          // PWM frequency in Hz
#define SERVO_MOVE_DELAY 15   // Delay between servo steps in ms (controls speed)

// Telemetry Configuration
#define TELEMETRY_INTERVAL_MS 100  // Send telemetry every 100ms (10Hz)
#define WEBSOCKET_PORT 81

// Satellite Configuration
const char* SAT_NAME = "CUBESAT-01";
const char* SAT_CALLSIGN = "VN1SAT";

// ==================== GLOBAL OBJECTS ====================
WebSocketsServer webSocket = WebSocketsServer(WEBSOCKET_PORT);
Servo antennaServo;
Adafruit_MPU6050 mpu;
Adafruit_BMP280 bmp;

// ==================== STATE VARIABLES ====================
struct SatelliteState {
  // Connection
  bool clientConnected = false;
  uint8_t clientNum = 0;
  
  // Antenna
  int antennaAngle = 0;
  int targetAngle = 0;
  bool antennaDeployed = false;
  
  // IMU Data
  float accelX = 0, accelY = 0, accelZ = 0;
  float gyroX = 0, gyroY = 0, gyroZ = 0;
  float roll = 0, pitch = 0, yaw = 0;
  
  // Environment
  float temperature = 0;
  float pressure = 0;
  float altitude = 0;
  
  // Power
  float batteryVoltage = 0;
  float batteryPercent = 0;
  
  // System
  unsigned long uptime = 0;
  unsigned long packetCount = 0;
  int rssi = 0;
  
  // Sensors status
  bool mpuOk = false;
  bool bmpOk = false;
} state;

unsigned long lastTelemetryTime = 0;
unsigned long startTime = 0;

// Complementary filter variables
float compRoll = 0, compPitch = 0;
unsigned long lastFilterTime = 0;
const float ALPHA = 0.98;  // Complementary filter coefficient

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  Serial.println("\n");
  Serial.println("=============================================");
  Serial.println("   CUBESAT GROUND CONTROL SYSTEM - ESP32");
  Serial.println("=============================================");
  
  startTime = millis();
  
  // Initialize I2C
  Wire.begin(I2C_SDA, I2C_SCL);
  
  // Initialize Servo
  initServo();
  
  // Initialize Sensors
  initSensors();
  
  // Connect to WiFi
  connectWiFi();
  
  // Start WebSocket Server
  startWebSocket();
  
  Serial.println("\n[SYSTEM] Initialization complete!");
  Serial.println("=============================================\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  webSocket.loop();
  
  // Read sensors and send telemetry at fixed interval
  if (millis() - lastTelemetryTime >= TELEMETRY_INTERVAL_MS) {
    lastTelemetryTime = millis();
    
    readSensors();
    updateState();
    
    if (state.clientConnected) {
      sendTelemetry();
    }
  }
  
  // Smooth servo movement
  updateServo();
}

// ==================== INITIALIZATION FUNCTIONS ====================
void initServo() {
  Serial.print("[SERVO] Initializing SG90 antenna servo... ");
  
  // Allocate timer for servo PWM
  ESP32PWM::allocateTimer(0);
  
  // Configure for SG90 specifications
  antennaServo.setPeriodHertz(SG90_FREQ);  // 50Hz standard for SG90
  antennaServo.attach(SERVO_PIN, SG90_MIN_PULSE, SG90_MAX_PULSE);
  
  // Move to initial position (retracted)
  antennaServo.write(0);
  delay(500);  // Wait for servo to reach position
  
  Serial.println("OK");
  Serial.println("[SERVO] SG90 configured: 500-2400us pulse, 50Hz");
}

void initSensors() {
  // Initialize MPU6050
  Serial.print("[MPU6050] Initializing IMU... ");
  if (mpu.begin()) {
    state.mpuOk = true;
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("OK");
  } else {
    Serial.println("FAILED!");
  }
  
  // Initialize BMP280
  Serial.print("[BMP280] Initializing pressure sensor... ");
  if (bmp.begin(0x76) || bmp.begin(0x77)) {
    state.bmpOk = true;
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL,
                    Adafruit_BMP280::SAMPLING_X2,
                    Adafruit_BMP280::SAMPLING_X16,
                    Adafruit_BMP280::FILTER_X16,
                    Adafruit_BMP280::STANDBY_MS_500);
    Serial.println("OK");
  } else {
    Serial.println("FAILED!");
  }
}

void connectWiFi() {
  Serial.print("[WIFI] Connecting to ");
  Serial.print(WIFI_SSID);
  
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" Connected!");
    Serial.print("[WIFI] IP Address: ");
    Serial.println(WiFi.localIP());
    Serial.print("[WIFI] Signal Strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println(" FAILED!");
    Serial.println("[WIFI] Starting AP mode...");
    WiFi.softAP("CubeSat-AP", "cubesat123");
    Serial.print("[WIFI] AP IP: ");
    Serial.println(WiFi.softAPIP());
  }
}

void startWebSocket() {
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.print("[WEBSOCKET] Server started on port ");
  Serial.println(WEBSOCKET_PORT);
}

// ==================== WEBSOCKET HANDLER ====================
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", num);
      state.clientConnected = false;
      break;
      
    case WStype_CONNECTED: {
      IPAddress ip = webSocket.remoteIP(num);
      Serial.printf("[WS] Client #%u connected from %s\n", num, ip.toString().c_str());
      state.clientConnected = true;
      state.clientNum = num;
      
      // Send welcome message
      sendSystemMessage("Connected to " + String(SAT_NAME) + " (" + String(SAT_CALLSIGN) + ")");
      break;
    }
    
    case WStype_TEXT: {
      String message = String((char*)payload);
      Serial.printf("[WS] Received: %s\n", message.c_str());
      processCommand(message);
      break;
    }
  }
}

// ==================== COMMAND PROCESSOR ====================
void processCommand(String cmd) {
  cmd.trim();
  
  // Parse command format: CMD:CATEGORY:ACTION:VALUE
  if (cmd.startsWith("CMD:")) {
    cmd = cmd.substring(4);  // Remove "CMD:" prefix
    
    int firstColon = cmd.indexOf(':');
    int secondColon = cmd.indexOf(':', firstColon + 1);
    
    String category = cmd.substring(0, firstColon);
    String action = cmd.substring(firstColon + 1, secondColon > 0 ? secondColon : cmd.length());
    String value = secondColon > 0 ? cmd.substring(secondColon + 1) : "";
    
    if (category == "ANTENNA") {
      handleAntennaCommand(action, value);
    } else if (category == "SYSTEM") {
      handleSystemCommand(action, value);
    } else if (category == "TELEMETRY") {
      handleTelemetryCommand(action, value);
    }
  }
}

void handleAntennaCommand(String action, String value) {
  if (action == "DEPLOY") {
    state.targetAngle = 90;
    state.antennaDeployed = true;
    sendSystemMessage("Antenna deploying to 90 degrees");
  } 
  else if (action == "RETRACT") {
    state.targetAngle = 0;
    state.antennaDeployed = false;
    sendSystemMessage("Antenna retracting to 0 degrees");
  } 
  else if (action == "SET") {
    int angle = value.toInt();
    angle = constrain(angle, 0, 90);
    state.targetAngle = angle;
    state.antennaDeployed = (angle > 45);
    sendSystemMessage("Antenna moving to " + String(angle) + " degrees");
  }
}

void handleSystemCommand(String action, String value) {
  if (action == "REBOOT") {
    sendSystemMessage("Rebooting in 3 seconds...");
    delay(3000);
    ESP.restart();
  } 
  else if (action == "STATUS") {
    sendStatusReport();
  }
  else if (action == "SERVO_TEST") {
    sendSystemMessage("Running SG90 servo test sweep...");
    testServoSweep();
    sendSystemMessage("Servo test complete");
  }
}

void handleTelemetryCommand(String action, String value) {
  if (action == "REQUEST") {
    sendTelemetry();
  }
}

// ==================== SENSOR READING ====================
void readSensors() {
  // Read MPU6050
  if (state.mpuOk) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    
    state.accelX = a.acceleration.x;
    state.accelY = a.acceleration.y;
    state.accelZ = a.acceleration.z;
    
    state.gyroX = g.gyro.x * 180.0 / PI;  // Convert to degrees/sec
    state.gyroY = g.gyro.y * 180.0 / PI;
    state.gyroZ = g.gyro.z * 180.0 / PI;
    
    // Calculate orientation using complementary filter
    calculateOrientation();
  }
  
  // Read BMP280
  if (state.bmpOk) {
    state.temperature = bmp.readTemperature();
    state.pressure = bmp.readPressure() / 100.0;  // Convert to hPa
    state.altitude = bmp.readAltitude(1013.25);   // Sea level pressure
  }
  
  // Read battery voltage (voltage divider: 100k/100k for 0-6.6V range)
  int adcValue = analogRead(BATTERY_PIN);
  state.batteryVoltage = (adcValue / 4095.0) * 3.3 * 2;  // Adjust multiplier based on your divider
  state.batteryPercent = map(state.batteryVoltage * 100, 320, 420, 0, 100);  // 3.2V-4.2V for LiPo
  state.batteryPercent = constrain(state.batteryPercent, 0, 100);
  
  // Read WiFi signal strength
  state.rssi = WiFi.RSSI();
}

void calculateOrientation() {
  unsigned long currentTime = millis();
  float dt = (currentTime - lastFilterTime) / 1000.0;
  lastFilterTime = currentTime;
  
  if (dt <= 0 || dt > 1) return;
  
  // Calculate angles from accelerometer
  float accelRoll = atan2(state.accelY, state.accelZ) * 180.0 / PI;
  float accelPitch = atan2(-state.accelX, sqrt(state.accelY * state.accelY + state.accelZ * state.accelZ)) * 180.0 / PI;
  
  // Complementary filter
  compRoll = ALPHA * (compRoll + state.gyroX * dt) + (1 - ALPHA) * accelRoll;
  compPitch = ALPHA * (compPitch + state.gyroY * dt) + (1 - ALPHA) * accelPitch;
  
  state.roll = compRoll;
  state.pitch = compPitch;
  state.yaw += state.gyroZ * dt;  // Gyro integration only (will drift)
}

// ==================== STATE UPDATE ====================
void updateState() {
  state.uptime = (millis() - startTime) / 1000;
  state.antennaAngle = antennaServo.read();
}

// Servo movement timing
unsigned long lastServoMove = 0;

void updateServo() {
  // Smooth servo movement for SG90
  // Move 1 degree every SERVO_MOVE_DELAY ms for smooth operation
  if (millis() - lastServoMove >= SERVO_MOVE_DELAY) {
    lastServoMove = millis();
    
    if (state.antennaAngle < state.targetAngle) {
      state.antennaAngle++;
      antennaServo.write(state.antennaAngle);
    } else if (state.antennaAngle > state.targetAngle) {
      state.antennaAngle--;
      antennaServo.write(state.antennaAngle);
    }
  }
}

// Direct servo control (for calibration)
void setServoAngle(int angle) {
  angle = constrain(angle, 0, 180);
  state.antennaAngle = angle;
  state.targetAngle = angle;
  antennaServo.write(angle);
}

// Test servo sweep (for calibration)
void testServoSweep() {
  Serial.println("[SERVO] Testing SG90 sweep...");
  
  // Sweep from 0 to 90 degrees
  for (int pos = 0; pos <= 90; pos++) {
    antennaServo.write(pos);
    delay(20);
  }
  delay(500);
  
  // Sweep back to 0
  for (int pos = 90; pos >= 0; pos--) {
    antennaServo.write(pos);
    delay(20);
  }
  
  Serial.println("[SERVO] Sweep test complete");
}

// ==================== TELEMETRY TRANSMISSION ====================
void sendTelemetry() {
  StaticJsonDocument<512> doc;
  
  // Packet info
  doc["type"] = "telemetry";
  doc["id"] = state.packetCount++;
  doc["timestamp"] = millis();
  doc["callsign"] = SAT_CALLSIGN;
  
  // IMU data
  JsonObject imu = doc.createNestedObject("imu");
  imu["ax"] = round(state.accelX * 100) / 100.0;
  imu["ay"] = round(state.accelY * 100) / 100.0;
  imu["az"] = round(state.accelZ * 100) / 100.0;
  imu["gx"] = round(state.gyroX * 100) / 100.0;
  imu["gy"] = round(state.gyroY * 100) / 100.0;
  imu["gz"] = round(state.gyroZ * 100) / 100.0;
  imu["roll"] = round(state.roll * 10) / 10.0;
  imu["pitch"] = round(state.pitch * 10) / 10.0;
  imu["yaw"] = round(state.yaw * 10) / 10.0;
  
  // Environment
  JsonObject env = doc.createNestedObject("env");
  env["temp"] = round(state.temperature * 10) / 10.0;
  env["pressure"] = round(state.pressure * 10) / 10.0;
  env["altitude"] = round(state.altitude * 10) / 10.0;
  
  // Power
  JsonObject power = doc.createNestedObject("power");
  power["voltage"] = round(state.batteryVoltage * 100) / 100.0;
  power["percent"] = state.batteryPercent;
  
  // Antenna
  JsonObject antenna = doc.createNestedObject("antenna");
  antenna["angle"] = state.antennaAngle;
  antenna["deployed"] = state.antennaDeployed;
  
  // System
  JsonObject sys = doc.createNestedObject("sys");
  sys["uptime"] = state.uptime;
  sys["rssi"] = state.rssi;
  sys["heap"] = ESP.getFreeHeap();
  
  String output;
  serializeJson(doc, output);
  webSocket.sendTXT(state.clientNum, output);
}

void sendSystemMessage(String message) {
  StaticJsonDocument<256> doc;
  doc["type"] = "system";
  doc["message"] = message;
  doc["timestamp"] = millis();
  
  String output;
  serializeJson(doc, output);
  webSocket.sendTXT(state.clientNum, output);
}

void sendStatusReport() {
  StaticJsonDocument<512> doc;
  doc["type"] = "status";
  doc["name"] = SAT_NAME;
  doc["callsign"] = SAT_CALLSIGN;
  doc["uptime"] = state.uptime;
  doc["ip"] = WiFi.localIP().toString();
  doc["rssi"] = state.rssi;
  doc["heap"] = ESP.getFreeHeap();
  doc["mpu_ok"] = state.mpuOk;
  doc["bmp_ok"] = state.bmpOk;
  
  String output;
  serializeJson(doc, output);
  webSocket.sendTXT(state.clientNum, output);
}
