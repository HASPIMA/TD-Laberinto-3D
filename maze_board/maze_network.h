#pragma once
#include <Arduino.h>

// Wi-Fi y MQTT: se conecta a la red de wifi_creds.h y al broker, escucha el
// tema del stick (MQTT_TOPIC) y le pasa cada lectura a joystick.cpp.
// Si se cae la conexión, reintenta cada 1 s.
//
// El cliente MQTT no se puede usar desde dos tareas a la vez, así que solo lo
// toca networkTask: las otras tareas publican dejando el mensaje en su cola.

// Arranca el Wi-Fi, configura el cliente MQTT y crea la cola de salida. false si falló.
bool networkBegin();

// Tarea de FreeRTOS: mantiene la conexión, procesa lo que llega y publica lo de la cola.
void networkTask(void* pvParameters);

bool mqttConnected();

// Publica {"estado":"<status>"} en STATUS_TOPIC (si hay conexión).
void publishStatus(const char* status);

// Deja un mensaje en la cola para publicarlo. No bloquea: devuelve false si no
// hay conexión o la cola está llena.
bool publish(const char* topic, const char* message);

// Texto con el estado del Wi-Fi para el informe ("ok", "NO (conectando)", ...).
const char* wifiStatusText();
