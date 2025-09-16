#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoOTA.h>

const char* ap_ssid = "GreenhouseESP32";
const char* ap_password = "12345678";

#define RXD2 16
#define TXD2 17

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    // Forward WebSocket → Arduino
    for (size_t i = 0; i < len; i++) {
      Serial2.write(data[i]);
    }
  }
}

void setup() {
  Serial.begin(115200);  
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);  // Arduino link

  // Start SoftAP
  WiFi.softAP(ap_ssid, ap_password);
  Serial.print("AP started. Connect to: ");
  Serial.println(WiFi.softAPIP());

  // OTA setup
  ArduinoOTA.setHostname("ESP32-OTA");   // Optional name
  ArduinoOTA.setPassword("otapass");     // Optional password
  ArduinoOTA.begin();

  // WebSocket setup
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.begin();
}

void loop() {
  // OTA must be handled in loop
  ArduinoOTA.handle();

  // Forward Arduino → WebSocket clients
  while (Serial2.available()) {
    char c = Serial2.read();
    ws.textAll(String(c));
  }
}