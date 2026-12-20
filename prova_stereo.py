"""Verifica isolamento, mute, direzione, distanze e riavvio del replay."""

from struct import pack_into
import tempfile
from pathlib import Path
import numpy as np
from suono import Motori, ROOT
from voci_dos import separa_motori

with tempfile.TemporaryDirectory() as d:
    p = Path(d) / "EGA.CMN"
    for old in [b"diverso", (ROOT / "lingue/EN/EGA.CMN").read_bytes()]:
        p.write_bytes(old)
        try:
            with separa_motori(p.parent, True) as active:
                assert active == (len(old) > 100)
                assert active == (p.read_bytes() != old)
                raise InterruptedError
        except InterruptedError:
            pass
        assert p.read_bytes() == old


def auto(x, rpm):
    b = bytearray(208)
    pack_into("<i", b, 0, x * 64)
    pack_into("<H", b, 34, rpm)
    b[189] = 1
    return bytes(b)


zero = bytes(2400 * 4)
car = auto(0, 0)


def prova(x):
    m = Motori()
    for t in range(1, 8):
        out = m.combina(zero, "COUN", (t, 20, car), ("COUN", auto(x, 4500)))
    return np.frombuffer(out, "<i2").reshape(-1, 2)


sx = prova(-72)
dx = prova(72)
assert np.array_equal(sx[:, ::-1], dx)
assert sx[:, 0].std() > 3 * sx[:, 1].std()
assert not prova(6001).any()
m = Motori()
for t, x in enumerate((220, 190, 230), 1):
    m.posizione(car, auto(x, 4500), t, 20)
    assert (m.doppler == 1, m.doppler > 1, m.doppler < 1)[t - 1]
pcm = np.linspace(-32768, 32767, 4800).astype("<i2").tobytes()
assert m.combina(pcm, "COUN", (1, 20, car)) == pcm
assert m.combina(pcm, "COUN", None) == pcm


class P:
    ds = 0
    attivo = True
    modello = "COUN"
    audio = ((1, 20, auto(0, 7000)), ("FGTO", auto(-80, 5000)))

    def read(self, addr, n):
        return bytes(mem[addr : addr + n])


mem = bytearray(65536)
mem[0x891C] = 1
for offset in (0x6364, 0x6364 + 76):
    mem[offset : offset + 2] = bytes([1, 1])
    mem[offset + 14] = 127
p = P()
assert m.gara(pcm, p) == pcm
mem[0x4EC3] = 1
assert m.gara(zero, p) != zero
mem[0x4EC3] = 0
assert m.gara(pcm, p) == pcm
print("OK", sx.std(axis=0))
