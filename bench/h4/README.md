# The H4 patch: refuse a pairing without the code before any bond exists

**Status, Dec 23, 2026: built and checked automatically; NOT yet run on a board; NOT in the toy's firmware.**
The toy's firmware has no Bluetooth at all today. This directory holds a patch for the Bluetooth **bench
sketch** only, so that hardware can show whether it works.

**The owner's decision (Dec 23):** keep this internal and use the smallest maintainable patch. It is approved
for our limited family deployment **once hardware validation passes and the app engineer agrees**, with the
core pinned, the replacement verified automatically, the build failing if the expected source or core changes,
and tests 8 and H9 kept as mandatory security gates. It is to be re-evaluated before any wider or commercial
distribution. No public post. (This repository is itself public: see the last section.)

## The problem, in one paragraph

With pairing mode open, a device that claims it cannot type a code can still complete a pairing with the toy
("Just Works"). The Bluetooth stack inside ESP32 core 4.0.0 checks a flag in the request, not the pairing
method that results, and tells the sketch nothing until the pairing is finished (test 8 on bench 3.3; hardware
question H4). The sketch can delete its half afterwards, but the other device keeps a bond. The agreed
profile calls that a blocker until the toy can refuse it outright.

## The patch

One function of the stack's pairing file (`ble_sm.c`) gains a check, run the moment the stack has chosen the
pairing method and before it answers the request. A new pairing goes on only if **all** of these hold:

- the stack is in the bench's open policy (level 4, Secure Connections only) and the toy is display-only;
- the method chosen is passkey entry with **the toy showing the digits**;
- Secure Connections, bonding and a full 16-byte key were negotiated.

Anything else is refused there: Pairing Failed is sent, the link is ended, an existing bond is left alone, and
no pairing response or key is ever exchanged. It is an allow-list: a method nobody thought of is refused too.

The whole change is 15 lines in `ble_sm.c` plus the 31-line `companion_h4.h`:

