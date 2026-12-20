#!/bin/bash
set -eu
cd "$(dirname "$0")"
g++ -std=c++17 -O2 -shared -fPIC ponte.cpp -L. -l:dosbox_pure_libretro.so -Wl,-rpath,'$ORIGIN' -o ponte.so
g++ -std=c++17 -O3 -shared -fPIC poligoni.cpp -o poligoni.so
