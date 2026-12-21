# Test fixtures

Enough to build a simulated Companion inside the app before any Bluetooth firmware exists, and to check
both sides' framing and signing against the same bytes.

| File | What | Source |
|---|---|---|
| `fixtures/ble_m2.json` | **The M2 profile:** 28 messages, 21 ordered byte-exact transcripts with machine-readable steps (the step kinds are listed in the file), 21 framing vectors, 31 message vectors, one made-up toy throughout | **Generated and self-checked** by `tools/make_m2_fixtures.py`, which also holds the reference receiver. See `M2_PROFILE.md` |
| `fixtures/relay_sync_v1.json` | 22 real requests to the relay, with the real answers | **Captured** by running `relay/src/index.js` locally (`relay/test/capture_fixtures.mjs`) |
| `fixtures/ble_v1.json` | The proposed Bluetooth protocol: the Info value, 49 messages, framing examples, sealed relay envelopes with their signatures, a grant, and 9 scenarios | **Generated** by `tools/make_fixtures.py`, which checks itself |

Unit IDs (`0A1B2C`, `0D4E5F`, `0F6A7B`), keys and names in both files are made up. They are not real units.

To regenerate the second file: `python3 integration/tools/make_fixtures.py`. It needs only Python 3. If a
protocol change alters a message, the change is made in that script, and the JSON is rebuilt from it, so the
document, the JSON and both implementations cannot drift apart quietly.

## 1. The simulated Companion

A simulator that follows these rules will behave like the proposed firmware closely enough to build the
whole first release against.

### What it holds

```
unit            "0A1B2C"
fw              "0.13.0"
proto           major 1, minor 0
boot            a number that goes up by one each time the simulator "restarts"
set_up          true / false
pairing_open    true / false        (false: connections from an unbonded phone are refused)
bonds           0..2 entries: slot, role, app_id
wifi            0..3 saved names; which names are "in range"; each one's right password
online          can it reach the internet over its own WiFi
clock           unknown, or seconds since 1970 and a UTC offset
awake           true / false        (false: it does not advertise and cannot be connected to)
status          the object in ble_v1.json -> messages -> status_get_res
```

### How it behaves

1. **Advertising.** Only while `awake`. With no bond it advertises only while `pairing_open`. Info reads as
   in the fixtures: the unit ID is zeros unless `pairing_open`.
