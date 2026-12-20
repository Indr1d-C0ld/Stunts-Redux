import os

os.environ["SDL_VIDEODRIVER"] = "dummy"
from ricognizione import *

pg.display.init()
pg.font.init()
pg.display.set_mode((400, 240))
v = Volo()
samples = [
    ("DEFAULT", 100),
    ("HELL5", 8),
    ("CTRACK06", 3),
    ("FUNHILLS", 7),
    ("DEFAULT", 19),
    ("CTRACK09", 4),
]
sheet = pg.Surface((800, 720))
for i, (k, node) in enumerate(samples):
    v.apri(k)
    for j, r in enumerate(v.vie):
        if node in r:
            v.percorso(j)
            v.d = v.inizi[r.index(node)]
            break
    s = v.frame(0.1)
    sheet.blit(s, (i % 2 * 400, i // 2 * 240))
pg.image.save(sheet, "Ricognizione.png")
print("immagini", flush=True)
routes = 0
for k in v.nomi:
    v.apri(k)
    assert not v.pista.ignoti
    for j, via in enumerate(v.vie):
        routes += 1
        assert all(ELEMENTI[v.nodi[i][0]][0] in OGGETTI for i in via)
        assert len(v.s) == len(v.xyz) and np.all(np.diff(v.s) > 0), k
        for key in [
            pg.K_r,
            pg.K_z,
            pg.K_m,
            pg.K_l,
            pg.K_LEFT,
            pg.K_RIGHT,
            pg.K_SPACE,
            pg.K_TAB,
        ]:
            v.tasto(key)
            s = v.frame(1 / 30)
            assert s.get_bitsize() == 8 and s.get_size() == (400, 240)
print(len(v.nomi), routes)
