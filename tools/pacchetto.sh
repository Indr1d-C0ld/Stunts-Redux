#!/bin/bash
# I pacchetti pronti, in engine/build: tools/pacchetto.sh [linux] [debian] [windows]   (senza argomenti li fa tutti)
#   stunts-redux-<versione>-linux-x86_64.tar.gz     si estrae e si avvia; porta con sé SDL3 e sndio (da tools/deps/sysroot)
#   stunts-redux_<versione>_amd64.deb               per Debian 13 e derivate; SDL3 è quella del sistema
#   stunts-redux-<versione>-windows-x86_64.zip      compilato da qui con llvm-mingw (tools/windows.cmake); porta con sé SDL3.dll
#   SHA256SUMS.txt                             le impronte dei pacchetti di questa versione
# Ognuno si compila in una cartella sua e non contiene percorsi locali. Le date vengono dal commit: stesso commit, stessi file.
set -euo pipefail
umask 022
RADICE="$(cd "$(dirname "$0")/.." && pwd)"
SYSROOT="$RADICE/tools/deps/sysroot/usr"; LIB="$SYSROOT/lib/x86_64-linux-gnu"
USCITA="$RADICE/engine/build"; B="$USCITA/pacchetto"
V="$(sed -n 's/^project(stunts VERSION \([0-9.]*\).*/\1/p' "$RADICE/engine/CMakeLists.txt")"
SOURCE_DATE_EPOCH="$(git -C "$RADICE" log -1 --format=%ct)"; export SOURCE_DATE_EPOCH
DATA="$(date -u -d "@$SOURCE_DATE_EPOCH" +%F)"
PREFISSO="-ffile-prefix-map=$RADICE=."

pulito() { if command grep -rlaF "$RADICE" "$1" || command grep -rlaF "$HOME" "$1"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi; }
riempi() { sed -e "s/@VERSIONE@/$V/g" -e "s/@DATA@/$DATA/g" "$1"; }
documenti() { mkdir -p "$1"; cp -r "$RADICE/docs" "$1/docs"; cp "$RADICE/README.md" "$1/"; find "$1" -type d -exec chmod 755 {} +; find "$1/docs" "$1/README.md" -type f -exec chmod 644 {} +; }

# Dati e mod come stanno nel repository; dei file del 1990 non deve passarne nessuno.
dati() {
  mkdir -p "$1"; cp -r "$RADICE/data" "$RADICE/mod" "$1/"; find "$1/data" "$1/mod" -type d -exec chmod 755 {} +; find "$1/data" "$1/mod" -type f -exec chmod 644 {} +
  local f; while IFS= read -r f; do [[ -f "$RADICE/data/piste/$(basename "$f")" || "$f" == *"/mod/"* ]] || { [[ "$f" == *"/data/scuola/piste/"* ]] && grep -q "\"$(basename "$f" .TRK)\"" "$RADICE/engine/strumenti/circuiti.cpp"; } || { echo "una pista che non è nostra: $f" >&2; exit 1; }; done < <(find "$1/data" "$1/mod" -iname '*.trk')
  if find "$1" \( -iname '*.pvs' -o -iname '*.pre' -o -iname '*.p3s' -o -iname '*.pes' -o -iname '*.vce' -o -iname '*.kms' \) | command grep -q .; then echo "file del 1990 nel pacchetto" >&2; exit 1; fi
}
licenze() { mkdir -p "$1"; install -m644 "$RADICE/engine/terzi/tomlplusplus/LICENSE" "$1/tomlplusplus.txt"; }
SENZA=(-DSTUNTS_PISTE:STRING= -DSTUNTS_DATI:STRING=data -DSTUNTS_MOD:STRING=mod)      # nei pacchetti che si estraggono i dati stanno accanto al programma

linux() {
  local nome="stunts-redux-$V-linux-x86_64"; local d="$B/$nome"
  cmake -S "$RADICE/engine" -B "$B/cmake" -G Ninja "${SENZA[@]}" -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_BUILD_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO" -DCMAKE_C_FLAGS="$PREFISSO" \
    -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake" --target stunts -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/lib" "$d/licenze"
  strip -o "$d/stunts" "$B/cmake/stunts"; chmod 755 "$d/stunts"; dati "$d"; licenze "$d/licenze"
  for l in libSDL3.so.0 libsndio.so.7; do cp -L "$LIB/$l" "$d/lib/$l"; chmod 644 "$d/lib/$l"; done
  install -m644 "$SYSROOT/share/doc/libsdl3-0/copyright" "$d/licenze/SDL3.txt"; install -m644 "$SYSROOT/share/doc/libsndio7.0/copyright" "$d/licenze/sndio.txt"
  install -m644 "$RADICE/LICENSE" "$d/"; documenti "$d"; pulito "$d"
  tar -C "$B" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" -cf - "$nome" | gzip -9n > "$USCITA/$nome.tar.gz"
}

