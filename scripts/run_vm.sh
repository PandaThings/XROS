#!/bin/bash
ISO_FILE="live-image-amd64.hybrid.iso"
if [ ! -f "$ISO_FILE" ]; then
    echo "ISO file $ISO_FILE not found! Did you build it?"
    exit 1
fi
qemu-system-x86_64 -m 4096 -cdrom "$ISO_FILE" -boot d -vga std -device virtio-rng-pci
