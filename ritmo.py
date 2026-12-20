"""Risposta del rivale nel duello. Nessun intervento sulle registrazioni."""

BASE = (0, 120, 150, 120, 150, 170, 200)
# Scarto sul bagnato, nella nebbia, in sorpasso e sotto pressione.
STILI = (
    (0, 0, 0, 0),
    (-32, -22, -12, -8),
    (-22, -12, 6, 0),
    (-14, -24, 14, 6),
    (-10, -19, 20, 10),
    (-13, -6, 16, 14),
    (-6, -9, 0, 0),
)
VOCI = (
    ("PASSO", "PACE"),
    ("PIOGGIA", "RAIN"),
    ("NEBBIA", "FOG"),
    ("ATTACCO", "ATTACK"),
    ("DIFESA", "DEFEND"),
    ("RECUPERO", "RECOVER"),
    ("CAUTELA", "CAUTION"),
)


def risposta(i, b, r, meteo, acqua, z, guasto=0):
    base = BASE[i]
    if b[201] or r[201] or not all(r[194:198]):
        return base, 0
    wet, fog, att, dif = STILI[i]
    delta, stato = 0, 0
    if meteo in (1, 4) and acqua > 0.03:
        delta, stato = round(wet * acqua), 1
    elif meteo == 2:
        delta, stato = fog, 2
    if r[199] or r[200] or guasto > 45:
        delta -= int(12 + guasto * 0.24 + (6 - i) * 3)
        stato = 5
    elif z is not None and r[43] >= 20:
        if z < 0:
            delta += att
            stato = 3 if att >= 0 else 6
        else:
            delta += dif
            stato = 4 if dif >= 0 else 6
    return min(200, max(76, base + delta)), stato
