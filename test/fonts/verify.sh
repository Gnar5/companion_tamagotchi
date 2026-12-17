#!/bin/bash
# Proves that the rig's text matches the real library, and can rebuild ../fake/real_fonts.h from it.
#   ./verify.sh            compare the rig with the library on every string in the sketch
#   ./verify.sh regen      first dump the letters from the library again and rewrite ../fake/real_fonts.h
# Needs git, g++ and python3. Fetches LovyanGFX (the version named below) into out/.
set -e
cd "$(dirname "$0")"
LGFX_TAG=${LGFX_TAG:-1.3.1}      # keep it the same as the version the Firmware workflow lists ("LovyanGFX 1.3.1")
SKETCH=${SKETCH:-$(pwd)/../../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino}
mkdir -p out
if [ ! -d out/LovyanGFX ]; then git clone -q --depth 1 --branch "$LGFX_TAG" https://github.com/lovyan03/LovyanGFX out/LovyanGFX; fi
L=out/LovyanGFX/src
if [ ! -x out/library ]; then
  echo "Building the real library for the desktop (a few minutes, once)..."
  mkdir -p out/obj
  for f in $L/lgfx/v1/LGFXBase.cpp $L/lgfx/v1/lgfx_fonts.cpp $L/lgfx/v1/lgfx_v1.cpp $L/lgfx/v1/lgfx_v1_platforms.cpp $L/lgfx/v1/lgfx_v1_panel.cpp $L/lgfx/v1/lgfx_v1_touch.cpp; do
    g++ -std=c++17 -O1 -w -DLGFX_LINUX_FB -I$L -c "$f" -o "out/obj/$(basename "$f").o"
  done
  for f in $L/lgfx/utility/*.c $L/lgfx/Fonts/efont/*.c $L/lgfx/Fonts/IPA/*.c; do gcc -O1 -w -c "$f" -o "out/obj/$(basename "$f").o"; done
  g++ -std=c++17 -O1 -w -DLGFX_LINUX_FB -I$L library.cpp out/obj/*.o -o out/library
fi
if [ "$1" = "regen" ]; then
  ./out/library glyphs > out/glyphs.txt
  python3 make_header.py out/glyphs.txt "LovyanGFX $LGFX_TAG" > ../fake/real_fonts.h
  echo "Rewrote ../fake/real_fonts.h"
fi
g++ -std=c++17 -O1 -w -I../fake rig.cpp -o out/rig
python3 corpus.py "$SKETCH" > out/corpus.txt
./out/library corpus out/corpus.txt > out/library.out
./out/rig out/corpus.txt > out/rig.out
python3 - <<'PY'
lines = open("out/corpus.txt", encoding="utf-8", errors="replace").read().split("\n")
lib = open("out/library.out").read().split("\n"); rig = open("out/rig.out").read().split("\n")
plain = odd = bad = oddbad = 0
for c, a, b in zip(lines, lib, rig):
    if not c: continue
    text = c.split(" ", 4)[4] if c.count(" ") >= 4 else ""
    ascii_ = all(32 <= ord(ch) < 127 for ch in text)
    if ascii_: plain += 1
    else: odd += 1
    if a != b:
        if ascii_:
            bad += 1
            if bad <= 10: print("  DIFFERS: %r\n    library: %s\n    rig:     %s" % (c, a, b))
        else: oddbad += 1
print("%d lines of plain text, %d differ from the library (width, height or any dot)" % (plain, bad))
print("%d lines with letters the fonts lack; %d of those differ (expected: the rig draws one stand-in for all of them)" % (odd, oddbad))
raise SystemExit(1 if bad else 0)
PY
