#!/bin/bash
# Actualiza la red Wi-Fi del firmware: guarda la red y la clave en .env y genera wifi_creds.h (lo incluye el .ino).
# Uso:  ./update_wifi.sh
#   - Pide la red y la clave (la clave no se ve ni queda en el historial).
#   - Enter sin escribir nada mantiene el valor guardado en .env, así que con Enter, Enter
#     solo se vuelve a generar wifi_creds.h.
# .env y wifi_creds.h no se suben al repositorio. Después se compila y sube el sketch como siempre.
set -e
cd "$(dirname "$0")"

get_value() { [ -f .env ] && grep -m1 "^$1=" .env | cut -d= -f2- || true; }
escape_c() { printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g'; }   # escapar \ y " para C

CURRENT_SSID=$(get_value WIFI_SSID)
CURRENT_PASS=$(get_value WIFI_PASSWORD)

read -rp "Red Wi-Fi (2,4 GHz)${CURRENT_SSID:+ [$CURRENT_SSID]}: " SSID
SSID=${SSID:-$CURRENT_SSID}
[ -n "$SSID" ] || { echo "Falta el nombre de la red"; exit 1; }

read -rsp "Clave del Wi-Fi${CURRENT_PASS:+ [Enter = mantener la guardada]}: " PASS; echo
PASS=${PASS:-$CURRENT_PASS}
[ -n "$PASS" ] || { echo "Clave vacía: no se cambió nada"; exit 1; }

umask 077
printf 'WIFI_SSID=%s\nWIFI_PASSWORD=%s\n' "$SSID" "$PASS" > .env
cat > wifi_creds.h <<EOT
// Generado por update_wifi.sh desde .env: NO subir al repositorio.
#pragma once
const char* WIFI_SSID     = "$(escape_c "$SSID")";
const char* WIFI_PASSWORD = "$(escape_c "$PASS")";
EOT
unset PASS CURRENT_PASS
echo ".env y wifi_creds.h actualizados para la red '$SSID'"
