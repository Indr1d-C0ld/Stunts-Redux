"""Geometrie car0 DOS deformate nel pannello tecnico, a risoluzione nativa."""

from guasti import cedimento, LUCI
from cinematica import sterzata
from atlante import render3d
from piloti import TINTA, NOMI as PILOTI, ACCENTI
import json
from struct import unpack_from
from pathlib import Path
from appoggi import TINTE
from math import sin, cos, tau
import numpy as np
import pygame as pg
from scena import font
from functools import lru_cache

MODELLI = json.loads((Path(__file__).parent / "grafica/telai.json").read_text())


def colore(d):
    return 0x61E5C4 if d < 25 else 0xFFC15D if d < 60 else 0xFF5448


@lru_cache(11)
def telaio(car):
    pts, faces = MODELLI[car]
    a = np.asarray(pts, dtype=float)
    a /= abs(a[:, 2]).max()
    return a, faces


@lru_cache(11)
def ruote(car):
    a, faces = telaio(car)
    # La quinta ruota del LM-002 è la scorta sul portellone.
    return tuple(np.asarray(ids) for tipo, _, _, ids in faces if tipo == 12)[:4]


def piega(car, d, stato=None, moto=None):
    """Pressione continua sui pannelli, mozzi rigidi e sospensioni indipendenti."""
    a, _ = telaio(car)
    x, y, z = a.T
    b = a.copy()
    scocca = np.zeros(4) if d is None else np.asarray(d.scocca) * 0.01
    ced = np.zeros(4) if d is None else np.asarray(d.sosp) * 0.01
    larghezza = abs(x).max()

    # Interpolazione morbida fra i quattro angoli. Il tetto segue la cellula.
    def curva(v):
        t = np.clip(v, 0, 1)
        return t * t * (3 - 2 * t)

    lato = curva(0.5 + 0.47 * x / larghezza)
    avanti = curva(0.5 + z * 0.91)

    def distribuisci(val):
        return avanti * ((1 - lato) * val[0] + lato * val[1]) + (1 - avanti) * (
            (1 - lato) * val[3] + lato * val[2]
        )

    pressione = distribuisci(scocca)
    estremita = curva((abs(z) - 0.31) / 0.64)
    fianco = curva((abs(x) / larghezza - 0.48) * 2.1)
    tetto = curva((y / y.max() - 0.53) * 2.12)
    deformazione = pressione * (1 - 0.83 * tetto)
    amm = deformazione * (0.17 + 0.83 * np.maximum(estremita, fianco * 0.83))
    # I longheroni accorciano il muso. Le pieghe sul cofano variano lungo la larghezza.
    onda = np.sin(18 * z + 8 * x) + 0.43 * np.sin(34 * x - 13 * z)
    b[:, 2] -= np.sign(z) * deformazione * estremita * (0.21 + 0.034 * onda)
    b[:, 0] -= (
        np.sign(x) * deformazione * fianco * (0.047 + 0.03 * estremita + 0.019 * onda)
    )
    b[:, 1] += deformazione * estremita * (0.06 + 0.055 * onda) - 0.054 * distribuisci(
        ced
    )
    if d is not None:
        # Piega trasversale sul cofano e bordo anteriore sollevato.
        cofano = curva((z - 0.32) / 0.34) * curva((y - 0.045) / 0.09) * (1 - tetto)
        danno = curva((pressione - 0.1) / 0.75)
        lembo = curva((z - 0.55) / 0.4)
        aria = min(1, d.vel / 110) * sin(24 * d.tick / d.hz) * 0.017
        b[:, 1] += (
            cofano
            * danno
            * (0.103 * lembo + 0.042 * np.sin(z * 19 + x * 5) + aria * lembo)
        )
        b[:, 1] -= 0.033 * distribuisci([1 - v / 100 for v in d.coperture.pressione])
        b[:, 1] -= 0.039 * distribuisci([cedimento(s) for s in d.sosp])
    piega_asse = np.array(d.telaio if d else (0, 0, 0, 0)) * 0.01
    if piega_asse.any():
        torsione = distribuisci(piega_asse)
        b[:, 0] -= 0.032 * np.sign(x) * torsione
        b[:, 1] += 0.046 * torsione * (1 - tetto)
        b[:, 2] -= 0.062 * np.sign(z) * torsione
    b[:, 1] = np.maximum(b[:, 1], 0.004)
    b[y == 0, 1] = np.maximum(0, b[y == 0, 1] - 0.004)
    stato = stato if stato is not None else getattr(d, "prima", None)
    sterzo, sosp = 0, (0, 0, 0, 0)
    if stato and len(stato) >= 92:
        sterzo = unpack_from("<h", stato, 32)[0]
        sosp = unpack_from("<4h", stato, 84)
    scala = 20 / np.max(np.abs(np.asarray(MODELLI[car][0])[:, 2]))
    angoli = sterzata(car, sterzo)
    moto = moto or getattr(d, "moto", None)
    if moto:
        # Il telaio si inclina attorno al centro, i mozzi restano vincolati al fondo.
        u, v, w = b.T.copy()
        p, r = moto.beccheggio, moto.rollio
        # Proiezione dei quattro moti su sollevamento, beccheggio e rollio rigidi.
        asx, adx, pdx, psx = moto.corsa
        p += 0.36 * (pdx + psx - asx - adx)
        r += 0.55 * (asx + psx - adx - pdx)
        abbassamento = sum(moto.corsa) / 4
        h = (v - 0.14) * cos(p) + w * sin(p)
        b[:, 2] = w * cos(p) - (v - 0.14) * sin(p)
        b[:, 0] = u * cos(r) - h * sin(r)
        b[:, 1] = 0.14 + h * cos(r) + u * sin(r) - abbassamento
    for j, ids in enumerate(ruote(car)):
        hub = (a[ids[0]] + a[ids[3]]) * 0.5
        u = a[ids] - hub
        s = 1 if hub[0] > 0 else -1
        camber = s * (ced[j] * 0.46 + 0.15 * piega_asse[j])
        yaw = (-angoli[j] if j < 2 else 0) + s * (ced[j] * 0.19 + 0.13 * piega_asse[j])
        # Camber e convergenza con rotazioni rigide, senza schiacciare il cerchione.
        U = u[:, 0] * cos(camber) - u[:, 1] * sin(camber)
        V = u[:, 1] * cos(camber) + u[:, 0] * sin(camber)
        b[ids, 0] = hub[0] + U * cos(yaw) - u[:, 2] * sin(yaw) - s * 0.019 * scocca[j]
        # La corsa fisica DOS arriva a 6 unità. Nei modelli car0 può
        # superare il raggio. Fine corsa progressivo specifico del mezzo.
        raggio = np.linalg.norm(a[ids[1]] - a[ids[0]])
        corsa = sosp[j] / 64 * scala
        limite = raggio * (
            0.62 if car == "LM02" else 0.45 if car in ("AUDI", "LANC") else 0.32
        )
        estensione = (
            limite * np.tanh(corsa / limite)
            if corsa > 0
            else max(corsa, -0.36 * raggio)
        )
        abbassa = (
            (0.33 if d and d.coperture.persa[j] else 0.29)
            * raggio
            * (1 - d.coperture.pressione[j] / 100)
            if d
            else 0
        )
        b[ids, 1] = hub[1] + V - estensione - abbassa
        b[ids, 2] = (
            hub[2]
            + U * sin(yaw)
            + u[:, 2] * cos(yaw)
            - np.sign(hub[2]) * (0.067 * scocca[j] + 0.051 * piega_asse[j])
        )
        if car == "PMIN":
            # Gli attacchi interni restano sul telaio, i tiranti seguono il portamozzo.
            nodo = (102, 106, 112, 109)[j]
            delta = a[nodo] - hub
            b[nodo] = (b[ids[0]] + b[ids[3]]) * 0.5 + [
                delta[0] * cos(yaw) - delta[2] * sin(yaw),
                delta[1],
                delta[0] * sin(yaw) + delta[2] * cos(yaw),
            ]
        amm[ids] = 0
    return b, amm


