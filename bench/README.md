# Bench sketches

Experiments for **development boards only**. Nothing here is firmware, nothing here is ever published over
the air, and nothing here goes on a unit that is, or will be, a gift.

| Sketch | What it is for |
|---|---|
| [ble_bench](ble_bench/ble_bench.ino) | The Bluetooth questions only a real board and a real phone can answer (integration/BLE_PROTOCOL.md, section 15), before production Bluetooth code is written on either side |

`.github/workflows/bench.yml` compiles every sketch here with the firmware's core and board settings. It
keeps no built file and publishes nothing.

## ble_bench

Serial only: the screen stays dark. No creature, no updates. The build to flash prints **bench 3.6** when it starts (or **bench 3.6 + H4-dev1** for the build with the H4 patch, `bench/h4/README.md`); a board that prints an earlier number has an older build and must be flashed again.

**Bench 3.2 (Dec 21, evening) fixes a crash found in the first hardware run.** Bench 3.1 restarted the board during pairing (test 3): the callback that shows the passkey printed it from the Bluetooth stack's own task, whose stack is 4,096 bytes in this core and cannot be changed from a sketch. The app engineer's crash record shows the fault inside `printf` on that task with about 4,064 of the 4,096 bytes in use. In 3.2 **no callback prints or formats anything**: each leaves a small fixed-size note that `loop()` prints, the owner is compared as six raw bytes, and the passkey has a slot of its own, tied to its connection, shown once on the serial line and wiped when the attempt ends or the link drops. The sketch now prints how much of that task's stack was ever left (`HOST STACK ... lowest free ever N bytes of 4096`) after every pairing, after enrollment and with key `i`: **that number is the measurement that confirms or refutes the diagnosis, so copy it.** If it is under about 300, say so before going on. The bytes on the air and the keys are unchanged.

**Bench 3.6 (Dec 23) gives every pairing attempt exactly one outcome.** Two faults in 3.5, both in this sketch and not in the stack:

- **Test 9 failed twice on a board** (`companion_ios`, `Docs/M2-test9-A3D0.md`, commit `ede343c`): a wrong code counted as a failed attempt, a cancelled sheet did not. When the sheet is cancelled the phone simply ends the link; the stack reports no pairing failure, and 3.5 counted only what the stack reported.
- **Pairing mode closing in the middle of an attempt** (found in review, never seen on a board): 3.5 closed pairing mode at two minutes and let the attempt run on; a code typed just afterwards would have ended in a false `BLOCKER (H9)`.

What 3.6 does: an attempt is one link on which a code was shown or the stack reported a pairing failure, and it gets **one** outcome, whichever comes first; anything later on that link changes nothing.

| What happens | Outcome | Lines to expect |
|---|---|---|
| The code is typed correctly, in the same opening of pairing mode that showed it | enrolled; pairing mode closes in the same step | `PAIRED with the code` |
| A wrong code, or the 30 seconds run out | failed, counted once | `PAIRING FAILED`, `FAILED ATTEMPT n of 3` |
| The sheet is cancelled (the link just ends) | failed, counted once | `ATTEMPT ABANDONED`, `FAILED ATTEMPT n of 3` |
| The stack refuses the request, or a pairing finishes without the code | failed, counted once | `PAIRING FAILED` or `BLOCKER (H4)`, then `FAILED ATTEMPT n of 3` |
| Pairing mode closes with the code unanswered | void; the link is dropped; not counted | `PAIRING ATTEMPT VOID` |
| A pairing finishes after its attempt had its outcome | refused, that bond deleted, not counted, **not** a blocker | `PAIRING FINISHED TOO LATE` |
| A phone connects and leaves without pairing | nothing | |

A refused or failed attempt never deletes a stored bond. The third failed attempt closes pairing mode and `p` is refused for five minutes. Key `i` shows each link's attempt.

**These rules are tested off the board** on every change (`bench/rules_test`, part of the "Bench" workflow): the two marked blocks of the sketch are compiled as they stand with 54 checks, which cover test 9's three steps, the lock and its five minutes, either order of a failure and a disconnect, a late success, a code from an earlier opening, and H4 and H9. Ten deliberate faults put into the rules were each caught. **Not yet run on a board.**

