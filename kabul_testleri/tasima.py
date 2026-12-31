"""Fiziksel hat: gercek seri port ya da bellek ici sahte hat."""

from __future__ import annotations

import queue


class SeriHat:
    """Gercek USB-UART donusturucu (pyserial gerekir)."""

    def __init__(self, port: str, baud: int = 230400) -> None:
        import serial  # pyserial;  pip install -r requirements.txt

        self._s = serial.Serial(port, baud, timeout=0.01)

    def oku(self, n: int) -> bytes:
        return self._s.read(n)

    def yaz(self, veri: bytes) -> None:
        self._s.write(veri)

    def kapat(self) -> None:
        self._s.close()


class BellekHat:
    """Iki ucu bellekte olan hat. --sahte modunda kullanilir."""

    def __init__(self, gelen: queue.Queue, giden: queue.Queue) -> None:
        self._gelen, self._giden = gelen, giden

    @staticmethod
    def cift() -> tuple["BellekHat", "BellekHat"]:
        a, b = queue.Queue(), queue.Queue()
        return BellekHat(a, b), BellekHat(b, a)

    def oku(self, n: int) -> bytes:
        try:
            return self._gelen.get(timeout=0.01)
        except queue.Empty:
            return b""

    def yaz(self, veri: bytes) -> None:
        self._giden.put(bytes(veri))

    def kapat(self) -> None:
        pass
