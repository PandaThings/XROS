#!/usr/bin/env python3
import tkinter as tk
import subprocess
import os
from datetime import datetime

LOG_DIR = "/var/log/xros"
LOG_FILE = os.path.join(LOG_DIR, "environment.log")
XROS_VERSION = "0.1.0"

def log_message(msg):
    # Ensure log directory exists
    try:
        os.makedirs(LOG_DIR, exist_ok=True)
        with open(LOG_FILE, "a") as f:
            timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            f.write(f"[{timestamp}] {msg}\n")
    except Exception as e:
        print(f"Failed to log message: {e}")

def get_xr_status():
    log_message("Probing XR status via check-xr-status.sh...")
    try:
        result = subprocess.run(['/usr/local/bin/check-xr-status.sh'], 
                                capture_output=True, text=True, check=False)
        if result.returncode != 0:
            log_message(f"Status script returned non-zero exit code: {result.returncode}")
            log_message(f"Stderr: {result.stderr}")
        log_message("Status probe completed successfully.")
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
        
        # Key bindings
        self.bind("<Escape>", self.exit_fullscreen)

        # Title Label
        title = tk.Label(self, text="XROS", font=("Helvetica", 48, "bold"), fg="cyan", bg="black")
        title.pack(pady=30)
        
        # Version Label
        version_label = tk.Label(self, text=f"Version {XROS_VERSION}", font=("Courier", 12), fg="gray", bg="black")
        version_label.pack(pady=0)

        # Subtitle
        self.subtitle = tk.Label(self, text="INITIALIZING XR ENVIRONMENT...", font=("Helvetica", 24), fg="white", bg="black")
        self.subtitle.pack(pady=20)

        # Status text area
        self.status_text = tk.Text(self, font=("Courier", 14), bg="#111", fg="#0f0", height=24, width=90)
        self.status_text.pack(pady=20)
        
        self.status_text.insert(tk.END, "Detecting system capabilities...\n\n")
        
        # Quit button for dev testing
        quit_btn = tk.Button(self, text="EXIT (Dev Mode / ESC)", font=("Helvetica", 14), command=self.destroy, bg="#333", fg="white")
        quit_btn.pack(side=tk.BOTTOM, pady=30)

        log_message("XROS Environment starting up.")
        
        # Delay the status probe slightly so UI can render first
        self.after(1000, self.update_status)

    def exit_fullscreen(self, event=None):
        log_message("Exit requested via ESC key.")
        self.destroy()

    def update_status(self):
        status = get_xr_status()
        self.status_text.delete(1.0, tk.END)
        self.status_text.insert(tk.END, status)
        self.status_text.see(tk.END)
        
        # Update subtitle
        if "[FAIL]" in status or "Error" in status:
             self.subtitle.config(text="XR ENVIRONMENT DIAGNOSTICS: WARNINGS DETECTED", fg="yellow")
        else:
             self.subtitle.config(text="XR ENVIRONMENT ACTIVE", fg="lime green")

if __name__ == "__main__":
    app = XROSEnv()
    app.mainloop()
