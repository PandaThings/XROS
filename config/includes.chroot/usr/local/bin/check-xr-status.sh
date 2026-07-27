#!/bin/bash
# XROS Hardware and Stack Diagnostic Tool
# Probes the status of Vulkan, OpenXR, Monado, and physical XR hardware.

echo "============================================"
echo "          XROS DIAGNOSTIC PROBE             "
echo "============================================"
echo ""

echo "--- VULKAN STATUS ---"
if command -v vulkaninfo &> /dev/null; then
    vulkan_ver=$(vulkaninfo --summary 2>/dev/null | grep -i "Vulkan Instance" || echo "")
    if [ -n "$vulkan_ver" ]; then
        echo "[OK] Vulkan Instance detected:"
        echo "     $vulkan_ver"
    else
        echo "[FAIL] vulkaninfo ran but 'Vulkan Instance' was not found in summary."
    fi
else
    echo "[FAIL] vulkaninfo command not found. Mesa Vulkan stack may be missing."
fi

echo -e "\n--- OPENXR LOADER ---"
if ls /usr/lib/*/libopenxr_loader.so* 1> /dev/null 2>&1; then
    echo "[OK] OpenXR Loader (libopenxr_loader) is installed and available."
else
    echo "[FAIL] OpenXR Loader library not found in /usr/lib/*/."
fi

echo -e "\n--- MONADO RUNTIME ---"
if command -v monado-cli &> /dev/null; then
    echo "[OK] Monado XR runtime is installed."
    echo "     Probe results:"
    monado-cli probe 2>&1 | sed 's/^/     /'
else
    echo "[FAIL] Monado XR runtime not installed (monado-cli missing)."
fi

echo -e "\n--- HARDWARE STATUS ---"
if lsusb | grep -qi "Oculus\|HTC\|Valve\|Sony\|WMR\|Xreal\|Nreal\|Pimax\|Pico\|Lynx"; then
    echo "[OK] Physical XR Hardware detected on USB."
    echo "     System operating in Hardware Mode."
else
    echo "[INFO] No physical XR hardware detected on USB."
    echo "       Development / Simulation mode active."
fi
echo ""
echo "============================================"
