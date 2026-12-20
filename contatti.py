"""Geometria locale per i soli contatti già segnalati da MCGA."""

import json
from pathlib import Path
from math import sin, cos, tau
from struct import unpack_from
import numpy as np

INGOMBRI = json.loads((Path(__file__).parent / "grafica/ingombri.json").read_text())


def assi(angles):
    yaw, pitch, roll = (q * tau / 1024 for q in angles)
    roll = -roll
    right = np.array([cos(yaw), 0, sin(yaw)])
    forward = np.array([-sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)])
    up = np.cross(forward, right)
    return np.array(
        [
            right * cos(roll) + up * sin(roll),
            up * cos(roll) - right * sin(roll),
            forward,
        ],
        dtype="f",
    )


def posizione(b):
    return np.array(unpack_from("<iii", b), dtype="f") / 64, assi(
        unpack_from("<hhh", b, 24)
    )


def zona(auto, b, rivale, r, margine=0):
    """Proiezione della base del rivale sul piano locale, poi taglio sui 4 lati."""
    if auto not in INGOMBRI or rivale not in INGOMBRI or len(r) != 208:
        return None
    p, A = posizione(b)
    q, B = posizione(r)
    x, h, z, rad = INGOMBRI[auto][:4]
    u, k, v, rr = INGOMBRI[rivale][:4]
    if np.linalg.norm(q - p) > rad + rr + 2:
        return None
    punti = (q - p + np.array([[-u, -v], [u, -v], [u, v], [-u, v]]) @ B[[0, 2]]) @ A.T
    if punti[:, 1].min() > h or punti[:, 1].max() < -k:
        return None
    poly = list(punti[:, [0, 2]])
    for axis, sign, lim in [(0, 1, x), (0, -1, x), (1, 1, z), (1, -1, z)]:
        lim += margine
        out = []
        a = poly[-1]
        da = lim - sign * a[axis]
        for c in poly:
            dc = lim - sign * c[axis]
            if (dc >= 0) != (da >= 0):
                out.append(a + (c - a) * (da / (da - dc)))
            if dc >= 0:
                out.append(c)
            a, da = c, dc
        if not out:
            return None if margine else zona(auto, b, rivale, r, 2)
        poly = out
    # Baricentro dell'intersezione. Lati tangenti hanno area nulla.
    a = np.array(poly)
    c = np.roll(a, -1, axis=0)
    w = a[:, 0] * c[:, 1] - a[:, 1] * c[:, 0]
    centro = (
        ((a + c) * w[:, None]).sum(0) / (3 * w.sum())
        if abs(w.sum()) > 1e-4
        else a.mean(0)
    )
    return tuple(np.clip(centro / [x, z], -1, 1))


def distribuzione(x, z):
    # La ripartizione conserva la somma delle sollecitazioni del vecchio modello.
    return [
        (1 - x) * (1 + z) / 4,
        (1 + x) * (1 + z) / 4,
        (1 + x) * (1 - z) / 4,
        (1 - x) * (1 - z) / 4,
    ]


def parete(old, b, elemento=None):
    """Stima in coordinate locali. Il segnale 10h è verificato dal chiamante."""
    if elemento in (66, 67):
        # I due muri interni del tunnel sono a ±120 lungo la trasversale.
        p, A = posizione(old)
        k = 0 if elemento == 66 else 2
        offset = p[k] % 1024 - 512
        if abs(offset) > 12:
            verso = 1 if offset > 0 else -1
            return float(verso * A[0, k]), float(verso * A[2, k])
    dev = unpack_from("<h", b, 54)[0]
    if b[201] == 1 and 0 < abs(dev) <= 512:
        ang = dev * tau / 2048
        return float(cos(ang) * (1 if dev > 0 else -1)), float(abs(sin(ang)))
    # Differenza fra due spostamenti di un passo. Il veicolo può avere già
    # rimbalzato nel passo precedente durante una strisciata.
    p, A = posizione(old)
    q, _ = posizione(b)
    pre = np.array(unpack_from("<iii", old, 12)) / 64
    delta = p - pre
    attuale = q - np.array(unpack_from("<iii", b, 12)) / 64
    speed = np.linalg.norm(delta)
    if speed < 0.5 or speed > 200 or old[207] & 16:
        delta = A[2] * np.linalg.norm(attuale)
    x, _, z = A @ (delta - attuale)
    modulo = np.hypot(x, z)
    if modulo < 1:
        return 0.0, 1.0
    return float(x / modulo), float(z / modulo)


