# XROS

**Extended Reality Operating System**  
**Aquesa XROS**  
**Status:** Milestone 1 ✅ · Milestone 2 (UI foundation) ✅  
**Last Updated:** July 2026

---

## 1. What Is XROS?

XROS is a custom Linux-based operating system built from scratch. It does not boot into a traditional desktop (no taskbar, no file manager, no browser). Instead, it boots directly into an immersive 3D spatial environment designed as the foundation for an XR (Extended Reality) shell — the kind of environment you would interact with when wearing a VR or AR headset.

The goal: **boot the machine → see a 3D spatial UI → that is the OS.**

---

## 2. High-Level Architecture

```
POWER ON
   │
   ▼
GRUB Bootloader
   │  (selects the live image to boot)
   ▼
Linux Kernel (Debian Trixie / amd64)
   │  (hardware initialisation, drivers)
   ▼
systemd (init system)
   │  (starts system services in order)
   ▼
getty / autologin (logs in as the 'user' account automatically)
   │
   ▼
.bash_profile → calls startx
   │  (starts the X11 display server)
   ▼
X11 + Openbox (window manager, runs in background as safety net)
   │
   ▼
.xinitrc → launches xros-shell
   │  (our custom C++ spatial shell)
   ▼
XROS Spatial Shell (C++ / bgfx / RmlUi)
   │  (renders 3D grid + UI panels)
   └──► If shell crashes → Python fallback UI shows crash log
```

---

## 3. Repository Structure

```
XROS/
├── auto/
│   └── config                    # live-build auto-configuration
├── config/
│   ├── includes.chroot/          # Files injected into the OS image
│   │   ├── etc/skel/
│   │   │   ├── .bash_profile     # Auto-runs startx on login
│   │   │   └── .xinitrc          # Launches xros-shell via X11
│   │   ├── opt/xros/
│   │   │   ├── shell/            # Compiled C++ shell binary + libs
│   │   │   └── xr_environment.py # Python fallback / crash viewer
│   │   └── usr/local/bin/
│   │       └── check-xr-status.sh
│   └── package-lists/
│       └── xros.list.chroot      # All packages installed in the OS
├── shell/                        # C++ shell source code (compiled on host)
│   ├── CMakeLists.txt
│   ├── src/
│   │   ├── main.cpp
│   │   ├── xros_shell.cpp/.h     # Main shell class, event loop
│   │   ├── render/
│   │   │   └── render_manager.cpp/.h   # bgfx wrapper
│   │   ├── scene/
│   │   │   ├── scene_manager.cpp/.h    # 3D scene graph
│   │   │   ├── grid_floor.cpp/.h       # The perspective 3D grid
│   │   │   └── spatial_panel.cpp/.h    # Floating UI panels
│   │   ├── ui/
│   │   │   ├── ui_manager.cpp/.h       # UI coordinator
│   │   │   └── rmlui_render_interface  # RmlUi to bgfx bridge
│   │   ├── xr/
│   │   │   └── xr_session.cpp/.h       # OpenXR session manager
│   │   └── input/
│   │       └── input_manager.cpp/.h    # Keyboard/mouse input
│   └── third_party/
│       ├── bgfx/      # Graphics rendering engine
│       ├── RmlUi/     # HTML/CSS UI engine
│       ├── glm/       # Math library (vectors, matrices)
│       └── ...
├── scripts/
│   ├── setup_host.sh     # Install build tools on your dev machine
│   ├── build_iso.sh      # Compile shell + assemble ISO
│   ├── run_vm.sh         # Boot ISO in QEMU VM
│   └── clean_build.sh    # Wipe build artifacts
└── docs/
    ├── KT.md             # This document
    ├── roadmap.md
    └── architecture.md
```

---

## 4. Technology Stack

| Layer | Technology | Purpose |
|---|---|---|
| OS Base | Debian Trixie (amd64) | Linux foundation, package ecosystem |
| ISO Builder | live-build | Creates the bootable .iso image |
| Display Server | X11 (Xorg) | Creates a display for the shell to render into |
| Window Manager | Openbox | Background safety net (not user-visible) |
| Shell Language | C++ (C++20) | Performance-critical spatial shell |
| Build System | CMake | Compiles the C++ shell |
| Graphics Engine | bgfx | Cross-platform GPU rendering (OpenGL/Vulkan) |
| UI Engine | RmlUi | HTML+CSS floating panel rendering |
| Math Library | GLM | 3D vectors, matrices, transforms |
| Window/Input | SDL2 | Creates the OS window, captures input |
| XR Runtime | OpenXR / Monado | VR/AR headset communication |
| Fallback UI | Python 3 + Tkinter | Diagnostic viewer if C++ shell crashes |

---

## 5. Milestone 1 — Bootable Prototype

**Goal:** Get a custom Linux ISO that boots and shows something.

### What was built

