# joystick_controller

Control del laberinto (ESP32-S3): lee el stick y publica su posición por MQTT para que la [`maze_board`](../maze_board/README.md) incline el laberinto. Ver el [README general](../README.md) para el broker, el Wi-Fi y cómo compilar.

## Conexiones

El stick se alimenta a 3V3.

| Stick | ESP32-S3 |
| --- | --- |
| VRx | GPIO2 |
| VRy | GPIO4 |
| SW (botón, a GND al presionar) | GPIO8 |

## Qué publica

Cada 200 ms, en `broker.emqx.io:1883`, tema `esp32s3/joystick_01/data`:

```json
{"x": 0-4095, "y": 0-4095, "sw": 0|1}
```

`x` e `y` son lecturas crudas del ADC (el centro de este stick está cerca de 1882/1938); `sw` = 0 cuando el botón está apretado.

## Módulos

| Archivo | Qué hace |
| --- | --- |
| `joystick_controller.ino` | crea la cola y las dos tareas de FreeRTOS |
| `config.h` | pines, broker, tema, tiempos y tamaño/prioridad de las tareas |
| `joystick` | tarea que lee el stick cada 50 ms y deja la última lectura en una cola de un lugar |
| `joystick_network` | tarea que mantiene el Wi-Fi y el broker y publica la lectura cada 200 ms |
| `update_wifi.sh` | guarda la red en `.env` y genera `wifi_creds.h` |

## Compilar

Placa `esp32:esp32:esp32s3:CDCOnBoot=cdc`, librería PubSubClient. Correr `./update_wifi.sh` antes de la primera compilación.
