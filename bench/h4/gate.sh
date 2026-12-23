#!/usr/bin/env bash
# Run in the firmware repository. Verify the intended artifact, then the stock control.
set -euo pipefail
: "${NM:?Set NM to the selected Xtensa nm executable}"
: "${PATCHED_BUILD:?Missing candidate build}"
: "${STOCK_BUILD:?Missing stock build}"
: "${CANDIDATE:?Missing staged sketch root}"
: "${PATCHED_SM_SHA256:?Missing expected pairing module digest}"
(
  cd bench/h4
  shasum -a 256 -c MANIFEST.sha256
)
printf '%s  %s\n' "$PATCHED_SM_SHA256" "$CANDIDATE/ble_bench/ble_sm.c" | shasum -a 256 -c -
test -x "$NM"
for build in "$PATCHED_BUILD" "$STOCK_BUILD"; do
  for ext in bin elf map; do test -s "$build/ble_bench.ino.$ext"; done
done
# Capture the exit code before logging. Do not pipe a verifier into tee.
proof=$(python3 -B bench/h4/verify_link.py "$PATCHED_BUILD" "$NM")
[[ $proof =~ ^H4\ link\ verified\.\ Application\ SHA-256\ [0-9a-f]{64}$ ]]
printf '%s\n' "$proof"
if [[ -n "${GITHUB_STEP_SUMMARY:-}" ]]; then printf '%s\n' "$proof" >> "$GITHUB_STEP_SUMMARY"; fi
grep -Fq 'libbt.a(ble_sm.c.obj)' "$STOCK_BUILD/ble_bench.ino.map"
grep -Fq 'libbt.a(ble_sm_sc.c.obj)' "$STOCK_BUILD/ble_bench.ino.map"
if failure=$(python3 -B bench/h4/verify_link.py "$STOCK_BUILD" "$NM" 2>&1); then
  echo 'Unexpected pass for stock' >&2
  exit 1
else
  result=$?
fi
if [[ "$result" != 1 || "$failure" != 'Unexpected NimBLE archive members' ]]; then
  printf 'Unexpected control failure (%s) %s\n' "$result" "$failure" >&2
  exit 1
fi
echo 'Stock control rejected for the expected archive member.'
