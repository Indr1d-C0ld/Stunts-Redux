import subprocess
import pygame as pg
from scena import Scena

pg.font.init()
scene = Scena()
cmd = "ffmpeg -v error -f rawvideo -pixel_format rgb24 -video_size 320x200 -framerate 60 -i - -vf scale=960:600:flags=neighbor -c:v libx264 -pix_fmt yuv420p -crf 15 -movflags +faststart -y Anteprima.mp4"
with subprocess.Popen(cmd.split(), stdin=subprocess.PIPE) as proc:
    for frame in range(360):
        screen = scene.draw(frame / 60, not 195 <= frame < 292)
        assert screen.get_bitsize() == 8 and len(screen.get_palette()) == 256
        if frame == 63:
            pg.image.save(pg.transform.scale(screen, (960, 600)), "anteprima.png")
        proc.stdin.write(pg.image.tobytes(screen, "RGB"))
assert proc.returncode == 0
