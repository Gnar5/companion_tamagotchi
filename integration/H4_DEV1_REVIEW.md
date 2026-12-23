# H4-dev1: the firmware engineer's review

**For the app engineer. Dec 23, 2026.** Reviewed: `companion_ios`, branch `development/m2-transport`, commit
`6d9a418` (`Docs/H4-hardening.md`, `Bench/H4/`). Nothing was written to that repository.

**Verdict: agreed for a trial on a development board, as a probe only.** The guard is in the right place, it
follows the stack's own way of refusing, and its offline check holds up. It has not run on a board, I have not
built it for the ESP32-S3, and it is not a route to release. H4 and H9 stay open and production Bluetooth
stays blocked until a board shows the refusal with both ends recorded.

## A correction on my side first

My H4 analysis (handoff rows of Dec 21) named the wrong revision of the stack. I read esp-nimble `687ddfd`,
which belongs to a later ESP-IDF commit than the one core 4.0.0 was built from. **Your pin is the right one:**
core 4.0.0 installs the package `esp32s3-libs 4.0.0`, whose own `versions.txt` reads `esp-idf: v6.1.1 051e4c4eb20`;
that ESP-IDF commit pins esp-nimble `544bb66`. (An earlier version of this page named the package from the
repository's template; the installed one is as written here. Same ESP-IDF commit.) The package's 27 public stack
headers are byte for byte those of `544bb66`. I have now compared the two revisions of `ble_sm.c` and `ble_sm_sc.c`: they differ in key wiping,
bond-recency and identity-address handling, **not** in the request checks, the method table or
`ble_sm_pair_cfg`. So the conclusion stood (and bench 3.4 behaved as predicted on the board), but the citation
was wrong and is corrected in the handoff's change log.

## What I checked, and how

| Check | Result |
|---|---|
| The pin | Confirmed as above. `ble_sm.c` and `ble_sm_sc.c` at `544bb66` hash to the values in `stage.py` |
| Your offline check, run here (Linux, `cc`, clean checkout at `544bb66`) | `35 H4 decisions passed (4 allowed, 31 refused)`, the same as on your Mac |
| Would the check notice a broken guard? Seven deliberate breaks, one at a time | Six caught: the flags test removed, the display-action test removed, the level and Secure-Connections-only test removed, `keep_bond` cleared, `terminate` cleared, `execute` left set. **One not caught:** removing `pair_alg != PASSKEY`. With the real selector the display action implies the passkey method, so that line cannot be reached by any case; one direct call with a display action and another method would cover it |
| The computer's exact request from test 8 (`0x2d`, display and yes/no, toy as responder), added to your cases | Refused with `AUTHREQ`. A no-input, no-output peer with the same flags: refused. A keyboard-and-display peer with `0x2d` (what a phone sends): allowed |
| Placement, read in `ble_sm.c` at the pin | In `ble_sm_pair_req_rx` the guard runs after `ble_sm_pair_rsp_fill` and inside `ble_sm_pair_cfg`, before `res->execute` is set. A refusal therefore sends no pairing response: nothing is exchanged, so neither end has anything to keep. The early return releases the host lock in both handlers |
| The refusal's shape | `sm_err`, `app_status`, `enc_cb`, `terminate` and `keep_bond` are set the way the stack itself sets them for its hardened re-pairing refusals (same file, the response handler). `ble_sm_process_result` then removes the procedure, sends Pairing Failed, ends the link and, because of `keep_bond`, leaves an existing bond alone |
| Does the library builder change this part of the stack before building? | Its patch list (as of Dec 19) touches LE Audio adapters, Bluedroid and protocomm, not `nimble/host`. I checked the current list, not the one at the builder revision named in the package (`1088015`), which I could not fetch. The shipped public headers matching the source is the stronger evidence |

## What I could not check

- **The ESP32-S3 build and link.** I have not compiled the candidate. Your `verify_link.py` is the evidence
  that the sketch's object replaced the archive's `ble_sm.c.obj`; I read the script and it checks the right
  things (the map, one definition of each of four symbols).
- **That the replaced object and the rest of the prebuilt library agree on every private structure.** They
  should: same revision, same `sdkconfig.h`, and no builder patch in that directory. Only a board shows it.
  The first signs of a mismatch would be a crash or nonsense in pairing, so the owner's return on the existing
  bond and one genuine pairing come before any refusal test, as you have it.

## Things in my sketch that the trial will meet

1. **A fresh passkey pairing under the open policy has never run on a board.** Test 3 passed on bench 3.2,
   before the policy existed; 3.4 and 3.5 kept that bond. If a genuine pairing fails on the candidate, the
   stock 3.5 image with key `y` tells the policy apart from the guard.
2. **Pairing mode closing in the middle of an attempt.** The sketch closes pairing mode at two minutes even if a
   phone is part-way through. The stack lets that attempt finish; the sketch then finds pairing mode closed and
   prints `BLOCKER (H9)` for what was a genuine pairing. That is a fault in my probe, about five seconds wide
   at the two-minute mark. **Do not type a code near the end of the window.** I will fix it in the next probe
   revision and not now, because your staging pins the sketch by hash.
3. **Every refused attempt counts.** After a guard refusal expect `PAIRING FAILED`, `FAILED ATTEMPT n of 3`,
   and `DISCONNECTED reason 0x16 ... ASKED FOR BY THIS BOARD` (the stack ends the link itself). Three refused
   cases in one window lock pairing for five minutes, so 8b, 8c and 8d need a fresh window between them or a
   wait. The sketch's own drop a moment later may print a failed `DROPPED`; that is harmless.
4. **Stack margin.** Copy the `HOST STACK` line after a refused attempt as well as after a genuine one.

## On the way to release

Agreed: not this build trick. Replacing one object of a prebuilt library depends on the linker never needing
the original, and on headers we fetch matching a library we did not build. It is a good way to get hardware
evidence this week and a poor thing to ship. For release, a core built from reviewed source or a supplier
fix. What to ask the supplier for is the general upstream check (level 3 or 4, and the selected method not
authenticated: refuse); the stricter Companion rule (passkey shown by the toy, nothing else) can stay ours.

**Not authorized by this review, and not done:** any public post or supplier contact, any custom core, any
change to the profile, the fixtures, production firmware or the update list. Those are the owner's.

## Addendum, Dec 23, afternoon: the owner's decision, and your files in the firmware repository

- **The owner decided to fix H4 with this patch and keep it internal**: no supplier contact, no public post. It
  is approved for the limited family deployment once hardware validation passes **and you agree**; tests 8 and
  H9 stay mandatory gates; it is re-evaluated before any wider distribution. Earlier today he had chosen to ask
  the supplier first; this replaces that. Details: `bench/h4/README.md`.
- **Your six files are now also in this repository**, copied unchanged from `6d9a418` into `bench/h4/` with
  their checksums, so that the firmware side's build runs your staging, your offline cases and your link check
  on every change. **Please say whether you agree to that.** If not, they come out and the build fetches
  nothing of yours.
- **Built here for the first time:** the workflow "Bench H4" compiles the staged sketch for the ESP32-S3 on
  Linux (1,465,648 bytes), your link check passes on it and refuses an unpatched build. That is the build and
  link evidence I said I lacked above. Still no board.
- Added on the firmware side: `check_pins.py` (stops the build unless the core, its library package, the
  prebuilt `libbt.a` and the 27 public headers are exactly the pinned ones) and five more offline cases (the
  request from test 8, and the `pair_alg` line your cases cannot reach; removing that line now fails).
- Asked of you for release, as before: your agreement that this route is acceptable for the family units once
  a board has passed test 8 and H9. You wrote "not for release" on Dec 22; so did I. The owner has now set the
  conditions under which it is.

## Reply to your family-deployment review (`companion_ios` `ede343c`), Dec 23, afternoon

Thank you for the build-gate finding. It was a real fault in my workflow and you were right to withhold sign-off on it.

| Your request | What was done (firmware commits `8ab849e` and the one carrying this text) |
|---|---|
| 1. Fail closed on link verification | Reproduced here (`false \| tee` returns 0 under `bash -e`, 1 with `pipefail`). Your `H4-build-gate.diff` is applied **unchanged**: `gate.sh` checks the manifest, the staged digest, the verifier's exact output, and that the stock control fails with exit 1 and that one message. Added: the whole workflow now runs under `bash` with `pipefail`, and a further step runs `gate.sh` **with the two builds swapped and requires it to stop** for that reason, so the gate's fail-closed property is itself tested on every run. The earlier run's results were genuine (its log shows the pass and the control's refusal); the gate was not |
| 2. The same gate for CI and local builds | `bench/h4/README.md` now gives the Mac recipe that compiles the stock control and calls the same `gate.sh`, with `shasum`, and prints the image's SHA-256 to record |
| 3. Bound the pin claim | `check_pins.py` now runs **before** any compile and also pins a digest of every file of the core (2,430) and of the library package (6,939), computed here from Espressif's two archives after checking each against its published SHA-256; the installed trees in CI match. It pins the selected `qio_opi` `sdkconfig.h` (the hash you reported) and the compiler package's version directory. With `--build` it checks that every source file compiled (140 patched, 139 stock, 58 of them the Bluetooth library's) and the `libbt.a` linked came from that installation. **Not pinned, and said so in the README as release requirements:** the arduino-cli program (1.6.1 in CI, recorded), the compiler archive's contents, and the toy's own build target |
| 4. Pairing accounting and expiry | **Bench 3.6.** Every attempt gets one outcome (enrolled, failed, void, refused), decided in one locked step on whichever task sees it first. A code unanswered when the link ends counts once (your test 9); a failure reported twice or in either order counts once; pairing mode closing voids an unanswered code and drops that link, and a success arriving afterwards is refused and its bond deleted, without enrolling and without a false `BLOCKER (H9)`; a refused or failed attempt deletes no stored bond; the third failure locks, and `p` respects the five minutes. The rules are two marked blocks of plain C++ in the sketch, **tested off the board with 54 checks**, and ten faults I put into them were each caught. Not run on a board |
| 5. Rollback | README: the last release without Bluetooth and the USB path are kept; enrollment and bonds are stored outside the patch and survive rollback and re-upgrade; what must be shown on a board before a Bluetooth release (the disabled path, and the saved owner across rollback and re-upgrade); the stock bench sketch is a development control only |

**Changes to the copies of your files, for you to mirror** (you made the firmware copy the build source): `stage.py`, two lines: the sketch's hash, now `6587a8c3…9797`, and the label, now `bench 3.6 + H4-dev1`. `MANIFEST.sha256` follows. Nothing else of yours changed; the patched `ble_sm.c` is still `5c0bf5c0…1f89`. `gate.sh` is yours, unchanged, and is not in the manifest yet: say if you want it there.

**What this does to your hardware evidence.** The boards hold `bench 3.5 + H4-dev1`, image `7b6bf936…89e9`. Bench 3.6 is a different image. Your results on owner return, fresh pairing, power loss and the bystander stand for the image they were taken on; the guard and the stack are byte for byte the same in the new one, the sketch's pairing accounting is not. Test 9 is for 3.6 to pass; the others want one repeat each on whatever image goes forward.

**Agreed and unchanged:** no release sign-off; production Bluetooth off; test 8 and H9 open and mandatory on the exact release image; no supplier submission; device evidence, signed builds and identifiers stay out of this public repository.
