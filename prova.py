import os, tempfile

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *

pg.display.init()
pg.font.init()
pg.display.set_mode((320, 200))
it = "--en" not in sys.argv
g = Gioco(it)
print("device", g.device)
keys = {250: 13, 380: 276, 430: 13, 540: 13, 640: 275, 690: 13}
keys.update(
    {830: 275, 870: 13, 1160: 112, 1180: 114, 1200: 111, 1220: 118, 1240: 97, 1270: 13}
)
for i in range(1550):
    if i in keys:
        g.key(keys[i], True)
    if i - 4 in keys:
        g.key(keys[i - 4], False)
    s = g.frame((8, 4, 0, 0) if 1000 <= i < 1040 else (0, 0, 1060 <= i < 1065, 0))
    if i in (370, 423, 620, 678, 510, 780, 1050, 1250, 1530) and os.getenv("OUT"):
        pg.image.save(
            s, str(Path(os.environ["OUT"]) / f"stunts{i}{'it' if it else 'en'}.png")
        )
    if i == 0:
        signal = False
    if not signal:
        count = C.c_uint()
        samples = g.core.suono(C.byref(count))
        if samples:
            signal = any(C.string_at(samples, count.value))
g.close()
path = Path(tmp.name) / ("IT" if it else "EN") / "DOS"
assert (path / "PROVA.TRK").stat().st_size >= 1801
assert (path / "PROVA.HIG").exists()
assert signal and g.audio_bytes > 3000000 and g.core.frequenza() == 48000
print(
    "OK",
    path.name,
    path.parent.name,
    g.audio_bytes,
    "byte stereo, pista e classifica salvate",
)
