#!/bin/bash
# XROS Orange Pi 5 (ARM64 / aarch64) Image Build & Flash Script
# Configures live-build for ARM64 architecture, cross-compiles XROS Shell,
# and generates the bootable image for Orange Pi 5 / RK3588S.

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

cd "$PROJECT_ROOT"

echo "============================================"
echo "  XROS — Orange Pi 5 (ARM64) Build"
echo "============================================"
echo ""
echo "  Target:    Orange Pi 5 (RK3588S / aarch64)"
echo "  Started:   $(date)"
echo ""

# 1. Install ARM64 dependencies if missing
echo "[1/4] Checking ARM64 cross-compilation dependencies..."
sudo dpkg --add-architecture arm64 2>/dev/null || true
sudo apt-get update
sudo apt-get install -y \
    qemu-user-static \
    binfmt-support \
    gcc-aarch64-linux-gnu \
    g++-aarch64-linux-gnu \
    libsdl2-dev:arm64 \
    libfreetype6-dev:arm64 \
    libopenxr-dev:arm64 \
    libglm-dev \
    pkg-config

# 2. Configure live-build for ARM64
echo "[2/4] Configuring live-build for ARM64 architecture..."
sudo lb config noauto \
    --distribution trixie \
    --architecture arm64 \
    --archive-areas "main contrib non-free non-free-firmware" \
    --bootappend-live "boot=live components quiet splash console=tty3 loglevel=0 vt.global_cursor_default=0 logo.nologo" \
    --iso-volume "XROS_ARM64"

# 3. Cross-compile XROS Shell for ARM64
echo "[3/4] Cross-compiling XROS Shell for ARM64 (aarch64)..."
$SCRIPT_DIR/build_shell.sh arm64

mkdir -p "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell"
cp "$PROJECT_ROOT/shell/build_arm64/xros-shell" "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/"
cp "$PROJECT_ROOT/shell/build_arm64/third_party/RmlUi/libRmlCore.so"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/" 2>/dev/null || true
cp "$PROJECT_ROOT/shell/build_arm64/third_party/RmlUi/libRmlDebugger.so"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/" 2>/dev/null || true
chmod +x "$PROJECT_ROOT/config/includes.chroot/opt/xros/shell/xros-shell"

mkdir -p "$PROJECT_ROOT/config/includes.chroot/opt/xros/assets"
cp -r "$PROJECT_ROOT/shell/assets/"* "$PROJECT_ROOT/config/includes.chroot/opt/xros/assets/" 2>/dev/null || true

# 4. Build ARM64 Image
echo "[4/4] Building ARM64 boot image..."
sudo lb clean
sudo lb build

echo ""
echo "============================================"
echo "  ARM64 Build completed: $(date)"
echo "============================================"
IMAGE_FILE=$(ls "$PROJECT_ROOT"/live-image-arm64*.iso "$PROJECT_ROOT"/live-image-arm64*.img 2>/dev/null | head -1 || true)
if [ -n "$IMAGE_FILE" ]; then
    echo "  ARM64 Image: $IMAGE_FILE"
    echo "  Flash to SSD with:"
    echo "    sudo umount /dev/sdb1 2>/dev/null || true"
    echo "    sudo dd if=$IMAGE_FILE of=/dev/sdb bs=4M status=progress conv=fsync && sudo sync"
    echo "============================================"
else
    echo "  Image generated. Flash to SSD /dev/sdb."
fi
