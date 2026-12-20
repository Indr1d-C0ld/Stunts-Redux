"""Movimento locale delle masse sospese e delle quattro ruote."""

from guasti import cedimento, fari
from appoggi import impulsi
from math import atan, tanh, tan, tau, exp, sin, cos
from struct import unpack_from
from functools import lru_cache
import json
from pathlib import Path
import numpy as np

FRENI = json.loads((Path(__file__).parent / "grafica/freni.json").read_text())


@lru_cache(11)
def geometria(car):
    from officina import telaio, ruote, MODELLI

    a, _ = telaio(car)
    scala = max(abs(p[2]) for p in MODELLI[car][0]) / 20
    hubs = [(a[i[0]] + a[i[3]]) * 0.5 for i in ruote(car)]
    raggi = [np.linalg.norm(a[i[1]] - a[i[0]]) * scala for i in ruote(car)]
    return hubs[0][2] - hubs[3][2], hubs[1][0] - hubs[0][0], raggi


def sterzata(car, val):
    # MCGA positivo punta a destra (+X), mentre l'azimut crescente punta a sinistra.
    passo, carreggiata, _ = geometria(car)
    curva = tan(0.69 * tanh(val / 168))
    return tuple(
        atan(curva / (1 - s * carreggiata * 0.5 * curva / passo)) for s in (-1, 1)
    )


class Cinematica:
    def __init__(self):
        self.sporco = 0.0
        self.taratura = 0
        self.prese = 0
        self.fasi = [0.0] * 4
        self.omega = [0.0] * 4
        self.disco = [0.0] * 4
        self.impulsi = (0.0,) * 4
        self.corsa = [0.0] * 4
        self.ritorno = [0.0] * 4
        self.beccheggio = self.rollio = 0.0
        self.frena = False
        self.prima = None
        self.tick = -1

    def ammortizza(self, old, b, dt, hz, usura):
        # Oscillatore smorzato per angolo. L'impulso DOS è comune alla vettura,
        # gli accumulatori verticali azzerati identificano le ruote candidate.
        self.impulsi = impulsi(old, b, hz) if dt <= 2 / hz else (0.0,) * 4
        for j, forza in enumerate(self.impulsi):
            x, v = self.corsa[j], self.ritorno[j]
            guasto = cedimento(usura[j])
            v += min(2.4, forza * 0.064)
            # Meno smorzamento sulla sospensione danneggiata.
            a = (8.5, 6.6, 11.0)[self.taratura] - 4.5 * usura[j] / 100
            w = (17**2 - a * a) ** 0.5
            c, s = cos(w * dt), sin(w * dt) / w
            e = exp(-a * dt)
            self.corsa[j] = max(
                -0.05, min(0.095 - 0.055 * guasto, e * (x * c + (v + a * x) * s))
            )
            self.ritorno[j] = e * (v * c - (a * v + 17**2 * x) * s)

    def passo(self, car, b, t, hz, usura=(0, 0, 0, 0)):
        if t == self.tick and self.prima == b:
            return
        old = self.prima
        dt = (t - self.tick) / hz
        if old is None or not 0 < dt <= 0.3:
            setup = self.sporco, self.taratura, self.prese
            self.__init__()
            self.sporco, self.taratura, self.prese = setup
            old = None
        self.prima = b
        self.tick = t
        self.frena = bool(b[188]) and not b[201]
        if old is None:
            return
        self.ammortizza(old, b, dt, hz, usura)
        if car not in FRENI:
            car = "PMIN"
        _, _, raggi = geometria(car)
        yaw = (
            (
                (unpack_from("<h", b, 24)[0] - unpack_from("<h", old, 24)[0] + 512)
                % 1024
                - 512
            )
            * tau
            / 1024
        )
        v = unpack_from("<H", b, 44)[0] / 256
        v0 = unpack_from("<H", old, 44)[0] / 256
        carico = sum(bool(k) for k in b[194:198]) / 4
        filtro = 1 - exp(-dt * 10)
        pitch = max(-0.046, min(0.032, (v - v0) / dt * 0.0011)) * carico
        roll = max(-0.065, min(0.065, -yaw / dt * v * 0.00068)) * carico
        self.beccheggio += filtro * (pitch - self.beccheggio)
        self.rollio += filtro * (roll - self.rollio)
        for i, r in enumerate(raggi):
            contatto = b[194 + i] and old[194 + i]
            if contatto:
                a = unpack_from("<3h", old, 116 + i * 6)
                z = unpack_from("<3h", b, 116 + i * 6)
                distanza = sum((x - y) ** 2 for x, y in zip(z, a)) ** 0.5
                self.omega[i] = (
                    distanza / (r * dt) if distanza < 440 and (v or v0) else 0
                )
            else:
                self.omega[i] *= exp(-dt * (6 if self.frena else 0.3))
            self.fasi[i] = (self.fasi[i] + dt * self.omega[i]) % tau
            lavoro = (
                (FRENI[car] / 256) * v * 0.097 * (1.12 if i < 2 else 0.78)
                if self.frena and contatto
                else 0
            )
            self.disco[i] = max(
                0.0,
                min(
                    100.0,
                    self.disco[i]
                    + dt * (lavoro - 2 - v * (0.026 + 0.014 * self.prese)),
                ),
            )


