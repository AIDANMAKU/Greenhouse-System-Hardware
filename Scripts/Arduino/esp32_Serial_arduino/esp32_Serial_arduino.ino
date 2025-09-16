#include <SoftwareSerial.h>

#define RX_PIN 10 // Arduino receives ESP32 TX2
#define TX_PIN 11 // Arduino sends to ESP32 RX2

SoftwareSerial espSerial(RX_PIN, TX_PIN);

void setup() {
  Serial.begin(115200);       // Serial Monitor
  espSerial.begin(9600);      // UART to ESP32
  Serial.println("Arduino ready. Type a message to send to ESP32:");
}

void loop() {
  // Receive from ESP32
  if (espSerial.available()) {
    String msg = espSerial.readStringUntil('\n');
    Serial.println("From ESP32: " + msg);
  }

  // Send messages from Serial Monitor
  if (Serial.available()) {
    String msg = Serial.readStringUntil('\n');
    espSerial.println(msg);
    Serial.println("Sent to ESP32: " + msg);
  }
}