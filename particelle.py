"""Emissioni ripetibili nello spazio pista, con origine fissata al passo d'urto."""

from math import sin, cos
import random
from struct import unpack_from
from piloti import TINTA
import numpy as np
from contatti import INGOMBRI, posizione


def nube(d, car, centro, stato, rivale=False):
    if (
        not any(d.sfrega)
        and not d.sorgenti
        and not d.battistrada.fumo
        and not d.battistrada.spruzzi
        and not d.battistrada.acqua
        and not d.circuiti.tracce
        and not d.coperture.detriti
        and min(d.coperture.pressione) > 0
        and not (d.stato == 1 and d.motore >= 50 and d.radiatore >= 35)
        and d.radiatore < 55
    ):
        return
    g = INGOMBRI[car]
    vert = []
    facce = []

    def emetti(a, b, col, tipo, intensita=0):
        if len(vert) > 254:
            return
        i = len(vert)
        vert.extend([a - centro, b - centro])
        facce.append([2, tipo, col, intensita, i, i + 1] + [0] * 10)

    def fumo(q, r, col, alpha):
        emetti(q, q + [r, 0, 0], col, 14, alpha)

    if any(d.sfrega):
        R, U, F = posizione(stato)[1]
        for i, q in enumerate(d.sfrega):
            if not q:
                continue
            lato = 1 if i in (1, 2) else -1
            base = np.array(unpack_from("<3h", stato, 116 + i * 6), "f") - lato * R * 9
            for j in range(3 + round(q * 7)):
                fase = d.tick * 20 / d.hz + j * 2.39 + i * 5
                age = fase % 7 / 20
                phi = j * 2.39 + int(fase / 7)
                v = -F * (80 + 1.15 * d.vel + 38 * sin(phi)) + R * (
                    22 * cos(phi) + lato * 13
                )
                h = age * (24 + 14 * q + 10 * cos(phi) - 155 * age)
                a = base + v * age + U * (0.7 + abs(h) * (0.26 if h < 0 else 1))
                emetti(
                    a,
                    a + v * (0.026 - 0.045 * age),
                    (23, 47, 45, 38)[min(3, int(age * 11))],
                    13,
                    int(age < 0.18),
                )
            if q > 0.4:
                fumo(base - F * 10 + U * 2, 3.8, 11, 4)

    for tick, i, p in d.coperture.detriti:
        age = (d.tick - tick) / d.hz
        for j in range(12):
            phi = 2.39 * j + i
            h = age * (54 + 26 * sin(phi) - 150 * age)
            if h < 0:
                continue
            a = p + [65 * age * sin(phi), h + 3, 65 * age * cos(phi)]
            emetti(
                a,
                a + [3 * cos(phi + age * 29), 2, 3 * sin(phi + age * 29)],
                1 + j % 4,
                13,
            )
    for i, pressione in enumerate(d.coperture.pressione):
        if pressione or stato[201] or stato[194 + i] != 1 or d.vel < 18:
            continue
        pos = np.array(unpack_from("<3h", stato, 116 + 6 * i), "f")
        R, U, F = posizione(stato)[1]
        nudo = d.coperture.persa[i]
        # Scintille con direzione e rimbalzo coerenti col piano del mezzo.
        intensita = min(1.0, d.vel / 105)
        lato = 1 if i in (1, 2) else -1
        pos = pos + R * lato * 4.2
        for j in range((9 if nudo else 4) + round(6 * intensita)):
            fase = d.tick * 20 / d.hz + j * 2.39
            eta = (fase % 6) / 20
            phi = 2.39 * j + int(fase / 6)
            v = -F * (62 + intensita * (118 + 40 * cos(phi))) + R * lato * (
                76 + 46 * sin(phi)
            )
            h = eta * ((56 if nudo else 38) + 19 * cos(phi) - 185 * eta)
            q = pos + v * eta + U * (1 + abs(h) * (0.32 if h < 0 else 1))
            colore = (23, 47, 47, 39)[min(3, int(eta * 13))]
            emetti(q, q + v * 0.024 - U * 1.2, colore, 13, int(eta < 0.21))
            if nudo and j % 2 == 0:
                emetti(q, q + U * 0.9, 23, 13, 1)
        if nudo:
            for j in range(4):
                age = (d.tick / d.hz * 2.6 + j / 4) % 1
                fumo(
                    pos - F * age * 48 + U * (3 + age * 12),
                    2 + 7 * age,
                    11,
                    round((1 - age) * 8),
                )
    if d.stato == 1 and d.motore >= 50 and d.radiatore >= 35:
        # Fiamme solo a incidente concluso, dal vano motore.
        R, U, F = posizione(stato)[1]
        z = 0.45 if car in ("AUDI", "FGTO", "LANC", "LM02", "VETT") else -0.45
        base = centro + F * g[2] * z + U * 8
        for j in range(17):
            age = (d.tick / d.hz * 0.64 + j / 17) % 1
            q = (
                base
                + U * (11 + age * 61)
                + R * (cos(j * 2.39) * 7 + age * 16)
                - F * age * 19
            )
            fumo(q, 6 + age * 16, 3 + j % 3, round(13 * (1 - age)))
        for j in range(14):
            age = (d.tick / d.hz * 2.3 + j / 14) % 1
            q = (
                base
                + R * (sin(j * 3.8) * 9 + age * 3)
                + U * age * (16 + 10 * cos(j))
                + F * 5 * cos(j * 2.4)
            )
            fumo(q, 2 + 5 * (1 - age), 46 if age < 0.4 else 37, round(15 * (1 - age)))
            emetti(q, q + U * 3, 47 if age < 0.35 else 39, 13)
    d.circuiti.disegna(d, emetti)
    for tick, i, pos, fwd, q in reversed(d.battistrada.acqua):
        age = (d.tick - tick) / d.hz
        side = np.array([fwd[2], 0, -fwd[0]]) * (1 if i in (1, 2) else -1)
        radius = 4 + age * (25 + 28 * q)
        # Archi interrotti, sul lato esterno della gomma.
        for j in range(10):
            if (j + i) % 4 == 0 or age > 0.85 and j % 2:
                continue
            a = (j - 5) * 0.32

            def arco(u):
                return pos + radius * (side * cos(u) + fwd * 1.25 * sin(u))

            emetti(
                arco(a),
                arco(a + 0.29),
                31 if age < 0.44 else 30 if age < 0.85 else 29,
                13,
                2,
            )
        if age >= 0.76:
            continue
        rng = random.Random(tick * 17 + i)
        for j in range(14):
            up = rng.uniform(45, 76) * (0.55 + 1.25 * q)
            h = age * (up - 173 * age)
            if h < 0:
                continue
            v = side * rng.uniform(28, 114) + fwd * rng.uniform(-85, 58)
            p = pos + v * age + [0, h, 0]
            tail = p - (v + [0, up - 346 * age, 0]) * 0.035
            emetti(p, tail, 29 + j % 3, 13, int(j % 3 == 0))
            if j % 3 == 0:
                fumo(p, 2 + 9 * age, 30, round(10 * (1 - age / 0.76)))
    if d.radiatore >= 55 and d.circuiti.livelli[0] > 0:
        _, A = posizione(stato)
        for k in range(7):
            age = (d.tick / d.hz * 1.35 + k / 7) % 1
            q = (
                centro
                + A[2] * (g[2] * 0.74 - age * min(110, d.vel))
                + [sin(9 * age) * 5, 10 + age * 38, 0]
            )
            fumo(q, 3 + age * 9, 10 if d.radiatore < 85 else 5, round(10 * (1 - age)))
    for tick, i, forza, tipo, b, punto in reversed(d.sorgenti):
        age = (d.tick - tick) / d.hz
        if age < 0 or age >= 0.82:
            continue
        p, A = posizione(b)
        R, U, F = A
        rng = random.Random(tick * 19 + i)
        if tipo in ("polvere", "terra"):
            caduta = punto
            # Origine fissa nel mondo anche dopo il rimbalzo della scocca.
            fondo = b[194 + i]
            origine = np.array(unpack_from("<3h", b, 116 + 6 * i), dtype="f")
            lato = R * (1 if i in (1, 2) else -1)
            intensita = min(1.5, caduta / 28)
            # Una parte della nube segue la scia della ruota per pochi passi.
            if age < 0.24 and stato[194 + i] == fondo and stato[43] > 15:
                mozzo = np.array(unpack_from("<3h", stato, 116 + 6 * i), dtype="f")
                for j in range(3):
                    k = (j + 1) / 4
                    fumo(
                        mozzo
                        + (origine - mozzo) * k
                        + lato * (4 + 6 * k)
                        + U * (3 + 7 * k),
                        (4 + 9 * k) * intensita,
                        (0, 11, 174, 30, 164)[fondo],
                        round((1 - age / 0.24) * (12 if fondo == 2 else 7)),
                    )
            for j in range(5 if fondo in (1, 2) else 2):
                u = age / rng.uniform(0.35, 0.8)
                delta = (
                    lato * rng.uniform(8, 38)
                    - F * rng.uniform(5, 42)
                    + U * rng.uniform(8, 27)
                )
                if u < 1:
                    fumo(
                        origine + delta * u,
                        3 + u * (19 if fondo == 2 else 11) * intensita,
                        (0, 11, 174, 30, 164)[fondo],
                        round((1 - u) * intensita * (11 if fondo == 2 else 6)),
                    )
            for j in range(4 if fondo == 1 else 15):
                v = (
                    lato * rng.uniform(8, 83)
                    - F * rng.uniform(-30, 86)
                    + U * rng.uniform(36, 108)
                ) * intensita
                q = origine + v * age - [0, 155 * age**2, 0]
                if (q - origine) @ U < 0:
                    continue
                phi = j * 2.39 + age * 18
                u = (lato * cos(phi) + U * sin(phi)) * (1.3 if fondo in (1, 2) else 3.2)
                emetti(
                    q,
                    q + u,
                    (0, 8, 172, 29, 84)[fondo] + j % 3,
                    13,
                    int(fondo == 3 and j % 2 == 0),
                )
            continue
        urto = tipo in ("urto", "parete")
        x, y, z = [a / 64 for a in g[4 + i * 3 : 7 + i * 3]]
        if urto:
            a, c = punto if punto is not None else (np.sign(x), 1)
            x, z = g[0] * a, g[2] * c
        origine = p + x * R + z * F + U * (3 if urto else -5)
        lato = 1 if x > 0 else -1
        if tick == d.frattura and age < 0.6 and car != "PMIN":
            # Schegge corte a partire dal parabrezza, non dal paraurti.
            for j in range(13):
                fase = j * 2.39996
                h = age * (37 + 27 * cos(fase) - 155 * age)
                if h < -12:
                    continue
                q = (
                    p
                    + U * (12 + h)
                    + F * (g[2] * 0.32 + age * (52 + 23 * sin(fase)))
                    + R * (g[0] * 0.55 + 60 * age) * cos(fase)
                )
                phi = fase + age * 28
                emetti(
                    q,
                    q + 1.9 * (R * cos(phi) + U * sin(phi)),
                    (15, 29, 30)[j % 3],
                    13,
                    int(j % 3 == 0),
                )
        if any(e[0] == tick for e in d.persi.values()) and age < 0.35:
            # Breve ventaglio di scintille dagli attacchi che cedono.
            for j in range(10):
                a = j * 2.39996
                v = R * 85 * cos(a) + U * (58 + 32 * sin(a)) - F * 55 * z
                q = origine + v * age - U * 150 * age**2
                emetti(
                    q, q - (v - U * 300 * age) * 0.035, 47 if age < 0.12 else 39, 13, 1
                )
        if tipo == "urto" and punto is not None:
            tinta = (
                (4, 5, 6, 7, 8, 1, 14, 10)[TINTA[getattr(d, "pilota", 0)]]
                if rivale
                else (4, 5, 6, 7, 8, 1, 14, 10)[
                    getattr(d, "livrea", 2 if car == "PMIN" else 0) % 8
                ]
            )
            # Frammenti sottili di vernice e plastica dal lato coinvolto.
            for j in range(min(10, 2 + int(forza / 9))):
                if len(vert) > 253:
                    break
                scheggia = random.Random(tick * 97 + j * 11 + i + int(rivale) * 101)
                h = age * (scheggia.uniform(42, 91) - 139 * age)
                if h < 0:
                    continue
                q = (
                    origine
                    + U * h
                    + R * age * scheggia.uniform(-68, 68)
                    + F * age * scheggia.uniform(-62, 95)
                    - centro
                )
                angolo = j * 2.39 + age * scheggia.uniform(11, 25)
                u = (R * cos(angolo) + U * sin(angolo)) * scheggia.uniform(0.8, 2.7)
                v = (F * cos(2 * angolo) - U * sin(2 * angolo)) * scheggia.uniform(
                    0.7, 2.4
                )
                k = len(vert)
                vert.extend((q + u, q + v, q - u - v))
                facce.append(
                    [
                        3,
                        3,
                        (1, 0, 3, tinta)[j % 4],
                        3,
                        k,
                        k + 1,
                        k + 2,
                    ]
                    + [0] * 9
                )
        if tipo == "parete" and d.incidente == tick:
            # Il centro DOS può essere già oltre il piano del muro.
            origine -= 0.32 * (x * R + z * F)
            cod = d.oggetto
            rampe = (
                (11, 2, 10)
                if cod in (151, 152, 153, 159, 160, 161, 162)
                else (14, 1, 5)
                if cod in (115, 116)
                else (3, 1, 13)
                if cod in (155, 156, 157, 158, 175, 176, 177, 178)
                else (1, 13, 0)
            )
            for j in range(24):
                if len(vert) > 252:
                    break
                detrito = random.Random(tick * 97 + j * 31 + i)
                speed = detrito.uniform(65, 185)
                durata = speed / 205
                # Prima parabola, poi un rimbalzo con minore energia.
                t2 = max(0, age - durata)
                h = (
                    speed * age - 205 * age * age
                    if not t2
                    else 0.36 * speed * t2 - 205 * t2 * t2
                )
                if h < 0:
                    continue
                q = (
                    origine
                    + U * h
                    + R * detrito.uniform(-119, 119) * age
                    - F * detrito.uniform(0, 130) * age
                )
                a = j * 2.39 + age * detrito.uniform(9, 24)
                u = (R * cos(a) + U * sin(a)) * detrito.uniform(1, 4)
                w = (F * cos(2 * a) - R * sin(a) + U * cos(a)) * detrito.uniform(1, 5)
                k = len(vert)
                vert.extend([q + u - centro, q + w - centro, q - u - w - centro])
                facce.append([3, 3, rampe[j % 3], 3, k, k + 1, k + 2] + [0] * 9)
        for j in range(1 if tipo == "parete" else 6):
            durata = rng.uniform(0.36, 0.82)
            q = age / durata
            delta = (
                R * lato * rng.uniform(6, 23)
                + F * rng.uniform(-15, 15)
                + U * rng.uniform(5, 20)
            )
            if q < 1:
                fumo(
                    origine + delta * q,
                    3 + q * 12,
                    12 if urto else 172 if b[194 + i] == 4 else 11,
                    int(12 * (1 - q)),
                )
        if forza < 3:
            continue
        for j in range(min(25, 6 + int(forza * 0.52))):
            a = rng.uniform(-1.5, 1.5)
            v = (lato * R * cos(a) + F * sin(a)) * rng.uniform(
                22, 109
            ) + U * rng.uniform(40, 145)
            if tipo == "parete":
                # Direzione tangente alla fiancata, dal punto di contatto verso la coda.
                v = (
                    -F * rng.uniform(45, 180)
                    - R * lato * rng.uniform(5, 40)
                    + U * rng.uniform(25, 92)
                )
            durata = rng.uniform(0.18, 0.65)
            if age >= durata:
                continue

            def posizione_a(t):
                return origine + v * t + U * (2 - 147 * t * t)

            q = posizione_a(age)
            if (q - origine) @ U < 0:
                continue
            if j % 4 == 0:
                emetti(
                    q,
                    q + R * (cos(age * 30 + j) * 4) + U * (sin(age * 30 + j) * 4),
                    15 if j % 8 else 7,
                    13,
                )
            else:
                emetti(
                    q, posizione_a(max(0, age - 0.055)), 47 if age < 0.2 else 39, 13, 1
                )
    for tick, pos, forza, fondo, i in reversed(d.battistrada.fumo):
        a = (d.tick - tick) / (d.hz * 0.63)
        fase = 2.4 * tick + i * 4
        q = pos + [cos(fase) * a * 12, 2 + 18 * a, sin(fase) * a * 12]
        fumo(
            q,
            2 + (4 + 9 * forza) * a,
            (171 + i % 3 if i % 2 else 163 + i % 3)
            if fondo == 4
            else 174
            if fondo == 2
            else 10 + i % 3,
            round((1 - a) * (5 + 7 * forza)),
        )
    for tick, i, k, pos, fwd, q in reversed(d.battistrada.spruzzi):
        age = (d.tick - tick) / d.hz
        lato = 1 if i in (1, 2) else -1
        dx, _, dz = fwd
        right = np.array([dz, 0, -dx]) * lato
        fase = tick * 2.39 + i * 1.72
        if i >= 2:
            p = pos - fwd * age * 42 + right * age * 39 + [0, 4 + age * 38, 0]
            fumo(
                p,
                3 + age * (16 + q * 19),
                {2: 174, 3: 30, 4: 164}[k],
                round((1 - age / 0.55) * ({2: 9, 3: 4, 4: 5}[k] + q * 2)),
            )
        for j in range(2 if k == 3 else 3):
            ang = fase + j * 2.1
            h = 1 + age * ((54 + 36 * q + sin(ang) * 21) - 155 * age)
            if h <= 0:
                continue
            p = (
                pos
                + right * age * (38 + cos(ang) * 32)
                - fwd * age * q * (86 + 35 * sin(ang))
                + [0, h, 0]
            )
            col = {2: 173 + j, 3: 29 + j * 2, 4: 85 + j}[k]
            emetti(
                p,
                p + right * cos(ang + age * 25) * 2 + [0, 1.4 * sin(ang + age * 17), 0],
                col,
                13,
                int(k == 3 and j == 1),
            )
    if facce:
        return np.array(vert, "f"), np.array(facce, "i")
