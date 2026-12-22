#!/bin/sh
# Сборка и прошивка стендового теста на ESP32-S3.
# Использование:
#   tools/flash-bench-test.sh [порт]
# Если порт не указан, скрипт попробует найти /dev/cu.usbmodem* или /dev/cu.usbserial*.
set -e

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"

# The dashboard HTML is kept in ui/dashboard.html; regenerate the PROGMEM header.
python3 "$ROOT/tools/make-dashboard-header.py"

CLI="$ROOT/tools/arduino-cli"
if [ ! -x "$CLI" ]; then
  CLI=$(command -v arduino-cli || true)
fi
if [ -z "$CLI" ]; then
  echo "arduino-cli не найден. Запустите tools/setup-toolchain.sh или установите arduino-cli в PATH."
  exit 1
fi

DATA="$ROOT/.arduino/data"
DOWNLOADS="$ROOT/.arduino/downloads"
USER_DIR="$ROOT/.arduino/user"
BUILD="$ROOT/.arduino/build"
mkdir -p "$BUILD" "$ROOT/.arduino/cache"
FQBN='esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=default_8MB'
SKETCH="$ROOT/firmware/bench-test"

PORT="$1"
if [ -z "$PORT" ]; then
  PORT=$(ls -1 /dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.wchusbserial* 2>/dev/null | head -n 1 || true)
fi
if [ -z "$PORT" ]; then
  echo "Не найден USB-порт ESP32. Подключите плату кабелем с передачей данных и укажите порт:"
  echo "  tools/flash-bench-test.sh /dev/cu.usbmodemXXXX"
  echo "Список портов: ls /dev/cu.*"
  exit 1
fi

ARDUINO_DIRECTORIES_DATA="$DATA" \
ARDUINO_DIRECTORIES_DOWNLOADS="$DOWNLOADS" \
ARDUINO_DIRECTORIES_USER="$USER_DIR" \
"$CLI" config set build_cache.path "$ROOT/.arduino/cache" >/dev/null 2>&1 || true

ARDUINO_DIRECTORIES_DATA="$DATA" \
ARDUINO_DIRECTORIES_DOWNLOADS="$DOWNLOADS" \
ARDUINO_DIRECTORIES_USER="$USER_DIR" \
"$CLI" compile \
  --build-path "$BUILD" \
  --fqbn "$FQBN" \
  --build-property "runtime.tools.ctags.path=$ROOT/tools/fake-ctags" \
  "$SKETCH"

ARDUINO_DIRECTORIES_DATA="$DATA" \
ARDUINO_DIRECTORIES_DOWNLOADS="$DOWNLOADS" \
ARDUINO_DIRECTORIES_USER="$USER_DIR" \
"$CLI" upload \
  --build-path "$BUILD" \
  --fqbn "$FQBN" \
  -p "$PORT" \
  "$SKETCH"

echo "Готово. Порт: $PORT"
echo "Для просмотра лога: $CLI monitor -p $PORT -c baudrate=115200"
