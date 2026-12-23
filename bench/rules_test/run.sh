#!/usr/bin/env bash
# Tests the bench sketch's pairing rules off the board: the two marked blocks of plain C++ are taken out of
# bench/ble_bench/ble_bench.ino as they stand and compiled with the cases in cases.cpp. Run from anywhere.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
ino="$here/../ble_bench/ble_bench.ino"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
part() {   # the lines between "... $1: begin ----" and "... $1: end ----", which must each appear exactly once
  local b e
  b=$(grep -c -F -- "// ---- PAIRING RULES, $1: begin ----" "$ino") ; e=$(grep -c -F -- "// ---- PAIRING RULES, $1: end ----" "$ino")
  if [[ "$b" != 1 || "$e" != 1 ]]; then echo "The sketch no longer has exactly one '$1' block." >&2; exit 1; fi
  awk -v b="// ---- PAIRING RULES, $1: begin ----" -v e="// ---- PAIRING RULES, $1: end ----" 'index($0,b){on=1;next} index($0,e){on=0} on' "$ino"
}
{ echo '#include <cstdint>'; echo '#include <cstdio>'; echo '#include <cstdlib>'
  part "part 1 of 2 (types)"; part "part 2 of 2 (functions)"; cat "$here/cases.cpp"; } > "$out/rules_test.cpp"
lines=$(part "part 2 of 2 (functions)" | wc -l)
if (( lines < 30 )); then echo "The rules block is suspiciously short ($lines lines)." >&2; exit 1; fi
g++ -std=c++17 -Wall -Wextra -Werror -O1 -o "$out/rules_test" "$out/rules_test.cpp"
"$out/rules_test"
