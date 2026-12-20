import os

os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
from atlante import *

pg.init()
pg.display.set_mode((400, 240))
s = pg.Surface((1200, 1200))
assert len(FORME) == sum(map(len, GRUPPI)) == 150
for i, key in enumerate(sum(GRUPPI, [])):
    for step in range(8):
        a = render3d(key, (120, 80), 1.04 + step * 0.79, 0.35, step * 0.5, step % 7)
        assert a.get_bitsize() == 8 and len(a.get_palette()) == 256
        if step == 0:
            s.blit(a, (i % 10 * 120, i // 10 * 80))
            assert pg.surfarray.array2d(a).any(), key
pg.image.save(s, "Indice3D.png")
for key in ("COUN:0", "2:wind", "2:palm", "2:boat", "2:lake"):

    def pixels(t):
        return pg.image.tobytes(render3d(key, (300, 156), 2.6, 0.33, t), "P")

    assert pixels(0) == pixels(0) and pixels(0) != pixels(1), key
for it in (True, False):
    a = Atlante(it)
    for g in GRUPPI:
        for j in range(len(g)):
            s = a.frame(0.1)
            assert s.get_bitsize() == 8
            a.tasto(pg.K_RIGHT)
        a.tasto(pg.K_TAB)
print("OK")
