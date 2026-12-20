"""Scena a 320x200. Tutti gli indici colore appartengono alla stessa palette."""

import pygame as pg, random, math
from functools import lru_cache
from math import sin, cos, pi

P = []


def shade(a, b, n):
    x, y = bytes.fromhex(a), bytes.fromhex(b)
    P.extend(
        tuple(round(u + (v - u) * i / (n - 1)) for u, v in zip(x, y)) for i in range(n)
    )


shade("080b20", "383363", 32)
shade("3e3777", "cc4c80", 32)
shade("ce4e7a", "ffaf52", 32)
shade("ffb350", "fffed1", 16)
shade("250e2c", "a20e32", 32)
shade("a20e32", "fe2d26", 32)
shade("ff3022", "ffe391", 24)
shade("122047", "57cbd7", 24)
shade("7679ac", "ffffff", 32)


def canvas(size):
    q = pg.Surface(size, depth=8)
    q.set_palette(P)
    return q


def rect(s, c, x, y, w, h):
    pg.draw.rect(s, c, (x, y, w, h))


def poly(s, c, *p):
    pg.draw.polygon(s, c, p)


def line(s, c, x, y, u, v):
    pg.draw.line(s, c, (x, y), (u, v))


def dot(s, c, x, y):
    s.set_at((int(x), int(y)), c)


@lru_cache(None)
def font(size, bold=False):
    return pg.font.Font(
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono"
        + ("-Bold" if bold else "")
        + ".ttf",
        size,
    )


