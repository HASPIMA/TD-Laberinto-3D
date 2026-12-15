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
    network    tarea de Wi-Fi y MQTT que publica la lectura
               (la clave va en wifi_creds.h, lo genera update_wifi.sh desde .env)

  Tareas de FreeRTOS:
    joystick  - lee el stick cada 50 ms y deja la última lectura en la cola
    mqtt      - mantiene la conexión y publica la lectura de la cola cada 200 ms
*/

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "joystick.h"
#include "network.h"

QueueHandle_t joystickQueue = nullptr;  // un solo lugar: siempre la lectura más nueva

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  joystickQueue = xQueueCreate(1, sizeof(JoystickData));

  if (joystickQueue != NULL) {
    xTaskCreate(joystickTask, "JoystickTask", JOYSTICK_TASK_STACK, joystickQueue, JOYSTICK_TASK_PRIORITY, NULL);
    xTaskCreate(mqttTask, "MQTTTask", MQTT_TASK_STACK, joystickQueue, MQTT_TASK_PRIORITY, NULL);
  }
}

void loop() {
  vTaskDelay(portMAX_DELAY);
}
