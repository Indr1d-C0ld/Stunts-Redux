"""Verifica di corsa, appoggi misti, canali e ritorno al silenzio."""

import numpy as np
from pathlib import Path
from tempfile import TemporaryDirectory
from struct import pack_into
from pneumatici import Pneumatici
from suono import Motori, ROOT
from voci_dos import separa_gomme

with TemporaryDirectory() as td:
    dest = Path(td) / "GEENG.SFX"
    orig = (ROOT / "lingue/EN/GEENG.SFX").read_bytes()
    dest.write_bytes(orig)
    try:
        with separa_gomme(dest.parent, True) as active:
            assert active
            new = dest.read_bytes()
            assert len(new) == len(orig)
            assert [(i, x, y) for i, (x, y) in enumerate(zip(orig, new)) if x != y] == [
                (1798, 60, 217),
                (2049, 60, 217),
            ]
            raise InterruptedError
    except InterruptedError:
        pass
    assert dest.read_bytes() == orig
    dest.write_bytes(b"test")
    with separa_gomme(dest.parent, True) as active:
        assert not active and dest.read_bytes() == b"test"


def stato(ruote, signal=0):
    b = bytearray(208)
    b[194:198] = bytes(ruote)
    b[43] = 99
    b[188] = 1
    b[207] = signal
    pack_into("<hh", b, 68, 950, 300)
    return bytes(b)


for k in range(1, 5):
    normale = stato([k] * 4)
    skid = stato([k] * 4, 2 if k == 1 else 4)
    x = Pneumatici().render(normale, 1, 20, 12000)
    y = Pneumatici().render(skid, 1, 20, 12000)
    assert y.std() > x.std() * 1.7 > 0
    m = Pneumatici()
    z = np.concatenate([m.render(skid, 1, 20, 600) for _ in range(20)])
    assert np.allclose(z, y, atol=1e-8)
    for i in range(2, 12):
        z = m.render(stato([0] * 4, 4), i, 20, 2400)
    assert abs(z).max() < 1e-5
    assert np.allclose(m.render(skid, 1, 20, 12000), y)
for k in (0, 5):
    assert not Pneumatici().render(stato([k] * 4, 2), 1, 20, 500).any()
m = Pneumatici()
m.render(stato([1, 0, 0, 1]), 1, 20, 2400)
m.render(stato([4] * 4, 2), 2, 20, 2400)
assert m.gain["asfalto"][0] > m.gain["asfalto"][1] > 0 and m.gain["erba"][0] > 0
g = Motori(gomme=True)
a = np.frombuffer(
    g.combina(
        bytes(9600), "COUN", (1, 20, stato([0] * 4)), ("PMIN", stato([1] * 4, 2))
    ),
    "<i2",
)
assert a.std() > 100
print("OK")