def modello(s, car, d, angle, rivale=False):
    v, amm = piega(car, d)
    faces = MODELLI[car][1]
    x, y, z = v.T
    u = x * cos(angle) + z * sin(angle)
    depth = z * cos(angle) - x * sin(angle)
    pro = np.stack((74 + u * 64, 62 - y * 57 + depth * 29), 1).round().astype(int)
    pg.draw.ellipse(s, 0x080E21, (12, 62, 124, 16))
    s.blit(
        render3d(
            car + ":0",
            (144, 78),
            angle,
            0.43,
            d.tick / d.hz,
            paint=TINTA[getattr(d, "pilota", 0)]
            if rivale
            else getattr(d, "livrea", 2 if car == "PMIN" else 0),
            damage=(v, amm, d.vetro, d.persi, d.scocca, d),
            spin=d.fase_ruote,
            moto=d.moto,
        ),
        (2, 16),
    )
    for tick, corner, energy, kind in d.colpi:
        age = (d.tick - tick) / d.hz
        if age < 0 or age > 0.65:
            continue
        if kind == "parete" and (energy < 0.2 or age > 0.3):
            continue
        pos = pro[8 + 6 * corner]
        for j in range(9):
            phi = j * 2.39 + corner
            px = int(pos[0] + age * cos(phi) * 55)
            py = int(pos[1] + age * (sin(phi) * 38 - 42) + 90 * age**2)
            if kind in ("polvere", "terra"):
                evento = d.atterraggi.get(corner)
                if evento and evento[0] == tick:
                    pg.draw.circle(s, TINTE[evento[1]][j % 3], (px, py), int(3 * age))
            else:
                pg.draw.line(
                    s,
                    0xFFCF6E if j % 2 else 0xFF783A,
                    (px, py),
                    (px + int(4 * cos(phi)), py + int(4 * sin(phi))),
                )
    for j in range(32):
        if max(d.scocca) < 35 and d.calore < 75:
            break
        phase = (d.tick / d.hz + j / 32) % 1
        x = 74 + int(sin(angle) * 44 + sin(phase * 7 + j) * phase * 12)
        y = 51 + int(cos(angle) * 21 - phase * 44)
        if j % 4 == 0 and max(d.scocca) > 70:
            pg.draw.line(s, 0xFFCA61, (x, y + 3), (x + 1, y))
        else:
            pg.draw.circle(
                s, (0x848191, 0xB0A9AC, 0x605875)[j % 3], (x, y), int(5 * (1 - phase))
            )