**Test 9 again, on 3.6:** `o`, forget on the phone, `p`. Wrong code: `FAILED ATTEMPT 1 of 3`. Cancel the sheet: `ATTEMPT ABANDONED` and `FAILED ATTEMPT 2 of 3`. Let the sheet time out: `FAILED ATTEMPT 3 of 3` and `PAIRING CLOSED after three`. `p` at once: refused, with the seconds left. `p` after five minutes: opens, count at zero. Controls: a correct pairing followed by a disconnect counts nothing; a visit with no pairing counts nothing.

**Bench 3.5 (Dec 21, late night) takes in the app engineer's review of 3.4 and its first run** (`companion_ios`, `Docs/M2-bench-3.4-review.md` and `Docs/M2-hardware-3.4.md`, commit `b5b6d2c`). On 3.4 the bonded owner came back with no code while the stack refused pairing, a Mac received nothing in six visits, advertising recovered by itself after each, and a computer's pairing request with pairing closed was refused with no bond on either side (8a). Changes in 3.5, none to the bytes on the air:

- **The stack is told in the same step in which pairing mode changes** (enrollment, three failed attempts, the two-minute limit, key `p`), not a moment later in the main loop. Key `i` reads the stack's two settings back and says whether they are as intended.
- **A `DISCONNECTED` line now says how long the link lasted, what the reason code means, and whether this board asked for the drop.** In 8a the computer hung up 2.5 s after connecting with reason `0x05`: that is the other side ending the link after its pairing was refused, and it is recorded apart from the board's own 5-second drop. The board cannot see which pairing error went over the air.
- `next TX message id` replaces the wrong label `frames sent` (it counts messages, and wraps at 256).
- `BLOCKER (H4)` now ends with `STOP THE RUN HERE`. **An expected blocker is still a blocker:** it confirms the diagnosis and does not pass test 8.

**The exact case of the 3.3 blocker, for the record:** the computer declared "display and yes/no" (`0x01`), the board "display only" (`0x00`), both asked for protection, and no code was entered. The Bluetooth rules map that pair to Just Works. Before pairing, the computer had read the public Info value, as anyone may; nothing else was read, no owner was enrolled and no session was opened. The board's bond count was zero at the next status read; how long deletion took was not measured.

**Upstream:** the original Apache NimBLE (master, Dec 21, 2026) refuses this at the pairing request when its security level is 3 or 4 ("fail if selected pairing method does not provide it, e.g. Just Works due to peer IO capabilities"). Espressif's copy, both the one inside core 4.0.0 and its newest branch (`nimble-1.10.0-idf`, Dec 7, 2026), checks only the request's flag. So the fix exists and is small; it is not in any Espressif build yet.

**Bench 3.4 (Dec 21, late) follows the H4 blocker in test 8.** On bench 3.3 a computer that claimed it could not type a code completed a pairing without one while pairing mode was open (LE Secure Connections "Just Works"). The sketch saw it only afterwards, deleted its bond and dropped the link; the computer kept its half.

What was read in the stack's source (ESP-IDF 6.1's NimBLE, the one inside core 4.0.0), and what 3.4 does with it:

- **The Arduino library has no setting for this, but the stack has a security level a sketch can set.** 3.4 sets it (`STACK POLICY` lines; key `y` switches it off and on, with a restart, to compare).
- **Pairing mode closed: the stack refuses every pairing request** ("pairing not supported") before any key is exchanged. The sketch is not asked and prints no `PAIRING REFUSED` line any more; the phone sees a pairing failure and the link is dropped after five seconds as unprotected. A bonded owner re-encrypts and does not pair, so it should be unaffected: **test 4 or 5 must be repeated once to show that.**
- **Pairing mode open: the stack refuses legacy pairing and any request that does not ask for man-in-the-middle protection.**
- **What no setting can do in this stack:** while pairing mode is open, a device that asks for that protection but claims it can neither show nor type a code (which is what the computer in test 8 did) still gets a pairing without the code. The stack checks the flag in the request, not the method that results, and tells the sketch nothing until the pairing is finished. **So 3.4 is expected to print `BLOCKER (H4)` again for that same case.** Refusing it outright needs a changed stack, which means a core built by us. That decision is the owner's; see `integration/DEVELOPMENT_HANDOFF.md`.
- A pairing that finishes without the code now counts as a failed attempt (in 3.3 it did not, which is why the counter stayed at zero and pairing mode stayed open). Three still close pairing mode for five minutes.
- **Advertising recovery (found in test 6):** the stack stops advertising when any phone connects, and 3.3 did not notice. 3.4 compares what it wants with what the library says is really happening, twice a second, and prints `ADVERTISING had stopped by itself` when it restarts it. While pairing mode is open and a phone is linked and trying, nothing is advertised: one phone at a time. Key `i` shows whether it is really advertising.
- Key `i` repeats the last finished test's result (`LAST TEST in this run`), for when the serial port misses it after a nap.

