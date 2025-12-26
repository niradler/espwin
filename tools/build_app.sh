#!/bin/bash

set -e

if [ -z "$IDF_PATH" ]; then
    echo "Error: ESP-IDF not found. Please run: . \$IDF_PATH/export.sh"
    exit 1
fi

PROJECT_DIR="$1"

if [ -z "$PROJECT_DIR" ]; then
    echo "Usage: $0 <app_project_directory>"
    exit 1
fi

if [ ! -d "$PROJECT_DIR" ]; then
    echo "Error: Directory not found: $PROJECT_DIR"
    exit 1
fi

cd "$PROJECT_DIR"

echo "Building app: $(basename $PROJECT_DIR)"

idf.py set-target esp32

idf.py build

APP_NAME=$(basename "$PROJECT_DIR")
ELF_FILE="build/${APP_NAME}.elf"
MANIFEST="manifest.json"
OUTPUT="${APP_NAME}.app"

if [ ! -f "$ELF_FILE" ]; then
    echo "Error: ELF file not found: $ELF_FILE"
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
python3 "${SCRIPT_DIR}/package_app.py" \
    --elf "$ELF_FILE" \
    --manifest "$MANIFEST" \
    --output "$OUTPUT"

echo ""
echo "Build complete!"
echo "Copy $OUTPUT to /sdcard/apps/ on your ESP32 device"

