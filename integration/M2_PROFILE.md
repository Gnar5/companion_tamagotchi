# Companion Link: the M2 profile (first contact)

**Status: proposed, revision 2, Dec 21, 2026, for the app engineer's review. Not agreed. Not implemented.**
No production Bluetooth code is written on either side until both sides have agreed this page and its
fixtures. The full protocol (`BLE_PROTOCOL.md`, Link 1.0) stays proposed; where the two differ, **this page
is the contract for M2**.

It reconciles the first draft (commit `dd927b1`) with the app engineer's review
(`companion_ios`, `Docs/For-Claude.md` and `Docs/M0-integration-review.md`) and the owner's decisions of
Dec 21. Section 15 lists every requested change and what became of it. Section 16 lists what is still not
agreed.

Fixtures: `fixtures/ble_m2.json`, built and checked by `tools/make_m2_fixtures.py`: 27 messages, 13 ordered
transcripts, 21 framing vectors, 19 message vectors. `fixtures/ble_v1.json` is unchanged, so its hash still
matches the app's pin.

## 1. What M2 is

Discover a toy, pair with a six-digit code, check who it is and how its battery is, make it hop once, let
it nap, and find it again after it wakes. Nothing else.

| In M2 | Not in M2 |
|---|---|
| Info, Gate, `hello`, `status.get`, `identify`, the `sleep` hint | The relay in any form, WiFi setup, time, weather, updates, grants, backups, diagnostics over the link |
| One owner phone per toy | A second phone, guests, parental roles (roadmap) |
| iOS 18 or later, plain Core Bluetooth | AccessorySetupKit (to be compared separately) |
| A toy that is already set up | Setting a toy up from the app (M3) |

Decided by the owner, Dec 21: iOS 18 minimum; Core Bluetooth first; compact JSON; six-digit passkey; one
owner phone for the first release. Several phones, parental controls, and one phone managing several toys
stay on the roadmap. One phone managing several toys needs nothing from the toy: each toy is its own link
and its own session.

## 2. The service

| What | UUID | Properties | Who may use it |
|---|---|---|---|
| Service | `876B0001-2353-428A-87E6-5A76983E7BBB` | | |
| Info | `876B0002-…` | Read | Anyone who connects |
| RX (app to toy) | `876B0003-…` | Write (with response). **No Write Without Response in M2** | A link encrypted by a passkey bond. Otherwise ATT error 0x05 |
| TX (toy to app) | `876B0004-…` | Notify | See "TX" below |
| **Gate** (new) | `876B0005-…` | Read | A link encrypted by a passkey bond. Otherwise ATT error 0x05 |

**Gate** is two bytes, `01 00` (format 1, one reserved byte). It carries no information. It exists so the
app has one protected thing to read: on a phone that has not paired, that read is what makes iOS show its
passkey sheet; on a phone that has, it succeeds silently and proves the link is protected before anything
else is sent.

**TX.** The Bluetooth library in ESP32 core 4.0.0 gives a notify-only value no permission of its own, and
the switch a phone writes to subscribe is managed by the stack (read from the library's source and notes;
section 14, H2). So the profile does not rest on that switch being protected:

- **The toy sends on TX only to a link that is encrypted by a passkey bond, has subscribed, and has sent
  `hello`.** To any other link it sends nothing, whatever that link has subscribed to.
- If the stack can also refuse the subscription itself, it will be set to. The bench sketch finds out.
- The app subscribes after reading Gate and waits for the subscription to be confirmed before it writes.

## 3. Info

16 bytes, layout as in `BLE_PROTOCOL.md` section 3. For M2:

- Bytes 12 and 13 (largest message the toy accepts) are **256**.
- **The unit ID (bytes 4 to 6) is zeros whenever pairing mode is closed, on every link, encrypted or not.**
  Info is one value for everybody. After pairing, `hello` gives the unit.
- Flags: 1 set up, 2 pairing mode open, 4 a phone is bonded, 8 a WiFi network is saved, 16 installing an
  update.

| Example | Hex |
|---|---|
| Pairing mode open, set up, WiFi saved, nobody bonded | `010101000a1b2c000d000b0100010000` |
| Bonded and awake, pairing closed | `01010100000000000d000d0100010000` |

The app reads Info before anything protected and stops there if no protocol major is shared.

