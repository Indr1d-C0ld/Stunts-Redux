"""Generate private run-time data from a trusted Stunts 1.1 installation."""

from pathlib import Path
import argparse, shutil, struct, tempfile, subprocess, sys, json, zipfile

ROOT = Path(__file__).resolve().parents[1]


def stage(source, target):
    # A flat private directory. Do not copy paths, links or user profiles.
    def place(name, stream):
        dest = target / Path(name).name.upper()
        if dest.parent != target or not dest.name or dest.name.startswith("."):
            return
        with dest.open("xb") as out:
            shutil.copyfileobj(stream, out)

    if source.is_dir():
        for f in source.iterdir():
            if f.is_file() and not f.is_symlink():
                with f.open("rb") as stream:
                    place(f.name, stream)
    else:
        with zipfile.ZipFile(source) as archive:
            roots = [
                f for f in archive.namelist() if Path(f).name.upper() == "STUNTS.COM"
            ]
            if len(roots) != 1:
                raise SystemExit("Expected one directory containing STUNTS.COM")
            for f in archive.infolist():
                if not f.is_dir() and Path(f.filename).parent == Path(roots[0]).parent:
                    with archive.open(f) as stream:
                        place(f.filename, stream)
    if not (target / "STUNTS.COM").is_file():
        raise SystemExit("Missing STUNTS.COM")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", type=Path, help="trusted DOS game directory or ZIP")
    parser.add_argument("--core", type=Path, help="local DOSBox Pure libretro .so")
    parser.add_argument(
        "--italian", type=Path, help="optional local Italian overlay directory"
    )
    args = parser.parse_args()
    outputs = [ROOT / "grafica", ROOT / "lingue"]
    if any(p.exists() for p in outputs):
        raise SystemExit(
            "Move existing grafica and lingue aside before importing again."
        )
    if args.core and not args.core.is_file():
        raise SystemExit("Invalid core path")
    with tempfile.TemporaryDirectory(dir=ROOT, prefix=".import-") as tmp:
        base = Path(tmp)
        for sub in ("dos", "moduli", "risultati", "lingue"):
            (base / sub).mkdir()
        stage(args.game, base / "dos")
        g = base / "grafica"
        shutil.copytree(ROOT / "metadata", g)
        brakes, grip = {}, {}
        for f in sorted((base / "dos").glob("CAR*.RES")):
            key = f.stem[3:]
            sim = f.read_bytes()[38:]
            brakes[key] = struct.unpack_from("<H", sim, 4)[0]
            grip[key] = [
                struct.unpack_from("<H", sim, 164)[0],
                *struct.unpack_from("<6H", sim, 180),
            ]
        for name, obj in (("freni", brakes), ("aderenza", grip)):
            (g / (name + ".json")).write_text(json.dumps(obj))
        for tool in ("decode", "atlante", "telai", "abitacoli", "ritratti"):
            subprocess.run(
                [sys.executable, str(ROOT / "tools" / (tool + ".py"))],
                cwd=base,
                check=True,
            )
        (base / "dos").rename(base / "lingue/EN")
        if args.italian:
            shutil.copytree(args.italian, base / "lingue/IT")
        for path in outputs:
            (base / path.name).rename(path)
    if args.core:
        target = ROOT / "motore/dosbox_pure_libretro.so"
        if target.resolve() != args.core.resolve():
            shutil.copyfile(args.core, target)
    print(
        "Private assets ready. Run bash motore/build.sh with the libretro core in motore/."
    )


if __name__ == "__main__":
    main()
