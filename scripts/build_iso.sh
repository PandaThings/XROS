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
echo "[1/3] Configuring live-build..."
sudo lb config

# Build XROS Shell
echo "[2/3] Compiling XROS Shell natively..."
$SCRIPT_DIR/build_shell.sh
mkdir -p "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell"
cp "$PROJECT_ROOT/shell/build/xros-shell" "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/"
cp "$PROJECT_ROOT/shell/build/third_party/RmlUi/libRmlCore.so"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/" 2>/dev/null || true
cp "$PROJECT_ROOT/shell/build/third_party/RmlUi/libRmlDebugger.so"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/" 2>/dev/null || true
chmod +x "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/xros-shell"

# Copy assets
mkdir -p "$PROJECT_ROOT/config/includes.chroot/opt/xros/assets"
cp -r "$PROJECT_ROOT/shell/assets/"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/assets/" 2>/dev/null || true

# Build the ISO (requires root)
echo "[3/3] Building ISO image (this may take several minutes)..."
# Full clean so ALL stages (chroot, binary) are rebuilt with latest changes
sudo lb clean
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
