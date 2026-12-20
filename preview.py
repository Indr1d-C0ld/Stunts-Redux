"""Standalone rendering preview. Uses no DOS installation or emulator."""

from pathlib import Path
import os, sys

os.environ.setdefault("PYGAME_HIDE_SUPPORT_PROMPT", "1")
if "--screens" in sys.argv:
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
import pygame as pg
from scena import Scena, canvas, text, rect
from meteo import pioggia
from medaglie import icona


def draw(scene, t, page, it):
    if page == 2:
        s = canvas((320, 200))
        s.fill(1)
        text(s, "RESISTENZA" if it else "ENDURANCE", 16, 10, 106, 14, False, True)
        text(s, "09 / 09", 246, 13, 220, 10, False, True)
        for i in range(12):
            x = 16 + (i % 6) * 49
            y = 44 + 59 * (i // 6)
            s.blit(icona(i + 96), (x, y))
            text(s, f"{97 + i:03}", x + 18, y + 37, 222, 9, True, True)
    else:
        s = scene.draw(t, it)
        if page == 1:
            pioggia(s, (0, 53, 320, 156), round(t * 20), 20, 85)
        rect(s, 2, 210, 17, 99, 31)
        rect(s, 220, 210, 45, 99, 3)
        text(s, "REDUX", 259, 16, 108, 23, True, True)
    rect(s, 1, 0, 157, 320, 43)
    title = (
        ("TRAMONTO", "TEMPORALE", "DISTINTIVI") if it else ("SUNSET", "STORM", "BADGES")
    )[page]
    text(s, f"0{page + 1}   /   {title}    •    VGA 256", 160, 161, 106, 12, True, True)
    text(
        s,
        "← →  SCENA     TAB  ENGLISH     ESC  ESCI"
        if it
        else "← →  SCENE     TAB  ITALIANO     ESC  EXIT",
        160,
        181,
        244,
        9,
        True,
        True,
    )
    return s


def main():
    pg.display.init()
    pg.font.init()
    pg.display.set_caption("Stunts Redux • Preview")
    export = "--screens" in sys.argv
    win = pg.display.set_mode((960, 600))
    scene = Scena()
    if export:
        dst = Path(__file__).parent / "docs/images"
        dst.mkdir(parents=True, exist_ok=True)
        for i, name in enumerate(("sunset", "storm", "badges")):
            s = draw(scene, 1.4 + i * 0.8, i, False)
            assert s.get_bitsize() == 8 and len(s.get_palette()) == 256
            pg.image.save(pg.transform.scale(s, (960, 600)), dst / (name + ".png"))
        return
    page = 0
    it = "--it" in sys.argv
    clock = pg.time.Clock()
    while True:
        for e in pg.event.get():
            if e.type == pg.QUIT or e.type == pg.KEYDOWN and e.key == pg.K_ESCAPE:
                return
            if e.type == pg.KEYDOWN:
                if e.key == pg.K_TAB:
                    it = not it
                if e.key in (pg.K_LEFT, pg.K_RIGHT):
                    page = (page + (1 if e.key == pg.K_RIGHT else -1)) % 3
        win.blit(
            pg.transform.scale(
                draw(scene, pg.time.get_ticks() / 1000, page, it), win.get_size()
            ),
            (0, 0),
        )
        pg.display.flip()
        clock.tick(60)


if __name__ == "__main__":
    main()