debian() {
  local d="$B/debian/radice" f="$RADICE/engine/piattaforma" doc
  cmake -S "$RADICE/engine" -B "$B/cmake-debian" -G Ninja -DSTUNTS_PISTE= -DSTUNTS_DATI=/usr/share/games/stunts-redux/data -DSTUNTS_MOD=/usr/share/games/stunts-redux/mod -DCMAKE_PREFIX_PATH="$SYSROOT" -DCMAKE_SKIP_RPATH=ON -DCMAKE_CXX_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" -DCMAKE_C_FLAGS="$PREFISSO -fstack-protector-strong -fcf-protection" \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_EXE_LINKER_FLAGS="-pie -Wl,-z,relro,-z,now -Wl,--as-needed -Wl,-rpath-link,$LIB" >/dev/null
  cmake --build "$B/cmake-debian" --target stunts -j "${FILI:-8}" >/dev/null
  rm -rf "$B/debian"; mkdir -p "$d/DEBIAN" "$d/usr/games" "$B/debian/debian"; doc="$d/usr/share/doc/stunts-redux"
  strip --remove-section=.comment --remove-section=.note -o "$d/usr/games/stunts-redux" "$B/cmake-debian/stunts"; chmod 755 "$d/usr/games/stunts-redux"
  dati "$d/usr/share/games/stunts-redux"
  install -Dm644 "$f/debian/it.melchior.stunts.desktop" "$d/usr/share/applications/it.melchior.stunts.desktop"
  mkdir -p "$d/usr/share/metainfo" "$d/usr/share/man/man6"; riempi "$f/debian/it.melchior.stunts.metainfo.xml" > "$d/usr/share/metainfo/it.melchior.stunts.metainfo.xml"
  for n in 16 24 32 48 64 128 256; do install -Dm644 "$f/emblema/stunts-$n.png" "$d/usr/share/icons/hicolor/${n}x$n/apps/it.melchior.stunts.png"; done
  riempi "$f/debian/stunts-redux.6" | gzip -9n > "$d/usr/share/man/man6/stunts-redux.6.gz"
  documenti "$doc"
  printf 'stunts-redux (%s) stable; urgency=medium\n\n  * https://github.com/Indr1d-C0ld/Stunts-Redux/releases/tag/v%s\n\n -- Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>  %s\n' "$V" "$V" "$(LC_ALL=C date -u -R -d "@$SOURCE_DATE_EPOCH")" | gzip -9n > "$doc/changelog.gz"
  cat > "$doc/copyright" <<'C'
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Stunts Redux
Source: https://github.com/Indr1d-C0ld/Stunts-Redux

Files: *
Copyright: 2026 Indr1d-C0ld
License: GPL-3
 On Debian systems, the full text is in /usr/share/common-licenses/GPL-3.

Files: engine/terzi/tomlplusplus/*
Copyright: Mark Gillard <mark.gillard@outlook.com.au>
License: Expat
 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:
 .
 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.
 .
 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
C
  chmod 644 "$doc/copyright" "$doc/changelog.gz"
  # le dipendenze di sistema le calcola dpkg-shlibdeps; SDL3 si dichiara a mano, perché qui sta nella cartella delle dipendenze e non nel sistema
  printf 'Source: stunts-redux\n\nPackage: stunts-redux\nArchitecture: amd64\n' > "$B/debian/debian/control"
  local dip; dip="$(cd "$B/debian" && dpkg-shlibdeps -O --ignore-missing-info -l"$LIB" radice/usr/games/stunts-redux 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
  [[ "$dip" == *libc6* && "$dip" == *libstdc++6* ]] || { echo "dipendenze non trovate: $dip" >&2; exit 1; }
  [[ "$dip" == *libsdl3-0* ]] || dip="$dip, libsdl3-0 (>= 3.2.0)"
  cat > "$d/DEBIAN/control" <<C
Package: stunts-redux
Version: $V
Architecture: amd64
Maintainer: Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>
Installed-Size: $(du -sk --apparent-size "$d/usr" | cut -f1)
Depends: $dip
Section: games
Priority: optional
Homepage: https://github.com/Indr1d-C0ld/Stunts-Redux
Description: simulatore di guida acrobatica in pixel art
 Undici auto simulate pezzo per pezzo, sei avversari con la stessa fisica di
 chi gioca, sedici piste con salti, giri della morte e avvitamenti, campionati,
 replay, assetti, carrozzeria, meteo e 729 obiettivi. Un cantiere per costruire
 le proprie piste e una piattaforma per le mod.
 .
 Il gioco è in italiano; la traduzione inglese è compresa come mod. Non usa la
 rete. Non contiene file di Stunts (1990).
C
  (cd "$d" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums); find "$d" -type d -exec chmod 755 {} +; chmod 644 "$d"/DEBIAN/*; pulito "$d"
  dpkg-deb --root-owner-group -Zxz --build "$d" "$USCITA/stunts-redux_${V}_amd64.deb" >/dev/null
}

windows() {
  local nome="stunts-redux-$V-windows-x86_64"; local d="$B/$nome" m="${LLVM_MINGW:-$RADICE/tools/deps/windows/llvm-mingw}" s="${SDL3_MINGW:-$RADICE/tools/deps/windows/sdl3}"
  local vero; vero="$(readlink -f "$m")"
  cmake -S "$RADICE/engine" -B "$B/cmake-windows" -G Ninja "${SENZA[@]}" -DCMAKE_TOOLCHAIN_FILE="$RADICE/tools/windows.cmake" -DCMAKE_CXX_FLAGS="$PREFISSO -ffile-prefix-map=$vero=llvm-mingw" -DCMAKE_C_FLAGS="$PREFISSO" >/dev/null
  cmake --build "$B/cmake-windows" --target stunts -j "${FILI:-8}" >/dev/null
  rm -rf "$d"; mkdir -p "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/stunts.exe" "$B/cmake-windows/stunts.exe"; dati "$d"; licenze "$d/licenze"
  "$m/bin/x86_64-w64-mingw32-strip" -o "$d/SDL3.dll" "$s/bin/SDL3.dll"
  local estranee; estranee="$(for f in "$d"/*.exe "$d"/*.dll; do "$m/bin/llvm-objdump" -p "$f" | sed -n 's/.*DLL Name: //p'; done | sort -uf | command grep -viE '^(SDL3|KERNEL32|USER32|GDI32|SHELL32|ADVAPI32|OLE32|OLEAUT32|IMM32|SETUPAPI|VERSION|WINMM|msvcrt)\.dll$|^api-ms-win-crt-' || true)"
  [[ -z "$estranee" ]] || { echo "DLL che non sono di Windows: $estranee" >&2; exit 1; }
  documenti "$d"; cp "$RADICE/LICENSE" "$d/LICENSE.txt"; cp "$s/LICENSE.txt" "$d/licenze/SDL3.txt"
  cp "$m/LICENSE.TXT" "$d/licenze/LLVM-libcxx.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$d/licenze/mingw-w64.txt"; cp "$m/x86_64-w64-mingw32/share/mingw32/COPYING.winpthreads.txt" "$d/licenze/winpthreads.txt"
  riempi "$RADICE/engine/piattaforma/windows/LEGGIMI.txt" | sed 's/$/\r/' | { printf '\xef\xbb\xbf'; cat; } > "$d/LEGGIMI.txt"; pulito "$d"
  if command grep -rlaF "$vero" "$d"; then echo "percorsi locali nel pacchetto" >&2; exit 1; fi
  python3 - "$B" "$nome" "$USCITA/$nome.zip" <<'P'
import os, pathlib, sys, time, zipfile
base, nome, uscita = sys.argv[1:]; quando = time.gmtime(int(os.environ["SOURCE_DATE_EPOCH"]))[:6]
with zipfile.ZipFile(uscita, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(p for p in pathlib.Path(base, nome).rglob("*") if p.is_file()):
        i = zipfile.ZipInfo(f.relative_to(base).as_posix(), quando); i.compress_type = zipfile.ZIP_DEFLATED; i.create_system = 3; i.external_attr = 0o100644 << 16
        z.writestr(i, f.read_bytes())
P
}

[[ $# -gt 0 ]] || set -- linux debian windows
for a in "$@"; do case "$a" in linux|debian|windows) "$a";; *) echo "pacchetto sconosciuto: $a" >&2; exit 2;; esac; done
cd "$USCITA"; shopt -s nullglob; sha256sum "stunts-redux-$V-"*.tar.gz "stunts-redux_${V}_"*.deb "stunts-redux-$V-"*.zip | tee SHA256SUMS.txt