## 4. What the toy advertises

| State | Advertises | Name | Interval |
|---|---|---|---|
| Never paired, or not set up | **No** | | |
| Pairing mode open (2 minutes, opened on the toy) | Yes | `Companion 0A1B2C` | 20 ms for 30 s, then about 152.5 ms |
| Awake, bonded, no phone linked | Yes, **to anyone in range** | `Companion` | about 152.5 ms for 30 s after waking, then about 1022.5 ms |
| Linked to its phone | No | | |
| Napping, asleep, or off | **No** | | |

- Advertising packet: flags and the 128-bit service UUID. Scan response: the name.
- A bonded, awake toy can be seen and connected to by any phone nearby. What such a phone gets is in the
  `unpaired_bystander` transcript: Info with the unit zeroed, and a drop after five seconds.
- The address is meant to be a private one that changes (H3). If the stack cannot do that, an awake toy can
  be followed by its fixed address, and the owner is told so plainly.

## 5. Pairing

**Opening it.** On the toy: Menu, the cog, **Phone**. Only on a toy that is set up and has no bonded phone.
If a phone is bonded, that menu offers **Remove phone** instead (with a confirmation), and pairing can be
opened once it is removed. So a second phone is never added in M2.

**The app's order** (transcript `first_contact`):

1. Scan for the service UUID. Match the last six characters of the name to what the toy shows.
2. Connect. Discover the service.
3. Read **Info**. No shared major: stop, say "update the app", disconnect. No code is ever asked for.
4. Read **Gate**. iOS shows its passkey sheet; the toy shows six digits (leading zeros kept).
5. When that read succeeds, subscribe to **TX** and wait for confirmation.
6. Write `hello` (id 1). Check `role` is `owner` and `unit` is the toy in hand.
7. `status.get`. Then `identify` only when a person asks.

On later connections the same order runs with no sheet: iOS encrypts from the bond and the Gate read just
succeeds.

**The toy's rules:**

- LE Secure Connections, passkey entry, bonding. The toy is display-only. Six fresh random digits for each
  try. No fixed code, no "Just Works", no legacy pairing.
- **A code is shown only while pairing mode is open.** If a phone asks to pair at any other time, no code is
  shown and the link is dropped.
- **Only a bond made with the code is kept.** A bond made any other way is deleted the moment it completes,
  and the link dropped.
- Pairing mode closes the moment a phone pairs. That phone is the owner.
- A failed try (wrong digits, cancelled, or the 30 seconds Bluetooth allows ran out; the toy's stack reports
  all three alike) drops the link and counts one. Pairing stays open with new digits. After **three**
  failed tries it closes and cannot be opened again for **five minutes**.
- Outside pairing mode, a link that is not protected within **5 seconds** of connecting is dropped.
- A protected link that has not sent `hello` within **15 seconds** is dropped.

**Removing the phone.** On the toy, with no phone needed: Menu, the cog, Phone, Remove phone, confirm. The
bond is deleted, any link dropped, and the toy stops advertising. The iPhone still holds its half
(`stale_bond_toy_forgot`): the app detects iOS's "peer removed pairing information" error, stops retrying,
and walks the owner through Settings, Bluetooth, Forget This Device.

## 6. Sessions

- **One connection is one session.** `hello` is its first request and always has id 1. Nothing from an
  earlier connection carries over: not request ids, not half-received messages, not answers still owed.
- **When the link drops, every request in flight is over.** The app does not wait for old answers after
  reconnecting. It sends `hello` and reads status afresh.
- **A link handed back by iOS already connected** (state restoration): the app disconnects and connects
  again before sending anything. That is the M2 rule; a restart inside a live link can be added later.
- **Request ids** are whole numbers from 1 to 2,147,483,647, each higher than the one before, counted
  separately in each direction. In M2 only the app sends requests, one at a time.
- **The toy remembers its last answer.** The same id with the same contents again gets that same answer,
  without the request being carried out twice. The same id with different contents: `bad_request`, why
  `id_reused`. A lower id: `bad_request`, why `id_order`.
- **`identify` is never repeated by the app on its own.** If its answer does not come, the app may ask
  again with the *same id* on the same connection. If the connection dropped, the app says it could not
  confirm, and only a person's new tap sends another. One tap, one hop.
