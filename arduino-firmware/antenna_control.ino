/*
 * CUBESAT ANTENNA CONTROL - ARDUINO VERSION
 * ==========================================
 * 
 * Phần mềm điều khiển Antenna SG90 trên Arduino
 * 
 * Phần cứng cần thiết:
 * - Arduino Uno/Mega/Nano
 * - SG90 Servo Motor
 * - 5V Power Supply (tối thiểu 1A cho servo)
 * 
 * Wiring:
 * - SG90 Signal (Orange) -> Arduino Pin 9 (PWM)
 * - SG90 VCC (Red)       -> 5V
 * - SG90 GND (Brown)     -> GND
 * 
 * Giao thức nhận lệnh qua Serial (115200 baud):
 * - "DEPLOY"     : Mở antenna (90 độ)
 * - "RETRACT"    : Đóng antenna (0 độ)
 * - "SET:45"     : Đặt góc tùy ý (0-180)
 * - "STATUS"     : Trả về trạng thái hiện tại
 * - "TEST"       : Quét servo test
 */

#include <Servo.h>

// ==================== CONFIGURATION ====================
#define SERVO_PIN 9          // PWM pin cho servo
#define SERIAL_BAUD 115200   // Serial communication baud rate

// SG90 Specifications
#define SG90_MIN_ANGLE 0      // Góc tối thiểu (retracted)
#define SG90_MAX_ANGLE 180    // Góc tối đa
#define SG90_CENTER 90        // Góc mở hoàn toàn (90 độ)

// ==================== VARIABLES ====================
Servo antennaServo;
int currentAngle = 0;         // Góc hiện tại
int targetAngle = 0;          // Góc mục tiêu
boolean isMoving = false;
boolean isDeployed = false;   // true = mở, false = đóng

unsigned long lastServoMove = 0;
const int SERVO_STEP_DELAY = 20;  // ms giữa mỗi bước (kiểm soát tốc độ)

// ==================== SETUP ====================
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(100);
  
  Serial.println("\n=======================================");
  Serial.println("CUBESAT ANTENNA CONTROL - ARDUINO");
  Serial.println("=======================================");
  
  initServo();
  
  Serial.println("\nKhả dụng lệnh:");
  Serial.println("  DEPLOY    - Mở antenna");
  Serial.println("  RETRACT   - Đóng antenna");
  Serial.println("  SET:45    - Đặt góc (0-180)");
  Serial.println("  STATUS    - Xem trạng thái");
  Serial.println("  TEST      - Quét servo test");
  Serial.println("  SPEED:X   - Đặt tốc độ (1-50)");
  Serial.println("=======================================\n");
}

// ==================== MAIN LOOP ====================
void loop() {
  // Xử lý lệnh serial nếu có
  if (Serial.available()) {
    handleSerialCommand();
  }
  
  // Cập nhật vị trí servo
  updateServo();
  
  // In thông tin trạng thái định kỳ
  static unsigned long lastStatus = 0;
  if (millis() - lastStatus > 1000) {
    lastStatus = millis();
    printStatus();
  }
}

// ==================== SERVO INITIALIZATION ====================
void initServo() {
  Serial.print("[SERVO] Khởi tạo SG90... ");
  
  // Gắn servo vào pin với range 1000-2000 microseconds
  antennaServo.attach(SERVO_PIN, 1000, 2000);
  
  // Di chuyển về vị trí ban đầu (đóng)
  antennaServo.write(SG90_MIN_ANGLE);
  currentAngle = SG90_MIN_ANGLE;
  targetAngle = SG90_MIN_ANGLE;
  isDeployed = false;
  
  delay(500);
  Serial.println("OK ✓");
  Serial.println("[INFO] Servo ở vị trí: RETRACTED (0°)");
}

// ==================== SERVO CONTROL ====================
void updateServo() {
  // Di chuyển từ từ từ vị trí hiện tại tới vị trí mục tiêu
  if (millis() - lastServoMove >= SERVO_STEP_DELAY) {
    lastServoMove = millis();
    
    if (currentAngle < targetAngle) {
      currentAngle++;
      antennaServo.write(currentAngle);
      isMoving = true;
    } 
    else if (currentAngle > targetAngle) {
      currentAngle--;
      antennaServo.write(currentAngle);
      isMoving = true;
    } 
    else {
      isMoving = false;
    }
  }
}

void setAngle(int angle) {
  // Giới hạn góc trong khoảng cho phép
  angle = constrain(angle, SG90_MIN_ANGLE, SG90_MAX_ANGLE);
  
  if (targetAngle != angle) {
    targetAngle = angle;
    
    // Cập nhật trạng thái deployed
    if (angle == SG90_MIN_ANGLE) {
      isDeployed = false;
    } 
    else if (angle == SG90_MAX_ANGLE) {
      isDeployed = true;
    }
    
    Serial.print("[SERVO] Di chuyển tới ");
    Serial.print(angle);
    Serial.println("°");
  }
}

