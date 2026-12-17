#pragma once
#include <Arduino.h>

// ---------- MQTT ----------
constexpr const char* MQTT_BROKER = "broker.emqx.io";  // EMQX: 10/10 conexiones; hivemq.com fallaba 4 de 10 (2026-12-06)
constexpr int MQTT_PORT = 1883;
constexpr const char* MQTT_TOPIC = "esp32s3/joystick_01/data";          // stick del control (ADC 0-4095): se escucha
constexpr const char* STATUS_TOPIC = "tecdigital/g7/laberinto/estado";  // aviso para el control
constexpr uint32_t NO_DATA_MS = 1500;                                   // sin datos del stick por más de esto: al centro

// ---------- Servos ----------
constexpr int PIN_S1 = 0;  // servo S1 (marco); en la PCB será GPIO5
constexpr int PIN_S2 = 1;  // servo S2 (laberinto); en la PCB será GPIO6
constexpr int SERVO_FREQ = 50, SERVO_RES = 14;
constexpr float S1_LIMIT = 20;       // S1 (marco) nunca pasa de ±24° respecto a su centro, sea cual sea "tiltLimit"
constexpr float S2_LIMIT = 20;       // S2 (laberinto) nunca pasa de ±30° respecto a su centro
constexpr bool LOOSE_SERVOS = true;  // servos sin atornillar: recorrido ±85° (poner false al montarlos en el cardán: ±12°)

// ---------- Stick del control ----------
constexpr int DEAD_ZONE = 150;  // cuentas del ADC alrededor del centro que no mueven nada
// El botón del stick marca presionado siempre (cable a revisar): mientras tanto se ignora, si no centraría todo el tiempo.
constexpr bool IGNORE_STICK_BUTTON = true;

// ---------- Meta ----------
constexpr bool USE_GOAL = true;         // sensor de meta activo: al detectar la canica publica {"estado":"meta"}
constexpr int PIN_GOAL = 21;            // sensor de la meta (S del módulo); en la PCB será GPIO10
constexpr int PIN_LED = 8;              // LED azul de la SuperMini: se enciende con LOW
constexpr uint32_t GOAL_HOLD_MS = 150;  // la canica tiene que quedarse esto frente al sensor (evita falsos disparos)

// ---------- Tira de LEDs (leds.cpp) ----------
constexpr int PIN_LEDS = 2;                      // DIN de la tira NeoPixel (igual en protoboard y PCB)
constexpr uint16_t LEDS_COUNT = 48;              // cantidad de LEDs de la tira
constexpr uint8_t LEDS_BRIGHTNESS = 30;          // 0..255, bajo si se alimenta por USB
constexpr uint32_t LEDS_IDLE_CYCLE_MS = 12000;   // reposo: una vuelta completa de color
constexpr uint32_t LEDS_RAINBOW_MS = 1500;       // arcoíris: sigue esto después de que el sensor deja de detectar
constexpr uint32_t LEDS_RAINBOW_CYCLE_MS = 500;  // arcoíris: una vuelta sobre la tira
constexpr uint32_t LEDS_UPDATE_MS = 20;

// ---------- Tiempos ----------
constexpr uint32_t SERVO_PERIOD_MS = 20;     // cada cuánto se mueven los servos
constexpr uint32_t REPORT_PERIOD_MS = 2000;  // cada cuánto se imprime el estado
constexpr uint32_t POLL_PERIOD_MS = 10;      // pausa de las tareas que revisan algo (red, meta, serial)

// ---------- FreeRTOS ----------
// La ESP32-C3 tiene un solo núcleo: las tareas no se fijan a ninguno.
// Los servos tienen la prioridad más alta para moverse parejo aunque la red se trabe.
constexpr uint32_t SERVOS_TASK_STACK = 4096;
constexpr UBaseType_t SERVOS_TASK_PRIORITY = 3;
constexpr uint32_t GOAL_TASK_STACK = 4096;
constexpr UBaseType_t GOAL_TASK_PRIORITY = 2;
constexpr uint32_t NETWORK_TASK_STACK = 8192;  // Wi-Fi, DNS y JSON
constexpr UBaseType_t NETWORK_TASK_PRIORITY = 1;
constexpr UBaseType_t NETWORK_QUEUE_LEN = 8;  // mensajes por publicar
constexpr uint32_t CONSOLE_TASK_STACK = 4096;
constexpr UBaseType_t CONSOLE_TASK_PRIORITY = 1;
constexpr uint32_t LEDS_TASK_STACK = 3072;
constexpr UBaseType_t LEDS_TASK_PRIORITY = 1;
constexpr uint32_t REPORT_TASK_STACK = 4096;
constexpr UBaseType_t REPORT_TASK_PRIORITY = 1;
