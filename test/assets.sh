#!/bin/bash
# Draws the toy's art with the real sketch and saves it for the iOS app under integration/assets/.
#   ./assets.sh        (about a minute to build, a few seconds to run; needs python3 with Pillow and numpy)
# Not part of the checks: run it when the art in the sketch has changed, and commit what changes.
set -e
cd "$(dirname "$0")"
SKETCH=${SKETCH:-$(pwd)/../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino}
mkdir -p out
g++ -std=gnu++2b -x c++ -O1 -g -Wno-unused-function -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -Ifake -DSKETCH="\"$SKETCH\"" assets.cpp -o out/assets 2> out/assets_build.log || { cat out/assets_build.log >&2; exit 1; }
rm -rf out/assets_raw
./out/assets out/assets_raw | grep -v "^Weather ->\|^Scene ->\|^Creature ->" || true
python3 ../integration/tools/make_assets.py out/assets_raw
