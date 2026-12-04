#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PORT="${1:-/dev/cu.usbserial-0001}"

MKLITTLEFS="$(ls -d "$HOME"/Library/Arduino15/packages/esp32/tools/mklittlefs/*/mklittlefs 2>/dev/null | sort -V | tail -1)"
ESPTOOL="$(ls -d "$HOME"/Library/Arduino15/packages/esp32/tools/esptool_py/4.*/esptool 2>/dev/null | sort -V | tail -1)"

if [[ -z "$MKLITTLEFS" || -z "$ESPTOOL" ]]; then
  echo "No se encontraron mklittlefs/esptool en ~/Library/Arduino15" >&2
  exit 1
fi

FS_OFFSET="0x290000"
FS_SIZE_BYTES="1441792"
IMAGE="$ROOT/.littlefs.bin"

cd "$ROOT/webapp"
npm run build:device

"$MKLITTLEFS" -c "$ROOT/firmware/data" -b 4096 -p 256 -s "$FS_SIZE_BYTES" "$IMAGE"

"$ESPTOOL" --chip esp32 --port "$PORT" --baud 460800 \
  write_flash "$FS_OFFSET" "$IMAGE"

rm -f "$IMAGE"

echo "LittleFS subido a $FS_OFFSET en $PORT"
