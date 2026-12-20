"""Registro delle gare, rivalità e garage VGA."""

from math import sin
from functools import lru_cache
import pygame as pg
from scena import canvas, rect, line, poly
from bacheca import scritta, scacchi
from medaglie import icona
from traguardi import SCHEDE as TROFEI, AUTO, NOMI, PILOTI
from coppa import RITMO, tempi, PUNTI, CALENDARIO
from meteo import CLIMA
from storico import base, tempo
from piloti import foto
from atlante import render3d, VERNICI, PAL

COLORI = (
    "Corallo/Coral",
    "Ambra/Amber",
    "Oceano/Ocean",
    "Laguna/Lagoon",
    "Viola/Violet",
    "Argento/Silver",
    "Rubino/Ruby",
    "Lime/Lime",
)
MOTIVI = (
    "Originale/Original",
    "Doppia banda/Twin stripes",
    "Diagonale/Diagonal",
    "Scacchi/Chequered",
    "Onde/Waves",
    "Freccia/Arrow",
    "Tigre/Tiger",
    "Croce/Cross",
)
SCHEDE = (
    "Garage/Garage",
    "Pilota/Driver",
    "Record/Records",
    "Rivali/Rivals",
    "Coppa/Cup",
    "Tour/Tour",
    "Assetto/Setup",
)
ORDINE = (0, 1, 2, 3, 6, 5, 4)
RAMPE = VERNICI + [10]


def tr(s, it):
    return s.split("/")[not it]


