"""Verifiche dei kit e dei pannelli mobili, senza profilo personale."""

import os, tempfile

os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
import numpy as np
from box import Box, pg
from distacco import articola, parti, registra, rottami
from atlante import mesh
from officina import MODELLI, quadro
from cinematica import passaruota
from traguardi import Palmares
from carriera import Carriera
from scuderia import deposito, carica, valido
from prova_aderenza import campione, Danni
from particelle import nube
from ritmo import risposta, BASE

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
b = campione(1, 0, [1] * 4)
for car in MODELLI:
    d = Danni()
    d.passo(0, 20, b, car, True)
    for i, x, z in [(0, -0.96, 0.1), (1, 0.96, 0.1), (0, -0.2, 1)]:
        d.colpo(i, 24, "urto")
        d.sorgenti = [(0, i, 24, "urto", b, (x, z))]
        registra(d, car)
    assert set(d.cerniere) == ({4} if car == "PMIN" else {2, 3, 4})
    assert not d.persi
    for t in range(1, 12):
        d.passo(t, 20, b, car, True)
    v, f, *_ = mesh(car + ":0", 0)
    v = passaruota(car, v)
    punti, facce = articola(v, f, car, d)
    assert len(v) < len(punti) <= 512 and np.array_equal(v, punti[: len(v)])
    for k in d.cerniere:
        for i in parti(car)[k]:
            idx = f[i, 4 : 4 + f[i, 0]]
            r = facce[i, 4 : 4 + facce[i, 0]]
            ind = (r & 255) | ((r >> 8) & 256)
            assert min(ind) >= len(v) and max(ind) < len(punti)
            assert np.allclose(
                np.linalg.norm(punti[ind] - punti[ind[0]], axis=1),
                np.linalg.norm(v[idx] - v[idx[0]], axis=1),
                atol=0.001,
            )
    quadro(car, d, True)
    assert valido(deposito(d))
    for t in range(12, 255):
        d.passo(t, 20, b, car, True)
        if not d.cerniere:
            break
    assert not d.cerniere and 4 in d.persi
    assert list(rottami(car, d, f))
for i in range(1, 7):
    assert risposta(i, b, b, 0, 0, None) == (BASE[i], 0)
    assert risposta(i, b, b, 1, 1, None)[0] < BASE[i]
    assert risposta(i, b, b, 0, 0, -140)[1] in (3, 6)
    assert risposta(i, b, b, 0, 0, 140)[1] in (4, 6)
    assert risposta(i, b, b, 0, 0, None, 51)[1] == 5


def prova(kit=0, pioggia=0):
    d = Danni()
    a = bytearray(campione(0, 700, [1, 1, 0, 0]))
    a[188] = 1
    a[45] = 100
    d.passo(0, 20, bytes(a), "COUN", True)
    d.kit = kit
    d.calore = 95
    d.moto.disco = [65.0] * 4
    d.colpo(0, 16, "terra")
    for t in range(1, 144):
        d.passo(t, 20, bytes(a), "COUN", True, meteo=pioggia)
    return d


d = prova()
g = d.battistrada.gradi
assert g[0] > g[1] > g[2] and max(prova(pioggia=1).battistrada.gradi) < g[0]
assert d.battistrada.calo[0] and d.gomme[0] > d.gomme[1]
kit = prova(7)
assert kit.disci < d.disci and kit.calore < d.calore and kit.sosp[0] < d.sosp[0]
d.telaio = [90] * 4
d.passo(144, 20, b, "COUN", True)
assert all(d.sfrega)
assert nube(d, "COUN", np.zeros(3), b)
d.passo(145, 20, campione(2, 0, [0] * 4), "COUN", True)
assert not any(d.sfrega)
with tempfile.TemporaryDirectory() as td:
    a = Palmares(td)
    h = Carriera(a)
    h.tab = 6
    h.opzione = 4
    h.tasto(pg.K_RETURN)
    assert Palmares(td).dati["adattivi"]
    d = Danni()
    fermo = bytearray(b)
    fermo[43] = 0
    d.passo(0, 20, bytes(fermo), "COUN", True)
    a.coppa.corre = True
    a.coppa.vettura = d
    h = Box(a, d, "COUN")
    h.tasto(pg.K_TAB)
    for i in range(6):
        h.tasto(pg.K_LEFT)
        h.frame(0.1, True)
        h.frame(0.1, False)
        h.tasto(pg.K_DOWN)
    assert h.costo() == 395
    h.tasto(pg.K_ESCAPE)
    assert not d.kit and a.coppa.s["crediti"] == 620
    assert h.tasto(pg.K_F5)
    assert d.kit == 15 and d.livrea == 63
    a = Palmares(td)
    assert a.coppa.s["crediti"] == 225 and not a.errore
    d = Danni()
    d.passo(0, 20, bytes(fermo), "COUN", True)
    carica(d, a.coppa.s["parco"]["COUN"])
    assert d.kit == 15
    a.coppa.corre = True
    a.coppa.vettura = d
    d.gomme[1] = 85
    h = Box(a, d, "COUN")
    assert h.scorta() and not h.costo()
    assert h.tasto(pg.K_F5) and d.kit == 7
print("OK 11 modelli, cerniere e distacco, temperatura, rivali, kit e scorte")
