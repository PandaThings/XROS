#!/bin/bash
# XROS session startup
# Runs inside X11 (startx) on boot.

# Disable screensaver and DPMS
xset s off
xset -dpms
xset s noblank

# Start window manager in background (used only as a safety net)
openbox &

# Software rendering for virtual environments (QEMU/VM)
export LIBGL_ALWAYS_SOFTWARE=1
export LD_LIBRARY_PATH=/opt/xros/shell:$LD_LIBRARY_PATH

# Launch XROS Spatial Shell — output captured for crash detection
LOG=/tmp/xros_shell.log
/opt/xros/shell/xros-shell > "$LOG" 2>&1
SHELL_EXIT=$?

echo "" >> "$LOG"
echo "=== Shell exited with code: $SHELL_EXIT ===" >> "$LOG"

# Fall through to Python diagnostic UI (shows crash log if shell failed)
exec /usr/bin/python3 /opt/xros/xr_environment.py
