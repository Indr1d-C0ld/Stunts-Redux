"""Registra i primi secondi della dimostrazione con pannello attivo."""

import tempfile, os, subprocess

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import Gioco, pg, render

pg.display.init()
pg.font.init()
pg.display.set_mode((320, 200))
g = Gioco(True)
out = pg.Surface((400, 200))
cmd = "ffmpeg -v error -f rawvideo -pixel_format rgb24 -video_size 400x200 -framerate 70.086 -i - -vf fps=60,scale=1200:600:flags=neighbor -c:v libx264 -pix_fmt yuv420p -crf 16 -movflags +faststart -y Gara.mp4"
count = 0
with subprocess.Popen(cmd.split(), stdin=subprocess.PIPE) as proc:
    for i in range(6500):
        if i in (250, 254):
            g.key(13, i == 250)
        s = g.frame()
        panel = g.strumenti.draw()
        if panel is None or g.strumenti.last[0] < 10:
            continue
        out.blit(render(s, g.strumenti), (0, 0))
        out.blit(panel, (320, 0))
        proc.stdin.write(pg.image.tobytes(out, "RGB"))
        count += 1
        if count == 980:
            break
g.close()
assert count == 980 and proc.returncode == 0
