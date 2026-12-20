from testi import items, Path, struct
import numpy as np
from PIL import Image
import json

app = Path("grafica")


def res(nome):
    return {k: s for k, _, s in items(Path("moduli", nome).read_bytes())}


def imm(s):
    w, h = struct.unpack_from("<HH", s)
    if s[14] & 16:
        return np.frombuffer(s[16:], dtype="u1").reshape(w, h).T
    return np.frombuffer(s[16:], dtype="u1").reshape(h, w)


pal = np.frombuffer(res("SDMAIN.PVS")["!pal"][16:], dtype="u1").reshape(256, 3)
pal = pal * 4 + (pal >> 4)
menu = res("SDOSEL.PVS")
import csv

dati = {"palette": pal}


with np.load(app / "runs.npz") as data:
    dati.update(dict(data))
    for i in range(1, 7):
        dati[f"p{i}"] = imm(menu[f"opp{i}"])[2:-2, 2:-2]
        for k in ("WIN", "LOSE"):
            frames = [
                imm(s)
                for name, s in res(f"OPP{i}{k}.PVS").items()
                if name.startswith("op")
            ]
            dati[f"{k}{i}"] = np.stack(
                [
                    np.asarray(
                        Image.fromarray(a).resize((60, 40), Image.Resampling.NEAREST)
                    )
                    for a in frames
                ]
            )
        dati[f"s{i}"] = np.frombuffer(res(f"OPP{i}.PRE")["sped"], dtype="u1")
np.savez_compressed(app / "piloti.npz", **dati)
