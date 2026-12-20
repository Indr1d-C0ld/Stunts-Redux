"""Camera 3D indipendente. La simulazione DOS è l'unica fonte delle pose."""

from math import sin, cos, tau
from struct import unpack_from
import ctypes as C
from functools import lru_cache
import json
import segnaletica
import numpy as np
import pygame as pg
from atlante import superfici_usurate, engine, mesh, FORME, PAL, ROOT, NOMI
from orizzonti import animazione, fascia, TEMI
from cinematica import Cinematica, meccanica, passaruota
from officina import piega
from piloti import TINTA
from contatti import assi, posizione
from distacco import scopri, rottami
from particelle import nube

ELEMENTI, PENDII = json.loads((ROOT / "grafica/elementi.json").read_text())
DIZ = {key[2:]: key for key in FORME if key[0] in "12"}


class Istanza(C.Structure):
    _fields_ = [
        ("v", C.c_void_p),
        ("f", C.c_void_p),
        ("nv", C.c_int),
        ("nf", C.c_int),
        ("pose", C.c_float * 21),
    ]


engine.circuit.argtypes = [
    C.c_void_p,
    C.c_int,
    C.c_int,
    C.c_void_p,
    C.c_void_p,
    C.c_int,
    C.c_float,
    C.c_float,
    C.c_float,
    C.c_void_p,
]
engine.circuit.restype = C.c_int
engine.circuit_weather.argtypes = engine.circuit.argtypes + [
    C.c_void_p,
    C.c_float,
    C.c_void_p,
]
engine.circuit_weather.restype = C.c_int
from meteo import atmosfera, pioggia, notte, fulmine


@lru_cache(1)
def tavolozza(i):
    colori = sorted(
        set(np.unique(pg.surfarray.array2d(fascia(i))).tolist())
        | set(TEMI[i])
        | {0xFFFFFF}
    )
    assert len(colori) <= 64
    pal = PAL[:192] + [tuple(int(c) >> b & 255 for b in (16, 8, 0)) for c in colori]
    terreno = [
        (0x5E263D, 0xC96A40),
        (0x16344B, 0x37857F),
        (0x293461, 0x93BAD2),
        (0x181536, 0x62437B),
        (0x1E3334, 0x769654),
    ]
    a, b = terreno[i]
    pal[160:168] = [
        tuple(map(int, c))
        for c in np.linspace(
            [(a >> n) & 255 for n in (16, 8, 0)],
            [(b >> n) & 255 for n in (16, 8, 0)],
            8,
        )
    ]
    lut = np.zeros(1 << 24, dtype="u1")
    lut[colori] = np.arange(len(colori)) + 192
    return lut, pal


@lru_cache(3)
def cielo(i, f):
    lut, pal = tavolozza(i)
    return np.ascontiguousarray(lut[animazione(i, f)]), pal


@lru_cache(None)
def forma(key, mat):
    raw, f, _, size = mesh(key, mat)
    faces = f.copy()
    # I materiali stradali non devono essere trattati come vernice.
    for j, (_, _, mats, ids) in enumerate(FORME[key][1]):
        m = mats[mat % len(mats)]
        if m in (101, 102, 103, 104, 105):
            faces[j, 2:4] = 20, 15
        if key in ("2:elrd", "2:elsp", "2:brid", "2:ramp", "2:sram") and m in (22, 23):
            faces[j, 2:4] = 16, 3
        if key in (
            "1:road",
            "1:bank",
            "2:ramp",
            "2:elrd",
            "2:elsp",
            "2:rdup",
            "2:sram",
            "2:brid",
        ) and m in (19, 22, 23, 25, 28):
            faces[j, 3] = 17
        if key == DIZ["barr"]:
            faces[j, 3] = 24
        if key == DIZ["barn"] and m in (4, 12):
            faces[j, 3] = 25
        if key == DIZ["elrd"] and m == 31:
            faces[j, 3] = 26
        if key in (DIZ["rest"], DIZ["gass"]) and m == 42:
            faces[j, 3] = 27
        if key == DIZ["tree"] and m in (98, 99):
            faces[j, 3] = 28
        if key == DIZ["tunn"] and m in (32, 35, 36):
            faces[j, 3] = 22 if m == 32 else 21
        if key == "1:fini" and m == 15:
            faces[j, 3] = 18
        if key == "1:offi" and m in (0, 31, 32):
            faces[j, 3] = 19
        if key == "1:vcor" and m == 4:
            faces[j, 3] = 20
        if m == 24:
            faces[j, 2:4] = 5, 7
        if key == "1:loop" and m in (22, 23):
            faces[j, 2:4] = 13, 10
    faces[faces[:, 2] >= 24, 2] = 5
    return raw, faces, max(120, size)


