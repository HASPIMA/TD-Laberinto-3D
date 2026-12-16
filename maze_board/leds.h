#pragma once
#include <Arduino.h>

// Tira de LEDs (NeoPixel): en reposo todos recorren el círculo de colores despacio;
// mientras el sensor de la meta detecta la canica (y LEDS_RAINBOW_MS después),
// un arcoíris completo gira rápido sobre la tira.

void ledsBegin();

// Tarea de FreeRTOS: actualiza la tira cada LEDS_UPDATE_MS.
void ledsTask(void* pvParameters);
