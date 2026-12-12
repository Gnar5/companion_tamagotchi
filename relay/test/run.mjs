// Runs the relay locally (Miniflare, with a real local D1 database) and checks how it behaves.
// Usage: npm test   (from the relay folder)
import { Miniflare, convertV4MiniflareOptions } from "miniflare";

// The relay runs inside Miniflare, the same local runtime wrangler dev uses, with a real local D1 database.
const mf = new Miniflare(convertV4MiniflareOptions({
  cf: false, scriptPath: "src/index.js", modules: true, compatibilityDate: "2026-12-01",
  d1Databases: ["DB"], bindings: { GROUP: "AAAAAA,BBBBBB,CCCCCC", TALK_UNITS: "AAAAAA,BBBBBB", FAKE_MODEL: "1" },
}));
const BASE = "http://relay.test";
const fetch = (u, o) => mf.dispatchFetch(u, o);
let log = "";

let pass = 0, fail = 0;
function check(ok, what) { if (ok) pass++; else { fail++; console.log("FAIL:", what); } }
async function sync(fields) {
  const r = await fetch(`${BASE}/sync`, { method: "POST", body: new URLSearchParams(fields).toString(),
                                          headers: { "content-type": "application/x-www-form-urlencoded" } });
  return { status: r.status, text: await r.text() };
}
const A = { unit: "AAAAAA", key: "0123456789abcdef", name: "Sam", pet: "3", pal: "1" };
const B = { unit: "bbbbbb", key: "fedcba9876543210", name: "Jo Jo", pet: "1", pal: "0" };
const C = { unit: "CCCCCC", key: "1111222233334444", name: "", pet: "2", pal: "4" };

