"""Partenza con input da tastiera e registrazione della scena su profilo temporaneo."""

import os, tempfile, subprocess
from pathlib import Path

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *
import numpy as np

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


step(250)
step(140, 13)
step(140, 13)
pg.image.save(s, str(root / "domanda.png"))
print(root / "domanda.png", flush=True)
for c in input().strip():
    step(10, ord(c))
step(230, 13)
out = pg.Surface((400, 200))
p = g.strumenti
samples = []
ready = False
count = 0
with open(root / "frames", "wb") as v, open(root / "audio", "wb") as a:
    for i in range(1200):
        s = g.frame()
        hud = p.draw()
        if not ready and p.attivo and p.read(p.ds + 0xA642, 1) == b"\0":
            ready = True
        if not ready:
            continue
        if count == 30:
            g.key(pg.K_UP, True)
        if count == 530:
            g.key(pg.K_UP, False)
            g.key(pg.K_LEFT, True)
        if count == 542:
            g.key(pg.K_LEFT, False)
            g.key(pg.K_DOWN, True)
        if count == 647:
            g.key(pg.K_DOWN, False)
        if hud is None:
            if count > 25:
                raise AssertionError((count, p.attivo, p.read(p.ds + 0x926A, 1)))
            continue
        r = render(s, p)
        out.blit(r, (0, 0))
        out.blit(hud, (320, 0))
        n = C.c_uint()
        b = g.core.suono(C.byref(n))
        if n.value:
            a.write(C.string_at(b, n.value))
        v.write(pg.image.tobytes(out, "RGB"))
        samples.append((count, p.last[0], p.velocita, p.last[4], p.last[5], r is not s))
        if count in [200, 420, 528, 610]:
            pg.image.save(
                pg.transform.scale(out, (1200, 600)), str(root / f"{count}.png")
            )
        count += 1
        if count == 680:
            break
g.close()
assert count == 680, count
print(samples[::100], samples[525], flush=True)
assert samples[525][2] > 50 and samples[650][2] < samples[525][2] - 10
assert sum(q[-1] for q in samples) > 600
name = "Guida" + ("IT" if g.it else "EN")
shutil.copyfile(root / "420.png", name + ".png")
np.savetxt(
    name + ".tsv",
    samples,
    fmt="%d",
    delimiter="\t",
    header="frame tick mph rpm marcia cabina",
)
subprocess.run(
    [
        "ffmpeg",
        "-v",
        "error",
        "-y",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        "400x200",
        "-r",
        "70.086",
        "-i",
        str(root / "frames"),
        "-f",
        "s16le",
        "-ar",
        "48000",
        "-ac",
        "2",
        "-i",
        str(root / "audio"),
        "-vf",
        "fps=60,scale=1200:600:flags=neighbor",
        "-c:v",
        "libx264",
        "-pix_fmt",
        "yuv420p",
        "-crf",
        "15",
        "-c:a",
        "aac",
        "-movflags",
        "+faststart",
        name + ".mp4",
    ],
    check=True,
)
