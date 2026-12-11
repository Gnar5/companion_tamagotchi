// Companion relay: passes friend waves between companions in different homes.
//
// One endpoint, POST /sync, form-encoded. A companion calls it every few minutes while it is awake:
//   unit=774924&key=<16 hex>&name=Sam&pet=1&pal=0&out=123456:0,654321:1
// The relay checks the unit, saves its name and creature, stores any waves it sends, and answers in plain
// lines (easy to read on the ESP32 without a JSON library):
//   ok
//   f <unit> <pet> <pal> <name>       one line per friend in the group (never the caller itself)
//   w <from> <kind> <age seconds>     one line per wave waiting for the caller (then they are gone)
// Errors answer one line: "err <why>" with status 400 or 403.
//
// Who may use it: only the unit IDs listed in the GROUP variable (comma-separated). Each unit makes up its own
// key the first time it calls; the relay remembers it and refuses that unit ID with any other key afterwards
// ("trust on first use"). To let a unit start over (a reflashed board), delete its row in the units table.
//
// Message kinds are numbers so nothing free-form is ever passed between homes: 0 = wave, 1 = heart.
// Kinds up to MAX_KIND are accepted, so new kinds can arrive later with a firmware update.

const MAX_KIND = 7;
const MAX_OUT = 5;          // waves accepted per sync
const MAX_PER_HOUR = 30;    // waves a unit may send in an hour
const MAX_INBOX = 20;       // waves kept waiting for one unit; the oldest go first
const KEEP_DAYS = 14;       // undelivered waves older than this are dropped

const SCHEMA = [
  "CREATE TABLE IF NOT EXISTS units (id TEXT PRIMARY KEY, key TEXT NOT NULL, name TEXT NOT NULL DEFAULT '', pet INTEGER NOT NULL DEFAULT 0, pal INTEGER NOT NULL DEFAULT 0, seen INTEGER NOT NULL DEFAULT 0, sent_at INTEGER NOT NULL DEFAULT 0, sent_n INTEGER NOT NULL DEFAULT 0)",
  "CREATE TABLE IF NOT EXISTS waves (n INTEGER PRIMARY KEY AUTOINCREMENT, dest TEXT NOT NULL, src TEXT NOT NULL, kind INTEGER NOT NULL, at INTEGER NOT NULL)",
  "CREATE INDEX IF NOT EXISTS waves_dest ON waves (dest)",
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

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname === "/" && request.method === "GET") return reply("companion relay ok\n");
    if (url.pathname !== "/sync") return reply("err not found\n", 404);
    if (request.method !== "POST") return reply("err use POST\n", 405);

    const body = await request.text();
    if (body.length > 1000) return reply("err too long\n", 400);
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
    const me = await db.prepare("SELECT key, sent_at, sent_n FROM units WHERE id = ?").bind(unit).first();
    if (!me || me.key !== key) return reply("err wrong key\n", 403);
    await db.prepare("UPDATE units SET name = ?, pet = ?, pal = ?, seen = ? WHERE id = ?").bind(name, pet, pal, now, unit).run();

    // Waves going out
    const out = (f.get("out") || "").split(",").filter(Boolean).slice(0, MAX_OUT);
    if (out.length) {
      // The hourly allowance: a count that starts over an hour after the first wave of the hour
      let sentAt = me.sent_at, sentN = me.sent_n;
      if (now - sentAt >= 3600) { sentAt = now; sentN = 0; }
      let room = MAX_PER_HOUR - sentN;
      const adds = [];
      for (const item of out) {
        const m = /^([0-9A-Fa-f]{6}):(\d{1,2})$/.exec(item);
        if (!m || room <= 0) continue;
        const dest = m[1].toUpperCase(), kind = parseInt(m[2], 10);
        if (dest === unit || !group.includes(dest) || kind > MAX_KIND) continue;
        adds.push(db.prepare("INSERT INTO waves (dest, src, kind, at) VALUES (?, ?, ?, ?)").bind(dest, unit, kind, now));
        room--;
      }
      adds.push(db.prepare("UPDATE units SET sent_at = ?, sent_n = ? WHERE id = ?").bind(sentAt, sentN + (MAX_PER_HOUR - sentN - room), unit));
      await db.batch(adds);
    }

    // Waves coming in: the newest MAX_INBOX, oldest first; anything older than KEEP_DAYS is dropped
    await db.prepare("DELETE FROM waves WHERE at < ?").bind(now - KEEP_DAYS * 86400).run();
    const inbox = await db.prepare("SELECT n, src, kind, at FROM waves WHERE dest = ? ORDER BY n DESC LIMIT ?").bind(unit, MAX_INBOX).all();
    const rows = (inbox.results || []).reverse();
    await db.prepare("DELETE FROM waves WHERE dest = ? AND n <= ?").bind(unit, rows.length ? rows[rows.length - 1].n : 0).run();

    // The rest of the group, as far as the relay has met them
    const friends = await db.prepare("SELECT id, name, pet, pal FROM units WHERE id != ? ORDER BY id").bind(unit).all();
    let text = "ok\n";
    for (const r of friends.results || []) if (group.includes(r.id)) text += `f ${r.id} ${r.pet} ${r.pal} ${r.name}\n`;
    for (const w of rows) text += `w ${w.src} ${w.kind} ${Math.max(0, now - w.at)}\n`;
    return reply(text);
  },
};
