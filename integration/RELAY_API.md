# The relay API

The relay is a Cloudflare Worker with a D1 database: `relay/src/index.js`, about 570 lines. Every unit talks
to it over HTTPS. It passes friends' messages, gives the creature a voice, and records how each unit is doing.

- **Part 1 documents the relay's code as it stands in this repository.** Every example in it was captured by
  running that code locally (`fixtures/relay_sync_v1.json`, rebuilt by `relay/test/capture_fixtures.mjs`).
  One difference from what is deployed, until the owner deploys again: the delivery fix of Dec 21, 2026
  (section 1.5).
- **Part 2 is proposed.** Nothing in it is built or deployed. Deploying the relay is done by the owner alone.
  **The app engineer's review (Dec 21) found it not ready:** see `DEVELOPMENT_HANDOFF.md` section 10, M4 rows.
  It will be redrawn before M4. The relay is not part of M2.

Address: `https://companion-relay.crosscutanalytics.com`

---

# Part 1: what exists (v1)

## 1.1 Endpoints

| Method and path | Does |
|---|---|
| `GET /` | Answers `companion relay ok`. A health check |
| `GET /where` | (Dec 21, for firmware v0.11.19 on) Roughly where the asking internet connection is: `ok`, then `p <lat> <lon> <region>`, the numbers rounded to a tenth of a degree. From Cloudflare's estimate for the request; nothing stored or logged; no unit ID. `404 err unknown` with no estimate, `405` for anything but GET. The app has no use for it |
| `POST /sync` | Everything else. One call does all of: check in, send messages, collect messages, get the roster, get lines to say |
| anything else | `404 err not found`. `GET /sync` answers `405 err use POST` |

There is no other API. There are no accounts, no tokens, no user logins and no admin endpoint: the owner
manages the relay with database commands (see `relay/README.md`).

## 1.2 `POST /sync`

**Request:** `Content-Type: application/x-www-form-urlencoded`, at most 2,000 characters.

| Field | Required | Meaning |
|---|---|---|
| `unit` | yes | Unit ID, six hex digits |
| `key` | yes | The unit's own secret: 16 to 64 hex digits (the firmware makes 16) |
| `name` | | Owner's first name, at most 16 characters |
| `pet` | | Creature kind: 0 dinosaur, 1 sasquatch, 2 axolotl, 3 kitten |
| `pal` | | Which of its color sets, 0 to 15 |
| `pn` | | The creature's own name, at most 12 characters (firmware v0.11 on) |
| `out` | | Messages going out: `DEST:KIND` pairs, comma-separated, at most 5 a call. `0D4E5F:0,0D4E5F:6` |
| `v`, `bt`, `ch`, `lv`, `up`, `rs`, `sk` | | The unit's report: firmware version, battery percent (-1 unknown), charging 0 or 1, level, minutes since it started, why it last restarted, a version it gave up on |
| `tk` | | `0` = the owner switched talking off. The relay then writes nothing for this unit |
| `wi`, `wp`, `wh` | | Lines wanted: to say on its own (0 to 4), to say when tapped (0 to 4), a tune to hum (0 or 1) |
| `ctx` | | What the voice may know: `pet:kitten;pep:Steady;fav:rain;mood:happy;wx:clear;hour:14;scene:desert;lv:5;doing:hanging out;season:winter;day:12;ev:had a snack~played fetch` |

**Response:** `text/plain`, one item per line. Unknown lines must be ignored by the reader.

| Line | Meaning |
|---|---|
| `ok` | First line of every successful answer. It is also the only acknowledgment that `out` was taken |
| `f <unit> <pet> <pal> <name>` | One per other member of the group |
| `n <unit> <creature's name>` | Follows that friend's `f` line if the creature has a name |
| `w <from> <kind> <age> [title\|hz:ms,...]` | One per message that was waiting. `age` is seconds since it was sent. A song may carry a tune |
| `t i <text>` / `t p <text>` | A line to say on its own / when tapped. At most 44 characters, plain ASCII |
| `h <title>\|<hz>:<ms>,...` | A tune to hum. `0` hz is a rest |
| `r <from> <kind> <text>` | What it says about a message that just arrived |

Errors are one line, `err <why>`:

