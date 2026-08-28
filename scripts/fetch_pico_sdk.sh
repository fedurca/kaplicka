#!/usr/bin/env bash
# Stáhne Raspberry Pi Pico SDK do ./pico-sdk (pokud chybí)
set -euo pipefail

SDK_VERSION="${PICO_SDK_VERSION:-2.1.1}"
SDK_DIR="$(cd "$(dirname "$0")/.." && pwd)/pico-sdk"

if [[ -f "${SDK_DIR}/pico_sdk_init.cmake" ]]; then
  echo "Pico SDK already present at ${SDK_DIR}"
  exit 0
fi

echo "Cloning pico-sdk ${SDK_VERSION}..."
git clone --depth 1 --branch "${SDK_VERSION}" https://github.com/raspberrypi/pico-sdk.git "${SDK_DIR}"
git -C "${SDK_DIR}" submodule update --init --recursive

echo "Pico SDK ready."
