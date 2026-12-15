#include "joystick.h"
#include "config.h"

void joystickTask(void* pvParameters) {
  QueueHandle_t queue = static_cast<QueueHandle_t>(pvParameters);
  pinMode(PIN_SW, INPUT_PULLUP);
  analogReadResolution(12);  // Rango de 0 a 4095

  JoystickData reading;

  for (;;) {
    reading.x = analogRead(PIN_VRX);
    reading.y = analogRead(PIN_VRY);
    reading.sw = digitalRead(PIN_SW);

    // Serial.printf("X: %d | Y: %d | SW: %d\n", reading.x, reading.y, reading.sw);

    xQueueOverwrite(queue, &reading);
    vTaskDelay(pdMS_TO_TICKS(READ_PERIOD_MS));
  }
}
