"""Aderenza locale, transizioni e particelle indipendenti per ruota."""

from aderenza import FONDI, superficie
from prova_aderenza import campione
from danni import Danni
from particelle import nube
from tatto import impulso
from itertools import product
import numpy as np

for fondi in product(range(6), repeat=4):
    attivi = set(fondi) - {0}
    assert superficie(fondi) == (6 if len(attivi) > 1 else max(fondi))
for auto, coeff in FONDI.items():
    d = Danni()
    for t in range(1, 5):
        b = bytearray(campione(t, 0, [1, 2, 3, 4]))
        b[189] = 1
        d.passo(t, 20, bytes(b), auto, True)
    assert np.allclose(d.battistrada.presa, [c / 256 for c in coeff[2:6]], atol=0.0001)
    assert {r[1] for r in d.battistrada.spruzzi} == {1, 2, 3}
    v, f = nube(d, auto, np.zeros(3), b)
    assert len(v) <= 256 and np.isfinite(v).all() and len(f) > 0
    old = campione(0, 0, [1] * 4)
    assert impulso(old, b, t, 20)[0] > 0
    assert impulso(b, b, t, 20) == (0, 0)
    for t in range(5, 20):
        d.passo(t, 20, campione(t, 0, [1] * 4), auto, True)
    assert not d.battistrada.spruzzi
    d.passo(0, 20, campione(0, 0, [0] * 4), auto, True)
    assert not any(d.battistrada.presa)
print("OK", len(FONDI), 6**4)
