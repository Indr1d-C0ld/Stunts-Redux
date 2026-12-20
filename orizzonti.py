"""Fondali ciclici in pixel art. Gli assi della vista provengono dal motore DOS."""

from functools import lru_cache
from math import sin, cos, tau
import random
import numpy as np
import pygame as pg

# Zenit, mezzocielo, orizzonte, luce, lontananza, ombra, primo piano, accento.
TEMI = [
    (0x372355, 0xB64C66, 0xFFBD59, 0xFFEDA1, 0xE87845, 0xA23949, 0x54283D, 0xFFAB50),
    (0x153768, 0x437CBC, 0xFF9F86, 0xFFEDB5, 0xB3658E, 0x564F86, 0x153952, 0x288581),
    (0x101539, 0x38559D, 0xA7DDED, 0xE6FCFF, 0x728CCA, 0x404F92, 0x192C55, 0x9EBDE8),
    (0x110E31, 0x522780, 0xFF6B91, 0xFFDF8D, 0x983F83, 0x4D2868, 0x201C46, 0x47DBE4),
    (0x24386C, 0x9194BF, 0xFFCF82, 0xFFF6BB, 0xB78679, 0x64516A, 0x233D44, 0xD19355),
]


def sfuma(a, b, t):
    return sum(
        round((a >> k & 255) * (1 - t) + (b >> k & 255) * t) << k for k in (0, 8, 16)
    )


