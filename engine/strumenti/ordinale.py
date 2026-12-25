#!/usr/bin/env python3
"""Aggiunge ai caratteri del gioco il segno degli ordinali maschili (1º, 2º), che nei file FNT2 di partenza non c'era. Rilanciarlo non cambia niente."""
import os, struct, sys
CARTELLA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "data", "caratteri")
FORME = {
    "fosforo_5x7.fnt": [" ##  ", "#  # ", "#  # ", " ##  ", "     ", "#### "],
    "gost_a14.fnt": [" ## ", "#  #", "#  #", "#  #", " ## ", "    ", "####"],
    "gost_b10.fnt": [" ## ", "#  #", "#  #", " ## ", "    ", "####"],
    "gost_b7.fnt": ["###", "# #", "###", "   ", "###"],
    "stampino24.fnt": [" ##### ", "#######", "##   ##", "##   ##", "##   ##", "##   ##", "#######", " ##### ", "       ", "#######", "#######"],
}
for nome, righe in FORME.items():
    f = os.path.join(CARTELLA, nome)
    b = bytearray(open(f, "rb").read())
    n, p, c_e = b[9] | b[10] << 8, 11, False
    for _ in range(n):
        cp, w, h = struct.unpack_from("<IBB", b, p)
        c_e |= cp == 0xBA
        p += 7 + (w + 7) // 8 * h
    if c_e or p != len(b):
        print(nome, "ha già il segno" if c_e else "ha una coda che non conosco: lasciato stare"); continue
    w = len(righe[0])
    b += struct.pack("<IBBb", 0xBA, w, len(righe), 0)
    for r in righe:
        v = int("".join("1" if c == "#" else "0" for c in r).ljust((w + 7) // 8 * 8, "0"), 2)
        b += v.to_bytes((w + 7) // 8, "big")
    b[9], b[10] = (n + 1) & 255, (n + 1) >> 8
    with open(f, "wb") as o: o.write(b); o.flush(); os.fsync(o.fileno())
    print(nome, "aggiunto")
