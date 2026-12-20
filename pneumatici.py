"""Rumore di rotolamento e slittamento stereo a 48 kHz dai contatti MCGA."""

from functools import lru_cache
from pathlib import Path
from struct import unpack_from
import numpy as np


@lru_cache(1)
def banco():
    with np.load(Path(__file__).parent / "audio/gomme.npz") as z:
        return dict(z)


class Pneumatici:
    def __init__(self, rivale=False):
        self.campioni = banco()
        self.esterno = rivale
        self.fase = {k: 14609 if rivale else 0 for k in self.campioni}
        self.gain = {k: np.zeros(2) for k in self.campioni}
        self.tempo = 0
        self.prima = self.ultimo = None
        self.tick = None

    def render(self, b, t, hz, n, volume=1.0, pan=0.0, danni=None):
        if self.tick is not None and (t < self.tick or t - self.tick > hz * 0.3):
            self.__init__(bool(self.esterno))
        if self.tick != t:
            self.prima = self.ultimo if self.tick == t - 1 else None
            self.ultimo = bytes(b[194:198])
            self.tick = t
        fondi = b[194:198]
        eventi = b[207] & 6
        richiesta, limite = unpack_from("<hh", b, 68)
        forza = min(1.0, 0.48 + max(0, richiesta - limite) / max(1, richiesta))
        speed = min(1, b[43] / 115)
        target = {}

        def aggiungi(k, i, g):
            # Ordine delle gomme DOS AS, AD, PD, PS.
            lato = -0.36 if i in (0, 3) else 0.36
            pesi = target.setdefault(k, [0.0, 0.0])
            pesi[0] += g * (1 - lato)
            pesi[1] += g * (1 + lato)

        if b[43] and not b[201]:
            for i, f in enumerate(fondi):
                if not 1 <= f <= 4:
                    continue
                aggiungi(
                    ("", "strada", "ghiaia", "gelo", "erba")[f],
                    i,
                    (0, 0.016, 0.037, 0.021, 0.025)[f] * speed**0.7,
                )
                if danni and danni.tick == t:
                    # Attrito aggiuntivo della carcassa e slittamento supplementare.
                    piatta = 1 - danni.coperture.pressione[i] / 100
                    extra = 0 if eventi else danni.battistrada.slitta[i]
                    if piatta or extra:
                        aggiungi(
                            ("", "asfalto", "terra", "gelo", "erba")[f],
                            i,
                            speed**0.55 * (0.041 * piatta + 0.047 * extra),
                        )
            # Il codice di slittamento è calcolato prima dei nuovi appoggi.
            vecchi = self.prima if self.prima is not None else fondi
            if eventi and any(1 <= k <= 4 for k in fondi):
                for i, f in enumerate(vecchi):
                    if not 1 <= f <= 4:
                        continue
                    k = ("", "asfalto", "terra", "gelo", "erba")[f]
                    gain = (0, 0.104, 0.080, 0.056, 0.055)[f]
                    aggiungi(k, i, gain * forza * speed**0.3 * (1.13 if b[188] else 1))
        out = np.zeros((n, 2))
        if not n:
            return out
        frames = np.arange(1, n + 1)
        pitch = 0.65 + 0.56 * speed
        if not self.tempo:
            self.tempo = pitch
        andamento = pitch + (self.tempo - pitch) * np.exp(-frames / 2400)
        self.tempo = andamento[-1]
        for k, x in self.campioni.items():
            dest = np.asarray(target.get(k, (0, 0))) * (0.25 * volume)
            old = self.gain[k]
            if not np.any(dest) and np.max(old) < 1e-6:
                continue
            tau = (
                570
                if dest.sum() > old.sum()
                else 1350
                if not any(fondi) or b[201]
                else 3200
            )
            gain = dest + (old - dest) * np.exp(-frames[:, None] / tau)
            self.gain[k] = gain[-1]
            step = 0.78 + 0.23 * andamento if k == "asfalto" else andamento
            phase = self.fase[k] + np.cumsum(step)
            self.fase[k] = phase[-1] % len(x)
            idx = phase.astype(int)
            y = x[idx % len(x)] * (1 - (phase - idx)) + x[(idx + 1) % len(x)] * (
                phase - idx
            )
            out += gain * y[:, None]
        out[:, 0] *= np.sqrt(1 - pan)
        out[:, 1] *= np.sqrt(1 + pan)
        return out