def text(s, t, x, y, c=255, size=8, center=False, bold=False):
    a = font(size, bold).render(t, False, P[c])
    s.blit(a, (x - a.get_width() // 2 if center else x, y))


def backdrop():
    s = canvas((320, 200))
    r = random.Random(286)
    for y in range(120):
        rect(s, round(10 + 86 * (y / 120) ** 1.35), 0, y, 320, 1)
    for i in range(120):
        x, y = r.randrange(320), r.randrange(57)
        dot(s, r.randint(225, 252), x, y)
        if i % 24 == 0:
            line(s, 235, x - 1, y, x + 1, y)
            line(s, 235, x, y - 1, x, y + 1)
    for y in range(-35, 36):
        dx = round((35**2 - y * y) ** 0.5)
        if y < 0 or y % 5 > min(3, y // 10):
            rect(s, 111 - (y + 35) // 5, 252 - dx, 65 + y, dx * 2 + 1, 1)
    for _ in range(35):
        x = r.randrange(330)
        y = r.randrange(50, 90)
        line(s, r.choice((74, 80, 87, 93)), x, y, x + r.randint(5, 32), y)
    for j in range(2):
        x = -20
        while x < 320:
            h = r.randint(55 + 15 * j, 82 + 8 * j)
            w = r.randint(12, 46)
            poly(s, 40 - j * 13, (x - w, 110), (x, h), (x + w, 110))
            poly(
                s,
                53 - j * 14,
                (x, h),
                (x + 3, h + 12),
                (x + 1, h + 11),
                (x + 9, h + 24),
                (x + 8, h + 21),
                (x + w, 110),
            )
            for z in range(7):
                a = r.randint(5, 20)
                line(s, 47 - j * 13, x + a // 2, h + a, x + a // 2 + 3, h + a + 5)
            x += w
    return s


def buildings(seed, base, shade):
    r = random.Random(seed)
    s = canvas((400, 120))
    s.set_colorkey(0)
    x = 0
    while x < 400:
        w = r.randint(6, 19)
        y = base - r.randrange(32)
        col = shade + r.randint(1, 5)
        rect(s, col, x, y, w, 120 - y)
        rect(s, col + 6, x + w - 3, y, 3, 120 - y)
        if w > 11:
            rect(s, col, x + 3, y - 3, w - 7, 4)
            line(s, col, x + 4, y - 8, x + 4, y)
            dot(s, 181, x + 4, y - 8)
        for k in range(x + 2, x + w - 2, 3):
            for m in range(y + 3, 114, 4):
                if r.random() < 0.54:
                    rect(
                        s,
                        r.choice([99, 86, 217, 43, col + 9]),
                        k,
                        m,
                        1 + r.randrange(2),
                        2,
                    )
        x += w + r.randrange(4)
    return s


def logo(s, t):
    letters = {
        "S": ["11111", "10000", "10000", "11111", "00001", "00001", "11111"],
        "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
        "U": ["10001", "10001", "10001", "10001", "10001", "10001", "11111"],
        "N": ["10001", "11001", "11001", "10101", "10011", "10011", "10001"],
    }
    for off in (4, 2, 0):
        for j, k in enumerate("STUNTS"):
            for y in range(28):
                row = letters[k][y // 4] if k != "N" else "10001"
                if k == "N":
                    rect(
                        s,
                        1
                        if off == 4
                        else 179
                        if off
                        else (255 - y if y < 14 else 202 + (y - 14) * 2),
                        19 + j * 30 + (27 - y) // 3 + round(y * 20 / 27),
                        16 + y + off,
                        5,
                        1,
                    )
                for i, q in enumerate(row):
                    if q == "1":
                        v = 255 - y if y < 14 else 202 + (y - 14) * 2
                        rect(
                            s,
                            1 if off == 4 else 179 if off else v,
                            19 + j * 30 + i * 5 + (27 - y) // 3,
                            16 + y + off,
                            5,
                            1,
                        )
    gleam = int(t * 127) % 480
    for y in range(16, 44):
        for dx in range(-2, 3):
            x = gleam - y // 2 + dx
            if 19 <= x <= 202 and s.get_at_mapped((x, y)) >= 200:
                dot(s, 255 - abs(dx) * 7, x, y)


def car():
    s = canvas((236, 69))
    s.set_colorkey(1)
    s.fill(1)
    poly(
        s,
        0,
        (6, 40),
        (11, 24),
        (68, 17),
        (90, 4),
        (107, 1),
        (137, 1),
        (177, 22),
        (217, 33),
        (231, 45),
        (232, 58),
        (14, 59),
    )
    poly(
        s,
        175,
        (8, 39),
        (11, 26),
        (65, 19),
        (91, 5),
        (132, 2),
        (176, 23),
        (214, 33),
        (228, 43),
        (229, 52),
        (12, 54),
    )
    poly(s, 197, (60, 21), (91, 4), (103, 2), (137, 2), (177, 23), (135, 5), (101, 5))
    poly(s, 3, (70, 21), (96, 5), (133, 5), (171, 23))
    poly(s, 203, (88, 20), (102, 6), (132, 6), (160, 21))
    poly(s, 213, (105, 6), (131, 6), (146, 15), (123, 11), (112, 15), (96, 16))
    poly(s, 5, (112, 19), (116, 14), (127, 12), (131, 18), (146, 20))
    poly(s, 204, (137, 6), (145, 9), (168, 22), (163, 22))
    line(s, 243, 142, 8, 166, 21)
    poly(s, 148, (83, 21), (96, 5), (102, 4), (88, 21))
    poly(s, 129, (16, 24), (64, 19), (43, 24))
    rect(s, 7, 10, 16, 45, 3)
    rect(s, 174, 9, 15, 46, 2)
    rect(s, 195, 9, 15, 45, 1)
    poly(s, 121, (15, 18), (20, 18), (28, 25), (19, 25))
    for j in range(7):
        line(s, 15, 50 + j * 3, 22, 55 + j * 3, 19)
    poly(
        s, 187, (9, 27), (67, 22), (170, 23), (214, 34), (190, 31), (153, 27), (81, 25)
    )
    line(s, 198, 12, 26, 63, 22)
    line(s, 194, 88, 24, 172, 24)
    poly(
        s, 157, (9, 32), (67, 29), (129, 31), (185, 29), (224, 40), (228, 49), (11, 53)
    )
    poly(s, 182, (15, 30), (74, 26), (133, 28), (191, 30), (207, 34), (135, 32))
    poly(s, 132, (8, 41), (226, 41), (229, 53), (14, 55))
    poly(s, 155, (14, 47), (133, 44), (228, 44), (228, 48), (12, 51))
    poly(s, 116, (7, 51), (125, 51), (207, 48), (232, 48), (231, 56), (13, 57))
    for j in range(6):
        line(s, 3, 68 + j, 33 + 3 * j, 126 - j * 5, 33 + 3 * j)
        line(s, 191, 70 + j, 34 + 3 * j, 122 - j * 5, 34 + 3 * j)
    line(s, 199, 66, 50, 154, 50)
    line(s, 169, 74, 52, 157, 52)
    line(s, 129, 91, 24, 89, 32)
    line(s, 130, 158, 26, 147, 49)
    rect(s, 4, 94, 28, 12, 2)
    rect(s, 194, 95, 28, 9, 1)
    rect(s, 9, 145, 22, 4, 4)
    rect(s, 152, 138, 20, 13, 4)
    rect(s, 192, 139, 20, 10, 1)
    poly(s, 6, (196, 31), (205, 23), (215, 26), (217, 35))
    poly(s, 255, (203, 25), (214, 27), (215, 32), (201, 30))
    line(s, 108, 205, 26, 214, 28)
    rect(s, 7, 212, 37, 14, 5)
    rect(s, 108, 216, 38, 9, 2)
    rect(s, 3, 210, 47, 19, 4)
    rect(s, 233, 220, 47, 8, 2)
    rect(s, 3, 8, 29, 14, 12)
    rect(s, 162, 9, 30, 11, 8)
    for j in range(3):
        rect(s, 195, 10, 31 + j * 3, 9, 1)
    rect(s, 226, 9, 51, 14, 2)
    rect(s, 9, 11, 53, 9, 2)
    for x in (44, 182):
        pg.draw.circle(s, 187, (x, 49), 21)
        pg.draw.circle(s, 118, (x, 50), 21)
        pg.draw.circle(s, 0, (x, 50), 20)
        rect(s, 1, x - 21, 58, 43, 11)
    return s


def wheel(s, x, y, t):
    for rad, col in [
        (18, 0),
        (16, 7),
        (14, 3),
        (12, 231),
        (11, 250),
        (10, 205),
        (9, 2),
        (6, 9),
    ]:
        pg.draw.circle(s, col, (x, y), rad)
    for i in range(5):
        a = t * 10 + 2 * pi * i / 5
        for da, col in ((0.15, 227), (0, 250)):
            line(
                s,
                col,
                x + 3 * cos(a),
                y + 3 * sin(a),
                x + 10 * cos(a + da),
                y + 10 * sin(a + da),
            )
    pg.draw.circle(s, 235, (x, y), 4)
    pg.draw.circle(s, 5, (x, y), 2)
    dot(s, 255, x, y)
    pg.draw.arc(s, 23, (x - 16, y - 16, 32, 32), 0.6, 2.7)


class Scena:
    def __init__(self):
        self.bg = backdrop()
        self.layers = [buildings(32, 99, 19), buildings(64, 109, 6)]
        self.car = car()
        self.s = canvas((320, 200))

    def draw(self, t, it):
        s = self.s
        s.blit(self.bg, (0, 0))
        for j, layer in enumerate(self.layers):
            x = -int(t * (6 + 14 * j)) % 400
            s.blit(layer, (x - 400, 0))
            s.blit(layer, (x, 0))
        rect(s, 8, 0, 110, 320, 90)
        for x in range(-42, 370, 42):
            x -= int(t * 75) % 42
            rect(s, 0, x, 102, 3, 12)
            rect(s, 220, x, 103, 1, 7)
        rect(s, 220, 0, 102, 320, 1)
        rect(s, 0, 0, 104, 320, 2)
        for j in range(42):
            y = 114 + j
            line(s, 10 + (j * 13 % 9), 0, y, 319, y)
            for x in range(0, 400, 80):
                rect(
                    s,
                    24,
                    (x + 13 * j - int(t * (100 + 3 * j))) % 400 - 40,
                    y,
                    12 + j // 2,
                    1,
                )
        for x in range(-100, 430, 100):
            rect(s, 96, x - int(t * 201) % 100, 152, 54, 2)
        x = 40 + int(4 * sin(t * 1.7))
        y = 81 + int(1.05 * sin(t * 8))
        poly(s, 229, (x + 210, y + 29), (319, y + 24), (319, 121), (x + 214, y + 32))
        pg.draw.ellipse(s, 0, (x + 4, 128, 231, 20))
        s.blit(self.car, (x, y))
        # Reflections move over the windscreen, side window and paintwork.
        for i in range(2):
            a = int(t * 95 + 4 * i) % 164
            for b in range(15):
                u = x + 162 - a - b // 2
                v = y + 6 + b
                if x + 90 < u < x + 160 and 203 <= s.get_at_mapped((u, v)) <= 213:
                    dot(s, 221 - i * 5, u, v)
        for u in (44, 182):
            wheel(s, x + u, 130, t)
        for i in range(9):
            line(s, 177 + i * 2, x + 10 - i * 3, y + 32, x + 11 - i * 3, y + 33)
        logo(s, t)
        rect(s, 1, 0, 157, 320, 43)
        for j, lang in enumerate(("ITALIANO", "ENGLISH")):
            chosen = it == (j == 0)
            x = 18 + 146 * j
            rect(s, 99 if chosen else 24, x, 162, 138, 18)
            if chosen:
                poly(s, 2, (x + 10, 167), (x + 15, 171), (x + 10, 175))
            text(s, lang, x + 69, 164, 2 if chosen else 248, 11, True, True)
        text(
            s,
            "INVIO PARTI  C CARRIERA  T TROFEI  G PAD  F9 AIUTO  ESC ESCI"
            if it
            else "ENTER START  C CAREER  T AWARDS  G PAD  F9 HELP  ESC QUIT",
            160,
            185,
            244,
            8,
            True,
        )
        return s
