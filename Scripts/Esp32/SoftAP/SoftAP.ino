#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>

const char* ap_ssid = "GreenhouseESP32";
const char* ap_password = "12345678";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
AsyncEventSource events("/events");

// Serial pins
#define RXD2 16
#define TXD2 17

// WebSocket handler
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client,
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_DATA) {
    String msg;
    for (size_t i = 0; i < len; i++) msg += (char)data[i];

    StaticJsonDocument<100> doc;
    if (deserializeJson(doc, msg) == DeserializationError::Ok) {
      if (doc.containsKey("pump")) {
        bool pumpCmd = doc["pump"];
        Serial2.println(pumpCmd ? "PUMP_ON" : "PUMP_OFF");
        Serial.println("[ESP32→Arduino] " + String(pumpCmd ? "PUMP_ON" : "PUMP_OFF"));
      }
    }
  }
}

// --- Serial input buffer ---
String serialBuffer = "";

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);

  WiFi.softAP(ap_ssid, ap_password);
  Serial.println("[ESP32] SoftAP IP: " + WiFi.softAPIP().toString());

  ArduinoOTA.setHostname("GreenhouseESP32");
  ArduinoOTA.begin();
  Serial.println("[ESP32] OTA Ready");

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.addHandler(&events);

  server.on("/monitor", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(200, "text/html",
      "<html><body><h2>ESP32 Greenhouse Monitor</h2>"
      "<div id='log' style='font-family:monospace;white-space:pre;'></div>"
      "<script>"
      "var es=new EventSource('/events');"
      "es.onmessage=function(e){document.getElementById('log').innerHTML=e.data;};"
      "</script></body></html>");
  });

  server.begin();
}

void loop() {
  ArduinoOTA.handle();

  // --- Non-blocking Serial2 reading ---
  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') {
      serialBuffer.trim();
      if (serialBuffer.length() > 0) {
        // Log to Serial Monitor with tag
        Serial.println("[Arduino→ESP32] " + serialBuffer);

        // Forward to WebSocket
        ws.textAll(serialBuffer);
        events.send(serialBuffer.c_str(), "message", millis());
      }
      serialBuffer = "";
    } else {
      serialBuffer += c;
    }
  }
}