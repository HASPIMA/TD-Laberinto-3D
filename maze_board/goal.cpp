#include "goal.h"
#include "config.h"
#include "servos.h"
#include "maze_network.h"
#include "state.h"

bool won = false;
int goalActiveLevel = LOW;

static int goalReading = -1;  // última lectura del sensor (para avisar solo cuando cambia)
static uint32_t goalChangeMs = 0;

void goalBegin() {
  pinMode(PIN_GOAL, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, HIGH);  // apagado
}

void goalResetReading() {
  goalReading = -1;
}

bool goalDetected() {
  StateGuard guard;
  return goalReading == goalActiveLevel;
}

void newGame() {
  won = false;
  digitalWrite(PIN_LED, HIGH);
  Serial.println(">>> Nueva partida");
  publishStatus("jugando");
}

static void goalUpdate() {
  int reading = digitalRead(PIN_GOAL);
  if (reading != goalReading) {
    goalReading = reading;
    goalChangeMs = millis();
    Serial.printf(">>> sensor meta: %d (%s)\n", reading, reading == goalActiveLevel ? "detecta" : "libre");
  }
  if (!won && goalReading == goalActiveLevel && millis() - goalChangeMs > GOAL_HOLD_MS) {
    won = true;
    digitalWrite(PIN_LED, LOW);  // LED interno encendido
    servosCenter();
    Serial.println(">>> ¡GANASTE! (botón del joystick o \"r\" para jugar otra vez)");
    publishStatus("meta");
  }
}

void goalTask(void* pvParameters) {
  for (;;) {
    {
      StateGuard guard;
      goalUpdate();
    }
    vTaskDelay(pdMS_TO_TICKS(POLL_PERIOD_MS));
  }
}
