#pragma once
#include <Arduino.h>

// El stick del control: lecturas crudas del ADC (0-4095) que llegan por MQTT.
//   Y (adelante/atrás) -> S1 (marco)       X (izq./der.) -> S2 (laberinto)
// Con el stick a fondo cada servo llega justo a su tope (limitFor).

extern int joyCenter[2];          // centro del stick (x, y); "cal" lo reajusta
extern bool invertAxis[2];        // invertir el eje x / y ("ix", "iy")
extern int lastX, lastY, lastSw;  // última lectura (sw = 0: botón apretado)
extern uint32_t lastDataMs;       // millis() del último dato
extern uint32_t dataCount;        // datos recibidos desde que arrancó

// Todo lo de este módulo es estado compartido: usarlo con StateGuard (state.h).

// Guarda una lectura nueva y mueve los servos según ella.
void joystickReceive(int x, int y, int sw);

// Recalcula el destino de los servos con la última lectura
// (botón apretado: centrar y, si ya se ganó, nueva partida).
void joystickApply();

// true si no llegan datos hace más de NO_DATA_MS.
bool joystickNoData();
