/*
 * =====================================================
 * CUBESAT GCS RECEIVER - ESP32 FIRMWARE (FIXED)
 * =====================================================
 *
 * FIX cho vấn đề mất kết nối WebSocket:
 * ✅ Tắt WiFi sleep mode
 * ✅ Bật WebSocket heartbeat (ping/pong)
 * ✅ Tăng buffer size
 * ✅ Watchdog feed
 * ✅ Memory leak check
 *
 * Chức năng:
 * - Nhận telemetry từ STM32 qua NRF24L01 (RF 2.4GHz)
 * - Chuyển tiếp telemetry lên GCS qua WebSocket
 * - Nhận lệnh servo từ GCS qua WebSocket
 * - Forward lệnh servo tới STM32 qua UART (Serial2)
 *
 * Hardware:
 * - ESP32 DevKit V1
 * - NRF24L01 Module
 * - STM32 kết nối UART: TX2 (GPIO17) → STM32 RX, RX2 (GPIO16) → STM32 TX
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
  Serial.println("CubeSat GCS Receiver (FIXED)");
  Serial.println("ESP32 + NRF24L01 + STM32 UART");
  Serial.println("=====================\n");

  initNRF24();
  connectWiFi();

  // ✅ FIX 1: Tắt WiFi sleep mode
  WiFi.setSleep(false);
  Serial.println("[WIFI] Sleep mode: DISABLED");

  webSocket.begin();
  webSocket.onEvent(webSocketEvent);

  // ✅ FIX 2: Bật heartbeat (ping/pong) mỗi 15 giây
  // Params: ping interval (ms), pong timeout (ms), disconnect after N missed pongs
  webSocket.enableHeartbeat(15000, 3000, 2);
  Serial.println("[WS] Heartbeat: ENABLED (15s interval)");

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

  // ✅ FIX 3: Yield để tránh watchdog reset
  yield();

  // Watchdog status + memory check
  static unsigned long lastStatusPrint = 0;
  if (millis() - lastStatusPrint >= 5000) {
    lastStatusPrint = millis();
    
    // ✅ FIX 4: Kiểm tra free heap để phát hiện memory leak
    uint32_t freeHeap = ESP.getFreeHeap();
    
    Serial.printf("[STATUS] Packets: %lu | Last: %lus ago | Clients: %d | Free Heap: %u bytes\n",
                  packetsReceived,
                  (millis() - lastPacketTime) / 1000,
                  clientConnected ? 1 : 0,
                  freeHeap);
    
    // Cảnh báo nếu heap thấp
    if (freeHeap < 50000) {
      Serial.println("[WARNING] Low memory! Possible memory leak.");
    }
  }

  // ✅ FIX 5: Delay nhỏ để tránh CPU 100%
  delay(1);
}

// ========== WEBSOCKET EVENT ==========
void webSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[WS] Client #%u connected from %s\n", num,
                    webSocket.remoteIP(num).toString().c_str());
      clientConnected = true;
      webSocket.sendTXT(num, "{\"type\":\"SYSTEM\",\"message\":\"Connected to CubeSat GCS Receiver (FIXED)\"}");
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
        String angleStr = cmd.substring(10);
        int angle = angleStr.toInt();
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

    case WStype_PING:
      Serial.println("[WS] Ping received");
      break;

    case WStype_PONG:
      Serial.println("[WS] Pong received");
      break;

    default:
      break;
  }
}

// ========== NRF24L01 INIT ==========
void initNRF24() {
  Serial.print("[NRF24] Initializing... ");

  if (!radio.begin()) {
    Serial.println("FAILED! Check wiring.");
    while (1) {
      delay(1000);
      yield(); // ✅ Yield trong vòng lặp chờ
    }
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
    yield(); // ✅ Yield trong vòng lặp chờ
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WIFI] Connected! IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("[WIFI] WebSocket: ws://%s:81\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("[WIFI] Failed! Check SSID/password.");
  }
}
