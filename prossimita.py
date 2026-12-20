"""Osservatore di affiancamenti in coordinate della vettura, a sola lettura."""

import pygame as pg
from contatti import INGOMBRI, posizione
from math import atan2, degrees
from functools import lru_cache


@lru_cache(maxsize=32)
def sagoma(col):
    s = pg.Surface((9, 15))
    s.set_colorkey(0)
    for y in (2, 10):
        for x in (0, 7):
            s.fill(0x151625, (x, y, 2, 3))
    s.fill(col, (1, 1, 7, 13))
    s.fill(col, (2, 0, 5, 15))
    s.fill(0xDFFAFF, (2, 0, 2, 1))
    s.fill(0xDFFAFF, (5, 0, 2, 1))
    s.fill(0x193357, (2, 4, 5, 3))
    s.fill(0x5084A1, (2, 4, 5, 1))
    s.fill(0x142140, (2, 10, 5, 2))
    s.fill(0xFF3527, (1, 13, 2, 1))
    s.fill(0xFF3527, (6, 13, 2, 1))
    return s


class Salto:
    """Cronometro di volo basato sui campioni DOS. Richiede un decollo osservato."""

    def __init__(self):
        self.pronto = False
        self.via = None
        self.fine = None
        self.traccia = []

    def aggiorna(self, b, t, hz):
        if b[201]:
            self.__init__()
            return
        quota = int.from_bytes(b[4:8], "little", signed=True) / 64
        if any(b[194:198]):
            self.pronto = True
            if self.via is not None and self.fine is None:
                self.fine = t
                self.traccia.append((t, quota))
            if self.fine is not None and t - self.fine >= hz:
                self.via = None
        elif self.pronto:
            self.pronto = False
            self.via = t
            self.fine = None
            self.traccia = []
        if self.via is not None and self.fine is None:
            self.traccia.append((t, quota))
            self.traccia = self.traccia[-3 * hz :]

    def disegna(self, s, x, t, hz, it, col, nome, txt):
        if self.via is None or (self.fine or t) - self.via < 2:
            return
        durata = ((self.fine or t) - self.via) / hz
        panel = s.subsurface((x, 4, 126, 24))
        panel.fill(0x080F20)
        pg.draw.rect(panel, 0x293755, panel.get_rect(), 1)
        panel.fill(col, (1, 1, 2, 22))
        txt(panel, 6, 2, nome, col, 9)
        stato = (
            ("VOLO" if it else "AIR")
            if self.fine is None
            else ("TERRA" if it else "DOWN")
        )
        txt(panel, 6, 12, f"{stato} {durata:.2f} s", 0xE2ECFF, 9)
        t0, y0 = self.traccia[0]
        punti = [
            (76 + round((k - t0) * 15 / hz), max(4, min(20, 18 - round((y - y0) / 10))))
            for k, y in self.traccia
        ]
        for u in range(75, 123, 4):
            panel.set_at((u, 18), 0x526581)
        if len(punti) > 1:
            pg.draw.lines(panel, col, False, punti)
        u, v = punti[-1]
        panel.fill(0xFFFFFF, (u - 1, v - 1, 3, 3))


class Radar:
    def __init__(self):
        self.ordine = 0
        self.transito = False

        self.fianco = False
        self.visibile = False
        self.passaggi = [0, 0]

    def aggiorna(self, b, r, modelli, salto):
        p, A = posizione(b)
        q, B = posizione(r)
        x, y, z = A @ (q - p)
        # Sulla raccordatura della rampa le due auto hanno pendenze diverse.
        # Misuriamo la separazione rispetto alla normale media.
        if A[1] @ B[1] > 0.8:
            y = ((A[1] + B[1]) @ (q - p)) / (2 + 2 * (A[1] @ B[1])) ** 0.5
        # In volo e al primo appoggio il muso può puntare sotto la strada.
        # Mantieni una coppia già visibile se anche le quote reali coincidono.
        parziali = all(not all(v[194:198]) for v in (b, r))
        if self.visibile and not salto and parziali and min(A[1, 1], B[1, 1]) > 0.8:
            y = min(abs(y), abs(q[1] - p[1]))
        self.x, self.z = x, z
        self.angolo = -degrees(atan2(A[0] @ B[2], A[2] @ B[2]))
        a, c = (INGOMBRI.get(m) for m in modelli)
        self.visibile = bool(
            a and c and abs(y) < max(a[1], c[1]) and abs(x) <= 180 and abs(z) <= 350
        )
        self.fianco = False
        if salto:
            self.ordine = 0
            self.transito = False
        if (
            not self.visibile
            or A[2] @ B[2] < 0.8
            or b[200]
            or r[200]
            or b[201]
            or r[201]
        ):
            self.ordine = 0
            self.transito = False

            return 0
        # Proiezione del volume del rivale lungo l'asse longitudinale.
        limite = a[2] + sum(abs(A[2] @ asse) * d for asse, d in zip(B, c[:3]))
        self.fianco = abs(z) <= limite
        if self.fianco:
            self.transito = True
            return 0
        prima = self.ordine
        self.ordine = 1 if z > 0 else -1
        valido = self.transito
        self.transito = False
        if valido and prima * self.ordine < 0:
            self.passaggi[int(z > 0)] += 1
            return self.ordine
        return 0

    def disegna(self, s, col, t, hz, it, txt):
        s.fill(0x070D1D)
        pg.draw.rect(s, 0x293755, s.get_rect(), 1)
        for x in (20, 56):
            for y in range(2, 40, 7):
                s.fill(0x394765, (x, y, 1, 4))
        for x, v, c in [(4, self.passaggi[0], 0x57DBFF), (62, self.passaggi[1], col)]:
            txt(s, x, 2, str(min(v, 99)), c, 9)
        s.blit(sagoma(0x57DBFF), (34, 13))
        if not self.visibile:
            return
        x = round(38 + self.x * 0.16)
        y = round(20 - self.z * 0.13)
        if abs(self.z) > 108:
            d = 1 if self.z > 0 else -1
            tip = 20 - 17 * d
            pg.draw.polygon(
                s, col, [(x, tip), (x - 4, tip + 4 * d), (x + 4, tip + 4 * d)]
            )
        else:
            car = pg.transform.rotate(sagoma(col), self.angolo)
            s.blit(car, car.get_rect(center=(x, y)))
        if self.fianco and abs(self.x) > 12:
            dx = 1 if self.x > 0 else -1
            c = 0xFFCE52 if (t * 5 // hz) % 2 else 0xFF8148
            for k in (26, 30):
                u = 38 + dx * k
                pg.draw.lines(s, c, False, [(u, 17), (u + 3 * dx, 20), (u, 23)], 2)
            txt(
                s,
                61 if dx > 0 else 3,
                28,
                ("DX" if dx > 0 else "SX") if it else ("R" if dx > 0 else "L"),
                c,
                9,
            )
