# OUR XR OS

**OUR XR OS** is a custom Debian-based Operating System built to boot directly into a dedicated XR (Extended Reality) environment.

## 🚀 Overview

OUR XR OS bypasses traditional desktop environments, booting through the Linux kernel and graphics stack straight into an integrated XR runtime (Monado / OpenXR) and custom spatial shell environment.

### Boot Architecture
```text
POWER ON ➔ BOOTLOADER ➔ LINUX KERNEL ➔ CUSTOM DEBIAN OS ➔ SYSTEM SERVICES ➔ GRAPHICS STACK ➔ XR RUNTIME ➔ OUR XR ENVIRONMENT
```

---

## 🛠 Features (Milestone 1)

* **Debian Base (Trixie/amd64):** Minimal reproducible ISO image generated using `live-build`.
* **Graphics Stack:** Embedded Mesa Vulkan drivers and `vulkan-tools`.
* **XR Stack:** Monado XR runtime (`monado-cli`, `monado-service`) & OpenXR Loader (`libopenxr-loader1`).
* **Hardware & Simulation Detection:** Built-in hardware probing utility (`check-xr-status.sh`) with automatic fallback to development/simulation mode when physical XR hardware is absent.
* **Auto-Boot Environment:** Automated boot sequence launching an Openbox X11 session directly into `OUR XR ENVIRONMENT` shell.

---

## 📂 Project Structure

```text
.
├── auto/
│   └── config                       # Live-build auto-configuration parameters
├── config/
│   ├── includes.chroot/             # Filesystem overlays injected into the custom OS
│   │   ├── etc/skel/                # Default user session startup scripts (.bash_profile, .xinitrc)
│   │   ├── opt/xros/                # OUR XR ENVIRONMENT shell application (xr_environment.py)
│   │   └── usr/local/bin/           # Custom system scripts (check-xr-status.sh)
│   └── package-lists/
│       └── xros.list.chroot         # Core system & XR software package list
├── scripts/
│   ├── setup_host.sh                # Install build dependencies on host machine
│   ├── build_iso.sh                 # Build reproducible live ISO image
│   ├── clean_build.sh               # Clean build directory and temporary caches
│   └── run_vm.sh                    # Boot ISO in QEMU virtual machine
└── README.md
```

---

## 💻 Quick Start

### 1. Install Host Dependencies
```bash
./scripts/setup_host.sh
```

### 2. Build the ISO Image
```bash
./scripts/build_iso.sh
```
*Outputs `live-image-amd64.hybrid.iso` upon completion.*

### 3. Test in QEMU Virtual Machine
```bash
./scripts/run_vm.sh
```

---

## 🧹 Cleaning Build Files

To wipe intermediate build stages and cache:
```bash
./scripts/clean_build.sh
```