**Bench 3.3 (Dec 21, night) reworks the nap test after the board restarted in test 16.** Bench 3.2 napped (light sleep, 250 ms pieces) with Bluetooth left running and a phone linked; the board restarted with reset reason 7, a watchdog. Espressif's documentation says Bluetooth must be stopped before light sleep unless the core is built with modem sleep and power management, and this core has neither. Light sleep also arms a watchdog of its own, about one second, in case the chip does not come back; reason 7 fits that one but does not single it out. That test was this sketch's mistake, not a fault of the toy: the toy has no Bluetooth and naps this way all day. Changes:

- **`s` with Bluetooth off is the control:** the naps and nothing else.
- **`s` with Bluetooth on is the orderly nap, the product's path:** sleep hint, drop the phone, **stop Bluetooth** (host and controller), check that the radio is off, nap, start Bluetooth again in the same run, advertise as after a wake. If the radio does not stop, it does not sleep.
- **`S` twice is the old live-radio nap,** a stress case kept apart. Do not run it unless the firmware engineer asks.
- **A trail that outlives a restart.** Each start prints `START of run ...` (the reset reason, the chip's own two reset codes, whether the kept memory came through) and either `No unfinished test on record.` or `UNFINISHED TEST on record, from run ...` with the test, the stage reached, and the naps tried and completed. Key `i` prints both again. Nothing is written to flash while napping; one small note is written when a test begins and removed when it ends. The record stays until the next test begins.
- `e` now leaves Bluetooth able to start again with `b` (no restart needed), and the stack-margin line no longer asks a task that has gone.

The chip's own reset codes, for reading the `START` line: 1 power-on; 3 and 12 software; 9, 13 and 16 the RTC watchdog (16 is the kind light sleep arms); 18 the super watchdog; 7, 8, 11 and 17 the timer-group watchdogs; 15 brown-out; 21 and 22 USB.

**If the board restarts in any test: stop, press nothing but `i`, and copy the `Started`, `START` and `UNFINISHED TEST` lines.**

**Bench 3** follows `integration/M2_PROFILE.md`
revision 3: one enrolled owner, a gate asked before every frame it sends, frames and sessions, and a
stand-in for `hello`, `status.get` and `identify`. Its purpose is to show on a real board whether that
gate holds (H9) and to answer H1 to H8. The stand-in reads messages by looking for pieces of text; it is
not the production reader.

**Safe for the board's saved creature.** It never opens the creature's settings (`world`), the storage
area or the saved WiFi network. It keeps one thing of its own (which phone is the owner, namespace
`blebench`); the Bluetooth stack stores bonds in the settings store; keys `o` and `x` delete both.
Flashing the normal firmware back over USB brings the creature back as it was.

**While this sketch is on a board, that board gets no over-the-air updates** and does not run the toy.

### Flash it

1. Arduino IDE, the firmware's settings: ESP32S3 Dev Module, OPI PSRAM, 16M flash, "16M Flash (3MB
   APP/9.9MB FATFS)", USB CDC On Boot enabled, Hardware CDC. ESP32 core 4.0.0.
2. Open `bench/ble_bench/ble_bench.ino`, upload over USB to a development board.
3. Serial monitor at 115200. Press `?` for the keys. Keep the board on USB (on battery alone it will not
   stay on: nothing here holds the power latch).
4. To go back: upload the normal firmware over USB.

### On the phone

Any Bluetooth test app that lists services and can read, subscribe and write bytes **with response**, for
example nRF Connect or LightBlue. The board shows as **Companion bench**. Service `876B0001-…`: Info
`…0002` (read), RX `…0003` (write with response), TX `…0004` (notify), Gate `…0005` (read, the owner only).

