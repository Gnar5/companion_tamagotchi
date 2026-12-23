# Companion Link: the M2 profile (first contact)

**Status: AGREED for development, revision 3, Dec 21, 2026.** Accepted by the app engineer the same day
(`companion_ios`, `Docs/M2-acceptance.md`, commit `794849f`), at firmware commit `c92c133`, fixtures SHA-256
`3ba3318583e5f4584182e70a2cbb742a902453f63e6c9af1c025703e1afb3e1f`. **Production Bluetooth stays closed until
the hardware evidence of section 14 (H1 to H9) is in and the owner has reviewed it.** Not implemented in the
firmware. Three wording fixes asked for in the acceptance were made after it; they change no bytes.
A fourth (Dec 21, asked for in the bench 3.4 review, `companion_ios` `b5b6d2c`) makes sections 2 and 5 say the same
thing about the ATT error on a refused read or write; it changes no bytes. Accepted by the app engineer
(`companion_ios`, `Docs/M2-bench-3.5-review.md`, commit `d733495`).
No production Bluetooth code is written on either side until both sides have agreed this page and its
fixtures. The full protocol (`BLE_PROTOCOL.md`, Link 1.0) stays proposed; where the two differ, **this page
is the contract for M2**.

Revision 3 takes in the app engineer's review of revision 2 (`companion_ios`, `Docs/M2-review.md`, commit
`6454586`): its five decisions on what was not agreed, and its five corrections. Section 16 lists each and
where it landed. Nothing is left disagreed on paper; what remains open is what only a board can show
(section 14). Section 15 keeps the record of the first review.

Fixtures: `fixtures/ble_m2.json`, built and checked by `tools/make_m2_fixtures.py`: 28 messages, 21 ordered
transcripts with machine-readable steps, 21 framing vectors, 31 message vectors. `fixtures/ble_v1.json` is unchanged, so its hash still
matches the app's pin.

## 1. What M2 is

Discover a toy, pair with a six-digit code, check who it is and how its battery is, let it nap, and find
it again after it wakes. Nothing else.

**`identify` (the hop) is a development diagnostic only** (the owner, Dec 21). It answers one question on
the bench: does this link reach the toy in hand? The app offers it in Debug builds only, and a firmware
build for owners does not list it in `caps`. The app's purpose is connectivity, communication and device
management; making the creature do things from the phone is not part of it.

| In M2 | Not in M2 |
|---|---|
| Info, Gate, `hello`, `status.get`, the `sleep` hint; `identify` as a development diagnostic | The relay in any form, WiFi setup, time, weather, updates, grants, backups, diagnostics over the link |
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
| RX (app to toy) | `876B0003-…` | Write (with response). **No Write Without Response in M2** | A link encrypted by a passkey bond. Otherwise refused with an ATT security error (see the note below) |
| TX (toy to app) | `876B0004-…` | Notify | See "TX" below |
| **Gate** (new) | `876B0005-…` | Read | A link encrypted by a passkey bond. Otherwise refused with an ATT security error (see the note below) |

**The refusal is strict; its number is not part of the contract.** Without a link encrypted by a passkey bond,
RX takes no write and Gate gives no value. Which ATT error an app is shown for that may differ. Read in the
stack's source, the toy answers `0x05` (insufficient authentication) to a phone it holds no bond for, and
`0x0F` (insufficient encryption) to a bonded phone whose link is not yet encrypted. On the bench, Core Bluetooth
on a Mac reported 15 where that source gives 5; the value on the air was not captured, and an operating system
may report its own error after its own pairing attempt fails. An app treats every ATT security error on RX or
Gate alike and depends on neither number.

**Gate** is two bytes, `01 00` (format 1, one reserved byte). It carries no information. It exists so the
app has one protected thing to read: on a phone that has not paired, that read is what makes iOS show its
passkey sheet; on a phone that has, it succeeds silently and proves the link is protected before anything
else is sent.

**TX.** The Bluetooth library in ESP32 core 4.0.0 gives a notify-only value no permission of its own, and
the switch a phone writes to subscribe is managed by the stack (read from the library's source and notes;
section 14, H2). So the profile does not rest on that switch being protected:

