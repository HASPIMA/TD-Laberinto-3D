# Laberinto con servos

Un laberinto que se inclina con un joystick. Son dos placas ESP32 que se hablan por MQTT:

```mermaid
flowchart LR
  control["joystick_controller<br/>ESP32-S3<br/>lee el stick"]
  broker(["broker.emqx.io<br/>MQTT"])
  maze["maze_board<br/>ESP32-C3<br/>mueve los servos del cardán<br/>y vigila la meta"]

  control -- "esp32s3/joystick_01/data<br/>{x, y, sw} cada 200 ms" --> broker
  broker -- "esp32s3/joystick_01/data" --> maze
  maze -- "tecdigital/g7/laberinto/estado<br/>{estado: meta o jugando}" --> broker
```

## Subproyectos

| Carpeta | Placa | Qué hace |
| --- | --- | --- |
| [`joystick_controller/`](joystick_controller/README.md) | ESP32-S3 + stick analógico | Lee el stick y publica su posición cada 200 ms. |
| [`maze_board/`](maze_board/README.md) | ESP32-C3 SuperMini + 2 servos SG90 en cardán + sensor de meta | Recibe el stick, inclina el laberinto con movimiento suave y avisa cuando la canica llega a la meta. |

Cada carpeta es un sketch de Arduino independiente con su propio README (pines, módulos y cómo compilar).

## Conexión MQTT

| | |
| --- | --- |
| Broker | `broker.emqx.io`, puerto 1883 |
| Tema del stick (lo publica el control, lo escucha el laberinto) | `esp32s3/joystick_01/data` — `{"x":0-4095,"y":0-4095,"sw":0-1}`, 5 por segundo |
| Tema de estado (lo publica el laberinto) | `tecdigital/g7/laberinto/estado` — `{"estado":"meta"}` al llegar a la meta, `{"estado":"jugando"}` al reiniciar |

## Wi-Fi

La clave del Wi-Fi no va en el código. En la carpeta de cada placa, `./update_wifi.sh`:

1. pide la red y la clave (la clave no se ve); Enter sin escribir nada mantiene lo que ya está en `.env`,
2. guarda los dos valores en `.env`,
3. genera `wifi_creds.h`, que el sketch incluye.

Para solo regenerar `wifi_creds.h` desde el `.env` actual: `./update_wifi.sh` y Enter, Enter. Hay que correrlo una vez en cada carpeta antes de compilar. `.env` y `wifi_creds.h` no se suben al repositorio.

## Compilar y subir

Con el Arduino IDE o con `arduino-cli`:

| Sketch | Placa (`--fqbn`) | Librerías |
| --- | --- | --- |
| `joystick_controller/` | `esp32:esp32:esp32s3:CDCOnBoot=cdc` | PubSubClient |
| `maze_board/` | `esp32:esp32:esp32c3:CDCOnBoot=cdc` | PubSubClient, ArduinoJson |

```bash
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc maze_board
arduino-cli upload  --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc -p /dev/ttyACM0 maze_board
```

Después de borrar o renombrar archivos de un sketch, compilar con `--clean`: si no, `arduino-cli` sigue compilando las copias viejas que guarda en caché.
