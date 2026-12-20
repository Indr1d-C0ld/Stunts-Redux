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
g.segui = True
verificati = set()
for i in range(7400):
    if i in (250, 254):
        g.key(13, i == 250)
    s = g.frame()
    panel = g.strumenti.draw()
    if panel and 1 <= g.strumenti.last[0] <= 470:
        t = g.strumenti.last[0]
        if t not in verificati:
            g.regia.indice = (t // 100) % len(Regia.angoli)
            vista = g.visuale(s)
            if vista.get_bitsize() == 8:
                verificati.add(t)
    if panel and g.strumenti.last[0] >= 470:
        print("Passi distinti in 3D", len(verificati))
        assert len(verificati) > 350
        g.regia.indice = 0
        print(i, g.strumenti.track, g.strumenti.last)
        d = g.strumenti.danni
        print(d.sosp, d.scocca, d.guida, d.tick)
        assert not d.guida and max(d.sosp) > 0
        out = pg.Surface((548, 200))
        scena = g.visuale(s)
        assert scena.get_bitsize() == 8 and g.regia.pista.tema == 3
        assert len(g.regia.pista.indici) == 17
        out.blit(scena, (0, 0))
        out.blit(panel, (320, 0))
        out.blit(quadro(g.strumenti.modello, d, g.it), (400, 0))
        pg.image.save(
            pg.transform.scale(out, (1644, 600)),
            "Inseguimento" + ("IT" if g.it else "EN") + ".png",
        )
        break
else:
    raise AssertionError("demo")
g.close()
