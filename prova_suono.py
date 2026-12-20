"""Verifica di isolamento del profilo Roland, continuità e formato del mixer."""

import os, tempfile
from pathlib import Path
from struct import pack_into
import numpy as np
from suono import Motori, roland, ROOT
from officina import MODELLI

with tempfile.TemporaryDirectory() as td:
    dest = Path(td)
    cfg = dest / "SETUP.DAT"
    orig = (ROOT / "lingue/EN/SETUP.DAT").read_bytes()
    cfg.write_bytes(orig)
    with roland(dest, False) as ok:
        assert not ok and cfg.read_bytes() == orig
    try:
        with roland(dest, True) as ok:
            if ok:
                assert b"/smt" in cfg.read_bytes()
                assert all(
                    (dest / k).is_symlink() for k in ("MT32TROL.ROM", "MT32_PCM.ROM")
                )
                raise InterruptedError()
    except InterruptedError:
        pass
    assert list(dest.iterdir()) == [cfg] and cfg.read_bytes() == orig
    os.environ["STUNTS_MT32"] = td
    with roland(dest, True) as ok:
        assert not ok and cfg.read_bytes() == orig
m = Motori()
pcm = bytes(2740)
b = bytearray(208)
for car in MODELLI:
    for t in range(1, 111):
        pack_into("<H", b, 34, 800 + 80 * t)
        b[189] = int(t < 90)
        b[201] = int(t >= 95)
        mixed = m.combina(pcm, car, (t, 20, b))
        assert len(mixed) == len(pcm)
        assert np.max(abs(np.frombuffer(mixed, "<i2").astype("i"))) < 32767
    assert m.combina(mixed, car, None) == mixed
    assert m.combina(mixed, car, (0, 20, b)) == mixed
b[201] = 0
x = Motori().render("COUN", b, 48000)
m = Motori()
y = np.concatenate([m.render("COUN", b, 480) for i in range(100)])
assert np.max(abs(x - y)) < 0.00001
print("OK", len(MODELLI), len(x))
