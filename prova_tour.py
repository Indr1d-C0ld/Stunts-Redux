"""Verifica il Tour su un salvataggio temporaneo e confronta le tre condizioni."""

from tempfile import TemporaryDirectory
from types import SimpleNamespace
import os, json

os.environ["SDL_VIDEODRIVER"] = "dummy"
from carriera import Carriera, pg
from coppa import calcola, CALENDARIO, GRIGLIE, traccia
from traguardi import Palmares
from prova_aderenza import campione, Danni, FONDI
from meteo import vetro

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
for k in (1, 2):
    for i, tt in enumerate(GRIGLIE[k], 1):
        assert tt[0] > tt[1] > tt[2]
        for j, t in enumerate(tt):
            raw = traccia(i, j, k)
            assert len(raw) == 208 * (t // 6 - (80 if k == 1 else 0)) and raw[-7] == 3
assert calcola([120 * 120] * 3, True)[1][0] == 21
with TemporaryDirectory() as td:
    a = Palmares(td)
    h = Carriera(a)
    h.tasto(pg.K_PAGEUP)
    h.tasto(pg.K_RETURN)
    h.tasto(pg.K_PAGEUP)
    assert h.tab == 5
    h.tasto(pg.K_RETURN)
    h.tasto(pg.K_r)
    assert not a.coppa.s["attiva"] and a.tour.s["attiva"]

    def prova(n, sec, esito=3):
        pista, car, var, clima = CALENDARIO[n]
        p = SimpleNamespace(
            modello=car,
            track=(pista, 128, 1),
            radio=SimpleNamespace(id=0, evento=0, inizio=0, esito=0),
            abilita=False,
            segnale=None,
            arrivo=0,
            extra=0,
            riporto=0,
            variante=var,
        )
        a.passo(p)
        b = bytearray(campione(1, 0, [1] * 4))

        def invia(t):
            p.segnale = (t, 20, bytes(b))
            a.passo(p)
            a.passo(p)

        invia(0)
        invia(1)
        if a.tour.corre:
            assert n == a.tour.tappa
            assert (a.tour.posa(80, 20) is None) == (n == 1)
            assert a.tour.posa(81, 20)
            h.notifica(h.frame(0, True), 0.05, True)
        p.arrivo = sec * 20 if esito == 3 else 0
        b[201] = esito
        invia(sec * 20)
        h.notifica(h.frame(0, False), 0.05, False)

    prova(0, 143)
    prova(2, 141)
    assert len(a.tour.s["gare"]) == 1
    a = Palmares(td)
    h = Carriera(a)
    h.tab = 5
    assert a.dati["meteo"] == 1
    prova(1, 191)
    prova(2, 154)
    assert (
        a.tour.s["gare"] == [143 * 120, 191 * 120, 154 * 120] and not a.tour.s["attiva"]
    )
    for _ in range(4):
        h.tasto(pg.K_x)
        h.frame(0.1, True)
        h.frame(0.1, False)
    h.tasto(pg.K_RETURN)
    h.tasto(pg.K_UP)
    h.frame(0.1, True)
    assert Palmares(td).tour.s == a.tour.s
    assert not a.coppa.s["gare"]
for car in FONDI:
    ticks = []
    for meteo, guida in ((0, True), (1, True), (2, True), (1, False)):
        d = Danni()
        n = 0
        for t in range(101):
            d.passo(t, 20, campione(t, 350, [1] * 4), car, guida, meteo=meteo)
            if t:
                n += d.filtro(276)
        ticks.append(n)
    assert ticks[0] == ticks[2] == ticks[3] == 100 and ticks[1] < 100, ticks
for m in (1, 2):
    s = pg.Surface((320, 200))
    s.fill(0x99AABB)
    vetro(s, (0, 0, 320, 90), SimpleNamespace(last=(13, 20), meteo=m, velocita=90))
    assert s.get_at((10, 95))[:3] == (153, 170, 187) and s.get_at((20, 40))[:3] != (
        153,
        170,
        187,
    )
print("Tour OK", ticks)
