#pragma once
#include <Arduino.h>

// Modos de prueba, cada uno con su interruptor en config.h (todos en false para jugar):
//   LOCAL_JOYSTICK  stick conectado directo a esta ESP; se ignora el broker
//   TEST_SEQUENCE   recorre posiciones fijas cada 2 s; se ignoran stick y broker
//   PUBLISH_STICK   esta ESP publica su propio stick en el broker (prueba de ida y vuelta)

// Ajusta límites y velocidades de las pruebas activas y mide el centro del
// stick propio (no tocar la palanca al encender).
void testModesBegin();

// Tarea de FreeRTOS: ejecuta las pruebas activas. Crearla solo si ANY_TEST_MODE.
void testModesTask(void* pvParameters);
