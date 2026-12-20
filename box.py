"""Preventivo e regolazioni per la sosta in pista."""

import pygame as pg
from bacheca import scritta, scacchi
from scena import canvas, rect
from officina import modello
from scuderia import preventivo, deposito
from storico import base
from copy import copy

PREZZI = (110, 95, 125, 65)

CHIAVI = ("mescola", "taratura", "prese")


class Box:
    def __init__(self, p, d, car):
        self.p, self.d, self.car = p, d, car
        self.cup = next(
            (c for c in (p.coppa, p.tour) if c.corre and c.vettura is d), None
        )
        self.sel = 0
        self.mask = 31
        self.val = [p.dati[k] for k in CHIAVI]
        self.t = 0.0
        self.catalogo = False
        self.voce = 0
        self.kit = d.kit
        self.motivo, self.tinta = divmod(p.registro.s["livree"].get(car, base(car)), 8)

    def scorta(self):
        return bool(
            self.cup
            and self.d.kit & 8
            and self.lavori() & 1
            and self.d.stato_box()[0] > 0
        )

    def costo(self):
        return (
            preventivo(
                self.d,
                self.lavori() & (~1 if self.scorta() else 31),
                self.val[0] != self.p.dati["mescola"],
            )
            + sum(
                prezzo
                for j, prezzo in enumerate(PREZZI)
                if (self.kit & ~self.d.kit) & (1 << j)
            )
            if self.cup
            else 0
        )

    def lavori(self):
        return self.mask | int(self.val[0] != self.p.dati["mescola"])

    def tasto(self, k):
        if k == pg.K_ESCAPE:
            return True
        if k == pg.K_TAB:
            self.catalogo = not self.catalogo
            return False
        if self.catalogo and k != pg.K_F5:
            if k in (pg.K_UP, pg.K_DOWN):
                self.voce = (self.voce + (1 if k == pg.K_DOWN else -1)) % 7
            elif k in (pg.K_RETURN, pg.K_LEFT, pg.K_RIGHT):
                dv = -1 if k == pg.K_LEFT else 1
                if self.voce == 6:
                    self.catalogo = False
                elif self.voce == 5:
                    self.motivo = (self.motivo + dv) % 8
                elif self.voce == 4:
                    self.tinta = (self.tinta + dv) % 8
                elif (
                    self.cup
                    and not self.d.kit & (1 << self.voce)
                    or not self.cup
                    and self.voce < 3
                ):
                    self.kit ^= 1 << self.voce
            return False
        if k == pg.K_F5 or (k == pg.K_RETURN and self.sel == 8):
            mask = self.lavori()
            if not self.d.disponibile() or self.d.sosta:
                return False
            if self.cup:
                costo = self.costo()
                if costo > self.cup.s["crediti"]:
                    return False
                self.cup.s["crediti"] -= costo
            usa = self.scorta()
            self.d.kit = self.kit & (~8 if usa else 15)
            if self.cup:
                self.cup.s["parco"][self.car] = deposito(self.d)
            else:
                self.p.dati["ricambi"][self.car] = self.kit
            self.d.livrea = self.p.registro.s["livree"][self.car] = (
                self.motivo * 8 + self.tinta
            )
            self.p.dati.update(zip(CHIAVI, self.val))
            self.p.sporco = True
            self.p.salva()
            self.d.assistenza(mask)
            if self.cup:
                self.cup.in_lavorazione = True
            return True
        if k == pg.K_x:
            self.mask = 0 if self.mask else 31
        if k in (pg.K_UP, pg.K_DOWN):
            self.sel = (self.sel + (1 if k == pg.K_DOWN else -1)) % 9
        if k in (pg.K_LEFT, pg.K_RIGHT, pg.K_RETURN):
            if self.sel < 5:
                self.mask ^= 1 << self.sel
            elif self.sel < 8:
                i = self.sel - 5
                self.val[i] = (self.val[i] + (-1 if k == pg.K_LEFT else 1)) % 3
        return False

    def frame(self, dt, it):
        self.t += dt
        s = canvas((400, 240))
        s.fill(1)
        rect(s, 205, 0, 0, 400, 24)
        scacchi(s, 346, 6, 12)
        scritta(
            s,
            ("OFFICINA" if it else "PIT GARAGE") + "   /   " + self.car,
            9,
            4,
            106,
            13,
        )
        q = pg.Surface((148, 106))
        q.fill(0x12172E)
        for x in range(-150, 310, 16):
            pg.draw.line(q, 0x293655, (x, 106), (74, 33))
        for y in (58, 61, 65, 71, 79, 90, 104):
            pg.draw.line(q, 0x293655, (0, y), (147, y))
        anteprima = copy(self.d)
        anteprima.livrea = self.motivo * 8 + self.tinta
        modello(q, self.car, anteprima, 1.1 + self.t * 0.55)
        scritta(
            s,
            ("TAB/BACK  Ricambi" if it else "TAB/BACK  Parts")
            if not self.catalogo
            else ("TAB/BACK  Lavori" if it else "TAB/BACK  Service"),
            215,
            6,
            252,
            10,
        )
        s.blit(q, (5, 29))
        labels = (
            (
                "Gomme e cerchi",
                "Freni e sospensioni",
                "Motore e liquidi",
                "Telaio e carrozzeria",
                "Lavaggio",
                "Mescola",
                "Ammortizzatori",
                "Prese freni",
                "AVVIA LAVORI",
            )
            if it
            else (
                "Tyres and rims",
                "Brakes and springs",
                "Engine and fluids",
                "Chassis and body",
                "Car wash",
                "Compound",
                "Dampers",
                "Brake ducts",
                "START SERVICE",
            )
        )
        valori = (
            (
                ("Stradali", "Pioggia", "Sterrato"),
                ("Normali", "Morbidi", "Rigidi"),
                ("Normali", "Aperte", "Massime"),
            )
            if it
            else (
                ("Road", "Wet", "Gravel"),
                ("Normal", "Soft", "Firm"),
                ("Normal", "Open", "Wide"),
            )
        )
        stato = self.d.stato_box()
        for i, label in enumerate(labels):
            y = 29 + i * 19 + (5 if i >= 5 else 0) + (5 if i == 8 else 0)
            rect(s, 211 if i == self.sel else 202 if i == 8 else 9, 158, y, 237, 17)
            if i == self.sel:
                rect(s, 102, 158, y, 3, 17)
            scritta(s, label, 166, y + 2, 255 if i == self.sel else 247)
            if i < 5:
                v = min(100, round(stato[i]))
                c = 173 if v >= 60 else 99 if v >= 25 else 223
                rect(s, 1, 289, y + 6, 44, 5)
                rect(s, c, 289, y + 6, round(v * 0.44), 5)
                scritta(s, f"{v:3}%", 337, y + 2, 255)
                scritta(
                    s, "[X]" if self.lavori() & (1 << i) else "[ ]", 372, y + 2, 106
                )
            elif i < 8:
                scritta(
                    s, "< " + valori[i - 5][self.val[i - 5]] + " >", 301, y + 2, 106
                )
            else:
                scritta(s, "F5 / Y", 341, y + 2, 106)
        scritta(s, "INTERVENTI" if it else "SERVICE ITEMS", 9, 142, 222)
        scritta(s, f"{self.lavori().bit_count()} / 5", 113, 142, 106)
        note = (
            (
                "Barre = danno o usura",
                "Cambio mescola",
                "include il servizio gomme",
                "Meno smorzamento",
                "più escursione visibile",
                "Più aria ai dischi",
                "meno spinta in velocità",
                "Il tempo di gara scorre",
                "durante i lavori",
            )
            if it
            else (
                "Bars = damage or wear",
                "New compound",
                "includes tyre service",
                "Softer damping",
                "more visible travel",
                "More brake cooling",
                "less power at speed",
                "Race clock runs",
                "during service",
            )
        )
        j = max(0, 2 * self.sel - 9)
        for n, r in enumerate(note[j : j + (2 if j else 1)]):
            scritta(s, r, 9, 160 + n * 13, 245, 9)
        scritta(
            s,
            ("Telaio" if it else "Frame") + f"  {max(self.d.telaio):.0f}%",
            9,
            186,
            222,
            9,
        )
        if self.catalogo:
            self.ricambi(s, it)
        elif self.scorta():
            rect(s, 1, 7, 158, 148, 25)
            scritta(
                s, "Usa gomme di scorta" if it else "Use spare tyres", 9, 161, 109, 9
            )
        if self.cup:
            costo = self.costo()
            saldo = self.cup.s["crediti"]
            label = (
                ("Fondi insufficienti" if it else "Insufficient funds")
                if costo > saldo
                else ("Spesa" if it else "Cost")
            )
            scritta(
                s,
                f"{label}  {costo}/{saldo} CR",
                9,
                198,
                181 if costo > saldo else 108,
                9,
                False,
                143,
            )
        rect(s, 11, 0, 213, 400, 27)
        scritta(
            s,
            (
                "INVIO/A  Cambia    F5/Y  Conferma    ESC/B  Annulla"
                if it
                else "ENTER/A  Change    F5/Y  Confirm    ESC/B  Cancel"
            )
            if self.catalogo
            else "INVIO/A  Cambia    X  Tutti/nessuno    ESC/B  Annulla"
            if it
            else "ENTER/A  Change    X  All/none    ESC/B  Cancel",
            10,
            220,
            252,
            10,
        )
        return s

    def ricambi(self, s, it):
        from carriera import COLORI, MOTIVI, tr

        rect(s, 1, 155, 27, 245, 185)
        rect(s, 1, 4, 137, 150, 60)
        labels = (
            (
                "Dischi ventilati",
                "Radiatore maggiorato",
                "Sospensioni rinforzate",
                "Treno di scorta",
                "Vernice",
                "Livrea",
                "TORNA AI LAVORI",
            )
            if it
            else (
                "Vented discs",
                "Larger radiator",
                "Heavy duty suspension",
                "Spare tyre set",
                "Paint",
                "Livery",
                "BACK TO SERVICE",
            )
        )
        descr = (
            (
                ("Dissipano meglio", "il calore in frenata"),
                ("Il motore si raffredda", "più rapidamente"),
                ("Meno danni sui salti", "e negli urti"),
                ("Copre il prossimo", "servizio gomme"),
                ("Otto tinte", "per ogni modello"),
                ("Otto decorazioni", "sulla carrozzeria"),
                ("Le modifiche restano", "nel preventivo"),
            )
            if it
            else (
                ("Faster brake", "heat dissipation"),
                ("Faster engine", "cooling"),
                ("Less impact and", "landing damage"),
                ("Covers your next", "tyre service"),
                ("Eight colours", "for every model"),
                ("Eight designs", "on the bodywork"),
                ("Keep selections", "in the quote"),
            )
        )
        for j, label in enumerate(labels):
            y = 30 + j * 25
            rect(s, 211 if j == self.voce else 202 if j == 6 else 9, 158, y, 237, 21)
            if j == self.voce:
                rect(s, 102, 158, y, 3, 21)
            scritta(s, label, 165, y + 4, 252, 10, False, 134)
            if j < 4:
                if self.cup:
                    stato = (
                        ("Montato" if it else "Fitted")
                        if j != 3
                        else ("In uso" if self.scorta() else "Scorta")
                        if it
                        else ("In use" if self.scorta() else "Stored")
                    )
                    if not self.d.kit & (1 << j):
                        stato = (
                            "[X]" if self.kit & (1 << j) else "[ ]"
                        ) + f" {PREZZI[j]} CR"
                else:
                    stato = (
                        ("Solo gare" if it else "Cups only")
                        if j == 3
                        else "ON"
                        if self.kit & (1 << j)
                        else "OFF"
                    )
            elif j == 4:
                stato = tr(COLORI[self.tinta], it)
            elif j == 5:
                stato = tr(MOTIVI[self.motivo], it)
            else:
                stato = "TAB / BACK"
            scritta(s, stato, 305, y + 4, 106, 10, False, 87)
        scritta(s, "CATALOGO" if it else "CATALOGUE", 9, 140, 222, 10)
        for j, txt in enumerate(descr[self.voce]):
            scritta(s, txt, 9, 157 + j * 13, 250, 9)
        scritta(
            s,
            ("Acquisto stagionale" if it else "Season purchase")
            if self.cup
            else ("Guida libera" if it else "Free driving"),
            9,
            185,
            109,
            9,
        )