- Configured live-build to create a minimal Debian Trixie ISO.
- Wrote `config/package-lists/xros.list.chroot` — the list of every package installed in the OS (Mesa graphics, Vulkan drivers, Monado XR runtime, Python3, SDL2, etc.).
- Wrote `.bash_profile` — runs when the user logs in. Calls `startx` to launch X11.
- Wrote `.xinitrc` — the script X11 runs. Starts the shell.
- Wrote `xr_environment.py` — a Python/Tkinter app that shows a full-screen XR diagnostic UI.
- Wrote `check-xr-status.sh` — probes whether real XR hardware is connected, outputs a status report.
- Wrote `scripts/build_iso.sh` — runs live-build to produce the `.iso` file.
- Wrote `scripts/run_vm.sh` — boots the ISO in QEMU for testing.

### How live-build works

`live-build` is a Debian tool that constructs a bootable Linux system from a recipe. It reads:

- `auto/config` — what Debian release, architecture, boot options.
- `config/package-lists/*.list.chroot` — which apt packages to install.
- `config/includes.chroot/` — files to copy directly into the OS filesystem.

Running `lb build` produces `live-image-amd64.hybrid.iso`.

---

## 6. Milestone 2 — C++ Spatial Shell

**Goal:** Replace the Python diagnostic UI with a real C++ application that renders a 3D spatial environment.

### Why C++?

Python + Tkinter is a 2D window application. It cannot efficiently render 3D graphics at 60fps or talk to VR headsets via OpenXR. A compiled C++ application using a GPU library is required.

---

### 6.1 The Shell Application

The shell is a standalone C++ application compiled on the developer's host machine, then copied into the ISO at build time.

```bash
cd shell/build
cmake ..
make -j$(nproc)
# Produces: shell/build/xros-shell
```

The `build_iso.sh` script automatically:
1. Compiles the C++ shell.
2. Copies the binary and its shared libraries into `config/includes.chroot/opt/xros/shell/`.
3. Runs `lb build` to assemble the ISO.

---

### 6.2 Boot Sequence (Detailed)

1. QEMU/machine powers on, GRUB loads the kernel.
2. Linux boots, `systemd` starts services.
3. `getty` auto-logs in as the `user` account.
4. `.bash_profile` runs → calls `startx`.
5. X11 starts, reads `.xinitrc`.
6. `.xinitrc` sets `LIBGL_ALWAYS_SOFTWARE=1` (forces software OpenGL in VM), sets `LD_LIBRARY_PATH` to point to the shell's bundled libraries, then runs `/opt/xros/shell/xros-shell`.
7. The C++ shell takes over the entire display.
8. If the shell exits with a non-zero code, `.xinitrc` launches `xr_environment.py` which reads `/tmp/xros_shell.log` and shows a diagnostic screen.

---

### 6.3 Code Walk-Through

#### `main.cpp`
Entry point. Creates a `ShellConfig` (window size, fullscreen flag) and calls `XROSShell::run()`.

#### `xros_shell.cpp` — The Main Class

- `initSubsystems()` — initialises every subsystem in order:
  `SDL → RenderManager → XRSession → InputManager → SceneManager → UIManager`

- `mainLoop()` — the 60fps game loop:
  1. Poll input events.
  2. Update the scene (animations, state).
  3. Push the live clock string into the status panel.
  4. Call `RenderManager::beginFrame()`.
  5. Build camera matrices (view + projection).
  6. Render the 3D scene.
  7. Render the UI overlay.
  8. Call `RenderManager::endFrame()` — submits all draw calls to the GPU.

- `shutdown()` — tears everything down in reverse order.

---

#### `render/render_manager.cpp` — GPU Abstraction

Wraps bgfx. Key responsibilities:

- `init()` — creates an SDL window, explicitly creates an OpenGL context via SDL, passes the native X11 window handle and OpenGL context to bgfx. Forces `bgfx::RendererType::OpenGL` to avoid the Vulkan loader crash on software renderers.
- Manages two bgfx **views**: `VIEW_3D` (the grid) and `VIEW_UI` (the overlay).
- `loadShaderPair()` — loads compiled GLSL or SPIR-V shaders depending on the active renderer.
- `beginFrame()` / `endFrame()` — wraps the per-frame bgfx calls.

**Why OpenGL is forced:** The software Vulkan driver (`lavapipe`) in QEMU has a bug that causes a hard abort. We force OpenGL with `llvmpipe` (the software OpenGL driver) which works reliably in virtual machines.

---

#### `scene/scene_manager.cpp` — 3D Scene

Owns and updates two 3D objects: the `GridFloor` and the `SpatialPanel`.

---

#### `scene/grid_floor.cpp` — The 3D Grid

Generates a perspective grid of line vertices on the GPU. The grid gives the spatial/VR feel. Drawn using the basic vertex+fragment shader pair.

---

#### `scene/spatial_panel.cpp` — The XROS Home UI

