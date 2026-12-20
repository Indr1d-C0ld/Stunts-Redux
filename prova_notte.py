"""Verifica dei fasci, del parabrezza, delle mescole e del profilo."""

import os, tempfile
from types import SimpleNamespace

os.environ["SDL_VIDEODRIVER"] = "dummy"
from carriera import Carriera, pg, AUTO
from coppa import traccia
from traguardi import Palmares
from inseguimento import Pista, ROOT, np
from abitacolo import render, cabina
from prova_aderenza import campione, Danni
from temporale import Temporale

pg.display.init()
pg.display.set_mode((400, 240))
pg.font.init()
rgb = lambda s: pg.image.tobytes(s, "RGB")
with tempfile.TemporaryDirectory() as td:
    a = Palmares(td)
    h = Carriera(a)
    for _ in range(3):
        h.tasto(pg.K_PAGEUP)
    assert h.tab == 6
    for k in (
        pg.K_LEFT,
        pg.K_LEFT,
        pg.K_DOWN,
        pg.K_RIGHT,
        pg.K_DOWN,
        pg.K_RETURN,
        pg.K_DOWN,
        pg.K_RETURN,
    ):
        h.tasto(k)
    q = Palmares(td).dati
    assert (q["meteo"], q["mescola"], q["abbaglianti"], q["lampi"]) == (
        4,
        1,
        True,
        False,
    )
    assert rgb(h.frame(0, True)) != rgb(h.frame(0, False))
p = Pista((ROOT / "lingue/EN/DEFAULT.TRK").read_bytes())
b = traccia(2, 1)[245 * 208 : 246 * 208]
for car in AUTO:

    def vue(high=False, damage=(0, 0), m=3):
        d = Danni()
        d.passo(56, 20, b, car, True)
        d.scocca[:2] = damage
        s = p.frame(car, b, 56, 20, d, meteo=m, abbaglianti=high)
        assert s.get_bitsize() == 8
        return rgb(s)

    assert (
        len(
            {
                vue(),
                vue(True),
                vue(True, (38, 0)),
                vue(True, (0, 38)),
                vue(True, (38, 38)),
                vue(m=4),
            }
        )
        == 6
    )
    c = cabina(car)
    raw = pg.Surface((320, 200), depth=32)
    raw.fill(0x566898)
    px = pg.surfarray.pixels2d(raw).T
    y = c.info[0]
    px[y:] = c.base
    del px
    panel = SimpleNamespace(
        modello=car,
        last=(56, 20, 0, 0, 3100, 3),
        it=True,
        abilita=False,
        vista=(
            1,
            160,
            65,
            230,
            171,
            0,
            320,
            9,
            y,
            16384,
            0,
            0,
            0,
            16384,
            0,
            0,
            0,
            16384,
        ),
        velocita=90,
    )
    stati = set()
    for panel.meteo in range(5):
        stati.add(rgb(render(raw, panel)))
    assert len(stati) == 5, (car, len(stati))


def misura(m, mes, fondo=1, guida=True):
    d = Danni()
    ok = 0
    for t in range(101):
        d.passo(
            t, 20, campione(t, 350, [fondo] * 4), "COUN", guida, meteo=m, mescola=mes
        )
        if t:
            ok += int(d.filtro(276))
    return ok


for m in (0, 1, 3, 4):
    print(m, [misura(m, j) for j in range(3)])
assert misura(4, 1) > misura(4, 0)
assert misura(4, 2, 2) > misura(4, 0, 2)
assert misura(0, 0) > misura(0, 1) and misura(4, 2, guida=False) == 100
s = Temporale()
audio = np.vstack([s.mix(2400, t, 20, 80) for t in range(1, 111)])
assert audio.shape == (264000, 2) and np.std(audio[180000:202000]) > 2 * np.std(
    audio[:22000]
)
pcm = bytes(9600)
panel = SimpleNamespace(segnale=(56, 20, b), meteo=4, ds=1, read=lambda a, n: b"\1")
assert len(s.gara(pcm, panel)) == len(pcm) and s.gara(pcm, panel) != pcm
panel.read = lambda a, n: b"\0"
assert s.gara(pcm, panel) == pcm
print("Notte OK")
