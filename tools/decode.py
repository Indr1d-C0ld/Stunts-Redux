from pathlib import Path


def decode(d):
    assert d[0] == 2
    n = int.from_bytes(d[1:4], "little")
    k = d[4]
    p = 5 + k
    table = {}
    code = 0
    for length, count in enumerate(d[5:p], 1):
        code *= 2
        for symbol in d[p : p + count]:
            table[length, code] = symbol
            code += 1
        p += count
    out = bytearray()
    code = length = 0
    for b in d[p:]:
        for shift in range(7, -1, -1):
            code = 2 * code + ((b >> shift) & 1)
            length += 1
            if (length, code) in table:
                out.append(table[length, code])
                code = length = 0
                if len(out) == n:
                    return bytes(out)
    raise ValueError(len(out))


if __name__ == "__main__":
    for f in Path("dos").glob("*"):
        if f.suffix in (".CMN", ".DIF", ".COD", ".PRE", ".P3S", ".PVS", ".PES"):
            d = f.read_bytes()
            if d[0] != 2:
                continue
            b = decode(d)
            (Path("moduli") / f.name).write_bytes(b)
            print(f, len(b), b[:24].hex(" "))


def rle(d):
    assert d[0] == 1
    n = int.from_bytes(d[1:4], "little")
    k = d[8] & 127
    esc = d[9 : 9 + k]
    data = d[9 + k :]
    assert len(data) == int.from_bytes(d[4:8], "little")
    if not d[8] & 128:
        blocks = data.split(esc[1:2])
        assert len(blocks) % 2
        data = blocks[0] + b"".join(
            a * b[0] + b[1:] for a, b in zip(blocks[1::2], blocks[2::2])
        )
    out = bytearray()
    it = iter(data)
    for x in it:
        e = esc.find(bytes([x]))
        if e < 0:
            out.append(x)
            continue
        if e == 0:
            count = next(it)
        elif e == 2:
            count = next(it) + 256 * next(it)
        else:
            count = e
        out.extend([next(it)] * count)
    assert len(out) == n, (len(out), n)
    return bytes(out)


if __name__ == "__main__":
    for f in Path("dos").glob("*"):
        if f.suffix in (".P3S", ".PVS", ".PES"):
            d = f.read_bytes()
            assert d[0] == 130
            b = rle(decode(d[4:]))
            assert len(b) == int.from_bytes(d[1:4], "little")
            (Path("moduli") / f.name).write_bytes(b)
