#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SHELL_DIR="$SCRIPT_DIR/../shell"

echo "Building XROS Shell natively..."
cd "$SHELL_DIR"

mkdir -p build
cd build

cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)

echo "Build complete. Run: ./shell/build/xros-shell"
