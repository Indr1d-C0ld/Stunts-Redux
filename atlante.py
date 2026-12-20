"""Visore VGA dei modelli P3S e rendering della scocca in gara."""

from pathlib import Path
import json, ctypes as C
from math import sin, cos, pi, tau
from functools import lru_cache
import numpy as np
import pygame as pg
from scena import font

ROOT = Path(__file__).parent
FORME = json.loads((ROOT / "grafica/atlante.json").read_text())
engine = C.CDLL(str(ROOT / "motore/poligoni.so"))
draw = engine.draw
engine.environment.argtypes = [C.c_void_p] + [C.c_int] * 4
engine.environment.restype = None
draw.argtypes = [
    C.c_void_p,
    C.c_int,
    C.c_int,
    C.c_void_p,
    C.c_int,
    C.c_void_p,
    C.c_int,
] + [C.c_float] * 6
draw.restype = None
# Otto livelli di luce per materiale, condivisi da modello e interfaccia.
rampes = """050713 323449 101831 edf6ff 482212 ffd679 04233a bcfaff
390927 ff7650 400c20 ffd542 0b2548 56abff 122635 71ebd3
250e45 df86ff 341328 ff83a9 123424 a9db45 251512 e09558
411e29 f4ad82 25203a 9daac0 351426 fc3e50 171830 b8c5e0
141424 626077 081535 167bab 182145 6699cc 02394b 48ffe6
143027 6db052 291829 d47842 103052 7aefff 29223a ffe5aa
081121 20395a 0c1932 405476 200d29 ff6c32 1b2635 6994a6
482326 ffdb78 072d55 8deeff 242240 b9bbff 39353c ffffff""".split()
PAL = []
for a, b in zip(rampes[::2], rampes[1::2]):
    PAL.extend(
        [
            tuple(map(int, r))
            for r in np.linspace(
                list(bytes.fromhex(a)), list(bytes.fromhex(b)), 8
            ).round()
        ]
    )
VERNICI = [4, 5, 6, 7, 8, 1, 14]


@lru_cache(1024)
def mesh(key, paint):
    motivo, paint = divmod(paint, 8) if key.endswith(":0") else (0, paint)
    vs, faces = FORME[key]
    v = np.array(vs, dtype="f")
    f = np.zeros((len(faces), 16), dtype="i")
    for j, (t, flags, mats, ids) in enumerate(faces):
        m = mats[paint % len(mats)]
        r, k = 13, 0
        if (
            key[0] not in "12"
            and len(set(mats)) > 1
            and not set(mats).issubset({43, 44, 45, 46, 47, 121, 122})
        ):
            r, k = (
                (10 if paint == 7 else VERNICI[paint % 7]),
                (1 if key.startswith("PMIN") else 14),
            )
        elif m in (43, 44, 45, 46, 47, 121, 122):
            r, k = 3, 2
        elif m in (0, 38):
            r = 0
        elif m in (19, 22, 23, 24, 20):
            r, k = 16, 3
        elif m in (21, 14):
            r, k = 5, 7
        elif m in (35, 36, 32, 33, 31, 37):
            r, k = 13, 4
        elif m in (68, 69, 70, 98, 99, 10):
            r, k = (10 if m % 2 else 20), 6
        elif m in (108, 109, 6, 111, 112):
            r, k = 11, 5
        elif m in (118, 113):
            r, k = (23 if m == 113 else 11), 8
        elif m in (76, 77, 78, 79, 12, 4, 125):
            r, k = 14, 4
        elif m in (15, 58, 59, 7):
            r = 1
        elif m in (106, 107):
            r, k = 12, 4
        elif m in (1, 9, 64, 66, 67):
            r, k = 6, 1
        elif m in (8, 42, 114):
            r = 15
        elif m in (92, 93):
            r, k = 26, 7
        elif m in (48, 49, 50, 51):
            r, k = 4, 1
        elif m in (5, 53, 52, 56):
            r, k = 8, 1
        elif m in (2, 3):
            r, k = 7, 1
        if m in (25, 26, 28, 29):
            r, k = (11 if m < 28 else 22), 3
        if m in (27, 30):
            r, k = 1, 7
        if key == "2:wind" and m == 118:
            f[j, 0] = 0
            continue
        if key == "2:wind" and m == 113:
            r, k = 23, 5
        if key in ("1:fenc", "1:cfen", "1:zfen", "1:zcfe") and m in (22, 23):
            r, k = 13, 10
        if m in (22, 23, 24) and key in (
            "1:loop",
            "1:vcor",
            "1:pipe",
            "1:pip2",
            "2:elrd",
            "2:elsp",
        ):
            r, k = (5, 7) if m == 24 else (13, 10)
        if m in (100,):
            r, k = 17, 11
        if m in (101, 102, 103, 104, 105, 95):
            r, k = 20, 6
        if m in (96, 97):
            r, k = 1, 0
        if m in (127, 128):
            r, k = 11, 12
        if m == 94:
            r, k = 1, 13
        if (
            key.endswith(":0")
            and m in (45, 46)
            and v[ids, 2].mean() < -0.7 * abs(v[:, 2]).max()
        ):
            r, k = 0, 31
        if key == "PMIN:0" and 45 <= j <= 54:
            r = 1
        if key == "PMIN:0" and j == 36:
            r, k = 0, 32
        if motivo and k in (1, 14) and not (key == "PMIN:0" and 45 <= j <= 54):
            k |= motivo << 8
        f[j, :4] = len(ids), t, r, k
        f[j, 4 : 4 + len(ids)] = ids
    mid = (v.max(0) + v.min(0)) * 0.5
    size = max(
        1, np.linalg.norm((v - mid)[:, [0, 2]], axis=1).max(), np.ptp(v[:, 1]) * 0.5
    )
    return v, f, mid, float(size)


