// Companion relay: passes friend messages between companions in different homes, and (where switched on)
// gives each creature a voice: short lines and little tunes written by Claude.
//
// One endpoint, POST /sync, form-encoded. A companion calls it every minute or so while it is awake:
//   unit=774924&key=<16 hex>&name=Sam&pet=1&pal=0&out=123456:0,654321:6
//   (optional) &wi=3&wp=2&wh=1&ctx=pet:kitten;pep:Steady;fav:rain;mood:happy;wx:clear;hour:14;scene:desert;lv:5
// The relay checks the unit, saves its name and creature, stores what it sends, and answers in plain lines
// (easy to read on the ESP32 without a JSON library):
//   ok
//   f <unit> <pet> <pal> <name>              one line per friend in the group (never the caller itself)
//   w <from> <kind> <age> [title|hz:ms,...]   one line per message waiting for the caller (then gone); a song
//                                             can carry its tune
//   t i <text> / t p <text>                   lines to say now and then (i) or when tapped (p), if asked for
//   h <title>|hz:ms,...                       a tune to hum, if asked for
//   r <from> <kind> <text>                    what it says about a message that just arrived
// Errors answer one line: "err <why>" with status 400 or 403.
//
// Who may use it: only the unit IDs listed in GROUP (comma-separated). Each unit makes up its own key the first
// time it calls; the relay remembers it and refuses that unit ID with any other key afterwards ("trust on first
// use"). To let a unit start over (a reflashed board), delete its row in the units table.
//
// The voice: only for units listed in TALK_UNITS ("*" = all), and only with the ANTHROPIC_API_KEY secret set.
// Otherwise nothing changes: no lines, and songs arrive without a tune (the toy plays its own). Each unit may
// cause at most TALK_PER_DAY model calls a day. Everything the model writes is checked here before it is sent:
// plain letters only, short, and nothing from a list of words a kids' toy should never say.
//
// Message kinds are numbers: 0 wave, 1 heart, 2 fart, 3 flowers, 4 ball, 5 snack, 6 song. Kinds up to MAX_KIND
// are accepted, so new kinds can arrive later with a firmware update.

const MAX_KIND = 7;
const MAX_OUT = 5;          // messages accepted per sync
const MAX_PER_HOUR = 30;    // messages a unit may send in an hour
const MAX_INBOX = 20;       // messages kept waiting for one unit; the oldest go first
const KEEP_DAYS = 14;       // undelivered messages older than this are dropped
const TALK_PER_DAY = 40;    // model calls one unit may cause in a day
const KEEP_LINES = 50;      // lines kept per unit, newest first (to read back, and so it does not repeat itself)
const RECENT_LINES = 12;    // of those, how many the model sees each time
const KIND_SONG = 6;
const PETS = ["dinosaur", "sasquatch", "axolotl", "kitten"];
const KINDS = ["wave", "heart", "fart", "flowers", "ball", "snack", "song"];

const SCHEMA = [
  "CREATE TABLE IF NOT EXISTS units (id TEXT PRIMARY KEY, key TEXT NOT NULL, name TEXT NOT NULL DEFAULT '', pet INTEGER NOT NULL DEFAULT 0, pal INTEGER NOT NULL DEFAULT 0, seen INTEGER NOT NULL DEFAULT 0, sent_at INTEGER NOT NULL DEFAULT 0, sent_n INTEGER NOT NULL DEFAULT 0, talk_day INTEGER NOT NULL DEFAULT 0, talk_n INTEGER NOT NULL DEFAULT 0)",
  "CREATE TABLE IF NOT EXISTS waves (n INTEGER PRIMARY KEY AUTOINCREMENT, dest TEXT NOT NULL, src TEXT NOT NULL, kind INTEGER NOT NULL, at INTEGER NOT NULL, data TEXT NOT NULL DEFAULT '')",
  "CREATE INDEX IF NOT EXISTS waves_dest ON waves (dest)",
  "CREATE TABLE IF NOT EXISTS lines (n INTEGER PRIMARY KEY AUTOINCREMENT, unit TEXT NOT NULL, at INTEGER NOT NULL, kind TEXT NOT NULL, text TEXT NOT NULL)",
  "CREATE INDEX IF NOT EXISTS lines_unit ON lines (unit, n)",
];

