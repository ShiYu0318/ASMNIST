#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
root=$PWD
# Use a Wine-safe directory even when a macOS path component ends in a dot.
cache="$(getconf DARWIN_USER_CACHE_DIR)ASMNIST-x86"
mkdir -p "$cache"
export WINEPREFIX="$cache/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
wine="$cache/Wine Stable.app/Contents/Resources/wine/bin/wine"
if [ ! -x "$wine" ]; then
    echo "b50dc50ec7f41d58b115a6b685d4d1315ba3c797bd3aa0f49213f2703cb82388  .tools/wine.tar.xz" | shasum -a 256 -c -
    tar -xf .tools/wine.tar.xz -C "$cache"
fi
run=$(mktemp -d "$cache/run.XXXXXXXX")
trap 'rm -rf "$run"' EXIT
case "$1" in
    build)
        cp .tools/ml.exe src/asm/*.asm "$run/"
        (cd "$run" && "$wine" ml.exe /c /Cp /coff main.asm)
        .tools/ziglang/zig cc -target x86-windows-gnu -O2 -s src/gui.c \
            "$run/main.obj" lib/Irvine32.lib -luser32 -lgdi32 -lwinmm -o "$run/ASMNIST.exe"
        mv "$run/ASMNIST.exe" "$root/ASMNIST.exe"
        file ASMNIST.exe
        ;;
    run|train|test|analyze|study|verify|compare|reference|ctc-train|ctc-test|ctc-check)
        cp ASMNIST.exe "$run/"
        if [ "$1" = run ] && [ -d local-audio ]; then cp -R local-audio "$run/"; fi
        mkdir "$run/models"
        for item in models/study.* models/custom.* models/checks.txt models/port.txt models/paths.csv models/reference.csv models/ctc.bin models/ctc.csv; do if [ -f "$item" ]; then cp "$item" "$run/models/"; fi; done
        cp -R data "$run/"
        (cd "$run" && "$wine" ASMNIST.exe "$@")
        if [ "$1" = reference ]; then cp "$run"/models/reference.* models/; fi
        if [ "$1" = compare ]; then cp "$run/models/paths.csv" models/; fi
        if [ "$1" = study ]; then cp "$run"/models/study.* models/; fi
        if [ "$1" = ctc-train ]; then cp "$run"/models/ctc.bin "$run"/models/ctc.csv models/; fi
        if [ "$1" = run ] || [ "$1" = train ]; then
            for item in "$run"/models/custom.*; do
                if [ -f "$item" ] && ! cmp -s "$item" "models/${item##*/}"; then cp "$item" models/; fi
            done
        fi
        ;;
    *) exit 2 ;;
esac
