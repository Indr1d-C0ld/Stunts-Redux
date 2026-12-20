"""Confronto fra gomme nuove, usurate, in volo e riparate."""

from struct import pack_into
import pygame as pg
from danni import Danni
from officina import quadro
from aderenza import FONDI


def campione(t, domanda, fondi):
    b = bytearray(208)
    b[43] = 100
    b[193] = sum(fondi)
    b[194:198] = bytes(fondi)
    pack_into("<hh", b, 68, domanda, 400)
    b[199] = int(domanda > 400)
    for i in range(4):
        pack_into("<hhh", b, 116 + 6 * i, i * 16, 2, 40 * t)
    return bytes(b)


def prova(car, usura, domanda, guida=True):
    d = Danni()
    d.passo(0, 20, campione(0, 0, [1] * 4), car, guida)
    d.gomme = [usura] * 4
    ok = 0
    for t in range(1, 101):
        d.passo(t, 20, campione(t, domanda, [1] * 4), car, guida)
        ok += int(d.filtro(276))
    return d, ok


if __name__ == "__main__":
    pg.font.init()
    for car in FONDI:
        nuovo, n = prova(car, 0, 350)
        usato, u = prova(car, 80, 350)
        piano, p = prova(car, 80, 100)
        replay, r = prova(car, 80, 350, False)
        assert n == r == 100 and u < p < 100
        assert not nuovo.battistrada.tracce and not piano.battistrada.tracce
        assert len(usato.battistrada.tracce) == 64
        assert usato.gomme == replay.gomme
        assert all(usato.battistrada.slitta)
        assert pg.image.tobytes(quadro(car, usato, True), "RGB") != pg.image.tobytes(
            quadro(car, usato, False), "RGB"
        )
        usato.passo(101, 20, campione(101, 540, [1, 0, 0, 1]), car, True)
        assert [i for i, f in enumerate(usato.battistrada.slitta) if f] == [0, 3]
        usato.passo(102, 20, campione(102, 540, [0] * 4), car, True)
        assert not any(usato.battistrada.slitta) and not usato.battistrada.taglio
        fermo = bytearray(campione(103, 0, [1] * 4))
        fermo[43] = 0
        usato.passo(103, 20, bytes(fermo), car, True)
        usato.assistenza()
        assert usato.sosta
        for t in range(104, 260):
            usato.passo(t, 20, bytes(fermo), car, True)
        assert not any(usato.gomme) and not usato.sosta
        usato.passo(260, 20, campione(260, 350, [1] * 4), car, True)
        assert not any(usato.battistrada.slitta)
        usato.passo(261, 20, campione(261, 550, [1] * 4), car, True)
        assert usato.battistrada.tracce
        usato.passo(0, 20, campione(0, 0, [1] * 4), car, True)
        assert not usato.battistrada.tracce and not usato.battistrada.fumo
    print(len(FONDI), n, p, u, r)
