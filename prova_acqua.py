"""Ingresso parziale, immersione, riavvolgimento e radio."""

import numpy as np
from aderenza import FONDI
from danni import Danni
from particelle import nube
from piloti import Radio, voce
from prova_aderenza import campione
from tatto import impulso

for auto in FONDI:
    for hz in (10, 20):
        d = Danni()
        for t in range(5):
            b = bytearray(campione(t, 0, [5] * t + [1] * (4 - t)))
            if t == 4:
                b[201] = 2
                b[43] = 0
            d.passo(t, hz, bytes(b), auto, True)
            if t:
                assert impulso(old, b, t, hz)[0] > 0
                assert {r[1] for r in d.battistrada.acqua} == set(range(t))
            assert d.incidente == (4 if t == 4 else None)
            old = b
        assert not d.sorgenti and impulso(b, b, 5, hz) == (0, 0)
        v, f = nube(d, auto, np.zeros(3), b)
        assert np.isfinite(v).all() and len(v) <= 256 and 2 in f[:, 3]
        for t in range(5, 5 + 2 * hz):
            d.passo(t, hz, bytes(b), auto, True)
        assert not d.battistrada.acqua and d.incidente == 4
        d.passo(0, hz, campione(0, 0, [1] * 4), auto, True)
        assert d.incidente is None
for it in (True, False):
    assert len({voce(i, 10, it) for i in range(1, 7)}) == 6
for i in range(1, 7):
    radio = Radio()
    radio.aggiorna(0, i, 1, 20, campione(0, 0, [1] * 4), b)
    assert radio.evento == 10
print("OK", len(FONDI), "auto, 2 frequenze, 6 piloti")
