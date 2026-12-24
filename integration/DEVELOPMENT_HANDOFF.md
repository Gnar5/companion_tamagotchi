# Development handoff

Two tracks from Dec 21, 2026: the physical Companion, and a native iOS app. This document says who does
what, in what order, how the shared contract changes, and what is still undecided.

## 1. Responsibilities

| Area | Firmware engineer | App engineer | Owner |
|---|---|---|---|
| `companion_tamagotchi` repository | **owns** | reads; proposes changes by issue or pull request to `/integration` only | merges disputes |
| `companion_ios` repository | reads | **owns** | |
| ESP32-S3 firmware, gameplay, progression, rendering, battery | **owns** | | tests on hardware |
| Bluetooth on the toy: stack, pairing, advertising, framing, message handling | **owns** | | |
| The protocol documents and fixtures in `/integration` | **owns the files**; changes need the app engineer's review | reviews; proposes | arbitrates |
| Cloudflare relay and database | **owns the code** | consumes | **deploys** (the only person who can) |
| Firmware updates over the air | **owns** | shows state, asks for a check | publishes to gift units by his word |
| iOS architecture, SwiftUI, design system on the phone | advises on the toy's look | **owns** | |
| Core Bluetooth on iOS: scanning, state restoration, reconnect | | **owns** | |
| Onboarding and device management screens | | **owns** | |
| Phone as gateway: carrying sealed envelopes to the relay | defines what is carried | **owns the carrying** | |
| App testing, TestFlight, App Store | | **owns** | holds the Apple developer account |
| Privacy rules, what children's data may be used for, parental controls | implements on the toy and relay | implements in the app | **decides** |
| Physical testing: boards, phones, cables, meters | writes the test, reads the log | writes the test, reads the log | **does it.** Neither engineer can see a board or a phone |

Rules both engineers keep:

1. Neither changes the other's code.
2. Neither ships a change to anything in `/integration` without the other's review.
3. Neither adds a server, an analytics service or a third-party SDK that sees an owner's data without the
   owner's decision.
4. Experimental Bluetooth firmware goes to development boards only, until the owner says a version is proven.

## 2. What exists on day one

| Thing | State |
|---|---|
| Firmware v0.11.18 | Released. No Bluetooth |
| Relay | Deployed. One endpoint. No app access |
| `/integration` | Seven documents, two fixture files, one generator script |
| Bluetooth on the toy | **A size probe only** (it compiles and fits). Never run on a board |
| iOS app | Nothing |
| Apple developer account, bundle ID | Not set up |

## 3. Milestones

Each has one owner-visible result. Dates are not promised: the firmware side also carries the v0.12
gameplay work, which has priority on gift units.

| # | Milestone | Firmware engineer | App engineer | Owner | Done when |
|---|---|---|---|---|---|
| **M0** | **Contract review** | Answers questions; revises | Reads `/integration`; answers section 7; objects where it is wrong | Decides D2, D3, D6 | **The M2 profile (`M2_PROFILE.md`) is marked agreed by both.** Link 1.0 as a whole stays proposed. *State Dec 21: review received, D2, D3 and D6 decided, profile revision 2 out for the app engineer's review* |
| **M1** | **Bench proof and simulator** (in parallel) | A disposable test sketch (`bench/ble_bench`, no message protocol in it) on a development board settles assumptions A1 to A8, with each test phone separately as the only owner and as an unpaired bystander. Go or no-go on the design | The app against a simulated Companion: pairing flow, status screen, WiFi setup screens, every fixture and scenario | Runs the test sketch; buys a current meter | A1 to A8 written into `BLE_PROTOCOL.md` as facts; the app passes the fixture checks |
| **M2** | **First contact** | A development build of the real firmware to `M2_PROFILE.md`: advertising, passkey pairing by the Gate read, `hello`, `status.get`, `identify`, the `sleep` hint. A1 to A8 measured again on it; A9 for the first time | The same against real hardware; reconnecting after a real nap; state restoration | The test in section 8 | Section 8 passes on each test phone, each as the only owner. No relay change and no deploy |
| **M3** | **Setup without the captive page** | `wifi.scan`, `wifi.join`, `wifi.list`, `wifi.forget`, `setup.get`, `setup.set`, `time.set`, `wx.set`, three saved networks | Onboarding from a toy in its box to a named creature online | A person who has never seen it sets one up | Done in under 3 minutes with no help |
| **M4** | **The phone carries** | Relay v2 code (`/v2/sync`, sealed, acknowledged delivery); `relay.carry` on the toy | Carrying in the foreground and from a background wake | Deploys the relay; runs measurements B1 to B7 and the reconnect table | The decision table in `CONNECTIVITY_ARCHITECTURE.md` 9.4 is filled in with real numbers |
| **M5** | **Out of the lab** | The Bluetooth firmware as an ordinary release, stack off until pairing mode is opened | TestFlight build | His own unit first for a week, then family | No regression in battery or naps on a unit that never pairs |
| **M6** | Later, in an order to be decided | Owner grants, backups, scrapbook reads | Device page when the toy is away, backup and restore, scrapbook viewing | | |

