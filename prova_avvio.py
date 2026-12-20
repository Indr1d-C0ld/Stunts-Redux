import os, tempfile

tmp = tempfile.TemporaryDirectory()
os.environ.update(
    SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy", STUNTS_TEST=tmp.name
)
from gioco import *
from threading import Thread


def events():
    for key in [
        pg.K_c,
        pg.K_PAGEUP,
        pg.K_PAGEUP,
        pg.K_r,
        pg.K_RETURN,
        pg.K_PAGEDOWN,
        pg.K_RETURN,
        pg.K_PAGEDOWN,
        pg.K_DOWN,
        pg.K_RETURN,
        pg.K_TAB,
        pg.K_t,
        pg.K_PAGEDOWN,
        pg.K_RIGHT,
        pg.K_n,
        pg.K_ESCAPE,
        pg.K_F9,
        pg.K_ESCAPE,
        pg.K_RIGHT,
        pg.K_F8,
        pg.K_ESCAPE,
        pg.K_F11,
        pg.K_F11,
        pg.K_RETURN,
        pg.K_F14,
        pg.K_TAB,
        pg.K_n,
        pg.K_ESCAPE,
        pg.K_F3,
        pg.K_F2,
        pg.K_F3,
        pg.K_F4,
        pg.K_TAB,
        pg.K_RIGHT,
        pg.K_c,
        pg.K_F4,
        None,
    ]:
        time.sleep(0.2 if key else 1)
        if key:
            pg.event.post(pg.event.Event(pg.KEYDOWN, key=key))
        else:
            pg.event.post(pg.event.Event(pg.QUIT))


Thread(target=events, daemon=True).start()
main()
assert (Path(tmp.name) / "EN/DOS/STUNTS.COM").exists()
assert (Path(tmp.name) / "trofei.json").exists() and Palmares().dati["avvisi"]
assert Palmares().registro.s["livree"]["COUN"] == 9
assert Palmares().coppa.s["attiva"]
assert Palmares().dati["meteo"] == 1 and not Palmares().tour.s["attiva"]
print("Avvio OK")
