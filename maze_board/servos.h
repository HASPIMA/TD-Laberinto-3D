#pragma once
#include <Arduino.h>

// Los dos servos del cardán: S1 inclina el marco, S2 el laberinto.
// Los ángulos son relativos al centro mecánico de cada servo (0 = nivelado).
// El movimiento es suave: la velocidad sube y baja con aceleración limitada
// (perfil trapezoidal) y frena a tiempo para llegar al destino sin rebote.

extern float tiltLimit;       // ° máximos de inclinación para los dos (el cardán choca más allá de 12)
extern float maxSpeed;        // °/s máximos
extern float acceleration;    // °/s²
extern float servoCenter[2];  // centro mecánico de S1, S2 en grados absolutos ("tx"/"ty" lo reajustan)
extern float target[2];       // hacia dónde va cada servo (° respecto a su centro)

// Configura el PWM y lleva los servos a su centro.
void servosBegin();

// Avanza los dos servos hacia su destino; dt = segundos desde la última llamada.
void servosUpdate(float dt);

// Pone el destino de los dos servos en el centro.
void servosCenter();

// ° máximos de un servo (0 = S1, 1 = S2): el menor entre "tiltLimit" y su tope.
float limitFor(int servo);
