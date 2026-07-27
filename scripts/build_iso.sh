#!/bin/bash
# XROS ISO Build Script
# Configures live-build and generates the XROS ISO image.
#
# Prerequisites: Run ./scripts/setup_host.sh first.
# Usage: ./scripts/build_iso.sh
# Output: live-image-amd64.hybrid.iso

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# Verify we are in a live-build project
if [ ! -f "$PROJECT_ROOT/auto/config" ]; then
    echo "ERROR: auto/config not found in $PROJECT_ROOT"
    echo "Are you running this from the XROS project root?"
    exit 1
fi

cd "$PROJECT_ROOT"

echo "============================================"
echo "  XROS — ISO Build"
echo "============================================"
echo ""
echo "  Project:  $PROJECT_ROOT"
echo "  Started:  $(date)"
echo ""

# Run live-build configuration
echo "[1/2] Configuring live-build..."
lb config

# Build the ISO (requires root)
echo "[2/2] Building ISO image (this may take several minutes)..."
sudo lb build

echo ""
echo "============================================"
echo "  Build completed: $(date)"
echo "============================================"

# Report the result
ISO_FILE="$PROJECT_ROOT/live-image-amd64.hybrid.iso"
if [ -f "$ISO_FILE" ]; then
    ISO_SIZE=$(du -h "$ISO_FILE" | cut -f1)
    echo ""
    echo "  ISO:   $ISO_FILE"
    echo "  Size:  $ISO_SIZE"
    echo ""
    echo "  To test: ./scripts/run_vm.sh"
    echo "============================================"
else
    echo ""
    echo "  WARNING: Expected ISO file not found."
    echo "  Check the build output above for errors."
    echo "============================================"
    exit 1
fi