try {
  let r = await fetch(BASE + "/");
  check(r.ok && (await r.text()).includes("relay ok"), "the front page answers");

  r = await sync(A);
  check(r.status === 200 && r.text === "ok\n", "first sync: ok, no friends yet: " + JSON.stringify(r.text));
  r = await sync(B);
  check(r.status === 200 && r.text.includes("f AAAAAA 3 1 Sam\n"), "B sees A in the roster");
  r = await sync({ ...A, key: "aaaaaaaaaaaaaaaa" });
  check(r.status === 403 && r.text.includes("wrong key"), "a different key for A is refused");
  r = await sync({ ...A, unit: "DDDDDD" });
  check(r.status === 403 && r.text.includes("not in the group"), "a unit outside the group is refused");
  r = await sync({ ...A, unit: "XYZ" });
  check(r.status === 400, "a malformed unit ID is refused");
  r = await sync({ ...A, key: "short" });
  check(r.status === 400, "a malformed key is refused");
  r = await fetch(`${BASE}/sync`);
  check(r.status === 405, "GET /sync is refused");

  r = await sync({ ...A, out: "BBBBBB:0,bbbbbb:1,AAAAAA:0,DDDDDD:0,BBBBBB:99,junk" });
  check(r.status === 200, "A sends waves");
  r = await sync(B);
  const waves = r.text.split("\n").filter((l) => l.startsWith("w "));
  check(waves.length === 2 && waves[0].startsWith("w AAAAAA 0 ") && waves[1].startsWith("w AAAAAA 1 "),
        "B gets a wave then a heart from A, and nothing invalid: " + JSON.stringify(waves));
  r = await sync(B);
  check(!r.text.includes("\nw "), "waves are delivered once");

  r = await sync({ ...C, name: "Na\nme with a very long name indeed" });
  check(r.text.includes("f AAAAAA 3 1 Sam\n") && r.text.includes("f BBBBBB 1 0 Jo Jo\n") && !r.text.includes("f CCCCCC"),
        "C sees A and B, not itself");
  r = await sync(A);
  check(/f CCCCCC 2 4 Name with a very\n/.test(r.text), "names are cleaned and cut to 16 characters: " + JSON.stringify(r.text));

  // Rate limit: 30 an hour
  for (let i = 0; i < 8; i++) await sync({ ...A, out: "CCCCCC:0,CCCCCC:0,CCCCCC:0,CCCCCC:0,CCCCCC:0,CCCCCC:0" });
  r = await sync(C);
  const got = r.text.split("\n").filter((l) => l.startsWith("w ")).length;
  check(got === 20, `the inbox keeps the newest 20 (got ${got})`);
  r = await sync({ ...A, out: "BBBBBB:0" });
  r = await sync(B);
  check(!r.text.includes("\nw "), "past 30 an hour, more waves are dropped");

  r = await sync({ ...A, name: "Sammy", pet: "0" });
  r = await sync(B);
  check(r.text.includes("f AAAAAA 0 1 Sammy\n"), "a changed name and creature show up");
  // The voice (a stand-in model here): lines, a hum, songs with tunes, reactions, the switch and the daily cap
  r = await sync({ ...A, wi: "4", wp: "2", wh: "1", ctx: "pet:kitten;pep:Steady;nonsense:zzz;mood:happy" });
  const lines = r.text.split("\n");
  const idle = lines.filter((l) => l.startsWith("t i ")), tap = lines.filter((l) => l.startsWith("t p ")), hum = lines.filter((l) => l.startsWith("h "));
  check(idle.length === 2 && idle[0] === "t i idle line, kitten 0" && idle[1] === "t i idle with emoji 1", "idle lines: emoji stripped, too long and web addresses dropped: " + JSON.stringify(idle));
  check(tap.length === 2 && tap[0] === "t p tap line 10", "tap lines");
  check(hum.length === 1 && hum[0] === "h Hum Along|523:340,659:340,784:340,0:170,1047:680", "a hum: notes turned into hz:ms, bad notes dropped: " + JSON.stringify(hum));
  r = await sync({ ...A, wp: "1" });
  check(r.text.includes("t p I remember 5 things\n"), "the model is shown what it said before: " + JSON.stringify(r.text));
  r = await sync({ ...A, name: "Namey", wi: "4" });
  const named = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(JSON.stringify(named) === JSON.stringify(["t i Hi Namey!", "t i no name here", "t i Ha, Nameyish is not it"]), "the owner's name in at most one line: " + JSON.stringify(named));
  r = await sync({ ...A, name: "Sammy" });
  r = await sync({ ...C, wi: "3" });
  check(!r.text.includes("\nt "), "a unit not in TALK_UNITS gets no lines");
  r = await sync(A);
  check(!r.text.includes("\nt ") && !r.text.includes("\nh "), "no lines unless asked for");
  r = await sync({ ...B, out: "AAAAAA:6,AAAAAA:2" });   // (A has used up its hourly allowance above)
  r = await sync(A);
  const song = r.text.split("\n").find((l) => l.startsWith("w BBBBBB 6 "));
  check(song && / Song 1\|523:340,/.test(song), "a song arrives with its tune: " + JSON.stringify(song));
  check(r.text.includes("r BBBBBB 6 Ooh, a song from Jo Jo's sasquatch!") && r.text.includes("r BBBBBB 2 Ooh, a fart from Jo Jo's sasquatch!"), "and a line about each: " + JSON.stringify(r.text));
  r = await sync({ ...C, out: "BBBBBB:6" });
  r = await sync(B);
  check(/w CCCCCC 6 \d+\n/.test(r.text), "a song from a unit with no voice arrives without a tune (the toy plays its own)");
  let last = "";
  for (let i = 0; i < 45; i++) last = (await sync({ ...B, wi: "2" })).text;
  check(!last.includes("\nt "), "at most 40 model calls a unit a day");
  const db = await mf.getD1Database("DB");
  const nB = (await db.prepare("SELECT COUNT(*) AS c FROM lines WHERE unit = 'BBBBBB'").first()).c;
  const nA = (await db.prepare("SELECT COUNT(*) AS c FROM lines WHERE unit = 'AAAAAA'").first()).c;
  const kinds = (await db.prepare("SELECT DISTINCT kind FROM lines WHERE unit = 'AAAAAA' ORDER BY kind").all()).results.map((x) => x.kind).join("");
  check(nB === 50, `the line log keeps the newest 50 a unit (B has ${nB})`);
  check(nA > 5 && kinds.includes("i") && kinds.includes("p") && kinds.includes("h") && kinds.includes("r"), `it logs lines, tap lines, hums and reactions (A: ${nA}, kinds ${kinds})`);
} catch (e) {
  fail++; console.log("ERROR:", e.message);
} finally {
  await mf.dispose();
}
console.log(`relay: ${pass} checks passed, ${fail} failed`);
if (fail) { console.log(log.slice(-3000)); process.exitCode = 1; }
