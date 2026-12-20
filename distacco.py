"""Porzioni car0 degli sbalzi. Indici di faccia, mai di vertice."""

from math import sin, cos, exp, sqrt
import numpy as np
from contatti import posizione

PANNELLI = {
    "ANSX": ((5, 6, 7, 10), (129, 130)),
    "AUDI": ((5, 6), (202, 205, 208)),
    "COUN": ((22, 23, 24, 27), (139, 140)),
    "FGTO": ((4, 5, 10), (83, 94)),
    "JAGU": ((4, 48), (153, 154)),
    "LANC": ((25, 26, 29, 46), (74, 75, 76)),
    "LM02": ((4, 5, 15), (158, 161)),
    "P962": ((6, 21), (184, 185, 186)),
    "PC04": ((58, 73), (65, 69, 71)),
    "PMIN": ((4, 5, 6, 7, 8), (37, 38, 39, 40)),
    "VETT": ((5, 40, 41, 42), (161, 162, 163)),
}


# Fiancata sinistra e destra, lamierati superiori del muso.
# Sulla monoposto sono carenature laterali e musetto.
LAMIERA = {
    "ANSX": ((65, 67), (66, 68, 82), (22, 23, 26, 27, 28, 29, 30, 31, 32, 33, 73, 74)),
    "AUDI": (
        (89, 91, 95, 101, 103, 140, 142),
        (90, 92, 96, 102, 104, 141),
        (60, 61, 62, 63, 64),
    ),
    "COUN": (
        (38, 39, 40, 42, 44, 49, 50, 51, 52, 82),
        (46, 65, 72, 75, 76, 77, 79, 80, 81),
        (4, 8, 10, 11, 15, 17, 18, 30, 33),
    ),
    "FGTO": ((20, 21, 23, 26, 28), (35, 36, 37, 40, 42), (15, 17)),
    "JAGU": (
        (70, 72, 74),
        (71, 73, 75),
        (24, 25, 26, 27, 28, 29, 30, 31, 32, 37, 38, 44, 45, 60, 61),
    ),
    "LANC": ((5, 7, 9, 61), (4, 6, 8, 60), (18, 19, 20, 21, 22)),
    "LM02": ((79, 81, 83, 92), (80, 82, 84, 93), (26, 36, 37, 42, 44, 45, 47, 49)),
    "P962": (
        (54, 78, 80, 82),
        (55, 79, 81, 83),
        (30, 31, 32, 33, 36, 37, 45, 46, 52, 53, 69, 70),
    ),
    "PC04": ((4, 6, 8, 33), (5, 7, 9, 34), (37, 40, 43, 44, 45, 46, 47, 83)),
    "PMIN": ((22,), (19,), (9,)),
    "VETT": (
        (64, 72, 74, 88, 96, 98, 146),
        (65, 73, 75, 89, 97, 99, 147),
        (11, 12, 13, 14, 15, 16, 17, 55, 56, 57),
    ),
}


def parti(car):
    return PANNELLI[car] + LAMIERA[car]


def registra(d, car):
    if car not in PANNELLI or not d.sorgenti:
        return
    t, i, q, tipo, b, punto = d.sorgenti[-1]
    if t != d.tick or tipo not in ("urto", "parete") or q < 16:
        return
    x, z = punto if punto is not None else ((1 if i in (1, 2) else -1) * 0.45, 1)
    k = 2 + int(x > 0) if abs(x) >= 0.6 and abs(z) < 0.42 else 4 if z > 0.53 else None
    if k is not None and k not in d.persi and (car != "PMIN" or k == 4):
        a, vel, usura = d.cerniere.get(k, (0.0, 0.0, 0.0))
        d.cerniere[k] = (a, vel + min(5.0, q * 0.14), min(0.96, usura + q / 100))
    if q < 32:
        return
    if abs(z) < 0.42:
        if abs(x) < 0.6 or max(d.scocca[j] for j in ((1, 2) if x > 0 else (0, 3))) < 32:
            return
        coda = 2 + int(x > 0)
    else:
        coda = int(z < 0)
        if max(d.scocca[2 * coda : 2 * coda + 2]) < 36:
            return
    if coda in d.persi and (coda != 0 or 4 in d.persi):
        return
    from officina import piega, MODELLI

    # Congela la forma al contatto, prima che le sospensioni si distendano.
    v = piega(car, d, b)[0] * max(abs(a[2]) for a in MODELLI[car][0]) / 20
    if coda == 0 and q >= 45 and max(d.scocca[:2]) >= 52:
        d.persi.setdefault(4, (t, b, x, q, v, d.cerniere.pop(4, (0,))[0]))
    if coda in d.persi:
        return
    d.persi[coda] = (t, b, x, q, v, d.cerniere.pop(coda, (0,))[0])
    if not coda:
        d.radiatore = min(100, d.radiatore + min(18, q * 0.25))


def scopri(f, car, persi):
    if not persi:
        return f
    f = f.copy()
    for coda in persi:
        f[list(parti(car)[coda]), 0] = 0
    return f


