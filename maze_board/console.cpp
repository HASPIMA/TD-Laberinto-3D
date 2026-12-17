#include "console.h"
#include "config.h"
#include "servos.h"
#include "joystick.h"
#include "goal.h"
#include "maze_network.h"
#include "state.h"
#include <WiFi.h>

// Número corto (hasta 6 caracteres) con signo y punto decimal opcionales.
static bool parseNumber(const String& s, float& value) {
  if (s.length() == 0 || s.length() > 6) return false;
  int start = (s[0] == '-' || s[0] == '+') ? 1 : 0;
  if (start == (int)s.length()) return false;
  for (int k = start; k < (int)s.length(); k++)
    if (!isDigit(s[k]) && s[k] != '.') return false;
  value = s.toFloat();
  return true;
}

void printStatus() {
  Serial.printf("META %d%s | WiFi %s (%d dBm) | MQTT %s | joy x=%d y=%d sw=%d (%s) | S1 %+.1f° S2 %+.1f° | lim ±%.0f° vel %.0f°/s acel %.0f°/s² | centro joy %d,%d inv %d%d\n",
                digitalRead(PIN_GOAL), won ? " GANO" : "",
                wifiStatusText(), WiFi.RSSI(), mqttConnected() ? "ok" : "NO",
                lastX, lastY, lastSw, joystickNoData() ? "SIN DATOS" : "llegando",
                target[0], target[1], tiltLimit, maxSpeed, acceleration, joyCenter[0], joyCenter[1], invertAxis[0], invertAxis[1]);
}

// Ejecuta un comando (ya en minúsculas y sin espacios a los lados). Llamar con StateGuard.
static void runCommand(const String& cmd) {
  float value;
  if (cmd == "p") {
  } else if (cmd == "im") {
    goalActiveLevel = !goalActiveLevel;
    goalResetReading();
  } else if (cmd == "r") {
    newGame();
  } else if (cmd == "cal") {
    joyCenter[0] = lastX;
    joyCenter[1] = lastY;
    Serial.printf("Centro del joystick: x=%d y=%d\n", lastX, lastY);
  } else if (cmd == "ix" || cmd == "iy") {
    int axis = cmd[1] == 'x' ? 0 : 1;
    invertAxis[axis] = !invertAxis[axis];
  } else if (cmd[0] == 't' && cmd.length() > 2 && (cmd[1] == 'x' || cmd[1] == 'y') && parseNumber(cmd.substring(2), value)) {
    servoCenter[cmd[1] == 'x' ? 0 : 1] = constrain(90 + value, 60, 120);
  } else if (cmd[0] == 'l' && parseNumber(cmd.substring(1), value)) {
    tiltLimit = constrain(value, 1, 12);
  } else if (cmd[0] == 'v' && parseNumber(cmd.substring(1), value)) {
    maxSpeed = constrain(value, 5, 300);
  } else if (cmd[0] == 'a' && parseNumber(cmd.substring(1), value)) {
    acceleration = constrain(value, 20, 2000);
  } else {
    Serial.printf("IGNORADO: '%s'\n", cmd.c_str());
    return;
  }
  joystickApply();
  printStatus();
}

void consoleTask(void* pvParameters) {
  for (;;) {
    if (Serial.available()) {
      String cmd = Serial.readStringUntil('\n');
      cmd.trim();
      cmd.toLowerCase();
      if (cmd.length() > 0) {
        StateGuard guard;
        runCommand(cmd);
      }
    }
    vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
  }
}

void reportTask(void* pvParameters) {
  TickType_t lastWake = xTaskGetTickCount();
  for (;;) {
    xTaskDelayUntil(&lastWake, pdMS_TO_TICKS(REPORT_PERIOD_MS));
    StateGuard guard;
    if (dataCount) Serial.printf("[%lu datos] ", dataCount);
    printStatus();
  }
}
