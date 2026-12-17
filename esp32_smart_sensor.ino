#include <WiFi.h>
#include <PubSubClient.h>
#include <LittleFS.h>
#include "secrets.h"

// ESP32 analog sensor demo: potentiometer output on GPIO34 (0-3.3V only).
const int SENSOR_PIN = 34, LED_PIN = 2;
const char* MQTT_HOST = "broker.emqx.io";
const uint16_t MQTT_PORT = 1883;
const char* TELEMETRY_TOPIC = "upstartinterns/YOUR_DEVICE_ID/telemetry";
const char* STATUS_TOPIC = "upstartinterns/YOUR_DEVICE_ID/status";
const char* QUEUE_FILE = "/offline_queue.txt";

const unsigned long SAMPLE_MS=5000, WIFI_RETRY_MS=10000, MQTT_RETRY_MS=5000, LED_MS=1000;
WiFiClient net;
PubSubClient mqtt(net);
unsigned long sampleAt=0, wifiAt=0, mqttAt=0, ledAt=0, seq=0;
bool fsReady=false, led=false;

void wifiTask() {
  if (WiFi.status()==WL_CONNECTED || millis()-wifiAt<WIFI_RETRY_MS) return;
  wifiAt=millis(); WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  Serial.println("Wi-Fi connection/reconnection started");
}
void mqttTask() {
  if (WiFi.status()!=WL_CONNECTED || mqtt.connected() || millis()-mqttAt<MQTT_RETRY_MS) return;
  mqttAt=millis();
  String id=String(DEVICE_ID)+"-"+String((uint32_t)ESP.getEfuseMac(),HEX);
  if (mqtt.connect(id.c_str(),MQTT_USER,MQTT_PASSWORD,STATUS_TOPIC,1,true,"offline")) {
    mqtt.publish(STATUS_TOPIC,"online",true); Serial.println("MQTT connected");
  } else Serial.printf("MQTT connect failed: %d\n",mqtt.state());
}
String makePayload() {
  int raw=analogRead(SENSOR_PIN);
  float volts=raw*3.3f/4095.0f;
  String p="{\"device\":\""+String(DEVICE_ID)+"\",\"sequence\":"+String(seq++);
  p+=",\"uptime_ms\":"+String(millis())+",\"raw\":"+String(raw);
  p+=",\"voltage\":"+String(volts,3)+",\"rssi\":"+String(WiFi.RSSI())+"}";
  return p;
}
bool queueRecord(const String& p) {
  if(!fsReady) return false;
  File f=LittleFS.open(QUEUE_FILE,FILE_APPEND);
  if(!f) return false;
  size_t n=f.println(p); f.close();
  if(n) Serial.println("Buffered: "+p);
  return n>0;
}
void flushQueue() {
  if(!mqtt.connected() || !fsReady || !LittleFS.exists(QUEUE_FILE)) return;
  File in=LittleFS.open(QUEUE_FILE,FILE_READ); if(!in) return;
  String first=in.readStringUntil('\n'), rest=in.readString(); in.close(); first.trim();
  if(!first.length()){LittleFS.remove(QUEUE_FILE);return;}
  // PubSubClient uses QoS 0 here: publish success is not broker acknowledgement.
  if(mqtt.publish(TELEMETRY_TOPIC,first.c_str())) {
    File out=LittleFS.open(QUEUE_FILE,FILE_WRITE); if(!out) return;
    if(rest.length()) out.print(rest); out.close();
    Serial.println("Published queued record: "+first);
  }
}
void setup() {
  Serial.begin(115200); pinMode(LED_PIN,OUTPUT); analogReadResolution(12);
  fsReady=LittleFS.begin(true); Serial.println(fsReady?"LittleFS ready":"LittleFS unavailable");
  mqtt.setServer(MQTT_HOST,MQTT_PORT); mqtt.setKeepAlive(30); mqtt.setBufferSize(512);
  wifiAt=millis()-WIFI_RETRY_MS; mqttAt=millis()-MQTT_RETRY_MS; sampleAt=millis();
}
void loop() {
  wifiTask(); mqttTask();
  if(mqtt.connected()){mqtt.loop();flushQueue();}
  unsigned long now=millis();
  if(now-sampleAt>=SAMPLE_MS){sampleAt=now;if(queueRecord(makePayload()))flushQueue();}
  if(now-ledAt>=LED_MS){ledAt=now;led=!led;digitalWrite(LED_PIN,led);}
}
