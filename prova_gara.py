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
for i in range(6000):
    if i in (250, 254):
        g.key(13, i == 250)
    s = g.frame()
    panel = g.strumenti.draw()
    if panel and g.strumenti.last[0] >= 100:
        print(i, g.strumenti.track, g.strumenti.last)
        out = pg.Surface((400, 200))
        out.blit(render(s, g.strumenti), (0, 0))
        out.blit(panel, (320, 0))
        pg.image.save(
            pg.transform.scale(out, (1200, 600)),
            "Gara" + ("IT" if g.it else "EN") + ".png",
        )
        break
else:
    raise AssertionError("demo")
g.close()
