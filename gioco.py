from pathlib import Path
import ctypes as C
import atexit
import sys, os, time, shutil, re
import pygame as pg
from gamepad import Pad
from traguardi import Palmares
from bacheca import Bacheca
from carriera import Carriera, AUTO
from suono import Motori, roland
from temporale import Temporale
from voci_dos import separa_motori, separa_gomme
from contextlib import ExitStack
from tramonto import Incrocio
from abitacolo import render
from atlante import Atlante, GRUPPI
from inseguimento import Regia
from box import Box
from officina import quadro, MODELLI, assistenza
from danni import Danni
from strumenti import Strumenti, Lettore
from scena import Scena, canvas, rect, text, font, P

ROOT = Path(__file__).resolve().parent
os.chdir(ROOT)


class Spec(C.Structure):
    _fields_ = [
        ("freq", C.c_int),
        ("fmt", C.c_ushort),
        ("channels", C.c_ubyte),
        ("pad", C.c_ubyte),
        ("samples", C.c_ushort),
        ("padding", C.c_ushort),
        ("size", C.c_uint),
        ("cb", C.c_void_p),
        ("userdata", C.c_void_p),
    ]


class Gioco:
    def __init__(self, it):
        self.it = it
        lingua = "IT" if it else "EN"
        base = ROOT / "partite" / lingua
        if os.getenv("STUNTS_TEST"):
            base = Path(os.environ["STUNTS_TEST"]).resolve() / lingua
        drive = base / "DOS"
        drive.mkdir(exist_ok=True, parents=True)
        for f in (ROOT / "lingue/EN").iterdir():
            if (
                f.suffix.lower() not in (".ico", ".jpg", ".htm")
                and f.name != "Start.exe"
            ):
                if not (drive / f.name).exists() or f.suffix.lower() not in (
                    ".trk",
                    ".hig",
                    ".rpl",
                    ".dat",
                ):
                    shutil.copyfile(f, drive / f.name)
        if it and (ROOT / "lingue/IT").is_dir():
            for f in (ROOT / "lingue/IT").iterdir():
                shutil.copyfile(f, drive / f.name)
        self.core = c = C.CDLL(str(ROOT / "motore/ponte.so"))
        c.duello.argtypes = [C.c_uint] * 3
        c.duello.restype = None
        c.avvia.argtypes = [C.c_char_p, C.c_char_p]
        c.avvia.restype = C.c_bool
        c.schermo.restype = C.c_void_p
        c.suono.restype = C.c_void_p
        c.tasto.argtypes = [C.c_bool, C.c_int]
        with ExitStack() as setup:
            self.roland = setup.enter_context(roland(drive, "--mt32" in sys.argv))
            separati = setup.enter_context(
                separa_motori(
                    drive,
                    "--campioni" in sys.argv
                    and all(
                        (ROOT / "audio" / name).is_file()
                        for name in ("motori.npz", "gomme.npz", "colpi.npz")
                    ),
                )
            )
            pneumatici = setup.enter_context(separa_gomme(drive, separati, colpi=True))
            if not c.avvia(os.fsencode(base), os.fsencode(drive / "STUNTS.COM")):
                raise RuntimeError("DOSBox Pure")
            self.setup_audio = setup.pop_all()
            atexit.register(self.setup_audio.close)
        self.temporale = Temporale()
        self.motori = Motori(gomme=pneumatici, colpi=pneumatici) if separati else None
        self.strumenti = Strumenti(Lettore(c), it)
        self.incroc = Incrocio(it)
        self.pannello = "--classico" not in sys.argv
        self.screen = pg.Surface((320, 200))
        self.active = set()
        self.sources = {}
        self.typing = []
        self.typeframe = 0
        self.tagliati = set()
        self.strumenti.abilita = self.pannello
        self.tecnica = True
        self.regia = Regia()
        self.segui = "--insegui" in sys.argv and self.pannello
        self.sdl = a = C.CDLL("libSDL2-2.0.so.0")
        self.device = 0
        if not a.SDL_InitSubSystem(16):
            self.device = a.SDL_OpenAudioDevice(
                None, 0, C.byref(Spec(c.frequenza(), 0x8010, 2, 0, 1024)), None, 0
            )
            if self.device:
                a.SDL_PauseAudioDevice(self.device, 0)
        self.audio_bytes = 0

    def key(self, key, down, source="keyboard"):
        k = KEYS.get(key, key)
        if k >= 512:
            return
        owners = self.sources.setdefault(k, set())
        if down:
            if source in owners:
                return
            owners.add(source)
            if len(owners) > 1:
                return
        else:
            if source not in owners:
                return
            owners.remove(source)
            if owners:
                return
        self.core.tasto(down, k)
        if down:
            self.active.add(k)
        else:
            self.active.discard(k)
            self.tagliati.discard(k)

    def visuale(self, src):
        if self.segui and self.pannello:
            camera = self.regia.disegna(self.strumenti)
            if camera is not None:
                return camera
        return render(src, self.strumenti)

    def release(self):
        for k in self.active:
            self.core.tasto(False, k)
        self.sources.clear()
        self.typing.clear()
        self.typeframe = 0
        self.active.clear()
        self.tagliati.clear()

    def frame(self, mouse=(0, 0, 0, 0)):
        c = self.core
        p = self.strumenti
        if p.ds and p.abilita and p.attivo:
            attivo = p.stato() is not None
        else:
            attivo = False
        for k in self.active.intersection((273, 274, 275, 276)):
            taglio = attivo and not p.danni.filtro(k)
            if taglio != (k in self.tagliati):
                c.tasto(not taglio, k)
                if taglio:
                    self.tagliati.add(k)
                else:
                    self.tagliati.discard(k)
        if self.typing:
            if self.typeframe in (0, 4):
                self.key(self.typing[0], self.typeframe == 0, "text")
            self.typeframe = (self.typeframe + 1) % 10
            if not self.typeframe:
                self.typing.pop(0)
        if attivo and p.segnale and p.radio.id and p.adattivi:
            c.duello(p.ds, p.radio.id, p.radio.spinta)
        c.passo(*mouse)
        n = C.c_uint()
        buf = c.suono(C.byref(n))
        if n.value and buf:
            self.audio_bytes += n.value
            if self.device and self.sdl.SDL_GetQueuedAudioSize(self.device) < 19200:
                if self.motori or (p.meteo == 4 and p.attivo):
                    if not (p.ds and p.abilita and p.attivo):
                        p.stato()
                    pcm = (self.motori or self.temporale).gara(
                        C.string_at(buf, n.value), p
                    )
                    self.sdl.SDL_QueueAudio(self.device, C.c_char_p(pcm), n)
                else:
                    self.sdl.SDL_QueueAudio(self.device, C.c_void_p(buf), n)
        w = C.c_uint()
        h = C.c_uint()
        ptr = c.schermo(C.byref(w), C.byref(h))
        if ptr and w.value:
            wh = w.value, h.value
            # The core outputs little endian XRGB8888. Ignore the unused alpha byte.
            arr = (C.c_ubyte * (w.value * h.value * 4)).from_address(ptr)
            src = pg.image.frombuffer(arr, wh, "BGRA")
            src.set_alpha(None)
            self.screen = src.convert()
            menu = (
                self.incroc.draw(self.screen, time.monotonic())
                if self.pannello
                else None
            )
            if menu is not None or (
                wh == (320, 200)
                and self.screen.get_at((80, 90))[:3] == (0, 0, 231)
                and self.screen.get_at((212, 89))[:3] == (255, 158, 40)
            ):
                if self.strumenti.attivo:
                    self.strumenti.danni = Danni()
                self.strumenti.attivo = False
                self.strumenti.track = None
            if menu is not None:
                self.screen = menu
        return self.screen

    def close(self):
        self.release()
        self.core.chiudi()
        self.setup_audio.close()
        atexit.unregister(self.setup_audio.close)
        if self.device:
            self.sdl.SDL_CloseAudioDevice(self.device)


