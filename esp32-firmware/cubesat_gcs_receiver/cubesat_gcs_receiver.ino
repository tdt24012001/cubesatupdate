/*
 * =====================================================
 * CUBESAT GCS RECEIVER - ESP32 FIRMWARE
 * =====================================================
 *
 * Chức năng:
 * - Nhận telemetry từ STM32 qua NRF24L01 (RF 2.4GHz)
 * - Chuyển tiếp telemetry lên GCS qua WebSocket
 * - Nhận lệnh servo từ GCS qua WebSocket
 * - Forward lệnh servo tới STM32 qua UART (Serial2)
 *
 * Luồng lệnh servo:
 *   GCS (browser) → WebSocket → ESP32 → UART Serial2 → STM32 → PWM → SG90
 *
 * Format lệnh từ GCS: CMD:SERVO:<angle>   (angle: 0-180)
 * Format gửi tới STM32 qua UART: CMD:SERVO:<angle>\n
 *
 * Hardware:
 * - ESP32 DevKit V1
 * - NRF24L01 Module
 * - STM32 kết nối UART:
 *     ESP32 TX2 (GPIO17) → STM32 RX
 *     ESP32 RX2 (GPIO16) → STM32 TX  (optional)
 *     GND chung
 *
 * Kết nối NRF24L01:
 * ESP32    NRF24L01
 * ------   --------
 * GPIO5  - CSN
 * GPIO18 - SCK
 * GPIO19 - MISO
 * GPIO23 - MOSI
 * GPIO4  - CE
 * 3.3V   - VCC
 * GND    - GND
 */

#include <WiFi.h>
#include <WebSocketsServer.h>
#include <SPI.h>
#include <RF24.h>

// ========== WIFI CONFIGURATION ==========
const char* WIFI_SSID     = "Trần Đình Trường ip13";
const char* WIFI_PASSWORD = "12345678";

// ========== NRF24L01 PINS ==========
#define CE_PIN  4
#define CSN_PIN 5

// ========== UART TO STM32 ==========
// Serial2: TX=GPIO17, RX=GPIO16
#define STM32_BAUD 115200

// ========== NRF24L01 SETUP ==========
RF24 radio(CE_PIN, CSN_PIN);
const byte address[6] = "00001";

// ========== WEBSOCKET ==========
WebSocketsServer webSocket = WebSocketsServer(81);
bool clientConnected = false;

// ========== TELEMETRY BUFFER ==========
char telemetryBuffer[256];
unsigned long lastPacketTime = 0;
unsigned long packetsReceived = 0;

// ========== SETUP ==========
void setup() {
  Serial.begin(115200);
  delay(1000);

  // UART tới STM32
  Serial2.begin(STM32_BAUD);

  Serial.println("\n\n=====================");
  Serial.println("CubeSat GCS Receiver");
  Serial.println("ESP32 + NRF24L01 + STM32 UART");
  Serial.println("=====================\n");

  initNRF24();
  connectWiFi();

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  Serial.println("\n[SYSTEM] Ready!");
  Serial.println("=====================\n");
}

// ========== MAIN LOOP ==========
void loop() {
  webSocket.loop();

  // Nhận telemetry từ NRF24L01
  if (radio.available()) {
    radio.read(&telemetryBuffer, sizeof(telemetryBuffer));
    packetsReceived++;
    lastPacketTime = millis();

    Serial.printf("[RX #%lu] %s\n", packetsReceived, telemetryBuffer);

    if (clientConnected) {
      webSocket.broadcastTXT(telemetryBuffer);
    }
  }

  // Watchdog status
  static unsigned long lastStatusPrint = 0;
  if (millis() - lastStatusPrint >= 5000) {
    lastStatusPrint = millis();
    Serial.printf("[STATUS] Packets: %lu | Last: %lus ago | Clients: %d\n",
                  packetsReceived,
                  (millis() - lastPacketTime) / 1000,
                  clientConnected ? 1 : 0);
  }
}

// ========== WEBSOCKET EVENT ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client #%u connected from %s\n", num,
                    webSocket.remoteIP(num).toString().c_str());
      clientConnected = true;
      webSocket.sendTXT(num, "{\"type\":\"SYSTEM\",\"message\":\"Connected to CubeSat GCS Receiver\"}");
      break;

    case WStype_DISCONNECTED:
      Serial.printf("[WS] Client #%u disconnected\n", num);
      clientConnected = false;
      break;

    case WStype_TEXT: {
      String cmd = String((char*)payload);
      Serial.printf("[WS] Command received: %s\n", cmd.c_str());

      // Xử lý lệnh servo: CMD:SERVO:<angle>
      if (cmd.startsWith("CMD:SERVO:")) {
        String angleStr = cmd.substring(10); // lấy phần sau "CMD:SERVO:"
        int angle = angleStr.toInt();

        // Clamp 0-180
        angle = constrain(angle, 0, 180);

        // Gửi tới STM32 qua UART
        String uartCmd = "CMD:SERVO:" + String(angle) + "\n";
        Serial2.print(uartCmd);

        Serial.printf("[SERVO] Forwarded to STM32: angle=%d\n", angle);

        // Phản hồi lại GCS
        String ack = "{\"type\":\"SERVO_ACK\",\"angle\":" + String(angle) + "}";
        webSocket.sendTXT(num, ack);
      }
      break;
    }

    default:
      break;
  }
}

// ========== NRF24L01 INIT ==========
void initNRF24() {
  Serial.print("[NRF24] Initializing... ");

  if (!radio.begin()) {
    Serial.println("FAILED! Check wiring.");
    while (1) delay(1000);
  }

  radio.openReadingPipe(1, address);
  radio.setPALevel(RF24_PA_MAX);
  radio.setDataRate(RF24_250KBPS);
  radio.startListening();

  Serial.println("OK");
  Serial.println("[NRF24] Listening on pipe 00001 @ 250KBPS");
}

// ========== WIFI CONNECT ==========
void connectWiFi() {
  Serial.printf("[WIFI] Connecting to %s...\n", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("[WIFI] WebSocket: ws://%s:81\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WIFI] Failed! Check SSID/password.");
  }
}
