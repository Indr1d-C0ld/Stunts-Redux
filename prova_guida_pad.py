"""Guida col controller virtuale in DOSBox su un profilo temporaneo."""

import os, tempfile, ctypes as C

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *

pg.display.init()
pg.font.init()
pg.display.set_mode((320, 200))
pad = Pad()
sdl = C.CDLL("libSDL2-2.0.so.0")
sdl.SDL_JoystickOpen.restype = C.c_void_p
index = sdl.SDL_JoystickAttachVirtual(1, 6, 15, 1)
joy = C.c_void_p(sdl.SDL_JoystickOpen(index))
pad.index = index
pad.connect()
g = Gioco("--en" not in sys.argv)
p = g.strumenti


def step(n, confirm=False):
    for i in range(n):
        if confirm and i in (0, 4):
            sdl.SDL_JoystickSetVirtualButton(joy, 0, int(i == 0))
        pg.event.pump()
        for e in pad.events(0, g):
            g.key(e.key, e.type == pg.KEYDOWN, "pad")
        g.frame()
        p.draw()


step(250)
step(140, True)
step(140, True)
path = Path(tmp.name) / "manuale.png"
pg.image.save(g.screen, path)
print(path, flush=True)
pad.open()
pad.cursor = 11
pad.action(pg.K_RETURN)
from gamepad import LETTERS

for c in input().strip().lower():
    pad.cursor = LETTERS.index(c)
    pad.action(pg.K_RETURN)
pad.action(pg.K_END)
g.typing = pad.queue
step(200)
for _ in range(1200):
    step(1)
    if p.attivo and p.read(p.ds + 0xA642, 1) == b"\0":
        break
else:
    raise AssertionError("partenza")
step(35)


def axis(i, v, n):
    sdl.SDL_JoystickSetVirtualAxis(joy, i, v)
    step(n)
    print(i, v, p.velocita, p.last[0], g.active, flush=True)


axis(5, 32767, 500)
v = p.velocita
assert v > 50
axis(0, -19500, 14)
axis(0, 0, 1)
axis(5, -32768, 1)
axis(4, 32767, 100)
assert p.velocita < v - 10
g.close()
sdl.SDL_JoystickClose(joy)
sdl.SDL_JoystickDetachVirtual(index)
print("OK")
