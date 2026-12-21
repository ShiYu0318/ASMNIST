#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
cache="$(getconf DARWIN_USER_CACHE_DIR)ASMNIST-x86"
export WINEPREFIX="$cache/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
wine="$cache/Wine Stable.app/Contents/Resources/wine/bin/wine"
scratch=$(mktemp -d "$cache/capture.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
cp -R data "$scratch/"
mkdir "$scratch/models"
cp models/study.* models/checks.txt models/port.txt models/paths.csv models/reference.csv "$scratch/models/"
cp models/ctc.bin models/ctc.csv "$scratch/models/"
cp .tools/ml.exe src/asm/*.asm "$scratch/"
(cd "$scratch" && "$wine" ml.exe /c /Cp /coff main.asm) >&2
.tools/ziglang/zig cc -DASMNIST_CAPTURE -target x86-windows-gnu -O2 -s src/gui.c "$scratch/main.obj" lib/Irvine32.lib -luser32 -lgdi32 -lwinmm -o "$scratch/capture.exe"
(cd "$scratch" && "$wine" capture.exe)
mkdir -p docs/figures
for f in "$scratch"/*.bmp;do
  name=$(basename "$f" .bmp)
  sips -s format png "$f" --out "docs/figures/$name.png" >/dev/null
done
cp "$scratch/confusion.csv" experiments/
