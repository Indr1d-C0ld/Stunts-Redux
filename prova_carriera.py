"""Simulazione con profilo temporaneo e galleria facoltativa."""

import os, sys, json
from tempfile import TemporaryDirectory
from types import SimpleNamespace

os.environ["SDL_VIDEODRIVER"] = "dummy"
from carriera import Carriera, pg, AUTO, render3d
from traguardi import Palmares
from storico import tempo

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
with TemporaryDirectory() as td:
    a = Palmares(td)
    a.premio(0)
    old = dict(a.dati)
    del old["carriera"]
    a.path.write_text(json.dumps(old))
    a = Palmares(td)
    assert a.ha(0) and not a.errore
    s = a.registro.s

    def gara(
        sec,
        hz=20,
        esito=3,
        altro=3,
        delta=1,
        extra=0,
        var="548c180fd970",
        pil=1,
        car="COUN",
        inizio=0,
    ):
        p = SimpleNamespace(
            modello=car,
            track=("DEFAULT", 1, 1),
            radio=SimpleNamespace(id=pil, evento=0, inizio=0, esito=0),
            abilita=False,
            segnale=None,
            arrivo=0,
            arrivo_rivale=0,
            extra=0,
            riporto=0,
            variante=var,
        )
        a.passo(p)
        b = bytearray(208)
        b[194:198] = bytes([1] * 4)

        def invia(t):
            p.segnale = (t, hz, bytes(b))
            a.passo(p)
            a.passo(p)

        invia(inizio)
        b[43] = 94 + sec % 15
        invia(inizio + 1)
        invia(sec * hz - 1)
        p.riporto = 30 * hz
        t = sec * hz - p.riporto
        invia(t)
        p.extra = extra * hz
        p.arrivo = (sec + extra) * hz if esito == 3 else 0
        p.arrivo_rivale = (sec + delta) * hz if altro == 3 else 0
        p.radio.esito = altro
        b[201] = esito
        invia(t)

        return p

    gara(70, 10, extra=3)
    gara(75, 30, delta=0)
    gara(69, 40, altro=2)
    gara(71, 20, esito=1, altro=1)
    gara(62, 20, esito=2)
    attesa = gara(61, 20, altro=0, var="123456789abc")
    assert s["rivali"]["1"]["vittorie"] == 1
    attesa.arrivo_rivale = 62 * 20
    attesa.radio.esito = 3
    a.passo(attesa)
    a.passo(attesa)
    gara(64, pil=0, car="PMIN")
    gara(48, inizio=22)
    assert len(s["record"]) == 3 and len(s["ultime"]) == 5
    assert tempo(next(iter(s["record"].values()))["tempo"]) == "01:09.000"
    assert s["auto"]["COUN"]["partenze"] == 6
    assert s["rivali"]["1"] == dict(
        partenze=6, vittorie=2, sconfitte=2, pari=1, sorpassi=0, contatti=0
    ), s
    h = Carriera(a)
    for k in (pg.K_DOWN, pg.K_RETURN, pg.K_TAB, pg.K_RETURN):
        h.tasto(k)
    assert (
        Palmares(td).registro.s == s
        and s["distintivo"] == 0
        and s["livree"]["COUN"] == 9
    )
    for it in (False, True):
        gallery = pg.Surface((800, 480))
        for h.tab in range(4):
            screen = h.frame(0, it)
            gallery.blit(screen, (h.tab % 2 * 400, h.tab // 2 * 240))
            if "--anteprima" in sys.argv and it and not h.tab:
                pg.image.save(pg.transform.scale(screen, (1200, 720)), "Garage.png")
        if "--anteprima" in sys.argv and it:
            pg.image.save(gallery, "Carriera.png")
    h.tab = 1
    for _ in range(12):
        h.tasto(pg.K_DOWN)
        h.frame(0, False)
        h.frame(0, True)
    assert h.scheda_auto == 0
    for i in range(22):
        gara(75 + i)
    assert len(s["ultime"]) == 20 and s["ultime"][0]["tempo"] == 96 * 120
    for car in AUTO:
        imgs = {
            pg.image.tobytes(
                render3d(car + ":0", (234, 123), 1.0, 0.215, 0, paint=c, spin=0), "RGB"
            )
            for c in range(64)
        }
        print(car, len(imgs))
        assert len(imgs) == 64
    s["distintivo"] = 100
    a.path.write_text(json.dumps(a.dati))
    assert Palmares(td).bloccato
print("Carriera OK")
