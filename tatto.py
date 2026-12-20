"""Risposta a due motori da eventi MCGA. Le intensità sono scelte di gioco."""

from appoggi import impulsi
import pygame as pg


def impulso(old, b, t, hz):
    # Il segnale DOS è aggregato. Combiniamo per massimo per non sommare picchi.
    if not old[201] and b[201] == 2:
        return 0.84, 0.24
    if old[201] or b[201] not in (0, 1):
        return 0.0, 0.0
    if b[201] == 1:
        return 1.0, 0.82
    low = high = 0.0
    if old[202] and not b[202] and old[48:50] != b[48:50]:
        low, high = 0.12, 0.33
    speed = min(1.0, b[43] / 110)
    if any(b[194:198]):
        # Passaggio di fondo per asse, esclusi decollo e atterraggio.
        if b[43] >= 22:
            for prima, dopo in zip(old[194:198], b[194:198]):
                if dopo == 5 and prima != 5:
                    low = max(low, 0.42 * speed)
                    high = max(high, 0.16 * speed)
                if prima != dopo and 1 <= prima <= 4 and 1 <= dopo <= 4:
                    if dopo == 3:
                        high = max(high, 0.21 * speed)
                    else:
                        low = max(low, (0.3 if dopo == 4 else 0.18) * speed)

        if b[188] and b[43] > 15:
            low = max(low, 0.19 * speed)
            high = max(high, 0.09 * speed)
        skid = b[207] & 6
        if skid == 2:
            high = max(high, 0.26 + 0.36 * speed)
        elif skid == 4:
            low = max(low, 0.25 + 0.28 * speed)
            high = max(high, 0.22 if t * 5 // hz % 2 else 0.09)
    if v := max(impulsi(old, b, hz)):
        low = max(low, min(0.9, 0.22 + v * 0.014))
        high = max(high, 0.22)
    if b[207] & 16:
        low = max(low, 0.35 if not old[207] & 16 else 0.13)
        high = max(high, 0.3 + 0.35 * speed)
    if b[200] and not old[200]:
        low = max(low, min(0.96, 0.54 + abs(old[43] - b[43]) * 0.025))
        high = max(high, 0.55)
    return low, high


class Tatto:
    def __init__(self, level=0):
        self.level = level if type(level) == int and level in range(0, 101, 25) else 0
        self.device = None
        self.support = None
        self.active = False
        self.reset()

    def reset(self):
        if self.active and self.device:
            try:
                self.device.stop_rumble()
            except (pg.error, AttributeError):
                pass
        self.active = False
        self.tick = None
        self.old = None
        self.low = self.high = 0.0
        self.preview = None

    def connect(self, device):
        self.reset()
        self.device = device
        self.support = None

    def send(self, low, high, ms):
        if not self.device or self.support is False or not self.level:
            return
        try:
            self.support = bool(
                self.device.rumble(low * self.level / 100, high * self.level / 100, ms)
            )
        except (pg.error, AttributeError):
            self.support = False
        self.active = self.support

    def test(self, now):
        self.reset()
        if self.device and self.level:
            self.support = None
            self.preview = now
            self.send(0.78, 0, 190)

    def update(self, p, setup, now):
        if setup and self.preview is not None:
            if now - self.preview >= 240:
                self.preview = None
                self.send(0, 0.78, 190)
            return
        if not p or not self.level or self.support is False or self.device is None:
            if (
                self.tick is not None
                or self.preview is not None
                or (self.active and not setup)
            ):
                self.reset()
            return
        tick, hz, b = p
        if tick == self.tick:
            return
        old = self.old
        if old is None or not 0 < tick - self.tick <= hz * 0.3:
            self.reset()
        else:
            low, high = impulso(old, b, tick, hz)
            dt = (tick - self.tick) / hz
            self.low = max(low, self.low * 0.5 ** (dt / 0.085))
            self.high = max(high, self.high * 0.5 ** (dt / 0.045))
            if max(self.low, self.high) > 0.045:
                self.send(self.low, self.high, int(1000 / hz) + 30)
            elif self.active:
                self.reset()
        self.tick = tick
        self.old = b
