"""Trofei locali condivisi fra le lingue, alimentati dai soli passi di guida."""

from coppa import Coppa, stagione, valida_coppa
from storico import Registro, schema, valida
from pathlib import Path
from collections import deque
from datetime import datetime
import os, json, sys
from struct import unpack_from
from atlante import NOMI
from piloti import NOMI as PILOTI

GRUPPI = [
    ("Velocità", "Speed"),
    ("Garage", "Garage"),
    ("Duelli", "Duels"),
    ("Volo", "Flight"),
    ("Terreni", "Surfaces"),
    ("Officina", "Workshop"),
    ("Tecnica", "Driving"),
    ("Carriera", "Career"),
    ("Resistenza", "Endurance"),
]
AUTO = tuple(NOMI)
SCHEDE = []


def aggiungi(it, en, a, b):
    SCHEDE.append(((it, a), (en, b)))


SOGLIE = (30, 60, 88, 100, 120, 140, 160, 180, 200)
for v, it, en in zip(
    SOGLIE,
    (
        "Il primo rettilineo",
        "Gas aperto",
        "Un lampo",
        "Tre cifre",
        "Vento in faccia",
        "Proiettile",
        "Freccia rossa",
        "Orizzonte",
        "Duecento",
    ),
    (
        "First straight",
        "Open throttle",
        "Flash",
        "Triple digits",
        "Headwind",
        "Bullet",
        "Red arrow",
        "Horizon",
        "Two hundred",
    ),
):
    aggiungi(it, en, f"Raggiungi {v} mph.", f"Reach {v} mph.")


def elenco(s):
    for line in s.strip().splitlines():
        aggiungi(*line.split("|"))


elenco("""
Velocità di crociera|Cruise speed|Tieni 80 mph per 10 secondi.|Hold 80 mph for 10 seconds.
Senza respiro|Breathless|Tieni 120 mph per 5 secondi.|Hold 120 mph for 5 seconds.
Lancio perfetto|Perfect launch|Da fermo a 60 mph entro 6 secondi.|Go from rest to 60 mph within 6 seconds.
""")
for car in AUTO:
    aggiungi(
        NOMI[car],
        NOMI[car],
        "Tocca 50 mph con questa vettura.",
        "Reach 50 mph in this car.",
    )
aggiungi(
    "Chiavi al completo",
    "Full keyring",
    "Porta tutte le 11 vetture a 50 mph.",
    "Reach 50 mph in all 11 cars.",
)
for finish in (False, True):
    for nome in PILOTI[1:]:
        aggiungi(
            ("Arrivo con " if finish else "Sfida a ") + nome,
            ("Finish with " if finish else "Face ") + nome,
            ("Finisci una gara contro " if finish else "Tocca 40 mph contro ")
            + nome
            + ".",
            ("Finish a race against " if finish else "Reach 40 mph against ")
            + nome
            + ".",
        )
