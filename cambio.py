"""Griglia della leva, rapporto effettivo e contagiri nella strumentazione VGA."""

from struct import unpack_from
from scena import rect, line, text, dot
from functools import lru_cache


@lru_cache(maxsize=24)
def profilo(sim):
    if len(sim) != 56 or sim[0] not in (5, 6):
        return None
    n = sim[0]
    giu, su, limite = unpack_from("<3H", sim, 8)
    if not 0 < giu < su < limite:
        return None
    rapporti = unpack_from(f"<{n + 1}H", sim, 14)
    porte = [unpack_from("<hh", sim, 28 + 4 * i) for i in range(n + 1)]
    return rapporti, porte, giu, su, limite


def stato(b, dati):
    rapporti, porte, giu, su, limite = dati
    rpm = unpack_from("<H", b, 34)[0]
    rapporto = unpack_from("<H", b, 48)[0]
    marcia = rapporti.index(rapporto) if rapporto in rapporti else b[190]
    consiglio = 0
    if not (b[201] or b[202] or b[204]) and b[192] and marcia:
        if rpm > su and marcia < len(rapporti) - 1:
            consiglio = 1
        if (
            rpm < giu
            and marcia > 1
            and rapporti[marcia]
            and rpm * rapporti[marcia - 1] < limite * rapporti[marcia]
        ):
            consiglio = -1
    return marcia, consiglio


def scalata(b, dati):
    """Stima a velocità costante del regime dopo una scalata di un rapporto."""
    if not dati or b[204] or b[201] or not b[192]:
        return None
    rapporti = dati[0]
    m, _ = stato(b, dati)
    if not 1 < m < len(rapporti) or not rapporti[m] or (b[202] and b[190] != m - 1):
        return None
    return (m - 1, round(unpack_from("<H", b, 34)[0] * rapporti[m - 1] / rapporti[m]))


def disegna(s, b, sim, it):
    rpm = unpack_from("<H", b, 34)[0]
    dati = profilo(sim)
    busy = bool(b[202])
    if dati:
        rapporti, porte, giu, su, limite = dati
        marcia, freccia = stato(b, dati)
    else:
        marcia, freccia, su, limite = b[190], 0, 10500, 13200
    rect(s, 1, 5, 118, 71, 32)
    rischio = scalata(b, dati)
    if rpm > limite:
        rect(s, 158, 7, 119, 32, 21)
        text(s, "MAX", 8, 119, 255, 8, False, True)
    else:
        text(s, "GIRI" if it else "RPM", 8, 119, 222, 8)
    text(s, "A" if b[204] else "M", 32, 119, 105, 8, False, True)
    text(s, str(rpm), 8, 130, 250 if rpm <= limite else 255, 10, False, True)
    rect(s, 12, 40, 120, 21, 21)
    if dati:
        xs, ys = zip(*porte)

        def xy(x, y):
            def scala(v, a):
                return round(
                    14 * max(0, min(1, (v - min(a)) / max(1, max(a) - min(a))))
                )

            return 43 + scala(x, xs), 123 + scala(y, ys)

        centro = xy(*porte[0])[1]
        line(s, 229, 43, centro, 57, centro)
        for i, p in enumerate(porte[1:], 1):
            x, y = xy(*p)
            line(s, 229, x, centro, x, y)
            pericolo = rischio and rischio[0] == i and rischio[1] > limite
            rect(
                s,
                175 if pericolo else 99 if busy and i == b[190] else 244,
                x - 1,
                y - 1,
                3,
                3,
            )
        x, y = xy(unpack_from("<h", b, 52)[0], unpack_from("<h", b, 56)[0])
        rect(s, 2, x - 2, y - 2, 5, 5)
        rect(s, 99 if busy else 221, x - 1, y - 1, 3, 3)
        dot(s, 255, x - 1, y - 1)
    if busy:
        text(s, str(b[190]), 68, 119, 99, 10, True, True)
        text(s, str(marcia) if marcia else "N", 68, 130, 250, 9, True, True)
    else:
        text(s, str(marcia) if marcia else "N", 68, 123, 105, 13, True, True)
        if freccia:
            y = 120 if freccia > 0 else 140
            for j in range(3):
                line(
                    s,
                    179 if freccia > 0 else 221,
                    68 - j,
                    y + j * freccia,
                    68 + j,
                    y + j * freccia,
                )
    for i in range(22):
        soglia = i * limite / 22
        col = 179 if i == 21 or soglia >= su else 99 if soglia >= 0.86 * su else 221
        if rpm > limite:
            col = 175 if i % 2 else 190
        rect(s, col if rpm > soglia else 19, 8 + i * 3, 143, 2, 4)