@lru_cache(1)
def officina():
    s = canvas((260, 145))
    s.fill(4)
    for i, r in enumerate(RAMPE):
        for j in range(8):
            s.set_palette_at(112 + i * 8 + j, PAL[r * 8 + j])
    for y in range(96):
        rect(s, 11 + y // 7, 0, y, 260, 1)
    for x in range(0, 261, 26):
        line(s, 4, x, 7, x, 95)
        line(s, 24, x + 1, 7, x + 1, 95)
    for x in (4, 53, 191, 240):
        rect(s, 2, x, 0, 16, 101)
        rect(s, 17, x + 2, 1, 11, 96)
        for y in range(8, 95, 13):
            line(s, 7, x + 2, y, x + 12, y + 11)
        rect(s, 215, x + 3, 27, 3, 44)
        rect(s, 249, x + 3, 28, 1, 42)
        for j in range(3):
            poly(
                s,
                98,
                (x + 2, 78 + j * 6),
                (x + 6, 78 + j * 6),
                (x + 13, 74 + j * 6),
                (x + 9, 74 + j * 6),
            )
    for j in range(72):
        rect(s, 27 + j, 72, 17 + j, 116, 1)
    for y in range(34):
        dx = round((17**2 - (y - 17) ** 2) ** 0.5)
        if y < 15 or y % 4 != 0:
            rect(s, 111 - y // 2, 132 - dx, 40 + y, 2 * dx, 1)
    for i in range(23):
        x = 72 + i * 5
        y = 73 - (i * 37 % 16)
        rect(s, 17, x, y, 5, 17 + 73 - y)
        if i % 2:
            rect(s, 79, x + 1, y + 3, 2, 1)
    for j in range(4):
        rect(s, 5, 72, 18 + 4 * j, 116, 2)
    for i in range(5):
        rect(s, 9, 0, 2 + i * 3, 260, 1)
    for x in (10, 99, 188):
        rect(s, 3, x, 7, 62, 7)
        rect(s, 220, x + 2, 8, 58, 4)
        rect(s, 254, x + 4, 9, 54, 2)
    rect(s, 4, 0, 93, 260, 5)
    for y in range(98, 145):
        rect(s, 21 - (y - 98) // 3, 0, y, 260, 1)
    for x in range(-130, 400, 24):
        line(s, 6, 130 + (x - 130) // 3, 98, x, 144)
    for y in (101, 107, 117, 131):
        line(s, 9, 0, y, 259, y)
    for w, h, y, c in (
        (232, 39, 103, 3),
        (232, 37, 100, 214),
        (232, 36, 98, 8),
        (222, 33, 99, 28),
        (220, 31, 100, 14),
        (196, 21, 106, 5),
    ):
        pg.draw.ellipse(s, c, ((260 - w) // 2, y, w, h))
    return s


class Carriera:
    def __init__(self, p):
        self.p = p
        self.d = p.registro.s
        self.tab = 0
        self.opzione = 0
        self.anteprima = None
        self.secondi = 0
        self.pagina = 0
        self.manche = 0
        self.timer = 0
        self.messaggio = None
        self.indice = AUTO.index("COUN")
        self.pil = 1
        self.filtro = 0
        self.scheda_auto = 0
        self.riga = 0
        self.recenti = False
        self.angolo = 1.0
        self.ferma = False

    def elenco(self):
        rr = (
            self.d["ultime"]
            if self.recenti
            else sorted(
                self.d["record"].values(),
                key=lambda r: (r["pista"], r["id"], r["tempo"]),
            )
        )
        return [r for r in rr if not self.filtro or r["auto"] == AUTO[self.filtro - 1]]

    def tasto(self, k):
        if k in (pg.K_TAB, pg.K_PAGEUP, pg.K_PAGEDOWN):
            self.tab = ORDINE[
                (ORDINE.index(self.tab) + (-1 if k == pg.K_PAGEUP else 1)) % len(SCHEDE)
            ]
            self.pagina = self.manche = 0
            return
        dx = int(k == pg.K_RIGHT) - int(k == pg.K_LEFT)
        dy = int(k == pg.K_DOWN) - int(k == pg.K_UP)
        ok = k in (pg.K_RETURN, pg.K_KP_ENTER, pg.K_SPACE)
        if self.tab == 0:
            self.indice = (self.indice + dx) % len(AUTO)
            car = AUTO[self.indice]
            m, c = divmod(self.d["livree"].get(car, base(car)), 8)
            if k == pg.K_r:
                self.ferma = not self.ferma
            if not (dy or ok or k == pg.K_x):
                return
            self.d["livree"][car] = (
                base(car)
                if k == pg.K_x
                else ((m + ok) % len(MOTIVI)) * 8 + (c + dy) % 8
            )
        elif self.tab == 1:
            if dy:
                self.scheda_auto = (self.scheda_auto + dy) % (1 + len(AUTO))
                return
            ids = [-1] + list(map(int, self.p.dati["premi"]))
            j = ids.index(self.d["distintivo"])
            if not (dx or dy or ok or k == pg.K_x):
                return
            self.d["distintivo"] = (
                -1 if k == pg.K_x else ids[(j + dx + dy + ok) % len(ids)]
            )
        elif self.tab == 2:
            if ok:
                self.recenti = not self.recenti
            self.filtro = (self.filtro + dx) % 12
            self.riga = 0 if dx or ok else (self.riga + dy) % max(1, len(self.elenco()))
            return
        elif self.tab == 6:
            self.opzione = (self.opzione + dy) % 5
            if not (dx or ok or k == pg.K_x):
                return
            key, lung, inizio = (
                ("meteo", len(CLIMA), 0),
                ("mescola", 3, 0),
                ("abbaglianti", 2, False),
                ("lampi", 2, True),
                ("adattivi", 2, False),
            )[self.opzione]
            dati = self.p.dati
            dati[key] = (
                inizio if k == pg.K_x else type(inizio)((dati[key] + (dx or 1)) % lung)
            )
        elif self.tab in (4, 5):
            c, altra = (
                (self.p.tour, self.p.coppa)
                if self.tab == 5
                else (self.p.coppa, self.p.tour)
            )
            if self.tab == 5 and k == pg.K_r:
                self.p.dati["meteo"] = (self.p.dati["meteo"] + 1) % len(CLIMA)
                self.p.sporco = True
                self.p.salva()
                return
            if k == pg.K_x:
                gare = c.s["archivio"][-self.pagina] if self.pagina else c.s["gare"]
                self.manche = (self.manche + 1) % (len(gare) + 1)
                return
            if dy:
                self.manche = 0
                self.pagina = (self.pagina + dy) % (1 + len(c.s["archivio"]))
                return
            if self.pagina:
                return
            if dx:
                c.s["ombra"] = (c.s["ombra"] + dx) % 7
            elif ok:
                self.manche = 0
                if altra.corre:
                    return
                altra.s["attiva"] = False
                c.azione()
            else:
                return
        else:
            self.pil = (self.pil - 1 + dx + dy) % 6 + 1
            return
        self.p.sporco = True
        self.p.salva()

    def frame(self, dt, it):
        s = canvas((400, 240))
        s.fill(2)

        def txt(label, x, y, c=250, n=10, w=380):
            scritta(s, str(label), x, y, c, n, False, w)

        scacchi(s, 9, 7, 6)
        txt(tr("SCUDERIA/RACING CLUB", it), 42, 4, 109, 14)
        txt("PG↑↓   LB RB", 313, 7, 221, 10)
        for j, tab in enumerate(ORDINE):
            name = SCHEDE[tab]
            rect(s, 106 if tab == self.tab else 16, 9 + 55 * j, 25, 53, 17)
            scritta(
                s,
                tr(name, it).upper(),
                35 + 55 * j,
                27,
                3 if tab == self.tab else 240,
                11,
                True,
            )
        badge = self.d["distintivo"]
        if self.tab == 0:
            car = AUTO[self.indice]
            livrea = self.d["livree"].get(car, base(car))
            m, c = divmod(livrea, 8)
            if not self.ferma:
                self.angolo = (self.angolo + dt * 0.43) % 6.283185
            sala = officina().copy()
            pic = render3d(
                car + ":0", (234, 123), self.angolo, 0.215, 0, paint=livrea, spin=0
            )
            sala.blit(pic, (13, 21))
            if badge >= 0:
                sala.blit(icona(badge), (219, 16))
            s.set_palette(sala.get_palette())
            s.blit(sala, (9, 48))
            rect(s, 8, 272, 48, 119, 145)
            txt(f"{self.indice + 1:02d} / 11    {car}", 279, 53, 220, 10)
            txt(NOMI[car], 279, 70, 254, 11, 107)
            for i in range(8):
                x = 279 + (i % 4) * 27
                y = 91 + (i // 4) * 17
                rect(s, 110 if i == c else 25, x, y, 24, 15)
                for j in range(5):
                    rect(s, 112 + 8 * i + 7 - j, x + 2, y + 2 + j * 2, 20, 2)
            txt(tr(COLORI[c], it), 279, 126, 109, 11)
            txt(tr(MOTIVI[m], it), 279, 143, 247, 10)
            line(s, 25, 278, 160, 383, 160)
            a = self.d["auto"].get(car, {})
            txt(f"{a.get('punta', 0)} MPH", 279, 168, 218, 12)
            footer = tr(
                "← → Auto   ↑ ↓ Tinta   A Livrea   X Ripristina/← → Car   ↑ ↓ Paint   A Livery   X Reset",
                it,
            )
        elif self.tab == 1:
            modello = AUTO[self.scheda_auto - 1] if self.scheda_auto else None
            a = (
                ([self.d["auto"][modello]] if modello in self.d["auto"] else [])
                if modello
                else list(self.d["auto"].values())
            )
            totale = lambda k: sum(v[k] for v in a)
            premi = self.p.dati["premi"]
            rect(s, 13, 9, 49, 121, 144)
            if badge >= 0:
                s.blit(pg.transform.scale(icona(badge), (78, 78)), (30, 58))
            else:
                scacchi(s, 39, 88, 15)
                scritta(s, "STUNTS", 69, 60, 106, 15, True)
            scritta(s, f"{len(premi)} / {len(TROFEI)}", 69, 140, 109, 13, True)
            scritta(s, tr("TROFEI/AWARDS", it), 69, 159, 230, 9, True)
            vals = [
                ("Partenze/Starts", totale("partenze")),
                ("Arrivi registrati/Recorded finishes", totale("arrivi")),
                ("Gare pulite/Clean runs", totale("pulite")),
                (
                    "Incidenti e immersioni/Crashes and swims",
                    totale("incidenti") + totale("acqua"),
                ),
                (
                    "Punta massima/Top speed",
                    str(max((v["punta"] for v in a), default=0)) + " MPH",
                ),
                ("Salti completati/Jumps landed", totale("salti")),
                ("Miglia totali/Total miles", f"{self.p.dati['miglia']:.2f}"),
                ("Tempo in volo/Air time", f"{self.p.dati['aria']:.1f} s"),
            ]
            if modello:
                vals[-2:] = [
                    ("Incidenti/Crashes", totale("incidenti")),
                    ("Immersioni/Swims", totale("acqua")),
                ]
                vals[3] = (
                    "Arrivi su partenze/Finish rate",
                    f"{100 * totale('arrivi') / max(1, totale('partenze')):.0f}%",
                )
            scritta(s, modello or tr("TUTTE/ALL", it), 69, 178, 221, 10, True)
            for j, (k, v) in enumerate(vals):
                y = 49 + 18 * j
                rect(s, 11 if j % 2 else 16, 136, y, 255, 17)
                txt(tr(k, it), 143, y + 2, 244, 10)
                txt(v, 323, y + 2, 221, 11, 65)
            footer = tr(
                "↑ ↓ Auto   ← → Trofeo in garage   X Rimuovi/↑ ↓ Car   ← → Garage trophy   X Remove",
                it,
            )
        elif self.tab == 2:
            rows = self.elenco()
            self.riga = min(self.riga, max(0, len(rows) - 1))
            txt(
                tr("ULTIME 20/LAST 20", it)
                if self.recenti
                else tr("PERSONALI/BEST TIMES", it),
                10,
                49,
                109,
                11,
            )
            txt(
                AUTO[self.filtro - 1] if self.filtro else tr("TUTTE/ALL", it),
                150,
                49,
                221,
                11,
            )
            txt(f"{self.riga + 1 if rows else 0} / {len(rows)}", 322, 49, 247, 10, 66)
            for x, label in zip(
                (14, 105, 182, 285, 347),
                ("PISTA/TRACK", "AUTO/CAR", "TEMPO/TIME", "EXTRA/EXTRA", "MPH/MPH"),
            ):
                txt(tr(label, it), x, 67, 228, 9)
            if not rows:
                scritta(
                    s,
                    tr("Nessun arrivo registrato/No finishes recorded", it),
                    200,
                    118,
                    228,
                    11,
                    True,
                )
            for j, r in enumerate(rows[self.riga // 6 * 6 :][:6]):
                y = 80 + 16 * j
                sel = j == self.riga % 6
                rect(s, 26 if sel else 10 + j % 2 * 4, 9, y, 382, 15)
                for x, v in zip(
                    (14, 105, 182, 285, 347),
                    (
                        r["pista"],
                        r["auto"],
                        tempo(r["tempo"]),
                        f"+{r['extra'] / 120:g}",
                        r["punta"],
                    ),
                ):
                    txt(v, x, y + 1, 109 if sel else 248, 10)
            if rows:
                r = rows[self.riga]
                txt(
                    f"{r['data']}    {r['id'][:8].upper()}    "
                    + (PILOTI[r["rivale"]] or "SOLO"),
                    10,
                    181,
                    218,
                    10,
                )
            footer = tr(
                "↑ ↓ Riga   ← → Auto   A Record o ultime gare/↑ ↓ Row   ← → Car   A Records or recent races",
                it,
            )
        elif self.tab == 6:
            footer = self.setup(s, dt, it, txt)
        elif self.tab in (4, 5):
            footer = self.campionato(s, it, txt)
        else:
            pil = self.pil
            r = self.d["rivali"].get(str(pil), {})
            rect(s, 13, 9, 48, 120, 145)
            s.blit(pg.transform.scale(foto(pil), (106, 99)), (16, 54))
            scritta(s, PILOTI[pil], 69, 161, 109, 11, True, 117)
            scritta(s, f"{pil} / 6", 69, 178, 230, 9, True)
            for j, k in enumerate(
                ("partenze", "vittorie", "sconfitte", "pari", "sorpassi", "contatti")
            ):
                y = 49 + 24 * j
                rect(s, 10 if j % 2 else 16, 137, y, 254, 22)
                txt(
                    tr(
                        (
                            "Duelli/Duels",
                            "Vittorie/Wins",
                            "Sconfitte/Losses",
                            "Pareggi/Draws",
                            "Sorpassi/Overtakes",
                            "Contatti/Contacts",
                        )[j],
                        it,
                    ),
                    145,
                    y + 4,
                    246,
                    11,
                )
                txt(r.get(k, 0), 333, y + 3, 221, 12, 53)
            tour = self.p.tour.s
            esiti = [
                posti
                for pagina, gare in enumerate(
                    [tour["gare"], *reversed(tour["archivio"])]
                )
                for _, posti in self.p.tour.classifica(gare, pagina)[3][1:]
            ]
            vinte = sum(0 < p[0] < p[pil] for p in esiti)
            perse = sum(p[0] == 0 or p[0] > p[pil] for p in esiti)
            footer = (
                tr("← → Avversario   Tour  V-P-S/← → Rival   Tour  W-D-L", it)
                + f"   {vinte} - {len(esiti) - vinte - perse} - {perse}"
            )
        line(s, 26, 10, 199, 389, 199)
        txt(footer, 10, 203, 220, 10)
        txt(
            tr(
                "INVIO=A   ESC=B   T=Y Trofei/ENTER=A   ESC=B   T=Y Awards",
                it,
            )
            + (tr("   R=RS Rotazione/   R=RS Rotation", it) if self.tab == 0 else "")
            + (
                tr("   R=RS Libera /   R=RS Free ", it)
                + CLIMA[self.p.dati["meteo"]][not it]
                if self.tab == 5
                else ""
            )
            if not self.p.errore
            else tr("Salvataggio non disponibile/Saving unavailable", it),
            10,
            221,
            240 if not self.p.errore else 187,
            9,
        )
        return s

    def campionato(self, s, it, txt):
        tour = self.tab == 5
        c = self.p.tour if tour else self.p.coppa
        d = c.s
        i = d["ombra"]
        n = len(d["archivio"]) + 1 - self.pagina
        gare = d["archivio"][-self.pagina] if self.pagina else d["gare"]
        livelli, punti, ordine, ris = c.classifica(gare, self.pagina)
        fine = len(gare) == 3
        fase = (self.manche - 1 if self.manche else min(2, len(gare))) if tour else 0
        if tour:
            nome, car, _, clima = CALENDARIO[fase]
            txt(f"TOUR {n:02d}", 10, 47, 109, 12)
            txt(
                f"{('Q', '1', '2')[fase]}  {nome}  {'QUATTRO' if car == 'AUDI' else 'COUNTACH'}  SOLO  {CLIMA[clima][not it].upper()}",
                82,
                48,
                222,
                10,
                258,
            )
        else:
            txt(tr("COPPA GT/GT CUP", it) + f"  {n:02d}", 10, 47, 109, 12)
            txt("DEFAULT   •   COUNTACH   •   SOLO", 119, 48, 222, 10)
        txt(f"{len(gare)} / 3", 348, 48, 248, 10)
        rect(s, 14, 9, 65, 112, 129)
        pil = i or ordine[0] or 1
        if fine:
            pil = ordine[0]
        if pil:
            s.blit(pg.transform.scale(foto(pil), (68, 64)), (31, 68))
        else:
            scacchi(s, 27, 84, 19)
            scritta(s, "GT", 65, 97, 109, 22, True)
        nome = lambda j: PILOTI[j] if j else tr("TU/YOU", it)
        scritta(
            s,
            nome(pil) if i or fine else tr("Disattivato/Off", it),
            65,
            136,
            109,
            10,
            True,
            110,
        )
        scritta(
            s,
            tr("CAMPIONE/CHAMPION", it)
            if fine
            else tr(
                (
                    "F3 • Prudente/F3 • Cautious",
                    "F3 • Regolare/F3 • Steady",
                    "F3 • Attacco/F3 • Attack",
                )[1 + RITMO[i - 1][fase]],
                it,
            )
            if tour
            and fase
            and i
            and not self.manche
            and len(d["archivio"]) >= d["strategie"]
            else tr("FANTASMA F3/F3 GHOST", it),
            65,
            151,
            222,
            9,
            True,
        )
        if fine:
            info = tr("Piazzamento/Your place", it) + f"  {ordine.index(0) + 1}"
        elif i:
            info = tempo(
                ris[self.manche - 1][0][i]
                if self.manche
                else tempi(livelli, fase)[i - 1]
            )
        else:
            info = "—"
        scritta(s, info, 65, 171, 250, 11, True, 110)
        if 0 < self.manche <= len(ris):
            giro, posti = ris[self.manche - 1]
            for x, label in [
                (128, "#"),
                (147, tr("PILOTA/DRIVER", it)),
                (255, tr("TEMPO/TIME", it)),
                (341, tr("PT/PTS", it)),
            ]:
                txt(label, x, 65, 220, 9)
            for k, j in enumerate(sorted(range(7), key=lambda j: posti[j] or 8)):
                y = 79 + 15 * k
                rect(s, 26 if j == 0 else 8 + 4 * (k % 2), 126, y, 265, 14)
                col = 109 if not j else 248
                txt(posti[j] or "-", 129, y + 1, col, 9)
                txt(nome(j), 147, y + 1, col, 10, 105)
                txt(
                    tempo(giro[j]) if giro[j] else tr("RITIRO/DNF", it),
                    255,
                    y + 1,
                    col,
                    10,
                )
                txt(
                    (
                        int(posti[j] == 1)
                        if tour and self.manche == 1
                        else PUNTI[posti[j] - 1]
                    )
                    if posti[j]
                    else 0,
                    341,
                    y + 1,
                    col,
                    10,
                )
            txt(tr("MANCHE/ROUND", it) + f" {self.manche} / 3", 128, 185, 109, 9)
            return tr(
                "X Altri tempi e classifica   ↑ ↓ Archivio/X More times and standings   ↑ ↓ Archive",
                it,
            )
        for x, t in (
            (128, "#"),
            (147, tr("PILOTA/DRIVER", it)),
            (255, "Q" if tour else "1"),
            (276, "1" if tour else "2"),
            (297, "2" if tour else "3"),
            (317, tr("PT/PTS", it)),
            (350, tr("RITMO/PACE", it)),
        ):
            txt(t, x, 65, 220, 9)
        for k, j in enumerate(ordine):
            y = 79 + 15 * k
            rect(
                s,
                26 if j == 0 else (16 if j == i else 8 + 4 * (k % 2)),
                126,
                y,
                265,
                14,
            )
            col = 109 if not j else 248
            txt(k + 1 if gare else "-", 129, y + 1, col, 9)
            txt(nome(j), 147, y + 1, col, 10, 105)
            for x, (_, posti) in enumerate(ris):
                txt(
                    posti[j] or "×",
                    255 + x * 21,
                    y + 1,
                    109 if posti[j] == 1 else col,
                    10,
                )
            txt(punti[j], 317, y + 1, col, 10)
            if j:
                livello = (
                    livelli[j - 1]
                    if not fine
                    else c.classifica(gare[:-1], self.pagina)[0][j - 1]
                )
                for a in range(3):
                    rect(
                        s,
                        219 if a <= livello else 28,
                        353 + a * 10,
                        y + 8 - a * 2,
                        8,
                        3 + a * 2,
                    )
        rep = (
            sum(
                c.classifica(g, j + 1)[1][0]
                for j, g in enumerate(reversed(d["archivio"]))
            )
            + c.classifica(d["gare"])[1][0]
        )
        txt(f"REP {rep}" if self.pagina else f"{d['crediti']} CR", 128, 185, 109, 9)
        txt(
            tr("X Tempi delle manche/X Round times", it)
            if gare
            else tr("Punti/Points", it) + "  " + " ".join(map(str, PUNTI)),
            211,
            185,
            224,
            9,
        )
        if self.pagina:
            return tr(
                "↑ ↓ Archivio   Torna alla stagione attuale per giocare/↑ ↓ Archive   Return to current season to race",
                it,
            )
        azione = (
            "Nuova stagione/New season"
            if fine
            else "In gara/Racing"
            if c.corre
            else "Sospendi/Pause"
            if d["attiva"]
            else "Riprendi/Resume"
            if gare
            else "Iscriviti/Enter cup"
        )
        return (
            "A "
            + tr(azione, it)
            + "    "
            + tr("← → Fantasma/← → Ghost", it)
            + ("    " + tr("↑ ↓ Archivio/↑ ↓ Archive", it) if d["archivio"] else "")
            + ("    " + tr("ATTIVA/ACTIVE", it) if d["attiva"] else "")
        )

    def notifica(self, src, dt, it):
        c = self.p.tour if self.p.tour.avviso else self.p.coppa
        a = c.avviso
        if self.messaggio is not a:
            self.timer = 0
            self.messaggio = a
        out = src.convert(32)
        s = canvas((260, 37))
        s.fill(3)
        pg.draw.rect(s, 219, (0, 0, 260, 37), 1)
        scacchi(s, 6, 6, 6)
        titolo = tr("COPPA GT/GT CUP", it) + f"    {a[1]} / 3"
        if c.tour:
            titolo = (
                "TOUR   "
                + (
                    tr("Qualifica/Qualifying", it)
                    if a[1] == 1
                    else tr("Gara/Race", it) + f" {a[1] - 1}"
                )
                + "   "
                + CLIMA[a[1] - 1][not it]
            )
        if a[0] == "via":
            i = c.s["ombra"]
            desc = tr("Fantasma F3/F3 ghost", it) + "   " + (PILOTI[i] if i else "OFF")
        else:
            titolo += "    " + (f"P{a[2]}" if a[2] else tr("RITIRO/DNF", it))
            desc = tr("Classifica/Standings", it) + f"   P{a[4]}    {a[3]} PT"
        scritta(s, titolo, 38, 3, 109, 11)
        scritta(s, desc + f"   {c.s['crediti']} CR", 38, 19, 247, 10, False, 218)
        out.blit(s, ((out.get_width() - 260) // 2, 4))
        self.timer += dt
        if self.timer > (2 if a[0] == "via" else 4):
            c.avviso = None
        return out

    def setup(self, s, dt, it, txt):
        from inseguimento import Pista, ROOT
        from coppa import traccia

        if self.anteprima is None:
            self.anteprima = Pista((ROOT / "lingue/EN/DEFAULT.TRK").read_bytes())
        d = self.p.dati
        self.secondi = (self.secondi + dt) % 12
        t = int(self.secondi * 20)
        j = 208 * (130 + t)
        if d["meteo"] == 5:
            t *= 12
        b = traccia(2, 1)[j : j + 208]
        view = self.anteprima.frame(
            "COUN",
            b,
            t,
            20,
            orbit=0.29 * sin(self.secondi * 0.7),
            livrea=d["carriera"]["livree"].get("COUN", 0),
            meteo=d["meteo"],
            abbaglianti=d["abbaglianti"],
            lampi=d["lampi"],
        )
        s.blit(pg.transform.scale(view, (224, 140)), (9, 49))
        labels = (
            "Guida libera/Free driving",
            "Pneumatici/Tyres",
            "Proiettori/Headlights",
            "Lampi/Lightning",
            "Rivali • F6/Rivals • F6",
        )
        values = (
            CLIMA[d["meteo"]][not it],
            tr(("Stradali/Road", "Pioggia/Wet", "Sterrato/Gravel")[d["mescola"]], it),
            tr(
                "Abbaglianti/High beam"
                if d["abbaglianti"]
                else "Anabbaglianti/Low beam",
                it,
            ),
            "ON" if d["lampi"] else "OFF",
            tr("Adattivi/Adaptive", it)
            if d["adattivi"]
            else tr("Originali/Original", it),
        )
        for k, (label, value) in enumerate(zip(labels, values)):
            y = 48 + 29 * k
            rect(s, 25 if self.opzione == k else 12, 238, y, 153, 27)
            if self.opzione == k:
                rect(s, 106, 238, y, 3, 27)
            txt(tr(label, it), 246, y + 2, 221, 9)
            txt(value, 246, y + 12, 109 if self.opzione == k else 248, 12, 135)
        return tr(
            "↑ ↓ Scegli   ← → Cambia   X Ripristina voce/↑ ↓ Select   ← → Change   X Reset option",
            it,
        )