def superfici_usurate(faces, sev, vetro=0):
    # Il byte basso è l'indice P3S. Il byte successivo porta l'usura al rasterizzatore.
    if sev.max() <= 0.01 and vetro <= 0:
        return faces
    f = faces.copy()
    valori = np.rint(np.clip(sev[f[:, 4:]], 0, 1) * 255).astype("i")
    glass = f[:, 3] == 2
    valori[glass] = int(np.clip(vetro * 2.55, 0, 255))
    f[:, 4:] |= valori << 8
    return f


def render3d(
    key, wh, yaw, pitch, t, paint=0, damage=None, zoom=1, spin=None, moto=None
):
    w, h = wh
    raw, faces, mid, size = mesh(key, paint)
    v = raw.copy()
    name = key.split(":")[1]
    if name == "wind":
        a = t * 1.9
        x, y = (v[93:, :2] - [0, 360]).T
        v[93:, 0] = x * cos(a) - y * sin(a)
        v[93:, 1] = 360 + y * cos(a) + x * sin(a)
    elif name in ("tree", "cact", "palm", "zpal", "flag", "cld1", "cld2", "cld3"):
        f = (v[:, 1] - raw[:, 1].min()) / max(1, np.ptp(raw[:, 1]))
        v[:, 0] += f**3 * size * 0.05 * np.sin(t * 2.7 + v[:, 2] * 0.03)
    elif name in ("boat", "zboa"):
        pitch += 0.05 * sin(t * 2.1)
        yaw += 0.03 * cos(t * 1.5)

    if key == "2:flag":
        for j in (1, 2, 3, 4):
            i = FORME[key][1][j][-1][-1]
            v[i, 1] += sin(7 * t + j) * 9
    if key.endswith(":1"):
        # Nel livello intermedio del visore alcune auto hanno solo due ruote.
        from cinematica import sterzata

        faces = faces.copy()
        angoli = sterzata(key.split(":")[0], 138 * sin(t * 1.35))
        for row in faces[faces[:, 1] == 12]:
            ids = row[4:10]
            hub = (v[ids[0]] + v[ids[3]]) * 0.5
            if hub[2] > 0:
                a = angoli[int(hub[0] > 0)]
                x, y, z = (v[ids] - hub).T
                v[ids, 0] = hub[0] + x * cos(a) + z * sin(a)
                v[ids, 2] = hub[2] - x * sin(a) + z * cos(a)
        for row in np.flatnonzero(faces[:, 1] == 12):
            i, j = faces[row, 4], faces[row, 7]
            verso = np.sign(v[j, 0] - v[i, 0])
            faces[row, 10:15] = [1, round(verso * (t * 4.5 % tau) * 10000), 0, 0, verso]
    if damage is not None:
        v = damage[0] * abs(raw[:, 2]).max()
        if len(damage) > 3:
            from distacco import scopri

            faces = scopri(faces, key.split(":")[0], damage[3])
        sev = damage[1]
        faces = superfici_usurate(faces, sev, damage[2] if len(damage) > 2 else 0)
    if moto is None and key.endswith(":0"):
        from cinematica import Cinematica

        moto = Cinematica()
        moto.fasi = [(t * 4.5 if spin is None else spin) % tau] * 4
    if moto is not None:
        from cinematica import meccanica, passaruota

        if key.endswith(":0"):
            v = passaruota(key.split(":")[0], v)

        faces = meccanica(
            faces,
            key.split(":")[0],
            moto,
            moto.prima,
            damage[4] if damage is not None and len(damage) > 4 else None,
        )
    if damage is not None and len(damage) > 5:
        from distacco import articola

        v, faces = articola(v, faces, key.split(":")[0], damage[5])
    v = np.ascontiguousarray((v - mid) / size, dtype="f")
    # Le dimensioni della cornice restano costanti durante la rotazione.
    vertical = np.ptp(raw[:, 1]) / size * 0.5
    scale = (
        min(w * 0.475, h * 0.46 / (vertical * abs(cos(pitch)) + abs(sin(pitch)) + 0.02))
        * zoom
    )
    buf = np.zeros((h, w), dtype="u1")
    draw(
        buf.ctypes.data,
        w,
        h,
        v.ctypes.data,
        len(v),
        faces.ctypes.data,
        len(faces),
        yaw,
        pitch,
        scale,
        w * 0.5,
        h * 0.5,
        t * 4.5 if spin is None else spin,
    )
    s = pg.image.frombuffer(buf.tobytes(), wh, "P")
    s.set_palette(PAL)
    s.set_colorkey(0)
    return s


