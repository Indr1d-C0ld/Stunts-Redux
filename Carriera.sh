#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec ./Avvia.sh --carriera "$@"
