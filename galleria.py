"""Verifica e pubblica localmente la raccolta delle 11 viste di guida."""

from pathlib import Path
import numpy as np
from types import SimpleNamespace
import json, base64
from abitacolo import pg, render, COLORS

pg.display.init()
pg.display.set_mode((320, 200), pg.HIDDEN)
nomi = [
    "Lamborghini Countach",
    "Ferrari GTO",
    "Jaguar XJR9",
    "Lancia Delta HF Integrale",
    "Lamborghini LM-002",
    "Porsche 962",
    "Porsche Carrera 4",
    "Porsche March Indy",
    "Corvette ZR1",
    "Acura NSX",
    "Audi Quattro Sport",
]
records = []
for j in range(11):
    path = Path(f"prove_auto/{j:02}")
    car, v, r, g, ok = path.with_suffix(".txt").read_text().split()
    assert (
        car
        == list(
            [
                "COUN",
                "FGTO",
                "JAGU",
                "LANC",
                "LM02",
                "P962",
                "PC04",
                "PMIN",
                "VETT",
                "ANSX",
                "AUDI",
            ]
        )[j]
        and ok == "True"
    )
    src = pg.image.load(str(path) + "-dos.png").convert()
    panel = SimpleNamespace(
        last=(0, 20, 0, 0, int(r), int(g)), modello=car, angoli=(0, 0, 0), it=True
    )
    colors = []
    for it in [False, True]:
        panel.it = it
        s = render(src, panel)
        assert s is not src
        n = len(np.unique(pg.surfarray.array2d(s)))
        colors.append(n)
        assert n <= 256
        pg.image.save(s, str(path) + ("-it.png" if it else "-en.png"))
    print(car, v, r, g, colors)
    records.append([nomi[j], v, r, g])
assert len(records) == len(COLORS)
page = Path("galleria.template").read_text().replace("/*AUTO*/", json.dumps(records))
images = {
    f.stem: "data:image/png;base64," + base64.b64encode(f.read_bytes()).decode("ascii")
    for f in Path("prove_auto").glob("??-*.png")
    if f.stem[3:] in ("it", "en", "dos")
}
assert len(images) == 33
Path("Abitacoli.html").write_text(page.replace("/*IMMAGINI*/", json.dumps(images)))