**Recommended first integration milestone: M2,** kept deliberately small. It proves the four things that
cannot be proven in a simulator: the passkey pairing on Apple's sheet, encryption-required attributes, the
framing at a real MTU, and reconnection after a nap with the app in the background. It needs no WiFi work,
no relay change and no deploy.

## 4. Dependencies and blockers

| Blocker | Blocks | Who clears it |
|---|---|---|
| Apple developer account and a bundle ID | Any build on a real phone; M2 | Owner |
| Which boards are development boards, and a second update channel for them | M1, M2 | Owner names them; firmware engineer adds the channel |
| A1 to A4 (stack, passkey, private addresses, sleep) | The whole design. If A2 fails, pairing is redesigned | Firmware engineer, with the owner's bench |
| Free space in the settings store on a real unit | How many bonds and networks can be promised | Owner reads it (serial key `D`) |
| A JSON library for the sketch, or the decision to use another encoding (D1) | M2 | Both, at M0 |
| An inline current meter | Every battery number; M4 | Owner |
| Relay deploy | M4 only | Owner |
| Minimum iOS version, and AccessorySetupKit or not (D2) | The pairing flow's design | App engineer proposes, owner decides |
| v0.12 gameplay work on the same firmware | Firmware engineer's time | Owner sets priority |
| TestFlight builds expire after 90 days | Any family use | App engineer keeps a build fresh |

## 5. Changing the contract

The contract is: `BLE_PROTOCOL.md`, `RELAY_API.md` Part 2, `DATA_MODEL.md` Part 2, and the two fixture files.

1. **Where it lives.** In `companion_tamagotchi/integration`. The iOS repository refers to it by commit and
   does not keep an edited copy.
2. **How it changes.** A pull request that changes the document, `tools/make_fixtures.py`, and the
   regenerated `fixtures/ble_v1.json` together. The generator checks itself; a pull request whose JSON does
   not match its script is not merged.
3. **Who agrees.** The other engineer reviews every change. The owner decides when they disagree, and decides
   anything touching privacy alone.
4. **Kinds of change.**

   | Kind | Examples | Version | Needs |
   |---|---|---|---|
   | Clarification | wording, a new example | none | one review |
   | Addition | a new op, a new optional field, a new event, a new capability name, a new error code | minor + 1 | one review; older peers must keep working untouched |
   | Break | a field changes meaning or type, an op is removed, framing or security changes | major + 1 | a written migration, both majors supported for 90 days, the owner's yes |

5. **Both sides test against the fixtures.** The firmware's desktop rig and the app's unit tests each load
   `fixtures/ble_v1.json` and must encode and decode every message and frame in it identically.
6. **Requests between engineers** are issues in the repository that owns the code, titled `integration:`.
   Neither waits on chat memory.
7. **A change log** is kept at the end of this file.

## 6. Open architectural decisions

| # | Decision | Default in these documents | Needs | Decides |
|---|---|---|---|---|
| D1 | Message encoding | **Decided Dec 21: compact JSON, compared by value** (`M2_PROFILE.md` section 8) | A pinned, bounded JSON library on the toy, measured | Both |
| D2 | AccessorySetupKit, or plain Core Bluetooth scanning; minimum iOS | **Decided Dec 21: iOS 18 or later, plain Core Bluetooth first.** AccessorySetupKit is compared separately (it needs a second matcher beside the UUID: the name beginning `Companion `) | | App engineer, owner |
| D3 | Passkey typed on the phone, or the same number shown on both with a tap | **Decided Dec 21: a fresh six-digit passkey shown on the toy, typed on Apple's sheet** | Bench result H1 | Owner |
| D4 | Hold the link while the toy is awake, or connect, exchange and drop | Hold | Measurement B3 | Firmware engineer |
| D5 | Advertise during naps | No | Measurement B6 | Owner, from numbers |
| D6 | How many phones per toy, and whether a "parent" role exists | **Decided Dec 21: one owner phone per toy in the first release, no guest.** Several phones, parental controls, and one phone managing several toys are on the roadmap | A redesign of roles before a second phone exists | Owner |
| D7 | Build the ESP32 core ourselves to keep a link through naps | No | A4, then B6 | Firmware engineer |
| D8 | Proving that a replacement board may take a backup | Undecided | A product decision | Owner |
| D9 | Does the first release talk to the relay as itself (grants), or only carry | Only carry | | Both |
| D10 | Firmware updates over Bluetooth | Not planned | A bulk channel | Later |
| D11 | Android | Nobody owns it | | Owner |
| D12 | Should the phone hold messages for a sleeping toy | No | Whether latency turns out to matter | Later |
| D13 | Voice features (voice messages, speech to text, a speaking creature) | **Not designed.** They break the rule that microphone sound never leaves the toy | A privacy decision, consent for children, what is kept and where | Owner, before any design |
| D14 | How long the relay keeps the voice log and unit reports | 300 lines a unit, reports until replaced | A retention rule once children's units are on it | Owner |
| D15 | Where the relay lives long term | One Cloudflare account, custom domain | | Owner |

