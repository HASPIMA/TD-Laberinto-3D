#pragma once
#include <Arduino.h>

// Estado compartido entre tareas: destino y ajustes de los servos (servos.h),
// última lectura del stick (joystick.h) y partida (goal.h). Cualquier tarea que
// lo lea o lo cambie toma el candado mientras tanto:
//
//   { StateGuard guard;  target[0] = 0; ... }   // se suelta al salir del bloque
//
// El candado es recursivo (una función con el candado puede llamar a otra que
// también lo toma). Mantenerlo poco tiempo y nunca durante operaciones de red.

// Crea el candado. Llamar en setup() antes de crear las tareas. false si falló.
bool stateBegin();

class StateGuard {
public:
  StateGuard();
  ~StateGuard();
  StateGuard(const StateGuard&) = delete;
  StateGuard& operator=(const StateGuard&) = delete;
};
