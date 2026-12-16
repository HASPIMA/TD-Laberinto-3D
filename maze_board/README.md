# maze_board

Placa del laberinto (ESP32-C3 SuperMini + 2 servos SG90 en cardán + sensor de meta): recibe la posición del stick que publica el [`joystick_controller`](../joystick_controller/README.md) e inclina el laberinto. Ver el [README general](../README.md) para el broker, el Wi-Fi y cómo compilar.

## Conexiones

| | Protoboard | PCB final |
| --- | --- | --- |
| Servo S1 (marco) | GPIO0 | GPIO5 |
| Servo S2 (laberinto) | GPIO1 | GPIO6 |
| Sensor de meta (S del módulo; 0 = detecta) | GPIO21 | GPIO10 |
| LED interno (se enciende con LOW) | GPIO8 | GPIO8 |
| Tira NeoPixel (DIN) | GPIO7 | GPIO7 |

Escucha el tema `esp32s3/joystick_01/data` y publica en `tecdigital/g7/laberinto/estado` (ver el [README general](../README.md)).

- joystick Y (adelante/atrás) → S1 inclina el **marco**: la canica rueda adelante/atrás.
- joystick X (izq./der.) → S2 inclina el **laberinto**: la canica rueda a los lados.
- Sin datos del stick por más de 1,5 s, vuelve solo al centro.
- Cuando la canica se queda 150 ms frente al sensor de meta: LED encendido, servos al centro y `{"estado":"meta"}`. El botón del stick o `r` por serial empiezan otra partida.

## Movimiento de los servos

| | S1 (marco, joystick Y) | S2 (laberinto, joystick X) |
| --- | --- | --- |
| Centro | 90° | 90° |
| Tope de inclinación | ±24° (`S1_LIMIT`) → 70°–118° | ±30° (`S2_LIMIT`) → 60°–120° |

- Cada servo usa el menor entre su tope y el límite general (`tiltLimit`: 12° montado en el cardán). Con el stick a fondo se llega justo al tope, y `servosUpdate()` recorta cualquier otro destino (también la `TEST_SEQUENCE` de prueba).
- El movimiento es suave: velocidad máxima de 60°/s y aceleración de 200°/s², así que arranca y frena de a poco en vez de saltar entre los datos del stick (llegan cada 200 ms).

Comandos por el monitor serial (115200) para ajustar sin volver a subir el firmware:

| Comando | Qué hace |
| --- | --- |
| `tx4`, `ty-3` | centro de S1 / S2 en grados respecto a 90 (`tx4` = 94°) |
| `l10` | límite general de inclinación (1–12°) |
| `v60` | velocidad máxima en °/s |
| `a200` | aceleración en °/s² (más baja = más suave) |
| `cal` | toma la posición actual del stick como centro |
| `ix`, `iy` | invierte el eje X / Y |
| `r` | nueva partida |
| `p` | muestra el estado (incluye `vel` y `acel`) |

## Módulos y tareas

El firmware corre en tareas de FreeRTOS (la ESP32-C3 tiene un solo núcleo)

| Archivo | Qué hace | Tarea (prioridad) |
| --- | --- | --- |
| `maze_board.ino` | `setup()`: arranca cada módulo y crea las tareas | — |
| `config.h` | pines, temas MQTT, topes de S1/S2, interruptores (abajo), tiempos y tamaño/prioridad de las tareas | — |
| `state` | candado (`StateGuard`) del estado que comparten las tareas: destino y ajustes de los servos, lectura del stick y partida | — |
| `servos` | PWM, movimiento suave y topes (`limitFor()`); al centro si no llegan datos | `servos` (3), cada 20 ms |
| `joystick` | lectura del stick → inclinación de cada servo; el centro del stick está en `joyCenter` | — |
| `goal` | sensor de la meta y partidas | `goal` (2) |
| `test_modes` | modos de prueba | `test_modes` (2), solo si hay uno activo |
| `network` | Wi-Fi y MQTT (reconecta cada 1 s). Es la única tarea que usa el cliente MQTT: las demás publican dejando el mensaje en su cola | `network` (1) |
| `console` | comandos por serial (lista en `console.h`) e informe de estado | `console` (1), `report` (1) cada 2 s |
| `update_wifi.sh` | guarda la red en `.env` y genera `wifi_creds.h` | — |

Los servos tienen la prioridad más alta, así que se siguen moviendo parejo aunque la red se trabe reconectando.

Interruptores en `config.h`:

| Interruptor | Qué hace |
| --- | --- |
| `LOOSE_SERVOS` | `true` = servos sin atornillar: recorrido amplio para pruebas, recortado por los topes de S1 y S2; `false` = ±12° montado en el cardán |
| `USE_GOAL` | activa el sensor de meta |
| `IGNORE_STICK_BUTTON` | ignora el botón del stick (hoy marca presionado siempre) |
| `LOCAL_JOYSTICK` | prueba: stick conectado directo a esta placa (GPIO2/GPIO4); ignora el broker |
| `TEST_SEQUENCE` | prueba: recorre posiciones fijas cada 2 s; ignora stick y broker |
| `PUBLISH_STICK` | prueba: esta placa publica su propio stick en el broker (ida y vuelta) |

## Compilar

Placa `esp32:esp32:esp32c3:CDCOnBoot=cdc`, librerías PubSubClient, ArduinoJson y Adafruit NeoPixel. Correr `./update_wifi.sh` antes de la primera compilación.
