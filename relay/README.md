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