Bytes to write to RX, each one whole message in one frame (from `integration/fixtures/ble_m2.json`; they
fit once the phone has a packet size of 120 or more, which iPhones take by themselves):

| Message | Hex |
|---|---|
| `hello` (request id 1) | `0000017b2274223a22726571222c226964223a312c226f70223a2268656c6c6f222c2261223a7b2270726f746f223a5b312c315d2c22617070223a22302e312e30222c226170705f6964223a2245424553457851564668635947526f62484230654877222c226d61785f6d7367223a313032347d7d` |
| `status.get` (id 2) | `0100017b2274223a22726571222c226964223a322c226f70223a227374617475732e676574227d` |
| `identify` (id 3) | `0200017b2274223a22726571222c226964223a332c226f70223a226964656e74696679227d` |
| `identify` again, the same request in the next frame number | `0300017b2274223a22726571222c226964223a332c226f70223a226964656e74696679227d` |
| `status.get` as the FIRST message (must be refused in silence) | `0000017b2274223a22726571222c226964223a312c226f70223a227374617475732e676574227d` |

Each start prints a random `Run` label. Put it in the phone's notes so the two logs can be matched.

### The tests

Copy the serial output of each into a note. Every line has the time since start in milliseconds. A line
that starts `BLOCKER` stops everything: copy it and what led to it.

| # | Settles | Do this | Write down |
|---|---|---|---|
| 1 | Memory, store | Power on. Do nothing | `MEMORY at start`, `STORE at start` |
| 2 | The stack | `b` | `BLUETOOTH started`, `MEMORY Bluetooth on`, `OWNER: none`, `ADVERTISING off` (no owner, pairing closed: silent) |
| 3 | H1: pairing by the Gate read | `p`. Phone A: connect, read Info, then **read Gate**. Type the `PASSKEY`. Subscribe to TX. Write `hello`, then `status.get`, then `identify` | Whether Info read with no pairing; **whether reading Gate made the phone ask**; `SECURED` (encrypted 1, passkey-paired 1, bonded 1); `KEY SIZE`; `PAIRED with the code`; `OWNER enrolled`; `HELLO … SESSION OPEN`; each `TX` line and what the phone received; `IDENTIFY`; `STORE after pairing`; **every `HOST STACK` line** (3.2) |
| 4 | Silence before a session | Phone A linked and subscribed, new connection: write `status.get` as the first message | `DROP … something other than hello came first`. The phone received **nothing** on TX |
| 5 | The remembered answer | In a session: write `identify`, then "identify again" | `SAME REQUEST AGAIN`; one `IDENTIFY` line only; the second answer in a new frame number |
| 6 | H2, H9: a bystander | Phone B, never paired, pairing closed: connect, read Info, read Gate, try to subscribe, try to write | no code, and the pairing failing on the phone (with stack policy on the board prints no `PAIRING REFUSED`: the stack refuses without asking the sketch); whether the stack allowed the subscription (`was allowed to subscribe by the stack`); the write refused; the drop after 5 seconds; **nothing received**; `OWNER's bond is still in the store` |
| 7 | H9: a bystander beside the owner | `A` (advertise while linked). Phone A in a session. Phone B connects and subscribes to TX. On the board `n`, then write `status.get` from phone A | Phone A receives; **phone B receives nothing at all**. Any byte on phone B is a blocker |
| 8 | H4: a pairing without the code | Four cases, each from a device with no record of the bench, noting what **both** sides report. **a:** pairing closed, any pairing request, **on a board that has an owner, is awake and advertising, with the owner's phone disconnected** (a board with no owner and pairing closed is silent on purpose, and a scan that finds nothing proves no refusal). **b:** pairing open, legacy pairing (Secure Connections switched off on the computer). **c:** pairing open, a request without the protection flag (a no-input, no-output agent that does not ask for it). **d:** pairing open, the bench 3.3 case again (protection asked for, no keyboard claimed) | a, b, c: the pairing fails at the request, neither side reports a bond, no `BLOCKER`. d, **run last, because it ends the run:** expected to complete and print `BLOCKER (H4) ... STOP THE RUN HERE`; then `FAILED ATTEMPT 1 of 3`, no bond on the board, no owner. That is a failed test 8, not a pass. Any `BLOCKER` in a, b or c, or any kept bond on the board, is new. For each case copy the `DISCONNECTED` line: who ended the link and after how long |
| 9 | Failed attempts | `o`, forget on the phone, `p`. Wrong code; then cancel the sheet; then let the sheet time out | `FAILED ATTEMPT 1 of 3`, `2 of 3`, then `PAIRING CLOSED after three`. One count per attempt. `p` again says how long is left |
| 10 | H5: the owner's bond survives | Phone A is the owner, pairing closed. On phone A: Forget This Device. Reconnect and read Gate | The phone's pairing fails (stack policy on: refused at the request, so the library never reaches the step where it deletes the old bond); then **`OWNER's bond is still in the store`** or **`BLOCKER (H5)`** |
| 11 | Removing the owner | `o` | `OWNER removed`, `ADVERTISING off`. The phone's next try: what iOS reports (the "peer removed pairing information" case) |
| 12 | H3: the address | Owner paired. Power off and on, `b`. Reconnect | `RECOGNISED a bonded phone`, `encrypted 1` with no code. The board's address in a scanner before and after |
| 13 | H7: finding it after a wake | Owner paired, not linked: `W`, and time until the phone reconnects. 20 times, phone in the foreground; 20 times locked | Misses; median and worst time from `WAKE` to the `TX` line of the status answer |
| 14 | Speed, packet size | In a session: `n` | `BURST`, `PACKET SIZE (MTU)` for each phone model |
| 15 | Link timing | `c`, wait for `LINK TIMING changed`, then `C` | What the iPhone grants for each |
| 16 | H6: naps | **a, control:** `e`, then `R` (the board then starts with Bluetooth off), then `s`; the line must say Bluetooth `has never been started`. **b, orderly:** `b`, let the owner link and open a session, then `s`; afterwards let the phone come back and ask for status. **c, live radio:** not run unless asked (`S` twice) | a: `NAP TEST over (control)` with the naps taken, and no restart. b: every line from `NAP TEST, orderly` to `NAP TEST over (orderly)`, the `MEMORY` lines, the two `BLUETOOTH` times, then the reconnection: no code asked for, `OWNER's link is protected`, a fresh status. When the phone noticed the drop and how long it took to be back |
| 17 | H6: memory with WiFi and HTTPS | Owner linked: `w`. Then `e`, `w` (`b` starts Bluetooth again afterwards) | Every `MEMORY` line |
| 18 | The sleep hint | In a session: `h` | The hint on the phone, then the drop about 200 ms later |
| 19 | H8 | Read the Device Information service (`180A`) | Maker `Companion`, model `bench`, no serial number; it is not in the advertising |