| Status | Body | When |
|---|---|---|
| 400 | `err too long` | body over 2,000 characters |
| 400 | `err bad unit` / `err bad key` | wrong shape |
| 403 | `err not in the group` | the unit ID is not on the list |
| 403 | `err wrong key` | the unit ID is known with a different key |
| 404 / 405 | `err not found` / `err use POST` | |

Message kinds: 0 wave, 1 heart, 2 fart, 3 flowers, 4 ball, 5 snack, 6 song. Kinds up to 31 are passed on
unchanged, so new kinds need firmware only. Firmware shows a kind it does not know as a wave.

**A real exchange** (the others are in the fixtures file):

```
POST /sync
unit=0D4E5F&key=8899aabbccddeeff&name=Juniper&pet=2&pal=1&pn=Pickle&v=0.11.18&bt=80&ch=0&lv=5&up=42&rs=power%20on

200
ok
f 0A1B2C 3 0 Sam
n 0A1B2C Biscuit
w 0A1B2C 0 0
w 0A1B2C 1 0
```

## 1.3 Identity and authentication

- **Unit ID:** the last three bytes of the chip's address. Fixed for the life of the board. Not secret: IDs
  are in this public repository's update list and are shown on the toy.
- **Key:** 16 hex digits (64 random bits) the unit makes at its first start and saves. Sent in every request.
- **Trust on first use:** the first key the relay sees for a unit ID is the only one it accepts afterwards.
  A reflashed board has a new key and is refused until the owner deletes its row.
- **The group** is the only gate on who may enroll: a unit ID must be on the list.
- **Transport:** HTTPS. The firmware checks the relay's certificate against the core's built-in bundle, which
  needs the clock to be set.
- The gift-wrap reset **keeps the key**, so a regifted unit keeps its place. The relay cannot tell that the
  owner changed.

## 1.4 Friends and groups

- One flat group. Every unit in it sees every other unit's ID, owner's first name, creature kind, colors and
  creature name, and may send to any of them. There is no way to have two circles, block a member, or hide.
- The firmware holds at most 12 friends.
- The roster is sent in full on every call. It reflects whatever each unit last reported.

## 1.5 Message delivery

- A message is stored with its sender, kind and time, then handed to the recipient on one of its next calls
  and **deleted in the call that hands it over**.
- **An answer carries at most six waiting messages, oldest first. The rest stay waiting** and come with the
  following calls (a unit that is awake calls about once a minute). Nothing is dropped for being one too
  many. Six is what every firmware so far reads from one answer; it ignores further `w` lines.
- Limits on sending: 5 messages a call, 30 an hour per unit. A message not collected in 14 days is deleted.
- **Fixed Dec 21, 2026 (in the code; in service once deployed).** Before, an answer carried up to 20 waiting
  messages and deleted them all, and only the newest 20 were kept. A unit with more than six waiting lost
  everything after the sixth, and one with more than 20 lost the oldest too. Found in the app engineer's
  review. `relay/test/run.mjs` and the rig (`friends: more than six messages waiting at the relay`) now
  check 7, 8, 10, 25 and 28 waiting.
- A message to a unit outside the group is dropped silently.

## 1.6 The voice

- For units on the `talk_units` list, when asked (`wi`, `wp`, `wh`, a song going out, or messages arriving),
  the relay makes one call to an AI model (Claude Haiku) and returns lines, a tune, and reactions.
- At most 40 model calls per unit per day.
- **Sent to the model:** creature kind and name, a personality word, mood, weather, hour, scene, level,
  season, friends' creatures ("Biscuit the kitten", or "a kitten"), its last 12 lines, and up to five
  fixed-wording events from the last three hours. No unit ID, no location, no sound.
- **No person's name goes to the model, the unit's own owner's included** (Dec 21, the owner's decision): the
  relay swaps in the friend's creature wherever a friend's owner's name appears in reported events or earlier
  lines (so this holds for firmware older than v0.11.19 too), and "my person" for the unit's own owner.
- **Switching talking off deletes** the lines stored for that unit (`tk=0` after `tk` on), at that check-in. A friend
  whose owner has talking switched off (`tk=0`) is described only as "a friend". A unit with `tk=0` causes no
  model call.
- **Every line is checked before a unit sees it:** plain letters, 44 characters, and four word lists (never
  say; needy; prying; pushy), plus no repeats. A failed line is logged with the reason and not sent.
