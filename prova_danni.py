"""Verifica della simulazione e confronto dei modelli car0."""

import os

os.environ["SDL_VIDEODRIVER"] = "dummy"
from danni import Danni
from officina import quadro, MODELLI, piega
import pygame as pg
import struct
import numpy as np

pg.display.init()
pg.display.set_mode((320, 200))
pg.font.init()


def campione(v=0, vel=90, urto=0):
    b = bytearray(208)
    b[43] = vel
    b[194:198] = bytes([0 if v else 1] * 4)
    struct.pack_into("<hhhh", b, 76, v, round(0.8 * v), round(0.6 * v), round(0.7 * v))
    b[201] = urto
    return bytes(b)


def prova():
    d = Danni()

    def step(t, b):
        d.passo(t, 20, b, "COUN", True)

    step(0, campione(210))
    step(1, campione())
    assert sum(d.sosp) == 0
    step(2, campione(1250))
    arrivo = bytearray(campione())
    arrivo[207] = 32
    step(3, bytes(arrivo))
    assert d.sosp[0] > d.sosp[1] > 0
    stato = d.sosp.copy()
    step(3, campione())
    assert d.sosp == stato
    step(4, campione(urto=1))
    assert d.vetro and not d.guida and d.filtro(273)
    step(0, campione())
    assert not sum(d.sosp) and d.guida
    d.sosp[0] = 100
    d.motore = 75
    d.freni = 80
    for key in (273, 274, 276):
        n = 0
        for t in range(100):
            step(100 * (key - 273) + t, campione())
            n += int(d.filtro(key))
        assert 20 < n < 90, (key, n)
    assert d.filtro(275)
    d.passo(401, 20, campione(), "COUN", False)
    assert all(d.filtro(k) for k in range(273, 277))
    print("OK")


if __name__ == "__main__":
    prova()
    s = pg.Surface((148 * 6, 200 * 4))
    s.fill(0x080E20)
    for n, car in enumerate(MODELLI):
        d = Danni()
        d.tick = 2
        a, _ = piega(car, d)
        s.blit(quadro(car, d, True), (n % 3 * 296, n // 3 * 200))
        d.colpo(0, 86, "urto")
        d.colpo(1, 54, "urto")
        d.colpo(0, 35, "terra")
        b, _ = piega(car, d)
        assert np.isfinite(b).all() and not np.array_equal(a, b)
        s.blit(quadro(car, d, True), (n % 3 * 296 + 148, n // 3 * 200))
    pg.image.save(s, "Telai.png")


def sosta():
    d = Danni()

    def step(t, vel=0):
        d.passo(t, 20, campione(vel=vel), "COUN", True)

    step(0, 70)
    d.assistenza()
    assert not d.sosta
    d.colpo(0, 70, "urto")
    step(1)
    d.assistenza()
    assert d.sosta and not d.filtro(273)
    for t in range(2, 42):
        step(t)
    assert 60 < d.scocca[0] < 70
    d.assistenza()
    assert not d.sosta
    d.assistenza()
    for t in range(42, 330):
        step(t)
    assert d.sosta == False and sum(d.scocca) == 0 and d.filtro(273)


sosta()
