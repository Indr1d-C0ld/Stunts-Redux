"""Schede, confronto delle corse MCGA e reazioni contestuali degli avversari."""

from functools import lru_cache
from pathlib import Path
from struct import unpack_from
import numpy as np
import pygame as pg
from scena import font
from prossimita import Radar, Salto

NOMI = (
    "",
    "Bernie Rubber",
    "Otto Partz",
    "Joe Stallin",
    "Cherry Chassis",
    "Helen Wheels",
    "Skid Vicious",
)
TINTA = (4, 1, 5, 3, 6, 4, 7)
ACCENTI = [0x10172C, 0xFFDA58, 0xBBD8FF, 0x80F2BF, 0xFF7686, 0xDC9AFF, 0xB7ED51]
# Le battute sono originali. Ordine: via, contatto, sorpasso, superato, traguardo, incidente.
VOCI = [
    (),
    (
        "L'apprendista|The rookie",
        "Sta imparando a dosare il gas.|Still learning throttle control.",
        "Tende a esitare nelle curve.|Hesitates in corners.",
        "Piano, ho appena fatto il pieno!|Easy, I just filled the tank!",
        "Scusa! Era il mio parafango?|Sorry! Was that my fender?",
        "Sono davanti? Davvero?|Am I leading? Really?",
        "Come fai a curvare così?|How do you turn like that?",
        "Ho finito! Avete visto?|I finished! Did you see?",
        "Si può rimettere la ruota?|Can we put that wheel back?",
    ),
    (
        "Il veterano|The veteran",
        "Preciso sulle strade in piano.|Precise on level roads.",
        "Soffre i salti e le sopraelevate.|Uneasy on jumps and bridges.",
        "Prima la linea, poi il gas.|Line first, throttle second.",
        "Si sorpassa senza toccarsi.|Pass without touching, please.",
        "Ventotto anni di esperienza.|Twenty-eight years of practice.",
        "Ti riprendo in pianura.|I'll catch you on level ground.",
        "Finalmente a terra.|Solid ground at last.",
        "Avevo detto di evitare i salti.|I said no jumps.",
    ),
    (
        "Lo stratega|The tactician",
        "Attacca nel misto e nei tornanti.|Attacks bends and hairpins.",
        "Si trattiene sui rettilinei.|Holds back on the straights.",
        "Ti aspetto al tornante.|See you at the hairpin.",
        "Hai chiuso la traiettoria.|You shut the door.",
        "L'interno era libero.|The inside was open.",
        "Vediamo alla prossima curva.|Wait for the next corner.",
        "Conta come esci dalla curva.|It's all about the exit.",
        "Ho sbagliato il punto di corda.|Missed the apex.",
    ),
    (
        "A tutto gas|Flat out",
        "Spinge a fondo sul dritto.|Floors it on the straights.",
        "Frena presto nelle curve strette.|Brakes early for tight turns.",
        "Dov'è il rettilineo più lungo?|Where's the longest straight?",
        "Ehi, la vernice è nuova!|Hey, that's fresh paint!",
        "Hai visto solo gli scarichi!|Enjoy the exhaust notes!",
        "Dammi cento metri di dritto.|Give me a hundred yards.",
        "Che corsa! Un altro giro?|What a rush! One more lap?",
        "Chi ha messo lì quella curva?|Who put that corner there?",
    ),
    (
        "La provocatrice|The bruiser",
        "Versatile, ama il corpo a corpo.|Versatile, loves close racing.",
        "Non teme il contatto.|Never shies away from contact.",
        "Bello quel paraurti. Regge?|Nice bumper. Is it sturdy?",
        "Adesso sì che ci divertiamo!|Now we're having fun!",
        "Ti ho lasciato un po' di pista.|I left you some track.",
        "Ti sei scordato di salutarmi.|You forgot to wave.",
        "Qualche graffio ci sta bene.|Scratches give it character.",
        "Rivincita. Con più lamiera.|Rematch. Bring more steel.",
    ),
    (
        "Il fuoriclasse|The ace",
        "Veloce e deciso su ogni fondo.|Fast and decisive on any surface.",
        "Rischia anche sugli stunt.|Takes risks on stunts too.",
        "Cerca di starmi dietro.|Try to keep up.",
        "Togliti dalla mia linea.|Get off my line.",
        "Fine della lezione.|Lesson over.",
        "Goditela finché dura.|Enjoy it while it lasts.",
        "Il tempo dice tutto.|The clock says it all.",
        "Non è finita qui.|This isn't over.",
    ),
]


