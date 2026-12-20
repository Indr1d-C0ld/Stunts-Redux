"""Profilo MT-32 locale e strato campionato opzionale a 48 kHz."""

from pathlib import Path
from contextlib import contextmanager, ExitStack
import os, sys
import numpy as np
from temporale import Temporale
from pneumatici import Pneumatici
from colpi_audio import Colpi
from math import cos, sin, tau, sqrt
from struct import unpack_from

ROOT = Path(__file__).resolve().parent


@contextmanager
def roland(drive, enabled):
    if not enabled:
        yield False
        return
    root = Path(os.environ.get("STUNTS_MT32", ROOT / "roms"))
    roms = [
        (root / "ctrl_mt32_1_07.rom", root / "pcm_mt32.rom"),
        (root / "MT32_CONTROL.ROM", root / "MT32_PCM.ROM"),
    ]
    pair = next(
        (
            p
            for p in roms
            if all(f.is_file() for f in p)
            and p[0].stat().st_size in (65536, 131072)
            and p[1].stat().st_size in (524288, 1048576)
        ),
        None,
    )
    links = [drive / "MT32TROL.ROM", drive / "MT32_PCM.ROM"]
    cfg = drive / "SETUP.DAT"
    old = cfg.read_bytes()
    if not pair or any(os.path.lexists(f) for f in links) or b"/ssb" not in old:
        print("MT-32 non disponibile / unavailable. DOS audio.", file=sys.stderr)
        yield False
        return
    with ExitStack() as stack:
        for f, source in zip(links, pair):
            f.symlink_to(source.resolve())
            stack.callback(f.unlink, missing_ok=True)
        stack.callback(cfg.write_bytes, old)
        cfg.write_bytes(
            old.replace(b"rem 4 4 ", b"rem 4 5 ", 1).replace(b"/ssb", b"/smt", 1)
        )
        yield True


