#include "joystick_network.h"
#include "config.h"
#include "joystick.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include "wifi_creds.h"  // WIFI_SSID y WIFI_PASSWORD: lo genera update_wifi.sh desde .env (no se sube al repositorio)
                         // Se incluye solo aquí: define variables y no puede estar en dos .cpp.

static WiFiClient espClient;
static PubSubClient mqttClient(espClient);

// Bloquea hasta tener Wi-Fi y broker.
static void ensureConnections() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("Conectando a Wi-Fi");

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);

    while (WiFi.status() != WL_CONNECTED) {
      vTaskDelay(pdMS_TO_TICKS(500));
      Serial.print(".");
    }
    Serial.printf("\nWi-Fi conectado! IP: %s\n", WiFi.localIP().toString().c_str());
  }

  while (!mqttClient.connected()) {
    String clientId = "ESP32C3-Joy-" + String((uint32_t)ESP.getEfuseMac(), HEX) + "-" + String(random(1000, 9999));
    Serial.printf("Conectando al broker MQTT (%s)... ", MQTT_BROKER);

    if (mqttClient.connect(clientId.c_str())) {
      Serial.println("Conectado!");
    } else {
      Serial.printf("Falló (rc=%d), reintentando en 3s...\n", mqttClient.state());
      vTaskDelay(pdMS_TO_TICKS(3000));
    }
  }
}

void mqttTask(void* pvParameters) {
  QueueHandle_t queue = static_cast<QueueHandle_t>(pvParameters);
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);

  JoystickData toSend;
  char payload[64];
  TickType_t lastSendTick = 0;
  const TickType_t sendInterval = pdMS_TO_TICKS(SEND_PERIOD_MS);

  for (;;) {
    ensureConnections();
    mqttClient.loop();

    if ((xTaskGetTickCount() - lastSendTick) >= sendInterval) {
      if (xQueuePeek(queue, &toSend, 0) == pdTRUE) {
        snprintf(payload, sizeof(payload), "{\"x\":%d,\"y\":%d,\"sw\":%d}",
                 toSend.x, toSend.y, toSend.sw);

        if (mqttClient.publish(MQTT_TOPIC, payload)) {
          Serial.printf("[MQTT] Enviado: %s\n", payload);
        } else {
          Serial.println("[MQTT] Error al publicar");
        }
        lastSendTick = xTaskGetTickCount();
      }
    }

    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
