#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

const char* WIFI_SSID = "MQint-";
const char* WIFI_PASS = "qwertyui";
const char* SV_ID     = "25119040";

WebServer server(80);

float docNhiet() { return 27.0 + 3.0 * sin(millis() / 10000.0); }
float docAm()    { return 55.0 + 10.0 * sin(millis() / 15000.0); }

void handleSensor() {
  JsonDocument doc;
  doc["id"]     = SV_ID;              
  doc["temp"]   = docNhiet();
  doc["hum"]    = docAm();
  doc["rssi"]   = WiFi.RSSI();        
  doc["uptime"] = millis() / 1000;
  String out;
  serializeJson(doc, out);
  server.send(200, "application/json", out);
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();
  Serial.print("IP: "); Serial.println(WiFi.localIP());

  server.on("/api/sensor", HTTP_GET, handleSensor);
  server.begin();
}

void loop() {
  server.handleClient();
}
