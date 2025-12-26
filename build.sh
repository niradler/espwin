#!/bin/bash

set -e

echo "ESPWin Build Script"
echo "==================="
echo ""

if [ -z "$IDF_PATH" ]; then
    echo "Error: ESP-IDF not found"
    echo "Please run: . \$IDF_PATH/export.sh"
    exit 1
fi

echo "ESP-IDF Path: $IDF_PATH"
echo ""

idf.py set-target esp32

echo ""
echo "Building ESPWin OS..."
idf.py build

echo ""
echo "Build complete!"
echo ""
echo "Flash with:"
echo "  idf.py -p /dev/ttyUSB0 flash monitor"
echo ""

