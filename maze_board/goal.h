#pragma once
#include <Arduino.h>

// Sensor de la meta: cuando la canica se queda GOAL_HOLD_MS frente a él, se gana la
// partida (LED encendido, servos al centro, {"estado":"meta"} por MQTT).
// El botón del stick o "r" por serial empiezan otra.

extern bool won;             // ya llegó a la meta
extern int goalActiveLevel;  // valor del sensor cuando detecta la canica ("im" lo invierte)

void goalBegin();

// Vuelve a leer el sensor desde cero (después de invertir goalActiveLevel).
void goalResetReading();

// true mientras el sensor detecta la canica (lectura cruda, sin esperar GOAL_HOLD_MS).
bool goalDetected();

// Nueva partida: apaga el LED y publica {"estado":"jugando"}. Llamar con StateGuard.
void newGame();

// Tarea de FreeRTOS: lee el sensor cada POLL_PERIOD_MS.
void goalTask(void* pvParameters);
