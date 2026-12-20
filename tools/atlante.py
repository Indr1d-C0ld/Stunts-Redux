"""Verifica tutte le forme GAME e le tre versioni di ciascuna auto."""

from testi import Path, items, struct
import json, csv

app = Path(".")
out = {}
with open("risultati/atlante.tsv", "w") as f:
    w = csv.writer(f, delimiter="\t")
    w.writerow("archivio forma vertici facce ruote varianti".split())
    for p in sorted(Path("moduli").glob("*.P3S")):
        if p.stem == "TITLE":
            continue
        for k, _, b in items(p.read_bytes()):
            car = p.stem.startswith("ST")
            if car and not k.startswith("car"):
                continue
            n, m, c, _ = b[:4]
            vs = list(struct.iter_unpack("<hhh", b[4 : 4 + 6 * n]))
            pos = 4 + 6 * n + 8 * m
            faces = []
            for j in range(m):
                t, flags = b[pos : pos + 2]
                count = {11: 2, 12: 6}.get(t, t)
                mat = list(b[pos + 2 : pos + 2 + c])
                pos += 2 + c
                ids = list(b[pos : pos + count])
                assert max(ids) < n and len(ids) == count
                faces.append([t, flags, mat, ids])
                pos += count
            assert len(b) - pos <= 3
            name = p.stem[2:] + ":" + k[-1] if car else p.stem[-1] + ":" + k
            assert name not in out
            out[name] = [vs, faces]
            w.writerow([p.name, k, n, m, sum(t == 12 for t, _, _, _ in faces), c])
print(
    len(out), sum(len(a) for a, b in out.values()), sum(len(b) for a, b in out.values())
)
(app / "grafica/atlante.json").write_text(json.dumps(out, separators=(",", ":")))
