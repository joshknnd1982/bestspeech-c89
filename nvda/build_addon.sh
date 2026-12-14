#!/bin/sh
# Build the BeSTspeech NVDA add-on with the MinGW-w64 cross compilers
# (Linux, macOS, or an MSYS2 shell on Windows): the engine DLL for 32-bit and
# 64-bit NVDA, then bestspeech-<version>.nvda-addon.
#
# Debian/Ubuntu: apt install gcc-mingw-w64-i686 gcc-mingw-w64-x86-64
# macOS:         brew install mingw-w64
# MSYS2:         pacman -S mingw-w64-i686-gcc mingw-w64-x86_64-gcc
# Override the compilers with CC32 / CC64 if they have other names.
set -e
cd "$(dirname "$0")"
CC32=${CC32:-i686-w64-mingw32-gcc}
CC64=${CC64:-x86_64-w64-mingw32-gcc}
ADDON=addon
DRV=$ADDON/synthDrivers/bestspeech
SRC="dll/bstnvda.c $(ls ../src/*.c)"
FLAGS=${FLAGS:-"-std=c89 -O2 -Wall -shared -static -static-libgcc -s"}

for cc in "$CC32" "$CC64"; do
    command -v "${cc%% *}" >/dev/null 2>&1 || { echo "$cc not found (set CC32/CC64)"; exit 1; }
done
mkdir -p "$DRV/lib/x86" "$DRV/lib/x64"
echo "Building 32-bit engine..."
$CC32 $FLAGS -o "$DRV/lib/x86/bestspeech.dll" $SRC
echo "Building 64-bit engine..."
$CC64 $FLAGS -o "$DRV/lib/x64/bestspeech.dll" $SRC

VERSION=$(sed -n 's/^version *= *//p' "$ADDON/manifest.ini" | tr -d '\r ')
OUT=bestspeech-$VERSION.nvda-addon
echo "Packaging $OUT..."
python3 - "$ADDON" "$OUT" <<'PY'
import os, sys, zipfile
root, out = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for top in ("manifest.ini", "synthDrivers", "doc"):
        p = os.path.join(root, top)
        files = [p] if os.path.isfile(p) else [os.path.join(d, f) for d, _s, fs in os.walk(p) for f in fs]
        for f in sorted(files):
            if "__pycache__" in f:
                continue
            z.write(f, os.path.relpath(f, root).replace(os.sep, "/"))
PY
echo "Built $OUT"
