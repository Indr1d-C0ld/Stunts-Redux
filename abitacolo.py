"""Restauro dinamico della vista interna, senza scritture nella macchina DOS."""

from pathlib import Path
import numpy as np
import pygame as pg
from functools import lru_cache


@lru_cache(None)
def dati():
    with np.load(Path(__file__).parent / "grafica/strumentazione.npz") as z:
        return dict(z)


# Tre famiglie di strumentazione: fosforo freddo, ambra, verde.
COLORS = {
    "COUN": 0xFF9A41,
    "ANSX": 0xFF6855,
    "AUDI": 0x70EDB0,
    "FGTO": 0xFF5446,
    "JAGU": 0x5EE6CF,
    "LANC": 0xFBB840,
    "LM02": 0xF58A43,
    "P962": 0x75EECC,
    "PC04": 0xFF793F,
    "PMIN": 0x60DCFF,
    "VETT": 0xB8EF55,
}


def grad(a, b, n):
    return [
        int(x[0]) * 65536 + int(x[1]) * 256 + int(x[2])
        for x in np.linspace(
            [(a >> s) & 255 for s in (16, 8, 0)],
            [(b >> s) & 255 for s in (16, 8, 0)],
            n,
        ).round()
    ]


class Cabina:
    def __init__(self, id):
        a = dati()
        self.id = id
        self.pal = a["palette"]
        self.info = a[id + "_info"].tolist()
        y, ix, iy, vx, vy, nv, rx, ry, nr, limit, maximum = self.info
        self.sim = a[id + "_punti"]
        self.base = self.pal[a[id + "_base"]]
        self.accent = COLORS[id]
        self.parts = []
        # Confronto sui singoli pixel delle tavole originali. Le zone dinamiche
        # (cambio, spie, lancette) sono mantenute nella posizione scelta dal DOS.
        steel = grad(0xB4CDF7, 0x354975, 10) + grad(0x304266, 0x0D1021, 6)
        face = grad(0xE4FDFF, 0x234369, 7) + grad(0x183154, 0x070D1D, 9)
        for key in ("base", "roof", "dast", "gbox", "ins2", "whl1", "whl2", "whl3"):
            if id + "_" + key not in a:
                continue
            u, v = (0, y) if key == "base" else map(int, a[id + "_" + key + "_xy"])
            indices = a[id + "_" + key]
            h, w = indices.shape
            if u + w > 320 or v + h > 200:
                continue
            original = self.pal[indices]
            palette = self.pal.copy()
            palette[16:32] = steel
            palette[8] = steel[11]
            palette[7] = steel[7]
            palette[0] = 0x050710
            palette[48:64] = grad(0xFFCF83, self.accent, 7) + grad(
                self.accent, 0x381527, 9
            )
            # Finitura satinata della cornice e del volante.
            if key.startswith("whl") or key == "roof":
                palette[16:32] = grad(0xC8D7F0, 0x314068, 9) + grad(
                    0x243257, 0x090D1C, 7
                )
            yy, xx = np.indices((h, w))
            art = palette[indices]
            weave = (
                (((xx + yy) // 2 + (xx - yy) // 4) % 2 == 0)
                & (indices >= 24)
                & (indices < 31)
            )
            art[weave] = palette[indices[weave] + 1]
            if key in ("ins2", "base", "whl1", "whl2", "whl3"):
                for cx, cy, r in [(ix + rx, iy + ry, 23), (ix + vx, iy + vy, 22)]:
                    if cx == ix or cx < ix:
                        continue
                    rad = ((xx + u - cx) / r) ** 2 + ((yy + v - cy) / (r * 0.84)) ** 2
                    lens = (rad < 1) & (indices >= 16) & (indices <= 31)
                    vals = indices[lens].astype(int) - 16
                    # Riflesso azzurro nella parte alta del vetro.
                    vals = np.clip(
                        vals - (((yy[lens] + v - cy) < -7) & (vals > 5)), 0, 15
                    )
                    art[lens] = np.array(face, dtype=np.uint32)[vals]
                    art[(rad < 1.10) & (indices <= 16) & (indices >= 14)] = 0xC4FAFF
            self.parts.append((key, np.s_[v : v + h, u : u + w], original, art))
        self.led_x = max(1, min(ix + rx - 31, 255))
        self.led_y = y + 2

    def cambia(self, pix, rpm, marcia):
        y = self.info[0]
        if (
            np.count_nonzero(pix[y::3, ::4] == self.base[::3, ::4])
            < self.base.size * 0.027
        ):
            return False
        # Se è aperto il pannello replay o un dialogo, lascia il quadro DOS.
        if np.mean(pix[151:, :] == self.base[151 - y :]) < 0.25:
            return False
        raw = pix.copy()
        best = -1
        chosen = None
        for key, area, original, art in self.parts:
            match = raw[area] == original
            if key.startswith("whl"):
                score = np.count_nonzero(match)
                if score > best:
                    chosen = (area, match, art)
                    best = score
                continue
            if key == "gbox" and match.mean() < 0.5:
                continue
            np.copyto(pix[area], art, where=match)
        if chosen:
            area, match, art = chosen
            np.copyto(pix[area], art, where=match)
        # Conserva il tratto DOS. Evidenzia solo il bianco assente in ins2.
        for key, area, original, art in self.parts:
            if key == "ins2":
                needle = (raw[area] == 0xFFFFFF) & (original != 0xFFFFFF)
                pix[area][needle] = 0xFF633F
        # Piccolo contagiri a LED al bordo del cruscotto.
        x = self.led_x
        y = self.led_y
        bar = pix[y : y + 6, x : x + 63]
        bar[:] = 0x050817
        bar[0, :] = 0x4C5C7C
        bar[-1, :] = 0x182338
        for k in range(15):
            col = 0x5DECE0 if k < 9 else 0xFFC15B if k < 13 else 0xFF453C
            if rpm > self.info[-1]:
                col = 0xFF3226 if k % 2 else 0xFF794B
            on = rpm * 15 > k * self.info[-2]
            bar[2:5, 2 + 4 * k : 5 + 4 * k] = col if on else 0x22334B
            if on:
                bar[2, 2 + 4 * k : 5 + 4 * k] = 0xFFEFBF if k >= 9 else 0xB5FFFF
        return True


@lru_cache(maxsize=11)
def cabina(car):
    return Cabina(car)


def render(s, panel):
    if panel.last is None or s.get_size() != (320, 200):
        return s
    car = panel.modello
    if car not in COLORS:
        return s
    out = s.copy()
    view = pg.surfarray.pixels2d(out).T
    interna = cabina(car).cambia(view, panel.last[4], panel.last[5])
    if hasattr(panel, "vista"):
        from orizzonti import dipingi

        ambiente = dipingi(view, panel.vista, *panel.last[:2])
        if not (interna or ambiente):
            return s
    elif interna:
        sera(view, panel.angoli)
    else:
        return s
    if interna and panel.it:
        scritte(view, car)
    del view
    if interna and getattr(panel, "abilita", False) and panel.vista:
        panel.danni.effetti(out, panel.vista[5:9])
    if interna and getattr(panel, "meteo", 0) and panel.vista:
        from meteo import vetro

        l, r, t, b = panel.vista[5:9]
        vetro(out, (l, t, r, b), panel)
    return out


@lru_cache(maxsize=1)
def panorama():
    """Una fascia continua di cielo per le 1024 direzioni del mondo."""
    import random

    r = random.Random(286)
    w = 1536
    s = pg.Surface((w, 220), depth=32)
    bands = (
        grad(0x252044, 0x684789, 9)
        + grad(0x81498A, 0xE56B74, 12)
        + grad(0xEF7868, 0xFFC478, 11)
    )
    for y in range(220):
        pg.draw.line(s, bands[max(0, min(31, (y - 63) // 2))], (0, y), (w - 1, y))
    for _ in range(530):
        s.set_at(
            (r.randrange(w), r.randrange(20, 99)),
            r.choice([0xB579A6, 0xFFDFBF, 0x995884]),
        )
    for j in range(-18, 19):
        h = int((18 * 18 - j * j) ** 0.5)
        if j > 1 and j % 4 == 0:
            continue
        pg.draw.line(
            s, 0xFFF6C0 if j < 0 else 0xFFDF88, (231 - h, 105 + j), (231 + h, 105 + j)
        )
    for _ in range(110):
        x = r.randrange(w)
        y = r.randrange(85, 125)
        pg.draw.line(
            s, bands[min(31, (y - 64) // 2 + 3)], (x, y), (x + r.randrange(6, 43), y)
        )
    for depth in range(2):
        x = -38
        while x < w:
            h = r.randint(105, 120) + depth * 6
            width = r.randint(14, 48)
            k = 0xAC5677 if depth == 0 else 0x643E69
            lit = 0xEB8173 if depth == 0 else 0x965574
            pts = [
                (x - width, 144),
                (x - width, 136),
                (x - width // 2, h + 9),
                (x - 4, h + 4),
                (x, h),
                (x + 6, h + 5),
                (x + width, 134),
                (x + width, 144),
            ]
            for a in [0, -w, w]:
                if not -width < x + a < w + width:
                    continue
                pg.draw.polygon(s, k, [(u + a, v) for u, v in pts])
                pg.draw.polygon(
                    s,
                    lit,
                    [
                        (x + a, h),
                        (x + a + 5, h + 4),
                        (x + a + width, 134),
                        (x + a + 6, h + 10),
                        (x + a + 7, h + 13),
                    ],
                )
            x += width
    return pg.surfarray.array2d(s).T


@lru_cache(maxsize=1)
def coordinate():
    return np.indices((130, 320), dtype=np.int32)


def sera(pix, angoli):
    # Il disegno passa solo attraverso i due indici ciano di cielo.
    upper = pix[:130]
    sky = (upper == 0x5DFFFF) | (upper == 0x41FFFF)
    if not sky.any():
        return
    # Bordi sfumati della catena di colline.
    for a, b in [
        (0x00E7E7, 0x964F73),
        (0x00CFCF, 0x814665),
        (0x00B6B6, 0x633F5F),
        (0x20FFFF, 0xAC5677),
    ]:
        upper[upper == a] = b
    yaw, pitch, roll = angoli
    yy, xx = coordinate()
    # I due assi di inclinazione sono riportati nel sistema della telecamera.
    from math import sin, cos, tau

    a = roll * tau / 1024
    dx = xx - 160
    dy = yy - 65
    if not roll:
        u = (xx + round(yaw * 1.5)) % 1536
        v = (yy + 80 + round(pitch * 1.5)).clip(0, 219)
    else:
        u = (
            160
            + round(yaw * 1.5)
            + (dx * cos(a) + dy * sin(a)).round().astype(np.int32)
        ) % 1536
        v = (
            145
            + round(pitch * 1.5)
            + (dy * cos(a) - dx * sin(a)).round().astype(np.int32)
        ).clip(0, 219)
    upper[sky] = panorama()[v[sky], u[sky]]
    # Riflessi caldi sul terreno e sull'asfalto, senza toccare la segnaletica.
    for old, new in ((0x494949, 0x38334D), (0x246920, 0x30443D), (0x71C76D, 0x718859)):
        upper[upper == old] = new


# Caratteri 3x3 dei pannelli serigrafati, codificati per riga in ottale.
GLIFI = dict(
    zip(
        " ABCDEFGILMNOPQRSTUVZ",
        (
            "000",
            "275",
            "656",
            "743",
            "652",
            "747",
            "746",
            "457",
            "222",
            "447",
            "575",
            "655",
            "755",
            "565",
            "765",
            "276",
            "645",
            "252",
            "553",
            "552",
            "727",
        ),
    )
)
# Ogni etichetta sostituisce solo una piccola regione fissa del cruscotto.
SCRITTE = {
    "JAGU": [
        (17, 146, 29, "L. H2O"),
        (70, 146, 24, "L.BENZ"),
        (79, 162, 13, "BEN"),
        (80, 173, 13, "VIA"),
        (39, 175, 6, "SI"),
        (39, 183, 8, "NO"),
        (230, 152, 16, "ANT."),
    ],
    "VETT": [(100, 146, 31, "BENZINA"), (227, 170, 17, "IST."), (236, 180, 11, "AUT")],
    "PC04": [(11, 177, 11, "BEN")],
}
GLIFI.update(
    {
        "2": "327",
        ".": "002",
        "O": "757",
        "H": "575",
        "N": "675",
        "A": "275",
        "B": "656",
        "S": "436",
        "E": "747",
        "I": "222",
        "L": "447",
        "T": "722",
        "U": "557",
        "V": "552",
    }
)


def scritte(pix, car):
    for x, y, w, label in SCRITTE.get(car, []):
        if car == "JAGU":
            bg = 0x39073D
            fg = 0xFDE5FF
        else:
            bg = 0x0A1021
            fg = 0xFFC15B if car == "VETT" else 0xC4FAFF
        pix[y : y + 3, x : x + w] = bg
        pos = x
        for c in label:
            for j, row in enumerate(GLIFI[c]):
                for i in range(3):
                    if int(row) & (4 >> i) and pos + i < x + w:
                        pix[y + j, pos + i] = fg
            pos += 2 if c in "I. " else 4
