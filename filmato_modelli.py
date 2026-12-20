"""Ripresa del visore e tavola comparativa senza modificare i profili DOS."""

import os, subprocess

os.environ.update(SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
from atlante import *

pg.init()
pg.display.set_mode((400, 240))
a = Atlante(True)
cmd = "ffmpeg -v error -f rawvideo -pixel_format rgb24 -video_size 400x240 -framerate 30 -i - -vf scale=1200:720:flags=neighbor -c:v libx264 -pix_fmt yuv420p -crf 15 -movflags +faststart -y Modelli.mp4".split()
keys = [
    "COUN:0",
    "2:wind",
    "1:loop",
    "2:truk",
    "PMIN:0",
    "2:boat",
    "AUDI:0",
    "2:gass",
    "ANSX:0",
    "2:palm",
    "FGTO:0",
    "1:btur",
    "LANC:0",
    "2:rest",
    "JAGU:0",
    "2:brid",
    "PC04:0",
    "2:tree",
    "LM02:0",
    "2:lco0",
    "VETT:0",
    "2:barn",
    "P962:0",
    "2:lake",
]
sheet = pg.Surface((800, 720), depth=8)
sheet.set_palette(PAL)
with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
    for i, key in enumerate(keys):
        a.g = next(j for j, g in enumerate(GRUPPI) if key in g)
        a.i = GRUPPI[a.g].index(key)
        a.paint = (i // 2) % 7 if a.g == 0 else 0
        a.yaw = 2.35 if key in ("2:wind", "2:gass", "2:truk", "2:barn") else 0.55
        a.pitch = 0.34 if not a.g else 0.4
        for j in range(72):
            s = a.frame(1 / 30)
            proc.stdin.write(pg.image.tobytes(s, "RGB"))
            if j == 31 and i < 6:
                sheet.blit(s, (i % 2 * 400, i // 2 * 240))
assert proc.returncode == 0
pg.image.save(sheet, "Modelli.png")
