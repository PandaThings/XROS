# XROS XR Software Stack

## Stack Diagram

```text
Mesa  -->  Vulkan  -->  OpenXR Loader  -->  Monado  -->  XROS Environment
```

## Vulkan
- **Role**: Provides a modern, low-overhead GPU abstraction for compute and graphics rendering.
- **Verification**: Run `vulkaninfo --summary` to verify that a Vulkan instance is available and to check the driver version (e.g., Mesa 1.4.x).

## OpenXR
- **Role**: Provides a standard API for XR runtimes and applications, decoupling hardware implementation from software logic.
- **Loader**: The OpenXR loader (`libopenxr-loader1`) acts as a dispatcher, forwarding API calls from an OpenXR application to the active OpenXR runtime defined by the system environment.

## Monado
- **Role**: An open-source OpenXR runtime that handles device drivers, spatial tracking, and frame compositing.
- **Supported Hardware**: Discovered via `monado-cli probe`. Devices can include Oculus Rift S, HTC Vive, Valve Index, PSVR, WMR, Xreal Air, and various generic trackers.

## Hardware Detection
- **Mechanism**: The `/usr/local/bin/check-xr-status.sh` script probes the system for Vulkan tools, runs the Monado probe, and queries USB devices using `lsusb` to match known HMD vendor IDs.

## Development / Simulation Mode
- When no actual XR hardware is present, Monado falls back to a simulated device.
- **Simulated HMD**: Presents a virtual headset to the OpenXR stack.
- **View Count**: Provides a standard 2-view (stereo) output configuration.
- **Status Distinction**: Missing hardware is considered a non-fatal development condition, allowing UI and application testing to continue smoothly, as opposed to fatal errors like missing Vulkan support.