class Motori:
    def __init__(self, loops=None, gomme=False, colpi=False):
        self.temporale = Temporale()
        self.colpi = Colpi() if colpi else None
        self.gomme = Pneumatici(loops is not None) if gomme else None
        if loops is None:
            with np.load(ROOT / "audio/motori.npz") as z:
                loops = dict(z)
        self.loops = loops
        self.rivale = None
        self.ultimo = None
        self.pan = 0.0
        self.doppler = 1.0
        self.distanza = None

        self.pos = np.zeros(3)
        self.rpm = 0
        self.level = 0
        self.bank = None
        self.offset = 0.0

    def render(self, car, b, n, volume_dos=1.0, tono=1.0):
        if not n:
            return np.empty(0)
        bank = "250" if car in ("COUN", "LM02", "JAGU") else "F40"
        if bank != self.bank:
            self.pos[:] = self.offset
            self.rpm = self.level = 0
            self.bank = bank
        rpm = int.from_bytes(b[34:36], "little")
        target = np.clip(rpm, 700, 11000) * tono
        if not self.rpm:
            self.rpm = target
        t = np.arange(1, n + 1) / 48000
        curva = target + (self.rpm - target) * np.exp(-t / 0.042)
        self.rpm = curva[-1]
        volume = (
            (0.045 + 0.048 * bool(b[189]) + min(0.048, rpm * 0.000006))
            if rpm and not b[201]
            else 0
        )
        volume *= volume_dos
        gain = volume + (self.level - volume) * np.exp(-t / 0.035)
        self.level = gain[-1]
        # Incrocio a potenza costante, tre bande di regime per famiglia.
        punti = (2200, 4300, 7100) if bank == "250" else (1900, 3200, 6600)
        u = np.interp(curva, punti, [0, 1, 2])
        y = np.zeros(n)
        for i, base in enumerate(punti):
            x = self.loops[bank + str(i)]
            phase = self.pos[i] + np.cumsum(np.clip(curva / base, 0.44, 1.85))
            self.pos[i] = phase[-1] % len(x)
            w = np.cos(np.minimum(1, abs(u - i)) * np.pi * 0.5)
            if np.max(w) < 1e-6:
                continue
            k = phase.astype(int)
            y += w * (
                x[k % len(x)] * (1 - (phase - k)) + x[(k + 1) % len(x)] * (phase - k)
            )
        return y * gain

    def posizione(self, b, r, t, hz):
        x, y, z = unpack_from("<3i", b)
        a, h, c = unpack_from("<3i", r)
        dx, dy, dz = (a - x) / 64, (h - y) / 64, (c - z) / 64
        yaw = unpack_from("<h", b, 24)[0] * tau / 1024
        dist = sqrt(dx * dx + dy * dy + dz * dz)
        if self.ultimo != t:
            # Come nel DOS la variazione della distanza agisce sulla nota.
            self.doppler = 1.0
            if self.ultimo is not None and 0 < t - self.ultimo <= hz * 0.25:
                velocita = (self.distanza - dist) * hz / (t - self.ultimo)
                self.doppler = 6000 / (6000 - np.clip(velocita, -900, 900))
            self.ultimo = t
            self.distanza = dist
        lato = (dx * cos(yaw) + dz * sin(yaw)) / max(32, dist)
        return dist, 0.90 * lato

    def combina(
        self,
        pcm,
        car,
        segnale,
        rivale=None,
        livelli=(1.0, 1.0),
        danni=None,
        meteo=0,
        rovescio=1.0,
    ):
        if not segnale or not segnale[0]:
            self.rpm = self.level = self.pan = 0
            self.ultimo = self.rivale = None
            if self.colpi and self.colpi.tick is not None:
                self.colpi = Colpi()
            if self.gomme and self.gomme.tick is not None:
                self.gomme = Pneumatici()
            return pcm
        t, hz, b = segnale
        native = np.frombuffer(pcm, "<i2").reshape(-1, 2)
        n = len(native)
        if not n:
            return pcm
        if self.ultimo is not None and t < self.ultimo:
            self.rpm = self.level = self.pan = 0
            self.ultimo = self.rivale = None
        motor = self.render(car, b, n, livelli[0])
        layer = np.repeat(motor[:, None], 2, axis=1)
        if meteo == 4:
            layer += self.temporale.mix(n, t, hz, b[43]) * rovescio
        else:
            self.temporale.pos = None
        if self.gomme:
            layer += self.gomme.render(b, t, hz, n, livelli[0], danni=danni)
        if self.colpi:
            layer += self.colpi.render(b, t, hz, n, danni)
        if rivale:
            nome, r = rivale
            if self.rivale is None:
                self.rivale = Motori(
                    self.loops,
                    gomme=self.gomme is not None,
                    colpi=self.colpi is not None,
                )
                self.rivale.offset = 9737
            dist, lato = self.posizione(b, r, t, hz)
            pan = lato + (self.pan - lato) * np.exp(-np.arange(1, n + 1) / 1440)
            self.pan = pan[-1]
            livello = (
                livelli[1] * 0.83 / (1 + (dist / 360) ** 1.4) if dist < 6000 else 0
            )
            altro = self.rivale.render(nome, r, n, livello, self.doppler)
            if self.rivale.gomme:
                layer += self.rivale.gomme.render(
                    r, t, hz, n, livello, pan, getattr(danni, "rivale", None)
                )
            if self.rivale.colpi:
                attenuazione = 0.7 / (1 + (dist / 360) ** 1.4) if dist < 6000 else 0
                layer += self.rivale.colpi.render(
                    r, t, hz, n, getattr(danni, "rivale", None), attenuazione, self.pan
                )
            layer[:, 0] += altro * np.sqrt(1 - pan)
            layer[:, 1] += altro * np.sqrt(1 + pan)
        else:
            self.ultimo = self.rivale = None
            self.pan = 0
        # Mantiene ogni campione nativo, limita solo il contributo aggiunto.
        extra = np.rint(layer * 32768)
        spazio = np.where(
            extra > 0, 32767 - native.astype(float), 32768 + native.astype(float)
        )
        rapporto = np.minimum(1, spazio / np.maximum(abs(extra), 1)).min(axis=1)
        return (native + np.trunc(extra * rapporto[:, None])).astype("<i2").tobytes()

    def gara(self, pcm, p):
        if not p.attivo or not p.audio:
            return self.combina(pcm, "", None)
        segnale, rivale = p.audio
        if p.read(p.ds + 0x4EC3, 1) != b"\1":
            return self.combina(pcm, "", None)

        def livello(indirizzo):
            idx = int.from_bytes(p.read(p.ds + indirizzo, 2), "little")
            if idx >= 25:
                return 0.0
            voce = p.read(p.ds + 0x6364 + 76 * idx, 15)
            return (
                voce[14] / 127
                if len(voce) == 15 and voce[:2] == b"\1\1" and voce[14] <= 127
                else 0.0
            )

        return self.combina(
            pcm,
            p.modello,
            segnale,
            rivale,
            (livello(0x81F4), livello(0x891C) if rivale else 0),
            p.danni if getattr(p, "abilita", False) else None,
            getattr(p, "meteo", 0),
            getattr(p, "rovescio", 1),
        )
