"""Partenza con input da tastiera e registrazione della scena su profilo temporaneo."""

import os, tempfile
from pathlib import Path

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *

pg.display.init()
pg.font.init()
pg.display.set_mode((320, 200))
g = Gioco("--en" not in sys.argv)
root = Path(tmp.name)


def step(n, key=0):
    global s
    for i in range(n):
        if key and i in (0, 4):
            g.key(key, i == 0)
        s = g.frame()
        g.strumenti.draw()


Path("prove_auto").mkdir(exist_ok=True)
j = int(sys.argv[1])
assert 0 <= j < 11
step(250)
step(140, 13)
step(55, 276)
step(110, 13)
if j:
    step(40, 274)
    for _ in range(j):
        step(110, 13)
    step(45, 273)
pg.image.save(s, f"prove_auto/{j:02}-auto.png")
step(125, 13)
step(160, 13)
pg.image.save(s, f"prove_auto/{j:02}-domanda.png")
for c in input().strip():
    step(10, ord(c))
step(230, 13)
p = g.strumenti
for i in range(1200):
    s = g.frame()
    hud = p.draw()
    if hud and p.read(p.ds + 0xA642, 1) == b"\0" and p.last[0] == 0:
        break
else:
    raise AssertionError("avvio")
g.key(pg.K_UP, True)
for i in range(230):
    s = g.frame()
    hud = p.draw()
g.key(pg.K_UP, False)
print(p.modello, p.last, p.velocita, flush=True)
pg.image.save(s, f"prove_auto/{j:02}-dos.png")
r = render(s, p)
pg.image.save(r, f"prove_auto/{j:02}-nuovo.png")
Path(f"prove_auto/{j:02}.txt").write_text(
    f"{p.modello} {p.velocita} {p.last[4]} {p.last[5]} {r is not s}"
)
g.close()
assert r is not s and p.velocita > 0
