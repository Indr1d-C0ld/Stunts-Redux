from pathlib import Path
import struct


def items(b):
    n = struct.unpack_from("<H", b, 4)[0]
    starts = [6 + 8 * n + x for x in struct.unpack_from("<%dI" % n, b, 6 + 4 * n)]
    for i, p in enumerate(starts):
        key = b[6 + 4 * i : 10 + 4 * i].decode("ascii", "replace")
        end = min((q for q in starts if q > p), default=len(b))
        yield key, p, b[p:end]


files = sorted(Path("moduli").glob("*.PRE")) + sorted(Path("dos").glob("*.RES"))
if __name__ == "__main__":
    for f in files:
        print(f.stem)
        for k, p, s in items(f.read_bytes()):
            if k.startswith("e") and not k.startswith("ea0") or k == "gver":
                print(k, repr(s.strip(b"\0").decode("cp437"))[:340])
