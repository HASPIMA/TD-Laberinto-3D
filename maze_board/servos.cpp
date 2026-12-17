#include "servos.h"
#include "config.h"
#include "joystick.h"
#include "state.h"

float tiltLimit = LOOSE_SERVOS ? 85 : 12;  // sueltos: recorrido amplio, recortado por los topes de S1 y S2
float maxSpeed = LOOSE_SERVOS ? 300 : 60;
float acceleration = 100;  // arranca y frena de a poco en vez de saltar a la velocidad máxima
float servoCenter[2] = { 90, 90 };
float target[2] = { 0, 0 };

static float current[2] = { 0, 0 };
static float speed[2] = { 0, 0 };  // velocidad actual de cada servo (°/s)
static const int SERVO_PINS[2] = { PIN_S1, PIN_S2 };

static uint32_t duty(float angle) {
  float us = 500 + constrain(angle, 0, 180) * (2400 - 500) / 180.0;
  return (uint32_t)(us * ((1 << SERVO_RES) - 1) / 20000);
}

float limitFor(int servo) {
  return min(tiltLimit, servo == 0 ? S1_LIMIT : S2_LIMIT);
}

void servosBegin() {
  for (int i = 0; i < 2; i++) {
    ledcAttach(SERVO_PINS[i], SERVO_FREQ, SERVO_RES);
    ledcWrite(SERVO_PINS[i], duty(servoCenter[i]));
  }
}

void servosCenter() {
  target[0] = target[1] = 0;
}

// Avanza los dos servos hacia su destino; dt = segundos desde la última llamada.
static void servosUpdate(float dt) {
  for (int i = 0; i < 2; i++) {
    if (isnan(target[i])) target[i] = 0;
    if (isnan(current[i]) || isnan(speed[i]))
      current[i] = speed[i] = 0;
    target[i] = constrain(target[i], -limitFor(i), limitFor(i));
    float error = target[i] - current[i];
    float desiredSpeed = min(maxSpeed, sqrtf(2 * acceleration * fabsf(error)));  // la que permite frenar justo en el destino
    if (error < 0)
      desiredSpeed = -desiredSpeed;
    float dv = acceleration * dt;
    speed[i] += constrain(desiredSpeed - speed[i], -dv, dv);
    float step = speed[i] * dt;
    if ((error > 0 && step >= error) || (error < 0 && step <= error)) {  // llegaría o se pasaría: queda justo en el destino
      current[i] = target[i];
      speed[i] = 0;
    } else {
      current[i] += step;
    }
    ledcWrite(SERVO_PINS[i], duty(servoCenter[i] + current[i]));
  }
}

void servosTask(void* pvParameters) {
  TickType_t lastWake = xTaskGetTickCount();
  uint32_t lastMoveMs = millis();
  for (;;) {
    xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(SERVO_PERIOD_MS));
    uint32_t now = millis();
    StateGuard guard;
    if (joystickNoData()) servosCenter();  // sin control: al centro
    servosUpdate((now - lastMoveMs) / 1000.0f);
    lastMoveMs = now;
  }
}
