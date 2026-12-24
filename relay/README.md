# Companion relay

A small Cloudflare Worker that passes friend messages between companions in different homes, keeps an eye on
how each unit is doing, and (where switched on) gives each creature a voice. Each companion talks out to it
over its own WiFi, so nobody has to be on the same network.

- `GET /where` (for firmware v0.11.19 on) answers roughly where the asking internet connection is, for the
  weather when no city was typed in: `ok`, then `p <latitude> <longitude> <region>`, both numbers rounded to a
  tenth of a degree (about 11 km). It reads Cloudflare's own estimate for the request, stores nothing, logs
  nothing, and needs no unit ID. `err unknown` (404) when Cloudflare has no estimate.
- The main endpoint is `POST /sync`. The companion sends its unit ID, its key, its owner's first name, its creature
  and the creature's own name, any messages going out, and (firmware v0.11 on) a short report on itself. It
  gets back the rest of the group and any messages waiting for it.
- From firmware v0.11.20 a creature can visit a friend's house, and there is one shared meeting place
  (`POST /meet`). Both are described under "Visits and the meeting place" below.
- From firmware v0.11.22 two friends can play tic-tac-toe, a move at a time, each move a message. See
  "Tic-tac-toe" below.
- Only the unit IDs in the group are let in.
- Each companion makes up its own key the first time it calls. The relay remembers it and refuses that
  unit ID with any other key ("trust on first use"). The gift-wrap reset keeps the key.
- Nothing free-form passes between homes: a message is a number (0 wave, 1 heart, 2 fart, 3 flowers, 4 ball,
  5 snack, 6 song; from firmware v0.11.20 also 7, a visit that left nothing, and 8 to 14, a visit that left
  a wave, a heart, a fart, flowers, a ball, a snack or a song; from firmware v0.11.22 also 15 to 63, which
  are kept for games; numbers up to 63 are passed on, so new kinds need only a firmware update), plus the
  owner's first name (at most 16 characters) and the creature's name (at most 12) from the setup page.
- Limits: 5 messages sent per check-in, 30 an hour per companion, kept 14 days. A check-in collects at most 6
  waiting messages, oldest first; any more stay waiting for the next check-ins (the firmware reads six from
  one answer). Nothing is dropped for being one too many. A visit is a message and counts like any other.
  A game's messages (kinds 15 to 63) are the one exception to the 30 an hour: they have an allowance of
  their own, 600 an hour per companion, and do not count toward the 30.
- Older firmware keeps working: every field added since v0.8 is optional, and firmware ignores reply lines
  it does not know.
- Storage: a D1 database (four small tables, made and brought up to date automatically). It fits easily in
  Cloudflare's free plan.

**What never reaches the relay:** anything from the microphone (sound is only ever measured on the device),
the WiFi name or password, the city, and the birthday.

**What newly reaches the relay from firmware v0.11.20:** with every check-in, the scene the toy's world is in,
the hat its creature has on, and its best hop score (its level was already sent, and is now shown to its
friends as well, since it decides the furniture in its room). And only while the meeting place is open on the toy: that
it is open, where its creature stands in it, and the last thing it did there. Its friends in the group are
shown these; nobody else is. Nothing typed by a person is among them, and the local hour is not sent. One
thing to know about the scene: unless its owner picked one on the setup page, a toy picks its scene from the
state it is in, so a scene can hint at a part of the country (desert, northwest, beach, or anywhere else).

**What newly reaches the relay from firmware v0.11.22:** with every check-in, that the toy can play
tic-tac-toe (one number), which its friends in the group are shown; and, while a game is on, its moves,
each one a number, which go to the friend it is playing and to nobody else. No words.

## Deploy

The database already exists (`companion-relay`, made Dec 12 in the account with the Arizona Painting
workers), and `wrangler.toml` points at it and at `companion-relay.crosscutanalytics.com`.

**From a computer with Node.js:**

```
cd relay
npm install
npx wrangler login      # opens the browser; pick the account that has crosscutanalytics.com
npx wrangler deploy
```

**Or in the Cloudflare dashboard (works from a phone, fiddly):** Workers & Pages > Create > Worker named
`companion-relay` > Edit code > paste `src/index.js` > Deploy. Then in its Settings: Bindings > add D1,
variable name `DB`, database `companion-relay`; Variables > `GROUP` = the unit IDs, comma-separated;
Domains & Routes > add custom domain `companion-relay.crosscutanalytics.com`.

