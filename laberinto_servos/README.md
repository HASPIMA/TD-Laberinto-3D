# Laberinto con servos

Dos placas que se hablan por MQTT:

- **Control** (`../recibir_joystick/`, ESP32-S3 + stick): lee el stick y publica su posición cada 200 ms.
- **Laberinto** (`laberinto_mqtt/`, ESP32-C3 SuperMini + 2 servos SG90 en cardán + sensor de meta): recibe y mueve los servos.

## Conexión

| | |
| --- | --- |
| Broker | `broker.emqx.io`, puerto 1883 |
| Tema del stick (lo publica el control, lo escucha el laberinto) | `esp32s3/joystick_01/data` — `{"x":0-4095,"y":0-4095,"sw":0-1}`, 5 por segundo |
| Tema que publica la ESP | `tecdigital/g7/laberinto/estado` — `{"estado":"meta"}` al llegar a la meta, `{"estado":"jugando"}` al reiniciar |

Pines del laberinto (protoboard): servo S1 = GPIO0, servo S2 = GPIO1, sensor de meta = GPIO21 (0 = detecta), LED interno = GPIO8.
Pines del control (ESP32-S3): stick X = GPIO2, Y = GPIO4, botón = GPIO8; el stick se alimenta a 3V3.
En la PCB final: servos GPIO5/GPIO6, sensor GPIO10.

## Movimiento de los servos

| | S1 (marco, joystick Y) | S2 (laberinto, joystick X) |
|---|---|---|
| Centro | 94° (90 + 4 para nivelar el marco) | 90° |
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

## Carpetas

- `laberinto_mqtt/`: firmware del laberinto, separado por módulos:
  - `config.h`: pines, tema MQTT, topes de S1/S2 e interruptores: `LOOSE_SERVOS` (`true` = recorrido amplio para pruebas, recortado por los topes de S1 y S2; `false` = ±12° montado en el cardán), `USE_GOAL`, `IGNORE_STICK_BUTTON`, y las pruebas `LOCAL_JOYSTICK`, `TEST_SEQUENCE`, `PUBLISH_STICK`.
  - `servos`: movimiento suave y topes. `joystick`: lectura del stick → inclinación (el centro del stick está en `joyCenter`). `goal`: sensor de la meta y partidas. `network`: Wi-Fi y MQTT. `console`: comandos por serial. `test_modes`: modos de prueba.
- `../recibir_joystick/`: firmware del control (ESP32-S3): lee el stick y lo publica en el broker. `config.h` (pines, broker, tiempos), `joystick` (tarea que lee el stick) y `network` (tarea de Wi-Fi y MQTT).

## Subir el firmware

La clave del Wi-Fi no va en el código. En cada carpeta de firmware (`laberinto_mqtt/` y `../recibir_joystick/`), `./update_wifi.sh`:

1. pide la red y la clave (la clave no se ve); Enter sin escribir nada mantiene lo que ya está en `.env`,
2. guarda los dos valores en `.env`,
3. genera `wifi_creds.h`, que el sketch incluye.

Para solo regenerar `wifi_creds.h` desde el `.env` actual: `./update_wifi.sh` y Enter, Enter. Después se compila y sube el sketch como siempre (Arduino IDE o `arduino-cli`).

| Firmware | Placa (`--fqbn`) | Librerías |
|---|---|---|
| `laberinto_mqtt/` | `esp32:esp32:esp32c3:CDCOnBoot=cdc` | PubSubClient, ArduinoJson |
| `../recibir_joystick/` | `esp32:esp32:esp32s3:CDCOnBoot=cdc` | PubSubClient |

`.env` y `wifi_creds.h` no se suben al repositorio.
