"""Protocolo do stream do ESP32-CAM: conversao de pixels e receptor HTTP (sem GUI).

Dependencia: numpy.
"""
import http.client
import queue
import threading

import numpy as np

SIZES = {"96x96": 96, "240x240": 240, "320x320 (~360)": 320}
FORMATS = ("rgb565", "rgb888")


def rgb565_to_rgb888(raw: bytes, w: int, h: int) -> np.ndarray:
    """RGB565 big-endian (byte alto primeiro) -> array (h, w, 3) uint8."""
    p = np.frombuffer(raw, dtype=">u2").reshape(h, w)
    r = ((p >> 11) & 0x1F) << 3
    g = ((p >> 5) & 0x3F) << 2
    b = (p & 0x1F) << 3
    # replica os bits altos nos baixos para chegar a 255 no branco
    r |= r >> 5
    g |= g >> 6
    b |= b >> 5
    return np.dstack((r, g, b)).astype(np.uint8)


def rgb888_to_array(raw: bytes, w: int, h: int) -> np.ndarray:
    """RGB888 (ordem R,G,B) -> array (h, w, 3) uint8."""
    return np.frombuffer(raw, dtype=np.uint8).reshape(h, w, 3)


def to_rgb(raw: bytes, w: int, h: int, fmt: str) -> np.ndarray:
    return rgb888_to_array(raw, w, h) if fmt == "rgb888" else rgb565_to_rgb888(raw, w, h)


class Receiver(threading.Thread):
    def __init__(self, host, port, size, fmt, out_q):
        super().__init__(daemon=True)
        self.host, self.port, self.size, self.fmt, self.q = host, port, size, fmt, out_q
        self.stop_evt = threading.Event()
        self.conn = None

    def stop(self):
        self.stop_evt.set()
        try:
            if self.conn:
                self.conn.close()
        except Exception:
            pass

    def run(self):
        try:
            self.conn = http.client.HTTPConnection(self.host, self.port, timeout=10)
            self.conn.request("GET", f"/stream?size={self.size}&format={self.fmt}")
            resp = self.conn.getresponse()
            if resp.status != 200:
                self.q.put(("error", f"HTTP {resp.status}: {resp.read(200).decode(errors='replace')}"))
                return
            w = int(resp.getheader("X-Width"))
            h = int(resp.getheader("X-Height"))
            n = w * h * (3 if self.fmt == "rgb888" else 2)
            while not self.stop_evt.is_set():
                raw = resp.read(n)  # http.client decodifica o chunked
                if len(raw) < n:
                    raise ConnectionError("stream encerrado")
                # mantém so o frame mais recente se a UI estiver atrasada
                while self.q.qsize() > 1:
                    try:
                        self.q.get_nowait()
                    except queue.Empty:
                        break
                self.q.put(("frame", w, h, raw, self.fmt))
        except Exception as e:
            if not self.stop_evt.is_set():
                self.q.put(("error", str(e)))