FIRME = (
    "",
    "Freno qui? Meglio un po’ prima!|Brake here? A bit sooner, maybe!",
    "Non guardare giù, Otto.|Don't look down, Otto.",
    "Sfioro il cordolo e via!|Clip the apex and go!",
    "Ancora una marcia!|One more gear!",
    "Siamo vicini. Abbastanza?|Close enough for you?",
    "Prova a prendere la mia scia.|Try to catch my slipstream.",
)


TUFFI = (
    "",
    "So nuotare. E la macchina?|I can swim. Can the car?",
    "Otto, dove sono i remi?|Otto, where are the oars?",
    "Ho tagliato troppo.|Cut that one too tight.",
    "A tavoletta anche in barca!|Full throttle even in a boat!",
    "Ti ho bagnato almeno?|Did I at least splash you?",
    "Il cronometro è impermeabile?|Is the stopwatch waterproof?",
)


def voce(i, n, it):
    if n == 10:
        return TUFFI[i].split("|")[int(not it)]
    if n == 9:
        return FIRME[i].split("|")[int(not it)]
    return VOCI[i][n].split("|")[int(not it)]


@lru_cache(1)
def dati():
    with np.load(Path(__file__).parent / "grafica/piloti.npz") as z:
        return dict(z)


@lru_cache(160)
def foto(i, modo="", j=0):
    a = dati()[f"{modo or 'p'}{i}"]
    if modo:
        a = a[j]
    h, w = a.shape
    s = pg.image.frombuffer(a.tobytes(), (w, h), "P")
    s.set_palette(dati()["palette"].tolist())
    return s


def ritratto(i, modo, t):
    n = len(dati()[f"{modo}{i}"])
    return foto(i, modo, int(t * 6) % n)


def tempo(t):
    return f"{t // 1200}:{t // 20 % 60:02}.{t % 20 * 5:02}"


def txt(s, x, y, t, c=0xE2ECFF, n=10):
    a = font(n, True).render(t, False, pg.Color((c << 8) | 255))
    s.blit(a, (x, y))
    return x + a.get_width()


class Radio:
    def __init__(self):
        self.id = 0
        self.obiettivo = 0
        self.tattica = None
        self.spinta = 0
        self.tick = -1
        self.chiave = None

    def aggiorna(self, chiave, i, t, hz, b, r, modelli=("COUN", "COUN")):
        if i not in range(1, 7) or len(r) != 208:
            self.id = 0
            return
        if self.id != i or self.chiave != chiave or t < self.tick:
            self.id = i
            self.chiave = chiave
            self.tick = -1
            self.evento = 3
            self.inizio = t
            self.radar = Radar()
            self.contatto = False
            self.esito = 0
            self.firma = False
        if self.tick == t:
            return
        interruzione = t - self.tick > hz / 4
        if self.tick < 0 or interruzione:
            self.salti = (Salto(), Salto())
        for cronometro, auto in zip(self.salti, (b, r)):
            cronometro.aggiorna(auto, t, hz)
        passaggio = self.radar.aggiorna(b, r, modelli, interruzione)
        self.tick = t
        self.hz = hz
        self.vel = r[43]
        self.pedale = 2 if r[188] else 1 if r[189] else 0
        urto = bool(b[200] or r[200])
        nuovo = None
        if r[201] in (1, 2, 3) and not self.esito:
            nuovo = {1: 8, 2: 10, 3: 7}[r[201]]
            self.esito = r[201]
        elif not self.esito and urto and not self.contatto:
            nuovo = 4
        elif not self.esito and passaggio:
            nuovo = 5 if passaggio > 0 else 6
        elif (
            not self.esito
            and not self.firma
            and t - self.inizio > hz * 4
            and self.vel > 25
        ):
            # Una battuta per gara, solo durante la manovra caratteristica.
            if (
                False,
                self.pedale == 2,
                not any(r[194:198]),
                abs(unpack_from("<h", r, 32)[0]) >= 16,
                self.vel >= 110 and self.pedale == 1,
                self.radar.fianco and abs(self.radar.z) < 65,
                self.vel >= 130,
            )[i]:
                nuovo = 9
                self.firma = True
        if nuovo:
            self.inizio = t
            self.evento = nuovo
        self.contatto = urto

    def fascia(self, base, it):
        i = self.id
        if not i:
            return base
        w, h = base.get_size()
        s = pg.Surface((w, h + 44))
        s.fill(0x0A1021)
        s.blit(base, (0, 0))
        col = ACCENTI[i]
        self.salti[0].disegna(
            s, 4, self.tick, self.hz, it, 0x57DBFF, "TU" if it else "YOU", txt
        )
        self.salti[1].disegna(s, 190, self.tick, self.hz, it, col, NOMI[i].upper(), txt)
        pg.draw.line(s, col, (0, h), (w - 1, h))
        age = (self.tick - self.inizio) / self.hz
        msg = self.evento if age < 3.2 else 0
        modo = "LOSE" if msg in (4, 6, 8, 10) or (msg == 9 and i < 3) else "WIN"
        if msg:
            s.blit(ritratto(i, modo, age), (2, h + 2))
        else:
            s.blit(pg.transform.scale(foto(i), (40, 40)), (12, h + 2))
        txt(s, 69, h + 4, NOMI[i].upper(), col, 11)
        txt(s, 69, h + 23, voce(i, msg, it), 0xFFFFFF, 10)
        if self.obiettivo:
            txt(
                s,
                w - 237,
                h + 5,
                ("OBIETTIVO" if it else "TARGET") + f" {self.obiettivo:3} MPH",
                0x8AC2DB,
                9,
            )
        if self.tattica is not None and w >= 510:
            from ritmo import VOCI

            txt(s, w - 237, h + 23, VOCI[self.tattica][not it], col, 9)
        txt(s, w - 132, h + 4, f"{self.vel:3} MPH", col, 10)
        ped = (("RILASCIO", "GAS", "FRENO") if it else ("COAST", "GAS", "BRAKE"))[
            self.pedale
        ]
        txt(s, w - 132, h + 23, ped, 0xFF8797 if self.pedale == 2 else 0x8AC2DB, 9)
        self.radar.disegna(
            s.subsurface((w - 78, h + 2, 76, 41)), col, self.tick, self.hz, it, txt
        )
        return s


