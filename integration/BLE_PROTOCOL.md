# Companion Link: Bluetooth LE protocol, version 1.0 (PROPOSED)

**Status: a proposed contract for review. Nothing here is implemented.** No Bluetooth code is in the
firmware. Numbers and byte layouts are fixed in this draft so both sides can build against fixtures
(`fixtures/ble_v1.json`, `TEST_FIXTURES.md`); any of them can still change before the first hardware test,
by the process in `DEVELOPMENT_HANDOFF.md`.

**Revised Dec 21, 2026 after the app engineer's review.** The first thing to be built is a narrow subset,
the **M2 profile** (`M2_PROFILE.md`, fixtures `fixtures/ble_m2.json`). Where that page and this one differ,
the M2 profile is the contract for M2. This page remains the wider proposal; its parts beyond M2 carry open
issues from the review (`DEVELOPMENT_HANDOFF.md` section 10) and will be revised before each later milestone.
The examples in `fixtures/ble_v1.json` are independent samples, not one coherent session.

Each section says what is **confirmed** (read from the code, measured, or stated by Espressif or Apple) and
what is **assumed**. Assumptions are numbered `A1`... and collected in section 15 with how each gets settled.

## 1. Roles and shape

- The toy is the **peripheral** and GATT server. The iPhone is the **central**.
- One custom service with three characteristics: a small readable **Info** value, and a pair that carries
  framed messages each way, like a serial port. Every feature is a message, not a characteristic.
- **Why this shape:** one place to version, one thing to simulate, and nothing new to store per feature (each
  subscribable characteristic costs the toy saved state per bonded phone). The cost: no free tooling shows the
  traffic as named fields; a generic BLE browser sees frames.
- The link is **not permanent**. The toy is asleep most of the day. The design assumes short sessions that
  start when the toy wakes (section 7).

## 2. Hardware and stack facts

