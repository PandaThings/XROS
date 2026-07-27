# XROS Build Documentation

## Prerequisites

- Compatible host OS: Debian Trixie (or a closely compatible Debian-based distribution)
- Privileges: `sudo` access required for build scripts
- Network: Active internet connection for downloading packages
- Required Disk Space:
  - ~5GB for the build environment and caching
  - ~1.1GB for the final generated ISO

## Step-by-Step Build Instructions

1. **Prepare Host Environment**: Run `./setup_host.sh` to install essential build dependencies (`live-build`, etc.).
2. **Configure Build**: Ensure the `config/` directory is properly set up with desired packages and includes.
3. **Build the ISO**: Run `sudo ./build_iso.sh`. This process will take some time depending on your network and disk speed.
4. **Locate Output**: The finished bootable image will be generated as an ISO file (e.g., `live-image-amd64.hybrid.iso`) in the project root.

## How Live-Build Works

1. **debootstrap**: Fetches the base Debian packages and constructs a minimal root filesystem.
2. **chroot**: Chroots into the new filesystem to configure it.
3. **package install**: Installs all requested packages defined in the configuration.
4. **overlay**: Copies files from `config/includes.chroot/` over the generated filesystem root.
5. **squashfs**: Compresses the final filesystem into a read-only SquashFS image.
6. **ISO**: Bundles the kernel, initrd, SquashFS, and a bootloader (ISOLINUX/GRUB) into a bootable hybrid ISO.

## Troubleshooting

- **Stale Cache**: If previous build attempts fail or you want a completely fresh state, run `sudo ./clean_build.sh` to wipe caches and intermediate stages.
- **Package Not Found**: Ensure you are using the correct distribution code names (Trixie) and that the packages exist in the repositories.
- **Permission Errors**: The build scripts modify root-owned files and require `sudo`. Ensure you run scripts with elevated privileges.
- **Clean Rebuild Procedure**: Always run `./clean_build.sh` before running `./build_iso.sh` if you encounter strange inconsistencies.
