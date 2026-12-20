"""Verifica di guasti per lato, raffreddamento, usura, riavvolgimento e sosta."""

from guasti import LUCI
from danni import Danni
from officina import piega, MODELLI, ruote, quadro, pg
from cinematica import meccanica
from atlante import mesh
from particelle import nube
from contatti import posizione
import numpy as np
from struct import pack_into

pg.font.init()
assert LUCI.keys() == MODELLI.keys()
b = bytearray(208)
b[188] = 1
b[194:198] = bytes([1] * 4)
pack_into("<H", b, 34, 4000)
b = bytes(b)
for car, luci in LUCI.items():
    d = Danni()
    d.passo(0, 20, b, car, True)
    f = mesh(car + ":0", 0)[1]
    base = meccanica(f, car, d.moto, b)
    for i, ids in enumerate(luci):
        if not ids:
            continue
        for q in (23, 55):
            danno = [0] * 4
            danno[i] = q
            if car == "PMIN":
                danno[2:] = [q, q]
            mod = meccanica(f, car, d.moto, b, danno)
            assert set(np.flatnonzero(np.any(mod != base, axis=1))) == set(ids)
            for j in ids:
                assert 3 <= mod[j, 0] <= 8
                if mod[j, 3] in (31, 32):
                    assert mod[j, 2] == (q < 38)
                else:
                    assert mod[j, 3] == (33 if q < 38 else 34)
    d.scocca[0] = 85
    v = piega(car, d)[0]
    d.sosp[0] = 90
    v2 = piega(car, d)[0]
    assert np.isfinite(v2).all() and np.any(v2 != v)
    for ids in ruote(car):
        assert np.allclose(
            np.linalg.norm(v[ids] - v[ids[0]], axis=1),
            np.linalg.norm(v2[ids] - v2[ids[0]], axis=1),
        )
    for it in (True, False):
        quadro(car, d, it)
for hz in (10, 20):
    d = Danni()
    d.passo(0, hz, b, "COUN", True)
    d.motore = 65
    d.radiatore = 78
    for t in range(1, 10 * hz + 1):
        d.passo(t, hz, b, "COUN", True)
        p = posizione(b)[0]
        v, f = nube(d, "COUN", p, b)
        assert len(v) <= 256 and np.isfinite(v).all()
    livelli = d.circuiti.livelli.copy()
    d.passo(t, hz, b, "COUN", True)
    assert livelli == d.circuiti.livelli and max(livelli) < 80
    if hz == 10:
        ref = livelli
    else:
        assert np.allclose(ref, livelli)
    d.assistenza()
    for k in range(t + 1, t + 12 * hz):
        d.passo(k, hz, b, "COUN", True)
    assert not d.sosta and d.circuiti.livelli == [100, 100] and not d.circuiti.tracce
    d.circuiti.livelli = [0, 0]
    for k in range(k + 1, k + hz * 2):
        d.passo(k, hz, b, "COUN", True)
    assert d.calore > 5 and d.motore > 1
    d.passo(0, hz, b, "COUN", True)
    assert d.circuiti.livelli == [100, 100] and not d.circuiti.tracce
print("OK", len(LUCI), ref)