- **Before every frame it sends, the toy checks that link, then and there:** it is the current connection;
  it is encrypted; its bond was made by LE Secure Connections passkey entry and is the one enrolled owner's;
  that link itself has subscribed; and, for everything except the one direct answer to a first `hello`
  (section 6), that link has a session. If any of these fails, nothing is sent.
- **A subscription conveys no authority.** Nothing is sent to a second link because it subscribed, and
  nothing carries over when a connection handle is used again: a new connection starts with no
  subscription, no session, no half-received message and nothing waiting to be sent.
- When a link drops or stops being authorized, the toy clears that link's partial messages, anything queued
  for it, and its session.
- **The same owner check is made on RX before a message is acted on**, not only by the stack's permission.
- If the stack can also refuse the subscription itself, it will be set to. The bench sketch finds out (H2).
- The app subscribes after reading Gate and waits for the subscription to be confirmed before it writes. If
  it is not confirmed, the app writes nothing (`subscription_failed`).
- Reading Gate proves nothing by itself beyond "this read was allowed". The checks above are the gate.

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
| Not set up; or no bonded phone **and pairing closed** | **No** | | |
| Pairing mode open (2 minutes, opened on the toy) | Yes | `Companion 0A1B2C` | 20 ms (32 units) for the first 30 s, then 152.5 ms (244) |
| Awake, bonded, no phone linked | Yes, **to anyone in range** | `Companion` | 152.5 ms (244) for the first 30 s after waking, then 1022.5 ms (1636). **A trial**, see below |
| Linked to its phone | No | | |
| Napping, asleep, or off | **No** | | |

- Advertising packet: flags and the 128-bit service UUID. Scan response: the name.
- A bonded, awake toy can be seen and connected to by any phone nearby. What such a phone gets is in the
  `unpaired_bystander` transcript: Info with the unit zeroed, and a drop after five seconds.
- Intervals are programmed exactly, in units of 0.625 ms. The ordinary-wake rate is slower than Apple's
  recommended first interval and is **accepted as a measured trial**: for each phone as sole owner, 20 wakes
  are logged (misses, median and worst time from wake to fresh status, phone in the foreground and locked
  separately, and energy per wake). If misses or delay are material, a fast start is compared. Finding a toy
  in pairing mode within 5 seconds stays the criterion there.
- The address is meant to be a private one that changes (H3). If the stack cannot do that, an awake toy can
  be followed by its fixed address, and the owner is told so plainly.

## 5. Pairing

**Opening it.** On the toy: Menu, the cog, **Phone**. Only on a toy that is set up and has no bonded phone.
Pairing before setup is not in M2 (it comes with M3, when the app can do the setup).
If a phone is bonded, that menu offers **Remove phone** instead (with a confirmation), and pairing can be
opened once it is removed. So a second phone is never added in M2.

**The app's order** (transcript `first_contact`):

1. Scan for the service UUID. Match the last six characters of the name to what the toy shows.
2. Connect. Discover the service.
3. Read **Info**, on every connection. No shared major: stop, say "update the app", disconnect, **without
   reading Gate**. No code is ever asked for.
4. Read **Gate**. iOS shows its passkey sheet; the toy shows six digits (leading zeros kept). The app is not
   required to see a failed read and then a successful one as two events: iOS may hold the one read until
   pairing ends. The ATT error (section 2) and the sheet are things to observe on the bench, not things to depend on.
5. When that read succeeds, subscribe to **TX** and wait for confirmation.
6. Write `hello` (id 1), having made ready for its answer first. Check `unit`, `role`, the shared major and
   `caps`.
7. `status.get`. Check `unit` and `fw` equal `hello`'s. Only after that may a Debug build offer `identify`.

On later connections the same order runs with no sheet: Info, then Gate (which just succeeds), subscribe,
`hello`, `status.get`.

**The toy's rules:**

- LE Secure Connections, passkey entry, bonding. The toy is display-only. Six fresh random digits for each
  try. No fixed code, no "Just Works", no legacy pairing.
- **A code is shown only while pairing mode is open.** If a phone asks to pair at any other time, no code is
  shown and the link is dropped.
