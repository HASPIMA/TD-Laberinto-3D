#pragma once
#include <Arduino.h>

// Wi-Fi y MQTT: se conecta a la red de wifi_creds.h y al broker (y reconecta
// si se cae), y cada SEND_PERIOD_MS publica la última lectura del stick en MQTT_TOPIC
// como {"x":0-4095,"y":0-4095,"sw":0|1}.

// Tarea de FreeRTOS. pvParameters: la cola (QueueHandle_t) con la lectura del stick.
void mqttTask(void* pvParameters);
