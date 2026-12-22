#!/bin/sh
# Install the local Arduino CLI + ESP32 core used by flash-bench-test.sh.
# Intended for macOS on Apple Silicon (the machine this project was built on).
set -e

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$ROOT"

mkdir -p tools .arduino/data .arduino/downloads .arduino/user .arduino/cache .arduino/build

if [ ! -x "$ROOT/tools/arduino-cli" ]; then
  echo "Downloading arduino-cli 1.6.1 (macOS ARM64)..."
  curl -sS -L --retry 3 -o /tmp/arduino-cli.tar.gz \
    https://github.com/arduino/arduino-cli/releases/download/v1.6.1/arduino-cli_1.6.1_macOS_ARM64.tar.gz
  tar -xzf /tmp/arduino-cli.tar.gz -C "$ROOT/tools" arduino-cli
  rm -f /tmp/arduino-cli.tar.gz
  chmod +x "$ROOT/tools/arduino-cli"
fi

export ARDUINO_DIRECTORIES_DATA="$ROOT/.arduino/data"
export ARDUINO_DIRECTORIES_DOWNLOADS="$ROOT/.arduino/downloads"
export ARDUINO_DIRECTORIES_USER="$ROOT/.arduino/user"

"$ROOT/tools/arduino-cli" config init --overwrite >/dev/null 2>&1 || true
"$ROOT/tools/arduino-cli" config set build_cache.path "$ROOT/.arduino/cache" >/dev/null 2>&1 || true
"$ROOT/tools/arduino-cli" config add board_manager.additional_urls \
  https://espressif.github.io/arduino-esp32/package_esp32_index.json >/dev/null 2>&1 || true
"$ROOT/tools/arduino-cli" core update-index || true
"$ROOT/tools/arduino-cli" core install esp32:esp32@2.0.9

echo "Готово. Теперь можно запускать tools/flash-bench-test.sh"
