#pragma once
#include <Arduino.h>

// Comandos por el monitor serial (115200), una línea cada uno:
//   cal       tomar la posición actual del joystick como centro (con la palanca suelta)
//   ix  iy    invertir el eje X / Y del joystick (si la canica va al revés)
//   tx2 ty-3  ajustar el centro mecánico de S1 / S2 (grados respecto a 90)
//   l10       límite de inclinación (1-12°)
//   v60       velocidad máxima en °/s
//   a200      aceleración en °/s² (más baja = arranques y frenadas más suaves)
//   im        invertir la lectura del sensor de meta
//   r         nueva partida
//   p         estado

// Tarea de FreeRTOS: lee y ejecuta los comandos que llegan por serial.
void consoleTask(void* pvParameters);

// Tarea de FreeRTOS: imprime el estado cada REPORT_PERIOD_MS.
void reportTask(void* pvParameters);

// Imprime una línea con el estado (meta, Wi-Fi, MQTT, stick, servos y ajustes). Llamar con StateGuard.
void printStatus();
