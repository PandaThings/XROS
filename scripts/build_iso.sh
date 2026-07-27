#!/bin/bash
set -e
# Ensure clean state if needed (optional, could just run clean script first)
# Run live-build configuration
lb config
# Build the ISO (requires root)
sudo lb build
