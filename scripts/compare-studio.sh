#!/bin/bash
# Compare two source trees without changing any of their checkpoints.
set -euo pipefail
cd "$(dirname "$0")/.."
prior=${1:?path to previous project root}
dest=${2:?path to results directory}
mkdir -p "$dest"
cache="$(getconf DARWIN_USER_CACHE_DIR)ASMNIST-x86"
export WINEPREFIX="$cache/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
wine="$cache/Wine Stable.app/Contents/Resources/wine/bin/wine"
scratch=$(mktemp -d "$cache/pair.XXXXXXXX")
trap 'rm -rf "$scratch"' EXIT
mkdir "$scratch/models"
cp -R data "$scratch/"
cp .tools/ml.exe "$scratch/"
for version in old new; do
 base=.
 if [ "$version" = old ]; then base=$prior; fi
 asm="$base/src/asm"
 if [ ! -d "$asm" ]; then asm="$base/src"; fi
 cp "$asm"/*.asm "$scratch/"
 # Narrow the study loop to the five affected trials, no final retraining.
 sed 's/\.while ebx<27/.while ebx<26\
  .if ebx!=5 \&\& ebx!=7 \&\& ebx!=11 \&\& ebx!=13 \&\& ebx!=14\
   inc ebx\
   .continue\
  .endif/' "$asm/controller.asm" > "$scratch/controller.asm"
 (cd "$scratch" && "$wine" ml.exe /c /Cp /coff main.asm)
 .tools/ziglang/zig cc -target x86-windows-gnu -O2 -s "$base/src/gui.c" "$scratch/main.obj" lib/Irvine32.lib -luser32 -lgdi32 -lwinmm -o "$scratch/$version.exe"
done
for round in 1 2 3; do
 order='old new'
 if [ "$round" = 2 ]; then order='new old'; fi
 for version in $order; do
  (cd "$scratch" && "$wine" "$version.exe" study)
  cp "$scratch/models/study.csv" "$dest/$version-$round.csv"
 done
done
