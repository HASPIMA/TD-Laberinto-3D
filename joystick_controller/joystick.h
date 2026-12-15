#pragma once
#include <Arduino.h>

// Lectura del stick: cada READ_PERIOD_MS lee los dos ejes (ADC 0-4095) y el botón
// y deja la última lectura en una cola de un solo lugar (siempre la más nueva).

struct JoystickData {
  int x;
  int y;
  int sw;  // 0 = apretado
};

// Tarea de FreeRTOS. pvParameters: la cola (QueueHandle_t) de largo 1 donde escribir.
void joystickTask(void* pvParameters);
