/*
 * =====================================================
 * CUBESAT ESP32 - ANTENNA CONTROL (Simplified)
 * =====================================================
 * 
 * Hardware:
 * - ESP32 Dev Module
 * - SG90 Servo (Pin 13)
 * - Optional: MPU6050 (I2C: SDA=21, SCL=22)
 * - Optional: BMP280 (I2C: SDA=21, SCL=22)
 * 
 * Wiring:
 * SG90 Servo:
 *   Orange (Signal) -> GPIO 13
 *   Red (VCC)       -> 5V
 *   Brown (GND)     -> GND
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>
#include <Wire.h>

// ========== CONFIG ==========
const char* WIFI_SSID = "OCH 175 Tran Quoc Hoan";  // THAY DOI WIFI NAY
const char* WIFI_PASSWORD = "123456789";            // THAY DOI PASSWORD NAY

#define SERVO_PIN 13
#define SDA_PIN 21
#define SCL_PIN 22

Servo antennaServo;
WebSocketsServer webSocket = WebSocketsServer(81);

// State
struct {
  int antennaAngle = 0;
  int targetAngle = 0;
  bool isConnected = false;
} state;

unsigned long lastServoMove = 0;

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n===========================");
  Serial.println("CubeSat ESP32 Antenna System");
  Serial.println("===========================\n");
  
  // Init I2C (for future sensors)
  Wire.begin(SDA_PIN, SCL_PIN);
  
  // Init Servo
  initServo();
  
  // Scan I2C devices
  scanI2C();
  
  // Try WiFi connection
  connectWiFi();
  
  // Start WebSocket server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  
  Serial.println("[SYSTEM] Startup complete!\n");
}

// ========== LOOP ==========
void loop() {
  webSocket.loop();
  updateServo();
  
  // Print status every 10 seconds
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 10000) {
    lastPrint = millis();
    printStatus();
  }
}

// ========== SERVO ==========
void initServo() {
  Serial.print("[SERVO] Initializing SG90 on GPIO 13... ");
  
  ESP32PWM::allocateTimer(0);
  antennaServo.setPeriodHertz(50);  // 50Hz for SG90
  antennaServo.attach(SERVO_PIN, 500, 2400);  // 500-2400 microseconds
  antennaServo.write(0);  // Start at 0 degrees
  
  Serial.println("OK");
}

void updateServo() {
  // Smooth servo movement
  if (millis() - lastServoMove >= 15) {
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

void setServoAngle(int angle) {
  angle = constrain(angle, 0, 180);
  state.targetAngle = angle;
  
  char msg[100];
  sprintf(msg, "Servo target: %d degrees", angle);
  broadcastMessage(msg);
}

// ========== WIFI ==========
void connectWiFi() {
  Serial.print("[WIFI] Connecting to '");
  Serial.print(WIFI_SSID);
  Serial.println("'...");
  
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
    Serial.print("[WIFI] WebSocket: ws://");
    Serial.print(WiFi.localIP());
    Serial.println(":81");
    state.isConnected = true;
  } else {
    Serial.println("[WIFI] Failed - Starting AP mode");
    startAPMode();
  }
}

void startAPMode() {
  Serial.print("[WIFI] Starting Access Point... ");
  
  WiFi.mode(WIFI_AP);
  WiFi.softAP("CubeSat-ESP32", "12345678");
  
  Serial.println("OK");
  Serial.print("[WIFI] AP IP: ");
  Serial.println(WiFi.softAPIP());
  Serial.println("[WIFI] Connect to: CubeSat-ESP32 / 12345678");
}

// ========== I2C SCAN ==========
void scanI2C() {
  Serial.println("[I2C] Scanning I2C bus...");
  byte nDevices = 0;
  
  for (byte i = 1; i < 127; i++) {
    Wire.beginTransmission(i);
    byte error = Wire.endTransmission();
    
    if (error == 0) {
      Serial.printf("[I2C] Found device at 0x%02X\n", i);
      nDevices++;
    }
  }
  
  if (nDevices == 0) {
    Serial.println("[I2C] No I2C devices found (this is OK for antenna-only mode)");
  } else {
    Serial.printf("[I2C] Found %d device(s)\n", nDevices);
  }
  Serial.println();
}

// ========== WEBSOCKET ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client %u connected\n", num);
      broadcastMessage("Welcome to CubeSat GCS!");
      printStatus();
      break;
      
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client %u disconnected\n", num);
      break;
      
    case WStype_TEXT: {
      String msg = String((char*)payload).substring(0, length);
      handleWebSocketCommand(msg);
      break;
    }
    
    case WStype_BIN:
    case WStype_ERROR:
    case WStype_FRAGMENT_TEXT_START:
    case WStype_FRAGMENT_BIN_START:
    case WStype_FRAGMENT:
    case WStype_FRAGMENT_FIN:
      break;
  }
}

void handleWebSocketCommand(String msg) {
  Serial.print("[WS] Received: ");
  Serial.println(msg);
  
  // Format: CMD:ANTENNA:DEPLOY:90 or CMD:ANTENNA:RETRACT:0 or CMD:ANTENNA:SET:45
  if (msg.startsWith("CMD:ANTENNA:")) {
    String action = msg.substring(12);  // Remove "CMD:ANTENNA:"
    
    if (action == "DEPLOY" || action.startsWith("DEPLOY:")) {
      setServoAngle(90);
      broadcastMessage("ANTENNA: Deploying to 90 degrees");
    } 
    else if (action == "RETRACT" || action.startsWith("RETRACT:")) {
      setServoAngle(0);
      broadcastMessage("ANTENNA: Retracting to 0 degrees");
    }
    else if (action.startsWith("SET:")) {
      int angle = action.substring(4).toInt();
      setServoAngle(angle);
    }
    else if (action == "STATUS") {
      printStatus();
    }
  }
}

void broadcastMessage(const char* msg) {
  Serial.println(msg);
  webSocket.broadcastTXT(msg);
}

void printStatus() {
  char status[256];
  sprintf(status, 
    "[STATUS] Antenna: %d deg (target: %d) | WiFi: %s | WebSocket: %d clients",
    state.antennaAngle,
    state.targetAngle,
    WiFi.status() == WL_CONNECTED ? "OK" : "AP Mode",
    webSocket.connectedClients()
  );
  broadcastMessage(status);
}
