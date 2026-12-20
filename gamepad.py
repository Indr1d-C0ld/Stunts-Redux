"""Controller SDL2 e profili personalizzati. Nessuna modifica alla RAM DOS."""

import json, os
from pathlib import Path
import pygame as pg
from tatto import Tatto
from pygame._sdl2 import controller as ctl
from scena import canvas, rect, text

BUTTONS = "a b x y back guide start ls rs lb rb up down left right".split()
AXES = "lx ly rx ry lt rt".split()
ORDER = "a b back start x y lb rb up down left right ls rs lx ly rx ry lt rt".split()
PROMPTS = "A B BACK START X Y LB RB ↑ ↓ ← → LS RS".split()
DIR = [pg.K_UP, pg.K_DOWN, pg.K_LEFT, pg.K_RIGHT]
MENU = [
    ("RIPRENDI", "RESUME", 0),
    ("COMANDI", "HELP", pg.K_F9),
    ("MANUALE", "MANUAL", pg.K_F8),
    ("PISTE", "TRACKS", pg.K_F1),
    ("MODELLI", "MODELS", pg.K_F4),
    ("PILOTI", "DRIVERS", -1),
    ("ASSISTENZA", "SERVICE", pg.K_F5),
    ("TECNICA", "INSPECT", pg.K_F7),
    ("DANNI ±", "DAMAGE ±", pg.K_F6),
    ("GRAFICA", "GRAPHICS", pg.K_F12),
    ("SCHERMO", "FULLSCREEN", pg.K_F11),
    ("TASTIERA", "KEYBOARD", -2),
    ("CONFIGURA", "SETUP", -3),
    ("LINGUA", "LANGUAGE", pg.K_F10),
    ("SPAZIO", "SPACE", pg.K_SPACE),
    ("TROFEI", "AWARDS", pg.K_F14),
]
LETTERS = list("abcdefghijklmnopqrstuvwxyz0123456789") + [".", "-", " ", "<"]


