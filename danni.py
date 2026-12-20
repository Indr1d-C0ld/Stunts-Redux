"""Simulazione supplementare a tempo di gara. Nessuna scrittura nella RAM DOS."""

from struct import unpack_from
from math import sin, cos, tau
import random
from forature import Olio, Coperture
from guasti import Circuiti, cedimento
from distacco import registra, oscillazione
from appoggi import TINTE
from cinematica import Cinematica
from frenata import Frenata, perdita as calo_freni
from abitacolo import dati as strumenti_auto
from functools import lru_cache


from aderenza import Battistrada
from contatti import posizione, urto_doppio, distribuzione, parete, ostacolo
import pygame as pg


@lru_cache(12)
def regime_massimo(auto):
    info = strumenti_auto().get(str(auto) + "_info")
    return int(info[-1]) if info is not None else 0


def limita(x):
    return min(100.0, max(0.0, x))


class Danni:
    def __init__(self):
        self.rivale = None
        self.circuiti = Circuiti()
        self.olio = Olio()
        self.coperture = Coperture()
        self.avversario = False
        self.impatto = None
        self.moto = Cinematica()
        self.frenata = Frenata()
        self.fase_freno = 0.0
        self.taglio_freno = False
        self.fase_ruote = 0.0
        self.battistrada = Battistrada()
        self.tick = -1
        self.hz = 20
        self.sosp = [0.0] * 4
        self.gomme = [0.0] * 4
        self.scocca = [0.0] * 4
        self.motore = self.radiatore = self.freni = self.vetro = 0.0
        self.calore = self.disci = 0.0
        self.colpi = []
        self.atterraggi = {}
        self.sorgenti = []
        self.persi = {}
        self.cerniere = {}
        self.kit = 0
        self.sfrega = [0.0] * 4
        self.telaio = [0.0] * 4
        self.interventi = 0
        self.eseguiti = 0
        self.frattura = -1
        self.ultimo_muro = -100
        self.fianco = 0
        self.oggetto = None
        self.incidente = None
        self.scenario = {}
        self.punto = None
        self.prima = None
        self.guida = False
        self.stato = 0
        self.vel = 0
        self.identita = None
        self.sosta = False
        self.picco = 0
        self.ultimo_picco = -1000
        self.scalata_fino = -1
        self.lavori = 31
        self.prese = 0
        self.secondi = 0.0
        self.avviso = -1

    def disponibile(self):
        return self.guida and self.vel == 0 and self.prima and all(self.prima[194:198])

    def assistenza(self, lavori=31):
        if self.sosta:
            self.sosta = False
        elif self.disponibile():
            self.lavori = lavori
            self.eseguiti = sum(
                1 << j
                for j, v in enumerate(self.stato_box())
                if v > 0 and lavori & (1 << j)
            )
            self.sosta = True
            self.secondi = 0.0
            self.avviso = -1
        else:
            self.avviso = self.tick + self.hz * 2

    def stato_box(self):
        return (
            max(
                *self.gomme,
                100 - min(self.coperture.pressione),
                *self.coperture.cerchio,
                100 * int(any(self.coperture.persa) or any(self.coperture.foro)),
            ),
            max(*self.sosp, self.freni, self.disci),
            max(
                self.radiatore,
                self.calore,
                self.motore,
                100 - min(self.circuiti.livelli),
            ),
            max(
                *self.scocca,
                *self.telaio,
                self.vetro,
                10 * int(bool(self.persi or self.cerniere)),
            ),
            self.moto.sporco,
        )

    def ripara(self, dt):
        self.secondi += dt
        if self.secondi < 1:
            return

        def scala(v, r):
            return max(0.0, v - dt * r)

        def riduci(k, r):
            setattr(self, k, scala(getattr(self, k), r))

        def gruppo(a, r):
            a[:] = [scala(x, r) for x in a]

        if self.lavori & 1:
            self.coperture.ripara(dt)
            gruppo(self.gomme, 15)
            self.battistrada.gradi = [24.0] * 4
            self.battistrada.calo = [0.0] * 4
        if self.lavori & 2:
            gruppo(self.sosp, 10)
            gruppo(self.moto.disco, 18)
            self.disci = max(self.moto.disco)
            riduci("freni", 11)
        if self.lavori & 4:
            self.circuiti.ripara(dt)
            for k, r in (("motore", 7), ("radiatore", 9), ("calore", 14)):
                riduci(k, r)
        if self.lavori & 8:
            self.cerniere.clear()
            gruppo(self.scocca, 6)
            gruppo(self.telaio, 4)
            riduci("vetro", 12)
            for coda in list(self.persi):
                if (
                    max(
                        self.scocca[j]
                        for j in ((0, 1), (2, 3), (0, 3), (1, 2), (0, 1))[coda]
                    )
                    <= 8
                ):
                    del self.persi[coda]
        if self.lavori & 16:
            self.moto.sporco = scala(self.moto.sporco, 32)
        if not any(
            v and self.lavori & (1 << i) for i, v in enumerate(self.stato_box())
        ):
            self.sosta = False
            self.interventi |= self.eseguiti

    def colpo(self, i, forza, tipo):
        if forza <= 0:
            return
        # Ordine MCGA: anteriore sinistra, destra, posteriore destra, sinistra.
        self.coperture.colpo(self, i, forza, tipo)
        atterraggio = tipo == "terra"
        self.telaio[i] = limita(
            self.telaio[i] + max(0, forza - (35 if atterraggio else 20)) * 0.8
        )
        self.sosp[i] = limita(
            self.sosp[i]
            + forza * (1 if atterraggio else 0.48) * (0.72 if self.kit & 4 else 1)
        )
        self.gomme[i] = limita(self.gomme[i] + forza * 0.37)
        self.scocca[i] = limita(self.scocca[i] + forza * (0.36 if atterraggio else 1))
        self.radiatore = limita(self.radiatore + forza * (0.21 if i < 2 else 0.025))
        self.motore = limita(self.motore + forza * (0.055 if atterraggio else 0.2))
        self.vetro = limita(self.vetro + max(0, forza - 8) * (0.65 if i < 2 else 0.28))
        self.colpi.append((self.tick, i, forza, tipo))
        self.colpi = self.colpi[-12:]

    def striscia(self, old, b, dt, elemento, contatto=None):
        x, z = contatto or parete(old, b, elemento)
        self.oggetto = elemento if contatto else None
        lato = 0 if abs(x) < 0.08 else (1 if x > 0 else -1)
        continuo = (
            self.tick - self.ultimo_muro <= self.hz * 0.20 and self.fianco == lato
        )
        self.fianco = lato
        self.ultimo_muro = self.tick
        self.punto = (x, z)
        if self.stato == 1:
            energia = min(110, 36 + old[45] * 0.73)
        elif continuo:
            energia = min(0.1, dt) * (0.9 + 0.16 * old[45])
        else:
            energia = min(32, 3 + old[45] * (0.12 + 0.22 * abs(z)))
        if contatto:
            # Una traccia per cella, separata dai ricambi della vettura.
            px, _, pz = unpack_from("<iii", old)
            cella = px // 65536 + 30 * (pz // 65536)
            if 0 <= px < 30 * 65536 and 0 <= pz < 30 * 65536:
                precedente = self.scenario.get(cella)
                somma = energia + (precedente[1] if precedente else 0)
                self.scenario[cella] = (
                    self.tick,
                    min(120, somma),
                    old,
                    x,
                    z,
                    elemento,
                    self.stato == 1,
                )
        pesi = distribuzione(x, z)
        ordine = sorted(range(4), key=pesi.__getitem__)
        for i in ordine:
            if pesi[i] > 0.0001:
                self.colpo(i, energia * pesi[i], "parete")
        self.sorgenti.append(
            (self.tick, ordine[-1], max(5, energia), "parete", b, self.punto)
        )

    def passo(
        self,
        t,
        hz,
        b,
        identita,
        guida,
        coppia=None,
        elemento=None,
        meteo=0,
        mescola=0,
        velo=1.0,
        taratura=0,
        prese=0,
    ):
        # b = 208 byte a partire da DS:8E76.
        if self.identita != identita or t < self.tick:
            self.__init__()
            self.identita = identita
        self.guida = guida and b[201] == 0
        self.battistrada.bagnato = meteo in (1, 4) and self.guida
        self.battistrada.temporale = meteo == 4 and self.guida
        self.battistrada.velo = velo
        self.moto.taratura = taratura if self.guida else 0
        self.prese = prese if self.guida else 0
        self.moto.prese = self.prese
        self.battistrada.mescola = mescola if self.guida else 0
        if t == self.tick:
            return
        self.olio.aggiorna(t, hz)
        urto = None
        if coppia and len(coppia[2]) == 208:
            nome, altro, r = coppia
            if self.rivale is None or self.rivale.identita != altro:
                self.rivale = Danni()
                self.rivale.identita = altro
                self.rivale.olio = self.olio
                self.rivale.avversario = True
            avv = self.rivale
            urto = urto_doppio(nome, b, self.prima, altro, r, avv.prima)
            if urto and avv.prima:
                # La risposta DOS sottrae velocità al primo mezzo elaborato.
                perdita = max(0, self.prima[43] - b[43], avv.prima[43] - r[43])
                urto = tuple((*lato, perdita) for lato in urto)
            avv._avanza(t, hz, r, altro, None, urto[1] if urto else None)
        self._avanza(t, hz, b, identita, elemento, urto[0] if urto else None)

    def _avanza(self, t, hz, b, identita, elemento, urto):
        dt = (t - self.tick) / hz if self.prima else 0
        self._simula(t, hz, b, identita, elemento, urto)
        auto = (
            identita[1]
            if isinstance(identita, tuple) and len(identita) > 1
            else identita
        )
        oscillazione(self, auto, dt)
        self.circuiti.passo(self, auto, dt)

    def _simula(self, t, hz, b, identita, elemento, urto):
        old = self.prima
        dt = (t - self.tick) / hz
        self.frenata.aggiorna(old, b, t, hz, t - self.tick)
        self.tick, self.hz, self.prima = t, hz, b
        self.vel = b[43]
        self.sorgenti = [e for e in self.sorgenti if t - e[0] < hz]
        self.stato = b[201]
        auto = (
            identita[1]
            if isinstance(identita, tuple) and len(identita) > 1
            else identita
        )
        self.coperture.passo(self, old, b, dt)
        self.moto.passo(auto, b, t, hz, self.sosp)
        if self.kit & 1 and 0 < dt <= 0.3:
            self.moto.disco[:] = [
                max(0, g - dt * (1 + self.vel * 0.017)) for g in self.moto.disco
            ]
        for j, k in enumerate(b[194:198]):
            compressione = max(0, self.moto.corsa[j]) / 0.095
            basso = (
                self.telaio[j] * 0.012
                + self.sosp[j] * 0.006
                + 0.38 * (1 - self.coperture.pressione[j] / 100)
            )
            spinta = max(self.moto.impulsi[j] / 58, compressione)
            self.sfrega[j] = (
                min(1, max(0, (basso + spinta - 0.8) * 2.1))
                if k == 1 and not b[201] and self.vel >= 25 and not self.sosta
                else 0
            )
        self.battistrada.aggiorna(self, auto, old, b, dt)
        self.moto.coperture = self.coperture
        self.fase_ruote = self.moto.fasi[0]
        self.disci = max(self.moto.disco)
        # Integra la perdita per passo: non dipende dal numero di letture del filtro.
        q = min(
            0.72,
            self.coperture.frenata
            + 0.105 * sum(self.battistrada.aqua)
            + 0.26 * max(self.battistrada.calo)
            + 0.004 * self.freni
            + calo_freni(self.moto.disco)
            + 0.002 * max(self.gomme),
        )
        self.fase_freno = (self.fase_freno + q) if old and 0 < dt <= 0.3 and q else 0.0
        self.taglio_freno = self.fase_freno >= 1.0
        if self.taglio_freno:
            self.fase_freno -= 1.0
        if old is None or dt > 0.3 or old[201]:
            self.scalata_fino = -1
            return
        if self.stato == 2:
            self.incidente = t
            self.sosta = False
            return
        if self.sosta:
            if self.vel or not self.guida or not all(b[194:198]):
                self.sosta = False
            else:
                self.ripara(dt)
                return
        vetro_precedente = self.vetro
        perdita = max(0, old[43] - self.vel)
        for i in range(4):
            contatto = b[194 + i]
            caduta = self.moto.impulsi[i]
            if caduta:
                self.atterraggi[i] = (t, contatto, caduta)
                if caduta > 35:
                    self.colpo(i, min(46, (caduta - 35) ** 2 * 0.017), "terra")
                else:
                    self.colpi.append((t, i, 1, "polvere"))
                    self.colpi = self.colpi[-12:]
                self.sorgenti.append((*self.colpi[-1], b, caduta))
            if contatto and self.vel > 45:
                sterzo = (
                    abs(
                        (
                            unpack_from("<h", b, 24)[0]
                            - unpack_from("<h", old, 24)[0]
                            + 512
                        )
                        % 1024
                        - 512
                    )
                    / dt
                )
                self.gomme[i] = limita(
                    self.gomme[i]
                    + dt
                    * (max(0, sterzo - 65) * 0.003 + (0.09 if contatto == 4 else 0))
                )
        contatto = (
            ostacolo(old, b, elemento, auto)
            if elemento is not None and not b[200]
            else None
        )
        if not urto and ((b[207] & 16 and not b[200]) or contatto):
            self.striscia(old, b, dt, elemento, contatto)
            if contatto and self.stato == 1:
                self.incidente = t
        elif urto or self.stato == 1 or (b[200] and not old[200]):
            self.punto, origine = urto[:2] if urto else (None, b)
            if urto:
                delta = posizione(origine)[0] - posizione(b)[0]
                self.impatto = (t, delta) if delta @ delta < 100**2 else None
            if urto and len(urto) == 3:
                perdita = urto[2]
            if urto and self.stato == 1:
                self.incidente = t
            lato = int(unpack_from("<h", old, 28)[0] > 0)
            forza = (
                min(95, 25 + old[43] * 0.72)
                if self.stato == 1
                else min(48, 9 + perdita * 1.6)
            )
            if self.punto is not None:
                pesi = distribuzione(*self.punto)
                lato = int(max(range(4), key=pesi.__getitem__))
                for i in sorted(range(4), key=pesi.__getitem__):
                    if pesi[i] > 0.00001:
                        self.colpo(i, float(forza * 1.59 * pesi[i]), "urto")
            else:
                self.colpo(1 - lato, forza * 0.59, "urto")
                self.colpo(lato, forza, "urto")
            self.sorgenti.append((t, lato, forza, "urto", origine, self.punto))
        registra(self, auto)
        if self.vetro > 5 and (
            vetro_precedente <= 5 or self.vetro - vetro_precedente >= 8
        ):
            self.frattura = t
        if self.stato:
            return
        # Calore residuo, dissipazione all'aria e usura permanente.
        rpm = unpack_from("<H", b, 34)[0]
        # Il limitatore DOS può oscillare di pochi giri. Il sovraccarico
        # meccanico aggiuntivo inizia oltre un margine del 5%.
        massimo = regime_massimo(auto)
        eccesso = max(0.0, rpm / massimo - 1) if massimo else 0.0
        if t - self.ultimo_picco > hz * 1.5:
            self.picco = 0
        if eccesso > 0:
            self.picco = max(self.picco, rpm)
            self.ultimo_picco = t
        # I salti e le discese possono spingere il motore oltre il limite.
        # Solo una scalata manuale con il retrotreno in appoggio apre la finestra.
        if b[204] or not b[192] or b[202] or eccesso <= 0.05:
            self.scalata_fino = -1
        elif (
            old[202] and unpack_from("<H", b, 48)[0] > unpack_from("<H", old, 48)[0] > 0
        ):
            self.scalata_fino = t + hz * 1.5
        carico = eccesso if t < self.scalata_fino else 0.0
        usura = min(18.0, 120.0 * max(0.0, carico - 0.05) ** 2)
        self.motore = limita(self.motore + dt * usura)
        self.freni = limita(self.freni + max(0, self.disci - 70) * dt * 0.011)
        acqua, olio = self.circuiti.livelli
        if rpm and olio < 40:
            self.motore = limita(
                self.motore + dt * (40 - olio) * 0.06 * min(1, rpm / 4500)
            )
        self.calore = limita(
            self.calore
            + dt
            * (
                min(11, rpm / 1170)
                + min(40.0, carico * 115)
                + self.radiatore * 0.052
                - (6 + self.vel * 0.04)
                * (1.26 if self.kit & 2 else 1)
                * (1 - self.radiatore * 0.003)
                * (0.12 + 0.0088 * acqua)
            )
        )
        self.motore = limita(self.motore + dt * max(0, self.calore - 78) * 0.11)

    def filtro(self, k):
        if not self.guida:
            return True
        if self.sosta and k in (273, 275, 276):
            return False
        if k == 273:
            taglio = (
                self.coperture.resistenza
                + 0.045
                * sum(a for a, _, _ in self.cerniere.values())
                * min(1, self.vel / 95)
                + 0.001 * max(self.telaio)
                + self.prese * 0.027 * min(1, self.vel / 90)
                + 0.007 * self.motore
                + (0.09 if 1 in self.persi and self.vel > 65 else 0)
                + 0.003 * max(self.gomme)
                + 0.005 * max(0, self.calore - 70)
            )
        elif k == 274:
            return not self.taglio_freno
        elif k in (275, 276):
            i = int(k == 275)
            taglio = (
                self.battistrada.taglio
                + 0.42 * self.battistrada.calo[i]
                + (0.0021 * self.telaio[i] + 0.0007 * self.telaio[3 - i])
                * min(1, self.vel / 65)
                + 0.21 * sum(self.battistrada.aqua[:2])
                + 0.06 * sum(self.battistrada.aqua[2:])
                + 0.13 * self.coperture.perdita(i)
                + 0.06 * self.coperture.perdita(3 - i)
                + 0.14 * cedimento(self.sosp[i])
                + 0.06 * cedimento(self.sosp[3 - i])
                + 0.005 * self.sosp[i]
                + 0.002 * self.sosp[3 - i]
                + 0.002 * max(self.gomme)
            )
        else:
            return True
        # Distribuisce le interruzioni sui tick, senza introdurre comandi autonomi.
        q = min(0.72, taglio)
        return int((self.tick + 1) * q) == int(self.tick * q)

    def effetti(self, s, limiti):
        l, r, t, b = limiti
        if not (0 <= l < r <= 320 and 0 <= t < b <= 200):
            return
        area = pg.Rect(l, t, r - l, b - t)
        s.set_clip(area)
        if self.colpi:
            quando, _, energia, tipo = self.colpi[-1]
            age = (self.tick - quando) / self.hz
            if 0 <= age < 0.34 and energia > 3:
                # Colpo secco e ritorno smorzato, confinato al parabrezza.
                shift = round(min(4, energia * 0.16) * (1 - age / 0.34) * cos(age * 43))
                if shift:
                    copia = s.subsurface(area).copy()
                    s.blit(copia, (l, t + shift))
                if tipo == "urto" and age < 0.10:
                    pg.draw.rect(s, 0xFF9F55, area, 2)
        if self.vetro > 5:
            rng = random.Random(286)
            for i in range(2 if self.vetro > 40 else 1):
                x, y = (r - 43, t + 28) if i == 0 else (l + 39, b - 30)
                for j in range(8):
                    a = tau * j / 8
                    u, v = x, y
                    for n in range(1, 10):
                        a += rng.uniform(-0.48, 0.48)
                        p, q = u + round(cos(a) * 7), v + round(sin(a) * 7)
                        if n <= 1 + self.vetro / 12:
                            pg.draw.line(s, 0x283349, (u, v + 1), (p, q + 1))
                            pg.draw.line(s, 0xD4E8EB, (u, v), (p, q))
                            if n % 3 == 0:
                                pg.draw.line(
                                    s,
                                    0xB3CAD3,
                                    (p, q),
                                    (
                                        p + int(8 * cos(a + 0.8)),
                                        q + int(8 * sin(a + 0.8)),
                                    ),
                                )
                        u, v = p, q
        for quando, i, energia, tipo in self.colpi:
            a = (self.tick - quando) / self.hz
            if not 0 <= a < 0.8:
                continue
            if tipo == "parete" and (energia < 0.25 or a > 0.32):
                continue
            rng = random.Random(quando * 11 + i)
            d = 1 if i in (0, 3) else -1
            base = l if d > 0 else r - 1
            for j in range(7 if tipo == "parete" else 0, 14):
                x = base + d * int(rng.uniform(24, 178) * a)
                y = b - int(rng.uniform(60, 200) * a - 180 * a * a)
                if tipo in ("polvere", "terra"):
                    evento = self.atterraggi.get(i)
                    if evento and evento[0] == quando and j < 6:
                        fondo = evento[1]
                        pg.draw.circle(
                            s,
                            TINTE[fondo][j % 3],
                            (x, y),
                            1 + int(a * 2) if fondo == 2 else 1,
                        )
                elif j < 5:
                    pg.draw.circle(
                        s, (0xBE936F, 0x976F5C, 0x715561)[j % 3], (x, y), int(2 + 4 * a)
                    )
                elif j < 7:
                    pg.draw.polygon(
                        s, 0x382F37, [(x, y), (x + 3, y + 1), (x + 1, y + 4)]
                    )
                else:
                    pg.draw.line(
                        s,
                        (0xFFEC94, 0xFF9838)[j % 2],
                        (x, y),
                        (x + d * 4, y + int(7 * a - 3)),
                    )
        if self.radiatore > 30 or self.calore > 76:
            for j in range(26):
                f = (self.tick / self.hz * 0.82 + j / 26) % 1
                x = r - 34 - int(24 * f + sin(11 * f + j) * 12 * f)
                y = b - int(f * 60)
                pg.draw.circle(
                    s,
                    (0x888293, 0xB7BAC3, 0x646473)[j % 3],
                    (x, y),
                    int(5 * (1 - f) + 1),
                )
        s.set_clip(None)
