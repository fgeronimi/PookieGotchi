#!/bin/sh
# Browser build: compiles the game with Emscripten into build/web/ (index.html + pookie.js/.wasm).
#
#   tools/web/build.sh                       # needs em++ (brew install emscripten)
#   python3 -m http.server -d build/web      # then http://localhost:8000
#
# PlatformIO has no Emscripten toolchain, so this script compiles by hand: the same
# sources as the emulator, with hal/web instead of hal/desktop, and LovyanGFX taken from
# PlatformIO's copy (fetched if missing). SDL2 is only linked because LovyanGFX picks its
# platform from the SDL headers; the page does the drawing, input and sound itself.
set -eu
cd "$(dirname "$0")/../.."

OUT=build/web
LGFX=.pio/libdeps/emulator/LovyanGFX
OPT=${OPT:--O2}

[ -d "$LGFX" ] || pio pkg install -e emulator
python3 tools/sprites.py

mkdir -p "$OUT"
# shellcheck disable=SC2046  # file lists are split on purpose; no path has a space
em++ -std=c++17 $OPT -Wall -Wno-vla-cxx-extension -DLGFX_USE_V1 -I src -I "$LGFX/src" \
  -sUSE_SDL=2 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web \
  -sEXPORTED_FUNCTIONS=_main,_pookie_set_button \
  $(find src/app src/game src/input src/control src/ui src/assets/generated src/hal/web -name '*.cpp') \
  $(find "$LGFX/src/lgfx/v1" -maxdepth 1 -name '*.cpp') \
  -o "$OUT/pookie.js"
cp web/index.html "$OUT/"
ls -l "$OUT"
