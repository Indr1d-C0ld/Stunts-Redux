"""Verifica tutte le condizioni senza toccare il salvataggio del giocatore."""

from tempfile import TemporaryDirectory
from types import SimpleNamespace
from struct import pack_into
import os

os.environ["SDL_VIDEODRIVER"] = "dummy"
from traguardi import Palmares, AUTO, SCHEDE
from bacheca import Bacheca, icona, pg
from danni import Danni

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
assert len({pg.image.tobytes(icona(i), "RGB") for i in range(len(SCHEDE))}) == len(
    SCHEDE
)
with TemporaryDirectory() as td:
    a = Palmares(td)
    h = Bacheca(a)
    radio = SimpleNamespace(id=0, esito=0, evento=0, inizio=0)
    p = SimpleNamespace(segnale=None, radio=radio, abilita=True)

    def nuova(n):
        global t, d
        p.modello = AUTO[n % 11]
        p.track = (str(n), 1, 2)
        radio.id = n % 6 + 1
        t = 0
        d = p.danni = Danni()
        p.segnale = None
        a.passo(p)
        passo(0)

    def passo(
        v=120, w=(1, 1, 1, 1), st=0, gear=4, slip=0, steer=0, brake=0, muro=0, tocco=0
    ):
        global t
        b = bytearray(208)
        b[43] = v
        b[194:198] = bytes(w)
        b[190] = gear
        b[188] = brake
        b[199] = slip
        b[200] = tocco
        b[201] = st
        b[207] = muro
        pack_into("<h", b, 32, steer)
        p.arrivo = t if st == 3 else 0
        d.tick = t
        p.segnale = (t, 20, bytes(b))
        a.passo(p)
        a.passo(p)
        t += 1

    nuova(0)
    assert not a.coda
    passo(30)
    assert list(a.coda) == [0, 72]
    before = h.frame(0.1, True)
    h.tasto(pg.K_n)
    assert not a.coda and not Palmares(td).dati["avvisi"]
    h.tasto(pg.K_n)
    passo(200, gear=5)
    passo(120, gear=3)
    for i in range(201):
        passo()
    for j in range(5):
        for k in range(245):
            passo(w=(0,) * 4)
        passo(w=(4,) * 4)
    for j in range(101):
        passo(w=(4,) * 4)
    for j in range(45):
        passo(w=(2, 2, 3, 3), slip=1, steer=(-1) ** j * 30)
    passo(brake=1)
    passo(5, brake=1)
    passo(muro=16)
    passo(tocco=1)
    radio.evento = 5
    radio.inizio = t
    passo()
    d.coperture.olio[0] = 1
    d.coperture.scoppio[0] = t
    d.coperture.pressione[0] = 0
    d.coperture.cerchio[0] = 50
    d.scocca[0] = 50
    d.sosp[0] = 70
    d.disci = 80
    d.vetro = 20
    d.persi[0] = True
    d.circuiti.livelli = [75, 80]
    passo(45)
    d.sosta = True
    passo(0)
    for _ in range(400):
        d.ripara(0.05)
    passo(0)
    passo(st=2)
    for j in range(1, 21):
        nuova(j)
        passo(80)
        passo(st=3)
        passo(st=3)
    assert a.dati["arrivi"] == 20
    nuova(0)
    for k in range(38000):
        passo(200)
    a.salva()
    r = Palmares(td)
    assert all(r.ha(i) for i in range(96)), [
        (i, v[0][0]) for i, v in enumerate(SCHEDE) if not r.ha(i)
    ]
    assert not r.coda
    for i in range(len(SCHEDE)):
        h.n = i
        for it in (True, False):
            assert h.frame(0.1, it).get_bitsize() == 8
        h.notifica(before, 3, True)
    assert not a.coda
    r.path.write_text("{")
    broken = Palmares(td)
    broken.premio(0)
    broken.salva()
    assert broken.errore and r.path.read_text() == "{"
print("OK 96")
