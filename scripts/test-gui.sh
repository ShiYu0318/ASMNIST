#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
cache="$(getconf DARWIN_USER_CACHE_DIR)ASMNIST-x86"
export WINEPREFIX="$cache/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
wine="$cache/Wine Stable.app/Contents/Resources/wine/bin/wine"
scratch=$(mktemp -d "$cache/check.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
if [ -d local-audio ]; then cp -R local-audio "$scratch/"; fi
mkdir "$scratch/models"
cp -R data "$scratch/"
cp models/study.* models/checks.txt models/port.txt models/paths.csv models/reference.csv "$scratch/models/"
cp models/ctc.bin models/ctc.csv "$scratch/models/"
cp .tools/ml.exe src/asm/*.asm "$scratch/"
(cd "$scratch" && "$wine" ml.exe /c /Cp /coff main.asm)
.tools/ziglang/zig cc -DASMNIST_QA -target x86-windows-gnu -O2 -s src/gui.c "$scratch/main.obj" lib/Irvine32.lib -luser32 -lgdi32 -lwinmm -o "$scratch/qa.exe"
(cd "$scratch" && "$wine" qa.exe)
# Exercise the CLI on the Tiny model saved by the GUI in the disposable directory.
(cd "$scratch" && "$wine" qa.exe test && "$wine" qa.exe train 318 && "$wine" qa.exe test && "$wine" qa.exe analyze)
# Sequence recognition: MASM CTC kernels against the C reference, then the shipped CTC model.
(cd "$scratch" && "$wine" qa.exe ctc-check && "$wine" qa.exe ctc-test)
if [ -n "${CAPTURE_DIR:-}" ]; then mkdir -p "$CAPTURE_DIR"; cp "$scratch"/*.wav "$scratch"/*.rgb "$CAPTURE_DIR/"; fi
