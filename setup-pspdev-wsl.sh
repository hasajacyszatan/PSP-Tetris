#!/usr/bin/env bash
# Konfiguracja zmiennych PSPdev w WSL Ubuntu (uruchamiane jednorazowo).
set -euo pipefail

LINE1='export PSPDEV="$HOME/pspdev"'
LINE2='export PATH="$PATH:$PSPDEV/bin"'

grep -qxF "$LINE1" ~/.bashrc || printf '%s\n' "$LINE1" >> ~/.bashrc
grep -qxF "$LINE2" ~/.bashrc || printf '%s\n' "$LINE2" >> ~/.bashrc

export PSPDEV="$HOME/pspdev"
export PATH="$PATH:$PSPDEV/bin"

echo "PSPDEV=$PSPDEV"
psp-config --pspdev-path
command -v psp-cmake
command -v psp-gdb
command -v psp-addr2line
