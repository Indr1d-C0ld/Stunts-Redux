"""Verifica dei comandi realmente ricevuti da un dispositivo SDL virtuale."""

import ctypes as C
import os, tempfile
from types import SimpleNamespace

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gamepad import Pad, pg
from tatto import impulso

pg.display.init()
pg.display.set_mode((320, 200))
pg.font.init()
pad = Pad()
sdl = C.CDLL("libSDL2-2.0.so.0")
cb = C.CFUNCTYPE(C.c_int, C.c_void_p, C.c_uint16, C.c_uint16)


class Virtual(C.Structure):
    _fields_ = [
        (s, C.c_uint16)
        for s in "version kind axes buttons hats vendor product padding".split()
    ] + [
        ("buttons_mask", C.c_uint32),
        ("axis_mask", C.c_uint32),
        ("name", C.c_char_p),
        ("userdata", C.c_void_p),
        ("update", C.c_void_p),
        ("player", C.c_void_p),
        ("rumble", cb),
        ("triggers", C.c_void_p),
        ("led", C.c_void_p),
        ("effect", C.c_void_p),
    ]


sent = []


@cb
def receive(data, low, high):
    sent.append((low, high))
    return 0


for kind in [1, 0]:
    device = Virtual(
        version=1,
        kind=kind,
        axes=6,
        buttons=15,
        hats=1,
        name=b"Test feedback",
        rumble=receive,
    )
    idx = sdl.SDL_JoystickAttachVirtualEx(C.byref(device))
    assert idx >= 0
    pg.event.pump()
    pad.index = idx
    pad.connect()
    assert bool(pad.ctrl) == bool(kind)
    pad.open(True)
    pad.tatto.level = 0
    sent.clear()
    pad.action(pg.K_t)
    assert not sent
    pad.action(pg.K_RIGHT)
    pad.action(pg.K_RIGHT)
    assert pad.tatto.level == 50
    pad.action(pg.K_END)
    print(kind, sent, pad.tatto.support)
    assert 25000 < sent[-1][0] < 26000 and sent[-1][1] == 0
    pad.tatto.update(None, True, pad.tatto.preview + 240)
    assert 25000 < sent[-1][1] < 26000 and sent[-1][0] == 0
    pad.feedback(None, 0)
    assert sent[-1] == (0, 0)
    b = bytearray(208)
    b[194:198] = bytes([1] * 4)

    def step(t, page=0):
        pad.feedback(
            SimpleNamespace(strumenti=SimpleNamespace(segnale=(t, 20, bytes(b)))), page
        )

    step(0)
    b[207] = 2
    step(1)
    assert sent[-1][1] > sent[-1][0]
    n = len(sent)
    step(1)
    assert len(sent) == n
    b[207] = 4
    step(2)
    assert sent[-1][0] > sent[-1][1]
    step(3, 1)
    assert sent[-1] == (0, 0)
    step(4)
    b[201] = 1
    step(5)
    assert sent[-1][0] in (32767, 32768)
    pad.focus = False
    step(6)
    assert sent[-1] == (0, 0)
    pad.focus = True
    pad.tatto.connect(None)
    assert sdl.SDL_JoystickDetachVirtual(idx) == 0
    pg.event.pump()
idx = sdl.SDL_JoystickAttachVirtual(1, 6, 15, 1)
pg.event.pump()
pad.index = idx
pad.connect()
pad.action(pg.K_t)
assert pad.tatto.support is False
assert sdl.SDL_JoystickDetachVirtual(idx) == 0
print("OK")
