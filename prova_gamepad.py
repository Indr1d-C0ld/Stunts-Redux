"""Esercita SDL2 con un pad standard e un joystick grezzo virtuali."""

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


def attach(kind):
    index = sdl.SDL_JoystickAttachVirtual(kind, 6, 15, 1)
    assert index >= 0
    joy = C.c_void_p(sdl.SDL_JoystickOpen(index))
    pg.event.pump()
    pad.index = index
    pad.connect()
    return index, joy


def button(n, v):
    assert sdl.SDL_JoystickSetVirtualButton(joy, n, v) == 0
    pg.event.pump()


def axis(n, v):
    assert sdl.SDL_JoystickSetVirtualAxis(joy, n, v) == 0
    pg.event.pump()


def remove():
    sdl.SDL_JoystickClose(joy)
    assert sdl.SDL_JoystickDetachVirtual(index) == 0
    pg.event.pump()
    pad.index = 0
    pad.connect()


index, joy = attach(1)
print(pad.ctrl, pad.joy, pad.poll())


def events(page=0, game=None):
    return [(e.key, e.type == pg.KEYDOWN) for e in pad.events(page, game)]


assert not events()
from types import SimpleNamespace


def campo(addr, n):
    return t.to_bytes(2, "little") if n == 2 else b"\0"


gara = SimpleNamespace(strumenti=SimpleNamespace(attivo=True, ds=1, read=campo))
for progressivo in (True, False):
    pad.progressive = progressivo
    for pulsante, tasto in ((10, pg.K_a), (9, pg.K_z)):
        t = 96
        button(pulsante, 1)
        assert events(game=gara) == [(tasto, True)]
        assert not events(game=gara)
        t += 1
        assert events(game=gara) == [(tasto, False)]
        for t in range(98, 116):
            assert not events(game=gara)
        button(pulsante, 0)
        assert not events(game=gara)
    button(9, 1)
    button(10, 1)
    assert not events(game=gara)
    button(9, 0)
    button(10, 0)
    assert not events(game=gara)
gara.strumenti.meteo = 4
button(7, 1)
assert events(game=gara) == [(pg.K_F15, True)] and not pad.mouse[2]
button(7, 0)
assert events(game=gara) == [(pg.K_F15, False)]
pad.progressive = True
pad.open()
assert not events(6)
pad.action(pg.K_UP)
pad.action(pg.K_LEFT)
assert pad.action(pg.K_RETURN) == pg.K_F14
assert not events(7)
for pulsante, tasto in (
    (9, pg.K_PAGEUP),
    (10, pg.K_PAGEDOWN),
    (2, pg.K_n),
    (3, pg.K_c),
    (1, pg.K_ESCAPE),
    (0, pg.K_RETURN),
):
    button(pulsante, 1)
    prova = events(7)
    assert prova == [(tasto, True)], (pulsante, tasto, prova, pad.pressed)
    button(pulsante, 0)
    assert events(7) == [(tasto, False)]
assert not events(9)
for btn, key in [
    (0, pg.K_RETURN),
    (1, pg.K_ESCAPE),
    (2, pg.K_x),
    (3, pg.K_F5),
    (4, pg.K_TAB),
    (9, pg.K_LEFT),
    (10, pg.K_RIGHT),
]:
    button(btn, 1)
    assert events(9) == [(key, True)]
    button(btn, 0)
    assert events(9) == [(key, False)]
assert not events(8)
for btn, key in [
    (8, pg.K_r),
    (9, pg.K_PAGEUP),
    (10, pg.K_PAGEDOWN),
    (2, pg.K_x),
    (3, pg.K_t),
    (0, pg.K_RETURN),
]:
    button(btn, 1)
    assert events(8) == [(key, True)]
    button(btn, 0)
    assert events(8) == [(key, False)]
assert not events()
button(0, 1)
assert events() == [(pg.K_RETURN, True)]
button(0, 0)
assert events() == [(pg.K_RETURN, False)]
axis(0, 3000)
assert not events()
axis(0, -29000)
assert events() == [(pg.K_LEFT, True)]
axis(5, 32767)
assert events() == [(pg.K_UP, True)]
axis(0, 0)
assert events() == [(pg.K_LEFT, False)]
remove()
assert events() == [(pg.K_UP, False)]
index, joy = attach(0)
assert not pad.ctrl
pad.open(True)
pad.action(pg.K_c)
assert pad.stage == "learn"
for n in range(14):
    button(n, 1)
    pad.events(6, None)
    button(n, 0)
    pad.events(6, None)
for n in range(6):
    axis(n, 32000)
    pad.events(6, None)
    axis(n, 0)
    pad.events(6, None)
assert pad.stage == "setup"
print(pad.cfg)
pad = Pad()
events()
button(0, 1)
assert events() == [(pg.K_RETURN, True)]
button(0, 0)
events()
axis(0, -30000)
assert events() == [(pg.K_LEFT, True)]
axis(0, 0)
events()
sheet = pg.Surface((640, 400))
for i, stage in enumerate(("menu", "setup", "keyboard", "learn")):
    pad.stage = stage
    pad.mapping = {}
    pad.latch = None
    sheet.blit(pad.screen(i != 2), ((i % 2) * 320, i // 2 * 200))
pg.image.save(sheet, "Gamepad.png")
remove()
print("SDL OK")
for v in (0.23, 0.50, 0.75, 0.98):
    n = sum(pad.pulse(99, v, 0.22, t) for t in range(100))
    print(v, n)
    assert 15 < n <= 100
    pad.pulse(99, 0, 0.22, 100)
pad.open()
pad.cursor = 11
pad.action(pg.K_RETURN)
pad.action(pg.K_RETURN)
pad.action(pg.K_RIGHT)
pad.action(pg.K_RETURN)
assert pad.action(pg.K_END) == 0 and pad.queue == [97, 98, 13]
index, joy = attach(1)
events()
g = Gioco("--en" not in sys.argv)
for i in range(705):
    if i in (250, 254):
        button(0, int(i == 250))
    if i in (420, 480, 540, 600, 660):
        axis(0, -30000)
    if i in (424, 484, 544, 604, 664):
        axis(0, 0)
    for k, down in events(0, g):
        g.key(k, down, "pad")
    g.frame()
    if i in (400, 460, 520, 580, 640, 700):
        assert g.incroc.last == {400: 2, 460: 1, 520: 0, 580: 4, 640: 3, 700: 2}[i], (
            i,
            g.incroc.last,
        )
g.key(pg.K_UP, True)
g.key(pg.K_UP, True, "pad")
g.key(pg.K_UP, False, "pad")
assert 273 in g.active
g.key(pg.K_UP, False)
assert not g.active
g.close()
remove()
print("DOS OK")
