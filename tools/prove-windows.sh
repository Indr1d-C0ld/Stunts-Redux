#!/bin/bash
# Compila la versione per Windows e ne lancia le prove con Wine, ognuna in un processo suo: tools/prove-windows.sh [insieme] [da] [a]
# STUNTS_WIN=/altra/cartella compila lì invece che in engine/build/windows. Usa un prefisso di Wine suo e gira senza finestre.
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"; W="${STUNTS_WIN:-$RADICE/engine/build/windows}"; export D="$W/esiti"; insieme="${1:-$(nproc)}"
export WINEPREFIX="$W/wineprefix" WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="; unset DISPLAY WAYLAND_DISPLAY
cmake -S "$RADICE/engine" -B "$W" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" >/dev/null; cmake --build "$W" -j "$insieme" >/dev/null
rm -rf "$D"; mkdir -p "$D"; export PROVE="$W/prove.exe"
n="$(wine "$PROVE" -c 2>/dev/null | tr -d '\r' | grep -o '[0-9]*$' | tail -1)"; [[ -n "$n" ]] || { echo "prove.exe non parte" >&2; exit 1; }
una() {                                            # la cartella temporanea si imposta dentro Wine: quella dell'ambiente Linux non la vede
  local q="$D/t$1" z; mkdir -p "$q"; cd "$q"; z="Z:${q//\//\\}"
  timeout 1500 wine cmd /c "set TMP=$z&&set TEMP=$z&&Z:${PROVE//\//\\} -f=$1 -l=$1" > "$D/$1.txt" 2>&1 && rm "$D/$1.txt" || echo "$1" >> "$D/falliti"
}
da="${2:-1}"; a="${3:-$n}"; quante=$((a - da + 1))
export -f una; seq "$da" "$a" | xargs -P "$insieme" -I{} bash -c 'una {}'
if [[ -f "$D/falliti" ]]; then for f in $(sort -n "$D/falliti"); do tr -d '\r' < "$D/$f.txt" | grep -v '^$' | head -"${RIGHE:-12}"; done; echo "prove fallite con Wine: $(wc -l < "$D/falliti") su $quante"; exit 1; fi
rm -r "$D"; echo "prove superate con Wine: $quante su $quante"