class Scuderia:
    def __init__(self, it, id=1):
        self.it = it
        self.i = id if 1 <= id <= 6 else 1
        self.tick = 0.0
        self.t = 0.0
        self.vel = 10
        self.play = True
        self.tracce = [dati()[f"t{j}"] for j in range(1, 7)]
        self.max = max(map(len, self.tracce))
        xy = np.concatenate([a[:, :2] for a in self.tracce])
        centro = (xy.max(0) + xy.min(0)) / 2
        self.linee = [
            np.rint(
                (a[:, :2] - centro) * [1, -1] * 126 / np.ptp(xy, axis=0).max()
                + [315, 121]
            ).astype(int)
            for a in self.tracce
        ]
        self.sfondo = pg.Surface((400, 240), depth=8)
        palette = dati()["palette"].tolist()
        for j, c in enumerate(
            ACCENTI
            + [
                0x080E20,
                0x111F39,
                0xE2ECFF,
                0x8AC2DB,
                0x101A31,
                0x344964,
                0x15233C,
                0xFF8797,
                0xFFFFFF,
            ]
        ):
            palette[240 + j] = list(c.to_bytes(3, "big"))
        self.sfondo.set_palette(palette)

        self.sfondo.fill(247)
        for y in range(34, 205, 9):
            pg.draw.line(self.sfondo, 251, (238, y), (395, y))
        for x in range(240, 397, 9):
            pg.draw.line(self.sfondo, 251, (x, 34), (x, 204))
        for c, width in ((252, 5), (253, 3)):
            for l in self.linee:
                pg.draw.lines(self.sfondo, c, False, l[::5].tolist(), width)
        self.sfondo.fill(248, (0, 0, 400, 27))
        self.sfondo.fill(248, (0, 210, 400, 30))
        txt(self.sfondo, 8, 6, "AVVERSARI" if it else "OPPONENTS", 0xE2ECFF, 12)
        txt(self.sfondo, 248, 8, "DEFAULT  /  COUNTACH", 0x8AC2DB, 10)
        txt(
            self.sfondo,
            7,
            212,
            "← → Pilota   SPAZIO Pausa   ↑ ↓ Velocità   R Riparti   ESC"
            if it
            else "← → Driver   SPACE Pause    ↑ ↓ Speed      R Restart   ESC",
            0xE2ECFF,
            10,
        )
        txt(
            self.sfondo,
            7,
            225,
            "Prova a percorso fisso    •    Scegli il rivale nel menu di gara"
            if it
            else "Fixed route test    •    Select your opponent in the race menu",
            0x8AC2DB,
            9,
        )

    def tasto(self, k):
        if k in (pg.K_RIGHT, pg.K_TAB, pg.K_LEFT):
            self.i = (self.i - 1 + (-1 if k == pg.K_LEFT else 1)) % 6 + 1
        if pg.K_1 <= k <= pg.K_6:
            self.i = k - pg.K_1 + 1
        if k == pg.K_SPACE:
            self.play = not self.play
        if k == pg.K_r:
            self.tick = 0
            self.play = True
        if k in (pg.K_UP, pg.K_DOWN):
            v = [1, 2, 5, 10, 20]
            self.vel = v[
                max(0, min(4, v.index(self.vel) + (1 if k == pg.K_UP else -1)))
            ]

    def frame(self, dt):
        self.t += dt
        if self.play:
            self.tick = (self.tick + dt * 20 * self.vel) % (self.max + 30 * self.vel)
        i = self.i
        it = self.it
        c = ACCENTI[i]
        s = self.sfondo.copy()
        t = int(self.tick)
        a = self.tracce[i - 1]
        pos = min(t, len(a) - 1)
        for j in range(1, 7):
            x = 84 + 23 * j
            if j == i:
                pg.draw.rect(s, 255, (x - 2, 4, 20, 19))
            pg.draw.rect(s, 240 + j, (x, 6, 16, 15))
            txt(s, x + 5, 7, str(j), 0x080E20, 10)
        pg.draw.rect(s, 240 + i, (7, 34, 80, 83))
        s.blit(foto(i), (9, 36))
        txt(s, 94, 35, NOMI[i].upper(), c, 13)
        txt(s, 94, 54, voce(i, 0, it), 0xFFFFFF, 10)
        txt(s, 94, 75, "TEMPO" if it else "TIME", 0x8AC2DB, 9)
        txt(s, 94, 88, tempo(len(a)), c, 12)
        txt(s, 170, 75, "PUNTA" if it else "PEAK", 0x8AC2DB, 9)
        txt(s, 170, 88, f"{a[:, 2].max()} MPH", 0xE2ECFF, 11)
        txt(s, 8, 122, voce(i, 1, it), 0xE2ECFF, 10)
        txt(s, 8, 135, voce(i, 2, it), 0xE2ECFF, 10)
        pg.draw.rect(s, 248, (8, 155, 220, 49))
        for y in [168, 180, 192]:
            pg.draw.line(s, 252, (8, y), (227, y))
        pts = [
            (x + 8, 201 - int(v) * 37 // 160)
            for x, v in enumerate(a[np.linspace(0, len(a) - 1, 220, dtype=int), 2])
        ]
        pg.draw.lines(s, 240 + i, False, pts)
        x = 8 + pos * 219 // (len(a) - 1)
        pg.draw.line(s, 255, (x, 155), (x, 203))
        txt(s, 12, 155, "MPH", 0x8AC2DB, 8)
        txt(s, 239, 34, tempo(min(t, self.max)), 0xFFFFFF, 11)
        txt(s, 359, 35, f"{self.vel}x" if self.play else "II", c, 10)
        l = self.linee[i - 1]
        if pos > 0:
            pg.draw.lines(s, 240 + i, False, l[max(0, pos - 80) : pos + 1].tolist(), 2)
        for j in [k for k in range(1, 7) if k != i] + [i]:
            line = self.linee[j - 1]
            pt = line[min(t, len(line) - 1)]
            if j == i:
                pg.draw.circle(s, 255, pt, 5)
            pg.draw.circle(s, 247, pt, 4 if j == i else 3)
            pg.draw.circle(s, 240 + j, pt, 3 if j == i else 2)
        txt(s, 241, 191, f"{a[pos, 2]:3} MPH", c, 10)
        fase = (
            ("ARRIVO" if it else "FINISH")
            if t >= len(a)
            else ("FRENO" if it else "BRAKE")
            if a[pos, 3]
            else ("GAS" if it else "THROTTLE")
            if a[pos, 4]
            else ("RILASCIO" if it else "COAST")
        )
        txt(s, 334, 191, fase, 0xFF8797 if a[pos, 3] else 0xE2ECFF, 10)
        return s