KEYS = {
    pg.K_UP: 273,
    pg.K_DOWN: 274,
    pg.K_RIGHT: 275,
    pg.K_LEFT: 276,
    pg.K_INSERT: 277,
    pg.K_HOME: 278,
    pg.K_END: 279,
    pg.K_PAGEUP: 280,
    pg.K_PAGEDOWN: 281,
    pg.K_LSHIFT: 304,
    pg.K_RSHIFT: 303,
    pg.K_LCTRL: 306,
    pg.K_RCTRL: 305,
    pg.K_LALT: 308,
    pg.K_RALT: 307,
    pg.K_KP_ENTER: 271,
    pg.K_KP_PLUS: 270,
    pg.K_KP_MINUS: 269,
}
KEYS.update({getattr(pg, "K_F" + str(i)): 281 + i for i in range(1, 13)})
KEYS.update({getattr(pg, "K_KP" + str(i)): 256 + i for i in range(10)})


def componi(p, view, panel, tecnica, duello):
    espandi = tecnica and p.abilita and p.modello in MODELLI
    avv = p.danni.rivale
    doppio = (
        espandi
        and duello
        and avv
        and avv.identita in MODELLI
        and avv.tick == p.danni.tick
    )
    combined = pg.Surface((696 if doppio else 548 if espandi else 400, 200))
    if doppio:
        combined.blit(quadro(avv.identita, avv, p.it, True), (548, 0))
    if espandi:
        combined.blit(quadro(p.modello, p.danni, p.it), (400, 0))
    combined.blit(view, (0, 0))
    combined.blit(panel, (320, 0))
    if espandi and not (p.radio.id and any(v.via is not None for v in p.radio.salti)):
        p.danni.frenata.disegna(combined, p.danni, p.it)
    return combined


