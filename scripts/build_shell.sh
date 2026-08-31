#!/bin/bash
set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
SHELL_DIR="$SCRIPT_DIR/../shell"

ARCH="${1:-amd64}"
echo "Building XROS Shell for target architecture: $ARCH..."
cd "$SHELL_DIR"

BUILD_DIR="build_$ARCH"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"
rm -rf CMakeCache.txt CMakeFiles

if [ "$ARCH" = "arm64" ] || [ "$ARCH" = "aarch64" ]; then
    cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=../cmake/aarch64-toolchain.cmake
else
    cmake .. -DCMAKE_BUILD_TYPE=Release
fi

cmake --build . -j$(nproc)

echo "Build complete for $ARCH. Binary: $SHELL_DIR/$BUILD_DIR/xros-shell"