- `ble_sm_pair_cfg()` returns whether to go on, and ends by calling `companion_h4_accept()`;
- its two callers (the request handler, which is the toy's side, and the response handler) stop on a refusal.

**No copy of the stack's source is kept here.** `stage.py` takes the source at the pinned revision, checks its
hash, makes those edits, and writes a sketch folder labelled `bench 3.6 + H4-dev1`. The build compiles that
copy of `ble_sm.c` with the sketch; because it defines everything the library's own `ble_sm.c` does, the linker
uses ours and leaves the library's out. The stack is Apache-2.0 licensed; the edits above are the statement of
what was changed.

## What is pinned

| Pin | Value | Where it is checked |
|---|---|---|
| ESP32 core | `4.0.0` | `check_pins.py`, and the three workflow files |
| Its ESP32-S3 libraries | package `esp32s3-libs` `4.0.0`, built from `esp-idf: v6.1.1 051e4c4eb20` (the package's own `versions.txt`) | `check_pins.py` |
| The prebuilt Bluetooth library | `libbt.a` SHA-256 `0a48a90f…744ab` | `check_pins.py` |
| The stack's source | esp-nimble `544bb66` (what that ESP-IDF commit pins), a clean checkout | `check_pins.py`, `stage.py` |
| The stack's 27 public headers in the core | byte for byte the same as that source revision | `check_pins.py` |
| `ble_sm.c`, `ble_sm_sc.c`, `ble_sm_priv.h`, `ble_sm.h` before patching | SHA-256 of each | `stage.py`, `check.py` |
| `ble_sm.c` after patching | SHA-256 `5c0bf5c0…1f89` | the workflow |
| The bench sketch it is built with | SHA-256 of `ble_bench.ino` | `stage.py` |
| The six files copied from the app engineer | `MANIFEST.sha256` | the workflow |

## What the build proves on every change (workflow "Bench H4")

1. The copied files are unchanged. **Before anything is compiled:** the core, its library package and the
   stack source are exactly the pinned ones, down to a digest of every file of the core (2,430 files) and of
   the library package (6,939 files), the board configuration header the build selects, and the compiler
   package's version.
2. The guard's decisions without a radio: 35 cases from the app engineer and 5 from the firmware side, which
   include the exact request that got through in test 8. The real selector and result code from the pinned
   source are compiled into the test.
3. The patched sketch and an unpatched control both compile for the ESP32-S3, and every source file either
   compile was given, and the Bluetooth library either link used, came from the pinned installation or the
   build itself (nothing from a sketchbook or a cache stood in).
4. `gate.sh`: in the patched program the library's `ble_sm.c` is absent, the guard is present in the sketch's
   object, and each of four functions is defined exactly once; the unpatched control is refused, **for that
   reason and no other**.
5. The gate is then run with the two builds swapped and must stop.

Any failure stops the build. Every step runs with `pipefail`. Nothing is published and no built file is kept.

**A fault this build had, for the record.** Its first version piped the link check into `tee` under GitHub's
default shell, which reports the last command of a pipe: a failed link check would have shown as a pass. The
results of that run were genuine (the log shows the check passing and the control refused for the right
reason), but the gate was not. The app engineer found it, reproduced it and supplied `gate.sh`
(`companion_ios` `ede343c`, `Docs/H4-build-gate.diff`); it is applied here unchanged, with the swap test added.

**What the pins do not establish.** That the installation is the pinned one, yes; that every byte the compiler
read was reviewed, no. The arduino-cli program and the contents of the compiler package are not pinned (only
the compiler's version directory). The private headers of the stack come from the source checkout, and their
match with the prebuilt library rests on the revision named in the package and its public headers matching,
not on a comparison of the library's object code. **For a release:** pin arduino-cli and the compiler archive
by digest too, run every check here on the toy's own build target, and record and deploy the tested image by
its SHA-256 (two builds of the same sources differ in about 72 bytes of dates and digests).

**What no build can prove:** that it works on a board. See the gates.

## The gates that stay mandatory

- **Test 8** (H4), all four cases, with both ends recorded before and after, 8d last: refusal at the request,
  no new bond on either side, the owner's bond intact, one failed attempt counted, advertising back, the owner
  returning without a code.
- **H9**, re-checked separately.
- Before either: the owner returning on the existing bond, and one genuine passkey pairing on a board with no
  owner (a fresh pairing under the open policy has never yet run on hardware).
- The Bluetooth task's stack margin (`HOST STACK` lines) after a genuine and after a refused attempt.

A release that carries Bluetooth to a family unit repeats test 8 and H9 on that exact build.

## Building it for a board

On the Mac that flashes the boards, from this repository's root, with a clean esp-nimble checkout at the
pinned revision in `$NIMBLE`:

```bash
set -euo pipefail
OUT=$(mktemp -d)
A15="$HOME/Library/Arduino15"
CLI="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"
FQBN='esp32:esp32:esp32s3:PSRAM=opi,FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,CDCOnBoot=cdc,USBMode=hwcdc'
export PATCHED_SM_SHA256=5c0bf5c07545b6499277f6585070eafd4c8828d7d84e72baf8f02c632e671f89
python3 -B bench/h4/check_pins.py "$A15" "$NIMBLE"
python3 -B bench/h4/check.py "$NIMBLE"
python3 -B bench/h4/more_cases.py "$NIMBLE"
python3 -B bench/h4/stage.py "$NIMBLE" bench/ble_bench/ble_bench.ino "$OUT/candidate"
INC="-I$NIMBLE/nimble/host/src"
"$CLI" compile --build-path "$OUT/build" --fqbn "$FQBN" \
  --build-property "compiler.c.extra_flags=$INC" --build-property "compiler.cpp.extra_flags=$INC" "$OUT/candidate/ble_bench"
"$CLI" compile --build-path "$OUT/stock" --fqbn "$FQBN" bench/ble_bench
python3 -B bench/h4/check_pins.py "$A15" "$NIMBLE" --build "$OUT/build"
python3 -B bench/h4/check_pins.py "$A15" "$NIMBLE" --build "$OUT/stock"
NM="$A15/packages/esp32/tools/esp-x32/2512/bin/xtensa-esp-elf-nm" PATCHED_BUILD="$OUT/build" STOCK_BUILD="$OUT/stock" \
  CANDIDATE="$OUT/candidate" bash bench/h4/gate.sh
shasum -a 256 "$OUT/build/ble_bench.ino.bin"
```

Each line stops the script if it fails. Flash `$OUT/build/ble_bench.ino.bin` and write down the SHA-256 the
last line prints: a board is "the tested build" by that digest, not by its banner or its size.

The Arduino IDE's Upload button cannot build this (it cannot be given the extra include path). The board must
print **`bench 3.6 + H4-dev1`**; a board that prints `bench 3.6` has the unpatched sketch.

## Maintenance

- **Bench 3.6 (Dec 23)** changed the sketch (pairing attempts get one outcome; test 9). `stage.py` therefore changed in
  two lines, its only changes since it was copied: the sketch's hash and the label it writes
  (`bench 3.6 + H4-dev1`). The patch to the stack is byte for byte the same. **The boards that ran
  `bench 3.5 + H4-dev1` hold a different image from this one**: evidence gathered on that image stays evidence
  for that image.

- **When the bench sketch changes:** `stage.py` pins the sketch's hash and stops. Update that one value and
  `MANIFEST.sha256` in the same commit, and tell the app engineer, whose copy pins the same value.
- **When the core changes** (any change: a new arduino-esp32 version, or the same version republished):
  `check_pins.py` stops the build. **Do not edit a pin to make it pass.** Instead:
  1. Read the new package's `versions.txt` for its ESP-IDF commit; find the esp-nimble revision that commit pins.
  2. Compare `ble_sm.c`, `ble_sm_sc.c` and `ble_sm_priv.h` between the old and new revisions. If the stack now
     refuses on its own (the upstream Apache NimBLE check, `ble_sm_verify_sec_lvl`, is the thing to look for),
     the patch may no longer be needed: prove it with test 8 on an **unpatched** build, then remove this patch.
  3. Otherwise make the same edits against the new source, run the offline cases, build, and check the link.
  4. Run test 8 and H9 on a board with the new build.
  5. Only then change the pins, all in one commit, with the board evidence named in it.
- **The toy's firmware and this patch must use the same core.** The firmware workflow pins `4.0.0` too. A core
  change for the firmware is a core change for the patch.
- Nobody outside is asked to carry this fix. If that changes, `integration/ESPRESSIF_ISSUE_DRAFT.md` is a
  shelved draft.

## Rollback

- **A development board:** flash the unpatched `bench/ble_bench` (it prints `bench 3.6`), or the toy's own
  firmware from this repository. The unpatched bench sketch is a development control only, never a fallback
  for a toy.
- **What outlives the patch.** The patch is program code. **The owner's enrollment and the bonds are stored
  outside it** (the settings store) and stay through a rollback, a re-upgrade and a power loss, unless erased
  on purpose. So a rollback changes what the stack refuses, not who the owner is.
- **The toy, today:** nothing to roll back. No released firmware contains Bluetooth or this patch. The last
  release without Bluetooth (v0.11.19 today) and the USB recovery path are what a rollback returns to; both
  are kept.
- **The toy, once a release carries Bluetooth (requirements on that release, not yet built):**
  1. Bluetooth must be off unless switched on for that unit, and the toy must work fully without it, so that
     switching it off is always a safe first step.
  2. The update before it stays published (a published version never changes), and a new version built
     without Bluetooth can be sent to any unit through the normal update list.
  3. A unit that cannot update is restored over USB.
  4. If test 8 or H9 ever fails on a released build, Bluetooth is switched off on every unit first and
     investigated second.
  5. **To be shown on a board before that release:** with Bluetooth switched off the unit neither advertises
     nor accepts a link; after a rollback and a re-upgrade the saved owner is still the only owner, returns
     without a code, and no one else has gained a bond.

## Where the files came from

- `companion_h4.h`, `stage.py`, `check.py`, `model.h`, `cases.c`, `verify_link.py`: written by the app
  engineer, copied **unchanged** from `companion_ios` commit `6d9a418` (`Bench/H4/`), with that engineer's
  agreement (Dec 23, `companion_ios` `ede343c`): **this copy is the build source**; changes are reviewed and the
  two repositories' hashes updated together. Reviewed in `integration/H4_DEV1_REVIEW.md`.
- `gate.sh`: written by the app engineer (`companion_ios` `ede343c`, `Docs/H4-build-gate.diff`), applied unchanged.
- `check_pins.py`, `more_cases.py`, `more_cases.c`, this file and the workflow: the firmware side.

## Internal, but in a public repository

The owner asked to keep this internal: nobody outside is contacted and nothing is posted. This repository is
public, though, and has described H4 since Dec 21, so anyone who looks can read it. No unit in anyone's hands
has Bluetooth, so nothing here describes a weakness in a deployed toy. Whether the repository stays public is
an open decision of the owner's (visibility is not to be changed until both engineers are confirmed to keep
access).
