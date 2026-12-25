#!/bin/bash
# Configura e compila. Usa la SDL3 di tools/deps/sysroot, se c'è; altrimenti quella del sistema (su Debian 13: libsdl3-dev).
#   engine/costruisci.sh            compila
#   engine/costruisci.sh --prove    compila e lancia le prove
#   engine/costruisci.sh --pulito   ricomincia da zero
# STUNTS_BUILD=/altra/cartella compila lì invece che in engine/build
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"
LIBDIR="$SYSROOT/lib/x86_64-linux-gnu"
BUILD="${STUNTS_BUILD:-$RADICE/engine/build}"
prove=0
for a in "$@"; do case "$a" in --pulito) rm -rf "$BUILD";; --prove) prove=1;; *) echo "opzione sconosciuta: $a" >&2; exit 2;; esac; done
locale=()
[[ -d "$SYSROOT" ]] && locale=(-DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_BUILD_RPATH="$LIBDIR" -DCMAKE_EXE_LINKER_FLAGS="-Wl,--disable-new-dtags")
cmake -S "$RADICE/engine" -B "$BUILD" -G Ninja "${locale[@]}" >/dev/null
cmake --build "$BUILD"
if [[ $prove -eq 1 ]]; then "$BUILD/prove"; fi