class Pad:
    def __init__(self):
        self.path = Path(os.environ.get("STUNTS_TEST", "partite")) / "gamepad.json"
        try:
            self.cfg = json.loads(self.path.read_text())
        except (OSError, ValueError):
            self.cfg = {}
        if not isinstance(self.cfg, dict):
            self.cfg = {}
        self.enabled = self.cfg.get("enabled", True)
        self.progressive = self.cfg.get("progressive", True)
        self.tatto = Tatto(self.cfg.get("rumble", 0))
        self.pulses = {}
        self.leve = {}
        self.dead = self.cfg.get("dead", 22)
        if type(self.dead) != int or not 10 <= self.dead <= 50:
            self.dead = 22
        self.joy = self.ctrl = None
        self.keys = set()
        self.axes = [0.0] * 6
        self.pressed = set()
        self.mouse = (0.0, 0.0, False, False)
        self.stage = "menu"
        self.cursor = 0
        self.buffer = ""
        self.queue = []
        self.alert = ""
        self.wait = True
        self.page = None
        self.focus = True
        self.index = 0
        self.until = 0
        self.warning = False
        try:
            pg.joystick.init()
            ctl.init()
            self.connect()
        except pg.error:
            self.alert = "SDL"

    def save(self):
        self.cfg.update(
            enabled=self.enabled,
            dead=self.dead,
            progressive=self.progressive,
            rumble=self.tatto.level,
        )
        try:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            tmp = self.path.with_suffix(".tmp")
            tmp.write_text(json.dumps(self.cfg))
            tmp.replace(self.path)
        except OSError:
            self.alert = "I/O"

    def connect(self):
        self.tatto.connect(None)
        try:
            self._connect()
            self.tatto.connect(self.ctrl or self.joy)
        except pg.error:
            self.joy = self.ctrl = None
            self.alert = "SDL"

    def _connect(self):
        self.joy = self.ctrl = None
        self.wait = True
        self.pressed = set()
        self.axes = [0.0] * 6
        if self.stage == "learn":
            self.stage = "setup"
        if not pg.joystick.get_init() or not pg.joystick.get_count():
            return
        self.index %= pg.joystick.get_count()
        j = self.joy = pg.joystick.Joystick(self.index)
        self.instance = j.get_instance_id()
        self.guid = j.get_guid()
        if ctl.get_init() and ctl.is_controller(self.index):
            try:
                self.ctrl = ctl.Controller(self.index)
            except pg.error:
                self.ctrl = None
        self.neutral = [j.get_axis(i) for i in range(j.get_numaxes())]
        self.alert = ""

    def raw(self):
        j = self.joy
        raw = {f"b{i}": float(j.get_button(i)) for i in range(j.get_numbuttons())}
        for i in range(j.get_numhats()):
            x, y = j.get_hat(i)
            raw.update({f"h{i}x": x, f"h{i}y": y})
        for i in range(j.get_numaxes()):
            raw[f"a{i}"] = j.get_axis(i)
        return raw

    def learn(self, raw):
        if self.latch:
            key, zero = self.latch
            if abs(raw[key] - zero) < 0.25:
                self.latch = None
            return
        name = ORDER[len(self.mapping)]
        for key, val in raw.items():
            zero = self.neutral[int(key[1:])] if key.startswith("a") else 0
            if abs(val - zero) < 0.65:
                continue
            if name in AXES[:4] and not key.startswith("a"):
                continue
            sign = 1 if val > zero else -1
            if any(v and v[0] == key and v[2] == sign for v in self.mapping.values()):
                continue
            self.latch = (key, zero)
            self.record([key, zero, sign])
            return

    def record(self, value):
        self.mapping[ORDER[len(self.mapping)]] = value
        if len(self.mapping) == len(ORDER):
            self.cfg[self.guid] = self.mapping
            self.enabled = True
            self.save()
            self.stage = "setup"
            self.wait = True

    def poll(self):
        if not self.joy or not self.focus:
            return set(), [0.0] * 6
        if self.stage == "learn":
            self.learn(self.raw())
            return set(), [0.0] * 6
        profile = self.cfg.get(self.guid)
        if profile:
            raw = self.raw()

            def get(name):
                v = profile.get(name)
                if not v:
                    return 0
                k, zero, sign = v
                value = (raw.get(k, zero) - zero) * sign
                return max(-1, min(1, value / max(1, 1 - zero * sign)))

            return {b for b in BUTTONS if get(b) > 0.5}, [get(a) for a in AXES]
        if self.ctrl:
            return {b for i, b in enumerate(BUTTONS) if self.ctrl.get_button(i)}, [
                self.ctrl.get_axis(i) / 32768 for i in range(6)
            ]
        return set(), [0.0] * 6

    def pulse(self, k, value, threshold, tick):
        # Modulazione per passo di simulazione. La croce rimane digitale.
        if value <= threshold:
            self.pulses.pop(k, None)
            return False
        if tick is None or value >= 0.94:
            self.pulses.pop(k, None)
            return True
        prev, rest, on = self.pulses.get(k, (-1, 1, False))
        if tick != prev:
            rate = 0.18 + 0.82 * (value - threshold) / (0.94 - threshold)
            rest = 1 if prev < 0 or tick < prev else rest + rate
            on = rest >= 1
            self.pulses[k] = (tick, rest - int(on), on)
        return on

    def events(self, page, game):
        try:
            buttons, axes = self.poll()
        except pg.error:
            self.joy = self.ctrl = None
            buttons, axes = set(), [0.0] * 6
        self.pressed, self.axes = buttons, axes
        self.mouse = (0.0, 0.0, False, False)
        if page != self.page:
            self.wait = True
            self.page = page
        desired = set()
        dz = self.dead / 100
        lx, ly, rx, ry, lt, rt = axes
        if not buttons and max(abs(lx), abs(ly)) < dz and max(lt, rt) < 0.18:
            self.wait = False
        if self.joy and (self.enabled or page == 6) and not self.wait:
            for name, k in zip(("up", "down", "left", "right"), DIR):
                if name in buttons:
                    desired.add(k)

            def direction(v, neg, pos, threshold):
                if v < -threshold:
                    desired.add(neg)
                if v > threshold:
                    desired.add(pos)

            driving = bool(
                game
                and not page
                and game.strumenti.attivo
                and game.strumenti.ds
                and game.strumenti.read(game.strumenti.ds + 0xA642, 1) == b"\0"
            )
            tick = None
            if driving:
                tick = int.from_bytes(
                    game.strumenti.read(game.strumenti.ds + 0x8E64, 2), "little"
                )
            step = tick
            if not self.progressive:
                tick = None
            for k, v in ((pg.K_LEFT, -lx), (pg.K_RIGHT, lx)):
                if self.pulse(k, v, dz if driving else max(0.48, dz), tick):
                    desired.add(k)
            if not driving:
                direction(ly, pg.K_UP, pg.K_DOWN, 0.55)
            if self.pulse(pg.K_UP, rt, 0.18, tick):
                desired.add(pg.K_UP)
            if self.pulse(pg.K_DOWN, lt, 0.18, tick):
                desired.add(pg.K_DOWN)
            if driving and pg.K_DOWN in desired:
                desired.discard(pg.K_UP)
            mapping = dict(
                a=pg.K_RETURN,
                b=pg.K_ESCAPE,
                start=pg.K_ESCAPE,
                back=pg.K_F13,
                x=pg.K_F2,
                y=pg.K_F3,
                lb=pg.K_z,
                rb=pg.K_a,
            )
            if not game and not page:
                mapping.update(start=pg.K_RETURN, x=pg.K_F9, y=pg.K_F8)
            if page == 6:
                mapping.update(
                    x=pg.K_BACKSPACE,
                    y=pg.K_TAB,
                    start=pg.K_END,
                    lb=pg.K_MINUS,
                    rb=pg.K_EQUALS,
                )
            if page == 9:
                mapping.update(
                    x=pg.K_x, y=pg.K_F5, lb=pg.K_LEFT, rb=pg.K_RIGHT, back=pg.K_TAB
                )
            if page == 7:
                mapping.update(lb=pg.K_PAGEUP, rb=pg.K_PAGEDOWN, x=pg.K_n, y=pg.K_c)
            if page == 8:
                mapping.update(
                    lb=pg.K_PAGEUP, rb=pg.K_PAGEDOWN, x=pg.K_x, y=pg.K_t, rs=pg.K_r
                )
            if page in (3, 4, 5):
                mapping.update(
                    a=pg.K_SPACE,
                    x=pg.K_c if page == 3 else pg.K_r,
                    y=pg.K_TAB,
                    lb=pg.K_a if page == 3 else pg.K_z,
                    rb=pg.K_d if page == 3 else pg.K_m,
                    ls=pg.K_g,
                    rs=pg.K_l,
                )
                if page == 3:
                    if rt > 0.18:
                        desired.discard(pg.K_UP)
                        desired.add(pg.K_EQUALS)
                    if lt > 0.18:
                        desired.discard(pg.K_DOWN)
                        desired.add(pg.K_MINUS)
            if game and not page:

                def curve(v):
                    return (1 if v > 0 else -1) * (max(0, abs(v) - dz) / (1 - dz)) ** 2

                self.mouse = (
                    curve(rx) * 530,
                    curve(ry) * 360,
                    "ls" in buttons
                    and not (driving and getattr(game.strumenti, "meteo", 0) in (3, 4)),
                    "rs" in buttons,
                )
            if driving and getattr(game.strumenti, "meteo", 0) in (3, 4):
                mapping["ls"] = pg.K_F15
            if driving:
                # Una sola richiesta per pressione, anche tenendo premuta la leva.
                for nome in ("lb", "rb"):
                    if nome in buttons:
                        inizio = self.leve.setdefault(nome, step)
                        if inizio != step or {"lb", "rb"} <= buttons:
                            mapping.pop(nome)
                            self.leve[nome] = None
            desired.update(mapping[b] for b in buttons if b in mapping)
        for nome in tuple(self.leve):
            if nome not in buttons:
                self.leve.pop(nome)
        out = [pg.event.Event(pg.KEYUP, key=k, pad=True) for k in self.keys - desired]
        fresh = desired - self.keys
        now = pg.time.get_ticks()
        if page in (3, 4, 5, 6, 7, 8, 9) and desired.intersection(DIR):
            if fresh:
                self.until = now + 350
            elif now >= self.until:
                fresh.update(desired.intersection(DIR))
                self.until = now + 115
        out.extend(pg.event.Event(pg.KEYDOWN, key=k, pad=True) for k in sorted(fresh))
        self.keys = desired
        return out

    def open(self, setup=False):
        self.stage = (
            "setup"
            if setup or (self.joy and not self.ctrl and not self.cfg.get(self.guid))
            else "menu"
        )
        self.cursor = 0
        self.buffer = ""
        self.warning = False
        self.wait = True

    def action(self, k):
        if self.stage == "learn":
            if k == pg.K_ESCAPE:
                self.stage = "setup"
            if k == pg.K_SPACE:
                self.record(None)
            return
        if k in (pg.K_ESCAPE, pg.K_F13):
            if self.stage == "menu" or k == pg.K_F13:
                return 0
            self.open()
            self.stage = "menu"
            return
        if self.stage == "setup":
            if k == pg.K_RETURN:
                return 0
            if k in (pg.K_LEFT, pg.K_RIGHT, pg.K_v):
                self.tatto.level = (
                    max(0, min(100, self.tatto.level + (-25 if k == pg.K_LEFT else 25)))
                    if k != pg.K_v
                    else (self.tatto.level + 25) % 125
                )
                self.tatto.reset()
            elif k in (pg.K_t, pg.K_END):
                if self.enabled and self.focus:
                    self.tatto.test(pg.time.get_ticks())
                return
            elif k == pg.K_TAB:
                self.enabled = not self.enabled
            elif k in (pg.K_MINUS, pg.K_EQUALS):
                self.dead = max(
                    10, min(50, self.dead + (2 if k == pg.K_EQUALS else -2))
                )
            elif k == pg.K_BACKSPACE:
                self.progressive = not self.progressive
            elif k == pg.K_n:
                self.index += 1
                self.connect()
            elif k == pg.K_r and self.joy:
                self.cfg.pop(self.guid, None)
            elif k == pg.K_c and self.joy:
                self.neutral = [
                    self.joy.get_axis(i) for i in range(self.joy.get_numaxes())
                ]
                self.stage = "learn"
                self.mapping = {}
                self.latch = None
            self.save()
            return
        keyboard = self.stage == "keyboard"
        w, h = (10, 4) if keyboard else (4, 4)
        if k in DIR:
            self.warning = False
            y, x = divmod(self.cursor, w)
            self.cursor = ((y + (k == pg.K_DOWN) - (k == pg.K_UP)) % h) * w + (
                x + (k == pg.K_RIGHT) - (k == pg.K_LEFT)
            ) % w
        if keyboard:
            if k == pg.K_BACKSPACE:
                self.buffer = self.buffer[:-1]
            if k == pg.K_RETURN:
                c = LETTERS[self.cursor]
                self.buffer = self.buffer[:-1] if c == "<" else (self.buffer + c)[:32]
            if k == pg.K_END:
                self.queue = [ord(c) for c in self.buffer] + [pg.K_RETURN]
                return 0
            return
        if k == pg.K_RETURN:
            action = MENU[self.cursor][2]
            if action in (pg.K_F6, pg.K_F10) and not self.warning:
                self.warning = True
                return
            if action < -1:
                self.stage = "setup" if action == -3 else "keyboard"
                self.cursor = 0
                self.wait = True
                return
            return action

    def feedback(self, game, page):
        sample = None
        setup = False
        if self.enabled and self.focus and self.joy and self.tatto.level:
            setup = page == 6 and self.stage == "setup"
            if game and not page and game.strumenti.segnale:
                sample = game.strumenti.segnale
        self.tatto.update(sample, setup, pg.time.get_ticks())

    def screen(self, it):
        s = canvas((320, 200))
        s.fill(2)

        def label(t, x, y, c=248, n=9, center=False):
            text(s, t, x, y, c, n, center, True)

        rect(s, 15, 0, 0, 320, 25)
        label("GAMEPAD", 9, 6, 105, 12)
        name = (
            self.joy.get_name()[:29]
            if self.joy
            else ("Non collegato" if it else "Disconnected")
        )
        label(name, 83, 8, 222)
        label("ON" if self.enabled else "OFF", 293, 8, 105)
        if self.stage == "learn":
            i = len(self.mapping)
            cmd = (
                PROMPTS[i]
                if i < 14
                else (
                    ("Leva SX →", "Leva SX ↓", "Leva DX →", "Leva DX ↓", "LT", "RT")
                    if it
                    else (
                        "Left stick →",
                        "Left stick ↓",
                        "Right stick →",
                        "Right stick ↓",
                        "LT",
                        "RT",
                    )
                )[i - 14]
            )
            label(f"{i + 1} / 20", 160, 44, 222, 10, True)
            label(
                ("Rilascia" if it else "Release") if self.latch else cmd,
                160,
                79,
                105,
                18,
                True,
            )
            label(
                "Premi o muovi, poi rilascia" if it else "Press or move, then release",
                160,
                119,
                248,
                10,
                True,
            )
            label(
                "SPAZIO  Salta     ESC  Annulla"
                if it
                else "SPACE  Skip     ESC  Cancel",
                160,
                171,
                222,
                9,
                True,
            )
        elif self.stage == "setup":
            profile = "—"
            if self.joy:
                profile = (
                    ("PERSONALE" if it else "CUSTOM")
                    if self.cfg.get(self.guid)
                    else "SDL"
                    if self.ctrl
                    else ("PREMI C" if it else "PRESS C")
                )
            label(profile + "   " + self.alert, 10, 31, 105)
            label(("Zona morta" if it else "Dead zone") + f"  {self.dead}%", 163, 31)
            for i, name in enumerate(AXES):
                x = 10 + i % 2 * 149
                y = 51 + i // 2 * 14
                label(name.upper(), x, y, 222)
                rect(s, 24, x + 21, y + 2, 112, 6)
                v = self.axes[i]
                start = x + 21 + (56 if i < 4 else 0)
                end = start + round(v * (55 if i < 4 else 111))
                rect(s, 105, min(start, end), y + 2, abs(end - start) + 1, 6)
            label(" ".join(sorted(self.pressed)).upper()[:45], 10, 95, 105)
            label(
                ("X / BS  Guida progressiva" if it else "X / BS  Progressive driving")
                + ("  ON" if self.progressive else "  OFF"),
                10,
                108,
                105,
            )
            for j, row in enumerate(
                (
                    [
                        "C   Configura da fermo    R   Ripristina SDL",
                        "N   Altro dispositivo   TAB / Y   Attiva",
                        "LB / RB   Zona morta      ESC / B   Indietro",
                        "Lascia le leve al centro prima di premere C",
                    ]
                    if it
                    else [
                        "C   Map controls       R   Restore SDL",
                        "N   Next device       TAB / Y   Enable",
                        "LB / RB   Dead zone     ESC / B   Back",
                        "Centre both sticks before pressing C",
                    ]
                )
            ):
                label(row, 10, 139 + 14 * j, 222 if j == 3 else 248)
            v = self.tatto
            stato = (
                ("N/D" if it else "N/A")
                if v.support is False
                else "OK"
                if v.support
                else ""
            )
            if not self.joy or not self.enabled or not v.level:
                stato = "OFF"
            label(
                ("← →  Vibrazione" if it else "← →  Rumble")
                + f"  {v.level}%   T / START  Test  {stato}",
                10,
                122,
                105,
            )
        else:
            kb = self.stage == "keyboard"
            if kb:
                label(self.buffer.upper() + "_", 12, 34, 105, 11)
            for i, item in enumerate(LETTERS if kb else MENU):
                w = 10 if kb else 4
                x = 10 + i % w * (30 if kb else 75)
                y = (57 if kb else 31) + i // w * 18
                width = 28 if kb else 73
                rect(s, 105 if i == self.cursor else 24, x, y, width, 16)
                label(
                    ("SP" if item == " " else item.upper()) if kb else item[not it],
                    x + width // 2,
                    y + 2,
                    2 if i == self.cursor else 248,
                    10,
                    True,
                )
            if kb:
                lines = (
                    [
                        "A  Lettera    X  Cancella    B  Indietro",
                        "START  Invia testo + Invio",
                    ]
                    if it
                    else [
                        "A  Letter    X  Delete    B  Back",
                        "START  Send text + Enter",
                    ]
                )
            elif self.warning:
                lines = (
                    ["A  Conferma ripristino    B  Annulla"]
                    if it
                    else ["A  Confirm reset    B  Cancel"]
                )
            else:
                lines = (
                    [
                        "LT / RT  Freno e gas     LB / RB  Marce",
                        "X  Angolo    Y  Vista    START  Menu gara",
                        "Leva DX  Mouse    LS / RS  Clic SX / DX",
                        "A  Scegli    B  Indietro    BACK  Chiudi",
                    ]
                    if it
                    else [
                        "LT / RT  Brake and gas    LB / RB  Shift",
                        "X  Angle    Y  View    START  Race menu",
                        "Right stick  Mouse    LS / RS  L / R click",
                        "A  Select    B  Back    BACK  Close",
                    ]
                )
            for i, line in enumerate(lines):
                label(line, 160, 134 + i * 15, 222 if i % 2 else 248, 9, True)
        return s
