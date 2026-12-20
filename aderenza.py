"""Aderenza e tracce per ruota dai campioni della simulazione MCGA."""

from collections import deque
from pathlib import Path
from struct import unpack_from
import json
import numpy as np
from atlante import engine
import ctypes as C

pozza = engine.pozza
pozza.argtypes = (C.c_float, C.c_float)
pozza.restype = C.c_float

FONDI = json.loads((Path(__file__).parent / "grafica/aderenza.json").read_text())


# Codici di appoggio MCGA. Il 5 resta distinto dal fondo ordinario.
NOMI_FONDO = (
    ("VOLO", "ASFALTO", "TERRA", "GHIACCIO", "ERBA", "ACQUA", "MISTO"),
    ("AIR", "ASPHALT", "DIRT", "ICE", "GRASS", "WATER", "MIXED"),
)
COLORI_FONDO = (179, 241, 86, 222, 121, 215, 105)


def superficie(ruote):
    fondi = set(ruote) - {0}
    if not fondi:
        return 0
    return 6 if len(fondi) > 1 else min(5, fondi.pop())


class Battistrada:
    def __init__(self):
        self.tracce = deque(maxlen=64)
        self.fumo = deque(maxlen=30)
        self.acqua = deque(maxlen=8)
        self.spruzzi = deque(maxlen=36)
        self.presa = [0.0] * 4
        self.gradi = [24.0] * 4
        self.calo = [0.0] * 4
        self.slitta = [0.0] * 4
        self.taglio = 0.0
        self.ultimo = -1000
        self.bagnato = self.temporale = False
        self.mescola = 0
        self.velo = 1.0
        self.aqua = [0.0] * 4
        self.avviso = -1

    def attraversa(self, d, old, b, dt):
        if not old or not d.guida or not 0 < dt <= 0.3 or d.sosta:
            self.aqua = [0.0] * 4
            self.avviso = -1
            return
        sporco = 0.0
        for i, k in enumerate(b[194:198]):
            if k in (2, 4):
                sporco += 0.25
            if k != 1 or not self.bagnato or d.vel < 15 or d.coperture.persa[i]:
                self.aqua[i] = 0.0
                continue
            pos = np.array(unpack_from("<3h", b, 116 + 6 * i), dtype="f")
            delta = pos - np.array(unpack_from("<3h", old, 116 + 6 * i), dtype="f")
            lung = float(np.linalg.norm(delta))
            livello = pozza(pos[0], pos[2])
            if 1 < lung < 160 and old[194 + i] == 1:
                livello = max(
                    livello,
                    0.8 * pozza(pos[0] - delta[0] * 0.5, pos[2] - delta[2] * 0.5),
                )
            livello *= self.velo * (1 if self.temporale else 0.68)
            soglia = (63, 90, 70)[self.mescola] - min(28, d.gomme[i] * 0.28)
            rischio = (
                livello
                * max(0, min(1, (d.vel - soglia) / 46))
                * (1, 0.58, 0.86)[self.mescola]
            )
            self.aqua[i] = max(rischio, self.aqua[i] - dt * 3.4)
            if (
                livello > 0.16
                and 1 < lung < 160
                and (d.tick + i) % max(1, d.hz // 8) == 0
            ):
                self.acqua.append(
                    (d.tick, i, pos, delta / lung, livello * min(1, d.vel / 90))
                )
        if max(self.aqua) > 0.08:
            self.avviso = d.tick + round(d.hz * 0.48)
        dtv = dt * min(1, d.vel / 60)
        d.moto.sporco = max(
            0,
            min(
                100,
                d.moto.sporco
                + dtv
                * (
                    sporco * (28 + 15 * self.bagnato)
                    + sum(self.aqua) * 1.8
                    - 1.6 * self.bagnato * self.velo
                ),
            ),
        )

    def termica(self, d, b, dt):
        if not 0 < dt <= 0.3:
            return
        for i, k in enumerate(b[194:198]):
            fondo = k in (1, 2, 3, 4) and not d.coperture.persa[i]
            v = min(1.7, d.vel / 110)
            acqua = self.velo if self.bagnato else 0
            calore = 0.0
            if fondo and not d.sosta:
                carico = 1 + 0.38 * d.telaio[i] / 100 + 0.24 * d.sosp[i] / 100
                # Il calore residuo del disco fluisce verso la gomma.
                calore = carico * (
                    v * (2.8 + 13 * self.slitta[i] + 2.4 * bool(b[188]))
                    + 0.024 * d.moto.disco[i]
                )
                calore *= (1.0, 1.22, 0.92)[self.mescola]
            scambio = (
                0.032 + 0.022 * v + 0.09 * acqua + 0.22 * self.aqua[i] + 0.25 * (k == 5)
            )
            self.gradi[i] = max(
                18.0,
                min(
                    170.0,
                    self.gradi[i] + dt * (calore - scambio * (self.gradi[i] - 22)),
                ),
            )
            caldo = max(0, self.gradi[i] - (98, 78, 94)[self.mescola])
            self.calo[i] = min(0.31, caldo * 0.0045) if fondo else 0.0
            if fondo and v and caldo and not d.sosta:
                d.gomme[i] = min(
                    100, d.gomme[i] + dt * v * caldo * (0.003 + 0.013 * self.slitta[i])
                )

    def aggiorna(self, d, auto, old, b, dt):
        t, hz = d.tick, d.hz
        self.termica(d, b, dt)
        self.taglio = 0.0
        self.slitta = [0.0] * 4
        self.attraversa(d, old, b, dt)
        coeff = FONDI.get(auto, FONDI["COUN"])[1:]
        perdite = [min(0.5, d.gomme[i] * 0.0035 + d.sosp[i] * 0.0015) for i in range(4)]
        perdite = [
            min(0.95, v + d.coperture.perdita(i) + self.calo[i])
            for i, v in enumerate(perdite)
        ]
        if self.bagnato or self.mescola:
            # La perdita dipende dal fondo sotto ogni ruota al passo precedente.
            fondi = (old or b)[194:198]
            fattore = min(1.0, 0.50 + d.vel / 200)
            # Nessuna mescola supera il limite originale del DOS.
            asciutto = (
                (0,) * 6,
                (0, 0.18, 0.13, 0.06, 0.10, 0),
                (0, 0.17, 0, 0.03, 0, 0),
            )[self.mescola]
            pioggia = (
                (0, 0.26, 0.18, 0.04, 0.22, 0),
                (0, 0.065, 0.16, 0.04, 0.21, 0),
                (0, 0.30, 0.055, 0.04, 0.09, 0),
            )[self.mescola]
            acqua = self.velo if self.bagnato else 0.0
            intensita = 1.32 if self.temporale else 1.0
            curva = [
                a * (1 - acqua) + p * acqua * intensita
                for a, p in zip(asciutto, pioggia)
            ]
            perdite = [
                1 - (1 - v) * (1 - fattore * curva[min(k, 5)])
                for v, k in zip(perdite, fondi)
            ]
        perdite = [
            min(0.99, v + (1 - v) * 0.81 * a) for v, a in zip(perdite, self.aqua)
        ]
        self.presa = [
            (coeff[k] / 256) * (1 - perdite[i]) if k < len(coeff) else 0
            for i, k in enumerate(b[194:198])
        ]
        for c, durata in (
            (self.acqua, 1.2),
            (self.tracce, 3),
            (self.fumo, 0.63),
            (self.spruzzi, 0.55),
        ):
            while c and t - c[0][0] >= hz * durata:
                c.popleft()
        if not old or dt > 0.3 or old[201]:
            return
        for i, k in enumerate(b[194:198]):
            if k != 5 or (
                old[194 + i] == 5 and (not d.vel or (t + i) % max(1, hz // 5))
            ):
                continue
            pos = np.array(unpack_from("<3h", b, 116 + 6 * i), dtype="f")
            delta = pos - np.array(unpack_from("<3h", old, 116 + 6 * i), dtype="f")
            delta[1] = 0
            length = np.linalg.norm(delta)
            forward = delta / length if length > 0 else np.array([0.0, 0.0, 1.0])
            self.acqua.append((t, i, pos, forward, min(1, max(old[43], d.vel) / 90)))
        if not any(b[194:198]) or not old[193] or b[201] == 2:
            return
        richiesta, limite = unpack_from("<hh", b, 68)
        slitta = richiesta > limite if d.avversario else bool(b[199])
        # Anche in marcia rettilinea le gomme proiettano detriti verso il retro.
        if d.vel >= 22 and not b[201]:
            for i, k in enumerate(b[194:198]):
                if k not in (2, 3, 4) or k != old[194 + i]:
                    continue
                if i < 2 and not slitta and k == b[194 + 3 - i]:
                    continue
                if k == 3 and not (b[188] or slitta or b[189]):
                    continue
                if (t + i) % max(1, hz // 12):
                    continue
                pos = np.array(unpack_from("<3h", b, 116 + 6 * i), dtype="f")
                delta = pos - np.array(unpack_from("<3h", old, 116 + 6 * i), dtype="f")
                lung = np.linalg.norm(delta)
                if 1 < lung < 240:
                    self.spruzzi.append(
                        (
                            t,
                            i,
                            k,
                            pos,
                            delta / lung,
                            min(1, d.vel / 110 + 0.25 * slitta),
                        )
                    )
        if richiesta <= 0 or d.vel < 12:
            return
        # Il limite del DOS sintetizza i quattro fondi al passo precedente.
        # Qui si aggiunge la perdita dovuta all'usura, senza alterare la RAM.
        pesi = [coeff[k] if k < len(coeff) else 0 for k in old[194:198]]
        perdita = sum(a * p for a, p in zip(perdite, pesi)) / max(1, sum(pesi))
        margine = limite * (1 - perdita)
        if not slitta and richiesta <= margine:
            return
        forza = min(1.0, 0.17 + max(0, richiesta - margine) / max(1, richiesta))
        for i in range(4):
            fondo = b[194 + i]
            if fondo in (0, 5) or old[194 + i] in (0, 5):
                continue
            self.taglio = perdita * forza * 0.44
            self.ultimo = t
            q = min(1.0, forza * (1 + perdite[i]))
            self.slitta[i] = q
            d.gomme[i] = min(
                100.0,
                d.gomme[i]
                + dt
                * q
                * (0.5 + min(1.5, d.vel / 110))
                * (0.55 + pesi[i] / 512)
                * (
                    1.55 - 0.55 * (self.velo if self.bagnato else 0.0)
                    if self.mescola == 1
                    else 0.68
                    if self.mescola == 2 and fondo in (2, 4)
                    else 1
                ),
            )
            # Le terne MCGA sono già trasformate in coordinate della pista.
            a = np.array(unpack_from("<3h", old, 116 + i * 6), dtype="f")
            z = np.array(unpack_from("<3h", b, 116 + i * 6), dtype="f")
            if not 1 < np.linalg.norm(z - a) < 240:
                continue
            if fondo == old[194 + i] and fondo in (1, 2, 4):
                self.tracce.append((t, a, z, q, fondo))
            if (t + i) % 2 == 0 and fondo in (1, 2, 4):
                self.fumo.append((t, z, q, fondo, i))

    def impronte(self, d, centro):
        if not self.tracce:
            return
        vert = []
        facce = []
        for t, a, b, q, fondo in self.tracce:
            delta = b - a
            lato = np.array([delta[2], 0, -delta[0]], dtype="f")
            lato *= (2.1 + q * 1.35) / max(1, np.linalg.norm(lato))
            k = len(vert)
            vert.extend([a - lato, a + lato, b + lato, b - lato])
            forza = round((7 + q * 9) * min(1, 3 - (d.tick - t) / d.hz))
            facce.append(
                [4, 4, forza, 30 if fondo == 4 else 29, k, k + 1, k + 2, k + 3]
                + [0] * 8
            )
        return np.array(vert, "f") - centro, np.array(facce, "i")
