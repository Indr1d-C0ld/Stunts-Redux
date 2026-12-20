import os, tempfile

os.environ["SDL_VIDEODRIVER"] = "dummy"
from box import Box, pg
from prova_aderenza import campione, Danni, pack_into
from traguardi import Palmares
from meteo import evoluzione
from aderenza import pozza
from coppa import traccia

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
assert evoluzione(0) == (3, 1, 0, 0)
assert evoluzione(68) == (4, 0, 1, 1)
assert evoluzione(105)[2] == 0 and evoluzione(105)[3] > 0
assert evoluzione(144) == (3, 0, 0, 0)
x, z = next(
    (x, z) for x in range(0, 800, 5) for z in range(0, 800, 5) if pozza(x, z) > 0.95
)


def prova(m=0, vel=120, k=1, guida=True, velo=1):
    d = Danni()
    b = bytearray(campione(0, 120, [k, 1, 1, 1]))
    pack_into("<3h", b, 116, x, 0, z)
    b[43] = vel
    for t in range(2):
        d.passo(t, 20, bytes(b), "COUN", guida, meteo=4, mescola=m, velo=velo)
    return d.battistrada


assert prova().aqua[0] > 0.95 and not any(prova().aqua[1:])
assert prova().presa[0] < prova(1).presa[0]
for q in (prova(vel=40), prova(k=0), prova(k=5), prova(guida=False), prova(velo=0)):
    assert not any(q.aqua)
raw = traccia(2, 1)
for m in (0, 1):
    d = Danni()
    for t in range(2770, 2796):
        d.passo(t, 20, raw[t * 208 : t * 208 + 208], "COUN", True, meteo=4, mescola=m)
    a = max(d.battistrada.aqua)
    print(m, a)
    assert a == 1 if not m else 0 < a < 0.4
with tempfile.TemporaryDirectory() as td:
    p = Palmares(td)
    d = Danni()
    for t in range(10):
        d.passo(t, 20, campione(t, 0, [4] * 4), "COUN", True)
    assert d.moto.sporco > 0
    b = bytearray(campione(10, 0, [1] * 4))
    b[43] = 0
    d.passo(10, 20, b, "COUN", True)
    d.moto.sporco = 70
    d.gomme[0] = 58
    h = Box(p, d, "COUN")
    assert h.frame(0.05, True).get_bitsize() == 8
    h.sel = 5
    h.tasto(pg.K_RIGHT)
    assert h.tasto(pg.K_ESCAPE) and not d.sosta and p.dati["mescola"] == 0
    h = Box(p, d, "COUN")
    h.tasto(pg.K_x)
    h.sel = 4
    h.tasto(pg.K_RETURN)
    h.sel = 6
    h.tasto(pg.K_LEFT)
    assert h.tasto(pg.K_F5) and d.sosta
    assert Palmares(td).dati["taratura"] == 2
    for i in range(100):
        d.ripara(0.05)
        if not d.sosta:
            break
    assert not d.sosta and not d.moto.sporco and d.gomme[0] == 58
    h = Box(p, d, "COUN")
    h.tasto(pg.K_x)
    h.sel = 5
    h.tasto(pg.K_RIGHT)
    assert h.lavori() == 1
    h.frame(0.05, False)
print("Officina OK")
