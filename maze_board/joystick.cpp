#include "joystick.h"
#include "config.h"
#include "servos.h"
#include "goal.h"

int joyCenter[2] = { 1882, 1938 };  // stick del control (ESP32-S3, a 3V3). El de la compañera a 5 V era 3260/3310
bool invertAxis[2] = { false, false };
int lastX = 2048, lastY = 2048, lastSw = 1;
uint32_t lastDataMs = 0, dataCount = 0;

// Lectura del ADC (0-4095) -> inclinación en grados, con zona muerta y centro calibrado.
static float toTilt(int raw, int axis, float limit) {
  int d = raw - joyCenter[axis];
  if (abs(d) < DEAD_ZONE) return 0;
  float range = d > 0 ? 4095 - joyCenter[axis] - DEAD_ZONE : joyCenter[axis] - DEAD_ZONE;
  float f = (d > 0 ? d - DEAD_ZONE : d + DEAD_ZONE) / max(range, 1.0f);
  f = constrain(f, -1.0f, 1.0f);
  return (invertAxis[axis] ? -f : f) * limit;
}

void joystickApply() {
  if (lastSw == 0) {  // botón: centrar y nueva partida
    servosCenter();
    if (won) newGame();
    return;
  }
  target[0] = toTilt(lastY, 1, limitFor(0));  // Y del joystick -> S1 (marco)
  target[1] = toTilt(lastX, 0, limitFor(1));  // X del joystick -> S2 (laberinto)
}

void joystickReceive(int x, int y, int sw) {
  lastX = x;
  lastY = y;
  lastSw = IGNORE_STICK_BUTTON ? 1 : sw;
  lastDataMs = millis();
  dataCount++;
  joystickApply();
}

bool joystickNoData() {
  return millis() - lastDataMs > NO_DATA_MS;
}
