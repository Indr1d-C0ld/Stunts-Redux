"""Pioggia e foschia indicizzate, sincronizzate con il tempo di gara."""

from functools import lru_cache
from math import sin, cos
import pygame as pg
import numpy as np

CLIMA = (
    ("Sereno", "Clear"),
    ("Pioggia", "Rain"),
    ("Nebbia", "Fog"),
    ("Notte", "Night"),
    ("Temporale", "Storm"),
    ("Variabile", "Dynamic"),
)


@lru_cache(10)
def atmosfera(pal, modo):
    # La palette di gara rimane a 256 colori. Otto livelli di foschia per tinta.
    src = np.array(pal, dtype=np.float32)
    cielo = np.array((94, 125, 155) if modo == 1 else (185, 192, 204))
    colori = np.clip(
        src * ([0.70, 0.78, 0.87] if modo == 1 else [0.86, 0.9, 0.96]) + [3, 7, 12],
        0,
        255,
    )
    colori[192:] = colori[192:] * 0.25 + cielo * 0.75
    colori = np.vstack([colori, np.tile(cielo, (256 - len(colori), 1))])
    t = np.linspace(0, 1, 8)[:, None, None]
    obiettivo = colori[None, :, :] * (1 - t) + cielo * t
    lut = np.empty((8, 256), dtype="u1")
    for j in range(8):
        lut[j] = ((obiettivo[j, :, None, :] - colori[None, :, :]) ** 2).sum(2).argmin(1)
    return [tuple(map(int, c)) for c in colori], lut