def oggetto(v, f, p, axes, scale, radius, anim=0):
    return Istanza(
        v.ctypes.data,
        f.ctypes.data,
        len(v),
        len(f),
        (*p, *axes[0], *axes[1], *axes[2], scale, radius, anim),
    )


class Pista:
    def __init__(self, trk, segnali=()):
        assert len(trk) >= 1801 and trk[900] < 5
        self.trk = trk
        self.tema = trk[900]
        self.carico = []
        self.celle = {}
        self.alterati = set()
        self.refs = []
        self.ignoti = set()
        rot = [assi((-j * 256, 0, 0)) for j in range(4)]

        def aggiungi(name, x, y, z, ang=0, mat=0):
            k = DIZ[name]
            v, f, size = forma(k, mat)
            anim = (
                1
                if name == "wind"
                else 2
                if name in ("tree", "palm", "flag")
                else 3
                if name == "boat"
                else 4
                if name
                in "barn gass barr elrd brid offi tunn loop ramp sram cact rest elsp vcor pipe pip2".split()
                else 0
            )
            self.refs.append((v, f))
            self.carico.append(oggetto(v, f, (x, y, z), rot[ang], size, size * 2, anim))

        for j in range(30):
            for i in range(30):
                cod = trk[30 * j + i]
                h = trk[901 + 30 * (29 - j) + i]
                x, z = 512 + i * 1024, 512 + j * 1024
                y = 450 if h == 6 else 0
                if h != 1:
                    aggiungi("high", x, y - 2, z)
                if 1 <= h <= 18 and h != 6:
                    name, ang, *_ = ELEMENTI[215 + h]
                    aggiungi(name, x, 0, z, ang)
                if cod in (0, 253, 254, 255):
                    continue
                cod = PENDII.get(f"{h}:{cod}", cod)
                if cod >= len(ELEMENTI):
                    self.ignoti.add(cod)
                    continue
                for _ in range(2):
                    name, ang, span, mat, second = ELEMENTI[cod]
                    if name not in DIZ:
                        self.ignoti.add(cod)
                        break
                    dx = 512 if span & 2 else 0
                    dz = -512 if span & 1 else 0
                    self.celle.setdefault(i + 30 * j, len(self.carico))
                    aggiungi(name, x + dx, y, z + dz, ang, mat if mat != 255 else 0)
                    if not second:
                        break
                    cod = second
        self.segnali = segnali
        self.indici = {}
        for idx, segnale in enumerate(segnali):
            if segnale is None:
                continue
            x, y, z, tipo, ang = segnale
            self.indici[idx] = len(self.carico)
            aggiungi(("sigl", "sigr")[tipo], x, y, z, ang // 256)
        self.rotti = ()
        self.batch = (Istanza * (len(self.carico) + 42))(*self.carico)
        self.mem = None
        self.ultimo = None
        self.rig = None
        self.tick = None
        self.movimenti = {}

    def aggiorna_scenario(self, d, t, hz):
        tracce = d.scenario if d else {}
        for j in self.alterati:
            self.batch[j] = self.carico[j]
        self.alterati.clear()
        for cella, (inizio, energia, stato, x, z, codice, fatale) in tracce.items():
            j = self.celle.get(cella)
            if j is None or self.trk[cella] != codice or t < inizio:
                continue
            base = np.array(self.carico[j].pose[:12]).reshape(4, 3)
            p, A = posizione(stato)
            direzione = x * A[0] + z * A[2]
            punto = p + direzione * 37
            locale = base[1:] @ (punto - base[0])
            verso = base[1:] @ direzione
            age = min(1.0, (t - inizio) / hz / 0.65)
            # q5 = punto locale e intensità. q6 = direzione XZ e fase.
            tipo = 1 if codice in (115, 116) else 2 if codice in (151, 152, 153) else 0
            fase = tipo + age * 0.99 if fatale and tipo else 0.0
            self.batch[j].pose[15:21] = [
                locale[0],
                locale[2],
                min(1.0, energia / 75),
                verso[0],
                verso[2],
                fase,
            ]
            self.alterati.add(j)

    def frame(
        self,
        car,
        b,
        t,
        hz,
        d=None,
        rivale=None,
        orbit=0,
        cartelli=((), ()),
        pilota=0,
        livrea=None,
        fantasma=False,
        meteo=0,
        abbaglianti=False,
        lampi=True,
        clima=None,
    ):
        stamp = (
            car,
            b,
            t,
            hz,
            orbit,
            rivale,
            d,
            cartelli,
            pilota,
            livrea,
            fantasma,
            meteo,
            abbaglianti,
            lampi,
            clima,
        )
        if self.ultimo == stamp:
            return self.mem
        if meteo == 5:
            from meteo import evoluzione

            meteo, *clima = evoluzione(t / hz)
        sera, rovescio, velo = clima or (0, 1, 1)
        p, axes = posizione(b)
        # Smorzamento temporale nello spazio delle basi, non sugli angoli di Eulero.
        if self.tick is not None and 0 < t - self.tick <= hz * 0.25:
            q = 0.38 ** ((t - self.tick) * 20 / hz)
            candidate = self.rig * q + axes * (1 - q)
            forward = candidate[2] / np.linalg.norm(candidate[2])
            right = np.cross(candidate[1], forward)
            if np.linalg.norm(right) > 0.01:
                right /= np.linalg.norm(right)
                self.rig = np.stack((right, np.cross(forward, right), forward))
            else:
                self.rig = axes
        elif self.tick != t:
            self.rig = axes
        self.tick = t
        right, up, forward = self.rig
        # Inclinazione rispetto alla vettura per vedere il piano davanti al muso.
        look = forward * cos(orbit) + right * sin(orbit)
        side = right * cos(orbit) - forward * sin(orbit)
        vicina = orbit == 2.18
        inc = 0.21 if vicina else 0.26
        cam = np.array(
            [
                p + up * 31 - look * 108 if vicina else p + up * 88 - look * 195,
                side,
                up * cos(inc) + look * sin(inc),
                look * cos(inc) - up * sin(inc),
            ],
            dtype="f",
        )
        if orbit == Regia.duello and rivale:
            # Segui il punto medio durante il sorpasso. Sfuma la correzione in lontananza.
            q, _ = posizione(rivale[1])
            delta = q - p
            distanza = np.linalg.norm(delta)
            peso = float(np.clip((520 - distanza) / 200, 0, 1))
            peso = peso * peso * (3 - 2 * peso)
            inclinazione = 0.72
            cam[2] = up * cos(inclinazione) + look * sin(inclinazione)
            cam[3] = look * cos(inclinazione) - up * sin(inclinazione)
            # La distanza cresce soprattutto quando una delle due auto si avvicina all'obiettivo.
            margine = max(
                0.8 * abs(delta @ cam[1]), 1.25 * abs(delta @ cam[2])
            ) + 0.5 * abs(delta @ cam[3])
            cam[0] = (
                p
                + up * 4
                + delta * (0.5 * peso)
                - cam[3] * (167 + min(370, margine) * peso)
            )
        if d and d.incidente is not None and 0 <= t - d.incidente < hz * 0.8:
            # Segui il rimbalzo conservando in campo il punto di contatto.
            for tick, _, stato, x, z, _, fatale in d.scenario.values():
                if not fatale or tick != d.incidente:
                    continue
                q, A = posizione(stato)
                fase = min(1.0, (t - tick) / (0.34 * hz))
                fase = fase * fase * (3 - 2 * fase)
                direzione = A[0] * x + A[2] * z
                target = p * 0.58 + (q + direzione * 45) * 0.42 + up * 30
                asse = A[2] * cos(orbit) + A[0] * sin(orbit)
                camera = p + up * 106 - asse * 226
                cam[0] += fase * (camera - cam[0])
                f = target - cam[0]
                f /= max(1.0, np.linalg.norm(f))
                f = cam[3] * (1 - fase) + f * fase
                f /= max(0.001, np.linalg.norm(f))
                r = np.cross(up, f)
                if np.linalg.norm(r) > 0.01:
                    r /= np.linalg.norm(r)
                    cam[1:] = [r, np.cross(f, r), f]
                break
        count = len(self.carico)
        refs = []

        self.aggiorna_scenario(d, t, hz)
        rotti, pezzi = cartelli
        if rotti != self.rotti:
            for idx, j in self.indici.items():
                self.batch[j].nv = 0 if idx in rotti else self.carico[j].nv
            self.rotti = rotti
        for k, pos, ang in pezzi[:24]:
            v, f, size = forma(DIZ[f"exp{k}"], 0)
            refs.append((v, f))
            self.batch[count] = oggetto(v, f, pos, assi(ang), size, 64)
            count += 1

        def auto(nome, stato, livrea, danni=None, seconda=False):
            nonlocal count
            centro, assi_auto = posizione(stato)
            immersione = 0
            if stato[201] == 2 and danni and danni.incidente is not None:
                # Affondamento solo visivo. La camera segue ancora il centro DOS.
                immersione = min(1, max(0, (t - danni.incidente) / (hz * 1.12)))
                centro = centro - [0, 34 * immersione**1.45, 0]
                assi_auto = assi((0, -32 * sin(immersione * 3.14159), 0)) @ assi_auto
            if danni and danni.impatto:
                tick, scarto = danni.impatto
                eta = (t - tick) / hz
                if 0 <= eta < 0.18:
                    # Visualizza la posa provata nel passo di collisione e riassorbi
                    # lo scarto rispetto al centro DOS senza spostare la simulazione.
                    centro = centro + scarto * (1 - eta / 0.18) ** 2
            v, f, _, _ = mesh(nome + ":0", livrea)
            moto = (
                danni.moto
                if danni
                else self.movimenti.setdefault((nome, seconda), Cinematica())
            )
            if not danni:
                moto.passo(nome, stato, t, hz)
            deformata, usura = piega(nome, danni, stato, moto)
            v = np.ascontiguousarray(deformata * abs(v[:, 2]).max(), dtype="f")
            if danni and danni.persi:
                for punti, poligoni, pos in rottami(nome, danni, f):
                    refs.append((punti, poligoni))
                    self.batch[count] = oggetto(
                        punti, poligoni, pos, np.eye(3), 128, 60, 3
                    )
                    count += 1
                f = scopri(f, nome, danni.persi)
            f = superfici_usurate(f, usura, danni.vetro if danni else 0)
            f = meccanica(f, nome, moto, stato, danni.scocca if danni else None)
            if meteo in (3, 4):
                from guasti import LUCI

                for lato, ids in enumerate(LUCI[nome]):
                    for j in ids:
                        if f[j, 0] and (not danni or danni.scocca[lato] < 19):
                            if lato < 2:
                                f[j, 2:4] = 23, 36
                            elif f[j, 3] == 31 and not f[j, 2]:
                                f[j, 2] = 2
            from distacco import articola

            v, f = articola(passaruota(nome, v), f, nome, danni)
            v = np.ascontiguousarray(v * 0.05, dtype="f")
            refs.append((v, f))
            self.batch[count] = oggetto(
                v,
                f,
                centro - assi_auto[1] * 7,
                assi_auto,
                54,
                90,
                -3 if seconda and fantasma else -2 if immersione > 0.14 else -1,
            )
            count += 1

        def effetti(danni, nome, stato, centro):
            nonlocal count
            segni = danni.battistrada.impronte(danni, centro)
            if segni:
                refs.append(segni)
                self.batch[count] = oggetto(*segni, centro, np.eye(3), 128, 4000)
                count += 1
            fx = nube(danni, nome, centro, stato, danni is not d)
            if fx:
                refs.append(fx)
                self.batch[count] = oggetto(*fx, centro, np.eye(3), 128, 400)
                count += 1

        if d is not None:
            chiazze = d.olio.disegna(t, hz, p)
            if chiazze:
                refs.append(chiazze)
                self.batch[count] = oggetto(*chiazze, p, np.eye(3), 128, 4000)
                count += 1
            effetti(d, car, b, p)
        if rivale and rivale[0] in NOMI:
            avv = d.rivale if d is not None else None
            if avv and (
                avv.prima != rivale[1] or avv.identita != rivale[0] or avv.tick != t
            ):
                avv = None
            if avv:
                effetti(avv, *rivale, posizione(rivale[1])[0])
            auto(*rivale, TINTA[pilota], avv, seconda=True)
        auto(car, b, (2 if car == "PMIN" else 0) if livrea is None else livrea, d)
        sky, pal = cielo(self.tema, (t * 10 // hz) % (768 if self.tema < 2 else 24))
        buf = np.zeros((200, 320), dtype="u1")
        fari = None
        if meteo in (3, 4):
            pal, fari = notte(
                pal, meteo, t, hz, d, abbaglianti, lampi and rovescio > 0.55, sera, velo
            )
        elif meteo:
            pal, lut = atmosfera(tuple(map(tuple, pal)), meteo)
        self.pixel_auto = engine.circuit_weather(
            buf.ctypes.data,
            320,
            200,
            cam.ctypes.data,
            self.batch,
            count,
            232,
            t / hz,
            d.fase_ruote if d else t * 0.25,
            sky.ctypes.data,
            lut.ctypes.data if meteo in (1, 2) else None,
            0.00165 if meteo == 1 else 0.0045,
            fari.ctypes.data if fari is not None else None,
        )
        s = pg.image.frombuffer(buf.tobytes(), (320, 200), "P")
        s.set_palette(pal)
        if meteo == 4 and lampi and rovescio > 0.55:
            fulmine(s, (0, 0, 320, 200), t, hz)
        if meteo in (1, 4):
            pioggia(s, (0, 0, 320, 200), t, hz, b[43], intensita=rovescio)
        self.ultimo = stamp
        self.mem = s
        return s


class Regia:
    """Legge la pista corrente, anche quando incorporata in un RPL."""

    duello = 1.12
    angoli = (0.0, -0.64, 0.64, 3.14159265, 2.18, duello)

    def __init__(self):
        self.pista = None
        self.indice = 0
        self.identita = None

    def disegna(self, panel):
        if panel.last is None or panel.modello not in NOMI:
            return None
        tick, hz = panel.last[:2]
        ds = panel.ds
        read = panel.read
        mode = read(ds + 0xA642, 1)
        if mode not in (b"\0", b"\2") or read(ds + 0x186, 1) != b"\1":
            return None
        if mode == b"\0" and tick == 0:
            return None
        b = panel.carrozzeria
        if b[201] != 0:
            stop = panel.danni.incidente
            if not (
                panel.abilita
                and b[201] in (1, 2)
                and stop is not None
                and 0 <= tick - stop < hz * (1.2 if b[201] == 2 else 0.8)
            ):
                return None
        ptr = read(ds + 0x95D2, 4)
        if len(ptr) != 4:
            return None
        ofs, seg = unpack_from("<HH", ptr)
        trk = read(seg * 16 + ofs, 1802)
        if len(trk) != 1802 or trk[900] > 4 or max(trk[901:1801]) > 18:
            return None
        identita = (mode, panel.track, panel.modello)
        if self.pista is None or trk != self.pista.trk or self.identita != identita:
            self.pista = Pista(trk, segnaletica.elenco(read, ds))
            self.identita = identita
        rivale = None
        if read(ds + 0x923A, 1) != b"\0":
            nome = read(ds + 0x923B, 4).decode("ascii", "replace")
            altro = read(ds + 0x8F46, 208)
            if nome in NOMI and len(altro) == 208:
                rivale = nome, altro
        pilota = panel.radio.id
        fantasma = False
        coppa = getattr(panel, "coppa", None)
        if not rivale and mode == b"\0" and coppa and panel.segnale:
            ombra = coppa.posa(tick + panel.riporto, hz)
            if ombra:
                pilota, stato = ombra
                rivale = panel.modello, stato
                fantasma = True
        if not rivale and self.indice == len(self.angoli) - 1:
            self.indice = 0
        angolo = self.angoli[self.indice]
        return self.pista.frame(
            panel.modello,
            b,
            tick,
            hz,
            panel.danni if panel.abilita else None,
            rivale,
            angolo,
            segnaletica.stato(read, ds, self.pista.segnali),
            pilota,
            getattr(panel, "livree", {}).get(panel.modello),
            fantasma,
            getattr(panel, "meteo", 0),
            getattr(panel, "abbaglianti", False),
            getattr(panel, "lampi", True),
            (
                getattr(panel, "sera", 0),
                getattr(panel, "rovescio", 1),
                getattr(panel, "velo", 1),
            ),
        )
