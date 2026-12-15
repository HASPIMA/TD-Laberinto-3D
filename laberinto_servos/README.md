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
| Tope de inclinación | ±24° (`LIMITE_S1`) → 70°–118° | ±30° (`LIMITE_S2`) → 60°–120° |

- Cada servo usa el menor entre su tope y el límite general (`limite`: 12° montado en el cardán). Con el stick a fondo se llega justo al tope, y `mover()` recorta cualquier otro destino (también la `SECUENCIA` de prueba).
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

- `laberinto_mqtt/`: firmware del laberinto. Opciones al inicio del archivo: `SERVOS_SUELTOS` (`true` = recorrido amplio para pruebas, recortado por los topes de S1 y S2; `false` = ±12° montado en el cardán), `USAR_META`, `IGNORAR_BOTON_STICK`, `JOY_LOCAL`, `SECUENCIA`. El centro del stick está en `joyCentro`.
- `../recibir_joystick/`: firmware del control (ESP32-S3): lee el stick y lo publica en el broker.

## Subir el firmware

La clave del Wi-Fi no va en el código. En cada carpeta de firmware (`laberinto_mqtt/` y `../recibir_joystick/`):

1. `./poner_wifi.sh` pide la red y la clave (sin mostrarla) y las guarda en `.env`.
2. `./subir.sh [puerto]` genera `wifi_clave.h` desde `.env`, compila y sube con `arduino-cli` (puerto por defecto `/dev/ttyACM0`).

| Firmware | Placa (`--fqbn`) | Librerías |
|---|---|---|
| `laberinto_mqtt/` | `esp32:esp32:esp32c3:CDCOnBoot=cdc` | PubSubClient, ArduinoJson |
| `../recibir_joystick/` | `esp32:esp32:esp32s3:CDCOnBoot=cdc` | PubSubClient |

Si `recibir_joystick/` no tiene su propio `.env`, usa el de `laberinto_mqtt/` (misma red). `.env` y `wifi_clave.h` no se suben al repositorio.
