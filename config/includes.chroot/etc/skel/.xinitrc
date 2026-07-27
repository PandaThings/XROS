#!/bin/bash
# Disable screensaver and DPMS
xset s off
xset -dpms
xset s noblank

# Start openbox in the background
openbox &

# Launch XROS Spatial Shell
/opt/xros/shell/xros-shell >> /var/log/xros/shell.log 2>&1

# Fallback to Python diagnostic UI if it fails
if [ $? -ne 0 ]; then
    echo "XROS Shell exited with an error. Launching Python diagnostic fallback..." >> /var/log/xros/shell.log
    exec /usr/bin/python3 /opt/xros/xr_environment.py
fi