def help_screen(it, page):
    a = canvas((320, 200))
    a.fill(2)
    if page == 2:
        text(
            a,
            "MANUALE   /   PAROLE INGLESI" if it else "MANUAL   /   WORDS",
            14,
            8,
            105,
            11,
            False,
            True,
        )
        text(
            a,
            "Consulta il manuale del tuo gioco."
            if it
            else "Refer to your copy of the game manual.",
            14,
            40,
            245,
            10,
        )
    else:
        text(a, "COMANDI" if it else "CONTROLS", 14, 10, 105, 12, False, True)
        for i, (key, t, u) in enumerate(
            [
                ("G / BACK", "Gamepad e configurazione", "Gamepad and setup"),
                ("← ↑ ↓ →", "Menu e guida", "Menus and driving"),
                ("INVIO" if it else "ENTER", "Conferma", "Confirm"),
                ("A / Z", "Marcia su / giù", "Shift up / down"),
                ("ESC", "Indietro o menu di gara", "Back or race menu"),
                ("F1", "Ricognizione piste", "Track flyover"),
                (
                    "F2 / F3",
                    "Angolo e duello / inseguimento",
                    "Angle and duel / chase view",
                ),
                ("F4 / ⇧ F4", "Modelli 3D / Piloti", "3D models / Drivers"),
                ("F5", "Officina da fermo / stop", "Pit garage / cancel"),
                ("F6", "Danni sì / no e ripristino", "Damage on / off and reset"),
                ("F7", "Vista tecnica 3D", "3D inspection"),
                ("F8 / ⇧ F8", "Manuale / Carriera", "Manual / Career"),
                ("⇧ F9", "Bacheca trofei", "Achievements"),
                ("F10", "Torna alla lingua", "Language selection"),
                ("F11", "Schermo intero", "Fullscreen"),
                ("F12", "Grafica e strumenti", "Art and gauges"),
            ]
        ):
            text(a, key, 14, 23 + i * 10, 222, 10)
            text(a, t if it else u, 98, 23 + i * 10, 248, 10)
    text(a, "ESC  INDIETRO" if it else "ESC  BACK", 160, 188, 242, 9, True)
    return a


