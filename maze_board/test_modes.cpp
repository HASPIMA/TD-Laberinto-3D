#include "test_modes.h"
#include "config.h"
#include "servos.h"
#include "joystick.h"
#include "maze_network.h"
#include "state.h"

static int localJoyCenter[2] = { 2048, 2048 };  // se mide al encender
static uint32_t publishedCount = 0, failedCount = 0;

// Promedio de 32 lecturas del stick propio.
static void measureCenter(int& cx, int& cy) {
  long sx = 0, sy = 0;
  for (int k = 0; k < 32; k++) {
    sx += analogRead(JOY_X);
    sy += analogRead(JOY_Y);
    delay(2);
  }
  cx = sx / 32;
  cy = sy / 32;
}

void testModesBegin() {
  if (TEST_SEQUENCE) {
    tiltLimit = 85;
    maxSpeed = 120;
  }
  if (LOOSE_SERVOS) {
    tiltLimit = 85;
    maxSpeed = 300;
  }
  if (LOCAL_JOYSTICK) {  // servos sueltos: recorrido y velocidad al máximo
    tiltLimit = 85;
    maxSpeed = 300;
    measureCenter(localJoyCenter[0], localJoyCenter[1]);
    for (int axis = 0; axis < 2; axis++)
      if (localJoyCenter[axis] < 1000 || localJoyCenter[axis] > 3100) localJoyCenter[axis] = 2048;  // centro absurdo: usar el teórico
    Serial.printf("Joystick local en GPIO%d/%d, centro %d/%d\n", JOY_X, JOY_Y, localJoyCenter[0], localJoyCenter[1]);
  }
  if (PUBLISH_STICK) {  // centro del stick propio
    pinMode(JOY_SW, INPUT_PULLUP);
    int cx, cy;
    measureCenter(cx, cy);
    joyCenter[0] = (cx > 1000 && cx < 3100) ? cx : 2048;
    joyCenter[1] = (cy > 1000 && cy < 3100) ? cy : 2048;
    Serial.printf("Stick en GPIO%d/%d (botón GPIO%d), centro %d/%d -> publica en %s\n", JOY_X, JOY_Y, JOY_SW, joyCenter[0], joyCenter[1], MQTT_TOPIC);
  }
}

// ---------- LOCAL_JOYSTICK ----------
// ADC -> -1..1 con zona muerta del 8 %.
static float normalize(int raw, int center) {
  center = constrain(center, 1000, 3100);  // evita dividir por cero
  float f = raw >= center ? (float)(raw - center) / (4095 - center) : (float)(raw - center) / center;
  if (fabs(f) < 0.08) return 0;
  return constrain(f, -1.0f, 1.0f);
}

// Lee el stick local y lo escala al tope de cada servo.
static void readLocalJoystick() {
  int rx = 0, ry = 0;
  for (int k = 0; k < 4; k++) {
    rx += analogRead(JOY_X);
    ry += analogRead(JOY_Y);
  }
  lastX = rx / 4;
  lastY = ry / 4;
  float nx = normalize(lastX, localJoyCenter[0]);
  float ny = normalize(lastY, localJoyCenter[1]);
  target[0] = (invertAxis[1] ? -ny : ny) * limitFor(0);  // Y -> S1 (marco)
  target[1] = (invertAxis[0] ? -nx : nx) * limitFor(1);  // X -> S2 (laberinto)
  lastSw = 1;
  lastDataMs = millis();
  dataCount++;
  static uint32_t lastLogMs = 0;
  if (millis() - lastLogMs >= 250) {
    lastLogMs = millis();
    Serial.printf("JOY  x=%4d y=%4d  ->  %+.2f %+.2f  ->  S1 %+5.1f°  S2 %+5.1f°\n", lastX, lastY, nx, ny, target[0], target[1]);
  }
}

// ---------- TEST_SEQUENCE ----------
// Cada paso dura 2 s (S1, S2 en grados). Se repite sin fin.
static const float SEQUENCE_STEPS[][2] = { { 0, 0 }, { 85, 0 }, { -85, 0 }, { 0, 0 }, { 0, 85 }, { 0, -85 }, { 0, 0 }, { 45, 45 }, { -45, -45 }, { 45, -45 }, { -45, 45 }, { 0, 0 } };
static const char* SEQUENCE_NAMES[] = { "centro", "S1 al máximo +", "S1 al máximo -", "centro", "S2 al máximo +", "S2 al máximo -", "centro", "ambos +45", "ambos -45", "S1 +45 / S2 -45", "S1 -45 / S2 +45", "centro" };

static void runSequence() {
  static uint32_t lastStepMs = 0;
  static int i = -1;
  const int N = sizeof(SEQUENCE_STEPS) / sizeof(SEQUENCE_STEPS[0]);
  if (i < 0 || millis() - lastStepMs >= 2000) {
    lastStepMs = millis();
    i = (i + 1) % N;
    target[0] = SEQUENCE_STEPS[i][0];
    target[1] = SEQUENCE_STEPS[i][1];
    Serial.printf("SEC  paso %2d/%d: %-18s S1 %+5.1f°  S2 %+5.1f°\n", i + 1, N, SEQUENCE_NAMES[i], target[0], target[1]);
  }
  lastDataMs = millis();  // que no lo centre por "sin datos"
}

// ---------- PUBLISH_STICK ----------
// Publica el stick propio cada 100 ms, con el mismo formato que el control.
static void publishStick() {
  static uint32_t lastPublishMs = 0;
  if (!mqttConnected() || millis() - lastPublishMs < 100) return;
  lastPublishMs = millis();
  int rx = 0, ry = 0;
  for (int k = 0; k < 4; k++) {
    rx += analogRead(JOY_X);
    ry += analogRead(JOY_Y);
  }
  rx /= 4;
  ry /= 4;
  int button = digitalRead(JOY_SW);
  char message[48];
  snprintf(message, sizeof message, "{\"x\":%d,\"y\":%d,\"sw\":%d}", rx, ry, button);
  if (publish(MQTT_TOPIC, message))
    publishedCount++;
  else
    failedCount++;
  if ((publishedCount + failedCount) % 10 == 1) Serial.printf("[%5lu.%03lu] TX %s  (publicados %lu, fallidos %lu)\n", millis() / 1000, millis() % 1000, message, publishedCount, failedCount);
}

void testModesTask(void* pvParameters) {
  uint32_t lastReadMs = 0;
  for (;;) {
    {
      StateGuard guard;
      if (LOCAL_JOYSTICK && millis() - lastReadMs >= SERVO_PERIOD_MS) {
        lastReadMs = millis();
        readLocalJoystick();
      }
      if (TEST_SEQUENCE) runSequence();
      if (PUBLISH_STICK) publishStick();
    }
    vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
  }
}
