# XROS Architecture

## High-Level Architecture Diagram

```text
+-------------------------------------------------------------+
|                     XROS Environment                        |
|             (Python3/Tkinter Diagnostic UI)                 |
+-------------------------------------------------------------+
|                     XR Status Detection                     |
|                 (check-xr-status.sh script)                 |
+-------------------------------------------------------------+
|                           Monado                            |
|                  (OpenXR Runtime / Server)                  |
+-------------------------------------------------------------+
|                        OpenXR Loader                        |
|                     (libopenxr-loader1)                     |
+-------------------------------------------------------------+
|                        Mesa / Vulkan                        |
|                  (Graphics & Compute API)                   |
+-------------------------------------------------------------+
|                        Linux Kernel                         |
|                     (Debian Trixie Base)                    |
+-------------------------------------------------------------+
```

## Component Descriptions

- **Linux Kernel (Debian Trixie Base)**: The core operating system providing device drivers and core services. Based on the Debian Trixie (amd64) live-build base.
- **Mesa / Vulkan**: The graphics stack. Vulkan provides the low-overhead graphics and compute API required for modern XR runtimes.
- **OpenXR Loader**: The intermediate layer (`libopenxr-loader1`) that routes OpenXR applications to the active OpenXR runtime.
- **Monado**: The open-source OpenXR runtime. It handles device tracking, compositing, and rendering for XR hardware.
- **XR Status Detection**: Custom diagnostic scripts (`check-xr-status.sh`) that probe Vulkan capabilities, Monado status, and attached USB hardware to determine system readiness.
- **XROS Environment**: The currently implemented Python3/Tkinter full-screen application (`/opt/xros/xr_environment.py`) providing a 2D diagnostic UI for the prototype phase.

## Live-Build Overlay Mechanism

The OS is constructed using Debian's `live-build` tool. The custom files and configurations are placed in the `config/includes.chroot/` directory in the build workspace. During the ISO build process, this directory is mapped directly to the root (`/`) of the generated filesystem. This mechanism is used to inject custom scripts, configurations (`.bash_profile`, `.xinitrc`), and the XROS application into the system.

## Current Limitations

- **Display Protocol**: Currently utilizes X11 instead of Wayland.
- **Environment**: Features a 2D diagnostic UI rather than a true 3D spatial interface.
- **Runtime**: Operates in simulated fallback mode when specific hardware isn't detected or passthrough isn't configured.

## Future Architecture Direction

- **Display Protocol**: Transition to a Wayland compositor tailored for XR.
- **Environment**: Development of an OpenXR spatial shell for true 3D interactions and floating application windows.
