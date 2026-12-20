import os, subprocess

os.environ["SDL_VIDEODRIVER"] = "dummy"
from ricognizione import *

pg.font.init()
pg.display.init()
pg.display.set_mode((400, 240))
v = Volo()
with subprocess.Popen(
    [
        "ffmpeg",
        "-loglevel",
        "error",
        "-y",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        "400x240",
        "-r",
        "30",
        "-i",
        "-",
        "-vf",
        "scale=1200:720:flags=neighbor",
        "-c:v",
        "libx264",
        "-preset",
        "veryfast",
        "-crf",
        "15",
        "-pix_fmt",
        "yuv420p",
        "-movflags",
        "+faststart",
        "Ricognizione.mp4",
    ],
    stdin=subprocess.PIPE,
) as p:
    for nome, i, rot, z in [
        ("CTRACK06", 1, -0.65, 1),
        ("DEFAULT", 98, -1.15, 1),
        ("FUNHILLS", 5, 0.65, 1),
        ("HELL5", 6, -0.6, 1),
        ("HELL5", 150, 0.1, 2),
    ]:
        v.apri(nome)
        for j, r in enumerate(v.vie):
            if i in r:
                v.percorso(j)
                v.d = v.inizi[r.index(i)]
                break
        v.rot = rot
        v.zoom = z
        for k in range(165):
            if i == 98 and 65 <= k < 120:
                v.rot += 0.018
            p.stdin.write(pg.image.tobytes(v.frame(1 / 30), "RGB"))
assert p.returncode == 0
