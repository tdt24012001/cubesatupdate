/*
 * =====================================================
 * CUBESAT ARDUINO - ANTENNA CONTROL (Serial Bridge)
 * =====================================================
 * 
 * Phiên bản Arduino dựa trên ESP32 firmware
 * Giao tiếp qua Serial với máy tính chạy Web Dashboard
 * 
 * Hardware:
 * - Arduino Uno/Mega/Nano
 * - SG90 Servo (Pin 9)
 * - USB Cable (kết nối với máy tính)
 * 
 * Wiring:
 * SG90 Servo:
 *   Orange (Signal) -> Pin 9 (PWM)
 *   Red (VCC)       -> 5V
 *   Brown (GND)     -> GND
 * 
 * Serial Protocol (115200 baud):
 *   Nhận lệnh:
 *     CMD:ANTENNA:DEPLOY:90
 *     CMD:ANTENNA:RETRACT:0
 *     CMD:ANTENNA:SET:45
 *     CMD:ANTENNA:STATUS
 *   
 *   Gửi phản hồi:
 *     [STATUS] Antenna: 45 deg (target: 90) | Mode: Serial
 *     ANTENNA: Deploying to 90 degrees
 */

#include <Servo.h>

// ========== CONFIG ==========
#define SERVO_PIN 9
#define SERIAL_BAUD 115200

Servo antennaServo;

// State
struct {
  int antennaAngle = 0;
  int targetAngle = 0;
  bool isConnected = false;
} state;

unsigned long lastServoMove = 0;
unsigned long lastStatusPrint = 0;

// ========== SETUP ==========
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(1000);
  
  Serial.println("\n\n===========================");
  Serial.println("CubeSat Arduino Antenna System");
  Serial.println("===========================\n");
  
  // Init Servo
  initServo();
  
  Serial.println("[SYSTEM] Startup complete!");
  Serial.println("[INFO] Waiting for commands via Serial...");
  Serial.println("[INFO] Connect to Web Dashboard via Serial Bridge\n");
}

// ========== LOOP ==========
void loop() {
  // Handle serial commands
  if (Serial.available()) {
    handleSerialCommand();
  }
  
  // Update servo position
  updateServo();
  
  // Print status every 10 seconds
  if (millis() - lastStatusPrint > 10000) {
    lastStatusPrint = millis();
    printStatus();
  }
}

// ========== SERVO ==========
void initServo() {
  Serial.print("[SERVO] Initializing SG90 on Pin 9... ");
  
  antennaServo.attach(SERVO_PIN);
  antennaServo.write(0);  // Start at 0 degrees
  state.antennaAngle = 0;
  state.targetAngle = 0;
  
  delay(500);
  Serial.println("OK");
}

void updateServo() {
  // Smooth servo movement (15ms per step)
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

// ========== SERIAL COMMAND HANDLING ==========
void handleSerialCommand() {
  String msg = Serial.readStringUntil('\n');
  msg.trim();
  
  if (msg.length() == 0) return;
  
  Serial.print("[RX] Received: ");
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
  else if (msg == "PING") {
    Serial.println("PONG");
  }
  else if (msg == "HELP") {
    printHelp();
  }
}

void broadcastMessage(const char* msg) {
  Serial.println(msg);
}

void printStatus() {
  char status[256];
  sprintf(status, 
    "[STATUS] Antenna: %d deg (target: %d) | Mode: Serial | Ready: YES",
    state.antennaAngle,
    state.targetAngle
  );
  broadcastMessage(status);
}

void printHelp() {
  Serial.println("\n=== AVAILABLE COMMANDS ===");
  Serial.println("CMD:ANTENNA:DEPLOY:90   - Deploy antenna to 90 degrees");
  Serial.println("CMD:ANTENNA:RETRACT:0   - Retract antenna to 0 degrees");
  Serial.println("CMD:ANTENNA:SET:45      - Set antenna to 45 degrees");
  Serial.println("CMD:ANTENNA:STATUS      - Get current status");
  Serial.println("PING                    - Test connection");
  Serial.println("HELP                    - Show this help");
  Serial.println("==========================\n");
}
