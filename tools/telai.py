from testi import items, Path, struct
import json

out = {}
for f in sorted(Path("moduli").glob("ST*.P3S")):
    b = next(v for k, p, v in items(f.read_bytes()) if k == "car0")
    n, m, c, _ = b[:4]
    vs = list(struct.iter_unpack("<hhh", b[4 : 4 + 6 * n]))
    pos = 4 + 6 * n + 8 * m
    faces = []
    for j in range(m):
        t, flags = b[pos : pos + 2]
        count = {11: 2, 12: 6}.get(t, t)
        mat = b[pos + 2 : pos + 2 + c]
        pos += 2 + c
        ids = list(b[pos : pos + count])
        assert max(ids) < n
        faces.append([t, mat[0], len(set(mat)) > 1, ids])
        pos += count
    assert len(b) - pos <= 3
    print(f.stem, n, m, [(ids[0], vs[ids[0]]) for t, _, _, ids in faces if t == 12])
    out[f.stem[2:]] = [vs, faces]
assert len(out) == 11
Path("grafica/telai.json").write_text(json.dumps(out, separators=(",", ":")))