- Three off switches: the owner's tick box (`tk=0`), the relay's per-unit list, and one setting that silences
  every unit.
- The relay keeps each unit's last 300 lines, to read back and to stop it repeating itself.

**For the app:** the model's key is a Worker secret. It is never in firmware and must never be in the app.
The app never calls a model directly for anything a creature says: only relay-checked lines reach a toy.

## 1.7 Telemetry

There is no telemetry endpoint. Each call's report overwrites that unit's row in the `units` table: last
seen, firmware version and when it was first seen, battery, charging, level, uptime, restart reason, a
skipped update, creature name, talk switch. Only the latest report is kept. The owner reads it with database
queries.

## 1.8 Database

| Table | Holds |
|---|---|
| `units` | one row per unit: `id`, `key`, names, kind, colors, `seen`, hourly send count, daily model-call count, and the report columns |
| `waves` | messages waiting: `dest`, `src`, `kind`, `at`, `data` (a song's tune) |
| `lines` | the voice log: `unit`, `at`, `kind`, `text` |
| `settings` | `group`, `talk_units`, `talk`: changed with a database command, effective on the next call |

## 1.9 Limitations (candid)

1. **A lost answer loses messages.** Waiting messages are deleted as the answer is written. If the answer
   does not arrive (WiFi drops, the unit naps mid-request), they are gone. Nothing tells either side. Since
   the delivery fix that is at most six at a time, not twenty. Section 2.2 is the cure.
2. **A lost answer can duplicate sends.** `ok` is the only acknowledgment. If it is lost, the unit sends
   again and the friend gets two.
3. **No message has an ID.** Neither problem above can be fixed by the reader.
   Also: `ok` covers the whole call, including sends the relay did not take (over the hourly limit, a
   friend outside the group), and the toy then counts them as sent.
4. **The key travels in every request,** and the relay stores it as plain text. Anyone who can read one
   request body can be that unit forever. Over direct HTTPS that is the relay and the unit. Through a phone
   it would also be the app, which is why Part 2 exists.
5. **Enrollment is first come, first served** for any unit ID on the list that has not called yet.
6. **One group, no boundaries inside it.** First names of everyone, including children, go to every member.
7. **No notion of an owner.** Nothing ties a unit to a person, so nothing can be granted to "the owner's
   phone" today.
8. **Latency is the toy's sleep.** A unit calls once a minute while awake, backs off to 20 minutes when a
   call fails, and not at all while napping. A message can sit for hours.
9. **No push.** The relay cannot reach a unit or a phone.
10. **2,000 characters a request.** Enough for a check-in. Not enough for a backup.
11. **It runs on one Cloudflare account** with a custom domain, so it can move without a firmware change.

## 1.10 Added Dec 23, 2026: house cards, visits, the meeting place (firmware v0.11.20)

Additive, and live on the relay since Dec 23. The full contract is `docs/visits.md`; the relay's own README has
the detail. A call without the new `sc` field is answered byte for byte as before.

- **`POST /sync`, three more optional fields:** `sc` (the scene the toy's world is in, 0 to 15), `ht` (the hat it
  has on, 0 to 63), `bs` (its best hop score, 0 to 9999). A unit that sends a valid `sc` has a "house card".
- **Two more reply lines,** only to a caller that sent `sc`: `c <id> <scene> <level> <hat> <best>` after a
  friend's `f` and `n` lines (that friend's card), and `p <count>` (how many other units of the group are in
  the meeting place now).
- **Message kinds 7 to 14:** 7 is a visit, 8 + g is a visit that left thing g (g is one of kinds 0 to 6).
  Delivered like any message. Firmware before v0.11.20 shows them as a wave.
- **`POST /meet`:** fields `unit`, `key`, `x`, `e`, `n`, `bye`. Same checks as `/sync`, but it never enrols a
  unit. Answers `ok` and up to six `m <id> <pet> <pal> <hat> <x> <e> <n> <age>` lines for the group's units heard
  from in the last 20 seconds. It calls no AI model and logs nothing.
