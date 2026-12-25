#!/bin/bash
# Compila se serve e avvia il gioco. Gli argomenti passano al gioco: ./gioca.sh --pista DEFAULT --auto COUN
set -euo pipefail
QUI="$(cd "$(dirname "$0")" && pwd)"
"$QUI/engine/costruisci.sh" >/dev/null
exec "${STUNTS_BUILD:-$QUI/engine/build}/stunts" "$@"
