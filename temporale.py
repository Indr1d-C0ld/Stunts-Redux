"""Ambiente stereo sintetico a 48 kHz. Il tuono segue il lampo dopo 0,95 s."""

import numpy as np
from functools import lru_cache


@lru_cache(1)
def ambiente():
    rng = np.random.default_rng(411)
    n = 48000 * 4

    def rumore(passo):
        griglia = np.arange(0, n + 1, passo)
        campioni = rng.standard_normal(len(griglia))
        campioni[-1] = campioni[0]
        return np.interp(np.arange(n), griglia, campioni)

    def pioggia():
        fondo = 0.004 * rumore(3) + 0.003 * rumore(18)
        grani = rng.random(n) < 0.0025
        colpi = rumore(1) * grani
        a = np.arange(170)
        return (
            fondo
            + 0.015 * np.convolve(colpi, np.sin(a * 0.41) * np.exp(-a / 30), "full")[:n]
        )

    pioggia_lr = np.column_stack([pioggia(), pioggia()])
    t = np.arange(n) / 48000
    corpo = 0.036 * rumore(410) + 0.016 * rumore(110) + 0.01 * rumore(270)
    inviluppo = (1 - np.exp(-t * 58)) * np.exp(-t * 1.22) * np.clip(4 - t, 0, 1)
    tuono = (corpo + 0.011 * rumore(14) * np.exp(-t * 9)) * inviluppo
    return pioggia_lr, np.column_stack([tuono, 0.8 * np.roll(tuono, 310) + 0.2 * tuono])


class Temporale:
    def __init__(self):
        self.pos = None

    def mix(self, n, t, hz, v):
        inizio = round(t * 48000 / hz)
        if self.pos is None or abs(self.pos - inizio) > 7200:
            self.pos = inizio
        x = self.pos + np.arange(n)
        self.pos += n
        pioggia, tuono = ambiente()
        eta = (x - 180000) % (12 * 48000)
        return (
            pioggia[x % len(pioggia)] * (0.96 + v * 0.003)
            + tuono[np.minimum(eta, len(tuono) - 1)] * (eta < len(tuono))[:, None]
        )

    def gara(self, pcm, p):
        if not p.segnale or p.meteo != 4 or p.read(p.ds + 0x4EC3, 1) != b"\1":
            self.pos = None
            return pcm
        t, hz, b = p.segnale
        base = np.frombuffer(pcm, "<i2").reshape(-1, 2)
        return (
            np.clip(
                base
                + np.rint(
                    self.mix(len(base), t, hz, b[43])
                    * 32768
                    * getattr(p, "rovescio", 1)
                ),
                -32768,
                32767,
            )
            .astype("<i2")
            .tobytes()
        )
