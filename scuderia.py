"""Bilancio e danni a fine prova. Nessuna posa o memoria DOS nel profilo."""

from math import ceil

FONDO = 620
GRUPPI = (
    "telaio",
    "sosp",
    "scocca",
    "gomme",
    "pressione",
    "cerchio",
    "foro",
    "persa",
    "livelli",
)
SINGOLI = ("motore", "radiatore", "freni", "vetro", "sporco")


def deposito(d):
    dati = {k: list(getattr(d, k)) for k in GRUPPI[:4]}
    for k in GRUPPI[4:8]:
        dati[k] = [float(x) for x in getattr(d.coperture, k)]
    dati["livelli"] = list(d.circuiti.livelli)
    for k in SINGOLI[:-1]:
        dati[k] = float(getattr(d, k))
    dati["kit"] = d.kit
    dati["sporco"] = d.moto.sporco
    dati["persi"] = list(d.persi)
    dati["cerniere"] = {str(k): u for k, (_, _, u) in d.cerniere.items()}
    return dati


def valido(a):
    def numero(v):
        return type(v) in (float, int) and 0 <= v <= 100

    return (
        isinstance(a, dict)
        and type(a.get("kit", 0)) == int
        and a.get("kit", 0) in range(16)
        and all(numero(a.get(k)) for k in SINGOLI)
        and all(
            isinstance(a.get(k), list)
            and len(a[k]) == (2 if k == "livelli" else 4)
            and all(map(numero, a[k]))
            for k in GRUPPI
        )
        and isinstance(a.get("cerniere", {}), dict)
        and all(
            k in ("2", "3", "4") and numero(u) and u <= 1
            for k, u in a.get("cerniere", {}).items()
        )
        and isinstance(a.get("persi"), list)
        and all(type(i) == int and i in range(5) for i in a["persi"])
    )


def carica(d, a):
    for k in GRUPPI[:4]:
        setattr(d, k, list(a[k]))
    for k in GRUPPI[4:7]:
        setattr(d.coperture, k, list(a[k]))
    d.coperture.persa = list(map(bool, a["persa"]))
    d.circuiti.livelli = list(a["livelli"])
    for k in SINGOLI[:-1]:
        setattr(d, k, a[k])
    d.kit = a.get("kit", 0)
    d.moto.sporco = a["sporco"]
    d.cerniere = {int(k): (0.1, 0.0, u) for k, u in a.get("cerniere", {}).items()}
    # Pannelli già perduti, senza riprodurre la traiettoria della gara passata.
    d.persi = {i: (-10000, None, 0, 0, None) for i in a["persi"]}


def preventivo(d, mask, cambio):
    return sum(
        ceil(v * c / 100)
        for j, (v, c) in enumerate(zip(d.stato_box(), (115, 155, 205, 265, 24)))
        if mask & (1 << j)
    ) + 25 * int(cambio)