- **New columns on `units`:** `sc`, `ht`, `bs`, `meet_at`, `meet_x`, `meet_e`, `meet_n`, `meet_w`.
- **What the friends group newly sees of a unit:** its scene, level, hat and best score; and, while it has the
  meeting place open, that it does, where its creature stands and the last thing it did. The scene can hint at
  a part of the country. There is no per-owner switch for any of this yet.
- **For the app:** nothing here is needed by the M2 profile. If the app ever shows friends, a card is the data
  for drawing a friend's room.

## 1.11 Added Dec 24, 2026: tic-tac-toe (firmware v0.11.22)

Additive. The contract is `docs/tictactoe.md`. A call without `sc` is answered byte for byte as before; a call
with `sc` gains one number on each `c` line.

- **`POST /sync`, one more optional field:** `gm` (0 to 15; 1 means "this toy can play tic-tac-toe").
- **The `c` line has a sixth number:** `c <id> <scene> <level> <hat> <best> <games>`, that friend's `gm`.
  Firmware v0.11.20 and v0.11.21 read the first five and ignore it.
- **Message kinds now run to 63** (it was 31). Kinds 15 to 63 are game kinds: 15 a new game, 16 start over,
  17 the game is off, 20 to 55 a move. They are delivered like any message but counted on their own allowance
  (600 an hour per sender) and never against the 30 an hour; the voice writes nothing about them.
- **New columns on `units`:** `gm`, `game_at`, `game_n`.
- **Still true, and it matters more for a game:** the relay does not wait for a toy to confirm it received a
  message. An answer lost in transit loses the messages in it (up to six). The toys notice a board that no
  longer matches and call the game off.

---

# Part 2: proposed (v2)

Design goals, in order:

1. Gift units on v0.11 keep working untouched. `/sync` stays exactly as it is.
2. A phone can carry a unit's traffic **without being able to read meaning into, alter, forge or replay it**.
3. Fix lost and duplicated messages while we are in there, because a phone in the middle makes lost answers
   more common.
4. Add nothing the first app release does not need.

## 2.1 Sealed exchange: `POST /v2/sync`

The same fields as `/sync`, with three changes:

- **No `key` field.** Instead a counter and a signature.
- **`seq`**: a whole number that only goes up for this unit (the firmware uses its saved start-up count
  times 2^32 plus a count since start-up, so only one write to the settings store per start-up).
- **`ack`**: the highest message number the unit has safely stored (see 2.2).

```
unit=0A1B2C&seq=304942678023&name=Sam&pet=3&pal=0&pn=Biscuit&v=0.13.0&bt=80&ch=0&lv=5&up=42&rs=power%20on&out=0D4E5F:0&ack=118&mac=<64 hex>
```

`mac` = HMAC-SHA256, keyed with the unit's existing key (its 16 characters as ASCII bytes), over the text
`companion-relay-v2` + newline + everything before `&mac=`. **The relay already holds every unit's key, so
no unit has to enroll again.**

The answer is the same line format, signed too:

```
ok 304942678023
f 0D4E5F 2 1 Juniper
n 0D4E5F Pickle
m 119 0D4E5F 1 40
now 1798000000
mac <64 hex>
```

The last line is HMAC-SHA256 with the same key over `companion-relay-v2-reply` + newline + the request's
`seq` + newline + every line before it. A unit ignores an answer whose `mac` is wrong or whose `seq` is not
the one it just sent.

Rules at the relay:

| Request `seq` | Relay does |
|---|---|
| Higher than the last one seen | Acts on it, stores the answer text, returns it |
| Equal to the last one seen, same `mac` | **Returns the stored answer again and does nothing else.** This is the safe retry |
| Lower | `403 err stale seq` |
| `mac` wrong | `403 err bad mac` |

New lines: `m <n> <from> <kind> <age> [data]` replaces `w` and carries a message number; `now <utc>` gives a
unit without a clock the time (a phone-carried unit may have no other way to get it).

Test numbers for both sides are in `fixtures/ble_v1.json` under `relay_v2`.

**What a carrier can and cannot do.** A phone (or anything else) holding a sealed request can deliver it,
delay it, or drop it. It cannot change a field, invent a request, reuse an old one, or fake an answer. It
can read it: the contents are first names, creature details and message kinds, which the phone's owner
already sees on the toy. Nothing in a sealed request is secret from the owner; the key never appears.

## 2.2 Delivery that survives a lost answer

