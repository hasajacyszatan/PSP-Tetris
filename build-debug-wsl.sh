#!/usr/bin/env bash
# Buduje PSPTetris w trybie Debug z symbolami dla PPSSPP.
set -euo pipefail

export PSPDEV="${PSPDEV:-$HOME/pspdev}"
export PATH="$PATH:$PSPDEV/bin"

ROOT="$(cd "$(dirname "$0")" && pwd)"
cd "$ROOT"

psp-cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"

echo "GOTOWE: $ROOT/build/EBOOT.PBP"
echo "SYMBOLE: $ROOT/build/PSPTetris.elf"
