#include "network.h"
#include "config.h"
#include "joystick.h"
#include "servos.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <lwip/dns.h>
#include "wifi_creds.h"  // WIFI_SSID y WIFI_PASSWORD: lo genera update_wifi.sh desde .env (no se sube al repositorio)
                         // Se incluye solo aquí: define variables y no puede estar en dos .cpp.

static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static IPAddress brokerIp;  // última IP buena del broker (si el DNS falla al reconectar, se usa esta)
static uint32_t lastReconnectMs = 0;

static void onMessage(char* topic, byte* payload, unsigned int length) {
  if (LOCAL_JOYSTICK || TEST_SEQUENCE)
    return;  // pruebas locales: se ignora el broker
  JsonDocument doc;
  if (deserializeJson(doc, payload, length))
    return;  // mensaje malformado: ignorar
  if (doc["x"].isNull() || doc["y"].isNull())
    return;  // enteros o decimales: los dos sirven
  joystickReceive(doc["x"], doc["y"], doc["sw"] | 1);
  Serial.printf("[%5lu.%03lu] rx x=%d y=%d sw=%d -> S1 %+.1f S2 %+.1f\n",
                millis() / 1000,
                millis() % 1000,
                lastX,
                lastY,
                lastSw,
                target[0],
                target[1]);
}

static void connectMqtt() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  if (millis() - lastReconnectMs < 1000)
    return;  // reintento cada 1 s
  lastReconnectMs = millis();
  {
    ip_addr_t dns;
    IP_ADDR4(&dns, 8, 8, 8, 8);
    dns_setserver(0, &dns);
    IP_ADDR4(&dns, 1, 1, 1, 1);
    dns_setserver(1, &dns);
  }  // DNS de Google/Cloudflare (el del extensor fallaba)
  IPAddress ip;
  if (WiFi.hostByName(MQTT_BROKER, ip) && ip != IPAddress(0, 0, 0, 0)) brokerIp = ip;
  if (brokerIp != IPAddress(0, 0, 0, 0)) mqtt.setServer(brokerIp, MQTT_PORT);
  String clientId = "Laberinto-G7-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
  Serial.printf("MQTT: conectando a %s... ", MQTT_BROKER);
  if (mqtt.connect(clientId.c_str())) {
    mqtt.subscribe(MQTT_TOPIC);  // stick del control (x, y crudos 0-4095)
    Serial.printf("conectado, escuchando %s\n", MQTT_TOPIC);
  } else {
    Serial.printf("falló (rc=%d)\n", mqtt.state());
  }
}

void networkBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_POWER_13dBm);  // probado en esta placa: 8,5 y 11 no conectan; 13 va bien (junto al router: 120/120 pings)
  WiFi.setSleep(false);               // sin ahorro de energía: menos latencia y menos cortes
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setKeepAlive(5);  // detecta rápido una conexión muerta
  mqtt.setSocketTimeout(2);
  mqtt.setCallback(onMessage);
  Serial.printf("Wi-Fi '%s'\n", WIFI_SSID);
}

void networkLoop() {
  static bool wifiWasConnected = false;
  bool wifiConnected = WiFi.status() == WL_CONNECTED;
  if (wifiConnected != wifiWasConnected) {
    Serial.println(wifiConnected ? "Wi-Fi conectado, IP " + WiFi.localIP().toString() : String("Wi-Fi desconectado"));
    wifiWasConnected = wifiConnected;
  }
  connectMqtt();
  mqtt.loop();
}

bool mqttConnected() {
  return mqtt.connected();
}

bool publish(const char* topic, const char* message) {
  return mqtt.publish(topic, message);
}

void publishStatus(const char* status) {
  if (mqtt.connected()) mqtt.publish(STATUS_TOPIC, (String("{\"estado\":\"") + status + "\"}").c_str());
}

const char* wifiStatusText() {
  switch (WiFi.status()) {
    case WL_CONNECTED: return "ok";
    case WL_NO_SSID_AVAIL: return "NO (no encuentra la red)";
    case WL_CONNECT_FAILED: return "NO (clave incorrecta?)";
    default: return "NO (conectando)";
  }
}