elenco("""
Decollo|Liftoff|Stacca le quattro ruote per 0,25 s.|Stay airborne for 0.25 s.
Ali corte|Short wings|Resta in volo per mezzo secondo.|Stay airborne for half a second.
Senza peso|Weightless|Resta in volo per un secondo.|Stay airborne for one second.
Alta quota|High flyer|Resta in volo per due secondi.|Stay airborne for two seconds.
Contatto|Touchdown|Atterra dopo almeno mezzo secondo di volo.|Land after at least half a second airborne.
Da manuale|Textbook|Atterra su quattro ruote insieme dopo 0,5 s.|Land on all four wheels together after 0.5 s.
Velocità di fuga|Escape velocity|Supera 100 mph in volo per 0,25 s.|Exceed 100 mph in flight for 0.25 s.
Volo radente|Low pass|Atterra sull'erba dopo almeno 0,5 s.|Land on grass after at least 0.5 s.
Doppio salto|Double jump|Completa 2 salti da 0,5 s in una gara.|Land two 0.5 s jumps in one race.
Acrobata|Acrobat|Completa 5 salti da 0,5 s in una gara.|Land five 0.5 s jumps in one race.
Pista di volo|Runway|Accumula 10 secondi in aria.|Spend 10 seconds airborne in total.
Pilota collaudatore|Test pilot|Accumula un minuto in aria.|Spend a full minute airborne in total.
Asfalto caldo|Hot asphalt|Guida su asfalto a 80 mph.|Drive on asphalt at 80 mph.
Polvere|Dust cloud|Guida sulla terra a 40 mph.|Drive on dirt at 40 mph.
Lago gelato|Frozen lake|Guida sul ghiaccio a 40 mph.|Drive on ice at 40 mph.
Tagliaerba|Lawn mower|Guida sull'erba a 40 mph.|Drive on grass at 40 mph.
Sul filo|On the edge|Tocca due fondi insieme a 35 mph.|Touch two surfaces at once at 35 mph.
Tris|Hat trick|Percorri tre fondi in una gara.|Drive on three surfaces in one race.
Quattro stagioni|Four seasons|Percorri quattro fondi in una gara.|Drive on four surfaces in one race.
Bagno fuori programma|Unplanned swim|Finisci in acqua.|Sink into water.
Pattinaggio|Ice dance|Slitta sul ghiaccio.|Skid on ice.
Rally|Rally stage|Slitta su terra a 50 mph.|Skid on dirt at 50 mph.
Macchia nera|Black gold|Passa sull'olio in movimento.|Drive over an oil slick.
Fuori pista|Off road|Percorri 5 secondi di sola erba in moto.|Drive on grass alone for 5 seconds.
Prima ammaccatura|First dent|Danneggia un angolo della scocca al 15%.|Damage one body corner by 15%.
Vetro stellato|Star crack|Incrina il parabrezza.|Crack the windshield.
A pezzi|In pieces|Perdi un pannello.|Lose a body panel.
Una luce in meno|Lights out|Rompi un gruppo ottico laterale.|Break a side lamp cluster.
Sotto pressione|Under pressure|Scendi sotto l'80% di pressione.|Drop below 80% tyre pressure.
Gomma a terra|Blowout|Fai scoppiare uno pneumatico.|Blow a tyre.
Ferro vivo|Bare metal|Danneggia un cerchio al 30%.|Damage a rim by 30%.
Vapore|Steam|Perdi il 10% del refrigerante.|Lose 10% of your coolant.
Coppa bucata|Leaky sump|Perdi il 10% dell'olio motore.|Lose 10% of your engine oil.
Fine corsa|Bottomed out|Porta una sospensione al 70% di danno.|Reach 70% suspension damage.
Ai box|Pit stop|Inizia una riparazione con danni.|Start repairs with damage.
Come nuova|Good as new|Completa una riparazione.|Complete a repair.
Marcia alta|High gear|Raggiungi la quarta in movimento.|Reach fourth gear while moving.
Cinque rapporti|Five gears|Raggiungi la quinta in movimento.|Reach fifth gear while moving.
Mano sul cambio|Stick shift|Cambia marcia in manuale in corsa.|Shift manually while driving.
Scalata|Downshift|Scala in manuale sopra 40 mph.|Downshift manually above 40 mph.
Controsterzo|Opposite lock|Inverti lo sterzo durante una slittata.|Reverse steering during a skid.
Di traverso|Sideways|Slitta per mezzo secondo di fila.|Skid for half a second straight.
Scia nera|Rubber trail|Slitta per 2 secondi di fila.|Skid for two seconds straight.
Sangue freddo|Cool head|Frena da 60 mph fino a meno di 10 mph.|Brake from 60 mph to below 10 mph.
Dischi roventi|Hot discs|Porta un disco oltre 65% di calore.|Heat a brake disc past 65%.
Vernice sul muro|Paint transfer|Sfiora una parete senza fermarti.|Scrape a wall and keep moving.
Sportello a sportello|Door to door|Tocca il rivale senza incidenti terminali.|Touch a rival without either car crashing.
Sorpasso|Overtake|Supera un rivale in pista.|Pass a rival on track.
Bandiera a scacchi|Chequered flag|Concludi una gara.|Finish a race.
Cinquina|Five flags|Concludi 5 gare.|Finish 5 races.
Veterano|Veteran|Concludi 20 gare.|Finish 20 races.
Giro pulito|Clean run|Arriva senza urti, sfregamenti o contatti.|Finish without impacts, scrapes or contact.
Cambio d'autore|Manual master|Finisci una gara in manuale.|Finish a race in manual mode.
Arrivo volante|Flying finish|Taglia il traguardo a 80 mph.|Cross the line at 80 mph.
Cartografo|Map maker|Finisci su 3 piste con nomi diversi.|Finish on 3 differently named tracks.
Globetrotter|Globetrotter|Finisci su 6 piste con nomi diversi.|Finish on 6 differently named tracks.
Dieci miglia|Ten miles|Accumula 10 miglia di guida.|Drive 10 miles in total.
Centenario|Century|Accumula 100 miglia di guida.|Drive 100 miles in total.
Griglia completa|Full grid|Affronta i sei avversari a 40 mph.|Reach 40 mph against all six rivals.
Leggenda|Legend|Sblocca i primi 95 obiettivi.|Unlock the first 95 achievements.
""")
elenco("""
Sotto il diluvio|Downpour|Raggiungi 80 mph nel temporale.|Reach 80 mph in a storm.
Battistrada|Rain grooves|Tocca 90 mph sul bagnato con gomme da pioggia.|Reach 90 mph on wet tyres in the rain.
Sul velo|Skimming|Attraversa una pozza in aquaplaning.|Aquaplane through a puddle.
Presa ritrovata|Back in control|Dopo la pozza recupera aderenza a 60 mph.|Regain grip at 60 mph after aquaplaning.
Fango vivo|Mud bath|Copri almeno metà carrozzeria di sporco.|Reach 50% dirt on the body.
Come nuova|Fresh paint|Completa il lavaggio ai box.|Complete a car wash.
Quattro gomme|Fresh rubber|Completa il servizio su gomme usurate.|Finish service on worn tyres.
Banco prova|Body shop|Completa una riparazione della carrozzeria.|Complete body repairs.
Tre reparti|Pit crew|Completa tre tipi di intervento in una gara.|Complete three kinds of service in one race.
Fino in fondo|Hold together|Arriva con almeno il 15% di danni al telaio.|Finish with at least 15% frame damage.
A cielo aperto|Bare bones|Finisci senza cofano o pannello laterale.|Finish missing a hood or side panel.
Fondo cassa|Reserve fund|Concludi tre prove con almeno 700 crediti.|Complete three rounds with 700 credits left.
""")
assert len(SCHEDE) == 108


