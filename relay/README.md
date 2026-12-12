# Companion relay

A small Cloudflare Worker that passes friend waves between companions in different homes. Each companion
talks out to it over its own WiFi, so nobody has to be on the same network.

- One endpoint, `POST /sync`. The companion sends its unit ID, its key, its owner's name and creature, and
  any waves going out. It gets back the rest of the group and any waves waiting for it.
- Only the unit IDs in `GROUP` (in `wrangler.toml`) are let in.
- Each companion makes up its own key the first time it calls. The relay remembers it and refuses that
  unit ID with any other key ("trust on first use"). The gift-wrap reset keeps the key.
- Nothing free-form passes between homes: a wave is a number (0 = wave, 1 = heart), plus the owner's first
  name from the setup page (at most 16 characters).
- Limits: 5 waves per visit, 30 an hour per companion, 20 waiting per companion, kept 14 days.
- Storage: a D1 database (two tables, made automatically on the first call). It fits easily in Cloudflare's
  free plan.

## Deploy (once)

The database already exists (`companion-relay`, made Dec 12 in the account with the Arizona Painting
workers, tables included), and `wrangler.toml` points at it and at `companion-relay.crosscutanalytics.com`.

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

## Its voice (lines and tunes by Claude)

For units listed in `TALK_UNITS` in `wrangler.toml` (`"*"` = every unit, `""` = off), the relay asks Claude
(`MODEL`, Claude Haiku) for short lines, reactions to friends' messages, and little tunes. It needs an Anthropic
API key, kept as a Worker secret, never in a file:

```
npx wrangler secret put ANTHROPIC_API_KEY     # paste the key when asked
npx wrangler deploy
```

- A companion asks only when it is running low on lines, so a typical unit causes a handful of calls a day; the relay
  allows at most 40 per unit per day (`TALK_PER_DAY`). Roughly 150 calls a day for 10 units comes to about
  a dollar a month at Haiku's prices.
- Every line is checked before it goes out: plain letters only, at most 44 characters, and nothing from a list of
  words a kids' toy should never say. Tunes are checked too (C4 to C6, at most 20 notes, about 6 seconds).
- Sent to Claude: the creature's kind, personality, mood, the weather, the hour, the scene, its level, the season,
  the owner's first name, its friends' names and creatures, and the last 12 things it said (so it does not repeat
  itself). Nothing else.
- The owner's name appears in at most one line of each batch (extra ones are dropped).
- The last 50 things each unit said are kept in the `lines` table, to read back:
  `npx wrangler d1 execute companion-relay --remote --command "SELECT unit, kind, text FROM lines ORDER BY n DESC LIMIT 40"`
  (kind: i on its own, p when tapped, h a hum's title, r a reaction, s a song's title).
- To switch the voice on for more units, edit `TALK_UNITS` and deploy again. With no key, or a unit not listed,
  nothing changes: no lines, and songs arrive without a tune (the toy plays its own).

## Adding a companion later

Add its unit ID to `GROUP` in `wrangler.toml` and run `npx wrangler deploy` again. (Or edit the `GROUP`
variable in the Cloudflare dashboard: Workers > companion-relay > Settings > Variables.)

## A reflashed board is refused ("wrong key")

Its old key is lost. Let it start over by deleting its row:

```
npx wrangler d1 execute companion-relay --remote --command "DELETE FROM units WHERE id = '774924'"
```

## Test

`npm test` runs the relay locally (Miniflare, with a local D1 database) and checks it: the roster, keys,
the group, waves out and in, delivered once, names cleaned, the hourly limit and the inbox limit.
