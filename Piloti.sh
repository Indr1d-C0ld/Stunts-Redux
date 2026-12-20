#!/bin/bash
set -eu
cd "$(dirname "$0")"
export PYGAME_HIDE_SUPPORT_PROMPT=1
exec python3 gioco.py --piloti "$@"