def quadro(car, d, it, rivale=False):
    s = pg.Surface((148, 200))
    s.fill(0x080E20)
    pg.draw.rect(s, 0x101B34, (3, 16, 142, 78))
    for x in range(4, 146, 12):
        pg.draw.line(s, 0x192C46, (x, 17), (x, 93))
    for y in range(19, 94, 12):
        pg.draw.line(s, 0x192C46, (3, y), (144, y))

    def scrivi(label, x, y, c=0xB3CEDE, size=8):
        s.blit(font(size, True).render(label, False, pg.Color((c << 8) | 255)), (x, y))

    if rivale:
        i = getattr(d, "pilota", 0)
        scrivi(
            PILOTI[i].split()[0].upper() if i else ("RIVALE" if it else "RIVAL"),
            5,
            3,
            ACCENTI[i] if i else 0xC996FF,
            10,
        )
    else:
        scrivi("DANNI" if it else "DAMAGE", 5, 3, 0x62E6DC, 10)
    scrivi(car, 106, 3, 0xFFFFFF, 10)
    s.set_clip((3, 16, 142, 78))
    modello(s, car, d, 1.05 + d.tick / d.hz * 0.48 + (3.14159 if rivale else 0), rivale)
    s.set_clip(None)
    for j in range(4):
        x = 5 if j in (0, 3) else 112
        y = 18 if j < 2 else 83
        valore = max(
            d.sosp[j],
            d.gomme[j],
            100 - d.coperture.pressione[j],
            d.coperture.cerchio[j],
        )
        evento = d.atterraggi.get(j)
        if evento and 0 <= d.tick - evento[0] < d.hz * 0.65:
            _, fondo, forza = evento
            for k in range(6):
                col = 0xFF693C if forza > 35 else TINTE[fondo][0]
                s.fill(
                    col if k * 8 < forza else 0x233349,
                    (x + 4 * k, 42 if j < 2 else 64, 3, 2),
                )
        y_termica = 44 if j < 2 else 54
        sx = j in (0, 3)
        xt = 4 if sx else 122
        s.fill(0x080E20, (xt - 1, y_termica, 23, 10))
        if d.coperture.pressione[j] < 100 or d.coperture.olio[j]:
            xp = 27 if sx else 98
            s.fill(0x080E20, (xp - 1, y_termica, 24, 10))
            olio = d.coperture.olio[j]
            scrivi(
                ("OLIO" if it else "OIL")
                if olio
                else "%d%%" % d.coperture.pressione[j],
                xp,
                y_termica,
                0xFFB947 if olio else 0xFF795C,
            )
        temp = d.battistrada.gradi[j]
        scrivi(
            f"{temp:.0f}°",
            xt,
            y_termica,
            0xFF7054 if d.battistrada.calo[j] else 0x75D9E7 if temp < 50 else 0xFFCB62,
        )
        corsa = d.moto.corsa[j]
        if abs(corsa) > 0.001:
            yy = 32 if j < 2 else 75
            pg.draw.rect(s, 0x263953, (x, yy, 27, 3))
            pg.draw.rect(s, 0x92A6B0, (x + 9, yy - 1, 1, 5))
            n = max(1, round(abs(corsa) * 180))
            pg.draw.rect(
                s,
                0xFFA744 if corsa > 0 else 0x5BE7FF,
                (x + 9 if corsa > 0 else x + 9 - n, yy, n, 3),
            )
        # Aderenza locale relativa all'asfalto, prima della richiesta in curva.
        y_grip = 38 if j < 2 else 68
        presa = d.battistrada.presa[j]
        for k in range(8):
            col = 0x6CE1C9 if presa > 0.75 else 0xFFBB55 if presa > 0.4 else 0xFF7774
            pg.draw.rect(
                s, col if k < round(8 * presa) else 0x233349, (x + 3 * k, y_grip, 2, 2)
            )
        forza = d.battistrada.slitta[j]
        if forza:
            for k in range(6):
                col = 0xFFB44A if k < 6 * forza else 0x233349
                pg.draw.rect(s, col, (x + 4 * k, y + 9 if j < 2 else y - 4, 3, 2))
        scrivi(
            (("AS", "AD", "PD", "PS") if it else ("FL", "FR", "RR", "RL"))[j]
            + " %02d" % valore,
            x,
            y,
            colore(valore),
        )
        if LUCI[car][j] and car != "PMIN" and d.scocca[j] >= 19:
            s.fill(0xFF613B if d.scocca[j] >= 38 else 0xFFD254, (x + 27, y + 2, 3, 4))
    if min(d.circuiti.livelli) < 100:
        s.fill(0x080E20, (35, 81, 76, 12))
        for i, liv in enumerate(d.circuiti.livelli):
            scrivi(
                (("H2O", "OLIO") if it else ("H2O", "OIL"))[i] + "%3d" % int(liv),
                36 + 34 * i,
                82,
                0xFF6D42 if liv < 40 else (0x63DDF4, 0xFFCC68)[i],
            )
    if d.moto.frena:
        scrivi("FRENO" if it else "BRAKE", 54, 3, 0xFF645A, 9)
    if d.prima:
        angoli = sterzata(car, unpack_from("<h", d.prima, 32)[0])
        for i, (x, a) in enumerate(zip((44, 102), angoli)):
            a += (1 if not i else -1) * (0.0019 * d.sosp[i] + 0.0013 * d.telaio[i])
            u, v = round(4 * sin(a)), round(4 * cos(a))
            pg.draw.line(s, 0x80F3DF, (x - u, 21 + v), (x + u, 21 - v), 2)
    labels = (
        [
            "Scocca",
            "Sospensioni",
            "Pneumatici",
            "Radiatore",
            "Motore",
            "Freni",
            "Temp. motore",
            "Temp. freni",
        ]
        if it
        else [
            "Body",
            "Suspension",
            "Tyres",
            "Radiator",
            "Engine",
            "Brakes",
            "Engine heat",
            "Brake heat",
        ]
    )
    for j, val in enumerate(
        [
            max(d.scocca),
            max(d.sosp),
            max(
                max(d.gomme), 100 - min(d.coperture.pressione), max(d.coperture.cerchio)
            ),
            d.radiatore,
            d.motore,
            d.freni,
            d.calore,
            d.disci,
        ]
    ):
        y = 97 + j * 11
        scrivi(labels[j], 5, y)
        for k in range(12):
            pg.draw.rect(
                s,
                colore(val) if k < val * 0.12 else 0x233349,
                (68 + 4 * k, y + 2, 3, 5),
            )
        scrivi("%3d" % val, 122, y, colore(val))
    msg = ("GUIDA" if it else "DRIVE") if d.guida else ("ANALISI" if it else "ANALYSIS")
    if rivale:
        msg = "IN CORSA" if it else "RACING"
    allarme = d.picco and not d.stato and d.tick - d.ultimo_picco <= 1.5 * d.hz
    if allarme:
        msg = ("FUORIGIRI " if it else "OVERREV ") + str(d.picco)
    if d.tick - d.battistrada.ultimo < d.hz * 0.32:
        msg = "SLITTAMENTO" if it else "SKIDDING"
    if d.colpi and d.tick - d.colpi[-1][0] < d.hz:
        kind = d.colpi[-1][-1]
        msg = (
            {
                "parete": "PARETE",
                "terra": "IMPATTO DURO",
                "urto": "URTO",
                "polvere": "CONTATTO",
            }
            if it
            else {
                "parete": "WALL",
                "terra": "HARD LANDING",
                "urto": "IMPACT",
                "polvere": "TOUCHDOWN",
            }
        )[kind]
        if kind == "parete":
            msg = (
                ("PARETE SX", "PARETE FRONTALE", "PARETE DX")
                if it
                else ("LEFT WALL", "WALL AHEAD", "RIGHT WALL")
            )[d.fianco + 1]
        if kind == "parete" and d.oggetto is not None:
            c = d.oggetto
            ogg = (
                ("BARRIERA", "BARRIER")
                if c in (115, 116)
                else ("PILONE", "PIER")
                if c in (34, 35)
                else ("PONTE", "BRIDGE")
                if 56 <= c <= 59
                else ("OSTACOLO", "OBSTACLE")
                if 151 <= c <= 154
                else ("BARCA", "BOAT")
                if 171 <= c <= 174
                else ("EDIFICIO", "BUILDING")
            )
            msg = (
                ogg[not it]
                + " "
                + (("SX", "FRONTE", "DX") if it else ("L", "FRONT", "R"))[d.fianco + 1]
            )
        if kind == "urto" and d.punto is not None:
            x, z = d.punto
            if abs(x) > abs(z):
                msg = (
                    ("URTO A DESTRA" if x > 0 else "URTO A SINISTRA")
                    if it
                    else ("RIGHT IMPACT" if x > 0 else "LEFT IMPACT")
                )
            elif abs(z) > 0.05:
                msg = (
                    ("URTO FRONTALE" if z > 0 else "URTO POSTERIORE")
                    if it
                    else ("FRONT IMPACT" if z > 0 else "REAR IMPACT")
                )
    if rivale and d.stato == 1:
        msg = "INCIDENTE" if it else "CRASHED"
    if max(d.telaio) > 8 and not allarme and not d.sosta:
        msg = ("TELAIO" if it else "FRAME") + f"  {max(d.telaio):.0f}%"
    if d.persi and not allarme:
        msg = (
            (
                "PANNELLO ANT. PERSO",
                "PANNELLO POST. PERSO",
                "FIANCATA SX PERSA",
                "FIANCATA DX PERSA",
                "COFANO PERSO" if car != "PMIN" else "MUSO PERSO",
            )
            if it
            else (
                "FRONT PANEL LOST",
                "REAR PANEL LOST",
                "LEFT SIDE LOST",
                "RIGHT SIDE LOST",
                "HOOD LOST" if car != "PMIN" else "NOSE LOST",
            )
        )[next(reversed(d.persi))]
    if max(d.sosp) >= 70 and not allarme:
        k = d.sosp.index(max(d.sosp))
        msg = ("SOSP. CEDUTA " if it else "SUSP. FAILURE ") + (
            ("AS", "AD", "PD", "PS") if it else ("FL", "FR", "RR", "RL")
        )[k]
    g = d.coperture
    if min(g.pressione) < 100 and not allarme:
        k = g.pressione.index(min(g.pressione))
        msg = (
            ("FORATURA " if it else "PUNCTURE ")
            if g.pressione[k]
            else ("GOMMA A TERRA " if it else "FLAT TYRE ")
        ) + (("AS", "AD", "PD", "PS") if it else ("FL", "FR", "RR", "RL"))[k]
    if max(g.olio):
        msg = "OLIO IN PISTA" if it else "OIL ON TRACK"
    if any(g.persa):
        k = g.persa.index(True)
        msg = ("SUL CERCHIO " if it else "ON RIM ") + (
            ("AS", "AD", "PD", "PS") if it else ("FL", "FR", "RR", "RL")
        )[k]
    if 0 <= d.tick - max(g.scoppio) < d.hz:
        msg = "SCOPPIO GOMMA" if it else "BLOWOUT"
    if d.stato == 2:
        msg = "IN ACQUA" if it else "IN WATER"
    elif d.sosta:
        msg = ("RIPARAZIONE" if it else "REPAIRING") + f" {d.secondi:.1f} s"
    elif d.avviso > d.tick:
        msg = "FERMATI PRIMA" if it else "STOP FIRST"
    scrivi(
        msg, 5, 187, 0xFF7755 if msg.startswith(("FUORIGIRI", "OVERREV")) else 0x79EAEE
    )
    scrivi("F7", 128, 187, 0x879DB3)
    return s


