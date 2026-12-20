"""Verifica profili, classifiche, iscrizione e arrivi su archivio temporaneo."""

import os, json
from tempfile import TemporaryDirectory
from types import SimpleNamespace

os.environ["SDL_VIDEODRIVER"] = "dummy"
from carriera import Carriera, pg
from coppa import calcola, TEMPI, traccia, PISTA
from traguardi import Palmares

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
for i, tt in enumerate(TEMPI, 1):
    assert tt[0] > tt[1] > tt[2]
    for j, t in enumerate(tt):
        raw = traccia(i, j)
        assert len(raw) == 208 * t // 6 and raw[-7] == 3
assert calcola([TEMPI[5][1]])[1][0] == 10
assert calcola([0])[1][0] == 0
assert calcola([130 * 120] * 3)[1][0] == 30
assert calcola([130 * 120] * 3)[0] == [2] * 6
assert calcola([190 * 120] * 3)[0] == [0] * 6
with TemporaryDirectory() as td:
    a = Palmares(td)
    a.premio(0)
    old = dict(a.dati)
    del old["coppa"]
    a.path.write_text(json.dumps(old))
    a = Palmares(td)
    assert a.ha(0) and not a.errore

    def gara(sec=140, hz=20, car="COUN", id=0, pista=PISTA, st=3, inizio=0):
        p = SimpleNamespace(
            modello=car,
            track=("DEFAULT", 128, 1),
            radio=SimpleNamespace(id=id, evento=0, inizio=0, esito=0),
            abilita=False,
            segnale=None,
            arrivo=0,
            extra=0,
            riporto=0,
            variante=pista,
        )
        a.passo(p)
        b = bytearray(208)
        b[194:198] = bytes([1] * 4)

        def invia(t):
            p.segnale = (t, hz, bytes(b))
            a.passo(p)
            a.passo(p)

        invia(inizio)
        b[43] = 88
        invia(inizio + 1)
        if a.coppa.corre:
            assert (
                a.coppa.posa(hz, hz)[1]
                == traccia(1, a.coppa.livelli[0])[19 * 208 : 20 * 208]
            )
            assert a.coppa.posa(200 * hz, hz) is None
            a.coppa.azione()
            assert a.coppa.s["attiva"]
        invia(sec * hz - 1)
        b[201] = st
        invia(sec * hz)
        p.arrivo = sec * hz if st == 3 else 0
        invia(sec * hz)
        invia(sec * hz + 1)

    gara()
    h = Carriera(a)
    h.tasto(pg.K_PAGEUP)
    assert h.tab == 4
    h.tasto(pg.K_RETURN)
    gara(car="PMIN")
    gara(pista="alterata")
    gara(id=1)
    gara(inizio=22)
    assert a.coppa.s["gare"] == []
    gara(hz=10)
    a = Palmares(td)
    assert a.coppa.s["gare"] == [16800]
    h = Carriera(a)
    h.tab = 4
    h.tasto(pg.K_RETURN)
    gara()
    assert len(a.coppa.s["gare"]) == 1
    h.tasto(pg.K_RETURN)
    gara(hz=30, st=1)
    gara(hz=40)
    assert a.coppa.s["gare"] == [16800, 0, 16800] and not a.coppa.s["attiva"]
    gara()
    for it in (True, False):
        h.frame(0, it)
    h.tasto(pg.K_RETURN)
    h.tasto(pg.K_UP)
    assert h.pagina == 1
    for j in (1, 2, 3, 0):
        h.tasto(pg.K_x)
        assert h.manche == j
        h.frame(0, True)
        h.frame(0, False)
    h.frame(0, False)
    h.tasto(pg.K_DOWN)
    gara(st=2)
    assert Palmares(td).coppa.s == dict(
        attiva=True,
        ombra=1,
        gare=[0],
        archivio=[[16800, 0, 16800]],
        strategie=0,
        parco={},
        crediti=655,
    )
    a.coppa.s["ombra"] = 7
    a.path.write_text(json.dumps(a.dati))
    assert Palmares(td).bloccato
print("Coppa OK")
