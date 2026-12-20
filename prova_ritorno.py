"""Verifica della risposta delle sospensioni e della rigidità dei mozzi."""

from cinematica import Cinematica, FRENI
from officina import piega, ruote
from struct import pack_into
import numpy as np


def prova(car, ruota, usura):
    m = Cinematica()
    old = bytearray(208)
    b = bytearray(208)
    b[207] = 32
    b[194:198] = bytes([1] * 4)
    pack_into("<h", old, 76 + ruota * 2, 504)
    m.passo(car, bytes(old), 1, 20)
    m.passo(car, bytes(b), 2, 20, usura)
    assert m.corsa[ruota] > 0 and sum(m.corsa) == m.corsa[ruota]
    p = piega(car, None, b, m)[0]
    q = piega(car, None, b)[0]
    for ids in ruote(car):
        assert np.allclose(p[ids], q[ids])
    assert not np.allclose(p, q)
    b[207] = 0
    valori = []
    for t in range(3, 43):
        m.passo(car, bytes(b), t, 20, usura)
        valori.append(m.corsa[ruota])
    assert min(valori) < 0 and abs(valori[-1]) < 0.0001
    m.passo(car, bytes(old), 0, 20)
    assert not any(m.corsa)
    return -min(valori)


for car in FRENI:
    for j in range(4):
        assert prova(car, j, [100] * 4) > prova(car, j, [0] * 4)
print("OK", len(FRENI) * 4)
