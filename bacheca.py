"""Bacheca e avvisi a tempo reale indipendenti dalla frequenza DOS."""

from math import sin
from textwrap import wrap
import pygame as pg
from traguardi import GRUPPI, SCHEDE
from medaglie import icona, TINTE
from scena import canvas, text, rect, line, font, poly


def scritta(s, label, x, y, c=252, size=10, centro=False, larg=400):
    while size > 7 and font(size, True).size(label)[0] > larg:
        size -= 1
    text(s, label, x, y, c, size, centro, True)


def scacchi(s, x, y, n):
    for i in range(n):
        for j in range(3):
            rect(s, 248 if (i + j) % 2 else 17, x + i * 4, y + j * 4, 4, 4)


class Bacheca:
    def __init__(self, p):
        self.p = p
        self.n = int(next(reversed(p.dati["premi"]), "0"))
        self.t = 0.0

    def tasto(self, k):
        g, i = divmod(self.n, 12)
        if k in (pg.K_PAGEUP, pg.K_PAGEDOWN, pg.K_TAB):
            g = (g + (-1 if k == pg.K_PAGEUP else 1)) % len(GRUPPI)
        elif k in (pg.K_LEFT, pg.K_RIGHT, pg.K_UP, pg.K_DOWN):
            i = (i + {pg.K_LEFT: -1, pg.K_RIGHT: 1, pg.K_UP: -4, pg.K_DOWN: 4}[k]) % 12
        elif k in (pg.K_RETURN, pg.K_SPACE, pg.K_KP_ENTER):
            if self.p.dati["premi"]:
                self.n = int(next(reversed(self.p.dati["premi"])))
            return
        elif k == pg.K_n:
            self.p.dati["avvisi"] = not self.p.dati["avvisi"]
            self.p.coda.clear()
            self.p.tempo = 0
            self.p.sporco = True
            self.p.salva()
        self.n = g * 12 + i

    def frame(self, dt, it):
        self.t += dt
        s = canvas((400, 240))
        s.fill(2)
        g, i = divmod(self.n, 12)
        c = TINTE[g]
        p = self.p
        quanti = len(p.dati["premi"])
        scacchi(s, 10, 9, 6)
        scritta(s, "BACHECA TROFEI" if it else "ACHIEVEMENTS", 42, 5, 109, 15)
        scritta(s, f"{quanti:02d} / {len(SCHEDE)}", 323, 7, 253, 11)
        for k in range(len(SCHEDE)):
            rect(s, 100 if k < quanti else 24, 9 + k * 382 // len(SCHEDE), 28, 2, 3)
        rect(s, 13, 9, 37, 202, 18)
        scritta(s, f"{g + 1:02d}  {GRUPPI[g][not it].upper()}", 15, 39, c, 11)
        scritta(
            s, f"{sum(p.ha(g * 12 + j) for j in range(12)):02d}/12", 170, 40, 249, 10
        )
        for j in range(12):
            n = g * 12 + j
            x = 10 + j % 4 * 51
            y = 61 + j // 4 * 50
            on = p.ha(n)
            rect(s, 23 if on else 10, x, y, 47, 46)
            if i == j:
                pg.draw.rect(s, c, (x - 1, y - 1, 49, 48), 2)
                for dx in (0, 42):
                    rect(s, 110, x + dx, y - 1, 5, 2)
            s.blit(icona(n if on else -1), (x + 5, y + 3))
            if not on:
                scritta(s, f"{n + 1:02d}", x + 23, y + 34, 230, 8, True)
            else:
                rect(s, c, x + 11, y + 41, 25, 2)
        x = 305
        n = self.n
        on = p.ha(n)
        rect(s, 12, 218, 37, 173, 170)
        for y in range(80):
            rect(s, 15 + int(y * 0.66), 219, 38 + y, 171, 1)
        for j in range(22):
            s.set_at(
                (220 + (j * 79) % 169, 41 + (j * 31) % 51),
                239 if (j + int(self.t * 3)) % 5 else 110,
            )
        for j in range(6):
            a = 219 + j * 29
            poly(s, 14, (a, 117), (a + 15, 95 + j % 3 * 4), (a + 27, 117))
        line(s, c, 218, 118, 390, 118)
        s.blit(
            pg.transform.scale(icona(n if on else -1), (72, 72)),
            (269, 41 + round(1.5 * sin(3 * self.t))),
        )
        if on:
            nome, desc = SCHEDE[n][not it]
            scritta(s, nome, x, 124, 109, 12, True, 166)
            for j, riga in enumerate(wrap(desc, 31)):
                scritta(s, riga, x, 144 + j * 12, 251, 9, True, 165)
            scritta(
                s,
                ("SBLOCCATO  " if it else "UNLOCKED  ") + p.dati["premi"][str(n)],
                x,
                187,
                220,
                9,
                True,
            )
        else:
            scritta(
                s,
                ("SEGRETO" if it else "SECRET") + f"  {n + 1:02d}",
                x,
                127,
                231,
                12,
                True,
            )
            scritta(
                s,
                "Si rivela in gara" if it else "Revealed as you race",
                x,
                151,
                248,
                10,
                True,
            )
            scritta(
                s,
                "Demo e replay esclusi" if it else "No demos or replays",
                x,
                167,
                229,
                9,
                True,
            )
        for k in range(len(GRUPPI)):
            rect(s, c if k == g else 25, 247 + k * 15, 213, 11, 3)
        scritta(
            s,
            "PG↑↓ LB RB  CATEGORIA   C/Y CARRIERA"
            if it
            else "PG↑↓ LB RB  CATEGORY   C/Y CAREER",
            10,
            210,
            220,
            9,
        )
        avvisi = "ON" if p.dati["avvisi"] else "OFF"
        footer = (
            (
                "FRECCE  Scegli   INVIO/A  Ultimo   N/X  Avvisi "
                if it
                else "ARROWS  Select   ENTER/A  Latest   N/X  Alerts "
            )
            + avvisi
            + ("   ESC/B  Esci" if it else "   ESC/B  Exit")
        )
        if p.errore:
            footer = "Salvataggio non disponibile" if it else "Saving unavailable"
        scritta(s, footer, 200, 225, 182 if p.errore else 248, 10, True, 390)
        return s

    def notifica(self, src, dt, it):
        p = self.p
        if not p.coda:
            return src
        n = p.coda[0]
        c = TINTE[n // 12]
        s = canvas((220, 44))
        s.fill(2)
        pg.draw.rect(s, c, (0, 0, 220, 44), 1)
        s.blit(icona(n), (5, 4))
        scritta(s, "TROFEO SBLOCCATO" if it else "ACHIEVEMENT UNLOCKED", 47, 5, c, 9)
        scritta(s, SCHEDE[n][not it][0], 47, 19, 255, 12, False, 168)
        scacchi(s, 194, 5, 5)
        rect(s, c, 47, 38, round(166 * (1 - p.tempo / 3)), 2)
        y = 4 - round(49 * (1 - min(1, p.tempo / 0.22, (3 - p.tempo) / 0.22)) ** 2)
        out = src.convert(32)
        out.blit(s, ((out.get_width() - 220) // 2, y))
        p.tempo += dt
        if p.tempo >= 3:
            p.tempo = 0
            p.coda.popleft()
        return out
