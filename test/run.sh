#!/bin/bash
# Build the real sketch against the fake hardware and run the checks.
#   ./run.sh                 all behavior checks (about 15 minutes; the battery checks are the slow part)
#   ./run.sh "home:"         only the checks whose name contains this
#   ./run.sh soak            a 40-minute random poking session (about 1 minute to run)
#   ./run.sh pictures        save frames of the houses, door and tricks to out/
# Options (environment): SKETCH=path/to/other.ino  SOAK_SEED=7  SOAK_MIN=40  SOAK_DEMO=1
#   GROUP_MOD=2 GROUP_REM=0 (and, beside it, GROUP_REM=1): every second group, to split a full run over two cores
#   SEED_ADD=3: the same checks with other random numbers (to tell a real failure from an unlucky roll)
#   ./upgrade.sh             does an update from the published v0.11.18 keep what a unit has? (about five minutes)
set -e
cd "$(dirname "$0")"
SKETCH=${SKETCH:-$(pwd)/../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino}
mkdir -p out
# Built in the board's C++ dialect (the ESP32 core compiles sketches as gnu++2b), so what the board's compiler
# warns about by default shows up here too. The GitHub build must show no compiler warnings, so a warning inside
# the sketch stops the run before any check; warnings in the checks themselves are only shown.
if ! g++ -std=gnu++2b -x c++ -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -Ifake -DSKETCH="\"$SKETCH\"" tests.cpp -o out/tests 2> out/build.log; then
  cat out/build.log >&2
  exit 1
fi
cat out/build.log >&2
if grep -q "$(basename "$SKETCH"):[0-9]*:[0-9]*: warning" out/build.log; then
  echo "The sketch has compiler warnings (above). The GitHub build must show none: fix them, then run again." >&2
  exit 1
fi
./out/tests "$@"
