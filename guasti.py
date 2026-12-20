"""Guasti locali e riserve in percentuale. Il DOS resta proprietario delle pose."""

from math import sin, cos
from contatti import posizione, INGOMBRI

# Superfici car0 individuate per simmetria, posizione e materiale.
# Anteriore sx, dx, posteriore dx, sx. Nessun fanale aggiunto alle carene.
LUCI = {
    "ANSX": ((15, 18, 55), (42, 43, 53), (117,), (116,)),
    "AUDI": (
        (19, 20, 23, 24, 39, 40, 43, 44),
        (21, 22, 25, 26, 41, 42, 45, 46),
        (174, 175, 179, 182, 183, 186, 187),
        (172, 173, 177, 180, 181, 184, 185),
    ),
    "COUN": ((13, 14), (20, 21), (132, 133), (130, 131)),
    "FGTO": ((11, 12), (13, 14), (97,), (96,)),
    "JAGU": ((), (), (150,), (149,)),
    "LANC": ((38, 39), (35, 36), (83,), (82,)),
    "LM02": ((), (), (155,), (152,)),
    "P962": ((), (), (188,), (187,)),
    "PC04": ((49,), (48,), (), ()),
    "PMIN": ((), (), (36,), (36,)),
    "VETT": ((), (), (172, 174), (171, 173)),
}


def fari(f, car, scocca):
    if scocca is None:
        return
    for i, ids in enumerate(LUCI.get(car, ())):
        danno = scocca[i] if car != "PMIN" else sum(scocca[2:]) / 2
        for j in ids:
            if danno < 19:
                continue
            rotta = danno >= 38
            if f[j, 3] in (31, 32):
                if rotta:
                    f[j, 2] = 0
            else:
                f[j, 3] = 34 if rotta else 33
            vert = f[j, 4 : 4 + f[j, 0]]
            vert[:] = (vert & 255) | ((255 if rotta else 145) << 8)


def cedimento(v):
    x = min(1, max(0, (v - 55) / 30))
    return x * x * (3 - 2 * x)


class Circuiti:
    def __init__(self):
        self.livelli = [100.0, 100.0]
        self.tracce = []
        self.ultimo = [-100, -100]

    def ripara(self, dt):
        for i in range(2):
            self.livelli[i] = min(100.0, self.livelli[i] + dt * 15)

    def passo(self, d, car, dt):
        t, hz = d.tick, d.hz
        self.tracce = [e for e in self.tracce if t - e[0] < hz * 2]
        if not 0 < dt <= 0.3 or d.stato in (2, 3) or d.sosta:
            return
        for i, (val, soglia) in enumerate(((d.radiatore, 28), (d.motore, 46))):
            if val <= soglia or self.livelli[i] <= 0:
                continue
            q = (val - soglia) / (100 - soglia)
            self.livelli[i] = max(0, self.livelli[i] - dt * (0.9 + 6 * q))
            if car not in INGOMBRI or t - self.ultimo[i] < hz * (0.15 - 0.09 * q):
                continue
            self.ultimo[i] = t
            p, A = posizione(d.prima)
            R, U, F = A
            lato = 1 if d.scocca[1] > d.scocca[0] else -1
            g = INGOMBRI[car]
            z = (
                0.72
                if not i
                else (
                    0.38 if car in ("AUDI", "FGTO", "LANC", "LM02", "VETT") else -0.38
                )
            )
            punto = p + F * g[2] * z + R * g[0] * (0.63 * lato if not i else 0.14)
            if any(d.prima[194:198]):
                self.tracce.append((t, i, punto, A, q, lato))
                if i:
                    d.olio.versa(t, punto, A, q)

    def disegna(self, d, emetti):
        for t, i, p, A, q, lato in reversed(self.tracce):
            R, U, F = A
            age = (d.tick - t) / d.hz
            # Ventaglio di vapore sul refrigerante caldo, gocce viscose sull'olio.
            if not i and d.calore > 40 and age < 1.1 and t % 3 == 0:
                frazione = age / 1.1
                a = (
                    p
                    + U * (2 + age * (15 + q * 12))
                    + R * sin(t + age * 5) * 4
                    - F * (d.vel * 0.09 * age)
                )
                emetti(
                    a, a + [2 + 6 * frazione, 0, 0], 29, 14, round((1 - frazione) * 7)
                )
            if i and age < 0.22:
                a = p + U * (1 - 145 * age * age) + R * (lato * age * 14)
                emetti(a, a + U * 1.6, 9, 13)
            # Una sola macchia per getto, lasciando spazio agli effetti di urto.
            if age >= 0.28:
                if i:
                    continue
                a = p + R * (sin(t * 2.39) * 3 + (0 if i else 11 * lato)) - U * 5.5
                r = (1.9 + q * 2) * min(1, 2 - age)
                emetti(a - R * r, a + R * r + F * 1.5, 8 if i else 28, 13)
                continue
            for j in range(3):
                phi = t * 2.39 + j * 2.09
                v = R * (sin(phi) * 13 + (0 if i else 42 * lato)) + F * cos(phi) * 10
                h = age * (11 + j * 5 - 155 * age)
                a = p + v * age + U * max(-5.5, h)
                emetti(a, a + U * 1.9, 10 if i else 30 + j % 2, 13, int(not i))
