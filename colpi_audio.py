"""Transitori a 48 kHz. Gli eventi seguono i passi DOS, le code il clock audio."""

from functools import lru_cache
from pathlib import Path
import numpy as np
from appoggi import impulsi


@lru_cache(1)
def banco():
    with np.load(Path(__file__).parent / "audio/colpi.npz") as z:
        return dict(z)


class Colpi:
    def __init__(self):
        self.tick = None
        self.old = None
        self.vetro = 0
        self.code = []
        self.sfrega = -100
        self.fase = 0
        self.lato = 0.0
        self.volume = 0.0
        self.obiettivo = 0.0
        self.vel = 1.0
        self.eventi = []

    def avvia(self, nome, livello, lato, tono, ritardo=0):
        self.eventi.append(nome)
        x = banco()[nome]
        y = np.interp(np.arange(0, len(x) - 1, tono), np.arange(len(x)), x)
        lr = np.sqrt([1 - lato, 1 + lato])
        self.code.append((y[:, None] * lr * livello, -int(ritardo * 48000)))
        self.code = self.code[-12:]

    def passo(self, b, t, hz, d, volume, pan):
        old = self.old
        self.old = b
        self.tick = t
        self.eventi = []
        if d is not None and d.tick != t:
            d = None
        vetro = d.vetro if d else 0
        crepa = vetro - self.vetro
        self.vetro = vetro
        self.obiettivo = 0.0
        if not old or old[201]:
            return

        def stereo(x):
            return float(np.clip(pan + x * 0.65 * (1 - abs(pan)), -0.94, 0.94))

        speed = min(1.0, old[43] / 115)
        if b[201] == 2:
            self.avvia("acqua", volume * (0.26 + 0.26 * speed), stereo(0), 0.74)
            self.avvia("acqua", volume * 0.19, stereo(0.45), 0.97, 0.085)
            return
        if b[201] not in (0, 1):
            return
        if hasattr(d, "coperture"):
            for i, quando in enumerate(d.coperture.scoppio):
                if quando == t:
                    lato = stereo(1 if i in (1, 2) else -1)
                    self.avvia("botta", volume * 0.31, lato, 1.58)
                    self.avvia("fondo", volume * 0.19, lato, 1.27, 0.022)
        urto = bool(b[201] == 1 or (b[200] and not old[200]))
        muro = bool(b[207] & 16 and not b[200])
        x = 0.0
        forza = 0.0
        if d:
            for quando, _, q, tipo, _, punto in reversed(d.sorgenti):
                if quando != t:
                    break
                if tipo in ("urto", "parete"):
                    forza = q
                    if punto is not None:
                        x = punto[0]
                    if tipo == "urto":
                        urto = True
                    else:
                        muro = True
                    break
        if urto:
            energia = min(
                1.0,
                max(
                    forza / 90,
                    0.56 + 0.44 * speed
                    if b[201]
                    else 0.15 + abs(old[43] - b[43]) * 0.016,
                ),
            )
            self.avvia(
                "botta",
                volume * (0.11 + 0.22 * energia),
                stereo(x),
                0.89 + 0.15 * speed,
            )
            self.avvia(
                "lamiera",
                volume * (0.09 + 0.38 * energia),
                stereo(x),
                1.17 - 0.33 * energia,
                0.009,
            )
        elif muro:
            if t - self.sfrega > hz * 0.20:
                self.avvia("botta", volume * (0.09 + 0.14 * speed), stereo(x), 1.14)
                self.fase = 0
            self.sfrega = t
            self.lato = stereo(x)
            self.vel = 0.71 + 0.58 * speed
            self.intensita = volume * (0.12 + 0.25 * speed)
        if not urto and t - self.sfrega <= hz * 0.16:
            self.obiettivo = self.intensita
        if getattr(d, "frattura", None) == t or (
            not hasattr(d, "frattura")
            and crepa > 0
            and vetro > 5
            and (self.vetro - crepa <= 5 or crepa >= 8)
        ):
            self.avvia(
                "vetro",
                volume * min(0.24, 0.052 + crepa * 0.004),
                stereo(x),
                1.08,
                0.042,
            )
        if b[207] & 32:
            v = impulsi(old, b, hz)
            for i, k in ((0, "molla"), (2, "fondo")):
                sx, dx = v[i : i + 2] if i == 0 else v[2:][::-1]
                if max(sx, dx) > 0:
                    lato = (dx - sx) / (sx + dx)
                    self.avvia(
                        k,
                        volume * min(0.40, 0.07 + 0.006 * max(sx, dx)),
                        stereo(lato),
                        1.1 - 0.003 * min(65, max(sx, dx)),
                    )
            if not any(v):
                self.avvia("molla", volume * 0.12, stereo(0), 1.0)

    def render(self, b, t, hz, n, d=None, volume=1.0, pan=0.0):
        if self.tick is not None and (t < self.tick or t - self.tick > hz * 0.3):
            self.__init__()
        if self.tick != t:
            self.passo(b, t, hz, d, volume, pan)
        out = np.zeros((n, 2))
        if not n:
            return out
        restanti = []
        for y, idx in self.code:
            k = max(0, -idx)
            block = y[max(0, idx) : max(0, idx + n)]
            if len(block):
                out[k : k + len(block)] += block
            if idx + n < len(y):
                restanti.append((y, idx + n))
        self.code = restanti
        if self.obiettivo or self.volume > 1e-6:
            x = banco()["striscio"]
            tempi = np.arange(1, n + 1)
            phase = self.fase + tempi * self.vel
            self.fase = phase[-1] % len(x)
            k = phase.astype(int)
            y = x[k % len(x)] * (1 - (phase - k)) + x[(k + 1) % len(x)] * (phase - k)
            tau = 420 if self.obiettivo else 1850
            env = self.obiettivo + (self.volume - self.obiettivo) * np.exp(-tempi / tau)
            self.volume = env[-1]
            out += (y * env)[:, None] * np.sqrt([1 - self.lato, 1 + self.lato])
        return out
