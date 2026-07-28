#!/bin/bash
# XROS VM Launch Script
# Boots the generated XROS ISO in a QEMU virtual machine.
#
# Usage: ./scripts/run_vm.sh
# Prerequisites: Build the ISO first with ./scripts/build_iso.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
ISO_FILE="$PROJECT_ROOT/live-image-amd64.hybrid.iso"

if [ ! -f "$ISO_FILE" ]; then
    echo "ERROR: ISO file not found: $ISO_FILE"
    echo "Run ./scripts/build_iso.sh first."
    exit 1
fi

echo "============================================"
echo "  XROS — VM Launch"
echo "============================================"
echo ""
echo "  ISO: $ISO_FILE"

# Build QEMU arguments
QEMU_ARGS=(
    -m 4096
    -smp 2
    -cdrom "$ISO_FILE"
    -boot d
    -vga std
    -device virtio-rng-pci
    -serial file:/tmp/qemu_serial.log
)

# Auto-detect KVM availability
if [ -r /dev/kvm ] && [ -w /dev/kvm ]; then
    echo "  KVM: enabled (hardware acceleration)"
    QEMU_ARGS+=(-enable-kvm -cpu host)
else
    echo "  KVM: not available (software emulation)"
fi

echo ""
echo "  Launching QEMU..."
echo "  Press Ctrl+Alt+G to release mouse grab."
echo "============================================"
echo ""

qemu-system-x86_64 "${QEMU_ARGS[@]}"
