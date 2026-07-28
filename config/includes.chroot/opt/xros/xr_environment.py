#!/usr/bin/env python3
import tkinter as tk
import subprocess
import os
from datetime import datetime

LOG_DIR = "/var/log/xros"
LOG_FILE = os.path.join(LOG_DIR, "environment.log")
SHELL_LOG = "/tmp/xros_shell.log"
XROS_VERSION = "0.1.0"

def log_message(msg):
    try:
        os.makedirs(LOG_DIR, exist_ok=True)
        with open(LOG_FILE, "a") as f:
            timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            f.write(f"[{timestamp}] {msg}\n")
    except Exception as e:
        print(f"Failed to log message: {e}")

def get_shell_crash_log():
    """Read the xros-shell crash log if it exists."""
    if os.path.exists(SHELL_LOG):
        try:
            with open(SHELL_LOG, "r") as f:
                return f.read()
        except Exception as e:
            return f"Could not read shell log: {e}"
    return None

def get_xr_status():
    log_message("Probing XR status via check-xr-status.sh...")
    try:
        result = subprocess.run(['/usr/local/bin/check-xr-status.sh'],
                                capture_output=True, text=True, check=False)
        log_message("Status probe completed.")
        return result.stdout
    except Exception as e:
        err_msg = f"Error retrieving status: {e}"
        log_message(err_msg)
        return err_msg

class XROSEnv(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("XROS")
        self.attributes('-fullscreen', True)
        self.configure(bg='black')
        self.bind("<Escape>", self.exit_fullscreen)

        # Check if the C++ shell crashed and left a log
        crash_log = get_shell_crash_log()

        if crash_log:
            # ---- CRASH LOG MODE: show the error prominently ----
            self.configure(bg='#1a0000')

            tk.Label(self, text="XROS SHELL CRASHED",
                     font=("Helvetica", 36, "bold"), fg="#ff3333", bg='#1a0000').pack(pady=15)

            tk.Label(self,
                     text="The C++ shell failed to start. Crash log below (share a screenshot):",
                     font=("Helvetica", 14), fg="yellow", bg='#1a0000').pack(pady=5)

            # Big scrollable crash log
            frame = tk.Frame(self, bg='#1a0000')
            frame.pack(fill=tk.BOTH, expand=True, padx=20, pady=10)

            scrollbar = tk.Scrollbar(frame)
            scrollbar.pack(side=tk.RIGHT, fill=tk.Y)

            log_box = tk.Text(frame,
                              font=("Courier", 13), bg='#000', fg='#ff6666',
                              yscrollcommand=scrollbar.set,
                              wrap=tk.WORD)
            log_box.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
            scrollbar.config(command=log_box.yview)

            log_box.insert(tk.END, crash_log)
            log_box.see(tk.END)  # scroll to end to show last error

            tk.Label(self,
                     text="[SCREENSHOT THIS SCREEN AND SHARE WITH ANTIGRAVITY]",
                     font=("Helvetica", 12, "bold"), fg="white", bg='#1a0000').pack(pady=5)

            tk.Button(self, text="EXIT (ESC)", font=("Helvetica", 14),
                      command=self.destroy, bg="#440000", fg="white").pack(pady=10)

            log_message("Displaying xros-shell crash log.")

        else:
            # ---- NORMAL MODE: XR diagnostics ----
            tk.Label(self, text="XROS",
                     font=("Helvetica", 48, "bold"), fg="cyan", bg="black").pack(pady=30)

            tk.Label(self, text=f"Version {XROS_VERSION}",
                     font=("Courier", 12), fg="gray", bg="black").pack()

            self.subtitle = tk.Label(self, text="INITIALIZING XR ENVIRONMENT...",
                                     font=("Helvetica", 24), fg="white", bg="black")
            self.subtitle.pack(pady=20)

            self.status_text = tk.Text(self, font=("Courier", 14),
                                       bg="#111", fg="#0f0", height=24, width=90)
            self.status_text.pack(pady=20)
            self.status_text.insert(tk.END, "Detecting system capabilities...\n\n")

            tk.Button(self, text="EXIT (Dev Mode / ESC)",
                      font=("Helvetica", 14), command=self.destroy,
                      bg="#333", fg="white").pack(side=tk.BOTTOM, pady=30)

            log_message("XROS Environment starting up (no shell crash log found).")
            self.after(1000, self.update_status)

    def exit_fullscreen(self, event=None):
        log_message("Exit requested via ESC key.")
        self.destroy()

    def update_status(self):
        status = get_xr_status()
        self.status_text.delete(1.0, tk.END)
        self.status_text.insert(tk.END, status)
        self.status_text.see(tk.END)

        if "[FAIL]" in status or "Error" in status:
            self.subtitle.config(text="XR ENVIRONMENT DIAGNOSTICS: WARNINGS DETECTED", fg="yellow")
        else:
            self.subtitle.config(text="XR ENVIRONMENT ACTIVE", fg="lime green")

if __name__ == "__main__":
    app = XROSEnv()
    app.mainloop()
