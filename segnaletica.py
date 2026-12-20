"""Lettura della segnaletica generata da MCGA. Nessuna scrittura nella RAM DOS."""

from struct import unpack_from, iter_unpack


def elenco(read, ds):
    def tabella(a, n):
        ptr = read(ds + a, 4)
        if len(ptr) != 4:
            return b""
        off, seg = unpack_from("<HH", ptr)
        return read(seg * 16 + off, n)

    raw = read(ds + 0x9EC5, 1)
    if not raw or not 1 <= raw[0] <= 48:
        return ()
    n = raw[0]
    pos = tabella(0x72C0, n * 6)
    tipi = tabella(0xAC6C, n)
    angoli = tabella(0xA644, n * 2)
    griglia = tabella(0xA6E6, 900)
    if (len(pos), len(tipi), len(angoli), len(griglia)) != (6 * n, n, 2 * n, 900):
        return ()
    attivi = set(griglia)
    segnali = []
    for i, (x, y, z) in enumerate(iter_unpack("<hhh", pos)):
        ang = unpack_from("<H", angoli, 2 * i)[0]
        if (
            i not in attivi
            or tipi[i] > 1
            or ang not in (0, 256, 512, 768)
            or not (0 <= x < 30720 and 0 <= z < 30720)
        ):
            segnali.append(None)
        else:
            segnali.append((x, y, z, tipi[i], ang))
    return tuple(segnali)


def stato(read, ds, segnali):
    if not segnali:
        return (), ()
    flag = read(ds + 0x911E, 49)
    if len(flag) != 49:
        return (), ()
    rotti = tuple(i for i, s in enumerate(segnali) if s and flag[i])
    if not rotti or not flag[48]:
        return rotti, ()
    b = read(ds + 0x8D24, 0x917F - 0x8D24)
    if len(b) != 0x917F - 0x8D24:
        return rotti, ()

    def leggi(a, i, fmt="h", size=2):
        return unpack_from("<" + fmt, b, a - 0x8D24 + i * size)[0]

    pezzi = []
    for i in range(24):
        seg = leggi(0x9167, i, "B", 1) - 2
        k = leggi(0x914F, i, "B", 1)
        if seg not in rotti or k > 3 or not leggi(0x90B2, i):
            continue
        p = tuple(
            q + (leggi(a, i, "i", 4) >> 6)
            for q, a in zip(segnali[seg], (0x8D24, 0x8D84, 0x8DE4))
        )
        ang = tuple(leggi(a, i) for a in (0x9082, 0x9052, 0x9022))
        pezzi.append((k, p, ang))
    return rotti, tuple(pezzi)