def main():
    pg.display.init()
    pg.font.init()
    full = False

    def window():
        return pg.display.set_mode(
            (0, 0) if full else (960, 600), pg.FULLSCREEN if full else pg.RESIZABLE
        )

    win = window()
    pg.display.set_caption("STUNTS  •  IT / EN")
    pad = Pad()
    title = Scena()
    premi = Palmares()
    bacheca = Bacheca(premi)
    carriera = Carriera(premi)
    atexit.register(premi.salva)
    clock = pg.time.Clock()
    start = time.monotonic()
    it = "--en" not in sys.argv
    game = None
    page = 0
    run = True
    acc = 0
    if "--assetto" in sys.argv:
        carriera.tab = 6
        page = 8
    elif "--tour" in sys.argv:
        carriera.tab = 5
        page = 8
    elif "--coppa" in sys.argv:
        carriera.tab = 4
        page = 8
    elif "--carriera" in sys.argv:
        page = 8
    elif "--trofei" in sys.argv:
        page = 7
    elif "--modelli" in sys.argv:
        viewer = Atlante(it)
        page = 3
    elif "--piloti" in sys.argv:
        from piloti import Scuderia

        viewer = Scuderia(it)
        page = 5
    elif "--piste" in sys.argv:
        from ricognizione import Volo

        viewer = Volo(it)
        page = 4
    elif "--en" in sys.argv or "--it" in sys.argv:
        game = Gioco(it)
    mx = my = 0.0
    while run:
        dt = min(0.08, clock.tick(144) / 1000)
        width, height = win.get_size()
        scale = min(width / 320, height / 200)
        size = (int(320 * scale), int(200 * scale))
        xy = ((width - size[0]) // 2, (height - size[1]) // 2)
        launch = False
        events = pg.event.get()
        for e in events:
            if e.type == pg.WINDOWFOCUSLOST:
                pad.focus = False
                pad.wait = True
            elif e.type == pg.WINDOWFOCUSGAINED:
                pad.focus = True
                pad.wait = True
            elif (
                e.type == pg.JOYDEVICEREMOVED
                and pad.joy
                and e.instance_id == pad.instance
            ):
                pad.connect()
            elif e.type == pg.JOYDEVICEADDED and not pad.joy:
                pad.connect()
        for e in events + pad.events(page, game):
            source = "pad" if getattr(e, "pad", False) else "keyboard"
            if e.type == pg.QUIT:
                run = False
            if e.type == pg.WINDOWFOCUSLOST and game:
                game.release()
            if e.type == pg.KEYDOWN:
                if page == 9 and e.key != pg.K_F11:
                    if box.tasto(e.key):
                        page = 0
                    continue
                if page == 6:
                    action = pad.action(e.key)
                    if action is None:
                        continue
                    page = 0
                    if game and pad.queue:
                        game.typing = pad.queue
                    pad.queue = []
                    if not action:
                        continue
                    if action == pg.K_SPACE and game:
                        game.typing = [pg.K_SPACE]
                        continue
                    e = pg.event.Event(
                        pg.KEYDOWN,
                        key=pg.K_F4 if action == -1 else action,
                        mod=pg.KMOD_SHIFT if action == -1 else 0,
                    )
                elif e.key == pg.K_F13 or (
                    e.key == pg.K_g and (page == 1 or (not game and not page))
                ):
                    if game:
                        game.release()
                    pad.open(e.key == pg.K_g)
                    page = 6
                    continue
                if (e.key == pg.K_F8 and getattr(e, "mod", 0) & pg.KMOD_SHIFT) or (
                    e.key == pg.K_c and (page in (7, 8) or (not game and not page))
                ):
                    if game:
                        game.release()
                        if game.strumenti.modello in AUTO:
                            carriera.indice = AUTO.index(game.strumenti.modello)
                    page = 0 if page == 8 else 8
                    continue
                if (
                    e.key == pg.K_F14
                    or (e.key == pg.K_F9 and getattr(e, "mod", 0) & pg.KMOD_SHIFT)
                    or (
                        e.key == pg.K_t and (page == 8 or (not game and page in (0, 7)))
                    )
                ):
                    if game:
                        game.release()
                    if page != 7 and premi.dati["premi"]:
                        bacheca.n = int(next(reversed(premi.dati["premi"])))
                    page = 0 if page == 7 else 7
                    continue
                if page in (7, 8) and e.key != pg.K_F11:
                    if e.key == pg.K_ESCAPE:
                        page = 0
                    else:
                        (bacheca if page == 7 else carriera).tasto(e.key)
                    continue
                if e.key == pg.K_F1:
                    if page == 4:
                        page = 0
                    else:
                        from ricognizione import Volo

                        trk = None
                        if game:
                            game.release()
                            panel = game.strumenti
                            if panel.last is not None:
                                ptr = panel.read(panel.ds + 0x95D2, 4)
                                if len(ptr) == 4:
                                    addr = int.from_bytes(
                                        ptr[:2], "little"
                                    ) + 16 * int.from_bytes(ptr[2:], "little")
                                    if addr <= 0x100000 - 1802:
                                        trk = panel.read(addr, 1802)
                        viewer = Volo(it, trk)
                        page = 4
                    continue
                if e.key == pg.K_F4 and (
                    page == 5 or getattr(e, "mod", 0) & pg.KMOD_SHIFT
                ):
                    if page == 5:
                        page = 0
                    else:
                        from piloti import Scuderia

                        if game:
                            game.release()
                        viewer = Scuderia(it, game.strumenti.radio.id if game else 1)
                        page = 5
                    continue
                if e.key == pg.K_F4:
                    if page == 3:
                        page = 0
                    else:
                        if game:
                            game.release()
                        viewer = Atlante(it)
                        if game and game.strumenti.modello in MODELLI:
                            viewer.i = GRUPPI[0].index(game.strumenti.modello + ":0")
                        page = 3
                    continue
                if page in (3, 4, 5) and e.key != pg.K_F11:
                    if e.key == pg.K_ESCAPE:
                        page = 0
                    else:
                        viewer.tasto(e.key)
                    continue
                if (
                    game
                    and not page
                    and (
                        e.key == pg.K_F15
                        or (e.key == pg.K_F2 and getattr(e, "mod", 0) & pg.KMOD_SHIFT)
                    )
                ):
                    premi.dati["abbaglianti"] = not premi.dati["abbaglianti"]
                    premi.sporco = True
                    premi.salva()
                    continue
                if game and not page and e.key in (pg.K_F2, pg.K_F3):
                    if e.key == pg.K_F2:
                        game.regia.indice = (game.regia.indice + 1) % len(Regia.angoli)
                        game.segui = True
                    else:
                        game.segui = not game.segui
                    if game.segui:
                        game.pannello = True
                    continue
                if game and not page and e.key == pg.K_ESCAPE:
                    game.segui = False
                    game.strumenti.danni.sosta = False
                if game and not page and e.key == pg.K_F5:
                    if game.strumenti.abilita and game.strumenti.last:
                        d = game.strumenti.danni
                        if (
                            not d.sosta
                            and d.disponibile()
                            and game.strumenti.modello in MODELLI
                        ):
                            game.release()
                            box = Box(premi, d, game.strumenti.modello)
                            page = 9
                        else:
                            d.assistenza()
                        game.pannello = game.tecnica = True
                    continue
                if game and not page and e.key == pg.K_F7:
                    game.tecnica = not game.tecnica
                    continue
                if game and not page and e.key == pg.K_F6:
                    game.release()
                    game.strumenti.abilita = not game.strumenti.abilita
                    if not (premi.coppa.corre or premi.tour.corre):
                        game.strumenti.danni = Danni()
                    else:
                        game.strumenti.danni.sosta = False
                    if game.strumenti.abilita:
                        game.pannello = True
                    continue
                if game and e.key == pg.K_F12:
                    game.pannello = not game.pannello
                    continue
                if e.key == pg.K_F11:
                    full = not full
                    win = window()
                    continue
                if e.key == pg.K_F10 and game:
                    pad.tatto.reset()
                    premi.salva()
                    game.close()
                    pg.quit()
                    os.execv(sys.executable, [sys.executable, str(ROOT / "gioco.py")])
                if e.key in (pg.K_F9, pg.K_F8):
                    if game:
                        game.release()
                    dest = 1 if e.key == pg.K_F9 else 2
                    page = 0 if page == dest else dest
                    continue
                if page:
                    if e.key == pg.K_ESCAPE:
                        page = 0
                    continue
                if not game:
                    if e.key in (pg.K_LEFT, pg.K_RIGHT, pg.K_TAB):
                        it = not it
                    if e.key in (pg.K_RETURN, pg.K_KP_ENTER, pg.K_SPACE):
                        launch = True
                    if e.key == pg.K_ESCAPE:
                        run = False
                elif not getattr(e, "repeat", False):
                    game.key(e.key, True, source)
            if game and e.type == pg.KEYUP and KEYS.get(e.key, e.key) in game.active:
                game.key(e.key, False, source)
            if not game and not page and e.type == pg.MOUSEBUTTONDOWN and e.button == 1:
                x, y = ((e.pos[i] - xy[i]) / scale for i in (0, 1))
                if 160 <= y <= 182 and 18 <= x <= 302:
                    it = x < 160
                    launch = True
        if launch:
            game = Gioco(it)
            pg.mouse.get_rel()
            pg.mouse.set_visible(False)
            acc = 0
        if game:
            game.strumenti.coppa = (
                premi.tour
                if premi.tour.s["attiva"] or premi.tour.corre
                else premi.coppa
            )
            game.strumenti.adattivi = premi.dati["adattivi"]
            game.strumenti.meteo_libero = premi.dati["meteo"]
            game.strumenti.mescola = premi.dati["mescola"]
            game.strumenti.taratura = premi.dati["taratura"]
            game.strumenti.prese = premi.dati["prese"]
            game.strumenti.abbaglianti = premi.dati["abbaglianti"]
            game.strumenti.lampi = premi.dati["lampi"]
            game.strumenti.ricambi = premi.dati["ricambi"]
            game.strumenti.livree = premi.registro.s["livree"]
        capture = bool(game and not page and pg.display.get_active())
        if pg.event.get_grab() != capture:
            pg.event.set_grab(capture)
            pg.mouse.set_visible(not capture)
            pg.mouse.get_rel()
        if page in (3, 4, 5, 7, 8, 9):
            src = (
                box.frame(dt, it)
                if page == 9
                else carriera.frame(dt, it)
                if page == 8
                else bacheca.frame(dt, it)
                if page == 7
                else viewer.frame(dt)
            )
            scale = min(width / 400, height / 240)
            size = (int(scale * 400), int(scale * 240))
            xy = ((width - size[0]) // 2, (height - size[1]) // 2)
        elif page == 6:
            src = pad.screen(it)
        elif page:
            src = help_screen(it, page)
        elif game:
            acc += dt
            while acc >= 1 / 70.086:
                dx, dy = pg.mouse.get_rel()
                l, _, r = pg.mouse.get_pressed()
                vx, vy, ml, mr = pad.mouse
                mx += vx / 70.086
                my += vy / 70.086
                l, r = l or ml, r or mr
                mx += 4 * dx / scale
                my += 2 * dy / scale
                game.frame((int(mx), int(my), l, r))
                mx -= int(mx)
                my -= int(my)
                acc -= 1 / 70.086
            src = game.screen
            if not game.pannello:
                game.strumenti.stato()
        else:
            src = title.draw(time.monotonic() - start, it)
        if game and not page and game.pannello and src.get_size() == (320, 200):
            panel = game.strumenti.draw()
            if panel is not None:
                p = game.strumenti
                view = (
                    assistenza(p.modello, p.danni, p.it)
                    if game.tecnica
                    and p.abilita
                    and p.modello in MODELLI
                    and p.danni.sosta
                    else game.visuale(src)
                )
                combined = componi(
                    p,
                    view,
                    panel,
                    game.tecnica,
                    game.segui and game.regia.angoli[game.regia.indice] == Regia.duello,
                )
                src = (
                    p.radio.fascia(combined, p.it)
                    if (game.segui or game.tecnica) and p.abilita
                    else combined
                )
                zoom = min(width / src.get_width(), height / src.get_height())
                size = (int(src.get_width() * zoom), int(src.get_height() * zoom))
                xy = ((width - size[0]) // 2, (height - size[1]) // 2)
        if game and not page:
            if game.pannello and game.screen.get_size() != (320, 200):
                game.strumenti.stato()
            premi.passo(game.strumenti)
            src = (
                carriera.notifica(src, dt, it)
                if premi.coppa.avviso or premi.tour.avviso
                else bacheca.notifica(src, dt, it)
            )
        pad.feedback(game if game and game.strumenti.attivo else None, page)
        win.fill((1, 2, 7))
        win.blit(pg.transform.scale(src, size), xy)
        pg.display.flip()
    pad.tatto.reset()
    if game:
        game.close()
    pg.quit()


if __name__ == "__main__":
    main()
