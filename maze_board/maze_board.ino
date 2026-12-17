/*
  Laberinto: recibe el joystick del control por MQTT y mueve los dos servos del cardán (ESP32-C3 SuperMini).
  Librerías: PubSubClient, ArduinoJson, Adafruit NeoPixel

  El control (joystick_controller) publica cada 200 ms en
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
    tira NeoPixel (DIN)  -> GPIO7

  Archivos:
    config.h     pines, tema MQTT, límites, interruptores de prueba y tareas
    state        candado del estado compartido entre tareas
    servos       movimiento suave de S1 y S2 con sus topes
    joystick     lectura del stick -> inclinación de cada servo
    goal         sensor de la meta y partidas
    leds         tira NeoPixel: colores en reposo, arcoíris cuando cae la canica
    network      Wi-Fi y MQTT (la clave va en wifi_creds.h, lo genera update_wifi.sh desde .env)
    console      comandos por el monitor serial (115200), lista en console.h
    test_modes   modos de prueba: LOCAL_JOYSTICK, TEST_SEQUENCE, PUBLISH_STICK

  Tareas de FreeRTOS (un solo núcleo; prioridad entre paréntesis):
    servos      (3) cada 20 ms mueve los servos hacia su destino; al centro si no hay datos
    goal        (2) lee el sensor de la meta
    test_modes  (2) solo si hay una prueba activa
    network     (1) mantiene Wi-Fi y MQTT, recibe el stick y publica la cola de salida
    console     (1) lee los comandos del serial
    leds        (1) cada 20 ms actualiza la tira de LEDs
    report      (1) imprime el estado cada 2 s
    El estado compartido se protege con StateGuard (state.h); solo network usa el cliente MQTT.
*/

#include <Arduino.h>
#include "config.h"
#include "state.h"
#include "servos.h"
#include "goal.h"
#include "maze_network.h"
#include "console.h"
#include "test_modes.h"
#include "leds.h"

static void halt(const char* message) {
  Serial.println(message);
  for (;;) delay(1000);
}

static void startTask(TaskFunction_t task, const char* name, uint32_t stack, UBaseType_t priority) {
  if (xTaskCreate(task, name, stack, nullptr, priority, nullptr) != pdPASS) {
    Serial.printf("No se pudo crear la tarea '%s'\n", name);
    halt("Detenido.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  if (!stateBegin()) halt("No se pudo crear el candado del estado. Detenido.");
  servosBegin();
  testModesBegin();
  goalBegin();
  ledsBegin();
  if (!networkBegin()) halt("No se pudo crear la cola de MQTT. Detenido.");

  startTask(servosTask, "servos", SERVOS_TASK_STACK, SERVOS_TASK_PRIORITY);
  if (USE_GOAL) startTask(goalTask, "goal", GOAL_TASK_STACK, GOAL_TASK_PRIORITY);
  if (ANY_TEST_MODE) startTask(testModesTask, "test_modes", TEST_MODES_TASK_STACK, TEST_MODES_TASK_PRIORITY);
  startTask(networkTask, "network", NETWORK_TASK_STACK, NETWORK_TASK_PRIORITY);
  startTask(consoleTask, "console", CONSOLE_TASK_STACK, CONSOLE_TASK_PRIORITY);
  startTask(ledsTask, "leds", LEDS_TASK_STACK, LEDS_TASK_PRIORITY);
  startTask(reportTask, "report", REPORT_TASK_STACK, REPORT_TASK_PRIORITY);
  Serial.println("LISTO maze_board");
}

void loop() {
  // Todo el trabajo está en las tareas de FreeRTOS: se elimina la tarea del loop de Arduino.
  vTaskDelete(NULL);
}