@lru_cache(5)
def fascia(i):
    r = random.Random(286 + i)
    cielo, medio, caldo, luce, fondo, ombra, nero, bordo = TEMI[i]
    s = pg.Surface((1024, 256), depth=32)

    def linea(c, x, y, u, v):
        pg.draw.line(s, c, (x, y), (u, v))

    def box(c, x, y, w, h):
        pg.draw.rect(s, c, (x, y, w, h))

    def pol(c, *pts):
        pg.draw.polygon(s, c, pts)

    # Il bordo inferiore del paesaggio e' a quota 216.
    for y in range(256):
        t = max(0, min(40, (y - 94) // 3))
        c = (
            sfuma(cielo, medio, t / 20)
            if t < 20
            else sfuma(medio, caldo, (t - 20) / 20)
        )
        linea(c, 0, y, 1023, y)
    for _ in range(470):
        x, y = r.randrange(1024), r.randrange(72, 159 if i in (2, 3) else 132)
        s.set_at((x, y), r.choice([luce, medio, bordo]))
    for x in (94, 744):
        y = 168 if i in (2, 3) else 180
        radius = [19, 16, 11, 17, 15][i]
        for j in range(-radius, radius + 1):
            if i in (0, 3) and j > 0 and j % 4 == 0:
                continue
            h = int((radius**2 - j * j) ** 0.5)
            linea(luce if j < 3 else bordo, x - h, y + j, x + h, y + j)
        if i == 2:
            for a, b in [(-6, 1), (3, -5), (2, 6)]:
                pg.draw.circle(s, 0xBAD9EF, (x + a, y + b), 2)
    for _ in range(51):
        x, y = r.randrange(1024), r.randrange(138, 190)
        w = r.randrange(10, 55)
        for k in range(r.randrange(2, 7)):
            b = x + r.randrange(w)
            linea(sfuma(medio, fondo, 0.45), b, y - k, b + w // 2, y - k)
        linea(sfuma(luce, caldo, 0.6), x, y + 1, x + w, y + 1)
    for n in range(2):
        c = [fondo, ombra][n]
        for x in range(1024):
            h = round(
                194
                + 9 * n
                + 4 * sin(tau * x / 128 + n)
                + 3 * sin(tau * x / 256)
                + sin(tau * x / 32 + n)
            )
            linea(c, x, h + r.randrange(2), x, 255)
    if i == 0:
        for x in range(15, 1000, 64):
            h = r.randrange(164, 195)
            w = r.randrange(6, 23)
            pol(
                ombra,
                (x - 16, 206),
                (x - 3, h + 14),
                (x, h),
                (x + w, h),
                (x + w + 3, h + 15),
                (x + w + 20, 206),
            )
            box(bordo, x, h, w, 1)
            for k in range(0, w, 3):
                box(fondo, x + k, h + 1, 2, r.randrange(3, 14))
            linea(nero, x - 10, 203, x + w + 12, 203)
        for x in (48, 190, 403, 595, 690, 876):
            box(nero, x, 184, 3, 26)
            for d in (-1, 1):
                y = 194 + d * 3
                box(nero, x + 6 * d, y - 7, 2, 8)
                linea(nero, x + 6 * d, y, x, y)
    if i == 1:
        for x in (35, 180, 302, 466, 572, 695, 822, 987):
            h = r.randrange(166, 187)
            for j in range(210 - h):
                box(nero, x + j * j // 135, h + j, 2 + j // 18, 1)
            for a in range(-3, 4):
                for j in range(19):
                    u = x + round(j * sin(a * 0.5))
                    v = h + round(0.055 * j * j - j * cos(a * 0.5) - 0.45 * j)
                    box(nero, u, v, 2, 2 + j % 3)
                    if j % 2:
                        s.set_at((u, v), bordo)
    if i == 2:
        for x in range(26, 1020, 49):
            h = r.randrange(150, 185)
            pol(ombra, (x - 48, 209), (x, h), (x + 50, 209))
            pol(
                bordo,
                (x - 48, 209),
                (x, h),
                (x - 8, h + 20),
                (x - 5, h + 19),
                (x - 24, 202),
            )
            pol(
                luce,
                (x - 17, h + (209 - h) * 17 // 48),
                (x, h),
                (x + 16, h + (209 - h) * 16 // 50),
                (x + 5, h + 7),
                (x + 7, h + 14),
                (x, h + 6),
                (x - 7, h + 15),
                (x - 5, h + 9),
            )
        for x in range(0, 1024, 5):
            y = r.randrange(189, 206)
            for j in range(3):
                pol(
                    nero,
                    (x, y + 4 * j),
                    (x - 3 - j, y + 8 + 4 * j),
                    (x + 3 + j, y + 8 + 4 * j),
                )
    if i == 3:
        for n in range(2):
            x = 0
            while x < 1024:
                w = r.randrange(6, 20)
                y = r.randrange(158 + 16 * n, 200)
                c = (ombra, nero)[n]
                box(c, x, y, w, 217 - y)
                box(fondo, x, y, 1, 210 - y)
                if r.randrange(3) == 0:
                    box(c, x + 2, y - 5, w - 4, 5)
                    box(c, x + 3, y - 12, 1, 9)
                    box(0xFF4265, x + 3, y - 12, 1, 1)
                neon = r.choice((luce, bordo, 0xFF608C))
                for j in range(y + 2, 208, 3):
                    for k in range(x + 2, x + w - 1, 3):
                        if r.randrange(3) == 0:
                            box(neon, k, j, 2, 1)
                if w > 15:
                    box(neon, x + 1, y + 1, w - 2, 1)
                x += w + r.randrange(1, 5)
    if i == 4:
        for x in range(8, 1020, 13):
            y = r.randrange(191, 205)
            box(nero, x, y, 2, 15)
            for j in range(8):
                u, v = x + r.randrange(-6, 7), y + r.randrange(-4, 4)
                pg.draw.circle(s, bordo, (u, v - 1), 4)
                pg.draw.circle(s, nero, (u, v + 1), 5)
        for x in range(63, 1024, 128):
            pol(nero, (x - 9, 210), (x - 4, 182), (x, 175), (x + 4, 182), (x + 9, 210))
            box(luce, x - 3, 189, 2, 3)
            box(bordo, x - 5, 184, 10, 1)
    return s


@lru_cache(2)
def animazione(i, f):
    s = fascia(i).copy()
    c = TEMI[i][6]
    if i == 4:
        for x in range(63, 1024, 128):
            for j in range(4):
                a = tau * (f / 96 + j / 4)
                u, v = cos(a), sin(a)
                pg.draw.line(s, c, (x, 182), (x + int(16 * u), 182 + int(16 * v)))
                pg.draw.line(
                    s,
                    c,
                    (x + int(6 * u), 182 + int(6 * v)),
                    (x + int(15 * u), 182 + int(15 * v)),
                    3,
                )
            s.set_at((x, 182), TEMI[i][3])
    elif i in (0, 1):
        for x in (126, 482, 624, 911):
            for j in range(5):
                u = (x + j * 10 + 4 * (f % 256)) % 1024
                v = 158 + abs(j - 2) * 3 + round(2 * sin(tau * f / 32))
                h = (-2, -1, 0, 1, 0, -1)[(f + j) % 6]
                pg.draw.lines(s, c, False, [(u - 3, v + h), (u, v), (u + 3, v + h)])
    else:
        for x in range(22, 1024, 63):
            y = 121 + x % 32
            if (f + x) % 12 < 3:
                pg.draw.line(s, 0xFFFFFF, (x - 1, y), (x + 1, y))
                pg.draw.line(s, 0xFFFFFF, (x, y - 1), (x, y + 1))
    return pg.surfarray.array2d(s).T


def leggi(read, ds):
    if read(ds + 0x186, 1) != b"\1" or read(ds + 0x18A, 1) == b"\4":
        return None
    from struct import unpack

    data = (
        read(ds + 0xA9F7, 1)
        + read(ds + 0x4C46, 8)
        + read(ds + 0x5740, 8)
        + read(ds + 0xACDC, 18)
    )
    return unpack("<B17h", data) if len(data) == 35 else None


@lru_cache(5)
def tinte(i):
    # Le rampe dei rilievi DOS e dei prati restano leggibili anche in ombra.
    dark, light, road = [
        (0x612D41, 0xE68C54, 0x514050),
        (0x113549, 0x4AB794, 0x3C415B),
        (0x233359, 0x98BFCF, 0x394263),
        (0x241D43, 0x956199, 0x363350),
        (0x24433C, 0xADB957, 0x51424B),
    ][i]
    pairs = [(0x494949, road)]
    for ramp in [
        (0x284100, 0x345900, 0x457100, 0x518600, 0x619E00, 0x75B600),
        (0x246920, 0x2C752C, 0x388234, 0x459241, 0x71C76D, 0x86E386),
    ]:
        pairs.extend((old, sfuma(dark, light, k / 5)) for k, old in enumerate(ramp))
    pairs.extend(
        (old, sfuma(dark, light, k))
        for old, k in [
            (0x519E4D, 0.65),
            (0x59AA59, 0.74),
            (0x185914, 0.06),
            (0x0C4D08, 0.02),
        ]
    )
    distant, _, near = TEMI[i][4:7]
    pairs.extend(
        (old, sfuma(near, distant, k / 9))
        for k, old in enumerate(
            (
                0x005959,
                0x007171,
                0x008686,
                0x009E9E,
                0x00B6B6,
                0x00CFCF,
                0x00E7E7,
                0x20FFFF,
            )
        )
    )
    return pairs


def dipingi(pix, vista, tick, hz):
    if vista is None:
        return False
    i, cx, cy, fx, fy, l, r, t, b, *m = vista
    if i >= 5 or min(fx, fy, hz) <= 0 or not (0 <= l < r <= 320 and 0 <= t < b <= 200):
        return False
    area = pix[t:b, l:r]
    sky = (area == 0x5DFFFF) | (area == 0x41FFFF)
    from atlante import engine

    if area.dtype == np.uint32 and area.strides[1] == 4:
        engine.environment(area.ctypes.data, area.strides[0] // 4, r - l, b - t, i)
    for old, new in tinte(i):
        area[area == old] = new
    if not sky.any():
        return True
    # Inversa della rotazione della telecamera, per ogni raggio visibile.
    y, x = np.nonzero(sky)
    dx = (x.astype("f") + l - cx) / fx
    dy = (cy - t - y.astype("f")) / fy
    a, d, e = [m[k] * dx + m[k + 1] * dy + m[k + 2] for k in (0, 3, 6)]
    u = (672 + np.rint(np.arctan2(a, e) * (1024 / tau)).astype("i")) & 1023
    v = np.clip(
        216 - np.rint(d * (fy / 16384) * (1.55 if b - t > 150 else 1.15)).astype("i"),
        0,
        255,
    )
    fase = tick * 10 // hz
    area[y, x] = animazione(i, fase % (768 if i < 2 else 24))[v, u]
    return True