def pioggia(s, area, t, hz, v, interna=False, intensita=1.0):
    x, y, r, b = area
    w, h = r - x, b - y
    if w < 30 or h < 24:
        return
    clip = s.get_clip()
    s.set_clip((x, y, w, h))
    f = t * 40 // hz
    for i in range(round(108 * intensita)):
        d = 1 + i % 3
        px = x + (i * 113 + i * i * 11 - f * d) % w
        py = y + (i * 71 + i * i * 7 + f * (3 + d * 2)) % h
        dx = int((px - x - w * 0.5) * v / 4500) - 1
        pg.draw.line(
            s,
            (98, 139, 171) if d == 1 else (165, 198, 219),
            (px, py),
            (px + dx, py + 1 + d),
        )
    if interna and intensita > 0.05:
        ang = 0.19 + 1.25 * (0.5 - 0.5 * cos(t / hz * 5.2))
        for piv in (x + w // 3, x + 4 * w // 5):
            cy = b + 3
            # Le perle restano sul vetro fino alla passata della spazzola.
            for j in range(48):
                a = 0.2 + (j * 31 % 79) / 63
                dist = (0.25 + (j * 13 % 67) / 105) * h
                eta = (t / hz * 5.2) % 6.283185
                if eta < 3.14159 and a < ang or eta >= 3.14159 and a > ang:
                    continue
                px = int(piv - dist * cos(a))
                py = int(cy - dist * sin(a))
                pg.draw.line(s, (111, 154, 180), (px, py), (px + 1, py + 1))
                pg.draw.line(s, (207, 232, 245), (px, py), (px + 1, py))

            def punto(rad):
                return int(piv - rad * h * cos(ang)), int(cy - rad * h * sin(ang))

            pg.draw.line(s, (16, 24, 35), (piv, cy), punto(0.62), 2)
            pg.draw.line(s, (8, 14, 24), punto(0.25), punto(0.93), 3)
            pg.draw.line(s, (77, 92, 115), punto(0.26), punto(0.92))
    s.set_clip(clip)


def vetro(s, area, p):
    x, y, r, b = area
    if not (0 <= x < r <= 320 and 0 <= y < b <= 200):
        return
    t, hz = p.last[:2]
    modo = p.meteo
    if modo in (3, 4):
        cabina_notte(s, area, p)
    elif modo == 1:
        s.fill((185, 201, 222), (x, y, r - x, b - y), pg.BLEND_RGB_MULT)
        pioggia(s, area, t, hz, p.velocita, True)
    elif modo == 2:
        nebbia = pg.Surface((r - x, b - y), pg.SRCALPHA)
        for j in range(b - y):
            alfa = round(172 - 133 * abs(j / (b - y) - 0.42) * 1.6)
            nebbia.fill((170, 184, 202, alfa), (0, j, r - x, 1))
        s.blit(nebbia, (x, y))


# Opzioni locali. Per gli assetti senza fanali modellati si simulano due proiettori ausiliari.
def intensita(d):
    segni = getattr(d, "scocca", (0, 0))
    return tuple(0.0 if x >= 38 else 0.43 if x >= 19 else 1.0 for x in segni[:2])


def lampo(t, hz):
    # Un singolo bagliore con dissolvenza, senza sequenze stroboscopiche.
    fase = (t / hz - 2.8) % 12
    return max(0.0, 1 - fase / 0.85) ** 2


@lru_cache(10)
def tavola_notte(pal, temporale):
    rgb = np.array(pal, dtype="f")
    p = np.zeros((256, 3), "f")
    p[:192] = rgb[:192] * [0.63, 0.69, 0.79] + [2, 3, 12]
    p[112:120] = np.linspace([53, 7, 24], [255, 61, 57], 8)
    p[40:48] = np.linspace([61, 30, 4], [255, 209, 94], 8)
    p[192:224] = np.linspace(
        [5, 9, 28], [108, 138, 183] if temporale else [102, 84, 157], 32
    )
    p[224:232] = np.linspace([8, 12, 30], [74, 87, 118], 8)
    p[232:240] = np.linspace([93, 102, 126], [244, 217, 158], 8)
    p[240:248] = np.linspace([84, 121, 172], [221, 245, 255], 8)
    p[248:256] = np.linspace([150, 112, 65], [255, 253, 207], 8)
    cielo = np.zeros(64, "f")
    cielo[: len(rgb) - 192] = np.mean(rgb[192:], axis=1) * 0.075
    return [tuple(map(int, c)) for c in p], cielo


def notte(pal, modo, t, hz, d, fari, lampi, crepuscolo=0.0, acqua=1.0):
    colori, cielo = tavola_notte(tuple(map(tuple, pal)), modo == 4)
    flash = lampo(t, hz) if modo == 4 and lampi else 0
    freno = bool(getattr(d, "prima", None) and d.prima[188])
    coda = [
        (1.35 if freno else 0.84) if x < 38 else 0
        for x in getattr(d, "scocca", (0, 0, 0, 0))[2:4]
    ]
    if crepuscolo:
        colori = tramonto(tuple(colori), round(crepuscolo * 64))
    return colori, np.array(
        [modo, *intensita(d), 1250 if fari else 710, flash, *coda, *cielo, acqua],
        dtype="f",
    )


def fulmine(s, area, t, hz):
    f = lampo(t, hz)
    if f < 0.36:
        return
    x, y, r, b = area
    sx = x + int((r - x) * (0.3 if int(t / hz / 12) % 2 else 0.69))
    h = min(54, (b - y) // 3)
    punti = [
        (sx + int(a * h / 45), y + int(v * h / 45))
        for a, v in (
            (0, 0),
            (-7, 8),
            (-4, 9),
            (-9, 18),
            (-4, 16),
            (-11, 27),
            (-10, 30),
            (-17, 41),
        )
    ]

    def tratto(p, q, c):
        if s.get_bitsize() != 8:
            pg.draw.line(s, c, p, q)
            return
        for j in range(20):
            xx, yy = (round(a + (b - a) * j / 19) for a, b in zip(p, q))
            if (
                0 <= xx < s.get_width()
                and 0 <= yy < s.get_height()
                and 192 <= s.get_at_mapped((xx, yy)) < 224
            ):
                s.set_at((xx, yy), c)

    for p, q in zip(punti, punti[1:]):
        tratto(p, q, (218, 240, 255))
    tratto(punti[3], (sx - 21, y + int(0.5 * h)), (164, 198, 231))


def cabina_notte(s, area, p):
    x, y, r, b = area
    t, hz = p.last[:2]
    flash = (
        lampo(t, hz) * getattr(p, "rovescio", 1)
        if p.meteo == 4 and getattr(p, "lampi", True)
        else 0.0
    )
    lunga = getattr(p, "abbaglianti", False)
    sx, dx = intensita(p.danni if getattr(p, "abilita", False) else None)
    a = pg.surfarray.pixels3d(s)
    # Illumina le tacche e le lancette lasciando in ombra la plancia.
    plancia = a[:, b:, :]
    luce = plancia.max(2) > 158
    plancia[:] = plancia * [0.35, 0.42, 0.55]
    plancia[luce] = np.minimum(255, plancia[luce] * [1.8, 2.1, 1.9] + [80, 77, 32])
    strada = a[x:r, y:b, :]
    yy = np.linspace(0, 1, b - y, dtype="f")[None, :]
    xx = np.linspace(-1, 1, r - x, dtype="f")[:, None]
    zona = np.clip((yy - (0.32 if lunga else 0.43)) * 6, 0, 1)
    cono = (
        np.maximum(
            sx * np.clip(1 - ((xx + 0.18) / (0.22 + 0.39 * yy)) ** 2, 0, 1),
            dx * np.clip(1 - ((xx - 0.18) / (0.22 + 0.39 * yy)) ** 2, 0, 1),
        )
        * zona
    )
    strada[:] = np.minimum(
        255,
        strada * ([0.22, 0.27, 0.42] + cono[:, :, None] * [0.79, 0.72, 0.48])
        + [1, 3, 11]
        + flash * 49
        + getattr(p, "sera", 0) * np.array([67, 30, 8])
        + cono[:, :, None] * [38, 32, 14],
    )
    del plancia, strada, a
    if p.meteo == 4:
        if flash and getattr(p, "rovescio", 1) > 0.55:
            fulmine(s, area, t, hz)
        pioggia(s, area, t, hz, p.velocita, True, getattr(p, "rovescio", 1))


def evoluzione(secondi):
    """Tramonto una sola volta, poi rovesci intervallati da schiarite."""

    def curva(x):
        x = min(1.0, max(0.0, x))
        return x * x * (3 - 2 * x)

    sera = 1 - curva(secondi / 40)
    fase = secondi % 144
    pioggia = curva((fase - 42) / 15) * (1 - curva((fase - 87) / 15))
    suolo = curva((fase - 45) / 20) * (1 - curva((fase - 96) / 32))
    return (4 if pioggia > 0 or suolo > 0 else 3, sera, pioggia, suolo)


@lru_cache(65)
def tramonto(pal, indice):
    t = indice / 64
    a = np.asarray(pal, dtype="f")
    a[:192] = a[:192] * (1 + 0.32 * t) + np.array([28, 9, 2]) * t
    grad = np.linspace([64, 40, 111], [254, 158, 73], 18)
    a[192:224] = (
        a[192:224] * (1 - t) + np.vstack([grad, np.tile(grad[-1], (14, 1))]) * t
    )
    a[224:240] += np.array([51, 23, 8]) * t
    return [tuple(map(int, c)) for c in np.clip(a, 0, 255)]