- **Only a bond made with the code is kept.** A bond made any other way is deleted the moment it completes,
  and the link dropped.
- Pairing mode closes the moment a phone pairs. That phone is the owner.
- **One failed attempt is counted per attempt that fails** (wrong digits, cancelled, or the 30 seconds
  Bluetooth allows ran out; the toy's stack reports all three alike): once, never once per callback, per
  Gate read, or per bystander's connection. The link is dropped and pairing stays open with new digits.
  After **three** failed attempts it closes and cannot be opened again for **five minutes**.
- The app never asks again by itself. It says "Pairing didn't finish." and shows how many attempts are left
  only if it knows.
- **A phone that asks to pair while pairing is closed must not disturb the owner's bond.** The library is
  read as deleting a known phone's bond when that phone asks again (H5). If the bench shows that, it blocks
  any release until the firmware handles that event itself: removing a bond takes a person at the toy.
- Outside pairing mode, a link that is not protected within **5 seconds** of connecting is dropped.
- A protected link that has not sent `hello` within **15 seconds** is dropped.

**Removing the phone.** On the toy, with no phone needed: Menu, the cog, Phone, Remove phone, confirm. The
bond is deleted, any link dropped, and the toy stops advertising. The iPhone still holds its half
(`stale_bond_toy_forgot`). Such a toy is silent, so the app sees only a toy it cannot find; once Phone is
opened on the toy again, the app may meet iOS's "peer removed pairing information" error. **Only that
observed error is evidence**: then the app stops retrying and walks the owner through Settings, Bluetooth,
Forget This Device. Without it the app has a suspicion and words it as one (`stale_bond_suspected`). Info's
"a phone is bonded" flag says nothing about *this* phone.

## 6. Sessions

- **One connection is one session.** `hello` is its first request and always has id 1. Nothing from an
  earlier connection carries over: not request ids, not half-received messages, not answers still owed.
- **When the link drops, every request in flight is over.** The app does not wait for old answers after
  reconnecting. It sends `hello` and reads status afresh.
- **A link handed back by iOS already connected** (state restoration): the app disconnects and connects
  again before sending anything. That is the M2 rule; a restart inside a live link can be added later.
- **Request ids** are whole numbers from 1 to 2,147,483,647, each higher than the one before, counted
  separately in each direction. In M2 only the app sends requests, one at a time.
- **Before a session there is silence.** Until a well-formed `hello` has been answered with success, the
  toy sends nothing on TX, with one exception: a direct answer to a well-formed first `hello` it cannot
  serve (`unsupported_version`), after which it drops the link. Anything else written first, a different
  request or bytes that are not a message, gets **no answer and the link is dropped**
  (`request_before_hello`, `malformed_before_hello`, `hello_unsupported_version`). No status, hint or
  diagnostic leaves the toy before a session.
- **One link, one session, one request outstanding, one remembered answer.** The toy remembers its last
  answer on that link. The same request id with the same contents (compared by value) gets that same
  answer, framed as a new message, without the request being carried out twice. The same id with different
  contents: `bad_request`, why `id_reused`. A lower id: `bad_request`, why `id_order`.
- **Request ids and frame `msg_id`s are separate counts.** A request sent twice keeps its request id and
  gets the next frame `msg_id`; so does the remembered answer (`same_id_retry`).
- **The app may repeat by itself only a request that changes nothing** (`hello`, `status.get`), with the
  same id, on the same connection.
- **`identify` is never sent again by the app on its own**: not on a timeout, not on `busy`, not on
  reconnecting. With no answer the app shows that the outcome is unknown. A person may then choose to
  check, on the same connection, which sends the identical request with the same id. After a disconnect
  there is nothing to check: a new visit needs a new action.
- **An answer with id 0** means the toy could not tell which request failed (broken frames, not JSON). The
  app treats its one outstanding request as failed.
- Inside a session the toy says nothing on TX that was not asked for, except the `sleep` hint.

## 7. Frames

Each write to RX and each notification on TX is one frame: `msg_id`, `index`, `count`, then at least one
byte of the message.

| | App to toy | Toy to app |
|---|---|---|
| Carried by | Write With Response, one at a time: the next frame goes after the write is confirmed | Notifications |
| Largest frame | the smaller of the phone's two write limits, and never over 253 bytes | the link's ATT payload (MTU minus 3), and never over 253 |
| Largest message | **256 bytes** (Info, and `hello`'s `max_msg`) | **1,024 bytes**. The app must accept that much and says so in `hello` |
| `msg_id` | starts at 0 on each connection, plus one per message, 255 is followed by 0 | the same, counted separately |

Frames may be shorter than the link allows. At the smallest link (20 bytes a frame) `hello` is 7 frames up
(8 with the optional `os` field) and 11 down; a whole first visit is 36 frames there and 7 at 182.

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

When the **toy** throws a message away inside a session it answers once with id 0 (`bad_request` why
`frame`, or `too_large`); before a session it answers nothing and drops the link. When the **app** does, it
says nothing: its request times out, and what happens next is section 6's rule for that request (a read may
be asked again with the same id; `identify` is not).

Notifications can be lost even on a working link. Nothing in M2 depends on one arriving: a missing answer to
a request that changes nothing may be asked for again (section 6: only those; never `identify`), a missing
hint changes only what the app displays.

## 8. Messages

Compact UTF-8 JSON, one object per message.

- **Compared by value.** Key order, spacing and how a number is written are free. The fixtures give bytes
  for framing tests only.
- **Refused at every depth, inside keys the receiver does not know as well** (`bad_request` why `json`): the
  same key twice in one object; `null`; any number that is not a whole number **written as an integer
  token** (so `2.5`, `2.0` and `2e0` are all refused); any number outside -2,147,483,648 to 2,147,483,647.
- Unknown keys are otherwise ignored. Unknown events are dropped. An unknown `op` answers `unknown_op`.
- An `op` is 1 to 24 characters.
- A key that is absent means "not said". An empty string means "none" (an unnamed creature is `"name":""`).
- An unknown value where a fixed list is expected (a creature kind from a later firmware) is shown as
  "unknown", never as an error.
- Plain ASCII is a rule of particular known fields (a creature's name, at most 12 characters), checked where
  those fields are read. The transport joins bytes first and decodes UTF-8 afterwards.

Envelope:

```
request   {"t":"req","id":2,"op":"status.get"}            "a":{...} when the op takes arguments
answer    {"t":"res","id":2,"ok":true,"r":{...}}     or, refused:
          {"t":"res","id":4,"ok":false,"err":{"code":"busy","msg":"just did","retry_ms":4000}}
hint      {"t":"evt","seq":1,"ev":"sleep","d":{"why":"nap"}}
```

`msg` is for logs and is never shown to an owner. `why` narrows a code. `seq` counts the toy's hints from 1
on each connection.

### `hello` (114 bytes up, 184 down)

```
{"t":"req","id":1,"op":"hello","a":{"proto":[1,1],"app":"0.1.0","app_id":"EBESExQVFhcYGRobHB0eHw","max_msg":1024}}
{"t":"res","id":1,"ok":true,"r":{"proto":1,"minor":0,"fw":"0.13.0","unit":"0A1B2C","caps":["status","identify"],"max_msg":256,"role":"owner","boot":71,"now":1798000000,"time_ok":true}}
```

| Field | Meaning |
|---|---|
| `a.proto` | the lowest and highest major the app speaks |
| `a.app` | the app's version, for the toy's development log only. At most 16 characters |
| `a.os` | **Optional, and not sent.** The toy needs no phone or OS version. A developer may switch it on for a bench session; the toy accepts up to 24 characters and does nothing with it beyond a development log (`hello_req_with_os`). Detailed OS versions belong in bench reports that are shared deliberately |
| `a.app_id` | a random label made by the app for this toy, at most 24 characters. **A label, not proof of anything.** The toy does not store it in M2 |
| `a.max_msg` | the largest message the app accepts. At least 1024, and 1024 is what an app says. A larger number is the app's capacity only: the toy still sends at most 1,024 and accepts at most 256 |
| `r.proto`, `r.minor` | the major both will use, and the toy's minor |
| `r.unit` | the six characters on the toy's profile card. The app stops if this is not the toy it expected |
| `r.caps` | `status`, and on a development build `identify`. Anything else is asked for by capability name, never by firmware version |
| `r.max_msg` | the largest message the toy accepts: 256 |
| `r.role` | `owner`. The role belongs to the bond, not to `app_id` |
| `r.boot` | goes up by one each time the toy restarts. If it changed since last time, the app forgets what it held from before |
| `r.now`, `r.time_ok` | the toy's clock in seconds since 1970, and whether the toy trusts it. `now` is 0 when it does not. For display and logs; the phone's own clock dates what the phone sees |

Anything but a well-formed `hello` first: silence and a dropped link (section 6). A second, different
`hello` inside a session: `bad_request`, why `session_open`.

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

### `identify` (34 bytes up): a development diagnostic

```
{"t":"req","id":3,"op":"identify"}
{"t":"res","id":3,"ok":true,"r":{"hop":true}}
```

A phone mark shows on the toy for three seconds, and the creature hops once if it can (`hop` false when it
is asleep indoors or a card is open: the mark still shows). The answer is sent when the hop starts. At most
one every five seconds; sooner gets `busy` with `retry_ms` (which the app shows; it does not send again).
The bench must tell a mark-only answer from a hop.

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
| An answer | 5 seconds from the app's last frame being confirmed, and only if the answer has not already come: the app makes ready for the answer before it writes, since one can arrive before the write's confirmation (`early_reply`) | app |
| A write that is never confirmed | bounded separately by the app; on failure the visit ends | app |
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
| A pairing attempt failed, was cancelled or timed out | "Pairing didn't finish." |
| `identify` got no answer | Could not confirm. Nothing is sent again |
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

1. **Now:** the app stays simulation-only against these fixtures. The firmware side runs `bench/ble_bench`
   (revision 3: the owner and session gate of section 2, a `hello` reader, RX with response only) on a
   development board with each test phone, one at a time, each as the only owner and as the bystander, and
   returns a redacted report: board and core versions, phone roles, H1 to H9. No passkeys, addresses or
   children's data in it. What is not measured stays open.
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
| H8 | Apple's accessory guidelines (R32 Update 2, section 57.12.3, as the app engineer reads them) require the Device Information service. The bench sketch now has it: maker and model only, **no serial number**, and its UUID is not advertised. Check it reads, and review Service Changed if the table of values can ever change | Adjust |
| H9 | The whole gate, on a board: both phones, each as sole owner and as bystander; real Secure Connections with passkey entry; a kept bond; Gate and RX refused to others; no legacy or Just Works bond ever admitted (not admitted and then deleted); **zero TX to a bystander even while it is subscribed beside the owner's live link**; a bonded phone that is not the owner; a disconnect and a reused handle; a restored subscription; pairing closed. Owner traffic must flow in the same run | A blocker for production Bluetooth |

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
| Protected RX and TX subscription with ATT 0x05; gate outgoing TX; test the real sheet; no Just Works | **Mostly agreed.** RX and Gate are protected by the stack. TX is protected by the toy's own gate, and by the stack too if it can (section 2). See section 16 |
| If the subscription cannot drive the sheet, propose a protected probe read | **Proposed now**, as Gate, rather than after a failed test |
| Do not send `hello` blindly | **Agreed.** Gate first |
| Directional frame limits and caps | **Done.** Section 7: fixed caps, no negotiation |
| Omit Write Without Response in M2 | **Agreed** |
| Separate deadlines for the pairing window, frames, and answers; arm the answer timer before the first write | **Agreed.** Section 9 |
| Link timing 30 to 45 ms and 480 to 510 ms; advertising 20 ms, 152.5 ms, 1022.5 ms | **Adopted, with one change:** ordinary wakes start at 152.5 ms, not 20 ms. Section 16, decision 3 |
| M2 status: minimal, consistent with `hello`, -1 as unavailable | **Done.** Section 8 |
| Stale bonds: detect, stop, guide | **Agreed.** Sections 5 and 14, two transcripts |
| A disposable security probe first; each phone as sole owner, separately; never weaken security for a second test phone | **Agreed and built:** `bench/ble_bench` (compiled, not yet run) |
| Board markers to match the app's exported log | **Done.** Section 12 |
| One owner only | **Decided by the owner** |
| JSON on the toy: a pinned, bounded library, not the sketch's hand-written reader | **Agreed in principle.** Chosen and measured when the development build is written; M2's limits (256 bytes in, no decimals, no `null`) are set so the choice stays open |

## 16. The review of revision 2, and where each point landed

**Its five decisions on what was not agreed:**

| # | Decision (app engineer) | In this revision |
|---|---|---|
| 1 | Accept the toy's own TX gate in place of a protected subscription, subject to H1, H2, H4, H5; checks per frame; no carry-over; owner checks on RX too | Section 2, as written there. H9 is the bench proof |
| 2 | Accept no pairing before setup; "never paired" qualified with "and pairing closed"; setup-first pairing in M3 | Sections 4 and 5; `info.never_seen` in the fixture |
| 3 | Accept the ordinary-wake interval as a measured trial, exact values, with the logging named | Section 4; exact units in the fixture's `advertising` |
| 4 | One failed attempt per failed pairing attempt; three close pairing for five minutes; no automatic re-prompt; "Pairing didn't finish." | Sections 5 and 11; `wrong_code`, `pairing_cancelled`, `three_failed_attempts` |
| 5 | `a.os` optional and omitted in normal use; a normal `hello` saying `max_msg` 1024 | Section 8. Also the owner's instruction (Dec 21): optional and off by default. `hello_req` has no `os`; `hello_req_with_os` is the bench example |

**Its five corrections:**

| Correction | In this revision |
|---|---|
| TX before `hello`: silence and disconnect; only a direct answer to a well-formed first `hello` | Section 6. `err_hello_first` is gone from the catalog and the error table. `request_before_hello`, `malformed_before_hello`, `hello_unsupported_version` |
| `identify` never resent automatically; `same_id_retry` reused toy frame id 2 | Sections 6 and 7. `same_id_retry` now records TX frame 2 as sent and lost, a person's explicit check, and the remembered answer as TX frame 3. `lost_identify_reply` says the app cannot know whether an answer was sent |
| Info on every connection; `status_get_req_as_id_1` not in the catalog | Every transcript reads Info before Gate on every connection; the negative request is in the catalog; the generator now refuses a step whose message is not, and refuses a Gate read before Info |
| Machine-readable state, subscription result, lost notification, user action; failed subscription, restored link, early answer; the stale case starts silent | Step kinds are listed in the fixture (`transcript_steps`): `state`, `user`, `subscribe.result`, `notify.delivered`, `write.confirmation`, `app_shows` and more. New: `subscription_failed`, `restored_link`, `early_reply`, `stale_bond_suspected`. `stale_bond_toy_forgot` starts with a silent toy and a person reopening pairing |
| JSON: integer tokens only; no fractions, exponents, `null` or repeated keys at any depth; the op bound | Section 8; the reference receiver enforces all of it; twelve new message vectors, among them `2.0`, `2e0`, and each rule deep inside an unknown key |

Also kept from that review: compare parsed requests by value; make ready for an answer before writing; the
answer deadline from the last confirmed write only if still waiting; stalled writes bounded separately;
writes with response, one at a time, within both of iOS's reported limits and 253 bytes; the app need not
see two separate Gate results.

**Noted, not changed here:** the relay's two-calls-at-once check passed in my harness (6 + 2, none repeated)
and showed six repeats in the app engineer's (a different database stand-in). One unit does not call twice
at once, and a repeat is a duplicate, not a loss; lasting message ids and receipts stay on the M4 list,
where this belongs.

Outside M2, and not answered here: everything the review lists for M3, M4 and M6 (verified enrollment and
new relay credentials, per-message ids and receipts, grants and revocation, backups, weather and location,
the family-release and privacy gates). Those are accepted as open issues against `RELAY_API.md` part 2,
`CONNECTIVITY_ARCHITECTURE.md` and `DATA_MODEL.md` and are listed in `DEVELOPMENT_HANDOFF.md` section 10.
None of them is built.
