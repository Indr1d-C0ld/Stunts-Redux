"""Verifica di collisioni, continuità del segnale e ripristino DOS."""

from pathlib import Path
from struct import pack_into
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import numpy as np
from colpi_audio import Colpi
from voci_dos import separa_gomme

with TemporaryDirectory() as dst:
    p = Path(dst) / "GEENG.SFX"
    orig = (Path(__file__).parent / "lingue/EN/GEENG.SFX").read_bytes()
    p.write_bytes(orig)
    try:
        with separa_gomme(p.parent, True, True) as active:
            assert active
            new = p.read_bytes()
            assert len(new) == len(orig)
            assert [(i, x, y) for i, (x, y) in enumerate(zip(orig, new)) if x != y] == [
                (i, 60, 217) for i in [1742, 1798, 1961, 2012, 2049]
            ]
            raise InterruptedError
    except InterruptedError:
        assert p.read_bytes() == orig

old = bytearray(208)
old[43] = 80
pack_into("<4h", old, 76, 320, 0, 350, 0)


def prova(stato=0, lato=0, flag=0, blocchi=(4800,)):
    c = Colpi()
    c.render(bytes(old), 10, 20, 0)
    b = bytearray(208)
    b[201] = stato
    b[207] = flag
    b[194:198] = bytes([1] * 4)
    d = SimpleNamespace(
        tick=11,
        vetro=35 if stato else 0,
        sorgenti=[(11, 0, 10, "parete", b, (lato, 0.0))] if lato else [],
    )
    a = np.concatenate([c.render(bytes(b), 11, 20, n, d) for n in blocchi])
    assert np.isfinite(a).all() and a.any()
    eventi = c.eventi.copy()
    assert not c.render(bytes(old), 10, 20, 2048).any()
    return a, eventi


x, e = prova(1)
assert e == ["botta", "lamiera", "vetro"]
assert np.array_equal(x, prova(1, blocchi=(128, 256, 1024, 3392))[0])
assert prova(2)[1] == ["acqua", "acqua"]
assert prova(flag=32)[1] == ["molla", "fondo"]
sx = prova(lato=-1)[0]
assert np.array_equal(sx, prova(lato=1)[0][:, ::-1])
assert np.linalg.norm(sx[:, 0]) > np.linalg.norm(sx[:, 1])
print("OK")
