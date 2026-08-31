#!/bin/bash
# XROS Host Setup Script
# Installs required build dependencies on the host machine.
#
# Prerequisites: Debian Trixie (or compatible) host with sudo access.
# Usage: ./scripts/setup_host.sh

set -e

echo "============================================"
echo "  XROS — Host Dependency Setup"
echo "============================================"
echo ""

# Update package index
echo "[1/3] Updating package index..."
sudo apt-get update

# Install build dependencies
echo "[2/3] Installing build dependencies..."
sudo apt-get install -y \
    live-build \
    qemu-system-x86 \
    qemu-utils \
    qemu-user-static \
    binfmt-support \
    gcc-aarch64-linux-gnu \
    g++-aarch64-linux-gnu

# Verify installations
echo ""
echo "[3/3] Verifying installations..."

FAILED=0

if command -v lb &> /dev/null; then
    echo "  ✓ live-build:       $(lb --version 2>/dev/null || echo 'installed')"
else
    echo "  ✗ live-build:       NOT FOUND"
    FAILED=1
fi

if command -v qemu-system-x86_64 &> /dev/null; then
    echo "  ✓ qemu-system-x86:  $(qemu-system-x86_64 --version | head -1)"
else
    echo "  ✗ qemu-system-x86:  NOT FOUND"
    FAILED=1
fi

if command -v qemu-img &> /dev/null; then
    echo "  ✓ qemu-utils:       installed"
else
    echo "  ✗ qemu-utils:       NOT FOUND"
    FAILED=1
fi

echo ""
if [ "$FAILED" -eq 0 ]; then
    echo "============================================"
    echo "  All dependencies installed successfully."
    echo "  You can now run: ./scripts/build_iso.sh"
    echo "============================================"
else
    echo "============================================"
    echo "  WARNING: Some dependencies failed to install."
    echo "  Please check the output above for errors."
    echo "============================================"
    exit 1
fi