Check: https://companion-relay.crosscutanalytics.com should say `companion relay ok`. The firmware
(v0.8.0 on) already uses that address.

### Deploying the version with visits and the meeting place (for firmware v0.11.20)

Deploy the relay first, and publish the firmware after. The new relay answers older firmware exactly as the
old one did, so the order relay-then-firmware is safe; firmware v0.11.20 against the old relay would find no
cards and no meeting place.

```
cd relay                # in the repository, on the commit that has this version of the relay
npm install
npm test                # must end "0 failed"
npx wrangler login      # only if this Mac is not logged in; pick the account that has crosscutanalytics.com
npx wrangler deploy
```

Nothing is run on the database by hand. At the first check-in the new relay answers (or the check below,
whichever comes first) it adds eight columns to the `units` table by itself: `sc`, `ht`, `bs` and five that
start `meet_`. Every row already there is kept as it is. No setting changes, and the API key stays as it is.

Then check, from the same Terminal:

```
curl -s https://companion-relay.crosscutanalytics.com/
curl -s -X POST -d "unit=000000&key=0000000000000000" https://companion-relay.crosscutanalytics.com/meet
npx wrangler d1 execute companion-relay --remote --command "SELECT id, name, fw, sc, ht, bs, meet_at, datetime(seen, 'unixepoch') AS seen FROM units ORDER BY id"
```

- The first says `companion relay ok`.
- The second says `err not in the group`: that is the new relay (the old one says `err not found`). It asks
  as a made-up unit that is not in the group, so it changes nothing a toy can see; it also makes the relay add
  its new columns there and then, if no toy has called yet.
- The third lists every unit as before, with `sc` at -1 and the rest at 0 until a unit on v0.11.20 checks in.

To go back: `npx wrangler rollback` puts the previous version of the relay in place. The new columns can stay;
the old relay does not look at them.

### Deploying the version with tic-tac-toe (for firmware v0.11.22)

The steps are the same, in the same order: the relay first, the firmware after. The new relay answers firmware
v0.11.21 and earlier as the old one did (a sixth number at the end of each `c` line is the one difference, and
v0.11.20 and v0.11.21 read five and stop). Firmware v0.11.22 against the old relay would find no friend that
can play and would never offer the board.

```
cd relay                # in the repository, on the commit that has this version of the relay
npm install
npm test                # must end "0 failed"
npx wrangler login      # only if this Mac is not logged in; pick the account that has crosscutanalytics.com
npx wrangler deploy
```

Nothing is run on the database by hand. At the first call the new relay answers it adds three columns to the
`units` table by itself (`gm`, `game_at` and `game_n`) and one index to the `waves` table (`waves_at`, for the
clean-up of messages that waited too long). Every row already there is kept as it is. No setting changes, and
the API key stays as it is.

Then check, from the same Terminal:

```
curl -s https://companion-relay.crosscutanalytics.com/
curl -s -X POST -d "unit=000000&key=0000000000000000" https://companion-relay.crosscutanalytics.com/meet
npx wrangler d1 execute companion-relay --remote --command "SELECT id, name, fw, sc, gm, game_n, datetime(seen, 'unixepoch') AS seen FROM units ORDER BY id"
```

- The first says `companion relay ok` and the second `err not in the group`, as before. Neither tells the new
  relay from the old one, but the second makes the new relay add its columns there and then.
- The third is the one that tells them apart. On the new relay it lists every unit. `gm` is 0 until a unit
  on v0.11.22 checks in, and `game_n` is 0 until that unit sends a game's message. If it says
  `no such column: gm`, the relay that answered the second command was still the old one.

To go back: `npx wrangler rollback`, as above. The three columns and the index can stay: the old relay works
on a database that has them (the test runs it that way).

## Visits and the meeting place (firmware v0.11.20 on)

**A house card.** Three more optional fields on `/sync`, beside `lv`:

| Field | Meaning | Accepted |
|---|---|---|
| `sc` | the scene its world is in | 0 to 15 |
| `ht` | the hat it has on right now | 0 to 63 |
| `bs` | its best hop score | 0 to 9999 |

