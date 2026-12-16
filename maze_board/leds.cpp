#include "leds.h"
#include "config.h"
#include "goal.h"
#include <Adafruit_NeoPixel.h>

// Reposo: una vuelta completa de color en LEDS_IDLE_CYCLE_MS, con un pequeño desfase entre LEDs
static const uint16_t IDLE_SPREAD = 65536 / (LEDS_COUNT * 4);

static Adafruit_NeoPixel strip(LEDS_COUNT, PIN_LEDS, NEO_GRB + NEO_KHZ800);

static void showHues(uint16_t baseHue, uint16_t step) {
  for (uint16_t i = 0; i < LEDS_COUNT; i++) {
    uint16_t hue = baseHue + i * step;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, 255)));
  }
  strip.show();
}

void ledsBegin() {
  strip.begin();
  strip.setBrightness(LEDS_BRIGHTNESS);
  strip.clear();
  strip.show();
}

void ledsTask(void *pvParameters) {
  uint32_t rainbowStart = 0;
  uint32_t lastDetectMs = 0;
  bool rainbow = false;
  float idleHue = 0;  // 0..65536, solo avanza en reposo
  uint32_t lastMs = millis();

  for (;;) {
    uint32_t now = millis();
    uint32_t dt = now - lastMs;
    lastMs = now;

    if (goalDetected()) {
      if (!rainbow) {
        // la canica acaba de caer: arranca el arcoíris
        rainbow = true;
        rainbowStart = now;
      }
      lastDetectMs = now;
    } else if (rainbow && now - lastDetectMs >= LEDS_RAINBOW_MS) {
      // vuelve al reposo donde lo dejó
      rainbow = false;
    }

    if (rainbow) {
      uint32_t elapsed = now - rainbowStart;
      uint16_t base = (uint16_t)((uint64_t)(elapsed % LEDS_RAINBOW_CYCLE_MS) * 65536 / LEDS_RAINBOW_CYCLE_MS);
      showHues(base, 65536 / LEDS_COUNT);
    } else {
      idleHue += 65536.0f * dt / LEDS_IDLE_CYCLE_MS;
      if (idleHue >= 65536.0f) {
        idleHue -= 65536.0f;
      }
      showHues((uint16_t)idleHue, IDLE_SPREAD);
    }

    vTaskDelay(pdMS_TO_TICKS(LEDS_UPDATE_MS));
  }
}
