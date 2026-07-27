#!/usr/bin/env python3
import tkinter as tk
import subprocess

def get_xr_status():
    try:
        # Run our status script
        result = subprocess.run(['/usr/local/bin/check-xr-status.sh'], 
                                capture_output=True, text=True, check=False)
        return result.stdout
    except Exception as e:
        return f"Error retrieving status: {e}"

class XROSEnv(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("OUR XR OS")
        self.attributes('-fullscreen', True)
        self.configure(bg='black')

        # Title Label
        title = tk.Label(self, text="OUR XR OS", font=("Helvetica", 48, "bold"), fg="cyan", bg="black")
        title.pack(pady=40)

        # Subtitle
        subtitle = tk.Label(self, text="INITIALIZING XR ENVIRONMENT...", font=("Helvetica", 24), fg="white", bg="black")
        subtitle.pack(pady=20)

        # Status text area
        self.status_text = tk.Text(self, font=("Courier", 14), bg="#111", fg="#0f0", height=20, width=80)
        self.status_text.pack(pady=40)
        
        self.status_text.insert(tk.END, "Detecting system capabilities...\n\n")
        
        # Quit button for dev testing
        quit_btn = tk.Button(self, text="EXIT (Dev Mode)", font=("Helvetica", 14), command=self.destroy, bg="#333", fg="white")
        quit_btn.pack(side=tk.BOTTOM, pady=40)

        self.after(1000, self.update_status)

    def update_status(self):
        status = get_xr_status()
        self.status_text.insert(tk.END, status)
        self.status_text.see(tk.END)

if __name__ == "__main__":
    app = XROSEnv()
    app.mainloop()
