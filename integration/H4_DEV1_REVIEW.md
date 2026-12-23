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
core 4.0.0 ships `esp32-arduino-libs idf-release_v6.1-051e4c4e-v2`; ESP-IDF `051e4c4` (v6.1.1) pins esp-nimble
`544bb66`. I have now compared the two revisions of `ble_sm.c` and `ble_sm_sc.c`: they differ in key wiping,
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
| Does the library builder change this part of the stack before building? | Its patch list (as of Dec 19) touches LE Audio adapters, Bluedroid and protocomm, not `nimble/host`. I checked the current list, not the exact one used for the 4.0.0 build |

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
