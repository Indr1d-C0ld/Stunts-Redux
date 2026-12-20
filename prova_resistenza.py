"""Verifica della stagione su profilo temporaneo e dei pannelli car0."""

import os, tempfile, json

os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
from types import SimpleNamespace
import numpy as np
from coppa import PISTA, calcola, Coppa, stagione
from prova_aderenza import campione, Danni
from traguardi import Palmares, SCHEDE
from box import Box, pg
from distacco import parti, registra, rottami, scopri
from officina import MODELLI, piega, ruote, quadro
from atlante import mesh
from bacheca import Bacheca
from scuderia import deposito, carica, valido

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
b = campione(1, 0, [1] * 4)
for car in MODELLI:
    d = Danni()
    d.passo(0, 20, b, car, True)
    base = piega(car, d)[0]
    for j, x, z in [(0, -0.96, 0.1), (1, 0.96, 0.1), (0, -0.2, 1)]:
        d.colpo(j, 65, "urto")
        d.sorgenti = [(0, j, 65, "urto", b, (x, z))]
        registra(d, car)
    assert set(d.persi) == {0, 2, 3, 4}
    v = piega(car, d)[0]
    for ids in ruote(car):
        assert np.allclose(
            np.linalg.norm(v[ids] - v[ids[0]], axis=1),
            np.linalg.norm(base[ids] - base[ids[0]], axis=1),
        )
    f = mesh(car + ":0", 0)[1]
    ids = sum(parti(car), ())
    assert len(set(ids)) == len(ids)
    assert not scopri(f, car, d.persi)[list(parti(car)[4]), 0].any()
    for t in (0, 3, 11, 45, 79):
        d.tick = t
        pezzi = list(rottami(car, d, f))
        assert len(pezzi) == 4
        for punti, facce, pos in pezzi:
            assert np.isfinite(punti + pos).all()
            assert (punti + pos)[:, 1].min() >= -7
            for r in facce:
                assert max(r[4 : 4 + r[0]]) < len(punti)
    for it in (True, False):
        quadro(car, d, it)
    a = deposito(d)
    assert valido(a)
    copia = Danni()
    carica(copia, json.loads(json.dumps(a)))
    assert not list(rottami(car, copia, f)) and deposito(copia) == a
    copia.lavori = 2
    for _ in range(400):
        copia.ripara(0.05)
    assert max(copia.telaio) > 0 and not max(copia.sosp)
    copia.lavori = 8
    for _ in range(550):
        copia.ripara(0.05)
    assert not copia.persi and not max(copia.telaio)
print("11 telai, 44 gruppi di pannelli")
legacy = dict(attiva=True, ombra=1, gare=[17000], archivio=[[18000] * 3])
c = Coppa(legacy, True)
assert c.classifica([17000]) == calcola([17000], True, False)
assert c.classifica(legacy["archivio"][0], 1) == calcola([18000] * 3, True, False)
assert calcola([17000], True)[0] != calcola([17000], True, False)[0]
with tempfile.TemporaryDirectory() as td:
    a = Palmares(td)
    a.coppa.azione()
    p = SimpleNamespace(
        modello="COUN",
        track=("DEFAULT", 128, 1),
        radio=SimpleNamespace(id=0, evento=0, inizio=0, esito=0),
        abilita=True,
        meteo=4,
        mescola=1,
        variante=PISTA,
        extra=0,
        riporto=0,
    )

    def invia(t, v=0, fine=False):
        q = bytearray(campione(min(t, 520), 0, [1] * 4))
        q[43] = v
        p.arrivo = t if fine else 0
        q[201] = 3 if fine else 0
        p.segnale = (t, 20, bytes(q))
        d.passo(*p.segnale, "COUN", True)
        a.passo(p)

    for giro in range(3):
        p.segnale = None
        a.passo(p)
        d = p.danni = Danni()
        invia(0)
        assert a.coppa.corre
        if giro == 0:
            invia(1, 110)
            d.battistrada.aqua[0] = 0.8
            d.moto.sporco = 65
            d.tick = 2
            p.segnale = (2, 20, b)
            a.passo(p)
            invia(3, 95)
            d.colpo(0, 64, "urto")
            d.sorgenti = [(3, 0, 64, "urto", b, (-1, 0.1))]
            registra(d, "COUN")
        if giro == 1:
            assert 2 in d.persi and max(d.telaio) > 0 and d.moto.sporco >= 50
            h = Box(a, d, "COUN")
            saldo = a.coppa.s["crediti"]
            a.coppa.s["crediti"] = 0
            assert not h.tasto(pg.K_F5) and not d.sosta
            h.frame(0.1, False)
            a.coppa.s["crediti"] = saldo
            costo = h.costo()
            assert costo > 0 and h.tasto(pg.K_F5) and d.sosta
            assert a.coppa.s["crediti"] == saldo - costo
            for t in range(1, 500):
                invia(t)
                if not d.sosta:
                    break
            assert not d.sosta and not d.persi and not max(d.telaio)
            assert not Palmares(td).coppa.s["parco"]["COUN"]["persi"]
        if giro == 2:
            assert not max(d.telaio)
        invia(520, 100)
        invia(2800, 110, True)
        a = Palmares(td)
        assert not a.bloccato and len(a.coppa.s["gare"]) == giro + 1
    assert all(a.ha(i) for i in range(96, 108)), [
        i for i in range(96, 108) if not a.ha(i)
    ]
    assert not a.ha(95)
    h = Bacheca(a)
    h.n = 0
    h.tasto(pg.K_PAGEUP)
    assert h.n == 96
    for i in range(96, 108):
        h.n = i
        for it in (True, False):
            h.frame(0.1, it)
    a.coppa.azione()
    assert a.coppa.s["crediti"] == 620 and not a.coppa.s["parco"]
print("Stagione, officina e trofei OK")
