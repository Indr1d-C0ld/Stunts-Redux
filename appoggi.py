"""Impulsi verticali stimati dalle due letture consecutive della vettura DOS."""

from struct import unpack_from


def impulsi(old, b, hz):
    if not b[207] & 32 or old[201] or b[201] == 2:
        return (0.0,) * 4
    # Il DOS può incrementare anche nel passo di arresto. Per la forza
    # conserviamo il valore osservato, senza aggiungere l'incremento incerto.
    prima = unpack_from("<4h", old, 76)
    dopo = unpack_from("<4h", b, 76)
    return tuple(
        v / g
        if 1 <= b[194 + i] <= 4 and not dopo[i] and v + g * (2 if hz == 10 else 1) > 250
        else 0.0
        for i, (v, g) in enumerate(zip(prima, (21, 21, 15, 15)))
    )


TINTE = {
    1: (0xCBD3DD, 0x939BAD, 0x555F71),
    2: (0xD6A472, 0xAC744C, 0x78483A),
    3: (0xE2FFFF, 0x9DE4FF, 0x56A9D6),
    4: (0xBACE60, 0x789641, 0x467339),
}
