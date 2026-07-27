#!/bin/bash
echo "--- VULKAN STATUS ---"
vulkaninfo --summary 2>/dev/null | grep -i "Vulkan Instance" || echo "Vulkan not detected or error."

echo -e "\n--- MONADO / OPENXR STATUS ---"
if command -v monado-cli &> /dev/null; then
    monado-cli probe 2>&1
else
    echo "Monado XR runtime not installed."
fi

echo -e "\n--- HARDWARE STATUS ---"
if lsusb | grep -qi "Oculus\|HTC\|Valve\|Sony\|WMR"; then
    echo "XR Hardware detected on USB."
else
    echo "No obvious XR hardware detected on USB. Development / simulation mode active."
fi
