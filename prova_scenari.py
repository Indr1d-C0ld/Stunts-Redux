"""Confronto a visuale fissa utilizzando il fotogramma della Countach."""

import os

os.environ["SDL_VIDEODRIVER"] = "dummy"
from types import SimpleNamespace
import pygame as pg
import numpy as np
from orizzonti import animazione, fascia
from abitacolo import render

pg.display.init()
pg.display.set_mode((320, 200))
s = pg.image.load("prove_auto/00-dos.png").convert()
orig = pg.image.tobytes(s, "RGB")
p = SimpleNamespace(modello="COUN", it=True, last=(42, 20, 0, 0, 5597, 1))
sheet = pg.Surface((640, 600))
sheet.blit(s, (0, 0))
for i in range(5):
    p.vista = (
        i,
        160,
        65,
        230,
        171,
        0,
        320,
        9,
        130,
        16384,
        0,
        0,
        0,
        16384,
        0,
        0,
        0,
        16384,
    )
    out = render(s, p)
    assert pg.image.tobytes(s, "RGB") == orig
    assert not np.array_equal(animazione(i, 0), animazione(i, 3))
    print(i, len(np.unique(pg.surfarray.array2d(out))))
    sheet.blit(out, ((i + 1) % 2 * 320, (i + 1) // 2 * 200))
pg.image.save(sheet, "Scenari.png")

# Il cielo segue la vista, anche in inversione. Il ritaglio resta vincolante.
from orizzonti import dipingi

base = np.full((200, 320), 0x5DFFFF, dtype=np.uint32)
for mat in (
    (16384, 0, 0, 0, 16384, 0, 0, 0, 16384),
    (-16384, 0, 0, 0, -16384, 0, 0, 0, 16384),
    (0, -16384, 0, 16384, 0, 0, 0, 0, 16384),
    (16384, 0, 0, 0, 0, 16384, 0, -16384, 0),
):
    vista = (2, 160, 65, 230, 171, 0, 320, 9, 130, *mat)
    a = base.copy()
    assert dipingi(a, vista, 22, 20)
    assert np.array_equal(a[:9], base[:9]) and np.array_equal(a[130:], base[130:])
    assert not np.any(a[9:130] == 0x5DFFFF)
    b = base.copy()
    assert dipingi(b, vista, 44, 40) and np.array_equal(a, b)
assert not dipingi(base, None, 1, 20)
assert np.all(base == 0x5DFFFF)
