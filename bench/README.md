# Bench sketches

Experiments for **development boards only**. Nothing here is firmware, nothing here is ever published over
the air, and nothing here goes on a unit that is, or will be, a gift.

| Sketch | What it is for |
|---|---|
| [ble_bench](ble_bench/ble_bench.ino) | The Bluetooth questions only a real board and a real phone can answer (integration/BLE_PROTOCOL.md, section 15), before production Bluetooth code is written on either side |

`.github/workflows/bench.yml` compiles every sketch here with the firmware's core and board settings. It
keeps no built file and publishes nothing.

## ble_bench

Serial only: the screen stays dark. No creature, no updates. It speaks none of the proposed message
protocol; whatever a paired phone writes to RX comes back on TX.

**Safe for the board's saved creature.** It never opens the creature's settings (`world`), the storage
area or the saved WiFi network. The Bluetooth stack stores bonds in the settings store; key `x` deletes
them. Flashing the normal firmware back over USB brings the creature back as it was.

**While this sketch is on a board, that board gets no over-the-air updates** and does not run the toy.

### Flash it

1. Arduino IDE, the firmware's settings: ESP32S3 Dev Module, OPI PSRAM, 16M flash, "16M Flash (3MB
   APP/9.9MB FATFS)", USB CDC On Boot enabled, Hardware CDC. ESP32 core 4.0.0.
2. Open `bench/ble_bench/ble_bench.ino`, upload over USB to a development board.
3. Serial monitor at 115200. Press `?` for the keys. Keep the board on USB (on battery alone it will not
   stay on: nothing here holds the power latch).
4. To go back: upload the normal firmware over USB.

### On the phone

Any Bluetooth test app that lists services and can subscribe and write, for example nRF Connect or
LightBlue. The board shows as **Companion bench**. Service `876B0001-…`: Info `…0002` (read), RX `…0003`
(write), TX `…0004` (notify), Gate `…0005` (read, passkey-paired phones only).

Each start prints a random `Run` label. Put it in the phone's notes so the two logs can be matched.

### The tests

Copy the serial output of each into a note. Every line has the time since start in milliseconds.

| # | Question | Do this | Write down |
|---|---|---|---|
| 1 | Memory with Bluetooth off, and the room in the settings store | Power on. Do nothing | The `MEMORY at start` and `STORE at start` lines |
| 2 | Does the stack start, and what does it cost | `b` | `BLUETOOTH started` (which stack), `MEMORY Bluetooth on` |
| 3 | Passkey pairing (A2), by the M2 profile's order | Phone A: connect, read Info (should work with no pairing), then **read Gate (`…0005`)**. The phone should ask for a code; type the `PASSKEY` from the serial monitor. Then subscribe to TX and write anything to RX | Whether Info read without pairing; **whether reading Gate made the phone ask**; the `SECURED` line (encrypted 1, passkey-paired 1, bonded 1); the `GATE read` line; that the write comes back as `ECHO` |
| 3b | Does subscribing alone ask for the code | Forget the board on the phone, `x`. Connect and subscribe to TX first, without reading Gate | Whether the phone asked for a code, and the `TX SUBSCRIBED` line |
| 3c | Pairing mode closed | Forget the board on the phone, `x`, then `p` (closed). Connect and read Gate | `PAIRING REFUSED` and `DROPPED`; no code shown; `l` shows no bonds. Then `p` again |
| 4 | Cost of a bond (A8) | Happens by itself after test 3 | `STORE after pairing … took N` |
| 5 | Packet size (A7) | Happens on connect | `PACKET SIZE (MTU)` for each phone model |
| 6 | A phone that has not paired is refused (A2) | Phone B, never paired: connect, subscribe to TX, press `h` on the board. Then try to write RX and cancel the code prompt | Did phone B get counter values? Was there a `SUBSCRIBED … NOT paired` line? Did the write fail? |
| 7 | The same with only the stack's own rules | `g` (gate off), repeat test 6. Then `t` (TX plain, restarts), `b`, repeat. Then `g` back on and `t` back | Whether an unpaired phone ever receives TX in each of the four combinations |
| 8 | Wrong code | Forget the board on phone A, press `x`. Pair again and type a wrong code | `PAIRING FAILED`; that RX still refuses |
| 9 | Reconnect and recognise (A3) | Phone A paired. Power the board off and on, `b`. Reconnect from the phone | `RECOGNISED a bonded phone`, `encrypted 1` without a new code. Note the board's `address` in the scanner before and after: with a private address it should differ |
| 10 | Speed | Phone A paired and subscribed to TX: `n` | The `BURST` line |
| 11 | Link timing | `c` (asks for 480 to 510 ms, may skip one), wait for `LINK TIMING changed`. Then `C` (30 to 45 ms) | What interval, latency and timeout the iPhone actually grants for each |
| 12 | Naps (A4) | Phone A linked: `s`. Then with no phone linked, advertising on: `s` | `NAP TEST over` line both times. If the board restarts instead, the `Reset reason` on the next start. Did the phone lose the link, and when did it notice |
| 13 | Memory with WiFi and HTTPS at once (A5) | Phone A linked: `w`. Then `e` (Bluetooth off), `w` again | Every `MEMORY` line of both runs, and `LINKED PHONES before … after` |
| 14 | Steady work on the main loop (A6, partly) | `f`. Leave 30 s with Bluetooth off (after `R`), 30 s advertising, 30 s linked, then `n` and `w` while it runs | The `STAND-IN PICTURES` lines for each state |
| 15 | Two phones | Pair phone B as well (test 3). Both connect at once if the stack allows | Whether the second connects while the first is linked; `l` shows two bonds |
| 16 | Stale bond (the iOS trap) | Paired phone A; press `x` on the board only. Reconnect from the phone | What the phone shows, and what the board prints |

Tests 3, 3b, 3c, 6 and 7 decide whether the proposed design stands. If time is short, do 1 to 7, 12 and 13.

Two things the library does that the tests should show (read from its source, not yet seen on a board):

- It has no switch to refuse pairing. The sketch refuses by dropping the link when the stack asks it to show a
  code while pairing mode is closed (3c).
- When a phone that is already bonded asks to pair again, the library deletes the old bond first. So after
  "Forget This Device" on the phone, reconnecting removes the board's bond even with pairing mode closed.
  Check with `l` after test 16's reverse: forget on the phone only, reconnect, `l`.

### What this cannot tell us

- **Battery.** Nothing here measures current. That needs a Bluetooth build of the real firmware on a
  development board, with its battery log.
- **The real picture rate.** Test 14 is a stand-in with no screen. The firmware's own stopwatch (serial
  key `P`) in a Bluetooth build is the real measurement.
- **iOS background behaviour.** Reconnecting from an app in the background needs the app.
- **This sketch has only been compiled.** It has not run on a board. Expect a wrinkle or two on first
  contact; the serial output will say where.
