"""Verifica i colpi differiti, il carico per ruota e il riavvolgimento."""

from struct import pack_into
from danni import Danni
from cinematica import FRENI
from tatto import impulso
from appoggi import impulsi

for car in FRENI:
    for hz in (10, 20):
        d = Danni()
        old = bytearray(208)
        pack_into("<4h", old, 76, 1050, 630, 900, 450)
        d.passo(0, hz, bytes(old), car, True)
        old[194:198] = bytes([1, 2, 3, 4])
        d.passo(1, hz, bytes(old), car, True)
        assert not d.colpi
        b = old.copy()
        b[207] = 32
        pack_into("<2h", b, 76, 0, 0)
        assert impulsi(old, b, hz) == (50, 30, 0, 0)
        assert impulso(old, b, 2, hz)[0] == 0.9
        d.passo(2, hz, bytes(b), car, True)
        assert d.sosp[0] > 0 and not any(d.sosp[1:])
        assert len(d.colpi) == 2
        old = b.copy()
        pack_into("<2h", b, 80, 0, 0)
        assert impulsi(old, b, hz) == (0, 0, 60, 30)
        d.passo(3, hz, bytes(b), car, True)
        assert d.sosp[2] > d.sosp[0] and not d.sosp[3]
        d.passo(3, hz, bytes(b), car, True)
        d.passo(4, hz, bytes(b), car, True)
        assert len(d.colpi) == 4
        assert impulso(b, b, 4, hz) == (0, 0)
        d.passo(0, hz, bytes(b), car, True)
        assert not d.atterraggi and not d.colpi
print("OK", len(FRENI) * 2)
