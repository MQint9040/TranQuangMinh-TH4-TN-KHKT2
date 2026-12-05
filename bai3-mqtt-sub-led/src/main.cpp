#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char* WIFI_SSID = "MQint-";
const char* WIFI_PASS = "qwertyui";
const char* BROKER    = "broker.hivemq.com";
const int   PORT      = 1883;
const char* SV_ID     = "25119040";
const int   LED_PIN   = 14;

WiFiClient wifi;
PubSubClient mqtt(wifi);
String TOPIC_TELE, TOPIC_CMD, CLIENT_ID;
unsigned long lan = 0;

float docNhiet() { return 27.0 + 3.0 * sin(millis() / 10000.0); }
float docAm()    { return 55.0 + 10.0 * sin(millis() / 15000.0); }

void onMessage(char* topic, byte* payload, unsigned int len) {
  if (len == 0) return;
  if (payload[0] == '1') digitalWrite(LED_PIN, HIGH);
  else if (payload[0] == '0') digitalWrite(LED_PIN, LOW);
}

void noiBroker() {
  while (!mqtt.connected()) {
    if (mqtt.connect(CLIENT_ID.c_str())) mqtt.subscribe(TOPIC_CMD.c_str());
    else delay(2000);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }

  TOPIC_TELE = String("aet2022/") + SV_ID + "/telemetry";
  TOPIC_CMD  = String("aet2022/") + SV_ID + "/cmd/led";
  String mac = WiFi.macAddress(); mac.replace(":", "");
  CLIENT_ID = "esp32-" + mac;
  mqtt.setServer(BROKER, PORT);
  mqtt.setCallback(onMessage);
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
    doc["led"]    = digitalRead(LED_PIN);
    char b[128];
    serializeJson(doc, b);
    mqtt.publish(TOPIC_TELE.c_str(), b);
  }
}
