#!/usr/bin/env python3
"""L'emblema del gioco: la Countach davanti a un giro della morte, al tramonto. Scrive engine/piattaforma/emblema (PNG e ICO). Serve Pillow."""
import math, pathlib
from PIL import Image
QUI = pathlib.Path(__file__).resolve().parents[2]; FUORI = QUI / 'engine/piattaforma/emblema'
N = 128
im = Image.new('RGBA', (N, N), (0, 0, 0, 0)); p = im.load()
BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
CIELO = [(38, 26, 74), (74, 34, 96), (128, 44, 104), (186, 62, 92), (232, 104, 70), (252, 158, 72), (255, 206, 112)]
def dentro(x, y, r=22):
    a, b = min(x, N - 1 - x), min(y, N - 1 - y)
    return a >= r or b >= r or math.hypot(r - a - .5, r - b - .5) <= r
def tono(x, y, scala, t):
    t = max(0, min(len(scala) - 1.001, t)); i = int(t); return scala[i + (t - i > (BAYER[y % 4][x % 4] + .5) / 16)]
def metti(x, y, c):
    if 0 <= x < N and 0 <= y < N and dentro(x, y): p[x, y] = (*c, 255)
ORIZZONTE = 86
for y in range(N):
    for x in range(N):
        if y < ORIZZONTE:
            c = tono(x, y, CIELO, y / ORIZZONTE * 6.4)
            if math.hypot(x - 64, y - 74) < 25 and not (y > 62 and y % 5 == 0): c = tono(x, y, [(255, 236, 160), (255, 190, 90), (244, 110, 84)], (y - 48) / 18)
        else:
            q = (y - ORIZZONTE) / (N - ORIZZONTE); c = tono(x, y, [(30, 58, 44), (40, 84, 52), (58, 116, 60)], q * 2)
            largo = 20 + q * 58
            if abs(x - 64) < largo: c = tono(x, y, [(52, 54, 66), (74, 76, 90)], .3 + q * .8)
            if abs(abs(x - 64) - largo) < 1.6 + q: c = (236, 236, 228)
        metti(x, y, c)
for x in range(N):                                        # le mesas
    h = 7 + 5 * (math.sin(x * .11) > .2) + 3 * (math.sin(x * .23 + 1) > .5)
    for y in range(ORIZZONTE - h, ORIZZONTE): metti(x, y, (84, 36, 70) if (x + y) % 7 else (104, 46, 78))
for i in range(4000):                                     # il giro della morte: un nastro che si torce appena
    a = i / 4000 * 2 * math.pi; dx = 6 * math.cos(a / 2)
    for w in range(-9, 10):
        r = 44 + w * .62; x = 64 + dx + math.sin(a) * r; y = 58 - math.cos(a) * r * .98 * -1
        if y > 101: continue
        luce = .5 + .5 * math.cos(a) * (-1 if w < 0 else 1)
        c = (240, 240, 232) if abs(w) == 8 else (24, 22, 34) if abs(w) == 9 else tono(int(x), int(y), [(58, 58, 76), (92, 92, 112), (134, 134, 152), (176, 174, 186)], luce * 3)
        if w == 0 and int(a * 9) % 2: c = (252, 214, 84)
        metti(int(x), int(y), c)
auto = Image.open(QUI / 'data/icone/auto/COUN_muso.bmp'); trasp = auto.load(); tav = auto.convert('RGB')
def pix(x, y): return None if trasp[x, y] == 0 else tav.getpixel((x, y))
w, h = auto.size; X, Y = 64 - w // 2, 114 - h
for x in range(-4, w + 4):
    for y in range(-2, 4): 
        if abs(x - w / 2) < w / 2 + 2 - abs(y): metti(X + x, Y + h + y - 1, (28, 28, 38))
for y in range(h):
    for x in range(w):
        c = pix(x, y)
        if c: metti(X + x, Y + y, c)
for y in range(N):                                        # il bordo
    for x in range(N):
        if dentro(x, y) and not all(0 <= x + i < N and 0 <= y + j < N and dentro(x + i, y + j) for i in (-2, 0, 2) for j in (-2, 0, 2)): p[x, y] = (20, 16, 32, 255)
FUORI.mkdir(parents=True, exist_ok=True); tutte = {}
for n in (16, 24, 32, 48, 64, 128, 256):
    tutte[n] = im.resize((n, n), Image.NEAREST if n >= N else Image.LANCZOS); tutte[n].save(FUORI / f'stunts-{n}.png', optimize=True)
tutte[256].save(FUORI / 'stunts.ico', sizes=[(n, n) for n in tutte], append_images=[tutte[n] for n in tutte if n != 256])