A unit whose latest check-in carried `sc` has a card. A field that is missing, out of range, or not a plain
whole number is treated as not sent, and the rest of the check-in goes ahead as before. A unit that stops
sending `sc` (it went back to older firmware) stops having a card.

For each friend that has a card, the answer carries one more line, after that friend's `f` (and `n`) line:

```
c <id> <scene> <level> <hat> <best> <games>
```

`level` is the `lv` the friend last sent. A value that was not sent is 0. The line goes only to a unit whose
own check-in carried `sc`. No `c` line for a friend means its house cannot be visited. (`games`, the sixth
number, came with firmware v0.11.22: see "Tic-tac-toe" below. Firmware v0.11.20 and v0.11.21 read the first
five numbers and stop.)

**A visit is a message.** Kind 7 is "came by, left nothing"; kinds 8 to 14 are "came by and left" a wave, a
heart, a fart, flowers, a ball, a snack or a song (8 plus that thing's own number). They go out in `out=` and
arrive in `w` lines like any other message, under the same limits. The voice says nothing about a visit, and a
visit that leaves a song carries no written tune (the toy plays its own).

**Older firmware is answered exactly as before.** A check-in without `sc`, which is every check-in from
firmware v0.11.19 and earlier, gets byte for byte the answer the relay gave before visits: no `c` line, no
`p` line. That includes one corner. Older firmware shows a kind it does not know as a wave, and the relay
still gives it a line about a wave for such a message, as it always has. (A unit on v0.11.20 never offers a
visit to a friend without a card, so this should not come up.)

**The meeting place: `POST /meet`.** One shared place. While a toy has it open it calls every 4 seconds or so:

| Field | Meaning | Accepted |
|---|---|---|
| `unit`, `key` | as for `/sync` | the unit must be in the group and the key must be the one the relay holds |
| `x` | where its creature stands, across the 240-wide canvas | 0 to 239 |
| `e` | the last thing it did, as a message kind | 0 to 6 |
| `n` | a counter that goes up by one with each new thing it does | 0 to 255 |
| `bye` | `1` when it leaves | only `1` |

The answer is `ok`, then one line for each other unit of the group heard from in the last 20 seconds, at most
six, the most recently heard from first:

```
m <id> <pet> <pal> <hat> <x> <e> <n> <age>
```

`pet`, `pal` and `hat` are what that unit last told `/sync`; `age` is whole seconds since it was heard from.

- `/meet` never enrols a unit and never sets a key. A unit the relay has not seen is refused like a wrong key
  (`err wrong key`, 403): it must call `/sync` first. Everything else is refused as `/sync` refuses it.
- `x`, `e` or `n` that is missing or out of range is treated as not sent: the unit is still there, with what
  it last said (0 if it had said nothing).
- The relay writes a unit's place to the database at most once every 2 seconds. A call that comes sooner is
  still answered, from what is stored. `bye=1` is the one exception: it takes the unit out at once.
- It asks Claude nothing and writes nothing to the `lines` log.
- **What the relay keeps** is the latest only, in that unit's row: when it was last heard from in the place,
  `x`, `e`, `n`, and when it last wrote them. No history. After `bye` they are cleared at once. Otherwise
  they are cleared once the unit has not been heard from in the place for 60 seconds. The relay only runs
  when a unit calls, so that happens at the first call from any unit after the 60 seconds are up.

**Who is there, told on an ordinary check-in.** One more line, only to a unit whose check-in carried `sc`, and
only when the count is above zero:

```
p <count>
```

`count` is how many other units of the group were heard from in the meeting place in the last 60 seconds. No
line means nobody is there. (`GET /where` also answers with a `p` line. That is a different address with a
different meaning.)

## Tic-tac-toe (firmware v0.11.22 on)

Two friends play on a three-by-three board. Each toy keeps its own copy of the board, and a move travels as a
message. The relay knows no rules and keeps no board: to it a move is a number, passed on like any other.

**Who can play.** One more optional field on `/sync`:

| Field | Meaning | Accepted |
|---|---|---|
| `gm` | what it can play: 1 = tic-tac-toe | 0 to 15 |

A value that is missing, out of range, or not a plain whole number counts as 0, and the rest of the check-in
goes ahead as before. Like the card, it is whatever the unit's latest check-in said. It is passed on as the
sixth number on that unit's `c` line (0 for a friend that never said it can play), so only a unit with a card
can be seen to play. A toy offers the board only for a friend whose `c` line says 1 or more, and the relay
holds to the same rule by itself: see the first point below.

**A game's messages.** Kinds 15 to 63 are kept for games (15 a new game, 16 let us start over, 17 the game is
off, 20 to 55 a move; the rest are spare). The relay passes on kinds up to 63 and refuses anything above.

