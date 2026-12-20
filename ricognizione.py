"""Sorvolo dei varchi DOS. Solo la regia interpola fra i campioni."""

import json
from math import atan2, cos, sin, tau
import numpy as np
import pygame as pg
from atlante import ROOT, OGGETTI
from scena import font
from inseguimento import Pista, ELEMENTI, cielo, engine


def itinerari(nodi, i=0, via=()):
    if via and i == 0:
        yield via
    elif i >= 0 and i not in via:
        for j in nodi[i][1:3]:
            yield from itinerari(nodi, j, via + (i,))


class Volo:
    def __init__(self, it=True, trk=None):
        self.it = it
        self.disponibile = all(
            (ROOT / "grafica" / n).is_file()
            for n in ("percorsi.json", "quote.json", "segnali.json", "linea.npz")
        )
        if not self.disponibile:
            return
        self.dati = json.loads((ROOT / "grafica/percorsi.json").read_text())
        self.quote = json.loads((ROOT / "grafica/quote.json").read_text())
        self.segnali = json.loads((ROOT / "grafica/segnali.json").read_text())
        self.nomi = list(self.dati)
        self.t = 0
        self.pausa = False
        self.zoom = 1
        self.traccia = True
        self.replay = True
        with np.load(ROOT / "grafica/linea.npz") as data:
            self.linea = data["xyz"]
            self.nodo = data["nodo"]
        self.apri(
            next(
                (k for k, (b, n) in self.dati.items() if bytes.fromhex(b) == trk),
                "DEFAULT",
            )
        )

    def apri(self, nome):
        self.nome = nome
        data, self.nodi = self.dati[nome]
        self.pista = Pista(bytes.fromhex(data), self.segnali[nome])
        self.vie = list(itinerari(self.nodi))
        self.punti = []
        q = iter(self.quote[nome])
        for *_, pts in self.nodi:
            self.punti.append([(x, next(q), z) for x, y, z in pts])
        self.percorso(0)

    def percorso(self, idx):
        self.idx = idx
        self.via = self.vie[idx]
        pts = []
        ind = []
        for i in self.via:
            ind.append(len(pts))
            pts.extend(self.punti[i])
        self.xyz = np.array(pts + pts[:1], float)
        self.s = np.r_[0, np.cumsum(np.linalg.norm(np.diff(self.xyz, axis=0), axis=1))]
        self.inizi = self.s[ind]
        self.lung = self.s[-1]
        self.d = 0
        self.rot = -0.65
        self.yaw = None
        self.mappa = [
            (round(x / 512) + 333, round(60 - z / 512) + 26) for x, y, z in pts
        ]
        self.profilo = [
            (9 + j, 211 - round(y / 90))
            for j, y in enumerate(self.pos(np.linspace(0, self.lung, 382))[:, 1])
        ]

    def pos(self, d):
        return np.stack(
            [np.interp(d % self.lung, self.s, c) for c in self.xyz.T], axis=-1
        )

    def indice(self):
        return self.inizi.searchsorted(self.d, side="right") - 1

    def tasto(self, key):
        if not self.disponibile:
            return
        if key in (pg.K_UP, pg.K_DOWN):
            self.apri(
                self.nomi[
                    (self.nomi.index(self.nome) + (1 if key == pg.K_DOWN else -1))
                    % len(self.nomi)
                ]
            )
        elif key in (pg.K_LEFT, pg.K_RIGHT):
            self.d = self.inizi[
                (self.indice() + (1 if key == pg.K_RIGHT else -1)) % len(self.via)
            ]
            self.yaw = None
        elif key == pg.K_TAB:
            self.percorso((self.idx + 1) % len(self.vie))
        elif key == pg.K_SPACE:
            self.pausa = not self.pausa
        elif key == pg.K_r:
            self.rot += tau / 4
        elif key == pg.K_z:
            self.zoom = (self.zoom + 1) % 3
        elif key == pg.K_m:
            self.traccia = not self.traccia
        elif key == pg.K_g:
            self.replay = not self.replay
        elif key == pg.K_l:
            self.it = not self.it

    def frame(self, dt):
        if not self.disponibile:
            from scena import canvas, text

            s = canvas((400, 240))
            text(
                s,
                "F1   /   " + ("RICOGNIZIONE" if self.it else "FLYOVER"),
                200,
                75,
                105,
                14,
                True,
                True,
            )
            text(
                s,
                "Dati di ricognizione locali mancanti"
                if self.it
                else "Local flyover data unavailable",
                200,
                110,
                252,
                11,
                True,
            )
            text(s, "ESC / B", 200, 151, 222, 10, True)
            return s
        self.t += dt
        if not self.pausa:
            self.d = (self.d + dt * 1100) % self.lung
        j = self.indice()
        code = self.nodi[self.via[j]][0]
        # L'orientamento guarda oltre la singola curva e il giro della morte.
        a, b = self.pos(self.d + np.array([-1220, 1650]))
        ang = atan2(b[0] - a[0], b[2] - a[2]) + self.rot
        if self.yaw is None:
            self.yaw = ang
        self.yaw += ((ang - self.yaw + tau / 2) % tau - tau / 2) * (1 - 0.007**dt)
        u = self.yaw
        pitch, dist = [(0.32, 1280), (0.51, 2280), (0.9, 3540)][self.zoom]
        f = np.array([sin(u) * cos(pitch), -sin(pitch), cos(u) * cos(pitch)])
        r = np.array([cos(u), 0, -sin(u)])
        focus = self.pos(self.d + np.arange(-550, 951, 100)).mean(0)
        focus[1] += 190
        cam = np.array([focus - f * dist, r, np.cross(f, r), f], dtype="f")
        p = self.pista
        sky, pal = cielo(p.tema, int(self.t * 10) % (768 if p.tema < 2 else 24))
        buf = np.empty((240, 400), "u1")
        engine.circuit(
            buf.ctypes.data,
            400,
            240,
            cam.ctypes.data,
            p.batch,
            len(p.carico),
            250,
            self.t,
            0,
            sky.ctypes.data,
        )
        s = pg.image.frombuffer(buf.tobytes(), (400, 240), "P")
        s.set_palette(pal)
        rect = lambda c, *q: pg.draw.rect(s, c, q)

        def txt(x, y, msg, c=15, n=10):
            s.blit(font(n, True).render(msg, False, pal[c]), (x, y))

        confronto = self.nome == "HELL5" and self.replay
        if confronto:
            # La finestra segue il nodo DOS anche nei tratti che si incrociano.
            ids = np.flatnonzero(abs((self.nodo - self.via[j] + 169) % 339 - 169) <= 3)
            v = (self.linea[ids] - cam[0]) @ cam[1:].T
            for i, (x, y, z) in enumerate(v):
                if z < 120:
                    continue
                q = (round(200 + 250 * x / z), round(120 - 250 * (y + 22) / z))
                if i and ids[i] == ids[i - 1] + 1 and v[i - 1, 2] >= 120:
                    pg.draw.line(s, 119, prev, q, 2)
                prev = q
        if self.traccia:
            # Segnaletica sovrapposta, visibile anche sotto i tunnel.
            ds = np.arange(-6, 27) * 115 - self.d % 115
            ds[6] = 0
            v = (self.pos(self.d + ds) - cam[0]) @ cam[1:].T
            for i, (x, y, z) in enumerate(v):
                if z < 120:
                    continue
                q = (round(200 + 250 * x / z), round(120 - 250 * (y + 18) / z))
                size = 2 if i == 6 else 1
                pg.draw.circle(s, 0, q, size + 1)
                pg.draw.circle(s, 159 if i < 6 else 47 if i > 6 else 15, q, size)
        it = self.it
        rect(0, 0, 0, 400, 20)
        rect(159, 0, 19, 400, 1)
        for i in range(10):
            rect(15 if i % 2 else 7, 6 + i % 5 * 3, 6 + i // 5 * 4, 3, 4)
        txt(27, 2, self.nome, 47, 12)
        txt(103, 4, OGGETTI[ELEMENTI[code][0]][0 if it else 1])
        txt(293, 4, ("VIA " if it else "WAY ") + f"{self.idx + 1}/{len(self.vie)}", 159)
        txt(345, 4, f"{j + 1:03}/{len(self.via):03}")
        rect(8, 330, 23, 67, 67)
        rect(0, 331, 24, 65, 65)
        pg.draw.lines(s, 151, True, self.mappa, 2)
        k = self.s.searchsorted(self.d)
        if k >= 2:
            pg.draw.lines(s, 159, False, self.mappa[:k], 2)
        q = self.mappa[k % len(self.mappa)]
        pg.draw.circle(s, 0, q, 4)
        pg.draw.circle(s, 47, q, 3)
        pg.draw.circle(s, 15, q, 1)
        if self.nome == "HELL5":
            rect(0, 6, 44, 89, 15)
            txt(10, 45, "G  Replay DOS", 119 if confronto else 151)
        if self.pausa:
            rect(0, 6, 26, 42, 15)
            txt(12, 27, "PAUSA" if it else "PAUSE", 47)
        rect(0, 0, 194, 400, 46)
        for x, y in self.profilo:
            rect(9, x, y, 1, 213 - y)
        pg.draw.lines(s, 151, False, self.profilo)
        x = 9 + int(381 * self.d / self.lung)
        rect(47, x, 195, 1, 19)
        rect(159, 9, 213, x - 8, 1)
        txt(
            8,
            215,
            "↑↓ Pista   ←→ Tratto   SPAZIO Pausa   TAB Via   R Ruota"
            if it
            else "↑↓ Track   ←→ Section   SPACE Pause   TAB Route   R Rotate",
            15,
        )
        txt(
            8,
            227,
            "Z Zoom     M Traccia   L IT/EN        ESC Esci"
            if it
            else "Z Zoom     M Guide      L IT/EN       ESC Back",
            159,
        )
        return s