2. **Pairing.** Outside `pairing_open`, an unbonded connection is dropped after 5 seconds. Inside it, the
   passkey is six random digits "shown on the toy" (the simulator's debug view). Three wrong tries close
   pairing for 5 minutes.
3. **Every connection:** until a valid `hello` arrives, every other request gets `not_authorized`.
4. **`hello`:** if `[min,max]` does not include 1, answer `unsupported_version` with `min` and `max`. Else
   answer as `hello_res`, with the current `boot`.
5. **Requests** get the answers in the fixtures. `wifi.join` waits 3 to 8 seconds, then: unknown name gives
   `wifi_failed` / `not_found`; wrong password gives `wifi_failed` / `auth`; otherwise `joined`. While it
   waits, other requests get `busy` with `retry_ms`.
6. **It asks too.** After the app says `net` online, the simulator sends a `relay.carry` request about once
   a minute while "awake", and expects an answer within 20 seconds.
7. **Naps.** After a configurable quiet time it sends the `sleep` event, drops the link 100 ms later, and
   sets `awake` false. A "pick up" button in the debug view wakes it.
8. **Unknown ops** get `unknown_op`. Unknown keys are ignored. Malformed JSON gets `bad_request` with `id` 0.
9. **Repeats.** A request `id` it has already answered on this connection (the last four) gets the same
   answer again and is not carried out twice.

### Switches worth having in the debug view

| Switch | Exercises |
|---|---|
| ATT payload: 182 / 100 / 20 | Framing at any MTU |
| Drop the link after N frames of the next message | Partial messages (must be discarded) |
| Drop the link just before answering | Requests that were carried out but not answered |
| Answer late (after the timeout) | A late answer to an `id` the app gave up on must be ignored |
| Firmware speaks majors 2 to 2 | The "update the app" path |
| Forget all bonds | The stale-bond trap (iOS still holds its half) |
| Restart (raise `boot`) | The app must refresh everything |
| WiFi: none in range / wrong password / 5 GHz only | Setup failures |
| Never set up | `status_get_res_not_set_up`, and `not_ready` for ops that need setup |
| Asleep | Nothing advertises; a pending connect waits |
| Busy installing an update | Info flag 16; `sleep` with `why: update`; back with a higher `fw` and `boot` |

## 2. Info value

16 bytes, little-endian. Layout in `BLE_PROTOCOL.md`.

| Case | Hex |
|---|---|
| New, pairing mode open, no bond, no WiFi | `010101000a1b2c000d00030100100000` |
| Everyday: bonded, WiFi saved, unit ID hidden | `01010100000000000d000d0100100000` |
| A later firmware speaking majors 1 and 2 | `010201000000000014030d0100100000` |
| A firmware speaking major 2 only | `010202000000000102000d0100100000` |
| Busy installing an update | `01010100000000000d001d0100100000` |

Reading the first: format 1; majors 1 to 1; minor 0; unit `0A1B2C`; firmware 0.13.0; flags 3 (set up,
pairing open); encodings 1 (JSON); largest message `0x1000` = 4,096.

## 3. Frames

Header: `msg_id`, `index`, `count`, then a piece of the message.

**One frame** (`hello`, 115 bytes, ATT payload 182):

```
00 00 01 7b2274223a22726571222c226964223a312c226f70223a2268656c6c6f222c2261223a7b...7d7d
```

**The same message at the smallest link** (ATT payload 20, so 17 bytes of message a frame, 7 frames):

```
00 00 07 7b2274223a22726571222c226964223a31       {"t":"req","id":1
00 01 07 2c226f70223a2268656c6c6f222c226122       ,"op":"hello","a"
00 02 07 3a7b2270726f746f223a5b312c315d2c22       :{"proto":[1,1],"
00 03 07 617070223a22312e302e30222c226f7322       app":"1.0.0","os"
00 04 07 3a22694f532032362e32222c226170705f       :"iOS 26.2","app_
00 05 07 6964223a22454245534578515646686359       id":"EBESExQVFhcY
00 06 07 47526f62484230654877227d7d               GRobHB0eHw"}}
```

**Three frames** (`status.get`'s answer, 404 bytes, ATT payload 182): frames of 182, 182 and 49 bytes with
headers `07 00 03`, `07 01 03`, `07 02 03`. Full hex is in the JSON.

Receivers must cope with: a frame whose `count` differs from the first frame's; an `index` out of order; a
new `msg_id` before the last message finished; a message over 4,096 bytes. In every case: discard, apply
nothing, keep the link.

## 4. Messages

All 49 are in `fixtures/ble_v1.json` under `messages`, each with who sends it, a note, the JSON, its size and
its bytes as hex. A selection:

```
app  {"t":"req","id":1,"op":"hello","a":{"proto":[1,1],"app":"1.0.0","os":"iOS 26.2","app_id":"EBESExQVFhcYGRobHB0eHw"}}
toy  {"t":"res","id":1,"ok":true,"r":{"proto":1,"minor":0,"fw":"0.13.0","unit":"0A1B2C","caps":["status","identify","setup","wifi","time","wx","ota","grant","bond","diag","relay"],"max_msg":4096,"role":"owner","boot":71,"now":1798000000,"time_ok":true}}

app  {"t":"req","id":5,"op":"wifi.join","a":{"ssid":"Maple House","psk":"correct horse battery staple"}}
toy  {"t":"res","id":5,"ok":false,"err":{"code":"wifi_failed","why":"auth","msg":"wrong password"}}

toy  {"t":"req","id":1,"op":"relay.carry","a":{"path":"/v2/sync","env":"unit=0A1B2C&seq=304942678023&...&mac=f38ae00d...b95f"}}
app  {"t":"res","id":1,"ok":false,"err":{"code":"offline","msg":"no route to the relay","retry_ms":60000}}

toy  {"t":"evt","seq":5,"ev":"sleep","d":{"why":"nap"}}
```

Note the two `id: 1` above: each direction counts its own.

The `status.get` answer in full, because most of the first release's screens are drawn from it:

```json
{"unit":"0A1B2C","fw":"0.13.0","setup":true,"owner":"Sam",
 "pet":{"kind":"kitten","pal":0,"name":"Biscuit","level":5,"xp":212.5,"day":12,"mood":"happy","asleep":false},
 "needs":{"food":82,"fun":64,"love":90},
 "bat":{"pct":80,"chg":false},
 "net":{"wifi_saved":1,"wifi_ok_s":340,"relay_ok_s":65,"time_ok":true,"utc_off":-25200},
 "ota":{"state":"none"},"talk":true,"sound":false}
```

| Field | Values and traps |
|---|---|
| `pet.kind` | `dinosaur`, `sasquatch`, `axolotl`, `kitten`. Expect new kinds one day: show a generic creature, do not crash |
| `pet.name`, `owner` | May be empty. ASCII today; do not assume it stays so |
| `pet.level` | 1 to 20 today. Levels continue past 20 later |
| `pet.day` | Days together, from 1. 0 before setup |
| `pet.mood` | `happy`, `okay`, `glum`, `sad`. Never show `sad` as a reproach: the product does not guilt |
| `bat.pct` | In steps of 10; **-1 means unknown**. While `chg` is true the number reads high: show "charging", not a percent |
| `net.wifi_ok_s`, `net.relay_ok_s` | Seconds since each last worked; **-1 means never** |
| `ota.state` | `none`, `waiting` (with `offer` and `notes`), `installing` |
| anything missing | Treat as unknown. Later minors add fields |

## 5. Sealed relay exchange (proposed v2)

Key: the unit's relay key as ASCII text, here `00112233445566aa`. HMAC-SHA256 throughout.

**Request.** Signed text (two lines, joined by one newline, no trailing newline):

```
companion-relay-v2
unit=0A1B2C&seq=304942678023&name=Sam&pet=3&pal=0&pn=Biscuit&v=0.13.0&bt=80&ch=0&lv=5&up=42&rs=power%20on&out=0D4E5F:0&ack=118
```

`mac` = `f38ae00d7974c2442af752852cac454280c83e8620cd638b86148cb39e6fb95f`. The body sent is the second
line with `&mac=` and that value appended.

**Answer.** Signed text: `companion-relay-v2-reply`, newline, the request's `seq`, newline, then every answer
line before the `mac` line, each with its newline:

```
ok 304942678023
f 0D4E5F 2 1 Juniper
n 0D4E5F Pickle
m 119 0D4E5F 1 40
now 1798000000
mac 49a6b3369bd9e4e2792ec96fb4e37b6406cc8d5955d7e46b096096ac3ad02dc7
```

**The app never computes or checks these.** They are here so the app's tests can prove it passes an envelope
through byte for byte: post the request body, return the answer body, compare with the fixture. Three
envelopes the relay must refuse (tampered, replayed, wrong key) are in the JSON under `relay_v2.bad`.

## 6. Owner grant (proposed)

Signed text: `companion-grant-v1`, then unit, app_id, exp, scope, epoch, one per line:

```
companion-grant-v1
0A1B2C
EBESExQVFhcYGRobHB0eHw
1805776000
manage
3
```

`mac` = `cbd5ae4ed49f3fecfa0a9b57a6a301237eab1e1398a6e73212925ae87986ae64` with the same key.

## 7. The relay today (v1)

`fixtures/relay_sync_v1.json` holds each request body and the exact answer. Summary:

| Case | Status | Answer |
|---|---|---|
| `GET /` | 200 | `companion relay ok` |
| A unit's first call | 200 | `ok` |
| A second unit calls | 200 | `ok`, `f 0A1B2C 3 0 Sam`, `n 0A1B2C Biscuit` |
| Sending two messages | 200 | `ok` and the roster. Nothing says the messages were taken except `ok` |
| The recipient's next call | 200 | the roster, then `w 0A1B2C 0 0` and `w 0A1B2C 1 0` |
| The recipient calls again | 200 | the roster only. The two messages are gone, delivered or not |
| Asking for lines and a tune | 200 | `t i ...`, `t i ...`, `t p ...`, `h Hum Along\|523:340,659:340,784:340,0:170,1047:680` (the local test stands in for the AI model, so the words are filler) |
| Talking switched off (`tk=0`) | 200 | the roster only |
| Firmware older than v0.11 (five fields) | 200 | the roster |
| A message to a unit outside the group | 200 | accepted and dropped silently |
| Wrong key | 403 | `err wrong key` |
| Unit not in the group | 403 | `err not in the group` |
| Malformed unit / key | 400 | `err bad unit` / `err bad key` |
| Body over 2,000 characters | 400 | `err too long` |
| Unknown path / wrong method | 404 / 405 | `err not found` / `err use POST` |
| Seven waiting for one unit (sent in two calls, five then two) | 200 | the roster, then the six oldest: `w 0A1B2C 0 0` to `w 0A1B2C 5 0` |
| Its next call | 200 | the roster, then the seventh: `w 0A1B2C 0 0` |
| The call after | 200 | the roster only |

The app does not call `/sync`. These are here because a simulated Companion that carries real-looking
traffic is more convincing than one that does not, and because they show the line format the sealed
version keeps.

## 8. Scenarios

**For M2, use `fixtures/ble_m2.json` and `M2_PROFILE.md`, not the list below.** The examples and scenarios
in `ble_v1.json` are independent samples of the wider 1.0 proposal: ids skip, states do not follow from one
another, and several carry open issues from review (`DEVELOPMENT_HANDOFF.md` section 10).

Nine step-by-step sequences are in `fixtures/ble_v1.json` under `scenarios`:

| Name | Covers |
|---|---|
| `first_pairing` | Discovery, Info, passkey, `hello`, first status |
| `wrong_passkey` | Failed pairing and the lock-out |
| `everyday_reconnect` | Pending connect, background wake, carry, nap, re-arm |
| `link_lost_mid_message` | A partial message must be discarded |
| `carry_while_phone_offline` | `offline`, and the same request repeated later |
| `carry_answer_lost` | The relay acted, the toy never heard: the repeat is harmless |
| `incompatible_firmware` | Refusing before pairing; `unsupported_version` |
| `toy_was_reset` | The stale-bond trap |
| `wifi_setup` | Scan, join, the two common failures |

## 9. Edge cases to test deliberately

- The toy disappears at any byte of any message, in either direction.
- The toy answers `busy` to everything for 30 seconds (it is joining WiFi).
- Two answers arrive for one request (a repeat raced the original). The second is ignored.
- `hello` succeeds, and `boot` differs from last time: discard every cached value.
- `hello` succeeds, and `unit` differs from the one stored for this peripheral: stop, and ask the owner. It
  should not be possible.
- A name containing a quote, a backslash, or (one day) a non-ASCII letter.
- `bat.pct` of -1; `pet.name` empty; `setup` false.
- A `caps` list without `relay`, `wifi` or `ota`: hide what is not there. Do not guess from `fw`.
- A network name of 32 bytes, an empty password (open network), a network with the same name listed twice.
- The phone has no internet when the toy asks to be carried; the relay takes 15 seconds to answer; the relay
  answers 500 or with HTML from something in between. Pass the status and body back as they came.
- The app is suspended between receiving a `relay.carry` request and getting the relay's answer.
- A second phone, bonded as `guest`, asks for `owner.grant`: `not_authorized`.
- An ATT payload that changes between connections (iOS decides it each time).
