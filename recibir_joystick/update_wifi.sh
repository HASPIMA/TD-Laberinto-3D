#!/bin/bash
# Actualiza la red Wi-Fi del firmware: guarda la red y la clave en .env y genera wifi_creds.h (lo incluye el .ino).
# Uso:  ./update_wifi.sh
#   - Pide la red y la clave (la clave no se ve ni queda en el historial).
#   - Enter sin escribir nada mantiene el valor guardado en .env, así que con Enter, Enter
#     solo se vuelve a generar wifi_creds.h.
# .env y wifi_creds.h no se suben al repositorio. Después se compila y sube el sketch como siempre.
set -e
cd "$(dirname "$0")"

valor() { [ -f .env ] && grep -m1 "^$1=" .env | cut -d= -f2- || true; }
esc() { printf '%s' "$1" | sed 's/\\/\\\\/g; s/"/\\"/g'; }   # escapar \ y " para C

SSID_ACTUAL=$(valor WIFI_SSID)
PASS_ACTUAL=$(valor WIFI_PASSWORD)

read -rp "Red Wi-Fi (2,4 GHz)${SSID_ACTUAL:+ [$SSID_ACTUAL]}: " SSID
SSID=${SSID:-$SSID_ACTUAL}
[ -n "$SSID" ] || { echo "Falta el nombre de la red"; exit 1; }

read -rsp "Clave del Wi-Fi${PASS_ACTUAL:+ [Enter = mantener la guardada]}: " PASS; echo
PASS=${PASS:-$PASS_ACTUAL}
[ -n "$PASS" ] || { echo "Clave vacía: no se cambió nada"; exit 1; }

umask 077
printf 'WIFI_SSID=%s\nWIFI_PASSWORD=%s\n' "$SSID" "$PASS" > .env
cat > wifi_creds.h <<EOT
// Generado por update_wifi.sh desde .env: NO subir al repositorio.
#pragma once
const char* WIFI_SSID     = "$(esc "$SSID")";
const char* WIFI_PASSWORD = "$(esc "$PASS")";
EOT
unset PASS PASS_ACTUAL
echo ".env y wifi_creds.h actualizados para la red '$SSID'"
