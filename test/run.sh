#!/bin/bash
# Build the real sketch against the fake hardware and run the checks.
#   ./run.sh                 all behavior checks (about 15 minutes; the battery checks are the slow part)
#   ./run.sh "home:"         only the checks whose name contains this
#   ./run.sh soak            a 40-minute random poking session (about 1 minute to run)
#   ./run.sh pictures        save frames of the houses, door and tricks to out/
# Options (environment): SKETCH=path/to/other.ino  SOAK_SEED=7  SOAK_MIN=40  SOAK_DEMO=1
set -e
cd "$(dirname "$0")"
SKETCH=${SKETCH:-$(pwd)/../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino}
mkdir -p out
g++ -std=c++17 -x c++ -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -Ifake -DSKETCH="\"$SKETCH\"" tests.cpp -o out/tests
./out/tests "$@"
