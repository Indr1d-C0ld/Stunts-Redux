"""Incrocio al tramonto. Le zone cliccabili sono quelle del menu DOS."""

import pygame as pg
import numpy as np
from scena import canvas, backdrop, buildings, rect, line, dot, poly, text
from math import sin
import random


def strada():
    s = canvas((320, 200))
    bg = backdrop()
    s.blit(bg, (0, -8))
    for j in range(2):
        layer = buildings(88 + j, 93 + 8 * j, 24 - 14 * j)
        s.blit(layer, (0, -9))
    # Ponte sospeso con luci sulle funi.
    for x in (118, 202):
        for d in (-1, 1):
            for h in range(0, 59, 10):
                u = x + d * h
                y = int(46 + min(h, 42) * 1.24 - h * h * 0.012)
                if d * (160 - x) > 0 and h > 42:
                    continue
                line(s, 26, u, y, u, 91)
                line(s, 89, x, 46, u, y)
                dot(s, 107, u, y)
        rect(s, 2, x - 2, 45, 5, 50)
        line(s, 180, x - 2, 46, x - 2, 92)
        rect(s, 99, x - 1, 44, 2, 2)
    for y in range(93, 200):
        h = y - 93
        w = 14 + h * 2
        line(s, 9 + h // 9, 0, y, 319, y)
        line(s, 3 + h // 13, 160 - w, y, 160 + w, y)
        for side in (-1, 1):
            x = 160 + side * w
            line(s, 203 if (h // 5) % 2 else 219, x, y, x + side * (1 + h // 14), y)
            if (h // 7) % 2 == 0:
                line(
                    s,
                    235,
                    160 + side * w // 2,
                    y,
                    160 + side * (w // 2 + 1 + h // 23),
                    y,
                )
    r = random.Random(75)
    for _ in range(750):
        x = r.randrange(320)
        y = r.randrange(98, 200)
        line(s, r.choice((4, 12, 16)), x, y, x + r.randint(0, 4), y)
    for d in [-1, 1]:

        def pt(w, y):
            return 160 + d * w, y

        poly(s, 14, pt(16, 93), pt(160, 115), pt(160, 146), pt(16, 94))
        for i, col in enumerate((220, 7, 30, 219)):
            line(s, col, *pt(16, 93 + i), *pt(160, 115 + i * 8))
        for j in range(5):
            w = 25 + j * j * 8
            x, y = pt(w, 94 + (w - 16) // 6)
            rect(s, 2, x, y, 1 + j, 2 + j * 5)
            rect(s, 102, x, y + 1, 1 + j, 1 + j)
        for x, y in [(31, 112), (87, 81), (223, 73), (283, 112)]:
            if (x < 160) == (d < 0):
                rect(s, 0, x - 3, y, 6, 46)
                rect(s, 224, x - 2, y, 2, 46)
    return s


def coupe(s, t):
    pg.draw.ellipse(s, 0, (85, 175, 150, 22))
    for x in [103, 197]:
        rect(s, 0, x, 162, 20, 29)
        for j in range(4):
            line(s, 9, x + 2 + j * 4, 179, x + 2 + j * 4, 188)
    # Carrozzeria simmetrica vista da dietro.
    for d in (-1, 1):

        def shape(c, *pairs):
            poly(s, c, *[(160 + d * u, v) for u, v in pairs])

        def bar(c, u, v, w, h):
            rect(s, c, 160 + u if d > 0 else 161 - u - w, v, w, h)

        shape(
            1,
            (0, 120),
            (25, 120),
            (32, 123),
            (47, 142),
            (59, 147),
            (62, 159),
            (59, 181),
            (48, 185),
            (0, 185),
        )
        shape(
            175,
            (0, 122),
            (26, 122),
            (44, 144),
            (58, 149),
            (60, 161),
            (54, 177),
            (0, 180),
        )
        shape(192, (0, 122), (26, 122), (43, 144), (26, 126), (0, 125))
        shape(2, (0, 125), (25, 125), (38, 143), (0, 143))
        shape(204, (0, 126), (23, 126), (33, 139), (0, 139))
        shape(211, (6, 126), (22, 126), (31, 137), (21, 135))
        for j in range(4):
            bar(2, 0, 131 + 3 * j, 29 + j * 2, 1)
        shape(130, (0, 145), (45, 144), (59, 150), (60, 170), (0, 170))
        bar(3, 0, 152, 59, 14)
        bar(186, 0, 166, 58, 2)
        bar(119, 0, 168, 58, 7)
        bar(3, 0, 175, 57, 6)
        bar(185, 0, 181, 54, 1)
        bar(200, 40, 141, 12, 3)
        bar(175, 42, 140, 11, 3)
        bar(7, 31, 141, 4, 8)
        bar(2, 0, 138, 58, 5)
        bar(181, 0, 137, 59, 3)
        bar(196, 0, 137, 59, 1)
        for u in (31, 47):
            x = 160 + d * u
            for radius, c in [
                (7, 1),
                (6, 143),
                (5, 175),
                (4, 191 if sin(t * 3) > 0 else 183),
                (2, 156),
            ]:
                pg.draw.circle(s, c, (x, 159), radius)
            dot(s, 106, x - 2, 156)
        for j in range(2):
            x = 160 + d * (33 + 9 * j)
            for radius, c in ((4, 224), (3, 1), (2, 12)):
                pg.draw.circle(s, c, (x, 179), radius)
            line(s, 250, x - 2, 176, x + 1, 176)
    rect(s, 0, 138, 168, 45, 14)
    rect(s, 241, 140, 169, 41, 11)
    text(s, "STUNTS", 160, 169, 2, 9, True, True)


class Incrocio:
    def __init__(self, it):
        self.it = it
        self.bg = strada()
        self.s = canvas((320, 200))

        self.base = None
        self.pending = None
        self.last = 2

    def draw(self, src, t):
        if src.get_size() != (320, 200):
            return None
        if (
            sum(
                src.get_at((x, y))[:3] == (0, 0, 231)
                for x, y in ((80, 90), (88, 84), (82, 94), (92, 91))
            )
            < 2
        ):
            return None
        frame = pg.surfarray.array2d(src)
        targets = [
            (36, 143, 58, "Rivale", "Rival"),
            (87, 98, 51, "Auto", "Car"),
            (160, 158, 43, "VIA", "GO"),
            (222, 90, 52, "Pista", "Track"),
            (283, 141, 62, "Opzioni", "Options"),
        ]
        # Cornici da tastiera misurate sul framebuffer MCGA.
        frames = [
            (5, 114, 67, 170),
            (66, 77, 107, 120),
            (105, 119, 208, 197),
            (190, 76, 253, 122),
            (255, 116, 312, 166),
        ]
        # La cornice selezionata lampeggia. Entrambi i lati hanno lo stesso colore.
        for j, (x, y, u, v) in enumerate(frames):
            edges = frame[[x, u], y : v + 1]
            if any(
                np.count_nonzero(edges == src.map_rgb(c)) > 55
                for c in ((255, 255, 85), (170, 0, 170))
            ):
                self.last = j
                if self.base is None:
                    if self.pending is None or not np.array_equal(frame, self.pending):
                        self.pending = frame
                        return None
                    self.base = frame
                    self.pending = None
                break
        if self.base is None:
            return None
        delta = frame != self.base
        if np.count_nonzero(delta) > 1100:
            return None
        for x, y, u, v in frames:
            delta[x, y : v + 1] = delta[u, y : v + 1] = False
            delta[x : u + 1, y] = delta[x : u + 1, v] = False
        delta[102:108, 118:121] = False
        if delta.sum() > 115:
            return None
        s = self.s
        s.blit(self.bg, (0, 0))
        for j in range(16):
            x = (j * 89 + int(t * (4 + j % 3))) % 356 - 36
            y = 25 + (j * 17) % 40
            line(s, 59 + y // 3, x, y, x + 6 + j, y)
        for x in (118, 202):
            if int(t * 2) % 2:
                rect(s, 183, x - 1, 43, 3, 2)
        for j in range(6):
            x = (int(t * 21) + 71 * j) % 334 - 8
            rect(s, 5, x, 89, 8, 3)
            dot(s, 185, x, 90)
            dot(s, 108, x + 7, 90)
        coupe(s, t)
        for i, (x, y, w, it, en) in enumerate(targets):
            on = self.last == i
            h = 16 if i == 2 else 25
            label = it if self.it else en
            a = x - w // 2
            b = y - h // 2
            rect(s, 0, a - 2, b - 2, w + 4, h + 5)
            rect(s, 105 if on else 219, a - 1, b - 1, w + 2, h + 2)
            rect(s, 98 if on else 5, a, b, w, h)
            if i != 2:
                line(s, 109 if on else 205, a + 2, b + 2, a + w - 3, b + 2)
                line(s, 82 if on else 205, a + 2, b + h - 3, a + w - 3, b + h - 3)
                for u in (a + 2, a + w - 3):
                    dot(s, 1, u, b + 2)
                    dot(s, 1, u, b + h - 3)
            text(
                s,
                label.upper(),
                x,
                y - 6,
                1 if on else 252,
                11 if i != 4 else 10,
                True,
                True,
            )
            if on:
                v = b - 6 + round(1.7 * sin(t * 5))
                poly(s, 105, (x - 4, v - 4), (x + 4, v - 4), (x, v))
        result = s.convert()
        # Ripristina la freccia DOS alla sua posizione esatta.
        pixels = pg.surfarray.pixels2d(result)
        pixels[delta] = frame[delta]
        del pixels
        return result
