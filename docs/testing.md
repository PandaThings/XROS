# XROS Testing Procedures

## Test Cases

### Test 1: Clean Build
- **Action**: Run `sudo ./clean_build.sh` followed by `sudo ./build_iso.sh`.
- **Verify**: Confirm the resulting ISO exists in the root directory and is >500MB.

### Test 2: QEMU Boot
- **Action**: Execute `./run_vm.sh`.
- **Verify**: The kernel boots, systemd initializes, auto-login completes, and the full-screen XROS environment launches successfully.

### Test 3: Vulkan
- **Action**: Inside the running system or via terminal, run `vulkaninfo --summary`.
- **Verify**: The command succeeds and reports an instance version (e.g., 1.4.309).

### Test 4: OpenXR
- **Action**: Run `dpkg -l | grep libopenxr-loader1`.
- **Verify**: The package is installed and the loader is available to the system.

### Test 5: Monado
- **Action**: Run `monado-cli probe`.
- **Verify**: The CLI executes without segment faults, reporting available or simulated devices.

### Test 6: Hardware Detection
- **Action**: Run `/usr/local/bin/check-xr-status.sh` inside the VM.
- **Verify**: The script reports "Development / Simulation mode active" in QEMU. On real hardware, it should identify the attached USB HMD.

### Test 7: Reboot
- **Action**: Issue a `reboot` command.
- **Verify**: The system restarts and automatically drops back into the XROS environment.

### Test 8: Shutdown
- **Action**: Issue a `poweroff` command or use the VM shutdown controls.
- **Verify**: The system performs a clean shutdown sequence without hanging.