class Palmares:
    def __init__(self, base=None):
        self.path = (
            Path(base or os.getenv("STUNTS_TEST") or Path(__file__).parent / "partite")
            / "trofei.json"
        )
        self.dati = {
            "v": 1,
            "premi": {},
            "piste": [],
            "arrivi": 0,
            "miglia": 0.0,
            "aria": 0.0,
            "avvisi": True,
        }
        self.coda = deque()
        self.tempo = 0
        self.errore = False
        self.sporco = False
        self.bloccato = False
        self.gara = None
        self.tick = -1
        try:
            a = json.loads(self.path.read_text())
            if (
                a["v"] != 1
                or any(not isinstance(a[k], type(v)) for k, v in self.dati.items())
                or not all(
                    k in map(str, range(len(SCHEDE))) and isinstance(s, str)
                    for k, s in a["premi"].items()
                )
            ):
                raise ValueError
            if "carriera" in a and not valida(a["carriera"], AUTO, a["premi"]):
                raise ValueError
            if "coppa" in a and not valida_coppa(a["coppa"]):
                raise ValueError
            if "tour" in a and not valida_coppa(a["tour"]):
                raise ValueError
            if type(a.get("meteo", 0)) != int or a.get("meteo", 0) not in range(6):
                raise ValueError
            if (
                type(a.get("mescola", 0)) != int
                or a.get("mescola", 0) not in range(3)
                or any(
                    type(a.get(k, False)) != bool
                    for k in ("abbaglianti", "lampi", "adattivi")
                )
            ):
                raise ValueError
            if any(
                type(a.get(k, 0)) != int or a.get(k, 0) not in range(3)
                for k in ("taratura", "prese")
            ):
                raise ValueError
            ricambi = a.get("ricambi", {})
            if not isinstance(ricambi, dict) or any(
                k not in AUTO or type(v) != int or not 0 <= v <= 7
                for k, v in ricambi.items()
            ):
                raise ValueError
            self.dati = a
        except FileNotFoundError:
            pass
        except (ValueError, TypeError, KeyError, OSError):
            self.errore = self.bloccato = True

        self.tour = Coppa(self.dati.setdefault("tour", stagione()), True)
        self.dati.setdefault("meteo", 0)
        self.dati.setdefault("mescola", 0)
        self.dati.setdefault("ricambi", {})
        self.dati.setdefault("taratura", 0)
        self.dati.setdefault("prese", 0)
        self.dati.setdefault("abbaglianti", False)
        self.dati.setdefault("lampi", True)
        self.dati.setdefault("adattivi", False)
        self.coppa = Coppa(self.dati.setdefault("coppa", stagione()))
        self.registro = Registro(self.dati.setdefault("carriera", schema()))

    def salva(self):
        if not self.sporco or self.bloccato:
            return
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            tmp = self.path.with_suffix(f".{os.getpid()}.tmp")
            tmp.write_text(json.dumps(self.dati, indent=2))
            tmp.replace(self.path)
            self.sporco = self.errore = False
        except OSError as e:
            if not self.errore:
                print(e, file=sys.stderr)
            self.errore = True

    def ha(self, i):
        return str(i) in self.dati["premi"]

    def premio(self, i):
        if self.ha(i):
            return
        self.dati["premi"][str(i)] = datetime.now().strftime("%d.%m.%Y")
        self.sporco = True
        if self.dati["avvisi"]:
            self.coda.append(i)

    def serie(self, n, condizioni):
        for i, ok in enumerate(condizioni):
            if ok:
                self.premio(n + i)

    def passo(self, p):
        if not p.segnale:
            if self.gara is not None:
                self.salva()
            self.gara = None
            self.coppa.reset()
            self.tour.reset()
            return
        passo_dos, hz, b = p.segnale
        t = passo_dos + getattr(p, "riporto", 0)
        car = p.modello
        if car not in AUTO or not p.track:
            return
        key = (p.track, car, hz, p.radio.id, getattr(p, "variante", ""))
        if key != self.gara or t < self.tick:
            self.registro.reset()
            self.coppa.reset()
            self.tour.reset()
            self.gara = key
            self.tick = -1
            self.prima = None
            self.durate = [0.0] * 6
            self.suoli = set()
            self.salti = 0
            self.ultimo_sterzo = 0
            self.partito = None
            self.pozza = False
            self.pulito = True
            self.pit = False
            self.freno = False
            self.arrivato = False
            self.inizio = t <= hz
        for evento in (self.coppa, self.tour):
            if evento.prepara(p, self.inizio):
                self.sporco = True
                self.salva()
        if self.registro.classifica(p):
            self.sporco = True
            self.salva()
        if b[201] == 3 and not p.arrivo:
            return
        if self.tick == t and not (self.prima and not self.prima[201] and b[201]):
            return
        old = self.prima
        dt = (t - self.tick) / hz if old and 0 < t - self.tick <= hz * 0.3 else 0
        self.prima = b
        self.tick = t
        if self.arrivato or t == 0 or (old and old[201]):
            return
        if not dt:
            self.durate = [0.0] * 6
            self.freno = False
        v = b[43]
        w = set(b[194:198])
        fondi = w & {1, 2, 3, 4}
        if not self.partito and v > 0:
            self.partito = t
        if not self.partito:
            return
        salva_coppa = self.coppa.passo(p, b, t, hz, self.inizio)
        salva_tour = self.tour.passo(p, b, t, hz, self.inizio)
        prima = len(self.dati["premi"])
        pil = p.radio.id
        if v >= 50:
            self.premio(12 + AUTO.index(car))
        if pil and v >= 40:
            self.premio(23 + pil)
        self.serie(0, [v >= n for n in SOGLIE])
        volo = self.durate[2]
        slip = bool(b[199] and fondi and v > 10)
        for i, ok in enumerate(
            (
                v >= 80,
                v >= 120,
                not any(w) and v > 10,
                not any(w) and v > 100,
                w == {4} and v > 5,
                slip,
            )
        ):
            self.durate[i] = round(self.durate[i] + dt, 6) if ok else 0.0
        a, c, aria, rapido, erba, slitta = self.durate
        self.serie(
            9, (a >= 10, c >= 5, self.inizio and v >= 60 and t - self.partito <= 6 * hz)
        )
        self.dati["aria"] += aria and dt
        self.dati["miglia"] += v * dt / 3600
        atterra = volo >= 0.5 and bool(fondi) and not b[201]
        self.salti += int(atterra)
        self.serie(
            36,
            (
                aria >= 0.25,
                aria >= 0.5,
                aria >= 1,
                aria >= 2,
                atterra,
                atterra and 0 not in w,
                rapido >= 0.25,
                atterra and 4 in w,
                self.salti >= 2,
                self.salti >= 5,
                self.dati["aria"] >= 10,
                self.dati["aria"] >= 60,
            ),
        )
        if v >= 10:
            self.suoli.update(fondi)
        d = p.danni if p.abilita and p.danni.tick == passo_dos else None
        meteo = getattr(p, "meteo", 0)
        arrivo = b[201] == 3 and self.inizio
        self.serie(
            96,
            (
                meteo == 4 and getattr(p, "rovescio", 1) > 0.55 and v >= 80,
                meteo in (1, 4)
                and getattr(p, "velo", 1) > 0.5
                and getattr(p, "mescola", 0) == 1
                and v >= 90,
            ),
        )
        if d:
            aqua = max(d.battistrada.aqua)
            self.pozza |= aqua > 0.08
            self.serie(
                98,
                (
                    aqua > 0.08,
                    self.pozza
                    and not aqua
                    and not b[199]
                    and v >= 60
                    and w == {1}
                    and not b[201],
                    d.moto.sporco >= 50,
                    d.interventi & 16,
                    d.interventi & 1,
                    d.interventi & 8,
                    d.interventi.bit_count() >= 3,
                    arrivo and max(d.telaio) >= 15,
                    arrivo and any(i >= 2 for i in d.persi),
                ),
            )
        evento = self.tour if salva_tour else self.coppa if salva_coppa else None
        if (
            evento
            and len(evento.s["gare"]) == 3
            and all(evento.s["gare"])
            and evento.s["crediti"] >= 700
        ):
            self.premio(107)
        self.serie(
            48,
            (
                1 in fondi and v >= 80,
                2 in fondi and v >= 40,
                3 in fondi and v >= 40,
                4 in fondi and v >= 40,
                len(fondi) >= 2 and v >= 35,
                len(self.suoli) >= 3,
                len(self.suoli) >= 4,
                b[201] == 2,
                slip and 3 in w,
                slip and 2 in w and v >= 50,
                d and v and max(d.coperture.olio),
                erba >= 5,
            ),
        )
        if d:
            from guasti import LUCI

            g = d.coperture
            danno = max(
                *d.telaio,
                *d.sosp,
                *d.scocca,
                *d.gomme,
                d.motore,
                d.radiatore,
                d.vetro,
                d.freni,
                *g.cerchio,
                100 - min(g.pressione),
                100 - min(d.circuiti.livelli),
            )
            if d.sosta and danno:
                self.pit = d
            self.serie(
                60,
                (
                    max(d.scocca) >= 15,
                    d.vetro > 5,
                    bool(d.persi),
                    car != "PMIN"
                    and any(
                        ids and d.scocca[i] >= 38 for i, ids in enumerate(LUCI[car])
                    ),
                    min(g.pressione) < 80,
                    max(g.scoppio) >= 0,
                    max(g.cerchio) >= 30,
                    d.circuiti.livelli[0] <= 90,
                    d.circuiti.livelli[1] <= 90,
                    max(d.sosp) >= 70,
                    self.pit,
                    self.pit is d and not d.sosta and not danno,
                ),
            )
            if not d.sosta:
                self.pit = False
        else:
            self.pit = False
        cambio = (
            dt and not b[204] and v > 10 and old[190] and b[190] and b[190] != old[190]
        )
        if not b[188]:
            self.freno = False
        elif v >= 60:
            self.freno = True
        angolo = unpack_from("<h", b, 32)[0]
        sterza = dt and slip and angolo * self.ultimo_sterzo < 0
        if not slip or not dt:
            self.ultimo_sterzo = 0
        elif angolo:
            self.ultimo_sterzo = angolo
        self.serie(
            72,
            (
                v and b[190] >= 4,
                v and b[190] >= 5,
                cambio,
                cambio and v > 40 and b[190] < old[190],
                sterza,
                slitta >= 0.5,
                slitta >= 2,
                self.freno and v < 10 and not b[201],
                d and d.disci > 65,
                b[207] & 16 and v and not b[201],
                pil and b[200] and not b[201] and not p.radio.esito,
                pil and p.radio.evento == 5 and p.radio.inizio == passo_dos,
            ),
        )
        if b[200] or b[207] & 16 or b[201] in (1, 2):
            self.pulito = False
        arrivo = bool(b[201] == 3 and self.inizio and p.arrivo)
        salva_carriera = self.registro.passo(
            p, car, pil, b, t, hz, atterra, self.pulito, self.inizio, arrivo
        )
        if arrivo:
            self.arrivato = True
            self.dati["arrivi"] += 1
            if p.track[0] not in self.dati["piste"]:
                self.dati["piste"].append(p.track[0])
            if pil:
                self.premio(29 + pil)
            n = self.dati["arrivi"]
            m = len(self.dati["piste"])
            self.serie(
                84,
                (
                    True,
                    n >= 5,
                    n >= 20,
                    self.pulito,
                    not b[204],
                    v >= 80,
                    m >= 3,
                    m >= 6,
                ),
            )
        self.serie(
            92,
            (
                self.dati["miglia"] >= 10,
                self.dati["miglia"] >= 100,
                all(self.ha(i) for i in range(24, 30)),
            ),
        )
        if all(self.ha(i) for i in range(12, 23)):
            self.premio(23)
        if (
            not self.ha(95)
            and len(self.dati["premi"]) >= 95
            and all(self.ha(i) for i in range(95))
        ):
            self.premio(95)
        self.sporco = True
        if (
            salva_carriera
            or salva_tour
            or salva_coppa
            or prima != len(self.dati["premi"])
            or self.arrivato
            or t % (hz * 10) == 0
        ):
            self.salva()
