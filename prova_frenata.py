"""Verifica di misura, annullamento, raffreddamento e filtro dei freni."""

from danni import Danni
from frenata import perdita
from struct import pack_into


def stato(t, vel=60, freno=True):
    a = bytearray(208)
    pack_into("<iii", a, 0, 3 * t, 0, 4 * t)
    pack_into("<HH", a, 42, vel * 256, vel * 256)
    a[194:198] = bytes([1] * 4)
    a[188] = int(freno)
    return a


assert perdita([95, 0, 0, 0]) > perdita([0, 0, 95, 0]) > 0
assert perdita([100] * 4) == 0.24 and not perdita([60] * 4)
for hz in [10, 20, 30, 40]:
    for motivo in ("stop", "aria", "muro", "urto", "gas", "riavvio", "salto"):
        d = Danni()

        def passo(t, b):
            d.passo(t, hz, bytes(b), "COUN", True)

        passo(0, stato(0, freno=False))
        passo(1, stato(1))
        passo(2, stato(2, freno=False))
        b = stato(3, 0)
        if motivo == "aria":
            b[194:198] = bytes(4)
        if motivo == "muro":
            b[207] = 16
        if motivo == "urto":
            b[200] = 1
        if motivo == "gas":
            b[189] = 1
            b[188] = 0
        passo(0 if motivo == "riavvio" else hz if motivo == "salto" else 3, b)
        if motivo == "stop":
            assert d.frenata.fine == 3 and d.frenata.celle == 15 / 65536
            for t in range(4, 4 + hz * 2):
                passo(t, stato(t, 0))
            assert d.frenata.inizio is None, (
                hz,
                motivo,
                d.frenata.inizio,
                d.frenata.fine,
            )
        else:
            assert d.frenata.inizio is None, (
                hz,
                motivo,
                d.frenata.inizio,
                d.frenata.fine,
            )
    d = Danni()
    passo(0, stato(0))
    d.moto.disco[:] = [99] * 4
    for t in range(1, 25 * hz):
        passo(t, stato(t, 0, False))
        assert d.filtro(274) == d.filtro(274)
    assert not perdita(d.moto.disco)
print("OK")
