/*
 * CUBESAT ANTENNA CONTROL - ARDUINO + WiFi SHIELD
 * ================================================
 * 
 * Arduino Uno/Mega + WiFi Shield (Wireless Expansion Board)
 * hoặc Arduino MKR WiFi 1010
 * 
 * Phần cứng:
 * - Arduino Uno/Mega + WiFi Shield
 * - hoặc Arduino MKR WiFi 1010
 * - SG90 Servo Motor
 * 
 * Wiring (Arduino Uno + WiFi Shield):
 * - SG90 Signal -> Arduino Pin 9 (PWM)
 * - SG90 VCC    -> 5V
 * - SG90 GND    -> GND
 * - WiFi Shield gắn vào Socket Shield
 * 
 * Lưu ý: Bạn cần cài đặt library:
 * - WiFi library (có sẵn)
 * - hoặc WiFi101 (cho MKR WiFi 1010)
 */

#include <Servo.h>
#include <WiFi.h>
#include <WebSocketClient.h>

// ==================== WiFi CONFIGURATION ====================
const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";

// WebSocket Server
const char* WS_HOST = "192.168.1.100";  // IP của GCS hoặc máy tính
const int WS_PORT = 8080;               // Port WebSocket

// ==================== SERVO CONFIGURATION ====================
#define SERVO_PIN 9
#define SG90_MIN_ANGLE 0
#define SG90_MAX_ANGLE 180
#define SG90_CENTER 90

// ==================== VARIABLES ====================
Servo antennaServo;
int currentAngle = 0;
int targetAngle = 0;
boolean isDeployed = false;

WiFiClient wifiClient;
WebSocketClient webSocketClient;

unsigned long lastServoMove = 0;
const int SERVO_STEP_DELAY = 20;

// ==================== SETUP ====================
void setup() {
  Serial.begin(115200);
  delay(2000);
  
  Serial.println("\n=====================================");
  Serial.println("CUBESAT - ARDUINO + WiFi SHIELD");
  Serial.println("=====================================");
  
  initServo();
  initWiFi();
  initWebSocket();
}

// ==================== MAIN LOOP ====================
void loop() {
  // Kiểm tra kết nối WiFi
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WiFi] Mất kết nối, tái kết nối...");
    initWiFi();
    return;
  }
  
  // Kiểm tra WebSocket
  if (!wifiClient.connected()) {
    Serial.println("[WebSocket] Mất kết nối, tái kết nối...");
    initWebSocket();
    return;
  }
  
  // Nhận dữ liệu từ WebSocket
  handleWebSocket();
  
  // Cập nhật servo
  updateServo();
  
  // In thông tin status định kỳ
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus > 2000) {
    lastStatus = millis();
    printStatus();
  }
}

// ==================== WiFi INITIALIZATION ====================
void initWiFi() {
  Serial.print("[WiFi] Kết nối đến ");
  Serial.println(WIFI_SSID);
  
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[WiFi] Kết nối thành công!");
    Serial.print("[WiFi] IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n[ERROR] Không thể kết nối WiFi");
  }
}

// ==================== WEBSOCKET INITIALIZATION ====================
void initWebSocket() {
  Serial.print("[WebSocket] Kết nối đến ws://");
  Serial.print(WS_HOST);
  Serial.print(":");
  Serial.println(WS_PORT);
  
  if (wifiClient.connect(WS_HOST, WS_PORT)) {
    webSocketClient.path = "/";
    webSocketClient.host = WS_HOST;
    
    if (webSocketClient.handshake(wifiClient)) {
      Serial.println("[WebSocket] Handshake thành công!");
      sendWebSocketMessage("Arduino connected");
    } else {
      Serial.println("[ERROR] WebSocket handshake failed");
    }
  } else {
    Serial.println("[ERROR] Không thể kết nối đến server");
  }
}

// ==================== WEBSOCKET MESSAGE HANDLING ====================
void handleWebSocket() {
  if (webSocketClient.available()) {
    String data = webSocketClient.readStringUntil('\n');
    
    if (data.length() > 0) {
      Serial.print("[WebSocket] Nhận: ");
      Serial.println(data);
      
      parseCommand(data);
    }
  }
}

void sendWebSocketMessage(String message) {
  webSocketClient.send(message);
  Serial.print("[WebSocket] Gửi: ");
  Serial.println(message);
}

// ==================== COMMAND PARSING ====================
void parseCommand(String command) {
  command.trim();
  command.toUpperCase();
  
  if (command.indexOf("CMD:ANTENNA:DEPLOY") >= 0) {
    deployAntenna();
  }
  else if (command.indexOf("CMD:ANTENNA:RETRACT") >= 0) {
    retractAntenna();
  }
  else if (command.indexOf("CMD:ANTENNA:SET:") >= 0) {
    int idx = command.indexOf("SET:") + 4;
    String angleStr = command.substring(idx);
    int angle = angleStr.toInt();
    setAngle(angle);
  }
  else if (command.indexOf("CMD:SYSTEM:REBOOT") >= 0) {
    Serial.println("[System] Rebooting in 3 seconds...");
    delay(3000);
    // Arduino reset
    asm volatile ("jmp 0");
  }
}

// ==================== SERVO CONTROL ====================
void initServo() {
  Serial.print("[SERVO] Khởi tạo SG90... ");
  antennaServo.attach(SERVO_PIN);
  antennaServo.write(SG90_MIN_ANGLE);
  currentAngle = SG90_MIN_ANGLE;
  targetAngle = SG90_MIN_ANGLE;
  delay(500);
  Serial.println("OK ✓");
}

void updateServo() {
  if (millis() - lastServoMove >= SERVO_STEP_DELAY) {
    lastServoMove = millis();
    
    if (currentAngle < targetAngle) {
      currentAngle++;
      antennaServo.write(currentAngle);
    } 
    else if (currentAngle > targetAngle) {
      currentAngle--;
      antennaServo.write(currentAngle);
    }
  }
}

void setAngle(int angle) {
  angle = constrain(angle, SG90_MIN_ANGLE, SG90_MAX_ANGLE);
  
  if (targetAngle != angle) {
    targetAngle = angle;
    
    if (angle == SG90_MIN_ANGLE) {
      isDeployed = false;
    } 
    else if (angle == SG90_MAX_ANGLE) {
      isDeployed = true;
    }
    
    String msg = "ANTENNA_MOVING:" + String(angle);
    sendWebSocketMessage(msg);
  }
}

void deployAntenna() {
  Serial.println("[ANTENNA] Mở antenna...");
  setAngle(SG90_CENTER);
  isDeployed = true;
  sendWebSocketMessage("ANTENNA_DEPLOYED");
}

void retractAntenna() {
  Serial.println("[ANTENNA] Đóng antenna...");
  setAngle(SG90_MIN_ANGLE);
  isDeployed = false;
  sendWebSocketMessage("ANTENNA_RETRACTED");
}

// ==================== STATUS REPORTING ====================
void printStatus() {
  Serial.print("[STATUS] Angle: ");
  Serial.print(currentAngle);
  Serial.print("° | State: ");
  Serial.print(isDeployed ? "DEPLOYED" : "RETRACTED");
  Serial.print(" | WiFi: ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "OK" : "DISCONNECTED");
}
