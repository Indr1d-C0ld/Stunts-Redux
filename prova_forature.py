"""Verifica della pressione, delle due auto e del contatto continuo."""

from danni import Danni
from officina import MODELLI, quadro, pg
from prova_aderenza import campione
from cinematica import meccanica
from atlante import mesh
from colpi_audio import Colpi
from forature import Olio
from struct import pack_into
import numpy as np

# Impulsi riproducibili per verificare il pan anche senza campioni privati.
from unittest.mock import patch

impulso = np.exp(-np.arange(4096) / 160)
fixture = patch(
    "colpi_audio.banco",
    return_value={k: impulso for k in ("botta", "fondo", "striscio")},
)
fixture.start()
pg.font.init()
for car in MODELLI:
    for i in range(4):
        d = Danni()
        b = campione(0, 0, [1] * 4)
        d.passo(0, 20, b, car, True)
        d.colpo(i, 60, "urto")
        c = Colpi()
        c.render(b, 0, 20, 0, d)
        for t in range(1, 81):
            b = campione(t, 0, [1] * 4)
            d.passo(t, 20, b, car, True)
            y = c.render(b, t, 20, 2400, d)
            if t == 20:
                assert 75 < d.coperture.pressione[i] < 85
            if d.coperture.scoppio[i] == t:
                assert c.eventi == ["botta", "fondo"]
                assert (np.linalg.norm(y[:, 0]) > np.linalg.norm(y[:, 1])) == (
                    i in (0, 3)
                )
        g = d.coperture
        assert g.pressione[i] == 0 and sum(g.pressione) == 300 and g.cerchio[i] > 18
        assert g.scoppio[i] == 65
        f = meccanica(mesh(car + ":0", 0)[1], car, d.moto, b)
        ruote = f[f[:, 1] == 12, 12]
        assert (ruote[i] >> 8) & 255 == 100 and (ruote[i] >> 16) > 0
        assert sum(ruote > 255) == 1
        quadro(car, d, True)
        quadro(car, d, False)
        stop = bytearray(b)
        stop[43] = 0
        d.passo(81, 20, bytes(stop), car, True)
        d.assistenza()
        for t in range(82, 340):
            d.passo(t, 20, bytes(stop), car, True)
        assert not d.sosta and min(g.pressione) == 100 and not any(g.cerchio + g.foro)
        d.colpo(i, 80, "urto")
        assert g.scoppio[i] == 339
        d.passo(0, 20, b, car, True)
        assert min(d.coperture.pressione) == 100

for hz in (10, 20):
    o = Olio()
    o.versa(0, np.array([0, 7.5, 20]), np.eye(3), 0.4)
    assert o.contatto(hz, hz, (0, 2, 0), (0, 2, 40)) == 1
    assert not o.contatto(hz, hz, (0, 8, 0), (0, 8, 40))
    assert not o.contatto(hz, hz, (0, 2, 0), (0, 2, 300))
    assert not o.contatto(1, hz, (0, 2, 0), (0, 2, 40))
    o.aggiorna(6 * hz, hz)
    assert not o.macchie
    d = Danni()
    for t in range(2 * hz):
        b = bytearray(campione(0, 390, [1, 1, 1, 1]))
        a = bytearray(b)
        pack_into("<iii", a, 0, 0, 480, 0)
        pack_into("<iii", b, 0, 500 * 64, 480, 0)
        # Motore posteriore della Countach rivale. Passa solo la ruota 0.
        pack_into("<3h", b, 116, 3, 2, -21)
        a[199] = 1
        pack_into("<hh", a, 68, 1, 420)
        d.passo(t, hz, bytes(b), "COUN", True, ("COUN", "COUN", bytes(a)))
        d.rivale.motore = 75
    assert d.olio.macchie and d.rivale.olio is d.olio
    assert d.coperture.olio[0] > 0.95 and not any(d.coperture.olio[1:])
    assert d.battistrada.presa[0] < 0.4 and d.battistrada.taglio > 0
    assert not any(d.rivale.battistrada.slitta)
    d.passo(0, hz, bytes(b), "COUN", True)
    assert not d.olio.macchie
print("OK 44 + 2")

# La distanza sullo pneumatico a terra avanza solo con appoggio.
d = Danni()
from particelle import nube
from contatti import posizione

for t in range(35):
    b = campione(t, 0, [0 if t < 15 else 1, 1, 1, 1])
    d.passo(t, 20, b, "COUN", True)
    if t == 0:
        d.colpo(0, 80, "urto")
    if t == 15:
        assert not d.coperture.persa[0]
assert d.coperture.persa == [True, False, False, False]
v, f = nube(d, "COUN", posizione(b)[0], b)
assert any((r[1] == 13 and r[2] == 47) for r in f) and len(v) <= 256
d.motore = 65
d.radiatore = 50
d.stato = 1
v, f = nube(d, "COUN", posizione(b)[0], b)
assert any(r[1] == 14 and r[2] == 46 for r in f) and len(v) <= 256
fixture.stop()
