/*
 * CUBESAT SIMPLE TEST FIRMWARE
 * ============================
 * Firmware don gian de test ket noi GCS
 * Chi can ESP32, khong can cam bien
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>

// ============ CAU HINH - THAY DOI O DAY ============
const char* WIFI_SSID = "TEN_WIFI_CUA_BAN";      // Doi thanh ten WiFi cua ban
const char* WIFI_PASSWORD = "MAT_KHAU_WIFI";     // Doi thanh mat khau WiFi
#define TEAM_ID 1234                              // Doi thanh Team ID cua ban
// ==================================================

#define SERVO_PIN 13
#define LED_PIN 2

WebSocketsServer webSocket = WebSocketsServer(81);
Servo antennaServo;

// Bien telemetry (gia lap)
int msgId = 0;
float batteryVoltage = 4.2;
float temperature = 25.0;
float pressure = 101325;
float altitude = 0;
int antennaAngle = 0;
int targetAngle = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("\n================================");
  Serial.println("CUBESAT SIMPLE TEST FIRMWARE");
  Serial.println("================================\n");

  // Setup LED
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Setup Servo
  ESP32PWM::allocateTimer(0);
  antennaServo.setPeriodHertz(50);
  antennaServo.attach(SERVO_PIN, 500, 2400);
  antennaServo.write(0);
  Serial.println("[OK] Servo initialized");

  // Connect WiFi
  Serial.printf("[...] Connecting to WiFi: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n[OK] WiFi Connected!");
    Serial.printf("[IP] %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("[WS] ws://%s:81\n", WiFi.localIP().toString().c_str());
    digitalWrite(LED_PIN, HIGH);
  } else {
    Serial.println("\n[FAIL] WiFi connection failed!");
    Serial.println("[AP] Starting Access Point mode...");
    WiFi.softAP("CubeSat-Test", "cubesat123");
    Serial.printf("[AP] SSID: CubeSat-Test, Password: cubesat123\n");
    Serial.printf("[IP] %s\n", WiFi.softAPIP().toString().c_str());
    Serial.printf("[WS] ws://%s:81\n", WiFi.softAPIP().toString().c_str());
  }

  // Start WebSocket
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  Serial.println("[OK] WebSocket server started on port 81");

  Serial.println("\n================================");
  Serial.println("READY - Open GCS and connect!");
  Serial.println("================================\n");
}

void loop() {
  webSocket.loop();
  
  static unsigned long lastTelemetry = 0;
  if (millis() - lastTelemetry >= 1000) {
    lastTelemetry = millis();
    sendTelemetry();
  }

  // Smooth servo movement
  static unsigned long lastServo = 0;
  if (millis() - lastServo >= 20) {
    lastServo = millis();
    if (antennaAngle < targetAngle) {
      antennaAngle++;
      antennaServo.write(antennaAngle);
    } else if (antennaAngle > targetAngle) {
      antennaAngle--;
      antennaServo.write(antennaAngle);
    }
  }
}

void sendTelemetry() {
  msgId++;
  
  // Gia lap du lieu (random nho de trong tu nhien)
  temperature = 25.0 + random(-10, 10) / 10.0;
  pressure = 101325 + random(-100, 100);
  altitude = 100 + random(-5, 5);
  batteryVoltage = 4.2 - (msgId * 0.001); // Giam dan
  if (batteryVoltage < 3.3) batteryVoltage = 4.2;

  // Tao packet theo format
  String packet = String(TEAM_ID) + "," +
                  String(msgId) + "," +
                  "1," +                          // Status OK
                  String(batteryVoltage, 2) + "," +
                  String(temperature, 1) + "," +  // Temp1
                  String(temperature + 0.5, 1) + "," + // Temp2
                  String(pressure, 0) + "," +
                  String(altitude, 1) + "," +
                  String(random(0, 50) / 10.0, 1) + "," + // Velocity
                  String(9.8 + random(-5, 5) / 10.0, 1) + "," + // Acc
                  String(random(-50, 50) / 10.0, 1) + "," + // Roll
                  String(random(-50, 50) / 10.0, 1) + "," + // Pitch
                  String(random(0, 3600) / 10.0, 1) + "," + // Yaw
                  String(random(-10, 10) / 100.0, 2) + "," + // GX
                  String(random(-10, 10) / 100.0, 2) + "," + // GY
                  String(random(-10, 10) / 100.0, 2) + "," + // GZ
                  String(random(-10, 10) / 10.0, 1) + "," + // AX
                  String(random(-10, 10) / 10.0, 1) + "," + // AY
                  String(9.8 + random(-2, 2) / 10.0, 1) + "," + // AZ
                  "21.028," +                      // Lat (Ha Noi)
                  "105.853," +                     // Lon
                  String(packet.length() + 10);   // Len

  webSocket.broadcastTXT(packet);
  
  // Blink LED
  digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  
  Serial.printf("[TX] MSG#%d | Temp:%.1fC | Bat:%.2fV | Ant:%d°\n", 
                msgId, temperature, batteryVoltage, antennaAngle);
}

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  switch(type) {
    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", num);
      break;
      
    case WStype_CONNECTED:
      Serial.printf("[WS] Client #%u connected\n", num);
      webSocket.sendTXT(num, "CONNECTED:CubeSat-Test");
      break;
      
    case WStype_TEXT:
      String cmd = String((char*)payload);
      Serial.printf("[RX] Command: %s\n", cmd.c_str());
      handleCommand(cmd);
      break;
  }
}

void handleCommand(String cmd) {
  if (cmd.startsWith("CMD:ANTENNA:")) {
    int lastColon = cmd.lastIndexOf(':');
    int angle = cmd.substring(lastColon + 1).toInt();
    
    if (cmd.indexOf("DEPLOY") > 0) {
      targetAngle = 90;
      Serial.println("[CMD] Antenna DEPLOY -> 90°");
    } else if (cmd.indexOf("RETRACT") > 0) {
      targetAngle = 0;
      Serial.println("[CMD] Antenna RETRACT -> 0°");
    } else if (cmd.indexOf("SET") > 0) {
      targetAngle = constrain(angle, 0, 90);
      Serial.printf("[CMD] Antenna SET -> %d°\n", targetAngle);
    }
    
    // Gui xac nhan
    String response = "ACK:ANTENNA:" + String(targetAngle);
    webSocket.broadcastTXT(response);
  }
  else if (cmd == "CMD:SYSTEM:REBOOT") {
    Serial.println("[CMD] Rebooting...");
    webSocket.broadcastTXT("ACK:REBOOT");
    delay(1000);
    ESP.restart();
  }
}
