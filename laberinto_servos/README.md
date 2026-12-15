# Laberinto con servos

Dos placas que se hablan por MQTT:

- **Control** (`control_stick/`, ESP32-S3 + stick): lee el stick y publica su posición.
- **Laberinto** (`laberinto_mqtt/`, ESP32-C3 SuperMini + 2 servos SG90 en cardán + sensor de meta): recibe y mueve los servos.

## Conexión

| | |
|---|---|
| Broker | `broker.emqx.io`, puerto 1883 (navegador: `wss://broker.emqx.io:8084/mqtt`) |
| Tema del stick (lo publica el control, lo escucha el laberinto) | `esp32s3/joystick_01/data` — `{"x":0-4095,"y":0-4095,"sw":0|1}`, 10 por segundo |
| Tema que publica la ESP | `tecdigital/g7/laberinto/estado` — `{"estado":"meta"}` al llegar a la meta, `{"estado":"jugando"}` al reiniciar |
| Tema de la página web (también lo escucha el laberinto) | `tecdigital/g7/laberinto/control` — `{"x":-1..1,"y":-1..1,"sw":0|1}` |

Pines del laberinto (protoboard): servo S1 = GPIO0, servo S2 = GPIO1, sensor de meta = GPIO21 (0 = detecta), LED interno = GPIO8.
Pines del control (ESP32-S3): stick X = GPIO2, Y = GPIO4, botón = GPIO8; el stick se alimenta a 3V3.
En la PCB final: servos GPIO5/GPIO6, sensor GPIO10.

## Movimiento de los servos

| | S1 (marco, joystick Y) | S2 (laberinto, joystick X) |
|---|---|---|
| Centro | 94° (90 + 4 para nivelar el marco) | 90° |
| Tope de inclinación | ±24° (`LIMITE_S1`) → 70°–118° | ±30° (`LIMITE_S2`) → 60°–120° |

- Cada servo usa el menor entre su tope y el límite general (`limite`: 12° montado en el cardán). Con el stick a fondo se llega justo al tope, y `mover()` recorta cualquier otro destino (también la `SECUENCIA` de prueba).
- El movimiento es suave: velocidad máxima de 60°/s y aceleración de 200°/s², así que arranca y frena de a poco en vez de saltar entre los datos del stick (llegan cada 100–200 ms).

Comandos por el monitor serial (115200) para ajustar sin volver a subir el firmware:

| Comando | Qué hace |
|---|---|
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
- `control_stick/`: firmware del control (ESP32-S3): publica el stick 10 veces por segundo. Se sube con `./subir.sh` (usa el mismo `.env` de `laberinto_mqtt/`).
- `control_movil/`: control web para celular (palanca, botón y pantalla de victoria con música).
- `control_web/`: control web para computador (WASD) o por cable USB (Web Serial).
- `cardan_test/`: prueba de los servos por serial.
- `wifi_ping/`, `escuchar_broker/`: pruebas de conexión Wi-Fi y MQTT.
- `herramientas/`: escuchar y publicar en el broker (`escuchar_mqtt.py`, `publicar.py`), simular el joystick, ver el serial del laberinto (`ver_serial.sh`) o del control (`ver_control.sh`).

## Subir el firmware

La clave del Wi-Fi no va en el código: `./poner_wifi.sh` la guarda en `.env`, y `./subir.sh` genera `wifi_clave.h`, compila y sube
(`arduino-cli`, placa `esp32:esp32:esp32c3:CDCOnBoot=cdc`, librerías PubSubClient y ArduinoJson). `.env` y `wifi_clave.h` no se suben al repositorio.
