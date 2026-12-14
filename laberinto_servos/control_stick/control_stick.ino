// Control del laberinto: ESP32-S3 con un stick (joystick KY-023) que publica su posición en el broker.
// Mismo tema y formato que el control de la compañera, así la ESP de los servos lo entiende igual:
//
//   broker.emqx.io:1883   tema "esp32c3/joystick_01/data"   {"x":0-4095,"y":0-4095,"sw":0|1}   10 veces por segundo
//
// Conexiones (stick alimentado a 3V3, NO a 5 V):  X -> GPIO2,  Y -> GPIO4,  botón (SW) -> GPIO8
// En la S3, GPIO2 y GPIO4 son entradas analógicas (ADC1) y GPIO8 es un pin normal.
// La clave del Wi-Fi la pone subir.sh (desde ../laberinto_mqtt/.env); no va en el código.

#include <WiFi.h>
#include <PubSubClient.h>
#include <lwip/dns.h>
#include "wifi_clave.h"

const char* BROKER = "broker.emqx.io";
const int   PUERTO = 1883;
const char* TEMA   = "esp32c3/joystick_01/data";
const int   PIN_X = 2, PIN_Y = 4, PIN_SW = 8;
const uint32_t CADA_MS = 100;            // 10 mensajes por segundo

WiFiClient red;
PubSubClient mqtt(red);
IPAddress ipBroker;
uint32_t n = 0, fallidos = 0, tPub = 0, tIntento = 0;

void usarDnsPublico() { ip_addr_t d; IP_ADDR4(&d, 8, 8, 8, 8); dns_setserver(0, &d); IP_ADDR4(&d, 1, 1, 1, 1); dns_setserver(1, &d); }

int leer(int pin) { int s = 0; for (int k = 0; k < 4; k++) s += analogRead(pin); return s / 4; }

void setup() {
  Serial.begin(115200);
  delay(500);
  pinMode(PIN_SW, INPUT_PULLUP);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  mqtt.setServer(BROKER, PUERTO);
  mqtt.setKeepAlive(5);
  mqtt.setSocketTimeout(2);
  Serial.printf("CONTROL  red '%s'  ->  %s\n", WIFI_SSID, TEMA);
}

void loop() {
  static wl_status_t antes = WL_IDLE_STATUS;
  wl_status_t ahora = WiFi.status();
  if (ahora != antes) {
    if (ahora == WL_CONNECTED) Serial.printf("WIFI     conectado (%d dBm)\n", WiFi.RSSI());
    else if (ahora == WL_NO_SSID_AVAIL) Serial.println("WIFI     no encuentra la red");
    else if (ahora == WL_CONNECT_FAILED) Serial.println("WIFI     falló (¿clave?)");
    else if (antes == WL_CONNECTED) Serial.println("WIFI     desconectado");
    antes = ahora;
  }
  static uint32_t tAviso = 0;
  if (ahora != WL_CONNECTED) {
    if (millis() - tAviso > 2000) { tAviso = millis(); Serial.println("WIFI     conectando..."); }
    return;
  }

  if (!mqtt.connected() && millis() - tIntento > 1000) {
    tIntento = millis();
    usarDnsPublico();                    // el DNS de algunos repetidores no le resuelve a la ESP
    IPAddress ip;
    if (WiFi.hostByName(BROKER, ip) && ip != IPAddress(0, 0, 0, 0)) ipBroker = ip;
    if (ipBroker != IPAddress(0, 0, 0, 0)) mqtt.setServer(ipBroker, PUERTO);
    String id = "control-g7-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
    if (mqtt.connect(id.c_str())) Serial.println("MQTT     conectado al broker");
    else Serial.printf("MQTT     falló (rc=%d)\n", mqtt.state());
  }
  mqtt.loop();

  if (mqtt.connected() && millis() - tPub >= CADA_MS) {
    tPub = millis();
    int x = leer(PIN_X), y = leer(PIN_Y), sw = digitalRead(PIN_SW);
    char msg[48];
    snprintf(msg, sizeof msg, "{\"x\":%d,\"y\":%d,\"sw\":%d}", x, y, sw);
    bool ok = mqtt.publish(TEMA, msg);
    if (ok) n++; else fallidos++;
    // una línea corta por mensaje (se lee bien en media pantalla)
    Serial.printf("#%-5lu X %4d  Y %4d  %s  %s\n", n, x, y, sw ? "  -  " : "BOTON", ok ? "ok" : "FALLO");
  }
}
