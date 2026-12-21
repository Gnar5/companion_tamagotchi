#!/bin/bash
# Does an update from the published v0.11.18 to this version keep everything a unit has?
#   ./upgrade.sh
# 1. Takes the sketch and the checks as they stood when v0.11.18 was published (from the repository's history),
#    builds that rig, and lives three days with it (upgrade_seed.inc): setup, play, messages, a diary.
# 2. Gives the place it kept the four decimals a real unit has (the rig's pretend geocoder answers in round numbers).
# 3. Builds this version's rig and starts it on that stored state: the "upgrade:" checks in tests.cpp.
# What this cannot show: the WiFi name and password live in the chip's own WiFi storage, which an update does not
# write to (an update writes the spare program slot and nothing else), and the rig has no such storage to compare.
set -e
cd "$(dirname "$0")"
OLD=${OLD:-dff8d50}                       # any commit whose sketch is the published v0.11.18
rm -rf out/old out/state_1118 && mkdir -p out/old
git -C .. archive "$OLD" firmware/companion_world_v0.5_ws146 test | tar -x -C out/old
OLDT=out/old/test
python3 - "$OLDT/tests.cpp" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
a = 'static std::vector<Test> tests = {'
assert s.count(a) == 1
s = s.replace(a, '#include "../../../upgrade_seed.inc"\n' + a + '\n  { "seed: three days under v0.11.18", { t_seed_1, t_seed_2, t_seed_3 } },')
b = 'cmd = std::string("rm -rf ") + dir; if (system(cmd.c_str()) != 0) return 2;'
assert s.count(b) == 1
s = s.replace(b, 'if (getenv("KEEP_STATE")) { cmd = std::string("cp -r ") + dir + " " + getenv("KEEP_STATE"); if (system(cmd.c_str()) != 0) return 2; }\n    ' + b)
open(p, 'w').write(s)
PY
OLDSK="$(pwd)/out/old/firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino"
grep -q '#define FW_VERSION      "0.11.18"' "$OLDSK" || { echo "the sketch at $OLD is not v0.11.18" >&2; exit 1; }
g++ -std=gnu++2b -x c++ -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -I$OLDT/fake -DSKETCH="\"$OLDSK\"" $OLDT/tests.cpp -o out/old_tests
KEEP_STATE="$(pwd)/out/state_1118" ./out/old_tests "seed:"
python3 - out/state_1118/prefs.txt <<'PY'
import sys
p = sys.argv[1]; rows = [l.rstrip('\n').split('\t', 1) for l in open(p)]
d = dict(rows); assert d.get('haveLoc') == '1' and 'lat' in d, d.keys()
d['lat'] = '33.4483986'; d['lon'] = '-112.073997'        # 33.4484, -112.0740 as a float keeps them
open(p, 'w').write(''.join(k + '\t' + v + '\n' for k, v in sorted(d.items())))
PY
SKETCH=${SKETCH:-$(pwd)/../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino}
g++ -std=gnu++2b -x c++ -O1 -g -w -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -Ifake -DSKETCH="\"$SKETCH\"" tests.cpp -o out/tests_up
UPGRADE_FROM="$(pwd)/out/state_1118" ./out/tests_up "upgrade:"