Tests 3, 4, 6, 7, 8 and 10 decide whether the design stands. If time is short, do those and 16.

**The report that goes back to the app engineer** (redacted): board, core version and the bench number; each
phone's model and iOS version and the role it played (sole owner, bystander); H1 to H9, each as passed,
failed or not measured, with the lines that show it. **No passkeys, no addresses, no names.** Addresses
appear in the serial output: remove them before sharing.

Two things the library does that the tests should show (read from its source, not yet seen on a board):

- It has no switch to refuse pairing. The sketch refuses by dropping the link when the stack asks it to show a
  code while pairing mode is closed (tests 6 and 10).
- When a phone that is already bonded asks to pair again, the library deletes the old bond first. Test 10
  is that case. If it happens, production Bluetooth is blocked until the firmware handles that event itself.

### What this cannot tell us

- **Battery.** Nothing here measures current. That needs a Bluetooth build of the real firmware on a
  development board, with its battery log.
- **The real picture rate.** Test 14 is a stand-in with no screen. The firmware's own stopwatch (serial
  key `P`) in a Bluetooth build is the real measurement.
- **iOS background behaviour.** Reconnecting from an app in the background needs the app.
- **What has and has not run.** Bench 3.2 ran tests 1 to 5, 14 and 15 on a board. What is new in 3.3
  (stopping and starting Bluetooth in one run, the orderly nap, the trail) has only been compiled.
- **Real Secure Connections.** The sketch demands it and prints the key size, but the library's record of a
  link does not say which pairing method the stack used. A sniffer, or the phone's own log, settles that.
