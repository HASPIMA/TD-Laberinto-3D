#pragma once
#include <Arduino.h>

// ---------- MQTT ----------
constexpr const char* MQTT_BROKER = "broker.emqx.io";
constexpr int MQTT_PORT = 1883;
constexpr const char* MQTT_TOPIC = "esp32s3/joystick_01/data";  // lo escucha el laberinto
constexpr uint32_t SEND_PERIOD_MS = 200;                        // cada cuánto se publica el stick

// ---------- Stick ----------
constexpr int PIN_VRX = 2;
constexpr int PIN_VRY = 4;
constexpr int PIN_SW = 8;                // botón (a GND al presionar)
constexpr uint32_t READ_PERIOD_MS = 50;  // cada cuánto se lee el stick

// ---------- FreeRTOS ----------
constexpr uint32_t JOYSTICK_TASK_STACK = 4096;
constexpr UBaseType_t JOYSTICK_TASK_PRIORITY = 2;
constexpr uint32_t MQTT_TASK_STACK = 6144;
constexpr UBaseType_t MQTT_TASK_PRIORITY = 1;
