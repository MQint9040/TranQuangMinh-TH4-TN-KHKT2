#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* WIFI_SSID = "MQint-";
const char* WIFI_PASS = "qwertyui";
const char* BROKER    = "broker.hivemq.com";   
const int   PORT      = 1883;
const char* SV_ID     = "25119040";

WiFiClient wifi;
PubSubClient mqtt(wifi);
String TOPIC_TELE;
String CLIENT_ID;
unsigned long lan = 0;

float docNhiet() { return 27.0 + 3.0 * sin(millis() / 10000.0); }
float docAm()    { return 55.0 + 10.0 * sin(millis() / 15000.0); }

void noiBroker() {
  while (!mqtt.connected()) {
    Serial.print("MQTT connecting... ");
    if (mqtt.connect(CLIENT_ID.c_str())) Serial.println("ok");
    else { Serial.print("rc="); Serial.println(mqtt.state()); delay(2000); }
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();

  TOPIC_TELE = String("aet2022/") + SV_ID + "/telemetry";
  String mac = WiFi.macAddress(); mac.replace(":", "");
  CLIENT_ID = "esp32-" + mac;
  mqtt.setServer(BROKER, PORT);
  Serial.println(TOPIC_TELE);
}

void loop() {
  if (!mqtt.connected()) noiBroker();
  mqtt.loop();
  if (millis() - lan >= 2000) {
    lan = millis();
    JsonDocument doc;
    doc["temp"]   = docNhiet();
    doc["hum"]    = docAm();
    doc["uptime"] = millis() / 1000;
    doc["rssi"]   = WiFi.RSSI();        
    char b[128];
    serializeJson(doc, b);
    mqtt.publish(TOPIC_TELE.c_str(), b);
  }
}
