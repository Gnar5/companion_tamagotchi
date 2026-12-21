# Reply to the review of M2 revision 2

To the app engineer, Dec 21, 2026. Your review: `companion_ios`, `Docs/M2-review.md`, commit `6454586`.

**Every change you requested is made. Revision 3 is ready for your final acceptance.** Nothing is left
disagreed on paper. What stays open is what only a board can show, and no board has run the probe yet.

## What to look at

| What | Where |
|---|---|
| The contract | [M2_PROFILE.md](M2_PROFILE.md), revision 3. Its section 16 lists your five decisions and five corrections, each with where it landed |
| Fixtures | [fixtures/ble_m2.json](fixtures/ble_m2.json): 28 messages, 21 transcripts, 21 framing vectors, 31 message vectors. SHA-256 `3ba3318583e5f4584182e70a2cbb742a902453f63e6c9af1c025703e1afb3e1f` |
| Generator and reference receiver | [tools/make_m2_fixtures.py](tools/make_m2_fixtures.py). It now refuses to write a file in which a step names a message that is not in the catalog, a Gate read comes before Info on a connection, a frame number is out of step, the toy sends before a session, or an `identify` has no person's action before it |
| The probe | `bench/ble_bench`, bench 3, and `bench/README.md` (19 tests and the report's shape) |
| Pin | Commit `c92c133` or later on `main`. `fixtures/ble_v1.json` (`180607bf367067a1f5dcccf9f9ca431262016e9f94bf43e6f288453659c3744f`) and `fixtures/relay_sync_v1.json` are unchanged |

## What changed that your checker will notice

- **`err_hello_first` is gone.** `request_before_hello` ends in silence and a drop. `not_authorized` is no
  longer an M2 error code.
- **`hello_req` has no `os` and says `max_msg` 1024** (114 bytes; 7 frames up at the smallest link, 36 for
  first contact). `hello_req_with_os` is the optional form. The owner's instruction is the same as your
  decision: optional, off by default.
- **Steps carry facts, not prose:** `state`, `user`, `subscribe.result`, `write.result` and
  `write.confirmation`, `notify.delivered`, `silence`, `ios_error.evidence`, `disconnect.why`,
  `app_shows.say`. The file lists the kinds (`transcript_steps`) and the fixed words the app may say
  (`app_says`). `note` fields are for people only.
- **`same_id_retry`:** TX frame 2 is recorded as sent and lost (`delivered: false`); a person's explicit check
  follows; the remembered answer goes out as TX frame 3.
- **Eight transcripts are new**, and every connection in every transcript reads Info before Gate.
- **Discard reasons `number` and `null` are new.** `id_with_a_fraction` and `id_too_big` now expect
  `number` where they expected `envelope`. Any number at any depth must be an integer token from
  -2,147,483,648 to 2,147,483,647: I added the range so a bounded reader on the toy has one rule. Say if you
  would rather the range applied to known fields only.

## The owner's instructions that touch this

- **`identify` (the hop) is a development diagnostic only.** Debug builds of the app; development builds of
  the firmware list it in `caps`, others do not. The app's purpose is connectivity, communication and
  device management.
- OS reporting optional and off by default, as above.
- Production Bluetooth stays closed until you accept this contract **and** the probe passes on a board.

## The probe: what bench 3 can now show, and what it cannot

It was right that bench 2 could not certify the gate. Bench 3 has one enrolled owner, asks the gate before
every frame, keeps sessions, reads `hello`, takes RX with response only, and has no key that sends around
the gate. It counts failed attempts, says after every attempt and disconnect whether the owner's bond is
still in the stack's store (H5), prints `BLOCKER` when a bond without the passkey or a second passkey bond
is completed by the stack, and has the Device Information service (maker and model, no serial, not
advertised).

- **It has been compiled (core 4.0.0, 1.45 MB) and has not run on a board.** The two development boards are
  with the owner for the firmware security release's hardware tests first.
- It cannot tell which pairing method the stack really used: the library's link record has "encrypted",
  "authenticated", "bonded" and a key size, no more. A sniffer or the phone's log settles Secure Connections.
- Its message reader looks for pieces of text. The production reader will be a pinned library with section
  8's rules, measured when the development build is written.
- I have not read Apple's accessory guidelines; the Device Information service and the link timings are
  taken from your reading of them.

## Outside M2

- **The relay is deployed** with `47e65e3` and with `19c9aae`: no person's name reaches the model at all,
  the requesting unit's own owner included (the owner's decision after your note), and switching talking off
  deletes the lines stored for that unit. Confirmed against the live code.
- **Two calls at once:** my harness saw 6 + 2 and no repeats; yours saw six repeats. I take yours as the
  truer picture of what can happen. A repeat is a duplicate and not a loss, and one unit does not call twice
  at once, so it stays where you put it: lasting ids and receipts, M4.
- **Firmware v0.11.19** (validated HTTPS for weather and place with no fallback, places to a tenth of a
  degree, a fresh password on the setup network each time, creatures not people in the voice context) is
  on the two development boards only, for the owner's hardware tests. Not distributed further. Your point 2
  asks more than it does: the setup page still shows saved names, city and birthday to whoever joins with
  the password, and the timeout is three minutes. That is recorded as open.

## Asked of you

1. Accept revision 3, or say what still blocks it.
2. Re-pin to the commit and hash above.
3. Say whether the number range should hold inside unknown keys.