## 7. Questions for the app engineer

Answers go into the documents they change.

1. **Encoding (D1).** Is JSON acceptable for 1.0, given messages under 500 bytes? If you want protobuf or
   CBOR, say what it buys the app.
2. **AccessorySetupKit (D2).** Can it discover a peripheral by a 128-bit service UUID alone, with no
   Bluetooth SIG company identifier and no fixed name? Does it change how the system pairing sheet appears
   for a passkey? What is the minimum iOS you would support, and what do we lose below it?
3. **Passkey flow.** When the toy demands encryption on first access, does iOS reliably show the passkey
   sheet with the app in the foreground? Anything the peripheral must do (or avoid) for that?
4. **State restoration.** After a background relaunch, how much time do you actually get, and can a network
   request reliably finish in it? What should the toy's `relay.carry` timeout be?
5. **MTU and write type.** What does `maximumWriteValueLength` return on the phones you will test? Any
   reason not to use Write With Response for every frame in 1.0?
6. **Connection parameters.** Which values does Apple's current accessory guideline allow for the idle
   interval and peripheral latency? We need exact numbers to request.
7. **The stale-bond trap.** What can the app detect, and what is the least painful recovery you can build?
8. **Simulator.** Will you simulate at the Core Bluetooth boundary (a fake peripheral object) or with a
   second device acting as the peripheral? If the second, we can provide a small reference peripheral sketch.
9. **Weather and place.** Which source will the app use, and can you guarantee the phone's precise location
   is rounded before it leaves the phone?
10. **Children.** Which App Store category and age rating do you intend, and what does that forbid (analytics,
    third-party SDKs, links out)? What will the privacy label say?
11. **Logs.** What can the owner export from the app during a bench test, and how? He is the only bridge
    between your logs and the toy's.
12. **What is missing from `status.get`** for the screens you plan?
13. **Anything in `BLE_PROTOCOL.md` that Core Bluetooth makes impossible or unreliable.** Say so plainly:
    this contract was written from the peripheral's side.

**Answered Dec 21** in the app repository (`companion_ios`, `Docs/For-Claude.md` and
`Docs/M0-integration-review.md`, against commit `dd927b1`). What each answer changed is in
`M2_PROFILE.md` section 15; the review of revision 2 and where each point landed is in its section 16.

## 8. Checklist: the first hardware-to-iPhone test (M2)

**Before the day**

- [ ] The M2 profile is marked agreed, and both sides pass the checks in `fixtures/ble_m2.json`
- [ ] A1 to A4 have answers from the test sketch
- [ ] The development build is on a development board, by cable, with serial logging on
- [ ] The app is on two iPhones (two different models if possible), with a way to export its log
- [ ] Both logs print `boot` and `now` from `hello`
- [ ] A gift unit on stable firmware is within reach, to show that nothing about it changed

**Discovery and pairing**

- [ ] With pairing mode closed and no bond, the toy cannot be seen by the app or by a generic BLE scanner
- [ ] Pairing mode opened on the toy: the app finds it within 5 seconds
- [ ] Info reads correctly before pairing; the unit ID matches the toy's screen
- [ ] iOS shows its passkey sheet; the digits on the toy work
- [ ] A wrong passkey fails cleanly, three in a row close pairing mode
- [ ] A second phone that has not paired can connect during pairing mode but cannot read TX or write RX
- [ ] After pairing mode closes, an unpaired phone is dropped within 5 seconds

**Session**