- **A game's message is only taken for a unit that plays.** If the unit it is for did not say `gm` of 1 or
  more at its latest check-in (or has never checked in), the message is dropped as it comes in, whoever sent
  it, and uses up none of the sender's allowance; the rest of the check-in goes ahead. So a toy on older
  firmware, which would show every one of them as a wave, is never handed one. What was already waiting for
  a unit when it stops saying it plays is left and handed over as ever.
- They go out in `out=` and arrive in `w` lines like any other message: oldest first, six to an answer, in the
  order they were sent, a game's messages and others in one line together. They are kept 14 days.
- The limit of 5 messages a check-in covers every kind together.
- They do not count toward the 30 messages an hour. They have an allowance of their own: 600 an hour per
  sender, with its own hour, kept in `game_at` and `game_n` the way `sent_at` and `sent_n` keep the other.
  Neither allowance is touched by a message of the other sort. A message over its allowance is dropped and
  the rest of the check-in goes ahead.
- The voice has nothing to do with them: see "Its voice" below.
- **An answer that is lost takes its messages with it.** The relay counts a message as delivered when it puts
  it in an answer, and deletes it then; a toy does not confirm what it received. If a toy never gets the
  answer (its WiFi dropped at that moment), the moves in it are gone, and the two boards no longer agree. The
  firmware's rules deal with that (a move that does not fit calls the game off). This is as it has always
  been for every kind of message.

**Firmware v0.11.21 and earlier is answered as before.** A check-in without `sc` gets byte for byte the answer
it got before games. One with `sc` gets the same answer with a sixth number at the end of each `c` line.
`/meet` and `/where` are unchanged. And a unit that does not say it plays is never handed a game's message:
its answers are what the relay before games gave when nobody sent one.

## Settings (changed without deploying)

Three settings live in the database, in the `settings` table, and take effect on the very next call:

| Setting | What it is | With no row |
|---|---|---|
| `group` | the unit IDs let in, comma-separated | `GROUP` in `wrangler.toml` |
| `talk_units` | the units that get the voice (`*` = all, empty = none) | `TALK_UNITS` in `wrangler.toml` |
| `talk` | `off` silences the voice for every unit at once | on |

A row in the table wins over `wrangler.toml`; delete the row to go back to the file's value. To set one:

```
npx wrangler d1 execute companion-relay --remote --command "INSERT INTO settings (k, v) VALUES ('group', '774924,D0C258,ABC123') ON CONFLICT(k) DO UPDATE SET v = excluded.v"
npx wrangler d1 execute companion-relay --remote --command "INSERT INTO settings (k, v) VALUES ('talk', 'off') ON CONFLICT(k) DO UPDATE SET v = excluded.v"
npx wrangler d1 execute companion-relay --remote --command "SELECT * FROM settings"
```

(The same statements work in the dashboard: Storage & Databases > D1 > companion-relay > Console.)

## How each unit is doing

From firmware v0.11 every check-in carries a short report, kept in the `units` table (one row per unit, the
latest report only):

```
npx wrangler d1 execute companion-relay --remote --command "SELECT id, name, pname, fw, datetime(fw_at, 'unixepoch') AS fw_since, bat, chg, lv, up, rs, skip, talk, datetime(seen, 'unixepoch') AS seen FROM units ORDER BY id"
```

| Column | Meaning |
|---|---|
| `fw`, `fw_at` | firmware version, and when the relay first saw that version (empty = older than v0.11) |
| `bat`, `chg` | battery percent (-1 = none or not read yet) and whether it was charging (the percent reads high then) |
| `lv`, `up` | its level, and minutes since it last started |
| `rs` | why it last restarted: `power on`, `updated over the air`, `CRASH`, `FROZE (watchdog)`, `BROWNOUT (battery too low)`, or `v0.11.1 would not start; back on this one` |
| `skip` | a version it gave up on, after it would not start twice (it will not try that one again) |
| `pname`, `talk` | its creature's name, and 0 if its owner switched talking off |
| `seen` | when it last checked in (times are UTC) |
| `sc`, `ht`, `bs` | its house card (firmware v0.11.20 on): scene, hat and best hop score. `sc` is -1 for a unit with no card |
| `meet_at`, `meet_x`, `meet_e`, `meet_n`, `meet_w` | the meeting place: when it was last heard from there (0 = not there), where it stands, the last thing it did, its counter, and when the relay last wrote these |
| `gm` | what it can play (firmware v0.11.22 on): 1 = tic-tac-toe, 0 = nothing |
| `sent_at`, `sent_n` | the 30 messages an hour: when its hour started, and how many it has sent in it |
| `game_at`, `game_n` | the same for a game's messages (600 an hour) |

