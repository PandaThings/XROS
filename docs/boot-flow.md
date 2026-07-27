# XROS Boot Flow

## Full Boot Chain

1. **BIOS / UEFI**: Hardware initialization.
2. **ISOLINUX / GRUB**: Bootloader execution from the ISO.
3. **Linux Kernel**: Core OS initialization.
4. **initrd (Initial RAM Disk)**: Loads necessary modules and the `live-boot` scripts.
5. **live-boot**: Discovers the live media and mounts the SquashFS image.
6. **systemd**: The init system takes over, starting background services.
7. **getty auto-login**: systemd spawns a getty on TTY1 configured for automatic login of the default user.
8. **.bash_profile**: The user's profile script executes.
9. **startx**: Triggered by `.bash_profile` if on TTY1, initializing the X11 server.
10. **.xinitrc**: Executed by X11 initialization.
11. **Openbox + xr_environment.py**: Window manager and the XROS Python UI launch.

## Stage Details

- **Auto-login**: Driven by the `live-config` package, which configures `getty` to log in the default live user without a password prompt.
- **X11 Auto-start**: A guard snippet in `~/.bash_profile` checks if the current terminal is `/dev/tty1`. If so, it invokes `startx`.
- **XROS Environment Launch**: `~/.xinitrc` contains the execution chain. It first sets background parameters, then launches `openbox-session &`, and finally `exec python3 /opt/xros/xr_environment.py`.

## Failure Scenarios and Diagnostics

- **Stuck at TTY Login**: If auto-login fails, check the `live-config` logs or verify the user configuration in the live build overlay.
- **X11 Fails to Start**: If you end up at a command prompt instead of the GUI, check `/var/log/Xorg.0.log` or run `startx` manually to view output.
- **Environment UI Crash**: If X starts but goes to a blank screen, `xr_environment.py` may have crashed. Check standard output/error if logged, or run the script manually from a terminal to see tracebacks.