- [ ] `hello` both ways; the role is `owner`; the MTU and frame size are printed on both sides
- [ ] `status.get` matches the toy's profile card: name, level, battery
- [ ] `identify` makes the right toy hop
- [ ] A request sent before `hello` is refused
- [ ] The picture stays at 30 a second with the link up (serial key `P`)
- [ ] Free memory with the link up is printed, and its lowest value

**Sleep and return**

- [ ] Left alone 10 minutes: the `sleep` event arrives, then the link drops
- [ ] Picked up: reconnects with the app in the foreground. Time noted
- [ ] The same with the app in the background, with the phone locked, and after an hour
- [ ] The same after iOS has been made to remove the app from memory
- [ ] After a force-quit: it does not reconnect until the app is opened (or does, on iOS 26 with
      AccessorySetupKit). Whichever happens is written down
- [ ] Twenty wakes: how many reconnected, and the slowest

**Breaking things**

- [ ] The toy is switched off mid-message: the app discards the partial message and re-arms
- [ ] The phone walks out of range and back: reconnects without anyone touching either
- [ ] Bluetooth off and on at the phone
- [ ] The toy's bond is removed on the toy: the app detects the stale bond and guides the owner
- [ ] The toy restarts: `boot` goes up and the app refreshes

**Nothing else moved**

- [ ] The development board still naps, wakes, joins WiFi, talks to the relay, and takes an update
- [ ] The gift unit on stable firmware shows no Bluetooth presence at all

**Bring back:** both logs, the MTU on each phone, reconnect times, lowest free memory, frame time, and a
plain list of anything that surprised anyone.

## 9. Change log

