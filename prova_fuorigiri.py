"""Verifica delle scalate con e senza carico, soglia e ripristino."""

from danni import Danni, regime_massimo
from abitacolo import COLORS
from struct import pack_into


def prova(auto, multiplo, contatto=1, manuale=True, scalata=True, hz=20):
    d = Danni()
    b = bytearray(208)
    b[190] = 1
    b[192] = contatto * 2
    b[194:198] = bytes([contatto] * 4)
    b[204] = int(not manuale)
    b[202] = int(scalata)
    pack_into("<H", b, 48, 18000)
    d.passo(0, hz, bytes(b), auto, True)
    b[202] = 0
    pack_into("<H", b, 48, 27000)
    pack_into("<H", b, 34, round(regime_massimo(auto) * multiplo))
    for t in range(1, hz + 1):
        d.passo(t, hz, bytes(b), auto, True)
        valore = d.motore
        d.passo(t, hz, bytes(b), auto, True)
        assert d.motore == valore
    assert d.picco > 0
    d.passo(0, hz, bytes(b), auto, True)
    assert not d.motore and not d.picco
    return valore


for car in COLORS:
    assert (
        prova(car, 1.04)
        == prova(car, 1.2, 0)
        == prova(car, 1.2, manuale=False)
        == prova(car, 1.2, scalata=False)
        == 0
    )
    valori = [prova(car, 1.2, hz=hz) for hz in (10, 20, 30, 40)]
    assert min(valori) > 0 and max(valori) - min(valori) < 0.001
print("OK", len(COLORS))
