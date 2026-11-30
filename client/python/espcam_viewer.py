#!/usr/bin/env python3
"""Cliente grafico (Tkinter) para o stream RGB565/RGB888 do ESP32-CAM.

Dependencias: numpy  (pip install numpy). Tkinter vem com o Python.
Uso: python3 espcam_viewer.py [ip]
"""
import queue
import sys
import time
import tkinter as tk
from tkinter import filedialog, ttk

from espcam_protocol import FORMATS, SIZES, Receiver, to_rgb


class App(tk.Tk):
    def __init__(self, host):
        super().__init__()
        self.title("ESP32-CAM RGB565")
        self.q = queue.Queue()
        self.rx = None
        self.last_raw = None
        self.last_wh = (0, 0)
        self.photo = None
        self.frames = 0
        self.t0 = time.time()

        top = ttk.Frame(self, padding=6)
        top.pack(fill="x")
        ttk.Label(top, text="IP:").pack(side="left")
        self.host = tk.StringVar(value=host)
        ttk.Entry(top, textvariable=self.host, width=16).pack(side="left", padx=4)
        self.size = tk.StringVar(value="240x240")
        ttk.Combobox(top, textvariable=self.size, values=list(SIZES), state="readonly",
                     width=14).pack(side="left", padx=4)
        self.fmt = tk.StringVar(value="rgb565")
        ttk.Combobox(top, textvariable=self.fmt, values=list(FORMATS), state="readonly",
                     width=8).pack(side="left", padx=4)
        ttk.Label(top, text="Zoom:").pack(side="left", padx=(8, 0))
        self.zoom = tk.IntVar(value=2)
        ttk.Spinbox(top, from_=1, to=6, textvariable=self.zoom, width=3).pack(side="left", padx=4)
        self.btn = ttk.Button(top, text="Conectar", command=self.toggle)
        self.btn.pack(side="left", padx=4)
        ttk.Button(top, text="Salvar frame", command=self.save).pack(side="left")

        self.label = tk.Label(self, bg="black", width=48, height=20)
        self.label.pack(padx=6, pady=6)
        self.status = tk.StringVar(value="desconectado")
        ttk.Label(self, textvariable=self.status).pack(anchor="w", padx=6, pady=(0, 6))

        self.size.trace_add("write", lambda *_: self.rx and self.start())
        self.fmt.trace_add("write", lambda *_: self.rx and self.start())
        self.last_fmt = "rgb565"
        self.protocol("WM_DELETE_WINDOW", self.on_close)
        self.after(15, self.poll)

    def toggle(self):
        if self.rx:
            self.stop()
        else:
            self.start()

    def start(self):
        self.stop(quiet=True)
        host = self.host.get().strip()
        if not host:
            return
        self.rx = Receiver(host, 80, SIZES[self.size.get()], self.fmt.get(), self.q)
        self.rx.start()
        self.btn.config(text="Parar")
        self.status.set("conectando...")
        self.frames, self.t0 = 0, time.time()

    def stop(self, quiet=False):
        if self.rx:
            self.rx.stop()
            self.rx = None
        while not self.q.empty():
            self.q.get_nowait()
        self.btn.config(text="Conectar")
        if not quiet:
            self.status.set("desconectado")

    def poll(self):
        try:
            while True:
                msg = self.q.get_nowait()
                if msg[0] == "error":
                    self.stop(quiet=True)
                    self.status.set("erro: " + msg[1])
                else:
                    self.show(*msg[1:])
        except queue.Empty:
            pass
        self.after(15, self.poll)

    def show(self, w, h, raw, fmt):
        self.last_raw, self.last_wh, self.last_fmt = raw, (w, h), fmt
        rgb = to_rgb(raw, w, h, fmt)
        ppm = b"P6 %d %d 255\n" % (w, h) + rgb.tobytes()
        img = tk.PhotoImage(data=ppm, format="PPM")
        z = max(1, int(self.zoom.get() or 1))
        self.photo = img.zoom(z, z) if z > 1 else img
        self.label.config(image=self.photo, width=0, height=0)
        self.frames += 1
        dt = time.time() - self.t0
        if dt >= 1:
            self.status.set(f"{w}x{h} {fmt}  {self.frames / dt:.1f} fps  ({len(raw)} bytes/frame)")
            self.frames, self.t0 = 0, time.time()

    def save(self):
        if not self.last_raw:
            return
        w, h = self.last_wh
        path = filedialog.asksaveasfilename(
            defaultextension=".ppm",
            filetypes=[("PPM", "*.ppm"), ("Buffer cru", "*.raw")])
        if not path:
            return
        if path.endswith(".raw"):
            data = self.last_raw
        else:
            data = b"P6 %d %d 255\n" % (w, h) + to_rgb(self.last_raw, w, h, self.last_fmt).tobytes()
        with open(path, "wb") as f:
            f.write(data)

    def on_close(self):
        self.stop(quiet=True)
        self.destroy()


if __name__ == "__main__":
    App(sys.argv[1] if len(sys.argv) > 1 else "192.168.0.50").mainloop()
