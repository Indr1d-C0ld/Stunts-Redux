"""Pressione per ruota e olio condiviso nello spazio pista."""

from collections import deque
from struct import unpack_from
import numpy as np


class Olio:
    def __init__(self):
        self.macchie = deque(maxlen=64)

    def aggiorna(self, t, hz):
        while self.macchie and t - self.macchie[0][0] >= 6 * hz:
            self.macchie.popleft()

    def versa(self, t, p, A, q):
        # Il diametro include la diffusione del getto sulla carreggiata.
        punto = p - A[1] * 5.5
        self.macchie.append((t, punto, A, 8 + q * 7))

    def contatto(self, t, hz, a, b):
        # Distanza minima lungo il segmento, anche quando si supera una
        # macchia intera fra due campioni. Esclude salti e livelli sovrapposti.
        dx, dy, dz = (z - x for x, z in zip(a, b))
        n = dx * dx + dy * dy + dz * dz
        if n > 240**2:
            return 0.0
        forza = 0.0
        for tick, p, A, r in reversed(self.macchie):
            age = (t - tick) / hz
            if age < 0.28:
                continue
            u, v, w = float(p[0]) - a[0], float(p[1]) - a[1], float(p[2]) - a[2]
            k = max(0, min(1, (u * dx + v * dy + w * dz) / n)) if n else 0
            x, y, z = u - k * dx, v - k * dy, w - k * dz
            dist = x * x + y * y + z * z
            if dist > (r + 3) ** 2 or abs(A[1, 0] * x + A[1, 1] * y + A[1, 2] * z) > 4:
                continue
            forza = max(forza, min(1, (6 - age), 1.5 * (1 - dist / (r + 3) ** 2)))
        return forza

    def disegna(self, t, hz, centro):
        vert = []
        facce = []
        for tick, p, A, r in self.macchie:
            age = (t - tick) / hz
            if age < 0.28:
                continue
            k = len(vert)
            R, _, F = A
            a = p - centro
            vert.extend(
                [
                    a + r * (x * R + z * F)
                    for x, z in ((-1, -1), (1, -1), (1, 1), (-1, 1))
                ]
            )
            facce.append(
                [4, 4, round(16 * min(1, 6 - age)), 35, k, k + 1, k + 2, k + 3]
                + [0] * 8
            )
        if vert:
            return np.array(vert, "f"), np.array(facce, "i")


class Coperture:
    def __init__(self):
        self.pressione = [100.0] * 4
        self.foro = [0.0] * 4
        self.cerchio = [0.0] * 4
        self.sfregamento = [0.0] * 4
        self.persa = [False] * 4
        self.scoppio = [-1000] * 4
        self.olio = [0.0] * 4
        self.detriti = deque(maxlen=4)
        self.resistenza = self.frenata = 0.0

    def colpo(self, d, i, q, tipo):
        if tipo == "terra":
            q *= 0.8
        if q >= 34:
            self.foro[i] = max(self.foro[i], min(35, 6 + (q - 34) * 0.55))
        if q >= 47:
            self.cerchio[i] = min(100, self.cerchio[i] + (q - 45) * 1.25)
        if q >= 72:
            self.foro[i] = 100
            if self.pressione[i] and d.prima:
                self.rompi(d.tick, i, unpack_from("<3h", d.prima, 116 + 6 * i))

    def rompi(self, t, i, p):
        self.pressione[i] = 0
        self.scoppio[i] = t
        self.detriti.append((t, i, np.array(p, "f")))

    def ripara(self, dt):
        for i in range(4):
            self.sfregamento[i] = 0
            self.persa[i] = False
            self.cerchio[i] = max(0, self.cerchio[i] - dt * 20)
            self.foro[i] = 0
            self.pressione[i] = min(100, self.pressione[i] + dt * 24)

    def passo(self, d, old, b, dt):
        t, hz = d.tick, d.hz
        residuo = self.olio
        self.olio = [0.0] * 4
        self.resistenza = self.frenata = 0.0
        while self.detriti and t - self.detriti[0][0] >= hz * 0.65:
            self.detriti.popleft()
        if not old or not 0 < dt <= 0.3 or old[201] or b[201] in (2, 3) or d.sosta:
            return
        for i, fondo in enumerate(b[194:198]):
            appoggio = 1 <= fondo <= 4
            p = unpack_from("<3h", b, 116 + 6 * i)
            if appoggio and d.olio.macchie:
                a = (
                    unpack_from("<3h", old, 116 + 6 * i)
                    if 1 <= old[194 + i] <= 4
                    else p
                )
                self.olio[i] = d.olio.contatto(t, hz, a, p)
            if appoggio:
                self.olio[i] = max(self.olio[i], residuo[i] - dt * 1.6)
            if d.gomme[i] >= 90:
                self.foro[i] = max(6, self.foro[i])
            if self.pressione[i] > 0 and self.foro[i]:
                self.pressione[i] = max(0, self.pressione[i] - dt * self.foro[i])
                if self.foro[i] >= 100 or (
                    appoggio and d.vel >= 55 and self.pressione[i] < 35
                ):
                    self.rompi(t, i, p)
            if not appoggio:
                continue
            piatto = 1 - self.pressione[i] / 100
            if piatto > 0.9 and d.vel > 5:
                self.cerchio[i] = min(100, self.cerchio[i] + dt * min(9, d.vel * 0.066))
            if not self.pressione[i] and not self.persa[i] and d.vel > 5:
                self.sfregamento[i] += dt * d.vel * 0.44704
                if self.sfregamento[i] >= 35:
                    self.persa[i] = True
                    self.detriti.append((t, i, np.array(p, "f")))
            if self.persa[i]:
                self.resistenza += 0.035
                self.frenata += 0.025
            self.resistenza += 0.095 * piatto + 0.025 * self.olio[i]
            self.frenata += 0.062 * piatto + 0.115 * self.olio[i]

    def perdita(self, i):
        return (
            0.10 * self.persa[i]
            + 0.62 * (1 - self.pressione[i] / 100)
            + 0.0012 * self.cerchio[i]
            + 0.67 * self.olio[i]
        )