| Fact | Status |
|---|---|
| ESP32-S3 has Bluetooth LE 5 and no Bluetooth Classic | Confirmed (chip) |
| WiFi and Bluetooth share one 2.4 GHz radio and take turns | Confirmed (Espressif: RF coexistence is time-division on the S3) |
| Firmware with the Arduino core's BLE compiled in fits: 62% of the update slot, against 53% | Confirmed by a build on Dec 19. It was a probe; it never ran on a board |
| ESP32 Arduino core 4.0 has one BLE library over two host stacks, NimBLE and Bluedroid | Confirmed (Espressif's notes on the 4.0 Bluetooth rework) |
| The S3 build of core 4.0.0 uses NimBLE. Its BLE library is a new interface (`BLE.h`); the older `BLEDevice` style does not apply | Confirmed Dec 21 (library source at tag 4.0.0, and the core's build settings in the GitHub build log) |
| That build allows at most 3 bonds and 3 links, prefers MTU 256, and keeps the stack's memory in internal RAM | Confirmed Dec 21 (build settings) |
| LE Secure Connections pairing with a passkey shown on the toy | The library offers it directly (display-only, random passkey, authenticated-only permissions). **A2:** not yet tried against an iPhone |
| A notify-only value has no permission of its own in this library; the subscribe switch is the stack's | Confirmed Dec 21 (library source and notes). See section 3 |
| The library has no way to refuse a pairing request, and deletes an existing bond when its phone asks to pair again | Confirmed Dec 21 (library source). The firmware has to enforce pairing mode itself |
| Resolvable private addresses after bonding | **A3** |
| A connection survives the toy's naps | **No, with the stock core:** its build has no Bluetooth sleep, no power management, and the internal RC clock (confirmed Dec 21 from the build settings). A4 remains only as a bench confirmation. See section 8 |
| Memory while running with BLE on (and with WiFi and TLS on as well) | **A5**: not measured. Only the 2 KB of static memory at start is known |
| Effect on frame time (the world has 1 ms to spare at 30 pictures a second) | **A6**: not measured |
| An iPhone negotiates an ATT MTU of 185 or more | **A7**: usual in practice, not guaranteed by Apple. The protocol works at 23 |
| L2CAP channels for bulk data | Not used in 1.0. iOS has them; whether the Arduino library exposes them is unknown |

## 3. UUIDs

Random 128-bit UUIDs. There is no Bluetooth SIG company ID or 16-bit UUID for this project, so no
manufacturer data is used.

| What | UUID | Properties | Security |
|---|---|---|---|
| Companion Link service | `876B0001-2353-428A-87E6-5A76983E7BBB` | | |
| Info | `876B0002-2353-428A-87E6-5A76983E7BBB` | Read | none |
| RX (app to toy) | `876B0003-2353-428A-87E6-5A76983E7BBB` | Write (Write Without Response only in a later minor, for bulk) | encrypted, authenticated pairing |
| TX (toy to app) | `876B0004-2353-428A-87E6-5A76983E7BBB` | Notify | **enforced by the toy:** it sends only to a link encrypted by a passkey bond. By the stack as well, if the stack can |
| Gate | `876B0005-2353-428A-87E6-5A76983E7BBB` | Read | encrypted, authenticated pairing. Two bytes. Reading it is what asks iOS for the passkey (`M2_PROFILE.md` section 2) |

"Authenticated pairing" means a bond made with the passkey (MITM protection). A bond made without one must
not be able to read or write RX or Gate, is never sent anything on TX, and is deleted by the toy.

### Info (16 bytes, little-endian)

Readable before pairing, so an app can refuse politely instead of failing halfway through.

| Offset | Type | Field |
|---|---|---|
| 0 | u8 | Format of this value. 1 |
| 1 | u8 | Highest protocol major the toy speaks |
| 2 | u8 | Lowest protocol major the toy speaks |
| 3 | u8 | Protocol minor (of the highest major) |
| 4 | u8[3] | Unit ID, as printed (`0A 1B 2C`). **Zeros unless pairing mode is open, on every link, encrypted or not** (after pairing, `hello` gives it) |
| 7 | u8[3] | Firmware version: major, minor, patch |
| 10 | u8 | Flags: 1 set up, 2 pairing mode open, 4 has a bonded phone, 8 a WiFi network is saved, 16 busy installing an update |
| 11 | u8 | Message encodings: bit 0 JSON. Other bits reserved |
| 12 | u16 | Largest message it accepts, in bytes. 256 in the M2 profile; 4096 proposed for 1.0 |
| 14 | u16 | Reserved, 0 |

A reader must accept a longer value and ignore the extra bytes.

## 4. Discovery

**Advertising packet (legacy, connectable):** flags, and the 128-bit service UUID. The UUID is in the
advertising packet itself, not the scan response, because iOS only matches background scans on it there.

**Scan response:** the local name.

| State | Advertises | Name | Interval |
|---|---|---|---|
| Pairing mode (opened on the toy, 2 minutes) | yes, to anyone | `Companion 0A1B2C` | about 100 ms |
| Awake, bonded, no phone connected | yes | `Companion` | about 1 s (to be tuned by measurement) |
| Awake, never bonded | **no** | | |
| Napping, asleep at night, or switched off | **no** (A4) | | |
| Phone connected | no (one central at a time in 1.0) | | |

- A toy that has never been paired does not advertise at all. A gift unit that updates to Bluetooth firmware
  changes nothing until its owner opens pairing mode.
- The app finds a known toy by keeping a pending `connect()` on its stored peripheral, not by scanning.
- The app finds a new toy by scanning for the service UUID, or through AccessorySetupKit with the same UUID
  (the app's choice; see section 5).

## 5. Pairing and ownership

**Two layers.** The Bluetooth bond protects the radio link. A separate **owner grant** (section 12 and
`RELAY_API.md`) lets the app prove to the relay that a toy trusts it. A bond alone gives no relay access.

### Pairing

1. On the toy: Menu, the cog, **Phone**. The toy shows six digits and opens pairing mode for two minutes.
   Pairing mode cannot be opened from anywhere but the toy's own screen.
2. The app connects, reads Info, checks that a protocol major overlaps, and subscribes to TX.
3. The toy requires encryption. **LE Secure Connections, Passkey Entry:** the toy is "display only", iOS shows
   its own sheet, the owner types the six digits. Bonding is on.
4. The app sends `hello`. The toy answers with the role it gives this phone.

Rules:

- No "Just Works" pairing, ever. No fixed passkey: six fresh random digits each attempt.
- Three wrong passkeys close pairing mode for five minutes.
- Outside pairing mode, a connection that has not encrypted with an existing bond within 5 seconds is dropped.
- **One bonded phone, the owner, in the first release** (owner's decision, Dec 21). Pairing mode cannot be
  opened while a phone is bonded; the toy's Phone menu offers Remove phone instead. Several phones, a guest
  role and parental controls are on the roadmap, not designed here: the review found the draft guest role
  too permissive, and the stock stack holds 3 bonds at most.
- The toy lists and removes bonds on its own screen, so a lost phone can be removed without the phone.

**Why passkey and not a tap-to-confirm:** it proves the person pairing can read this toy's screen, with
Apple's standard sheet, and it works for a child with a parent's phone. The cost: six digits to type.

### The stale-bond trap (iOS)

If the toy forgets a bond that the iPhone still holds (gift-wrap reset, reflashed board, bond removed on the
toy), every later connection fails to encrypt and iOS reports that the peer removed its pairing information.
The app cannot delete an iOS bond through Core Bluetooth. Either the owner uses Settings, Bluetooth, Forget
This Device, or the app sets the toy up through **AccessorySetupKit** (iOS 18 and later), which Apple
documents as giving apps accessory removal. This is the strongest argument for AccessorySetupKit. The app
must detect the failure and walk the owner through it.

### Reset and resale

The gift-wrap reset removes every bond and raises the toy's **grant epoch**, which makes every grant the old
owner's phones hold worthless at the relay.

## 6. Framing and messages

### Frames

One ATT write or one notification carries one frame:

```
byte 0   msg_id   rolls 0..255, counted separately in each direction
byte 1   index    0-based position of this frame in its message
byte 2   count    how many frames the message has (1..255)
byte 3+  a piece of the message
```

- A frame's size is the link's ATT payload: on iOS `maximumWriteValueLength(for: .withoutResponse)`; on the
  toy, MTU minus 3. So a frame carries that minus 3 bytes of message: 179 at MTU 185, 17 at MTU 23.
- A message is at most **4,096 bytes** in 1.0.
- Frames of one message are sent in order with nothing between them from the same sender.
- The receiver drops a partial message when: a frame arrives out of order, a new `msg_id` starts, 5 seconds
  pass without the next frame, or the link drops. Nothing partial is ever applied.
- **App to toy:** Write With Response in 1.0. Messages are small and every frame is then acknowledged by the
  link. Write Without Response is reserved for bulk transfers in a later minor.
- **Toy to app:** notifications. The link layer retransmits; a frame is lost only if the link is.

### Messages

Compact UTF-8 JSON, one object per message. Three kinds:

```
request   {"t":"req","id":7,"op":"status.get","a":{...}}        "a" may be left out
response  {"t":"res","id":7,"ok":true,"r":{...}}
          {"t":"res","id":7,"ok":false,"err":{"code":"busy","msg":"joining WiFi","retry_ms":3000}}
event     {"t":"evt","seq":4,"ev":"state","d":{...}}
```

- Either side may send requests. `id` is a number the sender counts up from 1 on each connection; the
  response echoes it. The two directions count separately.
- Events are hints and are never acknowledged. Anything an event says can be read again with a request, so a
  lost event costs nothing.
- **Unknown keys are ignored. Unknown ops answer `unknown_op`. Unknown events are dropped.** That is what
  lets a minor version add things.
- `msg` in an error is for logs. It is never shown to an owner as written; the app words its own errors.

**Why JSON:** it can be read in a log by the one person who holds the hardware, fixtures are plain text, Swift
decodes it natively, and the messages are small and rare. The costs: about twice the bytes of a binary
encoding, and a JSON library on the toy (the sketch has only a hand-written reader today). The data model is
kept to what CBOR also expresses, and Info has a bit for other encodings, so a later minor can add CBOR
without changing a single message's meaning. If review prefers protobuf, the cost is generated code in both
repositories and a build step in an Arduino sketch.

### Timeouts and retries

| Request | Sender waits |
|---|---|
| default | 5 s |
| `wifi.scan` | 10 s |
| `wifi.join`, `ota.check`, `owner.grant` | 35 s |
| `relay.carry` (toy asks, app answers) | 20 s |

- No answer in time: the sender may ask again **with a new id**. It must not assume the first was not carried
  out.
- **Not every request is safe to repeat** (corrected after review: a second `identify` is a second hop, and a
  repeated removal could remove the wrong thing). An action is never repeated automatically with a new id.
  The same id with the same contents, on the same connection, gets the remembered answer without being
  carried out twice; the same id with different contents is refused. Rules: `M2_PROFILE.md` section 6.
- `busy` and `offline` errors carry `retry_ms`. Ask no sooner.

### Error codes

| Code | Meaning |
|---|---|
| `bad_request` | not JSON, or a needed field is missing or the wrong type |
| `unknown_op` | this firmware has no such op |
| `unsupported_version` | no protocol major in common (`min`, `max` say what it speaks) |
| `not_authorized` | this phone's role may not do that |
| `not_ready` | the toy has not been set up yet |
| `busy` | doing something that cannot be interrupted (`retry_ms`) |
| `too_large` | the message or a field is over a limit |
| `rate_limited` | too many of these (`retry_ms`) |
| `wifi_failed` | `why`: `not_found`, `auth`, `no_ip`, `no_internet` |
| `offline` | no route to the internet by the path this needed (`retry_ms`) |
| `declined` | a person had to confirm on the toy and did not |
| `internal` | a fault on the toy. Logged in its report to the relay |

## 7. Connection lifecycle

```
toy wakes -> advertises -> iOS completes the pending connect -> link encrypts from the bond
  -> app: hello -> app: evt net (is the phone online?) -> toy: relay.carry, time and weather as needed
  -> idle while the toy is awake -> toy: evt sleep -> toy drops the link -> app: connect() again, pending
```

- **`hello` is the first message on every connection**, new or resumed. Until it succeeds the toy answers
  everything else `not_authorized`.
- **The app re-arms on every disconnect** by calling `connect()` on the same peripheral. A pending connect
  does not time out, and iOS completes it in the background.
- **Before a nap the toy says so** (`sleep` event with `why`), then disconnects. The app must treat a
  disconnect with or without that event as ordinary.
- **One central at a time** in 1.0. A second bonded phone waits for the first to go.
- **Connection parameters:** the toy asks for a short interval (30 to 50 ms) while messages are flowing and a
  long one (about 500 ms, with peripheral latency) after 5 quiet seconds. Values must stay inside Apple's
  Accessory Design Guidelines for Bluetooth LE or iOS rejects them; the exact numbers get fixed against the
  current revision of that document at the first hardware test.

### What iOS will and will not do (confirmed from Apple's notes)

| Situation | Does the pending connect still complete? |
|---|---|
| App in the foreground or background | Yes |
| App suspended or removed from memory by iOS | Yes, with state restoration (`CBCentralManagerOptionRestoreIdentifierKey`, the `bluetooth-central` background mode). The app is relaunched in the background |
| **App force-quit by the owner** | **No**, until they open it again. Apple notes that iOS 26 can relaunch such apps if they use AccessorySetupKit |
| Bluetooth switched off and on | No, until the app runs again |
| Phone restarted and not yet unlocked | No |

When woken in the background the app has a short time to work (plan for about 10 seconds). A relay exchange
through the phone has to fit in it or be cut short safely. That is why relay exchanges are built so that a
repeat is harmless.

**So the phone is a good gateway only for owners who leave the app alone in the background.** A child who
swipes the app away turns it off. The toy cannot rely on the phone; it must still have WiFi as its own path.

## 8. Sleep and wake

Confirmed about the toy today:

- Naps are manual ESP32 light sleep in a loop: sleep 250 ms, wake, read the motion sensor, sleep again.
- The radio is off in naps. WiFi is on only during visits.

Confirmed from Espressif: a Bluetooth LE connection can be held through light sleep only if the controller
is built with modem sleep and a low-power clock that is accurate enough: the main crystal kept running (more
current) or an external 32 kHz crystal. The internal RC clock does not support connections.

Not known (A4): whether the Arduino core's ready-made S3 libraries are built that way, and whether this board
has a 32 kHz crystal. Changing those settings means building the core ourselves, which is possible (the
update file is self-contained) but is a larger change to how firmware is built.

**Therefore 1.0 assumes: no Bluetooth at all while the toy naps or sleeps.** The link drops at each nap and
returns at each wake. Consequences the app must design for:

- The app can never wake the toy. Nothing initiated from the phone reaches a napping toy.
- "Connected" in the app means "awake and near", not "paired".
- A message for the toy waits (on the relay, as today) until the toy next wakes and one of its paths works.

A later option, only if measurement supports it: wake for two seconds every N minutes during a nap to
advertise. It is listed in `CONNECTIVITY_ARCHITECTURE.md` with the measurement that would justify it.

## 9. WiFi and Bluetooth together

- One radio. During a WiFi join or an HTTPS exchange, Bluetooth gets what is left. Expect notifications to
  stall for seconds, not milliseconds.
- **Rule for the toy:** never start a WiFi visit in the middle of sending a multi-frame message; never run
  an update download with a phone connected (it sends `sleep` with `why: update` and disconnects first).
- **Rule for the app:** `wifi.join` and `ota.check` are slow and may be followed by a dropped link. The
  answer may arrive after a reconnect has been needed; `status.get` tells the truth afterwards.
- Memory is the open risk (A5): the WiFi stack, a TLS handshake and the Bluetooth stack all want internal
  memory at once. If they do not fit, the toy shuts Bluetooth down for the length of each WiFi visit, and
  the app sees a link that drops for a few seconds every time the toy goes online by itself.

## 10. Version negotiation

- **Major** changes when something existing changes meaning or is removed. **Minor** only adds.
- Info says which majors the toy speaks. The app checks before pairing.
- `hello` carries the app's range `"proto":[min,max]`. The toy answers with the highest major both speak, or
  `unsupported_version`.
- Within a major, features are found by **capability names** in `hello`'s answer (`caps`), never by comparing
  firmware version numbers.
- Promise from the firmware side: a new major is supported **alongside the previous one for at least 90
  days**, because units update themselves over days and a TestFlight build lasts 90.
- Ask of the app side: an app keeps speaking the previous major for as long, because some toy will be in a
  drawer during the changeover.

## 11. Operations in 1.0

`A` = app asks, `T` = toy asks. Shapes are in `fixtures/ble_v1.json`, with a real example of each.

| Op | Who | Does | Cap |
|---|---|---|---|
| `hello` | A | Opens the session, agrees the version, says the role | always |
| `status.get` | A | Identity, creature, needs, battery, connectivity, update state | `status` |
| `identify` | A | The creature hops and a phone mark shows for 3 seconds | `identify` |
| `setup.get`, `setup.set` | A | Owner's name, creature's name, city, scene, "Let it talk" | `setup` |
| `wifi.scan` | A | Networks the toy can see (2.4 GHz only) | `wifi` |
| `wifi.join` | A | Join and save a network. Answers after it has really reached the internet | `wifi` |
| `wifi.list`, `wifi.forget` | A | Saved networks by name. Never passwords | `wifi` |
| `time.set` | A | The phone's clock and UTC offset | `time` |
| `wx.set` | A | Weather the phone fetched, in the terms the toy already uses | `wx` |
| `ota.check` | A | Ask the toy to look for an update now, over its own WiFi | `ota` |
| `owner.grant` | A | The toy vouches for this app to the relay, after a tap on the toy | `grant` |
| `bond.list`, `bond.forget` | A | The phones this toy trusts | `bond` |
| `diag.get` | A | Restart reason, uptime, memory, settings-store room | `diag` |
| `relay.carry` | **T** | "Take this sealed request to the relay and bring back the answer" | `relay` |

Events: `state` (toy: part of `status.get` changed), `sleep` (toy: about to drop the link, `why` is `nap`,
`bedtime`, `off` or `update`), `net` (app: the phone is or is not online).

Roles: `owner` may do everything. There is no second role in the first release. (The draft's `guest`, a
second phone allowed by the owner, is withdrawn until it is redesigned: it could forget networks, set the
clock and read the city.)

Not in 1.0, on purpose: reading the diary or scrapbook, backups, anything about friends' messages, firmware
transfer over Bluetooth, any audio. Each will be a new capability in a later minor.

**The toy's settings are the toy's.** `setup.set` cannot change the creature's kind, its level, XP or needs,
and no op can. See `DATA_MODEL.md`.

## 12. Security and privacy

| Threat | Answer |
|---|---|
| A stranger nearby pairs with the toy | Pairing mode opens only from the toy's screen, for two minutes, with a fresh passkey |
| Eavesdropping on the WiFi password | LE Secure Connections encryption; RX needs an authenticated bond; the password is never sent back by any op |
| A paired phone is lost | Bonds can be removed on the toy. The grant it held expires (90 days at most) and dies at once on a gift-wrap reset |
| A copied or malicious app forges relay traffic for the toy | It cannot: relay requests are sealed with a key that never leaves the toy, and answers are sealed by the relay (`RELAY_API.md`) |
| Tracking a child by the toy's radio | The toy advertises only while awake and bonded; the name carries no unit ID outside pairing mode; Info hides the unit ID; resolvable private addresses if the stack allows (A3). **If A3 fails, an awake toy is trackable by its fixed address,** and that should be told to the owner plainly |
| The app learns more than it needs | 1.0 exposes first names, the creature, levels and battery. No birthday (it stays on the toy), no location finer than a tenth of a degree, no audio, no friend's data beyond what the toy already shows |

Things the app must do for this to hold:

- Keep `app_id` and any grant in the Keychain, not in iCloud-synced storage.
- Never log `psk`, grants or sealed envelopes in full.
- Treat names as children's personal data: no analytics that include them.
- Send no data about the toy or its owner to any server except this project's relay.

## 13. What the toy needs from the phone, in order of value

1. WiFi set up without the captive page (`wifi.scan`, `wifi.join`).
2. The clock, when it has no WiFi (`time.set`): without a clock it cannot date memories or check certificates.
3. A way to the relay when it has no WiFi (`relay.carry`).
4. Weather and rough place when it has no WiFi (`wx.set`), so the world matches the window.

## 14. Limits

| Limit | Value |
|---|---|
| Message | 4,096 bytes |
| Frames in a message | 255 |
| Reassembly timeout | 5 s |
| Bonded phones | 1 in the first release (the stack's own limit is 3) |
| Connected centrals | 1 |
| SSID | 32 bytes. Password 8 to 63 characters, or empty for an open network |
| Saved WiFi networks | 3 (planned; the toy saves one today) |
| Owner's name, creature's name | 16 and 12 characters, plain ASCII |
| Pairing mode | 2 minutes; 3 wrong passkeys close it for 5 |

## 15. Assumptions, and how each is settled

All on a development board, before any message handling is written. The first four decide whether this
design stands.

| # | Assumption | Settled by |
|---|---|---|
| A1 | The core's BLE library on the S3 can do everything below with the stack it ships | Library read Dec 21 (see section 2); `bench/ble_bench` compiles against it. Running it is still to do |
| A2 | LE Secure Connections with a passkey on the toy's screen, and attributes that refuse an unauthenticated bond | `bench/ble_bench`: pair an iPhone by reading Gate; from a second, unpaired phone try Gate, RX and a TX subscription, and confirm nothing arrives |
| A3 | Resolvable private addresses | A sniffer or a second phone's scanner across two power cycles |
| A4 | The link does not survive naps with the stock core | Build settings read Dec 21: no Bluetooth sleep support compiled in. Bench test 12 confirms what actually happens |
| A5 | Memory: BLE idle; BLE with a WiFi visit and a certificate-checked HTTPS request | Free and lowest-ever internal memory printed in each state |
| A6 | Frame time stays at 30 pictures a second with a phone connected and idle | Serial key `P`, before and after |
| A7 | MTU on real iPhones | Print it on connect for each test phone |
| A8 | Settings-store cost of one bond | Free entries before and after pairing |
| A9 | Reconnect time after a wake, app in background | Stopwatch from the toy's log to the app's log, 20 wakes |