NOMI = dict(
    ANSX="Acura NSX",
    AUDI="Audi Quattro Sport",
    COUN="Lamborghini Countach",
    FGTO="Ferrari GTO",
    JAGU="Jaguar XJR-9",
    LANC="Lancia Delta Integrale",
    LM02="Lamborghini LM-002",
    P962="Porsche 962",
    PC04="Porsche Carrera 4",
    PMIN="Porsche/March INDY",
    VETT="Corvette ZR1",
)
OGGETTI = {}
for row in (ROOT / "grafica/nomi.tsv").read_text().splitlines():
    ids, italiano, inglese = row.split("|")
    for id_ in ids.split():
        OGGETTI[id_] = (italiano, inglese)

GRUPPI = [[c + ":" + str(i) for i in range(3) for c in NOMI]] + [
    [k for k in FORME if k.startswith(n + ":")] for n in ("1", "2")
]


class Atlante:
    def __init__(self, it):
        self.it = it
        self.g = 0
        self.i = 2
        self.yaw = 1.03
        self.pitch = 0.34
        self.t = 0.0
        self.auto = True
        self.paint = 0
        self.zoom = 1

    @property
    def key(self):
        return GRUPPI[self.g][self.i]

    def tasto(self, k):
        if k == pg.K_TAB:
            self.g = (self.g + 1) % 3
            self.i = 0
            self.paint = 0
        if k in (pg.K_LEFT, pg.K_RIGHT):
            self.i = (self.i + (1 if k == pg.K_RIGHT else -1)) % len(GRUPPI[self.g])
        if k == pg.K_SPACE:
            self.auto = not self.auto
        if k == pg.K_c:
            self.paint = (self.paint + 1) % (
                7 if self.g == 0 else len(FORME[self.key][1][0][2])
            )
        if k in (pg.K_UP, pg.K_DOWN):
            self.pitch = min(
                1.45, max(-0.65, self.pitch + (0.14 if k == pg.K_UP else -0.14))
            )
        if k in (pg.K_a, pg.K_d):
            self.auto = False
            self.yaw += 0.15 if k == pg.K_d else -0.15
        if k in (pg.K_KP_PLUS, pg.K_EQUALS, pg.K_PLUS, pg.K_KP_MINUS, pg.K_MINUS):
            self.zoom = max(
                0.6,
                min(
                    2.4, self.zoom + (-0.2 if k in (pg.K_MINUS, pg.K_KP_MINUS) else 0.2)
                ),
            )

    def frame(self, dt):
        self.t += dt
        if self.auto:
            self.yaw += dt * 0.42
        key = self.key
        code, part = key.split(":")
        s = pg.Surface((400, 240), depth=8)
        s.set_palette(PAL)
        s.fill(192)

        def txt(x, y, msg, c=15, n=9):
            a = font(n, True).render(msg, False, PAL[c])
            s.blit(a, (x, y))

        for j in range(8):
            pg.draw.rect(s, 192 + j, (0, 34 + j * 15, 400, 15))
        for j in range(-48, 49):
            pg.draw.line(s, 199, (200 + j * 4, 136), (200 + j * 26, 204))
        for y in (136, 139, 143, 148, 155, 164, 176, 191):
            pg.draw.line(s, 199, (0, y), (399, y))
        for y, c in ((33, 203), (204, 203), (221, 195)):
            pg.draw.line(s, c, (0, y), (399, y))
        for w, h, c in [
            (310, 59, 201),
            (308, 56, 194),
            (285, 49, 203),
            (282, 47, 192),
            (260, 41, 195),
        ]:
            pg.draw.ellipse(s, c, (200 - w // 2, 165 - h // 2, w, h))
        pg.draw.ellipse(s, 193, (93, 152, 214, 24))
        s.set_clip((0, 34, 400, 170))
        dimostrazione = None
        if key.endswith(":0"):
            from officina import piega
            from struct import pack_into

            stato = bytearray(208)
            pack_into("<h", stato, 32, round(138 * sin(self.t * 1.35)))
            dimostrazione = piega(key.split(":")[0], None, stato)
        s.blit(
            render3d(
                key,
                (300, 156),
                self.yaw,
                self.pitch,
                self.t,
                self.paint,
                zoom=self.zoom,
                damage=dimostrazione,
            ),
            (50, 40),
        )
        s.set_clip(None)
        tabs = (
            ("AUTO", "PISTA", "AMBIENTE") if self.it else ("CARS", "TRACK", "SCENERY")
        )
        txt(8, 3, "STUNTS   /   " + ("MODELLI 3D" if self.it else "3D MODELS"), 159, 10)
        txt(
            8,
            15,
            (NOMI[code] + "  /  CAR" + part)
            if self.g == 0
            else (OGGETTI[part][int(not self.it)] + "  /  " + part.upper()),
            15,
            12,
        )
        for i, tab in enumerate(tabs):
            x = 251 + 47 * i
            if self.g == i:
                pg.draw.rect(s, 159, (x, 6, 45, 15))
            txt(x + 3, 8, tab, 192 if i == self.g else 13, 8)
        txt(8, 40, f"{self.i + 1:02} / {len(GRUPPI[self.g]):02}", 23)
        v, f = FORME[key]
        txt(8, 53, str(len(v)) + (" VERTICI" if self.it else " VERTICES"), 14, 8)
        txt(8, 64, str(len(f)) + (" PRIMITIVE" if self.it else " PRIMITIVES"), 14, 8)
        if self.g:
            txt(341, 40, "GAME" + code, 159)
        if not self.g:
            for j, c in enumerate(VERNICI):
                pg.draw.rect(s, c * 8 + 5, (323 + j * 10, 41, 8, 6))
                if self.paint == j:
                    pg.draw.line(s, 15, (323 + j * 10, 49), (330 + j * 10, 49))
        txt(
            8,
            207,
            "TAB  Gruppo    ← →  Modello    ↑ ↓  Inclina    A D  Ruota"
            if self.it
            else "TAB  Group    ← →  Model    ↑ ↓  Tilt    A D  Rotate",
            15,
        )
        txt(
            8,
            224,
            "SPAZIO  Rotazione    C  Colore    +/-  Zoom    F4  Esci"
            if self.it
            else "SPACE  Spin    C  Paint    +/-  Zoom    F4  Exit",
            159,
        )
        return s


if __name__ == "__main__":
    import sys

    pg.init()
    win = pg.display.set_mode((1200, 720), pg.RESIZABLE)
    a = Atlante("--en" not in sys.argv)
    timer = pg.time.Clock()
    while True:
        for e in pg.event.get():
            if (
                e.type == pg.QUIT
                or e.type == pg.KEYDOWN
                and e.key in (pg.K_ESCAPE, pg.K_F4)
            ):
                sys.exit()
            if e.type == pg.KEYDOWN:
                a.tasto(e.key)
        win.blit(
            pg.transform.scale(a.frame(timer.tick(60) / 1000), win.get_size()), (0, 0)
        )
        pg.display.flip()