- **An answer with id 0** means the toy could not tell which request failed (broken frames, not JSON). The
  app treats its one outstanding request as failed.
- The toy says nothing on TX that was not asked for, except the `sleep` hint, and never before `hello`.

## 7. Frames

Each write to RX and each notification on TX is one frame: `msg_id`, `index`, `count`, then at least one
byte of the message.

| | App to toy | Toy to app |
|---|---|---|
| Carried by | Write With Response, one at a time: the next frame goes after the write is confirmed | Notifications |
| Largest frame | the smaller of the phone's two write limits, and never over 253 bytes | the link's ATT payload (MTU minus 3), and never over 253 |
| Largest message | **256 bytes** (Info, and `hello`'s `max_msg`) | **1,024 bytes**. The app must accept that much and says so in `hello` |
| `msg_id` | starts at 0 on each connection, plus one per message, 255 is followed by 0 | the same, counted separately |

Frames may be shorter than the link allows. At the smallest link (20 bytes a frame) `hello` is 8 frames up
and 11 down.

**Putting a message together** (the reference receiver in `tools/make_m2_fixtures.py` is these rules):

1. A message begins only with index 0.
2. Each next frame has the same `msg_id`, the same `count`, and the next index.
3. Index 0 with a *different* `msg_id` while a message is incomplete: the old part is dropped silently and
   the new message begins.
4. Anything else (a gap, a repeat, a changed count, a changed `msg_id` mid-message, index not below count,
   count 0, fewer than 4 bytes, over 253 bytes, more message than the limit) throws away the whole message.
5. 5 seconds of silence inside a message throws away the part held.
6. Bytes are joined first and decoded as UTF-8 afterwards, so a letter may be split across frames.
7. A disconnect throws away everything.

When the **toy** throws a message away it answers once with id 0 (`bad_request` why `frame`, or
`too_large`). When the **app** does, it says nothing: it lets its request time out and asks again with the
same id.

Notifications can be lost even on a working link. Nothing in M2 depends on one arriving: a missing answer
is asked for again, a missing hint changes only what the app displays.

## 8. Messages

Compact UTF-8 JSON, one object per message.

- **Compared by value.** Key order, spacing and how a number is written are free. The fixtures give bytes
  for framing tests only.
- **The same key twice in one object is refused** (`bad_request` why `json`), at any depth.
- Unknown keys are ignored. Unknown events are dropped. An unknown `op` answers `unknown_op`.
- Every number in M2 is a whole number. There are no decimals and no `null`.
- A key that is absent means "not said". An empty string means "none" (an unnamed creature is `"name":""`).
- An unknown value where a fixed list is expected (a creature kind from a later firmware) is shown as
  "unknown", never as an error.
- Text from the toy is plain ASCII: a creature's name is at most 12 characters.

Envelope:

```
request   {"t":"req","id":2,"op":"status.get"}            "a":{...} when the op takes arguments
answer    {"t":"res","id":2,"ok":true,"r":{...}}     or, refused:
          {"t":"res","id":4,"ok":false,"err":{"code":"busy","msg":"just did","retry_ms":4000}}
hint      {"t":"evt","seq":1,"ev":"sleep","d":{"why":"nap"}}
```

`msg` is for logs and is never shown to an owner. `why` narrows a code. `seq` counts the toy's hints from 1
on each connection.

### `hello` (130 bytes up, 184 down)

```
{"t":"req","id":1,"op":"hello","a":{"proto":[1,1],"app":"0.1.0","os":"iOS 18.2","app_id":"EBESExQVFhcYGRobHB0eHw","max_msg":4096}}
{"t":"res","id":1,"ok":true,"r":{"proto":1,"minor":0,"fw":"0.13.0","unit":"0A1B2C","caps":["status","identify"],"max_msg":256,"role":"owner","boot":71,"now":1798000000,"time_ok":true}}
```

| Field | Meaning |
|---|---|
| `a.proto` | the lowest and highest major the app speaks |
| `a.app`, `a.os` | for the toy's log only. At most 16 and 24 characters |
| `a.app_id` | a random label made by the app for this toy, at most 24 characters. **A label, not proof of anything.** The toy does not store it in M2 |
| `a.max_msg` | the largest message the app accepts. At least 1024 |
| `r.proto`, `r.minor` | the major both will use, and the toy's minor |
| `r.unit` | the six characters on the toy's profile card. The app stops if this is not the toy it expected |
| `r.caps` | in M2 exactly `status` and `identify`. Anything else is asked for by capability name, never by firmware version |
| `r.max_msg` | the largest message the toy accepts: 256 |
| `r.role` | `owner`. The role belongs to the bond, not to `app_id` |
| `r.boot` | goes up by one each time the toy restarts. If it changed since last time, the app forgets what it held from before |
| `r.now`, `r.time_ok` | the toy's clock in seconds since 1970, and whether the toy trusts it. `now` is 0 when it does not. For display and logs; the phone's own clock dates what the phone sees |

Any request before `hello` has been answered: `not_authorized`, why `hello_first`. A second, different
`hello` on the same connection: `bad_request`, why `session_open`.

### `status.get` (36 bytes up, 167 down)

```
{"t":"res","id":2,"ok":true,"r":{"unit":"0A1B2C","fw":"0.13.0","pet":{"kind":"kitten","pal":0,"name":"Biscuit","level":5,"asleep":false},"bat":{"pct":80,"chg":false}}}
```

| Field | Meaning |
|---|---|
| `unit`, `fw` | must equal `hello`'s. If not, the app stops |
| `pet.kind` | `dinosaur`, `sasquatch`, `axolotl` or `kitten` |
| `pet.pal` | which of its five color sets, 0 to 4 (names and colors: `assets/manifest.json`) |
| `pet.name` | may be empty |
| `pet.level` | 1 to 20 |
| `pet.asleep` | the creature is asleep in its house (night). The toy is awake or it could not answer |
| `bat.pct` | an estimate from the battery's voltage in steps of 10, or **-1 for "cannot tell"**. Show -1 as unavailable |
| `bat.chg` | on its charger. Show "charging" instead of a number |

Sampled when asked. The app stamps it with its own clock. No owner's name, needs, experience points or
network details in M2.

### `identify` (34 bytes up)

```
{"t":"req","id":3,"op":"identify"}
{"t":"res","id":3,"ok":true,"r":{"hop":true}}
```

A phone mark shows on the toy for three seconds, and the creature hops once if it can (`hop` false when it
is asleep indoors or a card is open: the mark still shows). The answer is sent when the hop starts. At most
one every five seconds; sooner gets `busy` with `retry_ms`.

### The `sleep` hint

`{"t":"evt","seq":1,"ev":"sleep","d":{"why":"nap"}}`, `why` is `nap`, `bedtime` or `off`. Sent just before
the toy drops the link; about 200 ms later it does. **It is a hint.** The app shows "napping" only if the
hint arrived on that connection. A drop without it is shown as out of contact, cause unknown
(`missed_sleep_hint`).

### Errors in M2

| Code | `why` | When |
|---|---|---|
| `bad_request` | `frame`, `json`, `id_reused`, `id_order`, `session_open` | as above. `frame` and `json` come with id 0 |
| `too_large` | | more than 256 bytes of message. id 0, with `max` |
| `unknown_op` | | an op outside M2 |
| `unsupported_version` | | no shared major, with `min` and `max` |
| `not_authorized` | `hello_first` | a request before `hello` |
| `busy` | | `identify` too soon, with `retry_ms` |
| `internal` | | a fault on the toy |

## 9. Deadlines

| What | How long | Who enforces |
|---|---|---|
| Pairing mode open | 2 minutes | toy |
| Typing the code | 30 seconds (Bluetooth's own limit) | both stacks |
| Unprotected link outside pairing mode | 5 seconds, then dropped | toy |
| Protected link with no `hello` | 15 seconds, then dropped | toy |
| Silence inside a message | 5 seconds, then the part is dropped | receiver |
| An answer | 5 seconds from the app's last frame being confirmed. The app arms this before its first write, since an answer can arrive before the write's confirmation | app |
| Between two `identify` | 5 seconds | toy |
| Hint to drop | about 200 ms | toy |

These are separate clocks. The two-minute window is not a request timer.

## 10. Link timing

Asked for by the toy; the phone decides. Values from the app engineer's reading of Apple's accessory
guidelines (R32 Update 2, section 57.6), which the firmware side has not read. Each is logged as granted.

| When | Interval | May skip | Timeout | In controller units |
|---|---|---|---|---|
| Messages flowing | 30 to 45 ms | 0 | 6 s | 24 / 36 / 0 / 600 |
| After 5 quiet seconds | 480 to 510 ms | 1 | 6 s | 384 / 408 / 1 / 600 |

## 11. What the app may say

| What happened | What it may show |
|---|---|
| The `sleep` hint arrived, then the link dropped | Napping, asleep or switched off, as the hint said |
| The link dropped with no hint | Out of contact. Not "napping" |
| Connected and `hello` answered | Awake and near |
| Never: | "Connected" for a toy it has merely paired with |

The app cannot wake a toy. Nothing it sends reaches one that is napping.

## 12. The toy's serial markers

So the phone's exported log and the board's can be laid side by side. One line each, no names, no
addresses, no codes:

```
LINK <ms since start> <event> key=value ...
```

`run=<4 hex>` (a random label per start, on the first line), `wake`, `nap why=`, `adv on|off itv=`,
`pair open|close why=`, `conn h=`, `sec h= enc= auth= bond=`, `mtu h= v=`, `params h= itv= lat= to=`,
`sub h= on=`, `hello h= role=`, `req h= id= op=`, `res h= id= ok= code=`, `evt ev= why=`,
`drop h= why=`, `disc h= reason=`, `heap free= low=`, `frame avg_ms= max_ms=`.

The bench sketch prints the same facts in words (it has no screen, so it also prints the code).

## 13. Order of work

1. **Now:** the app builds against these fixtures with a simulated toy. The firmware side runs
   `bench/ble_bench` on a development board with each test phone, one at a time, each as the only owner and
   as the unpaired bystander. That measures assumptions A1 to A8.
2. **Then:** a development build of the real firmware with this profile, on a development board with a
   cable. A1 to A8 are measured again there; reconnect time (A9) is measured for the first time.
3. Gift units get none of it until the owner says a version is proven.

## 14. What only hardware settles

| # | Question | If the answer is bad |
|---|---|---|
| H1 | Does reading Gate bring up the iOS passkey sheet, and is the bond that results "authenticated" on the toy | Try the subscription as the trigger; then a protected write. The profile is revised before code |
| H2 | Can an unpaired phone subscribe to TX, and does it ever receive anything | Subscribing is harmless if nothing is sent. Receiving anything is a blocker |
| H3 | Does the address change, and does the bonded phone still reconnect | Fixed address, and the owner is told |
| H4 | Does the stack let pairing complete with no code ("Just Works") against a phone that claims no keyboard, and is that bond deleted in time | A blocker until the toy can refuse it outright |
| H5 | The library deletes a bond when the phone it belongs to asks to pair again, even with pairing closed (read in its source). Confirm, and decide whether that is acceptable | If not: the firmware takes over that event from the library |
| H6 | Memory, picture rate, packet size, bond size, naps (A4 to A8) | As in `CONNECTIVITY_ARCHITECTURE.md` section 9 |
| H7 | Reconnect time after a wake at the advertising intervals in section 4 | Advertise faster for longer, at a battery cost that then has to be measured |
| H8 | Does this service need the standard Device Information service or other fixed pieces to satisfy Apple's guidelines (their section 57.12) | Add them |

Already settled by reading core 4.0.0 and its build log, with no hardware: the stack is NimBLE; passkey
pairing with LE Secure Connections is offered; at most 3 bonds and 3 links; preferred MTU 256; no Bluetooth
sleep and no power management are compiled in, so **a link cannot survive a nap** with the stock core.

## 15. The review's requests, and what became of them

| Requested | Outcome |
|---|---|
| Keep Link 1.0 proposed; agree an M2-only profile | **Done.** This page |
| Keep Info's unit zero outside pairing even when encrypted; `hello` for identity | **Agreed.** Section 3. The first draft's fixture note ("until the link is encrypted") was wrong |
| Coherent first-contact transcripts; say that the 1.0 samples are independent | **Done.** One made-up toy throughout `ble_m2.json`; every transcript is ordered and byte-exact. The 1.0 samples are independent examples, not a session (now said in `TEST_FIXTURES.md`) |
| An open, incompatible example; "connect and read Info", not "advertised flag" | **Done.** `incompatible_pairing_open`, `incompatible_firmware` |
| Distinguish never-bonded silence from a bonded awake toy visible to anyone | **Done.** Section 4, `unpaired_bystander` |
| Close pairing on success; refuse a second owner | **Agreed.** Section 5 |
| `caps:["status","identify"]`; a full M2 sequence through a nap | **Done.** `hello_res`, `nap_and_return` |
| Reserve id 0 for errors that cannot be matched; define id rollover | **Done.** Sections 6 and 8. Ids do not roll over: 2,147,483,647 is out of reach in one session |
| Do not auto-retry actions; cache identical requests; reject the same id with different content | **Agreed.** Section 6. The toy remembers one answer, not four |
| Events are hints; end old requests at disconnect; vectors for overflow, partial, out-of-order, count change, wrap, duplicate, deadline | **Agreed and done.** Sections 6, 7, 8; 21 framing and 19 message vectors |
| Restored link: restart explicitly or reconnect | **Reconnect**, for M2. Section 6 |
| Protected RX and TX subscription with ATT 0x05; gate outgoing TX; test the real sheet; no Just Works | **Mostly agreed.** RX and Gate are protected by the stack. TX is protected by the toy's own gate, and by the stack too if it can (section 2). See section 16, item 1 |
| If the subscription cannot drive the sheet, propose a protected probe read | **Proposed now**, as Gate, rather than after a failed test |
| Do not send `hello` blindly | **Agreed.** Gate first |
| Directional frame limits and caps | **Done.** Section 7: fixed caps, no negotiation |
| Omit Write Without Response in M2 | **Agreed** |
| Separate deadlines for the pairing window, frames, and answers; arm the answer timer before the first write | **Agreed.** Section 9 |
| Link timing 30 to 45 ms and 480 to 510 ms; advertising 20 ms, 152.5 ms, 1022.5 ms | **Adopted, with one change:** ordinary wakes start at 152.5 ms, not 20 ms. Section 16, item 3 |
| M2 status: minimal, consistent with `hello`, -1 as unavailable | **Done.** Section 8 |
| Stale bonds: detect, stop, guide | **Agreed.** Sections 5 and 14, two transcripts |
| A disposable security probe first; each phone as sole owner, separately; never weaken security for a second test phone | **Agreed and built:** `bench/ble_bench` (compiled, not yet run) |
| Board markers to match the app's exported log | **Done.** Section 12 |
| One owner only | **Decided by the owner** |
| JSON on the toy: a pinned, bounded library, not the sketch's hand-written reader | **Agreed in principle.** Chosen and measured when the development build is written; M2's limits (256 bytes in, no decimals, no `null`) are set so the choice stays open |

## 16. Not agreed yet

1. **"Require a protected subscription."** I cannot promise it: in this library the subscribe switch is the
   stack's and a notify-only value has no permission. What I can promise, and have written, is that nothing
   is ever sent on TX to a link that is not passkey-bonded. If the review needs the subscription itself
   refused, that depends on bench result H2.
2. **"Paired before setup" transcript.** Not provided. In M2 a toy that is not set up cannot open pairing
   and does not advertise, so the case does not exist. It arrives with M3, when the app can do the setup.
3. **Fast advertising on every wake.** A keychain toy wakes many times a day, mostly with no phone
   waiting. 20 ms advertising for 30 seconds on each wake is a battery cost I will not take before it is
   measured. Pairing mode, which a person opens on purpose, gets the fast rate.
4. **Cancel is not told apart from a wrong code.** The library reports only success or failure, so a
   cancelled sheet counts toward the three tries. Telling them apart means handling the stack's events
   directly. Open to doing that if the review thinks the lockout is too harsh.
5. **`a.os` in `hello`.** Kept, for the board's log. Say if the app would rather not send it.

Outside M2, and not answered here: everything the review lists for M3, M4 and M6 (verified enrollment and
new relay credentials, per-message ids and receipts, grants and revocation, backups, weather and location,
the family-release and privacy gates). Those are accepted as open issues against `RELAY_API.md` part 2,
`CONNECTIVITY_ARCHITECTURE.md` and `DATA_MODEL.md` and are listed in `DEVELOPMENT_HANDOFF.md` section 10.
None of them is built.
