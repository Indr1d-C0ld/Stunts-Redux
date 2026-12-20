"""Statistiche dal primo movimento della gara, senza scritture nel DOS."""

from datetime import date


def tempo(unita):
    # 120 suddivisioni al secondo rappresentano esattamente tutti i passi DOS.
    ms = (unita * 1000 + 60) // 120
    return f"{ms // 60000:02d}:{ms // 1000 % 60:02d}.{ms % 1000:03d}"


def base(car):
    return 2 if car == "PMIN" else 0


def schema():
    return dict(auto={}, record={}, rivali={}, livree={}, ultime=[], distintivo=-1)


def valida(s, auto, premi):
    if not isinstance(s, dict) or any(
        type(s.get(k)) != type(v) for k, v in schema().items()
    ):
        return False
    if s["distintivo"] != -1 and str(s["distintivo"]) not in premi:
        return False
    for car, c in s["livree"].items():
        if car not in auto or type(c) != int or not 0 <= c < 64:
            return False
    for tab, chiavi, campi in [
        ("auto", auto, "partenze arrivi incidenti acqua pulite salti punta"),
        (
            "rivali",
            [str(i) for i in range(1, 7)],
            "partenze vittorie sconfitte pari sorpassi contatti",
        ),
    ]:
        for k, r in s[tab].items():
            if (
                k not in chiavi
                or not isinstance(r, dict)
                or any(type(r.get(c)) != int or r[c] < 0 for c in campi.split())
            ):
                return False
    for r in [*s["record"].values(), *s["ultime"]]:
        if (
            not isinstance(r, dict)
            or r.get("auto") not in auto
            or not isinstance(r.get("pista"), str)
            or not isinstance(r.get("data"), str)
            or not isinstance(r.get("id"), str)
        ):
            return False
        if (
            any(
                type(r.get(c)) != int or r[c] < 0
                for c in ("tempo", "extra", "punta", "rivale")
            )
            or r["rivale"] > 6
        ):
            return False
    return True


class Registro:
    def __init__(self, s):
        self.s = s
        self.reset()

    def reset(self):
        self.attiva = False
        self.punta = 0
        self.ultimo_evento = -1
        self.contatto = False
        self.nuovo = False
        self.attesa = None

    def classifica(self, p):
        if self.attesa is None:
            return False
        riv, tempo_giocatore = self.attesa
        altro = getattr(p, "arrivo_rivale", 0)
        stato = p.radio.esito
        if stato == 3 and altro:
            if tempo_giocatore is None or tempo_giocatore > altro:
                esito = "sconfitte"
            elif tempo_giocatore == altro:
                esito = "pari"
            else:
                esito = "vittorie"
        elif stato in (1, 2) and tempo_giocatore is not None:
            esito = "vittorie"
        else:
            return False
        riv[esito] += 1
        self.attesa = None
        return True

    def passo(self, p, car, pil, b, t, hz, salto, pulito, inizio, arrivo):
        if not inizio:
            return False
        v = b[43]
        a = self.s["auto"].setdefault(
            car,
            dict(
                partenze=0, arrivi=0, incidenti=0, acqua=0, pulite=0, salti=0, punta=0
            ),
        )
        riv = None
        if pil:
            riv = self.s["rivali"].setdefault(
                str(pil),
                dict(
                    partenze=0, vittorie=0, sconfitte=0, pari=0, sorpassi=0, contatti=0
                ),
            )
        prima = not self.attiva
        if prima:
            self.attiva = True
            a["partenze"] += 1
            if riv:
                riv["partenze"] += 1
        self.punta = max(self.punta, v)
        a["punta"] = max(a["punta"], v)
        a["salti"] += int(salto)
        if riv:
            if p.radio.evento == 5 and p.radio.inizio != self.ultimo_evento:
                riv["sorpassi"] += 1
                self.ultimo_evento = p.radio.inizio
            if b[200] and not self.contatto:
                riv["contatti"] += 1
            self.contatto = bool(b[200])
        if b[201] in (1, 2):
            a["incidenti" if b[201] == 1 else "acqua"] += 1
            if riv:
                self.attesa = riv, None
                self.classifica(p)
            return True
        if not arrivo:
            return prima
        a["arrivi"] += 1
        a["pulite"] += int(pulito)
        if riv:
            self.attesa = riv, p.arrivo
            self.classifica(p)
        nome = p.track[0]
        circuito = getattr(p, "variante", "")
        key = f"{nome}/{circuito}/{car}"
        r = dict(
            auto=car,
            pista=nome,
            id=circuito,
            tempo=p.arrivo * 120 // hz,
            extra=getattr(p, "extra", 0) * 120 // hz,
            punta=self.punta,
            rivale=pil,
            data=date.today().isoformat(),
        )
        self.nuovo = (
            key not in self.s["record"] or r["tempo"] < self.s["record"][key]["tempo"]
        )
        if self.nuovo:
            self.s["record"][key] = r
        self.s["ultime"] = [r, *self.s["ultime"][:19]]
        return True
