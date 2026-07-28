#!/bin/bash
# Disable screensaver and DPMS
xset s off
xset -dpms
xset s noblank

# Start openbox in the background
openbox &

# Force software rendering for QEMU/virtual environments
export LIBGL_ALWAYS_SOFTWARE=1
export LIBGL_DEBUG=verbose
export MESA_DEBUG=1
export LD_LIBRARY_PATH=/opt/xros/shell:$LD_LIBRARY_PATH

# Write fresh diagnostic header to log
LOG=/tmp/xros_shell.log
{
    echo "=== XROS Shell Launch ==="
    echo "Date: $(date)"
    echo ""
    echo "--- Environment ---"
    echo "LIBGL_ALWAYS_SOFTWARE=$LIBGL_ALWAYS_SOFTWARE"
    echo "LD_LIBRARY_PATH=$LD_LIBRARY_PATH"
    echo "DISPLAY=$DISPLAY"
    echo ""
    echo "--- Binary ---"
    ls -la /opt/xros/shell/xros-shell 2>&1
    echo ""
    echo "--- Libraries in /opt/xros/shell ---"
    ls -la /opt/xros/shell/*.so* 2>&1
    echo ""
    echo "--- ldd xros-shell ---"
    ldd /opt/xros/shell/xros-shell 2>&1
    echo ""
    echo "--- glxinfo (first 15 lines) ---"
    glxinfo 2>&1 | head -15 || echo "glxinfo not found"
    echo ""
    echo "--- vulkaninfo (summary) ---"
    vulkaninfo --summary 2>&1 || echo "vulkaninfo not found"
    echo ""
    echo "--- Launching xros-shell now ---"
} > "$LOG"

# Launch XROS Spatial Shell — all output appended to log
/opt/xros/shell/xros-shell >> "$LOG" 2>&1
SHELL_EXIT=$?

echo "" >> "$LOG"
echo "=== Shell exited with code: $SHELL_EXIT ===" >> "$LOG"

# Always fall through to Python (which will show crash log if SHELL_EXIT != 0)
exec /usr/bin/python3 /opt/xros/xr_environment.py
