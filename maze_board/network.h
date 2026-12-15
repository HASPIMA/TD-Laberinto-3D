#pragma once
#include <Arduino.h>

// Wi-Fi y MQTT: se conecta a la red de wifi_creds.h y al broker, escucha el
// tema del stick (MQTT_TOPIC) y le pasa cada lectura a joystick.cpp.
// Si se cae la conexión, reintenta cada 1 s sin bloquear el loop por mucho.

// Arranca el Wi-Fi y configura el cliente MQTT.
void networkBegin();

// Avisa los cambios de Wi-Fi, reconecta al broker si hace falta y procesa
// los mensajes que llegaron. Llamar en cada vuelta del loop.
void networkLoop();

bool mqttConnected();

// Publica {"estado":"<status>"} en STATUS_TOPIC (si hay conexión).
void publishStatus(const char* status);

// Publica un mensaje en un tema. Devuelve false si no se pudo.
bool publish(const char* topic, const char* message);

// Texto con el estado del Wi-Fi para el informe ("ok", "NO (conectando)", ...).
const char* wifiStatusText();