function reply(text, status = 200) {
  return new Response(text, { status, headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" } });
}

// Names come from the owner's setup page. Keep them short and on one line.
function cleanName(s) {
  return (s || "").replace(/[\x00-\x1f\x7f]/g, "").trim().slice(0, 16);
}

let schemaReady = false;
async function ensureSchema(db) {
  if (schemaReady) return;
  await db.batch(SCHEMA.map((q) => db.prepare(q)));
  schemaReady = true;
}

// ---------- The voice ----------
// Words a kids' toy should never say, whatever the model writes. (Fart jokes are fine.)
const NEVER = /\b(kill|die|dead|death|blood|gun|knife|drug|beer|wine|drunk|sex|sexy|hate|stupid|idiot|dumb|ugly|fat|shut up|damn|hell|crap|god|jesus|devil|suicide|hurt|weapon|http|www|\.com|password|address|phone)\b/i;

// One line: printable plain letters only (the toy's font has nothing else), one space between words, short
function cleanLine(s, max = 44) {
  if (typeof s !== "string") return "";
  let t = s.replace(/[‘’]/g, "'").replace(/[“”]/g, '"').replace(/[–—]/g, "-").replace(/…/g, "...");
  t = t.replace(/[^\x20-\x7e]/g, "").replace(/\s+/g, " ").trim().replace(/^["']|["']$/g, "").trim();
  if (!t || t.length > max || NEVER.test(t) || /[|\n]/.test(t)) return "";
  return t;
}

// A tune: notes like ["E5", 2] (beats are eighth notes) or ["R", 1] for a rest, in C major from C4 to C6.
// The toy gets it as "title|hz:ms,hz:ms,...", at most 20 notes and about 6 seconds.
const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
function cleanTune(t) {
  if (!t || typeof t !== "object") return "";
  const title = cleanLine(t.title, 20);
  if (!title || !Array.isArray(t.notes)) return "";
  const out = [];
  let total = 0;
  for (const n of t.notes.slice(0, 20)) {
    if (!Array.isArray(n) || n.length < 2) continue;
    const beats = Math.max(1, Math.min(4, Math.round(Number(n[1]) || 1)));
    const ms = beats * 170;
    let hz = 0;
    const m = /^([A-G])(#?)([3-6])$/.exec(String(n[0]).trim().toUpperCase());
    if (m) {
      const midi = 12 * (Number(m[3]) + 1) + NOTE[m[1]] + (m[2] ? 1 : 0);
      hz = Math.round(440 * Math.pow(2, (midi - 69) / 12));
      if (hz < 250 || hz > 1100) continue;
    } else if (String(n[0]).toUpperCase() !== "R") continue;
    if (total + ms > 6000) break;
    out.push(`${hz}:${ms}`);
    total += ms;
  }
  return out.length >= 4 ? `${title}|${out.join(",")}` : "";
}

const VOICE = `You are the voice of a small creature that lives in a little round-screen desk toy, given as a Christmas gift to kids and grown-ups. You write what it says out loud in its speech bubble.
Make it feel like a real little someone with an inner life, not a greeting card:
- Small, specific thoughts: something it noticed (a sound, the light, a crumb, a cloud, its own tail), a little opinion, a wondering, a half-remembered dream, a plan it will never carry out, a tiny confession, a gentle joke.
- Mix the shapes: statements, questions, trailing "hmm..." thoughts, sometimes just a word or two. Don't start two lines the same way.
- Its personality sets the voice: Mellow is slow and cozy, few exclamation marks; Steady is calm and curious; Peppy is bouncy and excitable.
- What it is shapes what it thinks about: a dinosaur has big feelings and tiny arms; a sasquatch is shy, woodsy and big-footed; an axolotl is watery and smiley; a kitten naps, pounces and wonders.
- The context is background, not the topic. Mention the weather, the scene or its favorite weather in at most one line of a reply; most lines are about other things.
- Use the owner's first name in at most one line of a reply, and often not at all. Now and then it may mention a friend from context.friends.
- Never repeat or closely echo anything in "recent".
- Reactions: about that friend and that exact thing (a fart is gross-funny, flowers are lovely, a ball means play...), each different.
Rules for every line: first person, as the creature; warm and kind; at most 40 characters; plain letters and punctuation only (no emoji, no hashtags, no quotes); nothing scary, sad, mean, rude or grown-up (silly fart jokes are fine); never mention AI, phones, the internet or money; never ask for personal details; never tell anyone to do anything.
Tunes: simple and catchy, 8 to 16 notes in C major between C4 and C6, as [note, beats] pairs where beats is 1 to 4 eighth notes and "R" is a rest; each with a silly title of at most 20 characters.
Reply with one JSON object and nothing else.`;

// The owner's name in at most one of the lines (the rest are dropped)
function capName(lines, name) {
  if (!name) return lines;
  const esc = name.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
  const re = new RegExp(`(^|[^a-z0-9])${esc}([^a-z0-9]|$)`, "i");
  let used = false;
  return lines.filter((l) => { if (!re.test(l)) return true; if (used) return false; used = true; return true; });
}

function talkOn(env, unit) {
  const units = (env.TALK_UNITS || "").toUpperCase().split(/[\s,]+/).filter(Boolean);
  return (!!env.ANTHROPIC_API_KEY || !!env.FAKE_MODEL) && (units.includes("*") || units.includes(unit));
}

// The context the toy sends: "key:value;key:value", only known keys, short values
function parseCtx(s) {
  const keep = ["pet", "pep", "fav", "mood", "wx", "hour", "scene", "lv", "doing", "season"];
  const ctx = {};
  for (const part of (s || "").split(";").slice(0, 16)) {
    const i = part.indexOf(":");
    if (i < 1) continue;
    const k = part.slice(0, i).trim(), v = cleanLine(part.slice(i + 1), 24);
    if (keep.includes(k) && v) ctx[k] = v;
  }
  return ctx;
}

async function callModel(env, request) {
  if (env.FAKE_MODEL) return fakeModel(request);
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), 7000);
  try {
    const r = await fetch("https://api.anthropic.com/v1/messages", {
      method: "POST", signal: ctl.signal,
      headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
      body: JSON.stringify({ model: env.MODEL || "claude-haiku-5-5", max_tokens: 900, system: VOICE,
                             messages: [{ role: "user", content: JSON.stringify(request) }] }),
    });
    if (!r.ok) return null;
    const j = await r.json();
    const text = (j.content || []).map((c) => c.text || "").join("");
    const m = text.match(/\{[\s\S]*\}/);
    return m ? JSON.parse(m[0]) : null;
  } catch {
    return null;
  } finally {
    clearTimeout(timer);
  }
}

// For the local tests: answers in the same shape, with a few lines that must be thrown away
function fakeModel(req) {
  const w = req.want || {};
  const line = (k, i) => (i === 0 ? `${k} line, ${req.context.pet || "pet"} ${i}` : i === 1 ? `${k} \u{1F600} with emoji ${i}` : i === 2 ? "this line is far far far too long to fit on the little screen" : i === 3 ? "visit www.example.com" : `${k} line ${i}`);
  const tune = (title) => ({ title, notes: [["C5", 2], ["E5", 2], ["G5", 2], ["R", 1], ["C6", 4], ["Z9", 1], ["C2", 1]] });
  return {
    idle: Array.from({ length: w.idle || 0 }, (_, i) => line("idle", i)),
    tap: Array.from({ length: w.tap || 0 }, (_, i) => line("tap", i + 10)),
    hum: w.hum ? tune("Hum Along") : undefined,
    songs: Array.from({ length: w.songs || 0 }, (_, i) => tune(`Song ${i + 1}`)),
    reactions: (w.reactions || []).map((x) => `Ooh, a ${x.kind} from ${x.from}!`),
    ...(req.context.owner === "Namey" ? { idle: ["Hi Namey!", "Namey, look!", "no name here", "Ha, Nameyish is not it"] } : {}),
    ...(req.recent && req.recent.length && w.tap ? { tap: [`I remember ${req.recent.length} things`] } : {}),
  };
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname === "/" && request.method === "GET") return reply("companion relay ok\n");
    if (url.pathname !== "/sync") return reply("err not found\n", 404);
    if (request.method !== "POST") return reply("err use POST\n", 405);

    const body = await request.text();
    if (body.length > 2000) return reply("err too long\n", 400);
    const f = new URLSearchParams(body);
    const unit = (f.get("unit") || "").toUpperCase();
    const key = (f.get("key") || "").toLowerCase();
    if (!/^[0-9A-F]{6}$/.test(unit)) return reply("err bad unit\n", 400);
    if (!/^[0-9a-f]{16,64}$/.test(key)) return reply("err bad key\n", 400);

    const group = (env.GROUP || "").toUpperCase().split(/[\s,]+/).filter(Boolean);
    if (!group.includes(unit)) return reply("err not in the group\n", 403);

    const db = env.DB;
    await ensureSchema(db);
    const now = Math.floor(Date.now() / 1000);
    const name = cleanName(f.get("name"));
    const pet = Math.max(0, Math.min(15, parseInt(f.get("pet") || "0", 10) || 0));
    const pal = Math.max(0, Math.min(15, parseInt(f.get("pal") || "0", 10) || 0));

    // Trust on first use: the first key seen for a unit ID is the only one accepted from then on.
    // The insert is a no-op if the unit already has a row, so two first calls at once cannot both win.
    await db.prepare("INSERT OR IGNORE INTO units (id, key, name, pet, pal, seen) VALUES (?, ?, ?, ?, ?, ?)")
      .bind(unit, key, name, pet, pal, now).run();
    const me = await db.prepare("SELECT key, sent_at, sent_n, talk_day, talk_n FROM units WHERE id = ?").bind(unit).first();
    if (!me || me.key !== key) return reply("err wrong key\n", 403);
    await db.prepare("UPDATE units SET name = ?, pet = ?, pal = ?, seen = ? WHERE id = ?").bind(name, pet, pal, now, unit).run();

    // What goes out (checked now, stored below once any song has its tune)
    const outgoing = [];
    const outItems = (f.get("out") || "").split(",").filter(Boolean).slice(0, MAX_OUT);
    let sentAt = me.sent_at, sentN = me.sent_n;
    if (outItems.length) {
      if (now - sentAt >= 3600) { sentAt = now; sentN = 0; }   // the hourly allowance starts over
      for (const item of outItems) {
        const m = /^([0-9A-Fa-f]{6}):(\d{1,2})$/.exec(item);
        if (!m || sentN >= MAX_PER_HOUR) continue;
        const dest = m[1].toUpperCase(), kind = parseInt(m[2], 10);
        if (dest === unit || !group.includes(dest) || kind > MAX_KIND) continue;
        outgoing.push({ dest, kind, data: "" });
        sentN++;
      }
    }

    // What is waiting: the newest MAX_INBOX, oldest first; anything older than KEEP_DAYS is dropped
    await db.prepare("DELETE FROM waves WHERE at < ?").bind(now - KEEP_DAYS * 86400).run();
    const inbox = await db.prepare("SELECT n, src, kind, at, data FROM waves WHERE dest = ? ORDER BY n DESC LIMIT ?").bind(unit, MAX_INBOX).all();
    const rows = (inbox.results || []).reverse();
    const friends = await db.prepare("SELECT id, name, pet, pal FROM units WHERE id != ? ORDER BY id").bind(unit).all();
    const roster = (friends.results || []).filter((r) => group.includes(r.id));
    const who = (id) => { const r = roster.find((x) => x.id === id); return r ? (r.name ? `${r.name}'s ${PETS[r.pet % 4]}` : `a ${PETS[r.pet % 4]}`) : "a friend"; };

    // The voice: one model call at most, only when there is something to write and it is switched on
    let talk = null;
    const day = Math.floor(now / 86400);
    const callsToday = me.talk_day === day ? me.talk_n : 0;
    if (talkOn(env, unit) && callsToday < TALK_PER_DAY) {
      const want = {
        idle: Math.max(0, Math.min(4, parseInt(f.get("wi") || "0", 10) || 0)),
        tap: Math.max(0, Math.min(4, parseInt(f.get("wp") || "0", 10) || 0)),
        hum: f.get("wh") === "1" ? 1 : 0,
        songs: outgoing.filter((o) => o.kind === KIND_SONG).length,
        reactions: rows.slice(-4).map((r) => ({ from: who(r.src), kind: KINDS[r.kind] || "wave" })),
      };
      if (want.idle || want.tap || want.hum || want.songs || want.reactions.length) {
        const ctx = parseCtx(f.get("ctx"));
        ctx.owner = name || undefined;
        const pals = roster.slice(0, 4).map((r) => who(r.id));
        if (pals.length) ctx.friends = pals;
        const recent = await db.prepare("SELECT text FROM lines WHERE unit = ? ORDER BY n DESC LIMIT ?").bind(unit, RECENT_LINES).all();
        talk = await callModel(env, {
          context: ctx,
          recent: (recent.results || []).map((x) => x.text),
          want,
          reply_as: { idle: ["line", "..."], tap: ["line", "..."], hum: { title: "...", notes: [["C5", 2]] },
                      songs: [{ title: "...", notes: [["C5", 2]] }], reactions: ["one line per item in want.reactions, in order"] },
        });
        await db.prepare("UPDATE units SET talk_day = ?, talk_n = ? WHERE id = ?").bind(day, callsToday + 1, unit).run();
      }
    }

    // Store what goes out; a song carries its tune
    if (outgoing.length) {
      const songs = (talk && Array.isArray(talk.songs)) ? talk.songs.map(cleanTune) : [];
      let s = 0;
      const adds = outgoing.map((o) => {
        if (o.kind === KIND_SONG) o.data = songs[s++] || "";
        return db.prepare("INSERT INTO waves (dest, src, kind, at, data) VALUES (?, ?, ?, ?, ?)").bind(o.dest, unit, o.kind, now, o.data);
      });
      adds.push(db.prepare("UPDATE units SET sent_at = ?, sent_n = ? WHERE id = ?").bind(sentAt, sentN, unit));
      await db.batch(adds);
    }
    await db.prepare("DELETE FROM waves WHERE dest = ? AND n <= ?").bind(unit, rows.length ? rows[rows.length - 1].n : 0).run();

    let text = "ok\n";
    for (const r of roster) text += `f ${r.id} ${r.pet} ${r.pal} ${r.name}\n`;
    for (const w of rows) text += `w ${w.src} ${w.kind} ${Math.max(0, now - w.at)}${w.data ? " " + w.data : ""}\n`;
    if (talk) {
      const kept = [];                                   // everything said, kept for reading back and for "recent"
      const clean = (a) => (Array.isArray(a) ? a : []).slice(0, 4).map((l) => cleanLine(l)).filter(Boolean);
      const idle = clean(talk.idle), tap = clean(talk.tap);
      const ok = new Set(capName([...idle, ...tap], name));
      for (const c of idle) if (ok.has(c)) { text += `t i ${c}\n`; kept.push(["i", c]); }
      for (const c of tap) if (ok.has(c)) { text += `t p ${c}\n`; kept.push(["p", c]); }
      const hum = cleanTune(talk.hum);
      if (hum) { text += `h ${hum}\n`; kept.push(["h", hum.split("|")[0]]); }
      const reacted = rows.slice(-4);
      (Array.isArray(talk.reactions) ? talk.reactions : []).slice(0, reacted.length).forEach((l, i) => {
        const c = cleanLine(l);
        if (c) { text += `r ${reacted[i].src} ${reacted[i].kind} ${c}\n`; kept.push(["r", c]); }
      });
      for (const o of outgoing) if (o.data) kept.push(["s", o.data.split("|")[0]]);
      if (kept.length) {
        const adds = kept.map(([k, t]) => db.prepare("INSERT INTO lines (unit, at, kind, text) VALUES (?, ?, ?, ?)").bind(unit, now, k, t));
        adds.push(db.prepare("DELETE FROM lines WHERE unit = ? AND n <= (SELECT n FROM lines WHERE unit = ? ORDER BY n DESC LIMIT 1 OFFSET ?)").bind(unit, unit, KEEP_LINES));
        await db.batch(adds);
      }
    }
    return reply(text);
  },
};