void deployAntenna() {
  Serial.println("[ANTENNA] Mở antenna...");
  setAngle(SG90_CENTER);
  isDeployed = true;
}

void retractAntenna() {
  Serial.println("[ANTENNA] Đóng antenna...");
  setAngle(SG90_MIN_ANGLE);
  isDeployed = false;
}

void testServoSweep() {
  Serial.println("\n[TEST] Bắt đầu quét servo...");
  
  // Quét từ 0 tới 180
  Serial.print("Quét 0->180: ");
  for (int pos = 0; pos <= 180; pos += 10) {
    antennaServo.write(pos);
    currentAngle = pos;
    Serial.print(pos);
    Serial.print(" ");
    delay(100);
  }
  Serial.println("\n[TEST] Đạt 180°");
  
  delay(500);
  
  // Quét từ 180 về 0
  Serial.print("Quét 180->0: ");
  for (int pos = 180; pos >= 0; pos -= 10) {
    antennaServo.write(pos);
    currentAngle = pos;
    Serial.print(pos);
    Serial.print(" ");
    delay(100);
  }
  Serial.println("\n[TEST] Về 0° - Hoàn tất");
  
  currentAngle = SG90_MIN_ANGLE;
  isDeployed = false;
}

// ==================== SERIAL COMMAND HANDLING ====================
void handleSerialCommand() {
  // Đọc toàn bộ dòng lệnh
  String command = Serial.readStringUntil('\n');
  command.trim();
  command.toUpperCase();
  
  Serial.println("\n[CMD] Nhận: " + command);
  
  // Phân tích lệnh
  if (command == "DEPLOY") {
    deployAntenna();
  }
  else if (command == "RETRACT") {
    retractAntenna();
  }
  else if (command.startsWith("SET:")) {
    // SET:45 - Đặt góc 45 độ
    String angleStr = command.substring(4);
    int angle = angleStr.toInt();
    setAngle(angle);
  }
  else if (command == "STATUS") {
    printDetailedStatus();
  }
  else if (command == "TEST") {
    testServoSweep();
  }
  else if (command.startsWith("SPEED:")) {
    // SPEED:10 - Đặt độ chậm (1-50, mặc định 20)
    String speedStr = command.substring(6);
    int speed = speedStr.toInt();
    speed = constrain(speed, 1, 50);
    
    Serial.print("[SERVO] Tốc độ đặt thành: ");
    Serial.print(speed);
    Serial.println(" ms/step");
  }
  else if (command == "HELP") {
    printHelp();
  }
  else {
    Serial.println("[ERROR] Lệnh không hợp lệ!");
    printHelp();
  }
}

void printHelp() {
  Serial.println("\nCác lệnh sẵn có:");
  Serial.println("  DEPLOY      - Mở antenna (90°)");
  Serial.println("  RETRACT     - Đóng antenna (0°)");
  Serial.println("  SET:45      - Đặt góc 45°");
  Serial.println("  STATUS      - Xem trạng thái");
  Serial.println("  TEST        - Quét servo test");
  Serial.println("  SPEED:20    - Đặt tốc độ (1-50 ms/step)");
  Serial.println("  HELP        - Hiển thị trợ giúp");
}

// ==================== STATUS REPORTING ====================
void printStatus() {
  // In trạng thái ngắn mỗi giây
  Serial.print("[STATUS] Góc: ");
  Serial.print(currentAngle);
  Serial.print("° → ");
  Serial.print(targetAngle);
  Serial.print("° | ");
  
  if (isMoving) {
    Serial.print("MOVING | ");
  } else {
    Serial.print("IDLE | ");
  }
  
  if (isDeployed) {
    Serial.println("DEPLOYED ◄");
  } else {
    Serial.println("RETRACTED ►");
  }
}

void printDetailedStatus() {
  Serial.println("\n═══════════════════════════════════");
  Serial.println("ANTENNA STATUS REPORT");
  Serial.println("═══════════════════════════════════");
  Serial.print("Current Angle:  ");
  Serial.print(currentAngle);
  Serial.println("°");
  Serial.print("Target Angle:   ");
  Serial.print(targetAngle);
  Serial.println("°");
  Serial.print("State:          ");
  Serial.println(isDeployed ? "DEPLOYED ◄" : "RETRACTED ►");
  Serial.print("Moving:         ");
  Serial.println(isMoving ? "YES" : "NO");
  Serial.print("Servo Pin:      ");
  Serial.println(SERVO_PIN);
  Serial.print("Serial Baud:    ");
  Serial.println(SERIAL_BAUD);
  Serial.println("═══════════════════════════════════\n");
}
