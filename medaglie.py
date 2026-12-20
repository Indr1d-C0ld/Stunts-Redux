"""Distintivi disegnati a 36 pixel con la tavolozza VGA del gioco."""

from functools import lru_cache
from math import cos, sin, pi
import pygame as pg
from scena import canvas, text

TINTE = (99, 221, 72, 109, 88, 196, 217, 102, 222)


@lru_cache(112)
def icona(n):
    s = canvas((36, 36))
    s.set_colorkey(0)
    g, i = divmod(n, 12)
    oro = TINTE[g]
    bianco = 254

    def box(x, y, w, h, c):
        s.fill(c, (x, y, w, h))

    def L(a, b, c, w=1):
        pg.draw.line(s, c, a, b, w)

    def C(x, y, r, c):
        pg.draw.circle(s, c, (x, y), r)

    def P(c, *v):
        pg.draw.polygon(s, c, v)

    def T(t, y, c=254, x=18, z=9):
        text(s, str(t), x, y, c, z, True, True)

    def stella(x, y, c=110):
        L((x - 2, y), (x + 2, y), c)
        L((x, y - 2), (x, y + 2), c)
        box(x, y, 1, 1, 255)

    def ruota(x, y, r):
        for k, c in ((r, 3), (r - 1, 26), (r - 3, 2), (r - 4, 231), (r - 5, 17)):
            C(x, y, max(1, k), c)
        for j in range(5):
            a = j * 1.257 - 0.3
            L((x, y), (x + int((r - 5) * cos(a)), y + int((r - 5) * sin(a))), 248)
        C(x, y, 2, 214)

    def drappo(x, y):
        L((x, y - 1), (x, y + 17), 232, 2)
        for a in range(5):
            for b in range(3):
                box(
                    x + 1 + 3 * a,
                    y + 3 * b + int(a in (2, 3)),
                    3,
                    3,
                    252 if (a + b) % 2 == 0 else 4,
                )

    def goccia(x, y, c):
        P(c, (x, y - 12), (x + 7, y), (x - 7, y))
        C(x, y, 7, c)
        L((x - 4, y), (x - 2, y + 3), 252, 2)

    def ala(x, y, sg):
        for j in range(4):
            L((x, y + j * 3), (x + sg * (12 - 2 * j), y - 3 + j * 3), 253 - j * 6, 2)

    for y in range(36):
        k = min(5, max(0, 5 - y, y - 30))
        box(k, y, 36 - 2 * k, 1, 226 if y < 16 else 22)
        if 1 < y < 34:
            box(k + 2, y, 32 - 2 * k, 1, 7 + y // 3)
    L((6, 1), (29, 1), 250)
    if n < 0:
        for r, c in ((7, 234), (5, 10)):
            C(18, 15, r, c)
        box(11, 14, 2, 5, 234)
        box(23, 14, 2, 5, 234)
        box(9, 16, 18, 12, 4)
        box(10, 16, 16, 10, 224)
        box(10, 16, 16, 1, 244)
        C(18, 20, 2, 2)
        box(17, 21, 3, 3, 2)
        return s
    for j in range(3):
        L((3, 26 + j * 2), (31, 26 + j * 2), 28 - j * 5)
    if g == 8:
        if i <= 3:
            for x in (8, 16, 24):
                L((x + 4, 6), (x, 12), 216, 2)
                L((x + 6, 7), (x + 4, 10), 250)
            if i == 0:
                P(106, (19, 8), (10, 22), (17, 22), (14, 31), (27, 15), (19, 15))
            elif i == 1:
                ruota(18, 21, 10)
            elif i == 2:
                for x, y in ((8, 20), (18, 16), (28, 20)):
                    goccia(x, y, 222)
                for y in (26, 29):
                    L((6, y), (30, y), 219)
            else:
                L((6, 18), (14, 26), 111, 4)
                L((14, 26), (29, 12), 111, 4)
        elif i < 6:
            ruota(17, 19, 11)
            if i == 4:
                for x, y, r in (
                    (12, 11, 4),
                    (25, 23, 5),
                    (21, 14, 2),
                    (9, 24, 3),
                    (29, 14, 2),
                ):
                    C(x, y, r, 81)
                    C(x - 1, y - 1, 1, 99)
            else:
                for x, y in ((8, 9), (26, 16), (19, 26)):
                    stella(x, y, 252)
                goccia(26, 9, 220)
        elif i == 6:
            for x in (11, 24):
                for y in (11, 24):
                    ruota(x, y, 6)
        elif i == 7:
            L((10, 26), (25, 10), 232, 5)
            C(24, 11, 7, 246)
            C(27, 8, 5, 10)
            C(10, 26, 4, 248)
            C(10, 26, 2, 9)
        elif i == 8:
            for x in (8, 18, 28):
                C(x, 13, 5, 101)
                box(x - 4, 13, 8, 3, 7)
                box(x - 4, 20, 8, 7, 219)
        elif i == 9:
            drappo(10, 7)
            L((6, 28), (14, 22), 172, 2)
            L((14, 22), (19, 28), 173, 2)
            L((19, 28), (28, 21), 176, 2)
        elif i == 10:
            P(101, (6, 17), (14, 7), (27, 7), (30, 24), (7, 28))
            P(208, (10, 16), (15, 9), (25, 9), (26, 15))
            box(20, 19, 6, 2, 15)
            stella(8, 8)
        else:
            for y in (24, 20, 16, 12):
                box(8, y, 20, 5, 90)
                box(9, y, 18, 2, 108)
            T("CR", 5, 253)
            stella(27, 10)
    elif g == 0:
        from traguardi import SOGLIE

        if i < 9:
            C(18, 17, 14, 3)
            C(18, 17, 13, 228)
            C(18, 17, 12, 7)
            for k in range(13):
                a = 2.65 + k * 0.345
                L(
                    (18 + 11 * cos(a), 17 + 11 * sin(a)),
                    (18 + 9 * cos(a), 17 + 9 * sin(a)),
                    180 if k > 9 else 218,
                )
            a = 2.7 + i * 0.49
            L((18, 17), (18 + 10 * cos(a), 17 + 10 * sin(a)), 190, 2)
            C(18, 17, 2, 110)
            box(7, 22, 22, 10, 2)
            T(SOGLIE[i], 21, 109)
        elif i == 9:
            ala(15, 13, -1)
            ala(21, 13, 1)
            C(18, 17, 8, 2)
            T(80, 11, 220)
        elif i == 10:
            for x in (11, 18, 25):
                P(
                    96 + x // 3,
                    (x - 6, 9),
                    (x + 2, 9),
                    (x + 7, 17),
                    (x + 2, 25),
                    (x - 6, 25),
                    (x, 17),
                )
            T(120, 22)
        else:
            P(98, (20, 4), (8, 20), (16, 20), (12, 32), (29, 13), (20, 13), (24, 4))
            L((19, 7), (11, 18), 111)
    elif g == 1:
        from traguardi import AUTO

        if i < 11:
            from atlante import render3d

            C(18, 16, 12, 64 + i * 3)
            for y in (17, 20, 23):
                box(5, y, 26, 1, 12)
            pic = render3d(AUTO[i] + ":0", (62, 36), 0.96, 0.29, 0, paint=i % 7)
            s.blit(pg.transform.scale(pic, (34, 20)), (1, 6))
            T(AUTO[i], 23, 251, z=8)
        else:
            C(12, 12, 8, 94)
            C(12, 12, 4, 8)
            L((17, 17), (29, 29), 102, 4)
            L((24, 23), (27, 20), 106, 3)
            L((28, 27), (31, 24), 98, 3)
            stella(7, 7)
    elif g == 2:
        from piloti import foto

        s.blit(pg.transform.scale(foto(i % 6 + 1), (26, 26)), (5, 5))
        if i >= 6:
            drappo(16, 19)
        else:
            box(3, 22, 14, 10, 4)
            T("VS", 21, 100, 10)
    elif g == 3:
        C(17, 14, 10, 74 + i * 2)
        for y in (15, 18, 21):
            box(6, y, 23, 1, 13)
        if i < 4:
            for k in range(i + 1):
                y = 26 - k * 6
                P(
                    222 - k * 2,
                    (8, y),
                    (18, y - 5),
                    (28, y),
                    (28, y + 3),
                    (18, y - 2),
                    (8, y + 3),
                )
            stella(18, 5)
        elif i in (4, 5, 7):
            ruota(18, 16, 9)
            box(5, 26, 26, 3, 216 if i == 4 else 105 if i == 5 else 34)
            for x in range(6, 31, 4):
                L((x, 25), (x - 2, 22 if i != 7 else 20), 110 if i != 7 else 222)
            if i == 5:
                stella(27, 8)
        elif i == 6:
            P(
                248,
                (4, 26),
                (16, 16),
                (7, 10),
                (10, 9),
                (20, 13),
                (31, 5),
                (25, 17),
                (28, 26),
                (25, 28),
                (20, 21),
            )
            L((5, 30), (15, 21), 96, 2)
        elif i < 10:
            for x in (8, 18, 28):
                P(234, (x - 5, 29), (x, 21), (x + 4, 29))
            T(2 if i == 8 else 5, 4, 253, z=14)
        else:
            ala(15, 11, -1)
            ala(21, 11, 1)
            C(18, 17, 9, 3)
            C(18, 17, 8, 99)
            C(18, 17, 7, 10)
            T(10 if i == 10 else 60, 11, 255)
    elif g == 4:
        if i < 7:
            for j in range(5):
                r = (232, 76, 219, 207)[(i + j) % 4 if i >= 4 else i]
                P(
                    r,
                    (5 + j * 5, 29),
                    (10 + j * 5, 29),
                    (14 + j * 2, 8),
                    (12 + j * 2, 8),
                )
            for y in (10, 16, 24):
                box(17, y, 2, 4, 111)
            if i < 4:
                ruota(12, 22, 8)
            elif i == 4:
                L((6, 7), (30, 28), 100, 2)
            elif i == 5:
                T(3, 9, 3, z=12)
            else:
                stella(27, 9)
        elif i == 7:
            for y in (15, 20, 25):
                for x in (6, 14, 22):
                    L((x, y), (x + 4, y - 3), 220, 2)
                    L((x + 4, y - 3), (x + 8, y), 214, 2)
            goccia(17, 16, 218)
        elif i == 8:
            for k in range(6):
                a = k * pi / 3
                L((18, 18), (18 + 13 * cos(a), 18 + 13 * sin(a)), 221, 2)
                stella(round(18 + 9 * cos(a)), round(18 + 9 * sin(a)), 244)
        elif i == 9:
            for j in range(9):
                C(6 + j * 2, 25 - j % 4 * 3, 2 + j % 3, 82 + j)
            ruota(22, 16, 10)
        elif i == 10:
            C(18, 18, 13, 231)
            goccia(18, 20, 3)
        else:
            for x in range(6, 32, 4):
                L((x, 28), (x - 3, 7 + x % 7), 218, 2)
            ruota(22, 21, 8)
    elif g == 5:
        if i == 0:
            P(165, (5, 10), (14, 10), (19, 17), (25, 9), (30, 9), (30, 26), (5, 26))
            L((5, 11), (13, 11), 195)
            stella(19, 15)
        elif i == 1:
            P(206, (5, 26), (9, 9), (27, 9), (31, 26))
            for a in range(8):
                L((16, 18), (16 + 10 * cos(a * 0.8), 18 + 8 * sin(a * 0.8)), 246)
        elif i == 2:
            for x, y in ((7, 20), (19, 27), (24, 11)):
                P(180 + y // 3, (x - 3, y - 6), (x + 6, y - 3), (x + 1, y + 4))
            stella(11, 10)
        elif i == 3:
            C(16, 17, 10, 227)
            C(16, 17, 8, 76)
            L((12, 10), (18, 17), 4, 2)
            L((18, 17), (15, 25), 4, 2)
            for y in (10, 17, 24):
                L((27, y), (31, y), 110)
        elif i in (4, 5, 6):
            ruota(17, 19, 12)
            if i == 4:
                L((23, 13), (29, 6), 244, 2)
                L((25, 5), (31, 9), 255, 2)
            elif i == 5:
                for x, y in ((7, 7), (18, 4), (29, 9)):
                    stella(x, y, 101)
                P(13, (16, 19), (23, 5), (32, 12))
            else:
                C(17, 19, 9, 232)
                C(17, 19, 6, 3)
                L((22, 11), (17, 19), 252, 2)
        elif i in (7, 8):
            box(6, 23, 24, 5, 217 if i == 7 else 87)
            goccia(18, 17, 221 if i == 7 else 85)
        elif i == 9:
            box(16, 5, 4, 26, 232)
            for y in (6, 11, 16, 21, 26):
                L((10, y + 3), (25, y), 182, 3)
                L((11, y + 2), (23, y), 99)
        elif i == 10:
            L((8, 28), (25, 11), 233, 5)
            C(24, 11, 7, 245)
            P(11, (23, 3), (23, 12), (32, 10))
            C(8, 28, 2, 6)
        else:
            C(18, 18, 13, 211)
            L((9, 18), (15, 24), 255, 4)
            L((15, 24), (27, 10), 255, 4)
    elif g == 6:
        if i < 4:
            for x in (9, 18, 27):
                L((x, 8), (x, 27), 233, 2)
            L((9, 17), (27, 17), 233, 2)
            C((18, 27, 9, 27)[i], (27, 8, 8, 27)[i], 5, 98)
            T(("4", "5", "+", "-")[i], 12, 255)
        elif i < 7:
            for x in (10, 20):
                for y in range(6, 30):
                    box(x + round(4 * sin(y * 0.22 + i)), y, 5, 1, 225 + i * 3)
            if i == 4:
                stella(9, 10)
            if i == 6:
                stella(26, 24, 104)
        elif i in (7, 8):
            for r, c in (
                (13, 179 if i == 8 else 246),
                (10, 10),
                (8, 92 if i == 8 else 231),
                (4, 1),
            ):
                C(18, 18, r, c)
            box(24, 12, 6, 11, 176 if i == 7 else 105)
        elif i == 9:
            for y in (6, 12, 18, 24):
                for x in (6, 18):
                    box(x, y, 11, 5, 74 + y)
                    stella(8 + y // 2, 18)
        else:
            for x, y, c in ((7, 12, 182), (20, 5 if i == 11 else 12, 219)):
                box(x, y, 9, 17, c)
                box(x + 1, y + 4, 7, 5, 5)
                box(x + 1, y + 12, 7, 2, 7)
    elif i < 3:
        drappo(6, 7)
        box(16, 20, 16, 11, 2)
        T((1, 5, 20)[i], 20, 106, 24)
    elif i == 3:
        drappo(10, 8)
        stella(27, 23)
        stella(10, 6)
    elif i == 4:
        drappo(7, 7)
        C(23, 23, 8, 2)
        T("M", 16, 106, 23, 11)
    elif i == 5:
        drappo(13, 6)
        ala(15, 20, -1)
    elif i in (6, 7):
        for x, c in ((6, 219), (14, 208), (22, 220)):
            box(x, 9, 8, 18, c)
        C(18, 15, 7, 176)
        C(18, 15, 3, 3)
        P(176, (12, 18), (24, 18), (18, 27))
        T(3 if i == 6 else 6, 4)
    elif i < 10:
        box(4, 10, 28, 15, 229)
        box(5, 11, 26, 13, 2)
        T(10 if i == 8 else 100, 11, 109)
        T("MI", 24, z=7)
    elif i == 10:
        for x in (10, 18, 26):
            for y in (11, 23):
                C(x, y, 5, 200 + x // 2)
                box(x - 4, y - 1, 7, 2, 6)
    else:
        for x in (11, 25):
            C(x, 13, 6, 97)
            C(x, 13, 4, 8)
        box(16, 17, 4, 10, 94)
        box(10, 26, 16, 4, 102)
        P(100, (9, 7), (27, 7), (23, 19), (18, 22), (13, 19))
        L((11, 8), (24, 8), 111, 2)
        stella(15, 12)
    return s