def meccanica(f, car, m, stato, scocca=None):
    # Metadati delle ruote nei campi inutilizzati dopo i sei indici P3S.
    from officina import telaio, ruote

    f = f.copy()
    a, _ = telaio(car)
    for i, (j, ids) in enumerate(zip(np.flatnonzero(f[:, 1] == 12), ruote(car))):
        verso = 1 if a[ids[3], 0] > a[ids[0], 0] else -1
        f[j, 14] = verso
        lo, hi, top = attacchi(car)[i]
        f[j, 15] = (
            ((1 if car == "PMIN" else 2 + i) << 24) | lo | (hi << 8) | (top << 16)
        )
        # Lato interno determinato nel modello a riposo, prima dello sterzo.
        if abs(a[ids[0], 0]) < abs(a[ids[3], 0]):
            f[j, 15] |= 1 << 27
        f[j, 10:14] = [
            1,
            round(m.fasi[i] * verso * 10000),
            round(m.disco[i]),
            round(m.omega[i]),
        ]
        gomme = getattr(m, "coperture", None)
        if gomme:
            f[j, 12] |= (
                round(100 - gomme.pressione[i]) << 8
                | round(gomme.cerchio[i]) << 16
                | int(gomme.persa[i]) << 24
            )
    for j in np.flatnonzero(f[:, 1] == 12)[4:]:
        f[j, 10:14] = [1, 0, 0, 0]
    if stato and stato[188] and not stato[201]:
        f[f[:, 3] == 31, 2] = 1
        f[f[:, 3] == 32, 2] = 1
    fari(f, car, scocca)
    if m.sporco > 0:
        f[np.isin(f[:, 3] & 255, (1, 14)), 3] |= min(15, round(m.sporco * 0.15)) << 12
    return f


@lru_cache(11)
def attacchi(car):
    """Due punti del telaio e la testa del montante per ogni portamozzo."""
    from officina import telaio, ruote

    a, faces = telaio(car)
    solidi = {
        i
        for tipo, _, _, ids in faces
        if tipo not in (12, 11) and len(ids) >= 3
        for i in ids
    }
    solidi.difference_update(np.concatenate(ruote(car)))
    if car == "PMIN":
        solidi.difference_update((102, 106, 112, 109))
    disponibili = np.array(sorted(solidi))
    ret = []
    for ids in ruote(car):
        x, y, z = (a[ids[0]] + a[ids[3]]) * 0.5
        usati = []
        for target in (
            (x * 0.59, y * 0.75, z - 0.14),
            (x * 0.59, y * 0.75, z + 0.14),
            (x * 0.81, y * 2.15, z),
        ):
            costo = np.linalg.norm(a[disponibili] - target, axis=1)
            usati.append(
                next(int(i) for i in disponibili[np.argsort(costo)] if i not in usati)
            )
        ret.append(tuple(usati))
    return tuple(ret)


@lru_cache(11)
def sedi(car):
    from officina import telaio, ruote, MODELLI

    a, _ = telaio(car)
    indices = np.array(attacchi(car))
    centers = []
    for ids in ruote(car):
        hub = (a[ids[0]] + a[ids[3]]) * 0.5
        hub[0] *= 0.74
        centers.append(hub)
    scala = max(abs(p[2]) for p in MODELLI[car][0])
    offset = (np.array(centers) - a[indices].mean(axis=1)) * scala
    return indices, offset


def passaruota(car, v):
    # Un punto solidale al telaio dietro ogni gomma. AUDI usa 252 punti su 256.
    if car == "PMIN":
        return v
    ind, offset = sedi(car)
    return np.concatenate((v, v[ind].mean(axis=1) + offset))