def assistenza(car, d, it):
    out = pg.Surface((320, 200))
    out.fill(0x0D152B)
    box = pg.Surface((148, 106))
    box.fill(0x0D152B)
    for x in range(-144, 290, 18):
        pg.draw.line(box, 0x19304B, (x, 106), (74 + (x - 74) // 4, 54))
    for y in (54, 57, 61, 66, 73, 82, 94):
        pg.draw.line(box, 0x19304B, (0, y), (147, y))
    modello(box, car, d, 1.05 + d.tick / d.hz * 0.48)
    out.blit(pg.transform.scale(box, (296, 212)), (12, -6))
    label = "ASSISTENZA" if it else "SERVICE"
    out.blit(
        font(10, True).render(car + "   /   " + label, False, (168, 218, 237)), (10, 6)
    )
    if d.sosta:
        label = "F5   INTERROMPI" if it else "F5   CANCEL"
        out.blit(font(10, True).render(label, False, (255, 195, 102)), (216, 6))
        for i, v in enumerate(d.stato_box()):
            if d.lavori & (1 << i):
                pg.draw.rect(out, 0x2D4159, (10 + i * 60, 171, 55, 5))
                pg.draw.rect(
                    out,
                    0x61E5C4,
                    (10 + i * 60, 171, round(55 * (1 - min(100, v) / 100)), 5),
                )
        label = "Tempo di gara attivo" if it else "Race clock running"
        out.blit(font(10, True).render(label, False, (237, 232, 218)), (10, 184))
    return out
