"""Verifica di schede, radio e livree a parità di modello."""

from piloti import *
from atlante import mesh
from struct import pack_into
import subprocess

pg.font.init()


def stato(z, urto=False, esito=0):
    a = bytearray(208)
    pack_into("<iii", a, 0, 0, 512, 64 * z)
    a[200] = int(urto)
    a[201] = esito
    return bytes(a)


def main():
    assert len({mesh("COUN:0", p)[1].tobytes() for p in TINTA[1:]}) == 6
    assert len({dati()[f"s{i}"].tobytes() for i in range(1, 7)}) == 6
    for it in (True, False):
        sheet = pg.Surface((800, 720))
        profili = Scuderia(it)
        for i in range(1, 7):
            profili.tasto(pg.K_1 + i - 1)
            assert profili.i == i
            profili.tick = 1340
            s = profili.frame(0)
            assert s.get_bitsize() == 8 and s.get_size() == (400, 240)
            sheet.blit(s, ((i - 1) % 2 * 400, (i - 1) // 2 * 240))
            r = Radio()
            for t, z, hit, esito, ev in [
                (0, -130, 0, 0, 3),
                (75, -130, 0, 0, 3),
                (78, 40, 0, 0, 3),
                (80, 120, 0, 0, 5),
                (155, 120, 0, 0, 5),
                (159, -40, 0, 0, 5),
                (160, -120, 0, 0, 6),
                (164, 0, 1, 0, 4),
                (180, 0, 0, 1, 8),
                (0, 0, 0, 0, 3),
                (1, 0, 0, 3, 7),
            ]:
                r.aggiorna("test", i, t, 20, stato(0), stato(z, hit, esito))
                assert r.evento == ev
                assert font(10, True).size(voce(i, ev, it))[0] < 250
                for j in range(12):
                    r.tick = t + j * 3
                    assert r.fascia(pg.Surface((400, 200)), it).get_size() == (400, 244)
                r.tick = t
            r.aggiorna("test", 0, 200, 20, stato(0), b"")
            assert not r.id
            r.aggiorna("prova", i, 0, 20, stato(0), stato(0))
            b = bytearray(stato(0))
            b[43] = 140
            b[188 if i == 1 else 189] = 1
            pack_into("<h", b, 32, 40)
            r.aggiorna("prova", i, 90, 20, stato(0), b)
            assert r.evento == 9 and font(10, True).size(voce(i, 9, it))[0] < 250
            r.aggiorna("prova", i, 200, 20, stato(0), b)
            assert r.inizio == 90
        pg.image.save(sheet, "Piloti" + ("IT" if it else "EN") + ".png")
        profili.tasto(pg.K_SPACE)
        t = profili.tick
        profili.frame(0.1)
        assert t == profili.tick
        profili.tasto(pg.K_r)
        assert profili.tick == 0 and profili.play
    print("OK")


if __name__ == "__main__":
    main()
