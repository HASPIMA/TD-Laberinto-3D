#!/bin/bash
# Muestra lo que publica el control (stick): una línea corta por mensaje. Espera si la ESP no está conectada.
P=${1:-/dev/ttyACM0}
echo "CONTROL DEL LABERINTO  ($P)"
echo "  n°     X     Y    botón  envío"
while true; do
  if [ -e "$P" ]; then
    stty -F "$P" 115200 raw -echo -hupcl 2>/dev/null
    grep --line-buffered -a -v -i -E "pass|clave" "$P" 2>/dev/null | grep --line-buffered -a -E "^#|WIFI|MQTT|CONTROL"
  fi
  echo "-- esperando la ESP --"; sleep 1
done
