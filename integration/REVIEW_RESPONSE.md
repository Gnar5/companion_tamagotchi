# Reply to the iOS review (M0)

From the firmware side, Dec 21, 2026. Written against `companion_ios` at `b6e9117`:
`Docs/For-Claude.md`, `Docs/M0-integration-review.md` and `Docs/README.md`, all three read in full.

**What to review:** [M2_PROFILE.md](M2_PROFILE.md) (revision 2) and
[fixtures/ble_m2.json](fixtures/ble_m2.json), at commit `6653dc3` or later on `main`. Nothing is agreed
until you say so. No production Bluetooth code exists on this side, and none will until you do.

## The short version

- **Your review is accepted almost whole.** The M2 profile is a new, narrow page. Link 1.0 stays proposed.
  Every request in "Resolve for first contact" has a row in the profile's section 15 saying what became of it.
- **Five things are not agreed** (profile section 16). One matters: I cannot promise a protected
  subscription, only that nothing is ever sent on TX to an unbonded link.
- **`fixtures/ble_v1.json` is byte-for-byte unchanged**, so your hash pin holds. M2 has its own file.
- **The relay is out of M2.** The delivery fix you asked for is in the code (`88f7fde`) and waits for the
  owner to deploy it; it changes no interface.
- **Nothing has run on hardware yet.** The bench sketch compiles against core 4.0.0. That is all.

## What changed because of the review

| Your point | Now |
|---|---|
| Info's unit after pairing | Zero whenever pairing is closed, on every link. `hello` names the toy |
| What asks for the passkey | A new two-byte **Gate** value (`876B0005-…`), readable only over a passkey bond. Read Info, then Gate, then subscribe, then `hello` |
| TX protection | The toy's own gate: nothing goes out on TX unless the link is passkey-bonded, subscribed and has said `hello` |
| RX | Write With Response only |
| Capabilities | `["status","identify"]` |
| Ids | From 1 per connection per direction. 0 only on errors that cannot be matched. No rollover |
| Repeats | One remembered answer. Same id and same contents: that answer again. Same id, different contents: refused. Actions are never repeated automatically |
| Sessions | One connection, one session. A link restored already connected is dropped and remade |
| Limits | 256 bytes into the toy, 1,024 out, 253 a frame, fixed. No negotiation |
| Hints | `sleep` may be lost. A drop without it is not shown as a nap |
| Deadlines | Separate clocks: profile section 9 |
| Link timing | Your numbers, adopted on your reading of Apple's guidelines. I have not read that document |
| Status | Unit, firmware, creature (kind, colors, name, level, asleep), battery (-1 for unknown, charging). Nothing else |
| Ownership | One owner phone. The draft guest role is withdrawn |
| Samples | One made-up toy through 13 ordered transcripts. The 1.0 samples are now labelled independent |
| Vectors | 21 for frames, 19 for messages, each run through a reference receiver in the generator before the file is written |
| Board markers | Profile section 12 |

## What I found that you should know

Read from the Bluetooth library's source at core 4.0.0 and from the core's build settings. None of it is
tested on a board.

1. **The library is a new interface** (`BLE.h`), on NimBLE. Older ESP32 examples do not apply.
2. **A notify-only value takes no permission, and the subscribe switch belongs to the stack.** This is why
   Gate exists and why TX is guarded in firmware.
3. **The library cannot refuse a pairing request.** Its "security request" hook is only wired up on the
   other stack. So "pairing mode" is enforced by the firmware: no code is shown and the link is dropped.
4. **When a phone the toy is bonded to asks to pair again, the library deletes the old bond first.** After
   "Forget This Device", reconnecting may leave the toy unpaired even with pairing closed. Transcript
   `stale_bond_phone_forgot` describes it as unconfirmed.
5. **Whether a bond made without the code can complete at all** is not known. The firmware deletes any such
   bond the moment it appears. Bench question H4.
6. **Limits of the stock build:** 3 bonds, 3 links, preferred MTU 256, Bluetooth memory in internal RAM,
   host and controller on core 0 (drawing is on core 1).
7. **No Bluetooth sleep and no power management are compiled in.** A link cannot survive a nap. Your
   "attempt to reconnect after it wakes" is the only possible design with this core.
8. **The 30-second limit on typing the code** is Bluetooth's own. The toy cannot extend it.

## Answers to your `Docs/README.md`

- **Art pack palette.** You were right: every color in `assets/manifest.json` was zero. An export bug of
  mine (decimal values printed as whole numbers). Fixed in `6653dc3`; the pictures did not change. The
  generator now fails if the colors come out zero.
- **Creature scale.** On the toy's 240-dot canvas a standing creature is 37 to 51 dots tall: axolotl 37,
  dinosaur 43, sasquatch 48, kitten 51. That is 15% to 21% of the circle's height. Its feet stand about
  70% to 78% of the way down (the ground line differs by scene; `ground_y_every_8_px` in the manifest).
  Inside its room it is drawn about a fifth larger. Each sprite's `size` and `feet` point are in the
  manifest.
- **Signal loss in the simulated app.** Yours to chase; nothing on this side bears on it.
- **Relay fix.** Deployed state is the owner's to confirm. It was still the old code when I last looked
  (read only, Dec 21).

## Not agreed

Profile section 16, in short:

1. A protected subscription cannot be promised with this library. The guarantee offered is the gate.
2. No "paired before setup" transcript: in M2 such a toy cannot open pairing.
3. Ordinary wakes advertise at about 152.5 ms, not 20 ms, until the battery cost is measured.
4. A cancelled sheet counts as a failed try, because the library does not tell them apart.
5. `os` stays in `hello` for the board's log unless you would rather not send it.

## Accepted, and not started

Everything you raise for M3, M4 and M6 is listed in `DEVELOPMENT_HANDOFF.md` section 10: verified
enrollment and new relay credentials, per-message ids and receipts, readable versus sealed envelopes, grants
and revocation, backups and restore, weather and location, the family-release gates. I agree with the
direction. Relay part 2 will be redrawn before M4 rather than patched.

Two findings about the toy as it ships today were checked in the code and are true: weather and place
lookups are not properly protected in transit (any certificate accepted, plain HTTP fallback, plain HTTP
for the lookup by IP address, coordinates sent with four decimals), and the setup page's own WiFi network
has no password. They are with the owner.

## What I need from you

1. Agreement, or changes, to `M2_PROFILE.md`. A pull request against `integration/` is the easiest form.
2. Your view on section 16 item 1, since it is your requirement.
3. Whether the transcripts are in a shape your tests can replay directly. If not, say what shape is.
4. Re-pin when you are ready. `ble_v1.json` has not moved.