To see who has a card, and who is in the meeting place right now:

```
npx wrangler d1 execute companion-relay --remote --command "SELECT id, name, fw, sc, lv, ht, bs, meet_at, meet_x, meet_e, meet_n FROM units ORDER BY id"
```

A unit that updated shows the new `fw` within a minute or two of restarting. One that could not start an
update shows the old version again and says so in `rs`.

## Its voice (lines and tunes by Claude)

For units in `talk_units`, the relay asks Claude (`MODEL`, Claude Haiku) for short lines, reactions to
friends' messages, and little tunes. It needs an Anthropic API key, kept as a Worker secret, never in a file:

```
npx wrangler secret put ANTHROPIC_API_KEY     # paste the key when asked
npx wrangler deploy
```

- A companion asks only when it is running low on lines, so a typical unit causes a handful of calls a day; the
  relay allows at most 40 per unit per day (`TALK_PER_DAY`). Roughly 150 calls a day for 10 units comes to
  about a dollar a month at Haiku's prices.
- **Sent to Claude:** the creature's kind and its own name, personality, mood, the weather, the hour, the
  scene, its level, the season, its friends' creatures (each as "Biscuit the kitten", or "a kitten" when the
  creature has no name), and the last 12 things it said. **No person's name is sent, the unit's own owner's
  included** (Dec 21): where a friend's owner's name appears in what an older firmware reports, or in a line
  the creature said before, the relay swaps in that friend's creature first, and its own owner's name becomes
  "my person". The creature is told it knows nobody's name. When an owner switches talking off, the lines
  the relay has stored for that unit are deleted at that check-in. A friend whose owner has switched talking off ("Let it
  talk" unticked) is not described at all: it is "a friend", with no name and no kind, and a unit whose own
  talking is off causes no call to Claude whatever it sends. From firmware v0.11.1 on, also the last few things that happened to it in its world (up to
  five, from the last three hours, in the firmware's own fixed wordings, such as "had a snack" or "got a
  heart from Biscuit") and how many days it has been around. Each of those is checked like a line before it is
  passed on. Nothing else: no sound, no location, no unit ID. A low mood is passed on as "low on energy", never as sadness.
- **Three ways to switch it off.** An owner can untick "Let it talk" on the setup page: that unit then asks
  for nothing, and the relay writes nothing for it and holds back anything written for it (a song from a
  friend arrives without its written title and tune). Leaving a unit out of `talk_units` does the same from
  here. And `talk` = `off` silences every unit at once. In every case the creature simply does not speak (all
  of its speech-bubble lines come from here), exactly as when it has no WiFi; everything else about it carries
  on, and a song plays one of the tunes built into the toy.
- **Everything is checked before a unit sees it.** Plain letters only, at most 44 characters, and then four
  lists (whole words and phrases, in `src/index.js`):
  - `NEVER`: violence, frightening things, illness, drink and drugs, grown-up and rude words, unkind
    words, religion (and Santa), anything about being an AI or about the internet, phones or money;
  - `NEEDY`: nothing clingy, lonely or guilt-tripping, no remarks about being left or about how long
    anyone was away, no demands for attention;
  - `PRYING`: no questions about the person, their family or their home, and no secrets;
  - `PUSHY`: no dares, and nothing that tells anyone to go somewhere or stay up.

  The lists are strict on purpose. A line that fails costs nothing (two spare lines are asked for each time).
- **Names are not judged by the lists.** A creature called Monster or Whiskey, or an owner called Jesus, can
  still be named. A line is checked with the names the relay already carries (the owner's, the creature's, and
  their friends') blanked out as whole words, so the rest of the line has to pass like any other.
- **It does not go round in circles.** A line it has said recently is dropped, and so is a line built on a
  word that turns up in three or more of its last 30 lines (the model is told which words those are). Three
  small things to think about are drawn at random each time, and its favorite weather, the scene and the
  weather are only mentioned to the model some of the time.
- The owner's name appears in at most one line of each batch (extra ones are dropped).
- Tunes are checked too (C4 to C6, at most 20 notes, about 6 seconds, and the title against the lists).
- **Visits.** The voice has names for kinds 0 to 6 only. For a unit on firmware v0.11.20 nothing is asked of
  Claude, and nothing is said, about a visit or any other kind without a name. A visit that leaves a song
  (kind 14) gets no written tune. The meeting place never involves Claude at all.
- **Games.** The same goes for a game's messages (kinds 15 to 63): for a unit with a card nothing is asked of
  Claude and nothing is said about a move, and no tune is ever written for one. A game costs no call to
  Claude at all.
- **Reading it back.** The last 300 entries for each unit are kept in the `lines` table:

  ```
  npx wrangler d1 execute companion-relay --remote --command "SELECT unit, kind, text FROM lines ORDER BY n DESC LIMIT 200"
  npx wrangler d1 execute companion-relay --remote --command "SELECT unit, text FROM lines WHERE kind = 'x' ORDER BY n DESC LIMIT 100"
  ```

  kind: `i` said on its own, `p` said when tapped, `h` a hum's title, `r` a reaction, `s` a song's title, and
  `x` a line that was turned down, with the reason in front (`unfit`, `needy`, `prying`, `pushy`,
  `said before`, `again (word)`). The second command is the one to read when a list seems too strict.

## Adding a companion later

Add its unit ID to the `group` setting (see Settings above). No deploy needed.

## A reflashed board is refused ("wrong key")

Its old key is lost. Let it start over by deleting its row:

```
npx wrangler d1 execute companion-relay --remote --command "DELETE FROM units WHERE id = '774924'"
```

## Test

`npm test` runs the relay locally (Miniflare, with a local D1 database, and a stand-in for Claude) and checks
it: the roster and names, keys, the group, messages out and in and delivered once, the limits, each unit's
report, the settings table, the three ways to switch the voice off, and the lists, line by line (ordinary
lines that must get through, lines of each kind that must not, and lines that mention names).

Visits and the meeting place are checked with a clock the test sets (the relay is run behind a few lines that
take the time from a header of the request; the relay itself is unchanged and knows nothing of it). That is
how the 2 seconds between writes, the 20 seconds a unit is shown, the 60 it is counted, the hour and the 14
days are each checked to the second.

**Older firmware.** `test/relay_before_visits.js` is the relay exactly as it was before visits. The test runs
it beside the new one: the old one first works alone, its database is copied to the new one as a deploy would
find it, and from there every call is made to both at the same moment. Wherever a call carries no valid `sc`,
the two answers must be the same, byte for byte, whatever the units on v0.11.20 did in between. The recorded
answers in `integration/fixtures/relay_sync_v1.json` are replayed against the new relay as well. Do not edit
`test/relay_before_visits.js`: the test fails if a byte of it changes.

**Tic-tac-toe, and the firmware before it.** `test/relay_before_games.js` is the relay exactly as it was
before games (as deployed on Dec 23, 2026), kept and pinned the same way. It is run beside the new relay like
the other: a check-in without `sc` must get the same answer byte for byte, one with `sc` the same answer but
for the sixth number on each `c` line, and `/meet` and `/where` the same bytes. Then two units play, and the
old relay is given the same calls without the game's messages: everybody else's answers, and every table
and column the old relay knows, must come out the same as if the game had never been played. The same is done
for a game's messages sent to units that do not play, which the new relay must not take. Last, the old relay is
run on the new relay's database, as `npx wrangler rollback` would leave it, and must still answer as before. The checks for
the game itself (who can play, kinds 15 to 63, the order of arrival, a lost answer, the two allowances to the
second, and the voice) use the clock the test sets.

The toy also has lines of its own (firmware v0.11.1: 181 handwritten lines, for when the relay gives it
nothing to say). They never pass through the relay, so the test holds them to the same lists: when the
firmware sketch is beside this folder, as it is in the repository, every handwritten line, every hint, and
every wording the toy uses to tell the relay what happened must be something the relay would have let through.
