"""Estrae i riferimenti MCGA per il compositore degli abitacoli."""

from testi import items, struct, Path
import numpy as np
import csv

root = Path("grafica")


def resource(f):
    return {k: s for k, p, s in items(f.read_bytes())}


def layer(data):
    w, h, _, _, x, y = struct.unpack_from("<6H", data)
    assert len(data) == 16 + w * h
    return x, y, np.frombuffer(data[16:], dtype=np.uint8).reshape(h, w)


pal = np.frombuffer(
    resource(Path("moduli/SDMAIN.PVS"))["!pal"][16:], dtype=np.uint8
).reshape(256, 3)
pal = (pal * 4 + (pal >> 4)).astype(np.uint32)
palette = (pal[:, 0] << 16) | (pal[:, 1] << 8) | pal[:, 2]
out = {"palette": palette}
with open("risultati/abitacoli.tsv", "w") as f:
    w = csv.writer(f, delimiter="\t")
    w.writerow(
        "auto base centro_x centro_y livelli_vel tipo giri_x giri_y livelli_giri".split()
    )
    for file in sorted(Path("moduli").glob("STDA*.PVS")):
        car = file.stem[4:]
        layers = resource(file)
        sim = resource(Path("dos", f"CAR{car}.RES"))["simd"]
        vx, vy, nv = struct.unpack_from("<hhH", sim, 296)
        rx, ry, nr = struct.unpack_from("<hhH", sim, 510)
        ix, iy, face = layer(layers["ins2"])
        x, y, base = layer(layers["dash"])
        typ = {-1: "assente", 0: "digitale"}.get(vy, "analogico")
        w.writerow(
            [
                car,
                y,
                ix + vx if vy > 0 else "-",
                iy + vy if vy > 0 else "-",
                nv,
                typ,
                ix + rx,
                iy + ry,
                nr,
            ]
        )
        out[car + "_info"] = np.array(
            [y, ix, iy, vx, vy, nv, rx, ry, nr, *struct.unpack_from("<HH", sim, 10)],
            dtype=np.int32,
        )
        out[car + "_punti"] = np.frombuffer(sim, dtype=np.uint8)
        out[car + "_base"] = base
        for key in ("whl1", "whl2", "whl3", "ins2", "roof", "gbox", "dast"):
            if key not in layers:
                continue
            u, v, t = layer(layers[key])
            out[car + "_" + key] = t
            out[car + "_" + key + "_xy"] = np.array([u, v])
np.savez_compressed(root / "strumentazione.npz", **out)
