#!/bin/bash
# XROS Build Cleanup Script
# Removes all live-build intermediate files and generated artifacts.
#
# Usage: ./scripts/clean_build.sh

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
echo "  XROS — Build Cleanup"
echo "============================================"
echo ""
echo "  Cleaning live-build state in: $PROJECT_ROOT"
echo ""

sudo lb clean --purge

echo ""
echo "============================================"
echo "  Build environment cleaned successfully."
echo "  You can now run: ./scripts/build_iso.sh"
echo "============================================"
