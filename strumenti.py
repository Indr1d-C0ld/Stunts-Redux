"""Lettura della RAM convenzionale MCGA e strumenti VGA laterali."""

from hashlib import sha256
from danni import Danni
from meteo import evoluzione
from aderenza import superficie, NOMI_FONDO, COLORI_FONDO
from cambio import disegna as quadro_cambio
from piloti import Radio
from orizzonti import leggi as leggi_vista

import ctypes as C
from struct import unpack_from
import pygame as pg
from scena import canvas, rect, line, dot, text, poly, font

FIRMA = bytes.fromhex("558bec83ec0457568b1e648ec43ebe9e268a01")


class Lettore:
    def __init__(self, core):
        self.core = core
        core.leggi.argtypes = [C.c_uint, C.c_uint, C.c_void_p]
        core.leggi.restype = C.c_bool

    def __call__(self, p, n):
        if not 0 <= p <= 655360 - n:
            return b""
        b = C.create_string_buffer(n)
        return b.raw if self.core.leggi(p, n, b) else b""


class Strumenti:
    def __init__(self, leggi, it=True):
        self.radio = Radio()
        self.adattivi = False
        self.danni = Danni()
        self.abilita = True
        self.read = leggi
        self.it = it
        self.ds = 0
        self.delay = 0
        self.track = None
        self.screen = canvas((80, 200))
        self.screen.set_palette_at(121, (130, 220, 85))
        self.last = None
        self.audio = None
        self.segnale = None
        self.attivo = False
        self.modello = ""
        self.angoli = (0, 0, 0)
        self.velocita = 0
        self.arrivo = 0
        self.variante = ""
        self.livree = {}
        self.ricambi = {}
        self.taratura = self.prese = 0
        self.sera = 0.0
        self.rovescio = self.velo = 1.0
        self.meteo = self.meteo_libero = self.mescola = 0
        self.abbaglianti = False
        self.lampi = True
        self.coppa = None

    def stato(self):
        self.audio = None
        self.segnale = None
        read = self.read
        if not self.ds:
            if self.delay:
                self.delay -= 1
                return
            self.delay = 40
            addr = read(0, 0x50000).find(FIRMA)
            if addr < 0x7008:
                return
            self.ds = addr - 0x4710 - 0x28F8 + 0x2B770
        ds = self.ds
        mode = read(ds + 0xA642, 1)
        if mode in (b"\1", b"\2"):
            self.attivo = True
        elif mode != b"\0" or not self.attivo or read(ds + 0x926A, 1) != b"\0":
            self.track = None
            return

        def u(p):
            return int.from_bytes(read(ds + p, 2), "little")

        def array(p, n):
            return read(u(p) + 16 * u(p + 2), n)

        hz = u(0x9260)
        n = u(0xA660)
        if hz not in (10, 20, 30, 40) or not 1 <= n <= 900:
            return
        q = read(ds + 0x8E64, 226)
        if len(q) != 226:
            return
        self.arrivo, self.arrivo_rivale = unpack_from("<HH", q, 2)
        self.extra = unpack_from("<H", q, 10)[0]
        self.riporto = u(0xA2B4)
        tick = unpack_from("<H", q)[0]
        x, y, z = unpack_from("<iii", q, 18)
        rpm = unpack_from("<H", q, 52)[0]
        self.modello = read(ds + 0x9234, 4).decode("ascii", "replace")
        self.carrozzeria = q[18:]
        self.angoli = unpack_from("<hhh", q, 42)
        self.vista = leggi_vista(read, ds)
        self.velocita = unpack_from("<H", q, 60)[0] >> 8
        gear = q[208]
        wheels = q[212:216]
        jumps = unpack_from("<H", q, 16)[0]
        name = read(ds + 0x9241, 8).split(b"\0")[0].decode("ascii", "replace")
        if gear > 6 or not name or not name.isprintable():
            return
        key = (name, n, u(0x9ECE))
        if self.track != key or tick == 0:
            dati_pista = array(0x95D2, 1802)
            self.variante = (
                sha256(dati_pista).hexdigest()[:12] if len(dati_pista) == 1802 else ""
            )
        if self.track != key:
            xx, yy = array(0x9ECC, n), array(0xA26A, n)
            if len(xx) != n or len(yy) != n or max(xx + yy) > 29:
                return
            nodes = [(11 + 2 * i, 18 + 2 * j) for i, j in zip(xx, yy)]
            edges = []
            for p in (0x75B2, 0x8178):
                b = array(p, 2 * n)
                if len(b) != 2 * n:
                    return
                for i, j in enumerate(unpack_from(f"<{n}h", b)):
                    if 0 <= j < n:
                        edges.append((nodes[i], nodes[j]))
            self.map = self.disegna_pista(name, edges, nodes[0])
            self.track = key
        coppia = None
        pilota = int.from_bytes(read(ds + 0x923A, 1), "little")
        if 1 <= pilota <= 6:
            coppia = (
                self.modello,
                read(ds + 0x923B, 4).decode("ascii", "replace"),
                read(ds + 0x8F46, 208),
            )
        self.radio.aggiorna(
            (key, self.modello, mode),
            pilota,
            tick,
            hz,
            q[18:],
            coppia[2] if coppia else b"",
            coppia[:2] if coppia else ("", ""),
        )
        if self.radio.id:
            ia = read(ds + 0x9119, 5)
            self.radio.obiettivo = (64 if ia[0] == 2 else ia[4]) if len(ia) == 5 else 0
        self.meteo = self.meteo_libero if mode == b"\0" else 0
        if mode == b"\0" and self.coppa and self.coppa.corre:
            self.meteo = self.coppa.tappa
        self.sera, self.rovescio, self.velo = 0.0, 1.0, 1.0
        if self.meteo == 5:
            self.meteo, self.sera, self.rovescio, self.velo = evoluzione(
                (tick + self.riporto) / hz
            )
        self.radio.tattica = None
        if self.radio.id and self.adattivi and self.abilita and mode == b"\0":
            from ritmo import risposta

            radar = self.radio.radar
            riv = self.danni.rivale
            self.radio.spinta, self.radio.tattica = risposta(
                pilota,
                q[18:],
                coppia[2],
                self.meteo,
                self.velo,
                radar.z if radar.visibile and abs(radar.angolo) < 30 else None,
                max(riv.telaio) if riv else 0,
            )
        if self.abilita:
            elemento = None
            if (
                (q[225] & 16 or q[219] == 1)
                and 0 <= x < 30 * 65536
                and 0 <= z < 30 * 65536
            ):
                id_cella = x // 65536 + 30 * (z // 65536)
                cod = read(u(0x95D2) + 16 * u(0x95D4) + id_cella, 1)
                if cod:
                    elemento = cod[0]
            self.danni.passo(
                tick,
                hz,
                q[18:],
                (name, self.modello, mode),
                mode == b"\0",
                coppia,
                elemento,
                meteo=self.meteo,
                mescola=self.mescola,
                velo=self.velo,
                taratura=self.taratura,
                prese=self.prese,
            )
            if not (self.coppa and self.coppa.corre):
                self.danni.kit = (
                    self.ricambi.get(self.modello, 0) if mode == b"\0" else 0
                )
            self.danni.livrea = self.livree.get(
                self.modello, 2 if self.modello == "PMIN" else 0
            )
            if self.danni.rivale:
                self.danni.rivale.pilota = self.radio.id
        if mode in (b"\0", b"\2"):
            self.audio = ((tick, hz, self.carrozzeria), coppia[1:] if coppia else None)
        if mode == b"\0":
            self.segnale = (tick, hz, self.carrozzeria)
        return (tick, hz, x, z, rpm, gear, wheels, jumps)

    def disegna_pista(self, name, edges, start):
        s = canvas((80, 200))
        s.fill(3)
        for y in range(0, 200, 2):
            line(s, 6, 0, y, 79, y)
        line(s, 220, 0, 0, 0, 199)
        line(s, 203, 1, 0, 1, 199)
        rect(s, 15, 4, 2, 73, 81)
        rect(s, 1, 5, 3, 71, 79)
        for i in range(6):
            line(s, 10, 10 + i * 10, 16, 10 + i * 10, 77)
            line(s, 10, 10, 17 + i * 10, 70, 17 + i * 10)
        text(s, name, 40, 4, 248, 9, True, True)
        for a, b in edges:
            pg.draw.line(s, 204, a, b, 3)
        for a, b in edges:
            pg.draw.line(s, 222, a, b)
        rect(s, 100, start[0] - 1, start[1] - 1, 3, 3)
        return s

    def draw(self):
        state = self.stato()
        self.last = state
        if state is None:
            return
        tick, hz, x, z, rpm, gear, wheels, jumps = state
        s = self.screen
        s.blit(self.map, (0, 0))
        u, v = 10 + x // 32768, 77 - z // 32768
        if 10 <= u < 70 and 17 <= v < 78:
            pg.draw.circle(s, 1, (u, v), 3)
            pg.draw.circle(s, 178 if tick % 10 < 6 else 196, (u, v), 2)
            dot(s, 255, u, v)
        if self.meteo in (3, 4):
            c = 222 if self.abbaglianti else 110
            rect(s, 3, 56, 70, 19, 10)
            pg.draw.arc(s, c, (65, 71, 7, 8), -1.6, 1.6, 2)
            line(s, c, 67, 71, 67, 78)
            for i in range(3):
                line(s, c, 59, 72 + 2 * i + (not self.abbaglianti), 65, 72 + 2 * i)
        if self.abilita and self.danni.battistrada.avviso >= tick:
            rect(s, 3, 5, 68, 49, 13)
            text(s, "AQUA", 8, 69, 219, 9, False, True)
            for i, a in enumerate(self.danni.battistrada.aqua):
                rect(
                    s,
                    222 if a > 0.08 else 17,
                    36 + (i in (1, 2)) * 7,
                    70 + (i > 1) * 5,
                    6,
                    4,
                )
        rect(s, 1, 5, 85, 71, 31)
        text(s, "TEMPO" if self.it else "TIME", 40, 86, 219, 8, True, True)
        cs = 100 * tick // hz
        text(
            s,
            f"{cs // 6000:02}:{cs // 100 % 60:02}.{cs % 100:02}",
            40,
            93,
            255,
            13,
            True,
            True,
        )
        text(s, f"{self.velocita:3d} MPH", 40, 107, 105, 8, True, True)
        quadro_cambio(s, self.carrozzeria, self.read(self.ds + 0xA6EA, 56), self.it)
        rect(s, 1, 5, 152, 71, 44)
        # Miniatura dall'alto. Ogni pneumatico mostra il relativo codice di contatto.
        poly(s, 152, (15, 158), (25, 158), (28, 164), (28, 186), (12, 186), (12, 164))
        rect(s, 187, 14, 160, 12, 24)
        rect(s, 8, 15, 168, 10, 11)
        rect(s, 211, 16, 169, 8, 3)
        rect(s, 168, 15, 173, 10, 5)
        rect(s, 3, 10, 186, 20, 3)
        line(s, 184, 10, 186, 29, 186)
        for i, w in enumerate(wheels):
            a, b = 9 + (i in (1, 2)) * 18, 162 + i // 2 * 15
            rect(s, COLORI_FONDO[min(5, w)], a, b, 4, 8)
            line(s, 3, a, b + 4, a + 3, b + 4)
        text(s, "SALTI" if self.it else "JUMPS", 54, 155, 221, 8, True, True)
        text(s, str(jumps), 54, 165, 251, 12, True, True)
        codice = superficie(wheels)
        label = NOMI_FONDO[not self.it][codice]
        nome = font(8).render(label, False, s.get_palette_at(COLORI_FONDO[codice]))
        s.blit(nome, (54 - nome.get_width() // 2, 182))
        return s