def rottami(car, d, f):
    for coda, (t, b, x, q, v, *angolo) in d.persi.items():
        age = (d.tick - t) / d.hz
        if not 0 <= age < 4:
            continue
        p, A = posizione(b)
        facce = f[list(parti(car)[coda])].copy()
        ids = np.unique(np.concatenate([r[4 : 4 + r[0]] for r in facce]))
        for r in facce:
            r[4 : 4 + r[0]] = np.searchsorted(ids, r[4 : 4 + r[0]])
        pezzo = v[ids]
        if angolo and angolo[0]:
            pezzo = ruota_pannello(pezzo, coda, angolo[0])
        centro = pezzo.mean(0)
        verso = (-1 if coda == 1 else 1) if coda < 2 else (-0.65 if coda == 4 else 0.18)
        lato = x if abs(x) > 0.15 else 0.38 * verso
        # Moto balistico nel piano di appoggio locale con due rimbalzi.
        u = (85 if coda == 4 else 34) + min(90, q) * 0.53
        h = centro[1]
        dt = age
        for _ in range(3):
            volo = (u + sqrt(u * u + 620 * max(0, h))) / 310
            if dt < volo:
                h += dt * (u - 155 * dt)
                break
            dt -= volo
            u = 0.36 * (310 * volo - u)
            h = 0
        fase = 1 - exp(-2.2 * age)
        a = verso * fase * 7.85
        r = lato * fase * (7.5 if coda in (2, 3) else 4.8)
        rot = np.array(
            [
                [cos(r), 0, sin(r)],
                [sin(a) * sin(r), cos(a), -sin(a) * cos(r)],
                [-cos(a) * sin(r), sin(a), cos(a) * cos(r)],
            ]
        )
        local = (pezzo - centro) @ rot
        h = max(h, 0.35 - local[:, 1].min())
        offset = np.array(
            [
                centro[0] + lato * 85 * fase,
                h - 7,
                centro[2] + verso * (25 + 0.2 * q) * fase,
            ]
        )
        yield np.ascontiguousarray(local @ A, dtype="f"), facce, p + offset @ A


def ruota_pannello(pezzo, k, angolo):
    """Cerniera verticale delle porte o asse trasversale alla base del parabrezza."""
    asse = 1 if k == 4 else 0
    fulcro = pezzo[pezzo[:, 2].argmin() if k == 4 else pezzo[:, 2].argmax()]
    x = pezzo[:, asse] - fulcro[asse]
    z = pezzo[:, 2] - fulcro[2]
    a = angolo if k == 3 else -angolo
    out = pezzo.copy()
    out[:, asse] = fulcro[asse] + x * cos(a) - z * sin(a)
    out[:, 2] = fulcro[2] + x * sin(a) + z * cos(a)
    return out


def articola(v, f, car, d):
    # Duplica soltanto i vertici interessati. I primi 256 mantengono gli indici
    # degli attacchi, il secondo banco usa il bit 16 dopo il byte dei danni.
    if not d or not d.cerniere:
        return v, f
    f = f.copy()
    for k, (a, _, _) in d.cerniere.items():
        if k in d.persi:
            continue
        righe = parti(car)[k]
        ids = np.unique(np.concatenate([f[j, 4 : 4 + f[j, 0]] & 255 for j in righe]))
        if not len(ids):
            continue
        for j in righe:
            campo = f[j, 4 : 4 + f[j, 0]]
            ind = len(v) + np.searchsorted(ids, campo & 255)
            campo[:] = (campo & 0xFF00) | (ind & 255) | ((ind >> 8) << 16)
        v = np.vstack((v, ruota_pannello(v[ids], k, a)))
    return v, f


def oscillazione(d, car, dt):
    if not 0 < dt <= 0.3 or not d.cerniere:
        return
    for k, (a, vel, usura) in list(d.cerniere.items()):
        if k in d.persi:
            del d.cerniere[k]
            continue
        if d.sosta:
            continue
        aria = min(1.5, (d.vel / 105) ** 2)
        urto = max(d.moto.impulsi)
        vel += min(3, urto * 0.045)
        obiettivo = 0.09 + aria * (0.53 if k == 4 else 0.19) + 0.13 * usura
        n = max(1, round(dt * 100))
        for _ in range(n):
            vel += (
                (
                    (obiettivo - a) * 61
                    - vel * 3
                    + aria * 12 * sin(d.tick / d.hz * 17 + k)
                )
                * dt
                / n
            )
            a += vel * dt / n
            if a < 0 or a > 1.18:
                a = max(0, min(1.18, a))
                vel *= -0.33
        usura += dt * aria * (0.085 + 0.26 * a) + max(0, urto - 23) * 0.004
        d.cerniere[k] = (a, vel, usura)
        if usura >= 1:
            from officina import piega, MODELLI

            v = piega(car, d, d.prima)[0] * max(abs(p[2]) for p in MODELLI[car][0]) / 20
            d.persi[k] = (
                d.tick,
                d.prima,
                -0.9 if k == 2 else 0.9 if k == 3 else 0.22,
                46,
                v,
                a,
            )
            del d.cerniere[k]
