"""Verifica della geometria di sterzo e della risposta per ruota."""

from struct import pack_into
from cinematica import Cinematica, FRENI, sterzata


def stato(t, freno, contatti=(1, 1, 1, 1), v=130):
    a = bytearray(208)
    pack_into("<HH", a, 42, v * 256, v * 256)
    a[194:198] = bytes(contatti)
    a[188] = int(freno)
    for i in range(4):
        pack_into("<3h", a, 116 + 6 * i, 20 * i, 2, t * (40 + i))
    return bytes(a)


for car in FRENI:
    l, r = sterzata(car, 100)
    assert 0 < l < r and sterzata(car, -100) == (-r, -l)
    m = Cinematica()
    m.passo(car, stato(0, False), 0, 20)
    m.passo(car, stato(1, False, v=100), 1, 20)
    assert m.beccheggio < 0 and not any(m.disco) and m.omega[0] != m.omega[1]
    m.passo(car, stato(2, True, (1, 0, 1, 1)), 2, 20)
    assert m.disco[0] > m.disco[2] > m.disco[1] == 0
    prima = m.fasi.copy()
    m.passo(car, stato(2, True, (1, 0, 1, 1)), 2, 20)
    assert m.fasi == prima
    omega = m.omega.copy()
    m.passo(car, stato(3, False, (0, 0, 0, 0)), 3, 20)
    assert all(0 < x < y for x, y in zip(m.omega, omega))
    for t in range(4, 240):
        m.passo(car, stato(t, True, v=175), t, 20)
    assert max(m.disco) > 65
    m.passo(car, stato(0, False), 0, 20)
    assert not any(m.disco) and not any(m.fasi)
print("OK", len(FRENI))
