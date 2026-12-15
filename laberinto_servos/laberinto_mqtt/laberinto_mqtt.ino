/*
  Laberinto: recibe el joystick del control por MQTT y mueve los dos servos del cardán (ESP32-C3 SuperMini).
  Librerías: PubSubClient, ArduinoJson

  El control (recibir_joystick.ino) publica cada 200 ms en
    broker.emqx.io:1883   tema "esp32s3/joystick_01/data"   {"x":0-4095,"y":0-4095,"sw":0|1}

    joystick Y (adelante/atrás)  -> S1 (GPIO0) inclina el MARCO     -> la canica rueda adelante/atrás
    joystick X (izq./der.)       -> S2 (GPIO1) inclina el LABERINTO -> la canica rueda a los lados
    botón (sw = 0)               -> centra el laberinto mientras esté apretado
    sin datos por más de 1,5 s   -> vuelve solo al centro (si el control se apaga o se cae el Wi-Fi)

  Conexiones (protoboard; en la PCB: servos GPIO5/GPIO6, sensor GPIO10):
    servo S1 (marco)     -> GPIO0
    servo S2 (laberinto) -> GPIO1
    sensor de meta (S)   -> GPIO21 (0 = detecta)
    LED interno          -> GPIO8 (se enciende con LOW)

  Archivos:
    config.h     pines, tema MQTT, límites e interruptores de prueba
    servos       movimiento suave de S1 y S2 con sus topes
    joystick     lectura del stick -> inclinación de cada servo
    goal         sensor de la meta y partidas
    network      Wi-Fi y MQTT (la clave va en wifi_creds.h, lo genera update_wifi.sh desde .env)
    console      comandos por el monitor serial (115200), lista en console.h
    test_modes   modos de prueba: LOCAL_JOYSTICK, TEST_SEQUENCE, PUBLISH_STICK
*/

#include <Arduino.h>
#include "config.h"
#include "servos.h"
#include "joystick.h"
#include "goal.h"
#include "network.h"
#include "console.h"
#include "test_modes.h"

static uint32_t lastMoveMs = 0, lastReportMs = 0;

void setup() {
  Serial.begin(115200);
  delay(500);
  servosBegin();
  testModesBegin();
  goalBegin();
  networkBegin();
  Serial.println("LISTO laberinto_mqtt");
  lastMoveMs = millis();
}

void loop() {
  if (USE_GOAL) goalUpdate();
  networkLoop();
  consoleLoop();
  testModesLoop();

  uint32_t now = millis();
  if (joystickNoData()) servosCenter();  // sin control: al centro
  if (now - lastMoveMs >= SERVO_PERIOD_MS) {
    servosUpdate((now - lastMoveMs) / 1000.0);
    lastMoveMs = now;
  }
  if (now - lastReportMs >= REPORT_PERIOD_MS) {
    lastReportMs = now;
    if (dataCount) Serial.printf("[%lu datos] ", dataCount);
    printStatus();
  }
}