- Each stored message gets a number (the `waves` table already has one).
- The relay keeps delivering a message until a later request's `ack` covers it, then deletes it.
- The unit drops any `m` whose number is not above the highest it has stored. So a repeat is harmless.
- For sends: because a repeated `seq` returns the stored answer without acting, a unit that did not hear
  `ok` simply repeats the same request, and nothing is sent twice.

## 2.3 The phone as a gateway

```
toy  --(BLE: relay.carry, sealed request)-->  app  --(HTTPS POST /v2/sync, body unchanged)-->  relay
toy  <--(BLE: sealed answer)----------------  app  <--(200, body unchanged)-------------------  relay
```

- The app posts the envelope as the request body with `Content-Type: application/x-www-form-urlencoded` and
  returns the status and body exactly as received.
- The app needs **no credential of its own** to do this. Authentication is the unit's, end to end.
- The app must not retry a carry on its own once it has an answer of any kind. Retrying is the toy's job,
  with the same `seq`.
- The app must not cache envelopes across app launches, and must not log them in full.
- No server secret is involved: the relay's address is public, and the model's key stays in the Worker.
- If the app is modified, or another app copies the protocol, the worst it can do is refuse to carry.

**This is the whole relay change the first app release needs.**

## 2.4 App access (later; proposed in outline)

For screens that work when the toy is not nearby ("last seen 2 hours ago, battery 40%, update waiting"), and
for backups, the app needs to call the relay itself. It gets that right from the toy, never from a password.

1. Over an encrypted, paired link the app sends `owner.grant` with a random `app_id` it made and keeps in the
   Keychain. The toy asks for a tap on its own screen.
2. The toy returns a **grant**: `unit`, `app_id`, `exp` (at most 90 days), `scope`, `epoch`, and an
   HMAC-SHA256 with the unit's key over `companion-grant-v1` + newline + those five values, one per line.
3. `POST /v2/app/enroll` with the grant. The relay checks the signature, the expiry, and that `epoch` is the
   unit's current one, and returns a random bearer token bound to that unit, app and scope.
4. `GET /v2/app/unit` with the token returns that one unit's report row (never its key, never other units).

Revoking: a gift-wrap reset raises the unit's epoch, reported in its next sealed request. The relay then
drops every token and grant below it. Bonds removed on the toy do the same for that `app_id`.

Scopes: `manage` (read the unit's own report). `backup` (2.5). Nothing an app token can do changes a unit's
progress or sends a message as it.

## 2.5 Diary backups (planned; shape open)

Decided in principle: each unit keeps a copy of its diary on the relay, so a dead board does not lose a
creature's history. Not designed in detail. The constraints that are firm:

- Written only by the unit itself, sealed, to a `PUT /v2/backup` with a larger size limit (the diary is about
  1.8 KB today, perhaps 4 KB with the scrapbook's blocks).
- Dates, counts and unit IDs. No typed text, no names beyond what the relay already holds.
- A gift-wrap reset must cut the new owner off from the old owner's backup (the epoch again).
- **Restoring onto a different board is the hard case:** the new board has a new unit ID and key. The
  proposal is that the app, holding a `backup`-scope grant from the old unit, vouches for the move, and the
  new unit confirms on its own screen. If the old board died before granting, there is no proof of
  ownership, and a human (the relay's owner) has to approve. This needs a decision.
- Restoring never overwrites: see the merge rules in `DATA_MODEL.md`.

## 2.6 What is not proposed

- Push notifications. They would need an Apple push key on the relay and a reason to interrupt someone, and
  the product's rule is that it does not nag.
- Reading friends' messages or sending them from the app. Messages belong to the toys in the first release.
- Accounts, email addresses, passwords. A toy in the hand is the credential.
- Any audio endpoint.

## 2.7 Compatibility plan

| Step | Units on v0.11 | Units with v2 firmware |
|---|---|---|
| Relay gains `/v2/sync` | unchanged, use `/sync` | use `/v2/sync` over WiFi and through a phone |
| A unit that goes back to older firmware after a failed update | | keeps working: `/sync` still accepts its key |
| Much later | `/sync` is retired only when no unit has used it for 90 days | |

One relay deploy adds 2.1 to 2.3. They are additive: nothing existing changes, and the relay's tests grow
the same fixtures this folder ships.
