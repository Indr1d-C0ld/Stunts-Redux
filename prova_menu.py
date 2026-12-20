"""Verifica i cinque bersagli originali e il cursore nei due temi."""

import os, tempfile

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *

pg.display.init()
pg.font.init()
pg.display.set_mode((320, 200))
g = Gioco("--en" not in sys.argv)
keys = {250: 13, 420: 276, 480: 276, 540: 276, 600: 276, 660: 276}
targets = {400: 2, 460: 1, 520: 0, 580: 4, 640: 3, 700: 2, 780: 2}
for i in range(820):
    if i in keys:
        g.key(keys[i], True)
    if i - 4 in keys:
        g.key(keys[i - 4], False)
    if i == 800:
        g.pannello = False
    s = g.frame((2, 1, 0, 0) if 700 < i < 760 else (0, 0, 0, 0))
    if i in targets:
        assert g.incroc.last == targets[i], (i, g.incroc.last)
        assert s.get_at((8, 8))[:3] == g.incroc.s.get_at((8, 8))[:3]
        if i == 400:
            pg.image.save(
                pg.transform.scale(s, (960, 600)),
                "Menu" + ("IT" if g.it else "EN") + ".png",
            )
    if i == 780:
        assert s.get_at((190, 130))[:3] != g.incroc.s.get_at((190, 130))[
            :3
        ] or pg.image.tobytes(s, "RGB") != pg.image.tobytes(g.incroc.s, "RGB")
assert s.get_at((80, 90))[:3] == (0, 0, 231)
g.close()
print("OK menu")