| Date | Change |
|---|---|
| 2026-12-21 | First draft of all seven documents and both fixture files. Protocol 1.0 proposed, not agreed |
| 2026-12-21 | Added `assets/`: the toy's art as PNG files for the app, with a manifest (commit `1362a8f`). No change to the contract |
| 2026-12-21 | Added `bench/ble_bench` (outside this folder): a development-board experiment for assumptions A1 to A8. It uses the proposed UUIDs and Info layout and none of the message protocol. Compiled, not yet run on a board (commit `e2ed762`) |
| 2026-12-21 | **Relay delivery fix** (found in the app engineer's review): an answer carries at most six waiting messages, oldest first, and the rest stay queued. Before, messages after the sixth were lost. `RELAY_API.md` 1.5 and 1.9, `TEST_FIXTURES.md` 7 and `fixtures/relay_sync_v1.json` (22 exchanges) updated. In the code; in service when the owner deploys (commit `88f7fde`) |
| 2026-12-21 | **M2 profile, revision 2** (`M2_PROFILE.md`, `fixtures/ble_m2.json`, `tools/make_m2_fixtures.py`): the app engineer's review reconciled, and the owner's decisions D1, D2, D3, D6 recorded. Adds the Gate value; TX protected by the toy's own gate; one owner phone; one connection is one session; ids, remembered answers and no automatic repeats; fixed frame and message limits per direction; 13 transcripts and 40 vectors. `BLE_PROTOCOL.md` revised to match and to record what reading core 4.0.0 settled. `fixtures/ble_v1.json` unchanged. Section 10 added: the review's open issues beyond M2 |
| 2026-12-21 | `assets/manifest.json`: colors were all zeros (an export bug). Fixed; pictures unchanged |
| 2026-12-21 | `bench/ble_bench` revision 2: Gate, a pairing-mode switch, deletion of any bond not made with the code, the review's link timings |
| 2026-12-21 | **Privacy and security hotfix** (the owner's decision after the review). Relay: `GET /where`; no other owner's name in what goes to the model; a member with talking off is not described. Firmware v0.11.19, staged and not published: certificate checked on every request, no plain HTTP, places to a tenth of a degree, a password on the setup network. `RELAY_API.md` 1.1 and 1.6, `PROJECT_OVERVIEW.md`, `DATA_MODEL.md`, section 10 below. `POST /sync` answers exactly as before for every recorded exchange (the capture script was re-run and all 22 match), so no fixture file changes and the app's pinned hashes still hold. No change to the proposed BLE protocol |
| 2026-12-21 | Relay: no person's name goes to the model at all (the unit's own owner's included), and switching talking off deletes the lines stored for that unit. The owner's decisions. `RELAY_API.md` 1.6, `DATA_MODEL.md`. `POST /sync` answers as before |
| 2026-12-21 | Firmware v0.11.19 published to the two development boards only, for the owner's hardware tests. No other unit is named |
| 2026-12-21 | **M2 profile, revision 3** (`M2_PROFILE.md`, `fixtures/ble_m2.json`, `tools/make_m2_fixtures.py`): the app engineer's review of revision 2 (`companion_ios` `6454586`) taken in whole. Silence before a session; `identify` never resent automatically and marked a development diagnostic only (the owner); Info on every connection; machine-readable transcript steps; strict numbers and no `null` at any depth; `os` out of the normal `hello` (the owner: optional, off by default). 28 messages, 21 transcripts, 31 message vectors. `ble_v1.json` and `relay_sync_v1.json` unchanged. `bench/ble_bench` revision 3 follows the same rules |
| 2026-12-21 | **M2 profile revision 3 is agreed for development** (app engineer's acceptance: `companion_ios` `794849f`, at firmware commit `c92c133`). Three wording fixes it asked for are made (frame counts at the smallest link; which requests may repeat by themselves; H9 in the report list): no bytes change, the fixture hash is the same. Bench 3 fixes from the same note: the 15 seconds for `hello` count from when the link is protected; the owner is enrolled the moment pairing completes; a frame queued for one connection is never acted on for another, and the owner check is made again when it is acted on. **Production Bluetooth stays closed until H1 to H9 are shown on a board and the owner has reviewed the report.** Noted for later: `now` is seconds since 1970 in 32 bits, which ends in 2038 |
| 2026-12-21 | **Bench 3.2: the probe no longer prints from Bluetooth callbacks.** The first hardware run (app engineer's report, `companion_ios` `68b357d`) restarted the board in test 3, at the passkey. The crash record puts the fault inside `printf` on the stack's own task (4,096 bytes in this core, not changeable from a sketch) with about 4,064 bytes in use. Callbacks now post fixed-size notes that `loop()` prints; the owner is compared as six bytes; the passkey has a slot of its own, tied to its connection and wiped at the end of the attempt; the task's stack low-water mark is printed after pairing and enrollment. **No change to the profile, the fixtures or the bytes on the air.** The diagnosis is consistent with the record but is confirmed only by the `HOST STACK` lines of the next run. A rule for production follows: nothing is printed, formatted or stored inside a Bluetooth callback. | `bench/ble_bench` (`7f99898`), `bench/README.md` |
| 2026-12-21 | **Bench 3.3: the nap test is split, after the board restarted in test 16.** Hardware run on bench 3.2 (app engineer's report, `companion_ios` `40709b0`): pairing by the Gate read passed (H1, one phone), with 756 of the Bluetooth task's 4,096 bytes of stack never used, which supports the bench 3.1 diagnosis; tests 4, 5, 14 and 15 passed. In test 16 the board restarted (reset reason 7, a watchdog) during light sleep with Bluetooth left running and a phone linked. Espressif's documentation requires Bluetooth to be stopped before light sleep unless modem sleep and power management are built in; this core has neither. So that test asked for something the platform does not allow. Bench 3.3: a control (Bluetooth off), an **orderly nap** (sleep hint, drop, stop Bluetooth, check the controller is off, nap, start again in the same run), and the old live-radio nap kept apart behind a double key. A trail kept in memory through a restart, with one flash note per test, says how far a test got; each start prints the chip's own reset codes. **No change to the profile, the fixtures or the bytes on the air.** A rule for production follows, and it is the one the profile already assumed (no Bluetooth during naps): the toy must stop Bluetooth completely before every nap and start it again on waking. What that costs in time and memory, and whether the owner's phone returns without a code, is what the orderly nap measures. | `bench/ble_bench`, `bench/README.md` |
| 2026-12-21 | **H4 is a blocker as measured, and the stock core cannot close it. Bench 3.4.** Hardware run on bench 3.3 (app engineer's report, `companion_ios` `b15d403`): the control and the orderly nap passed (Bluetooth stopped in 5 ms, back in about 220 ms, the owner returned with no code, one cycle cost no memory worth the name), tests 17, 18 and 19 passed, a Mac bystander received nothing. **Test 8: a computer that claimed no keyboard completed an LE Secure Connections Just Works bond while pairing mode was open.** The probe deleted its copy and dropped the link; no owner, no session, no data. Read in NimBLE at ESP-IDF 6.1's pin (`687ddfd`): `sm_sec_lvl` 3 and 4 check the MITM flag of the request, not the method the two sides' abilities produce; a Just Works pairing raises no event until it is finished; a failed choice of method is ignored on the responder. The prebuilt libraries have neither the static-passkey option nor any hook. So: **(1) from a sketch, the stack can be made to refuse every pairing request while pairing mode is closed (`sm_sec_lvl` 1), and legacy and unflagged requests while it is open (`sm_sec_lvl` 4, `sm_sc_only`); bench 3.4 does both. (2) A flagged request from a device with no usable input or output still completes, inside the two-minute window only.** The profile's H4 line reads "a blocker until the toy can refuse it outright"; with the stock core it cannot. Two ways forward, for the owner with both engineers: a core built by us with the stack changed (static passkey, or a few lines that refuse an unauthenticated result), or a change to the H4 criterion (never enrolled, never served, deleted at once, counted as a failed attempt). **Nothing in the profile is changed by this row.** Also in 3.4: such a completion counts as a failed attempt; advertising is restarted after a stranger's visit (the test 6 finding); key `i` repeats the last test's result. | `bench/ble_bench`, `bench/README.md`; `M2_PROFILE.md` H4 (unchanged) |
| 2026-12-21 | **After the app engineer's review of bench 3.4 (`companion_ios` `b5b6d2c`): corrections, an upstream fix found, bench 3.5.** The app engineer recommends deferring the core decision, prefers a stack fix as the release direction, and **does not agree to relax H4**; the H4 line in the profile stands and production Bluetooth stays blocked by H4 and H9. **Corrections to the row above:** the computer declared display-and-yes/no (`0x01`) against the board's display-only (`0x00`), both asking for protection; before pairing it read the public Info value, so "no data" was too broad (no owner, no session, no owner traffic is what was shown); the disconnect was logged 114 ms after the secured event and the bond count was zero at the next status read, deletion time itself unmeasured; an expected `BLOCKER` is still a blocker and ends the run. **First run of 3.4 (board A):** the bonded owner returned with no code while the stack refused pairing; a Mac got nothing; advertising recovered by itself; 8a (pairing closed) was refused with no bond on either side. 8b to 8d not yet run. **Upstream:** Apache NimBLE master (`afc98b4`, Dec 21, 2026) has `ble_sm_verify_sec_lvl`, which refuses at the pairing request when level 3 or 4 is set and the method that results is not authenticated, and a pairing-request event for the application. Espressif's copy does not: neither the pin in ESP-IDF 6.1 (`687ddfd`) nor the tip of `nimble-1.10.0-idf` (`e3aaa61`, Dec 7, 2026). So a maintained fix exists and is about fifteen lines, but reaches us only through a core built by us or a future Espressif release. A static passkey is not needed and would sit badly with the fresh-code rule. **Profile wording (no bytes changed, waiting for the app engineer's word):** sections 2 and 5 now say the same thing about the ATT error on a refused read or write: the refusal is strict, the number is not part of the contract. **Bench 3.5:** the stack is told in the same step in which pairing mode changes; `DISCONNECTED` says who ended the link and after how long; `next TX message id`; the 8a prerequisite and the stop rule are in the instructions. | `M2_PROFILE.md` 2, 5 (wording); `bench/ble_bench`, `bench/README.md` |
| 2026-12-23 | **The app engineer's H4-dev1 candidate reviewed; a correction to the two rows above.** **Correction:** those rows cite esp-nimble `687ddfd` as the stack inside core 4.0.0. That was the wrong revision (it belongs to a later ESP-IDF commit). Core 4.0.0 is built from ESP-IDF `051e4c4` (v6.1.1), which pins esp-nimble **`544bb66`**, as the app engineer found. The two revisions do not differ in the request checks, the method table or `ble_sm_pair_cfg`, so the H4 conclusion stands. **The profile wording of Dec 21 (sections 2 and 5, the ATT error) was accepted** (`companion_ios` `d733495`). **H4-dev1** (`companion_ios` `6d9a418`): a guard placed after method selection in a copy of the pinned `ble_sm.c` that the sketch supplies in place of the prebuilt library's. Reviewed and agreed for a trial on a development board, as a probe only: `H4_DEV1_REVIEW.md`. Its offline check was reproduced here (35 decisions; six of seven deliberate breaks caught). Not built for the board here; not run on a board anywhere. H4 and H9 stay open; production Bluetooth stays blocked; no public post, supplier contact or custom core is authorized. Known fault in the probe, to fix in its next revision: pairing mode closing in the middle of an attempt can print a false `BLOCKER (H9)`. | `H4_DEV1_REVIEW.md` (new); `M2_PROFILE.md` header |
| 2026-12-23 | **Owner's decision on H4 (11:07 am Pacific): ask the supplier, with a fallback.** Ask Espressif to adopt the upstream check (Apache NimBLE `77615f0`, Oct 7, 2026, `ble_sm_verify_sec_lvl`); if it has not landed in a release we can use by a date the owner sets, build the core ourselves with the fix. **The H4 criterion is not relaxed** and production Bluetooth stays blocked by H4 and H9 meanwhile. The request is drafted in `ESPRESSIF_ISSUE_DRAFT.md`; **it is not posted** (a public post in the owner's name is his to send). Espressif's newest branch was read again today (`nimble-1.10.0-idf` at `f09486f`, Dec 15): still no such check. H4-dev1 remains what it was: a way to get hardware evidence on the stock core, not a release path. Open: the fallback date; whether to post before or after test 8d is re-run on a stock bench 3.5 at level 4 (the blocker was observed at the default level). | `ESPRESSIF_ISSUE_DRAFT.md` (new) |
| 2026-12-23 | **Owner's decision on H4, replacing the row above (11:15 am Pacific): our own patch, kept internal.** No supplier contact, no public post (the draft is shelved). Fix H4 with the smallest maintainable patch: the app engineer's H4-dev1 guard, built into the sketch in place of the library's `ble_sm.c`. **Approved for the limited family deployment once hardware validation passes and the app engineer agrees; tests 8 and H9 stay mandatory gates; to be re-evaluated before any wider or commercial distribution.** The H4 line of the profile is unchanged. Done on the firmware side, bench only: `bench/h4/` (the app engineer's six files copied unchanged from `companion_ios` `6d9a418`, checksummed; `check_pins.py`; five more offline cases; `README.md` with the patch, the pins, maintenance and rollback) and the workflow "Bench H4", which fails unless the core is `4.0.0`, its `esp32s3-libs` package was built from ESP-IDF `051e4c4`, `libbt.a` and the 27 public stack headers are the pinned ones, the source is esp-nimble `544bb66`, the offline cases pass, the patched sketch compiles, the library's `ble_sm.c` is absent from the link, and the same check refuses an unpatched build. **Correction to the Dec 23 review row:** the installed library package is `esp32s3-libs 4.0.0`, not `esp32-arduino-libs idf-release_v6.1-051e4c4e-v2` (that name came from the repository's template); the ESP-IDF commit is the same. Not run on a board. No production firmware, update list, profile or fixture change. | `bench/h4/` (new), `.github/workflows/bench-h4.yml` (new), `H4_DEV1_REVIEW.md` (addendum), `ESPRESSIF_ISSUE_DRAFT.md` (shelved) |
| 2026-12-23 | **The app engineer approves the patch route for the family units, conditionally, and withholds release sign-off (`companion_ios` `ede343c`, `Docs/H4-family-review.md`). Its five requests are taken in; bench 3.6.** Hardware on `bench 3.5 + H4-dev1` (image `7b6bf936`): owner return on the existing bond, a fresh passkey pairing under the open policy, the bond surviving power loss, zero bytes to an unpaired Mac beside the owner, Gate and RX refused to it: all passed. **Test 9 failed twice** (a cancelled sheet was not counted). Test 8 not run (needs an independent pairing device); H9 partial (needs a second phone). **A fault in the firmware side's build gate, found by the app engineer:** the link check was piped into `tee` under GitHub's default shell, so a failed check would have shown as a pass. Fixed with the app engineer's `gate.sh`, applied unchanged, `pipefail` for the whole workflow, and a step that runs the gate with the builds swapped and requires it to stop (`8ab849e`). Pins now run before compiling and cover every file of the core and of the library package by digest, the selected `sdkconfig.h`, the compiler package's version, the files compiled and the library linked. **Bench 3.6:** each pairing attempt gets exactly one outcome (enrolled, failed, void, refused), applied in one locked step; a cancelled sheet counts; pairing mode closing voids an unanswered code, and a late success neither enrols nor prints a false `BLOCKER (H9)`; a refused attempt deletes no stored bond. The rules are plain C++ in the sketch, tested off the board (`bench/rules_test`, 54 checks, ten deliberate faults caught) in the Bench workflow. `stage.py` changed in two lines (the sketch's hash and the label `bench 3.6 + H4-dev1`); the patch to the stack is unchanged. **Not run on a board:** bench 3.6. No profile, fixture, production firmware or update-list change. | `bench/ble_bench`, `bench/rules_test/` (new), `bench/h4/` (`gate.sh` new, `check_pins.py`, `stage.py`, `MANIFEST.sha256`, `README.md`), `bench/README.md`, both bench workflows, `H4_DEV1_REVIEW.md` |
| 2026-12-23 | **Relay additions for firmware v0.11.20 (deployed by the owner Dec 23; version `defd2c32`).** All additive: a `/sync` without the new `sc` field is answered byte for byte as before (tested against the previous relay). New optional `/sync` fields `sc`, `ht`, `bs`; new reply lines `c` (a friend's house card) and `p` (how many friends are in the meeting place); message kinds 7 to 14 (a visit, and a visit that left a thing); a new endpoint `POST /meet`. `RELAY_API.md` 1.10 and `docs/visits.md` (the contract). Nothing in the Bluetooth documents, the M2 profile or the fixtures changed, and none of this uses Bluetooth |
| 2026-12-24 | **v0.11.21 published to two units** (a toy whose internet clock answered late at start-up now goes live within a minute instead of twenty). **Relay additions for tic-tac-toe (firmware v0.11.22), additive:** a `gm` field on `/sync`, a sixth number on the `c` line, message kinds up to 63 with kinds 15 to 63 kept for games on their own hourly allowance. `RELAY_API.md` 1.11 and `docs/tictactoe.md`. Nothing in the Bluetooth documents, the M2 profile or the fixtures changed |

## 10. Open issues from the review, by milestone

Found by the app engineer against the first draft. **Accepted as open; none is designed or built yet.** Each
is to be resolved in the document it belongs to before its milestone starts.

| Before | Issue | Document |
|---|---|---|
| M3 | `ota.check` offline answers need `retry_ms` and a retry rule. `wifi.join` needs an operation id, a real reachability check, captive portals, odd SSIDs, and must keep the old network when a new one fails. `setup.set` must not create consent or copy the talk default | `BLE_PROTOCOL.md` 11 |
| M3 | Order on a phone-only visit: clock, then relay, then weather. Trust in the clock tracked separately for display and for security. Today the firmware only talks to friends when a WiFi network is saved; phone-only use needs that separated, and a way to finish setup with no WiFi | `CONNECTIVITY_ARCHITECTURE.md` |
| M3 | `DATA_MODEL.md` says the app never receives the city, yet `setup.get` returns it. One of the two changes. Whether the app may call a weather service other than the relay is the owner's decision | `DATA_MODEL.md` 2.8, `BLE_PROTOCOL.md` 12 |
| Fixed in v0.11.19 (staged, not published) | Weather and place requests accepted any certificate and could fall back to plain HTTP; the place lookup by IP address was plain HTTP; coordinates went out with four decimals. Now: certificate checked on every request with no fallback, the place from the relay's `GET /where`, and a tenth of a degree everywhere. Units still on v0.11.18 behave the old way until they update | firmware; `PROJECT_OVERVIEW.md` |
| Fixed in v0.11.19 (staged, not published) | The setup page's own WiFi network had no password. Now it has one, new each time the page opens, shown on the toy's screen. The page still shows the saved names, city and birthday to whoever joins with that password | firmware |
| M4 | A sealed request is readable by the phone that carries it: the seal stops changes, not reading. `relay.carry`'s wording must say so, or the contents must be encrypted as well. A refused request must not come back as `ok:true` | `RELAY_API.md` part 2, `fixtures/ble_v1.json` |
| M4 | An exchange number and a message's identity solve different problems. Messages need their own lasting ids, the relay needs to record a send and its receipt in one step, and acknowledgments must be bounded by what the toy has durably stored. Numbers above 2^53 must travel as text | `RELAY_API.md` 2.1, 2.2 |
| M4 | First-claim enrollment proves nothing about who holds the toy, and the key is 64 random bits stored as text. New, separately stored 32-byte credentials by a verified enrollment, beside the old ones, with a rollback path | `RELAY_API.md` 1.3, 2.7 |
| M4 | v1 as it stands: `ok` also covers sends the relay dropped (rate limit, unknown friend), and the toy clears its pending sends by count | `RELAY_API.md` 1.9 |
| M6 | Grants need a revocation the relay has acknowledged, checked on every request; `bond.list` should not expose app labels; a lost phone needs an adult's way to revoke without the toy | `BLE_PROTOCOL.md` 5, 12; `RELAY_API.md` 2.4 |
| M6 | Backups: an explicit list of what is copied, how long it is kept, how it is deleted; restore needs proof tied to the old toy; the diary holds birthday events and friends' ids, so leaving out the birthday setting is not enough | `DATA_MODEL.md` 2.5, `RELAY_API.md` 2.5 |
| Fixed in the relay (Dec 21; takes effect when the owner deploys it) | Other units' AI prompts included every group member's first name whether or not that member's own talk switch was on. Now no other owner's name goes to the model, and a member with talking off is not described at all | `RELAY_API.md` 1.6 |
| Before any family release | Parent notice, consent, access and deletion; retention limits; the App Store's rules for children | `RELAY_API.md` 1.6; owner |
