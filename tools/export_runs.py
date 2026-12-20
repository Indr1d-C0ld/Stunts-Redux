"""Publish only measured car telemetry from a prepared developer installation."""

from pathlib import Path
import gzip, sys
import numpy as np


def export(src, dst):
    # Position, orientation, steering, RPM, speeds, suspension, wheel contacts,
    # pedals, gear, surfaces and finish flag. Zero all non-telemetry fields.
    mask = np.zeros(208, dtype=bool)
    for begin, end in (
        (0, 12),
        (24, 30),
        (32, 36),
        (42, 46),
        (84, 92),
        (116, 140),
        (188, 191),
        (193, 198),
        (201, 202),
    ):
        mask[begin:end] = True
    for series in ("tour", "coppa"):
        for p in (src / series).glob("*.gz"):
            a = np.frombuffer(gzip.decompress(p.read_bytes()), dtype="u1").reshape(
                -1, 208
            )
            clean = np.zeros_like(a)
            clean[:, mask] = a[:, mask]
            (dst / series / p.name).write_bytes(gzip.compress(clean.tobytes(), mtime=0))
    with np.load(src / "piloti.npz") as data:
        np.savez_compressed(
            dst / "runs.npz", **{f"t{i}": data[f"t{i}"] for i in range(1, 7)}
        )


if __name__ == "__main__":
    export(Path(sys.argv[1]), Path(__file__).resolve().parents[1] / "metadata")
