from contextlib import contextmanager
import sys


@contextmanager
def separa_motori(drive, enabled):
    """Solo Stunts 1.1 noto. Lavorare sulla copia di sessione prima del boot."""
    from hashlib import sha256

    if not enabled:
        yield False
        return
    path = drive / "EGA.CMN"
    raw = path.read_bytes()
    if (
        sha256(raw).hexdigest()
        != "a151bea866218395d1cbf760a4ac6f8679a621251420ee6922dca6a1f2dbfeb9"
    ):
        print("Banco DOS non riconosciuto / unknown DOS build", file=sys.stderr)
        yield False
        return
    # 26ba:0477, 68 bit Huffman dopo il primo semibyte. Passa zero come
    # volume ENGI e conserva il volume originale in DI per le altre voci.
    try:
        path.write_bytes(
            raw[:83008] + bytes.fromhex("2d4471c211493caf4d") + raw[83017:]
        )
        yield True
    finally:
        path.write_bytes(raw)


@contextmanager
def separa_gomme(drive, enabled, colpi=False):
    """Termina le sole tracce sostituite prima della nota."""
    from hashlib import sha256

    if not enabled:
        yield False
        return
    path = drive / "GEENG.SFX"
    raw = path.read_bytes()
    if (
        sha256(raw).hexdigest()
        != "3a8b263a1643f4dcd5879c0f3deb149f796f1ce44c821280814ea39f4858da2e"
    ):
        print("Pneumatici DOS originali / original DOS tyres", file=sys.stderr)
        yield False
        return
    data = bytearray(raw)
    data[1798] = data[2049] = 0xD9
    if colpi:
        # CRAS, BUMP e SCRA. Manteniamo STAR, STOP, BLOW e MTIN.
        data[1742] = data[1961] = data[2012] = 0xD9
    try:
        path.write_bytes(data)
        yield True
    finally:
        path.write_bytes(raw)
