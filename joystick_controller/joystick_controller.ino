/*
  Control del laberinto: lee el stick y publica su posición por MQTT (ESP32-S3).
  Librerías: PubSubClient

  Conexiones (el stick se alimenta a 3V3):
    VRx -> GPIO2    VRy -> GPIO4    SW -> GPIO8

  Publica cada 200 ms en broker.emqx.io:1883, tema "esp32s3/joystick_01/data":
    {"x":0-4095,"y":0-4095,"sw":0|1}

  Archivos:
    config.h   pines, broker, tema, tiempos y tareas
    joystick   tarea que lee el stick
    joystick_network  tarea de Wi-Fi y MQTT que publica la lectura
                      (la clave va en wifi_creds.h, lo genera update_wifi.sh desde .env)

  Tareas de FreeRTOS:
    joystick  - lee el stick cada 50 ms y deja la última lectura en la cola
    mqtt      - mantiene la conexión y publica la lectura de la cola cada 200 ms
*/

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "joystick.h"
#include "joystick_network.h"

QueueHandle_t joystickQueue = nullptr;  // un solo lugar: siempre la lectura más nueva

static void halt(const char* message) {
  Serial.println(message);
  for (;;) delay(1000);
}

static void startTask(TaskFunction_t task, const char* name, uint32_t stack, UBaseType_t priority) {
  if (xTaskCreate(task, name, stack, joystickQueue, priority, nullptr) != pdPASS) {
    Serial.printf("No se pudo crear la tarea '%s'\n", name);
    halt("Detenido.");
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  joystickQueue = xQueueCreate(1, sizeof(JoystickData));
  if (!joystickQueue) halt("No se pudo crear la cola del stick. Detenido.");

  startTask(joystickTask, "JoystickTask", JOYSTICK_TASK_STACK, JOYSTICK_TASK_PRIORITY);
  startTask(mqttTask, "MQTTTask", MQTT_TASK_STACK, MQTT_TASK_PRIORITY);
}

void loop() {
  // Todo el trabajo está en las tareas de FreeRTOS: se elimina la tarea del loop de Arduino.
  vTaskDelete(NULL);
}