Renders the XROS Home UI using `bgfx::dbgTextPrintf` (bgfx's built-in ASCII debug text renderer):

- **Top bar** — XROS branding + live clock (updates every second).
- **Logo block** — XROS name and version.
- **Status panel** — Shell/Renderer/XR mode status with colour coding.
- **Quick Settings panel** — keyboard shortcuts.
- **Bottom bar** — Aquesa XROS branding.

In Milestone 3, this will be replaced by real RmlUi HTML/CSS rendering.

---

#### `xr/xr_session.cpp` — OpenXR Integration

Attempts to connect to an OpenXR runtime (Monado). Behaviour:

- If `LIBGL_ALWAYS_SOFTWARE=1` is set (VM/QEMU detected), it immediately skips the OpenXR probe and sets mode to `SIMULATION`. This avoids the Vulkan loader crash.
- On real hardware with a headset connected, it would connect to Monado and enable stereoscopic rendering.

---

#### `ui/ui_manager.cpp` — UI Coordinator

Currently a stub. Manages the diagnostic overlay (FPS, draw calls, GPU memory) toggled by pressing F1. Will manage full RmlUi document loading in Milestone 3.

---

#### `input/input_manager.cpp` — Input

Polls SDL events, maps them to abstract `InputEvent` actions (`Quit`, `ToggleDiagnostics`), and dispatches to registered listeners.

---

### 6.4 Shaders

Two GLSL shaders are compiled at build time into C header files via the `shaderc` + `bin2c` tools (both part of bgfx):

- `vs_basic.glsl` — Vertex shader. Takes a vertex position and colour, multiplies by the viewProjection matrix, passes colour to the fragment shader.
- `fs_basic.glsl` — Fragment shader. Outputs the interpolated colour.

At runtime, `RenderManager::loadShaderPair()` uploads them to the GPU as bgfx shader handles.

---

### 6.5 The Critical Bug Fixed During Development

**Problem:** bgfx on Linux requires `<bx/platform.h>` to be explicitly included so that the `BX_PLATFORM_LINUX` macro is defined. Without this include, the macro evaluates to `0`, the entire platform-detection block is silently skipped, and bgfx never receives the X11 window handle. It tries to render to a null pointer and fails with no useful error message.

**Fix:** Added `#include <bx/platform.h>` to `render_manager.cpp`.

**Lesson:** bgfx platform macros are NOT automatically set by the bgfx main headers. The platform header must be explicitly included first.

---

## 7. How to Build and Run

### First time setup
```bash
./scripts/setup_host.sh
```

### Build the ISO
```bash
sudo chown -R $USER:$USER .build
./scripts/build_iso.sh
```

### Test in VM
```bash
./scripts/run_vm.sh
```

### Test the shell directly on the host (fast iteration, no ISO needed)
```bash
cd shell/build
cmake ..
make -j$(nproc)
LIBGL_ALWAYS_SOFTWARE=1 ./xros-shell
```

### Clean build artifacts
```bash
./scripts/clean_build.sh
```

---

## 8. Current UI Layout

When the ISO boots and the C++ shell launches successfully:

```
XROS  |  Spatial OS  |                              14:32:01
 +---------------------------+   +---------------------------+
 |                           |   |   STATUS                  |
 |    X  R  O  S             |   |---------------------------|
 |    Spatial Shell  v0.2    |   |  Shell    : RUNNING       |
 |                           |   |  Renderer : OpenGL        |
 +---------------------------+   |  XR Mode  : SIMULATION    |
                                 +---------------------------+
                                 +---------------------------+
                                 |   QUICK SETTINGS          |
        [3D perspective grid]    |---------------------------|
                                 |  [F1] Toggle Diagnostics  |
                                 |  [ESC] Exit Shell         |
                                 +---------------------------+
 XROS  |  Aquesa XROS  |  Press F1 for diagnostics
```

---

## 9. What Remains (Next Milestones)

| Item | Milestone | Notes |
|---|---|---|
| Real RmlUi HTML/CSS UI | M3 | Proper styled panels, fonts, icons |
| GRUB custom splash | M3 | Remove Debian branding from boot screen |
| True stereoscopic rendering | M3 | Requires OpenXR runtime + headset |
| Wayland compositor | M3 | Replace X11/Openbox |
| Controller / hand tracking input | M4 | |
| AI integration, spatial anchors | M5 | |

---

## 10. Key Commands Reference

| Command | Purpose |
|---|---|
| `./scripts/build_iso.sh` | Full build: compiles C++ shell and creates ISO |
| `./scripts/run_vm.sh` | Boots ISO in QEMU |
| `./scripts/clean_build.sh` | Wipes `.build/` and cached stages |
| `cd shell/build && make -j$(nproc)` | Recompile shell only (fast iteration) |
| `LIBGL_ALWAYS_SOFTWARE=1 ./shell/build/xros-shell` | Run shell directly on host |
| `cat /tmp/xros_shell.log` | Read the shell output log from the VM |
