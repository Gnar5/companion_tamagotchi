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
- Only the unit IDs in the group are let in.
- Each companion makes up its own key the first time it calls. The relay remembers it and refuses that
  unit ID with any other key ("trust on first use"). The gift-wrap reset keeps the key.
- Nothing free-form passes between homes: a message is a number (0 wave, 1 heart, 2 fart, 3 flowers, 4 ball,
  5 snack, 6 song; numbers up to 31 are passed on, so new kinds need only a firmware update), plus the
  owner's first name (at most 16 characters) and the creature's name (at most 12) from the setup page.
- Limits: 5 messages sent per visit, 30 an hour per companion, kept 14 days. A visit collects at most 6 waiting
  messages, oldest first; any more stay waiting for the next visits (the firmware reads six from one answer).
  Nothing is dropped for being one too many.
- Older firmware keeps working: every field added since v0.8 is optional, and firmware ignores reply lines
  it does not know.
- Storage: a D1 database (four small tables, made and brought up to date automatically). It fits easily in
  Cloudflare's free plan.

**What never reaches the relay:** anything from the microphone (sound is only ever measured on the device),
the WiFi name or password, the city, and the birthday.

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

The toy also has lines of its own (firmware v0.11.1: 181 handwritten lines, for when the relay gives it
nothing to say). They never pass through the relay, so the test holds them to the same lists: when the
firmware sketch is beside this folder, as it is in the repository, every handwritten line, every hint, and
every wording the toy uses to tell the relay what happened must be something the relay would have let through.
