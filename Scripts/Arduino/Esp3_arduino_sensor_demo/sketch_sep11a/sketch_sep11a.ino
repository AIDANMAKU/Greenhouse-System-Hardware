#include <ArduinoJson.h>
#include <SoftwareSerial.h>

// RX = Arduino receives from ESP32 TX
// TX = Arduino sends to ESP32 RX
#define RX_PIN 10
#define TX_PIN 11
SoftwareSerial espSerial(RX_PIN, TX_PIN); // RX, TX

#define PUMP_PIN 8           // Relay / pump
#define PUMP_INDICATOR 7     // LED for pump status

String inputBuffer = "";     // Buffer for incoming ESP32 commands
unsigned long lastSend = 0;  // Timer for sending sensor readings
const unsigned long sendInterval = 2000; // 2 seconds

void setup() {
  Serial.begin(9600);       // USB Serial for monitoring
  espSerial.begin(9600);    // Hardware TX/RX to ESP32
  pinMode(PUMP_PIN, OUTPUT);
  pinMode(PUMP_INDICATOR, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  digitalWrite(PUMP_INDICATOR, LOW);

  Serial.println("[Arduino] Setup complete");
}

void loop() {
  // --- Non-blocking read from ESP32 ---
  while (espSerial.available()) {
    char c = espSerial.read();
    if (c == '\n') {
      inputBuffer.trim();
      if (inputBuffer == "PUMP_ON") {
        digitalWrite(PUMP_PIN, HIGH);
        digitalWrite(PUMP_INDICATOR, HIGH);
        Serial.println("[Arduino] Pump ON command received");
      } else if (inputBuffer == "PUMP_OFF") {
        digitalWrite(PUMP_PIN, LOW);
        digitalWrite(PUMP_INDICATOR, LOW);
        Serial.println("[Arduino] Pump OFF command received");
      }
      inputBuffer = "";
    } else {
      inputBuffer += c;
    }
  }

  // --- Send sensor readings every 2 seconds ---
  unsigned long currentMillis = millis();
  if (currentMillis - lastSend >= sendInterval) {
    lastSend = currentMillis;

    // Create JSON sensor readings
    StaticJsonDocument<200> doc;
    doc["temperature"] = random(20, 30);
    doc["humidity"] = random(40, 70);
    doc["moisture"] = random(30, 80);
    doc["lightIntensity"] = random(700, 1000);
    doc["waterLevel"] = random(20, 90);

    String json;
    serializeJson(doc, json);

    // Send to ESP32 via TX
    espSerial.println(json);
    // Also show in Arduino Serial Monitor
    Serial.println("[Arduino→ESP32] " + json);
  }
}