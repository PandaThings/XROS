# XROS Future Development Roadmap

## Milestone 1 (COMPLETED)
**Scope**: Bootable Debian-based XROS prototype.
- Base OS creation with live-build
- Core XR stack integration (Vulkan, Monado)
- Diagnostic 2D interface

## Milestone 2 (PLANNED)
**Scope**: True 3D spatial shell using OpenXR application.
- Transitioning the UI from a 2D window manager to an immersive 3D OpenXR shell.
- Integrating basic stereoscopic rendering.
- Note: The Python/Tkinter environment will remain available as a diagnostic fallback.

## Milestone 3 (PLANNED)
**Scope**: Wayland spatial compositor for floating windows.
- Replacing X11/Openbox with a Wayland compositor.
- Allowing standard 2D Linux applications to be rendered as floating planes within the XR environment.

## Milestone 4 (PLANNED)
**Scope**: Hardware integration, device passthrough, input systems.
- Optimizing direct hardware rendering for specific HMDs.
- Implementing controller, hand-tracking, and gaze inputs.

## Milestone 5 (FUTURE)
**Scope**: AI integration, world mapping, spatial anchors.
- Persistent spatial memory.
- Advanced environment meshing and AI contextual awareness.