_PUNTI, _MURI = json.loads(
    (Path(__file__).parent / "grafica/ostacoli.json").read_text()
)
MURI = {int(k): v for k, v in _MURI.items()}
PUNTI = {
    int(k): v
    for k, v in _PUNTI.items()
    if int(k) in (34, 35, 115, 116, 151, 152, 153, 154)
}


def ostacolo(old, b, c, auto):
    """Restituisce la zona stimata solo per firme compatibili con il ramo DOS."""
    muro = bool(b[207] & 16)
    if muro and c in (56, 57, 58, 59):
        p, A = posizione(old)
        k = 0 if c >= 58 else 2
        offset = p[k] % 1024 - 512
        # I parapetti laterali 100 e 101 sono a 120 unità dal centro.
        if 28 < abs(offset) < 168:
            verso = 1 if offset > 0 else -1
            return float(verso * A[0, k]), float(verso * A[2, k])
        return
    if c not in (MURI if muro else PUNTI):
        return
    if not muro and (
        b[201] != 1
        or unpack_from("<h", b, 54)[0] - unpack_from("<h", old, 54)[0] != -512
    ):
        return
    p, A = posizione(old)
    centro = p[[0, 2]] % 1024 - 512
    if muro:
        # Distanza fra ruote precedenti e segmenti finiti della facciata.
        ruote = np.array(unpack_from("<12h", old, 116)).reshape(4, 3)[:, [0, 2]]
        ruote = ruote - p[[0, 2]] + centro
        candidati = []
        for l, r, s, t in MURI[c]:
            for k, lim, mn, mx, sign in [
                (0, l, s, t, 1),
                (0, r, s, t, -1),
                (1, s, l, r, 1),
                (1, t, l, r, -1),
            ]:
                dist = np.hypot(
                    ruote[:, k] - lim,
                    ruote[:, 1 - k] - np.clip(ruote[:, 1 - k], mn, mx),
                )
                candidati.append((min(dist), k, sign))
        dist, k, sign = min(candidati)
        if dist > 180:
            return
        return float(A[0, k * 2] * sign), float(A[2, k * 2] * sign)
    if auto not in INGOMBRI:
        return
    x, _, z = INGOMBRI[auto][:3]
    local = (np.array(PUNTI[c]) - centro) @ A[[0, 2]][:, [0, 2]].T
    dist = np.linalg.norm(np.maximum(0, abs(local) - [x, z]), axis=1)
    if min(dist) > max(24, old[45] * 0.85):
        return
    return tuple(map(float, np.clip(local[dist.argmin()] / [x, z], -1, 1)))


def candidata(nome, b):
    """Stima la posa provata da MCGA prima del rifiuto del movimento."""
    from math import atan2
    from struct import pack_into

    if nome not in INGOMBRI:
        return b
    punti = np.array(unpack_from("<12h", b, 116), dtype=float).reshape(4, 3)
    avanti = punti[:2].mean(0) - punti[2:].mean(0)
    locali = np.array(INGOMBRI[nome][4:], dtype=float).reshape(4, 3) / 64
    passo = locali[0, 2] - locali[3, 2]
    if abs(np.linalg.norm(avanti) - passo) > passo * 0.2:
        return b
    yaw = round(atan2(-avanti[0], avanti[2]) * 1024 / tau) % 1024
    p, _ = posizione(b)
    A = assi((yaw, *unpack_from("<hh", b, 26)))
    centro = punti.mean(0) - locali.mean(0) @ A + 6 * A[1]
    if np.linalg.norm(centro - p) > 180:
        return b
    a = bytearray(b)
    pack_into("<iii", a, 0, *np.rint(centro * 64).astype(int))
    pack_into("<h", a, 24, yaw)
    return bytes(a)


def urto_doppio(auto, b, old, rivale, r, prima):
    # La routine di movimento del secondo può cancellare il suo segnale.
    if not (b[200] or r[200]) or not old:
        return None
    if b[200] and old[200] and not (b[201] and not old[201]):
        return None
    if not b[200] and prima and prima[200]:
        return None
    tentativi = []
    if b[200] and not r[200] and prima:
        tentativi.append((candidata(auto, b), prima))
    elif r[200] and prima:
        tentativi.append((b, candidata(rivale, r)))
    tentativi.append((b, r))
    for a, c in tentativi:
        sx = zona(auto, a, rivale, c)
        if sx is None:
            continue
        dx = zona(rivale, c, auto, a)
        if dx is None:
            continue
        return (sx, a), (dx, c)
    return None
