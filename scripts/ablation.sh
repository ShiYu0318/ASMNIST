#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
cache="$(getconf DARWIN_USER_CACHE_DIR)ASMNIST-x86"
export WINEPREFIX="$cache/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
wine="$cache/Wine Stable.app/Contents/Resources/wine/bin/wine"
scratch=$(mktemp -d "$cache/ablation.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cp -R data "$scratch/"
cp .tools/ml.exe src/asm/*.asm "$scratch/"
(cd "$scratch" && "$wine" ml.exe /c /Cp /coff main.asm) >&2
.tools/ziglang/zig cc -DASMNIST_ABLATION -target x86-windows-gnu -O2 -s src/gui.c "$scratch/main.obj" lib/Irvine32.lib -luser32 -lgdi32 -lwinmm -o "$scratch/ablation.exe"
(cd "$scratch" && "$wine" ablation.exe)
