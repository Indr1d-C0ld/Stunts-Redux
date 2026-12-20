"""Cronometro di frenata e perdita termica dei quattro dischi."""

from math import hypot
from struct import unpack_from
import pygame as pg
from scena import font


def perdita(dischi):
    # Peso maggiore sull'avantreno. Indici di gioco, non temperature in gradi.
    return (
        sum(
            max(0, min(40, temp - 60)) * peso
            for temp, peso in zip(dischi, (0.30, 0.30, 0.20, 0.20))
        )
        * 0.006
    )


def velocita(b):
    return unpack_from("<H", b, 42)[0] / 256


class Frenata:
    def __init__(self):
        self.inizio = None
        self.fine = None
        self.celle = 0.0
        self.curva = []
        self.ultimo = None

    def aggiorna(self, old, b, t, hz, passi):
        if (
            not old
            or passi <= 0
            or passi > hz * 0.3
            or b[201]
            or old[201]
            or b[200]
            or b[207] & 16
            or not any(b[194:198])
        ):
            self.__init__()
            return
        if self.fine is not None and (t - self.fine >= hz * 2 or b[189]):
            self.__init__()
        v = velocita(b)
        if (
            b[188]
            and velocita(old) >= 15
            and (self.inizio is None or self.fine is not None)
        ):
            self.__init__()
            self.inizio = t - passi
            self.v0 = velocita(old)
            self.curva = [(0, self.v0)]
        if self.inizio is None or self.fine is not None:
            return
        if b[188]:
            self.ultimo = t
        elif b[189] or t - self.ultimo > max(1, hz * 0.15):
            self.__init__()
            return
        x, _, z = unpack_from("<iii", old)
        u, _, w = unpack_from("<iii", b)
        self.celle += hypot(x - u, z - w) / 65536
        self.curva.append((t - self.inizio, v))
        if v == 0:
            self.fine = t
        if len(self.curva) > hz * 30:
            self.__init__()

    def disegna(self, s, d, it):
        if self.inizio is None or d.sosta:
            return
        box = s.subsurface((4, 4, 162, 36))
        box.fill(0x080E20)
        pg.draw.rect(box, 0x324564, box.get_rect(), 1)

        def label(x, y, t, col=0xDDE8FF):
            box.blit(font(9, True).render(t, False, pg.Color((col << 8) | 255)), (x, y))

        fine = self.fine is not None
        col = 0x5CF1C9 if fine else 0xFFC15D
        label(
            5,
            2,
            ("ARRESTO" if it else "STOPPED")
            if fine
            else ("FRENATA" if it else "BRAKING"),
            col,
        )
        label(56, 2, f"{int(self.v0)} MPH")
        label(5, 13, f"{self.curva[-1][0] / d.hz:.2f} s")
        label(45, 13, f"{self.celle:.2f} " + ("CELLE" if it else "TILES"))
        q = round(100 * perdita(d.moto.disco))
        label(5, 24, ("CALO" if it else "FADE") + f" {q}%", 0xFF7965 if q else 0x79CBEC)
        for i in range(4):
            temp = d.moto.disco[i]
            x = 63 + 8 * i
            box.fill(0x233349, (x, 25, 6, 7))
            h = max(int(temp > 0), round(7 * temp / 100))
            if h:
                box.fill(0xFF5743 if temp > 60 else 0xFFC159, (x, 32 - h, 6, h))
        for y in (5, 17, 29):
            box.fill(0x213554, (102, y, 55, 1))
        durata = max(3 * d.hz, self.curva[-1][0])
        punti = [
            (102 + round(53 * k / durata), 29 - round(min(1, v / self.v0) * 24))
            for k, v in self.curva
        ]
        pg.draw.lines(box, col, False, punti)
        x, y = punti[-1]
        box.fill(0xFFFFFF, (x - 1, y - 1, 3, 3))
