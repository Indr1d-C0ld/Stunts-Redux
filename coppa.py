"""Coppa a cronometro. La simulazione DOS rimane in modalità solitaria."""

from pathlib import Path
from functools import lru_cache
import gzip, json
from scuderia import FONDO, carica, deposito, valido

BASE = Path(__file__).parent / "grafica/coppa"
TEMPI = json.loads((BASE / "tempi.json").read_text())
PUNTI = (10, 8, 6, 4, 3, 2, 1)
PISTA = "4111e30379c3"


TOUR = BASE.parent / "tour"
GRIGLIE = [TEMPI, *json.loads((TOUR / "tempi.json").read_text())]
CALENDARIO = (
    ("DEFAULT", "COUN", PISTA, 0),
    ("FAST", "COUN", "5e0308953005", 1),
    ("DEFAULT", "AUDI", PISTA, 2),
)


def stagione():
    return dict(
        attiva=False,
        ombra=1,
        gare=[],
        archivio=[],
        crediti=FONDO,
        parco={},
        strategie=0,
    )


def valida_coppa(s):
    def ok(g):
        return isinstance(g, list) and all(
            type(t) == int and 0 <= t <= 786420 for t in g
        )

    return (
        isinstance(s, dict)
        and type(s.get("crediti", FONDO)) == int
        and 0 <= s.get("crediti", FONDO) <= 5000
        and isinstance(s.get("parco", {}), dict)
        and all(
            k in ("AUDI", "COUN") and valido(v) for k, v in s.get("parco", {}).items()
        )
        and type(s.get("strategie", 0)) == int
        and s.get("strategie", 0) >= 0
        and type(s.get("attiva")) == bool
        and type(s.get("ombra")) == int
        and 0 <= s["ombra"] <= 6
        and ok(s.get("gare"))
        and len(s["gare"]) <= 3
        and not (s["attiva"] and len(s["gare"]) == 3)
        and isinstance(s.get("archivio"), list)
        and all(ok(g) and len(g) == 3 for g in s["archivio"])
    )


def tempi(livelli, tappa=0):
    return [GRIGLIE[tappa][i][v] for i, v in enumerate(livelli)]


# Variazione della traccia scelta dopo il confronto con il giocatore.
# Ordine DOS da Bernie a Skid. Colonne del Tour in ordine di calendario.
RITMO = ((0, -1, -1), (0, -1, 0), (0, 0, -1), (0, 1, -1), (0, 0, 1), (0, 1, 0))


def calcola(gare, tour=False, adatta=True):
    livelli = [1] * 6
    punti = [0] * 7
    totale = [0] * 7
    risultati = []
    for n, t in enumerate(gare):
        giro = [t, *tempi(livelli, n if tour else 0)]
        posti = [1 + sum(0 < x < v for x in giro) if v else 0 for v in giro]
        for j, v in enumerate(giro):
            punti[j] += (
                (int(posti[j] == 1) if tour and n == 0 else PUNTI[posti[j] - 1])
                if v
                else 0
            )
            totale[j] += v or 10000000
        risultati.append((giro, posti))
        # Un rivale battuto reagisce, chi ha vinto passa a un assetto più prudente.
        for j, v in enumerate(giro[1:]):
            livelli[j] = min(2, max(0, livelli[j] + (0 < t < v) - (not t or t > v)))
            if tour and adatta and n < 2:
                livelli[j] = max(0, min(2, livelli[j] + RITMO[j][n + 1]))
    ordine = sorted(range(7), key=lambda j: (-punti[j], totale[j]))
    return livelli, punti, ordine, risultati


@lru_cache(2)
def traccia(i, livello, tappa=0):
    if tappa:
        return gzip.decompress(
            (TOUR / f"{CALENDARIO[tappa][1]}-{i}-{livello}.gz").read_bytes()
        )
    return gzip.decompress((BASE / f"{i}-{livello}.gz").read_bytes())


class Coppa:
    def __init__(self, s, tour=False):
        self.tour = tour
        self.tappa = 0
        self.s = s
        s.setdefault("parco", {})
        s.setdefault("crediti", FONDO)
        # Conserva i risultati archiviati e la stagione già iniziata.
        s.setdefault("strategie", len(s["archivio"]) + int(bool(s["gare"])))
        self.reset()
        self.avviso = None

    def classifica(self, gare, pagina=0):
        return calcola(
            gare, self.tour, len(self.s["archivio"]) - pagina >= self.s["strategie"]
        )

    def reset(self):
        self.vettura = None
        self.in_lavorazione = False
        self.corre = False
        self.valutata = False

    def azione(self):
        s = self.s
        if self.corre:
            return
        if len(s["gare"]) == 3:
            s["archivio"].append(s["gare"])
            s["gare"] = []
            s.update(parco={}, crediti=FONDO)
        s["attiva"] = not s["attiva"]

    def prepara(self, p, inizio):
        s = self.s
        if not self.valutata:
            self.valutata = True
            self.tappa = min(2, len(s["gare"])) if self.tour else 0
            nome, auto, variante, _ = CALENDARIO[self.tappa]
            self.corre = bool(
                inizio
                and s["attiva"]
                and p.modello == auto
                and p.track[0].upper() == nome
                and getattr(p, "variante", "") == variante
                and not p.radio.id
            )
            if self.corre:
                self.livelli = self.classifica(s["gare"])[0]
                self.avviso = ("via", len(s["gare"]) + 1)
        if self.corre and p.abilita and self.vettura is not p.danni:
            self.vettura = p.danni
            p.danni.kit = 0
            if p.modello in s["parco"]:
                carica(p.danni, s["parco"][p.modello])
        if self.corre and self.vettura is not None:
            terminata = self.in_lavorazione and not self.vettura.sosta
            self.in_lavorazione = self.vettura.sosta
            if terminata:
                s["parco"][p.modello] = deposito(self.vettura)
                return True
        return False

    def passo(self, p, b, t, hz, inizio):
        s = self.s
        if not self.valutata:
            self.prepara(p, inizio)
        if not self.corre:
            return False
        if b[201] in (1, 2, 3):
            if b[201] == 3 and not p.arrivo:
                return False
            v = p.arrivo * 120 // hz if b[201] == 3 else 0
            s["gare"].append(v)
            self.corre = False
            if len(s["gare"]) == 3:
                s["attiva"] = False
            _, punti, ordine, ris = self.classifica(s["gare"])
            if self.vettura is not None:
                s["parco"][p.modello] = deposito(self.vettura)
            s["crediti"] += 60 + (8 - ris[-1][1][0]) * 25 if v else 35
            self.avviso = (
                "fine",
                len(s["gare"]),
                ris[-1][1][0],
                punti[0],
                ordine.index(0) + 1,
            )
            return True
        return False

    def posa(self, t, hz):
        i = self.s["ombra"]
        if not self.corre or not i or t <= 0:
            return None
        passo = t * 20 // hz
        if self.tappa == 1:
            if passo <= 80:
                return None
            passo -= 80
        a = traccia(i, self.livelli[i - 1], self.tappa)
        j = max(0, passo - 1) * 208
        if j + 208 <= len(a):
            return i, a[j : j + 208]
