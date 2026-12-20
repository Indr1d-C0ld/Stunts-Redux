"""Verifica delle due estremità di tutti i modelli, senza scritture DOS."""

from danni import Danni
from distacco import PANNELLI, registra, rottami, scopri
from officina import MODELLI, quadro, pg
from atlante import mesh
import numpy as np

pg.font.init()
assert set(PANNELLI) == set(MODELLI)
for car, gruppi in PANNELLI.items():
    raw, f, *_ = mesh(car + ":0", 0)
    orig = f.copy()
    for coda, ids in enumerate(gruppi):
        d = Danni()
        b = bytes(208)
        d.passo(0, 20, b, car, True)
        d.vel = 100
        d.scocca[2 * coda] = 60
        for q, z in ((25, 1), (70, 0.1), (44, 1 - 2 * coda)):
            d.sorgenti = [(0, 2 * coda, q, "urto", b, (0.48, z))]
            registra(d, car)
            assert bool(d.persi) == (q == 44 and abs(z) == 1)
        assert list(d.persi) == [coda]
        rad = d.radiatore
        registra(d, car)
        assert d.radiatore == rad and bool(rad) == (not coda)
        vis = scopri(f, car, d.persi)
        assert set(np.flatnonzero(f[:, 0] != vis[:, 0])) == set(ids)
        assert sum(vis[:, 1] == 12) == sum(f[:, 1] == 12)
        for j in ids:
            row = f[j]
            assert 3 <= row[0] <= 8 and row[1] != 12
            assert (
                raw[row[4 : 4 + row[0]], 2].mean() * (1 - 2 * coda)
                > 0.58 * abs(raw[:, 2]).max()
            )
        for tick in (0, 1, 5, 13, 35, 79):
            d.tick = tick
            v, facce, p = next(rottami(car, d, f))
            assert np.isfinite(v + p).all() and (v + p)[:, 1].min() >= -7
            for row in facce:
                assert max(row[4 : 4 + row[0]]) < len(v)
        for it in (False, True):
            quadro(car, d, it)
        d.tick = 80
        assert not list(rottami(car, d, f))
        cuts = 0
        for t in range(100):
            d.tick = t
            cuts += not d.filtro(273)
        assert cuts == 9 * coda
        d.guida = False
        assert d.filtro(273)
        for _ in range(240):
            d.ripara(0.05)
        assert not d.persi and not d.radiatore
        assert np.array_equal(f, orig)
print("OK 22")
