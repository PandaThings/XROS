#!/bin/bash
# Disable screensaver and DPMS
xset s off
xset -dpms
xset s noblank

# Start openbox in the background
openbox &

# Run the XR Environment Python UI
exec python3 /opt/xros/xr_environment.py
