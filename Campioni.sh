#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec ./Roland.sh --campioni "$@"
