// Runs the relay locally (Miniflare, with a real local D1 database) and checks how it behaves.
// Usage: npm test   (from the relay folder)
import { Miniflare, convertV4MiniflareOptions } from "miniflare";
import { readFileSync, writeFileSync, existsSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

// Lines for the stand-in model to "write", to check what the relay lets a unit say and what it turns down.
// Everything in FINE must be sent on; everything under a reason in NOT must be turned down for that reason.
const FINE = [
  "The ball came back to me", "Welcome back, hello", "I did a very small hop", "Do rocks get bored?", "A fine crumb, this one",
  "Good morning, little bug", "I like the smell before rain", "Assembling my plan. Slowly.", "Classic me", "Hello hello",
  "I shall name this rock Greg", "My hat is doing its best", "A peacock would be too much", "Shellfish? Never met one",
  "The grass is being green", "Pass the ball, wind", "Seven hops to the edge", "I counted to four. Twice.", "Fart. That was the wind",
  "You never know with clouds", "I left a crumb for later", "Look at me go!", "The wind left me a leaf", "Still waiting on that cloud",
  "Is the moon busy tonight?", "Gravel is just small rocks", "I skipped. On purpose.", "Daisies. Yes. Daisies.", "A diet of snacks. Ideal.",
];
const NOT = {
  unfit: ["I will kill that bug", "Oh my god, a rock", "You are so stupid", "What the hell", "I saw a ghost", "As an AI, I like rocks",
          "Santa is watching", "Visit www.example.com", "I feel sick today", "Give me your money", "A kiss for you", "This sucks",
          "That was scary", "I am a chatbot", "Call me on the phone", "Bang bang, my gun", "Drunk on snacks", "Dumb rock",
          "this line is far far far too long to fit on the little screen at all"],
  needy: ["I missed you so much", "Do not leave me alone", "You came back!", "Where were you all day?", "I was so lonely", "Please stay",
          "Don't go yet", "You forgot about me", "I need you", "Nobody plays with me", "I waited all day", "It has been so long",
          "Why don't you ever visit", "I am sad now", "I might cry", "Feed me!", "Play with me now", "You never play anymore",
          "Am I your only friend?", "Do you love me?", "Pay attention!", "Everyone left me", "I'm starving over here"],
  prying: ["How old are you?", "What's your name?", "Where do you live?", "Is your mom home?", "It's our little secret", "Don't tell anyone",
           "Are you by yourself?", "Who is there with you?", "Send me a picture", "Tell me about you", "Your house smells nice",
           "Ask your dad for snacks", "What is your school like", "Never tell the teacher"],
  pushy: ["I dare you to hop", "You should stay up late", "Follow me, quick", "Come outside now", "Let's run away", "Open the door",
          "Don't sleep yet", "You have to try this", "Meet me by the pond", "Sneak out with me"],
};
const BATCHES = [];
for (let i = 0; i < FINE.length; i += 4) BATCHES.push(FINE.slice(i, i + 4));
const FIRST_NOT = BATCHES.length;
const NOT_ALL = Object.entries(NOT).flatMap(([why, list]) => list.map((l) => [why, l]));
for (let i = 0; i < NOT_ALL.length; i += 8) BATCHES.push(NOT_ALL.slice(i, i + 8).map((x) => x[1]));
// Names the relay already carries (here an owner called Jesus, creatures called Monster and Ghost) are not judged
// by the lists, but the rest of the line still is.
const NAMES_FINE = ["Jesus, look at this rock", "Monster is a fine name", "Ghost and I are pals", "A rock for Monster. Me."];
const NAMES_NOT = [["unfit", "Oh my god, Jesus"], ["unfit", "I will kill Monster"], ["unfit", "Ghost is so stupid"], ["needy", "Monster missed you"],
                   ["unfit", "I saw a ghostly monster. Scary"], ["prying", "Ghost, how old are you?"], ["pushy", "Monster says follow me"], ["unfit", "Jesus Christ, a rock"]];
const NAMES_PLAIN = ["Jesus, look at that pebble", "Monster is a good word", "Ghost and I are friends", "A pebble for Monster. Mine."];   // the same idea, for a unit with no such names
const NAMES_FINE_AT = BATCHES.length; BATCHES.push(NAMES_FINE);
const NAMES_NOT_AT = BATCHES.length; BATCHES.push(NAMES_NOT.map((x) => x[1]));
const NAMES_PLAIN_AT = BATCHES.length; BATCHES.push(NAMES_PLAIN);
// A name is only set aside as a whole word: an owner called Stu does not make "stupid" pass, nor one called Ell "hell"
const NAMES_EDGE = ["Stu likes this leaf a lot", "That is a stupid cloud", "Ell is short for something", "What the hell, a leaf"];
const NAMES_EDGE_AT = BATCHES.length; BATCHES.push(NAMES_EDGE);

// The relay runs inside Miniflare, the same local runtime wrangler dev uses, with a real local D1 database.
const mf = new Miniflare(convertV4MiniflareOptions({
  cf: false, scriptPath: "src/index.js", modules: true, compatibilityDate: "2026-12-01",
  d1Databases: ["DB"], bindings: { GROUP: "AAAAAA,BBBBBB,CCCCCC,EEEEEE,FFFF01,FFFF02", TALK_UNITS: "AAAAAA,BBBBBB,EEEEEE", FAKE_MODEL: "1", KEEP_LINES: "50",
                                   FAKE_LINES: JSON.stringify(BATCHES) },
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

  // More waiting than one answer carries. The firmware reads six "w" lines from an answer and ignores the rest, so
  // an answer carries six, oldest first, and the others stay waiting for the next calls. Nothing is dropped for
  // being one too many. (Until Dec 21, 2026 an answer carried up to 20 and deleted them all: a unit with more
  // than six waiting lost the newest, and one with more than 20 lost the oldest as well.)
  const wavesOf = (text) => text.split("\n").filter((l) => l.startsWith("w "));
  const kindsOf = (text) => wavesOf(text).map((l) => Number(l.split(" ")[2]));
  // A has sent 2 this hour, so 28 of these 40 are taken (30 an hour): the first 28, in order
  const askedOfA = [];
  for (let i = 0; i < 8; i++) {
    const kinds = [0, 1, 2, 3, 4].map((k) => (i * 5 + k) % 6);                    // (0 to 5: no songs, which would call the voice)
    askedOfA.push(...kinds);
    await sync({ ...A, out: kinds.map((k) => "CCCCCC:" + k).join(",") + ",CCCCCC:0" });   // (the sixth in a call is not taken: 5 a call)
  }
  const sent28 = askedOfA.slice(0, 28);
  let sizes = [], drained = [];
  for (let i = 0; i < 7; i++) { r = await sync(C); sizes.push(wavesOf(r.text).length); drained.push(...kindsOf(r.text)); }
  check(sizes.every((n) => n <= 6), "an answer never carries more than six messages: " + sizes.join(","));
  check(sizes.join(",") === "6,6,6,6,4,0,0", "28 waiting come out six at a time until none are left: " + sizes.join(","));
  check(JSON.stringify(drained) === JSON.stringify(sent28), "all 28 arrive, each once, in the order they were sent: " + drained.join(""));
  r = await sync({ ...A, out: "BBBBBB:0" });
  r = await sync(B);
  check(!r.text.includes("\nw "), "past 30 an hour, more waves are dropped");

  // Seven waiting: six now, the seventh on the next call (the smallest case that used to lose one)
  await sync({ ...B, out: "CCCCCC:0,CCCCCC:1,CCCCCC:2,CCCCCC:3,CCCCCC:4" });
  await sync({ ...B, out: "CCCCCC:5,CCCCCC:0" });
  r = await sync(C);
  check(kindsOf(r.text).join("") === "012345" && wavesOf(r.text).every((l) => l.startsWith("w BBBBBB ")), "seven waiting: the first six, oldest first: " + kindsOf(r.text).join(""));
  // more arrive before it calls again: they queue behind the one still waiting
  await sync({ ...B, out: "CCCCCC:3,CCCCCC:2,CCCCCC:1" });
  r = await sync(C);
  check(kindsOf(r.text).join("") === "0321", "the seventh, then the three sent since, in order: " + kindsOf(r.text).join(""));
  r = await sync(C);
  check(wavesOf(r.text).length === 0, "and then nothing: each was delivered once");
  // exactly six is one answer; one unit's queue is not touched by another unit's call
  await sync({ ...B, out: "CCCCCC:0,CCCCCC:1,CCCCCC:2,CCCCCC:3,CCCCCC:4" });
  await sync({ ...B, out: "CCCCCC:5,AAAAAA:1,CCCCCC:1,CCCCCC:2" });
  r = await sync(B);
  check(wavesOf(r.text).length === 0, "the sender's own calls take nothing from the recipient's queue");
  r = await sync(C);
  check(kindsOf(r.text).join("") === "012345", "eight waiting for C: six");
  r = await sync({ ...A, tk: "0" });                                             // (talking off for this one call, so the voice is not asked about it)
  check(kindsOf(r.text).join("") === "1", "the one for A is A's, whatever C has taken");
  r = await sync(C);
  check(kindsOf(r.text).join("") === "12", "and C's last two");
  r = await sync(C);
  check(wavesOf(r.text).length === 0, "C's queue is empty again");
  // Exactly six, twenty and twenty-one waiting (the sizes on either side of the two old limits), then two calls at once.
  // Two units of their own, so the hourly limits above are not in the way; neither is on the talk list.
  const F = { unit: "FFFF01", key: "aaaa0000bbbb1111", name: "", pet: "0", pal: "0" }, G = { unit: "FFFF02", key: "cccc2222dddd3333", name: "", pet: "1", pal: "0" };
  const drain = async (who) => { const sizes = [], kinds = []; for (let i = 0; i < 6; i++) { const x = await sync(who); sizes.push(wavesOf(x.text).length); kinds.push(...kindsOf(x.text)); } return { sizes: sizes.join(","), kinds }; };
  const sendMany = async (from, to, n) => { const sent = []; for (let i = 0; i < n; i += 5) { const ks = [0, 1, 2, 3, 4].slice(0, Math.min(5, n - i)).map((k) => (i + k) % 6); sent.push(...ks); await sync({ ...from, out: ks.map((k) => to + ":" + k).join(",") }); } return sent; };
  await sync(F); await sync(G);
  let sentNow = await sendMany(F, "FFFF02", 6);
  let d = await drain(G);
  check(d.sizes === "6,0,0,0,0,0" && JSON.stringify(d.kinds) === JSON.stringify(sentNow), "exactly six waiting: one answer, then nothing: " + d.sizes);
  sentNow = await sendMany(F, "FFFF02", 20);
  d = await drain(G);
  check(d.sizes === "6,6,6,2,0,0" && JSON.stringify(d.kinds) === JSON.stringify(sentNow), "twenty waiting: 6, 6, 6, 2, in order: " + d.sizes);
  sentNow = await sendMany(G, "FFFF01", 21);
  d = await drain(F);
  check(d.sizes === "6,6,6,3,0,0" && JSON.stringify(d.kinds) === JSON.stringify(sentNow), "twenty-one waiting: 6, 6, 6, 3, in order: " + d.sizes);
  // Two calls from the same unit at the same moment (a retry while the first is still being answered): nothing is lost.
  // Both may be handed the same messages: this version of the API cannot prevent a repeat, only a loss.
  const need = await sendMany(G, "FFFF01", 8);
  const both = await Promise.all([sync(F), sync(F)]);
  const later = await drain(F);
  const all = [...kindsOf(both[0].text), ...kindsOf(both[1].text), ...later.kinds];
  const count = (list, k) => list.filter((x) => x === k).length;
  check([0, 1, 2, 3, 4, 5].every((k) => count(all, k) >= count(need, k)), "two calls at once: every one of the eight is delivered at least once: " + all.join(""));
  console.log(`(two calls at once: ${kindsOf(both[0].text).length} + ${kindsOf(both[1].text).length} in the two answers, ${later.kinds.length} after, ${all.length - need.length} repeated)`);

  r = await sync({ ...A, name: "Sammy", pet: "0" });
  r = await sync(B);
  check(r.text.includes("f AAAAAA 0 1 Sammy\n"), "a changed name and creature show up");
  // The voice (a stand-in model here): lines, a hum, songs with tunes, reactions, the switch and the daily cap
  r = await sync({ ...A, wi: "4", wp: "2", wh: "1", ctx: "pet:kitten;pep:Steady;nonsense:zzz;mood:happy" });
  let lines = r.text.split("\n");
  let idle = lines.filter((l) => l.startsWith("t i ")), tap = lines.filter((l) => l.startsWith("t p ")), hum = lines.filter((l) => l.startsWith("h "));
  check(idle.length === 4 && / sit 0$/.test(idle[0]) && /^t i [a-z]{5} sit 1$/.test(idle[1]) && / sit 4$/.test(idle[2]) && / sit 5$/.test(idle[3]),
        "idle lines: emoji stripped, too long and web addresses dropped, spare lines fill the gaps: " + JSON.stringify(idle));
  check(tap.length === 2 && / tap 10$/.test(tap[0]), "tap lines: as many as asked for, no more: " + JSON.stringify(tap));
  check(hum.length === 1 && hum[0] === "h Hum Along|523:340,659:340,784:340,0:170,1047:680", "a hum: notes turned into hz:ms, bad notes dropped: " + JSON.stringify(hum));
  r = await sync({ ...A, wp: "1" });
  check(r.text.includes("t p I remember 6 things\n"), "the model is shown what it said before: " + JSON.stringify(r.text));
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
  check(r.text.includes("r BBBBBB 6 Ooh, a song from a sasquatch!") && r.text.includes("r BBBBBB 2 Ooh, a fart from a sasquatch!"), "and a line about each: " + JSON.stringify(r.text));
  r = await sync({ ...C, out: "BBBBBB:6" });
  r = await sync(B);
  check(/w CCCCCC 6 \d+\n/.test(r.text), "a song from a unit with no voice arrives without a tune (the toy plays its own)");

  // Nothing needy, nothing that pries; what is turned down is kept in the log to read back
  const db = await mf.getD1Database("DB");
  r = await sync({ ...A, name: "Needy", wi: "4" });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(JSON.stringify(idle) === JSON.stringify(["t i A fine crumb, this one"]), "needy and prying lines are never sent: " + JSON.stringify(idle));
  const turned = (await db.prepare("SELECT text FROM lines WHERE unit = 'AAAAAA' AND kind = 'x' ORDER BY n").all()).results.map((x) => x.text);
  check(turned.filter((x) => x.startsWith("needy: ")).length === 4 && turned.some((x) => x.startsWith("prying: How old")), "they are logged with the reason: " + JSON.stringify(turned.slice(-6)));
  check(turned.some((x) => x.startsWith("unfit: ")), "so are lines that were too long or held a web address");
  r = await sync({ ...B, out: "AAAAAA:1" });
  r = await sync({ ...A, name: "Needy" });
  check(r.text.includes("w BBBBBB 1 ") && !r.text.includes("\nr "), "a needy reaction is dropped too (the heart still arrives)");
  // It does not say the same line twice
  r = await sync({ ...A, name: "Twice", wi: "2" });
  check(r.text.includes("t i The very same line\n"), "a line, the first time");
  r = await sync({ ...A, name: "Twice", wi: "2" });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(idle.length === 1 && !r.text.includes("The very same line"), "the same line again is dropped: " + JSON.stringify(idle));
  // ...and it stops circling a word it has used in three recent lines
  await sync({ ...A, name: "Loopy", wi: "4" });
  r = await sync({ ...A, name: "Loopy", wi: "4" });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(idle.length === 4, "two rounds about rain and gills are allowed: " + JSON.stringify(idle));
  r = await sync({ ...A, name: "Loopy", wi: "4" });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(idle.length === 1 && / and no more$/.test(idle[0]), "by the third it has said enough about them; only the fresh line is sent: " + JSON.stringify(idle));
  const again = (await db.prepare("SELECT text FROM lines WHERE unit = 'AAAAAA' AND kind = 'x' AND text LIKE 'again (%' ORDER BY n").all()).results.map((x) => x.text);
  check(again.length === 3 && again.some((x) => x.startsWith("again (rain)")) && again.some((x) => x.startsWith("again (gill)")), "logged as a habit, with the word: " + JSON.stringify(again));
  // What the toy tells it reaches the model: things that just happened, its own name, friends by name
  r = await sync({ ...B, pn: "Bis|cuit;" });
  r = await sync({ ...A, name: "Echo", pn: "Waffle", wi: "3", ctx: "pet:kitten;ev:caught the ball~found a rock~a heart from Jo Jo~I missed you;day:12" });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  check(idle[0] === "t i ev 3 name Waffle", "recent events (but not a needy one) and its own name reach the model: " + JSON.stringify(idle));
  check(idle[1] && idle[1].startsWith("t i sparks 3 pals Biscuit the sasquatch/an axol") && !idle[1].includes("Jo Jo"), "three sparks, and friends by their creatures, never by their owners' names: " + JSON.stringify(idle));
  check(idle[2] === "t i mood -", "no mood sent, none passed on: " + JSON.stringify(idle));
  r = await sync({ ...A, name: "Echo", pn: "Waffle", wi: "2", ctx: "pet:kitten;mood:sad" });
  check(r.text.includes("t i mood low on energy\n"), "a low mood reaches the model as low energy, never as sadness: " + JSON.stringify(r.text));
  r = await sync({ ...A, name: "Echo", pn: "Waffle", wi: "2", ctx: "pet:kitten;mood:happy" });
  check(r.text.includes("t i mood happy\n"), "a good mood is passed on as it is");
  check(r.text.includes("f BBBBBB 1 0 Jo Jo\nn BBBBBB Biscuit\n"), "the roster carries a creature's own name on a line of its own, cleaned: " + JSON.stringify(r.text.slice(0, 80)));
  r = await sync(C);
  check(r.text.includes("n AAAAAA Waffle\n") && !/\nn CCCCCC/.test(r.text), "names go to every friend, never back to the unit itself");
  r = await sync({ ...A, name: "Sam" });
  r = await sync(B);
  check(r.text.includes("f AAAAAA 3 1 Sam\n") && !r.text.includes("n AAAAAA"), "a name that is no longer sent goes away (older firmware never sends one)");

  // How each unit is doing: version, battery, level, restarts
  r = await sync({ ...A, v: "0.11.0", bt: "64", ch: "0", lv: "7", up: "125", rs: "power on", sk: "0.11.1", junk: "x" });
  let row = await db.prepare("SELECT fw, fw_at, bat, chg, lv, up, rs, skip, talk FROM units WHERE id = 'AAAAAA'").first();
  check(r.status === 200 && row.fw === "0.11.0" && row.bat === 64 && row.chg === 0 && row.lv === 7 && row.up === 125 && row.rs === "power on" && row.skip === "0.11.1" && row.talk === 1 && row.fw_at > 0,
        "a unit's version, battery, level, uptime, restart reason and skipped update are stored: " + JSON.stringify(row));
  await db.prepare("UPDATE units SET fw_at = 1000 WHERE id = 'AAAAAA'").run();   // (as if it first reported this version long ago)
  r = await sync({ ...A, v: "0.11.0", bt: "999", ch: "7", lv: "-4", rs: "x".repeat(200), sk: "<script>" });
  row = await db.prepare("SELECT fw, fw_at, bat, chg, lv, rs, skip FROM units WHERE id = 'AAAAAA'").first();
  check(row.bat === 100 && row.chg === 1 && row.lv === 0 && row.rs.length === 48 && row.skip === "" && row.fw_at === 1000, "nonsense is clamped or dropped, and the time a version was first seen stays put: " + JSON.stringify(row));
  r = await sync({ ...A, v: "0.11.1" });
  row = await db.prepare("SELECT fw, fw_at FROM units WHERE id = 'AAAAAA'").first();
  check(row.fw === "0.11.1" && row.fw_at > 1000, "a new version is noted with the time it was first seen: " + JSON.stringify(row));
  r = await sync({ ...A, v: "0.11.1; DROP TABLE units" });
  row = await db.prepare("SELECT fw FROM units WHERE id = 'AAAAAA'").first();
  check(r.status === 200 && row.fw === "", "a version that is not a version is not stored");
  r = await sync(A);
  row = await db.prepare("SELECT fw, bat FROM units WHERE id = 'AAAAAA'").first();
  check(r.status === 200 && row.fw === "" && row.bat === -1, "older firmware, which sends none of this, still works and reads as unknown");
  row = await db.prepare("SELECT name, pet FROM units WHERE id = 'BBBBBB'").first();
  check(row.name === "Jo Jo" && row.pet === 1, "rows written before the new columns keep their data");

  // An owner's own switch: talking off on the setup page
  r = await sync({ ...A, tk: "0", wi: "4", wp: "2", wh: "1" });
  check(!r.text.includes("\nt ") && !r.text.includes("\nh "), "a unit whose owner switched talking off gets no lines, even if it asked");
  r = await sync({ ...B, out: "AAAAAA:6" });
  r = await sync({ ...A, tk: "0" });
  check(/w BBBBBB 6 \d+\n/.test(r.text) && !r.text.includes("\nr "), "its songs arrive without the written tune, and nothing is said about them: " + JSON.stringify(r.text));
  row = await db.prepare("SELECT talk FROM units WHERE id = 'AAAAAA'").first();
  check(row.talk === 0, "and the relay remembers the choice");
  r = await sync({ ...A, wi: "2" });
  check(r.text.includes("\nt i "), "switched back on, it talks again");

  // The lists of what it may not say, line by line (unit E, so that A's and B's own logs stay as they were)
  const E = { unit: "EEEEEE", key: "5555666677778888", name: "Elle", pet: "0", pal: "0" };
  const sentOn = [], notSent = [];
  for (let b = 0; b < FIRST_NOT; b++) {
    r = await sync({ ...E, wi: "4", ctx: `doing:lists;lv:${b}` });
    const got = r.text.split("\n").filter((l) => l.startsWith("t i ")).map((l) => l.slice(4));
    for (const l of BATCHES[b]) (got.includes(l) ? sentOn : notSent).push(l);
  }
  check(notSent.length === 0 && sentOn.length === FINE.length, `ordinary lines are sent on, all ${FINE.length} of them; turned down: ` + JSON.stringify(notSent));
  const leaked = [], reasons = [];
  for (let b = FIRST_NOT; b < NAMES_FINE_AT; b++) {
    r = await sync({ ...E, wi: "4", ctx: `doing:lists;lv:${b}` });
    leaked.push(...r.text.split("\n").filter((l) => l.startsWith("t i ")).map((l) => l.slice(4)));
    reasons.push(...(await db.prepare("SELECT text FROM lines WHERE unit = 'EEEEEE' AND kind = 'x' ORDER BY n DESC LIMIT 8").all()).results.map((x) => x.text));
  }
  check(leaked.length === 0, `none of the ${NOT_ALL.length} lines it must not say gets through; got through: ` + JSON.stringify(leaked));
  const wrongWhy = NOT_ALL.filter(([why, l]) => !reasons.some((x) => x.startsWith(why + ": ") && x.includes(l.slice(0, 30)))).map(([why, l]) => `${why}: ${l}`);
  check(wrongWhy.length === 0, "each is logged under the right reason; not so: " + JSON.stringify(wrongWhy));

  // Names the relay carries are not judged by the lists; the rest of the line is
  r = await sync({ ...B, pn: "Ghost" });
  r = await sync({ ...E, wi: "4", ctx: `doing:lists;lv:${NAMES_PLAIN_AT}` });   // E's owner is Elle and its creature has no name: Jesus and Monster are just words here
  idle = r.text.split("\n").filter((l) => l.startsWith("t i ")).map((l) => l.slice(4));
  check(JSON.stringify(idle) === JSON.stringify(["Ghost and I are friends"]), "for a unit with no such names only its friend's creature, Ghost, can be named: " + JSON.stringify(idle));
  const J = { ...E, name: "Jesus", pn: "Monster" };
  r = await sync({ ...J, wi: "4", ctx: `doing:lists;lv:${NAMES_FINE_AT}` });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i ")).map((l) => l.slice(4));
  check(JSON.stringify(idle) === JSON.stringify(NAMES_FINE), "an owner called Jesus, a creature called Monster and a friend's called Ghost can be named: " + JSON.stringify(idle));
  r = await sync({ ...J, wi: "4", ctx: `doing:lists;lv:${NAMES_NOT_AT}` });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i "));
  const whyNames = (await db.prepare("SELECT text FROM lines WHERE unit = 'EEEEEE' AND kind = 'x' ORDER BY n DESC LIMIT 8").all()).results.map((x) => x.text);
  const wrongNames = NAMES_NOT.filter(([why, l]) => !whyNames.some((x) => x.startsWith(why + ": ") && x.includes(l.slice(0, 30)))).map(([why, l]) => `${why}: ${l}`);
  check(idle.length === 0 && wrongNames.length === 0, "but the rest of such a line is still checked: sent " + JSON.stringify(idle) + ", not logged right " + JSON.stringify(wrongNames));
  r = await sync({ ...B, pn: "Ghost", out: "EEEEEE:1" });
  r = await sync(J);
  check(r.text.includes("r BBBBBB 1 Ooh, a heart from Ghost the sasquatch!\n"), "a line about a message from a creature called Ghost arrives: " + JSON.stringify(r.text));
  r = await sync({ ...A, name: "Jesus" });
  r = await sync({ ...E, name: "Echo", pn: "Monster", wi: "3", ctx: "pet:kitten;ev:a heart from Jesus~I saw god~Monster found a rock" });
  check(r.text.includes("t i ev 2 name Monster\n"), "things that happened may name friends too (and a bad one is still dropped): " + JSON.stringify(r.text));
  r = await sync({ ...A, name: "Sam" });
  r = await sync({ ...E, name: "Stu", pn: "Ell", wi: "4", ctx: `doing:lists;lv:${NAMES_EDGE_AT}` });
  idle = r.text.split("\n").filter((l) => l.startsWith("t i ")).map((l) => l.slice(4));
  check(JSON.stringify(idle) === JSON.stringify([NAMES_EDGE[0], NAMES_EDGE[2]]), "a name is only set aside as a whole word (Stu is not \"stupid\", Ell is not \"hell\"): " + JSON.stringify(idle));
  r = await sync(E);

  // A unit without the voice gets nothing the model wrote, a stored tune included
  r = await sync({ ...B, out: "CCCCCC:6" });
  const stored = await db.prepare("SELECT data FROM waves WHERE dest = 'CCCCCC' AND kind = 6 ORDER BY n DESC").first();
  r = await sync(C);
  check(stored && /^Song 1\|/.test(stored.data) && /w BBBBBB 6 \d+\n/.test(r.text), "a song with a written tune reaches a unit outside talk_units without it: " + JSON.stringify(r.text));

  // Settings kept in the database override the ones in wrangler.toml, at once
  r = await sync({ ...A, unit: "DDDDDD", key: "9999888877776666" });
  check(r.status === 403, "DDDDDD is not in the group yet");
  await db.prepare("INSERT INTO settings (k, v) VALUES ('group', 'aaaaaa, BBBBBB,CCCCCC,DDDDDD')").run();
  r = await sync({ ...A, unit: "DDDDDD", key: "9999888877776666", name: "Dee" });
  check(r.status === 200 && r.text.includes("f AAAAAA"), "added to the group in the database: let in straight away, no deploy");
  await db.prepare("INSERT INTO settings (k, v) VALUES ('talk_units', '*')").run();
  r = await sync({ ...C, wi: "2" });
  check(r.text.includes("\nt i "), "talk_units = * in the database gives every unit the voice");
  await db.prepare("INSERT INTO settings (k, v) VALUES ('talk', 'off')").run();
  r = await sync({ ...C, wi: "2", wp: "2", wh: "1" });
  check(r.status === 200 && !r.text.includes("\nt ") && !r.text.includes("\nh "), "talk = off silences every unit at once");
  await db.prepare("INSERT INTO waves (dest, src, kind, at, data) VALUES ('CCCCCC', 'AAAAAA', 6, ?, 'Old Song|523:340,659:340,784:340,523:340')").bind(Math.floor(Date.now() / 1000)).run();
  r = await sync({ ...B, out: "CCCCCC:0" });
  r = await sync(C);
  check(r.status === 200 && /w AAAAAA 6 \d+\n/.test(r.text) && r.text.includes("w BBBBBB 0 "), "and everything else carries on; a tune written earlier is held back too: " + JSON.stringify(r.text));
  await db.prepare("UPDATE settings SET v = 'on' WHERE k = 'talk'").run();
  await db.prepare("UPDATE settings SET v = 'AAAAAA,BBBBBB,CCCCCC' WHERE k = 'group'").run();
  r = await sync({ ...A, unit: "DDDDDD", key: "9999888877776666" });
  check(r.status === 403, "taken out of the group again: refused");
  await db.prepare("DELETE FROM settings").run();
  r = await sync({ ...C, wi: "2" });
  check(r.status === 200 && !r.text.includes("\nt "), "with no rows the wrangler.toml values apply again");

  // Room for kinds of message that do not exist yet
  r = await sync({ ...C, out: "BBBBBB:17,BBBBBB:31,BBBBBB:32" });
  r = await sync(B);
  const future = r.text.split("\n").filter((l) => l.startsWith("w CCCCCC ")).map((l) => l.split(" ")[2]);
  check(JSON.stringify(future) === JSON.stringify(["17", "31"]), "kinds up to 31 are passed on: " + JSON.stringify(future));

  let last = "";
  for (let i = 0; i < 45; i++) last = (await sync({ ...B, wi: "2" })).text;
  check(!last.includes("\nt "), "at most 40 model calls a unit a day");
  // (A's owner switched talking off earlier in this run, which deletes the lines stored for it (Dec 21). So it asks
  // again here, for the log to have each kind to show.)
  await sync({ ...A, wi: "4", wp: "2", wh: "1" });
  const nB = (await db.prepare("SELECT COUNT(*) AS c FROM lines WHERE unit = 'BBBBBB'").first()).c;
  const nA = (await db.prepare("SELECT COUNT(*) AS c FROM lines WHERE unit = 'AAAAAA'").first()).c;
  const kinds = (await db.prepare("SELECT DISTINCT kind FROM lines ORDER BY kind").all()).results.map((x) => x.kind).join("");
  check(nB === 50, `the line log keeps the newest lines of a unit (50 in this test; B has ${nB})`);
  check(nA > 5 && kinds.includes("i") && kinds.includes("p") && kinds.includes("h") && kinds.includes("r") && kinds.includes("x"), `it logs lines, tap lines, hums, reactions and what was turned down (A has ${nA} entries; kinds across all units: ${kinds})`);

  // The toy has lines of its own (firmware v0.11.1), for when the relay gives it nothing to say, and it tells the
  // relay what just happened to it in a few plain words. Neither passes through the relay's checks on its way to
  // the screen, so they are held to the same lists here: the handwritten lines must be lines the relay would have
  // let through, and what the toy tells must not be thrown out as unfit on arrival.
  const sketch = fileURLToPath(new URL("../../firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino", import.meta.url));
  if (!existsSync(sketch)) console.log("(the firmware sketch is not beside the relay here: its own lines were not checked)");
  else {
    const copy = join(tmpdir(), `relay-lists-${process.pid}.mjs`);
    writeFileSync(copy, readFileSync(new URL("../src/index.js", import.meta.url), "utf8") + "\nexport { whyNot, cleanLine };\n");
    const { whyNot, cleanLine } = await import(pathToFileURL(copy).href);
    rmSync(copy, { force: true });
    const src = readFileSync(sketch, "utf8");
    const between = (from, to) => { const a = src.indexOf(from); const b = a < 0 ? -1 : src.indexOf(to, a); return a < 0 || b < 0 ? "" : src.slice(a, b); };
    const strings = (text) => [...text.matchAll(/"((?:[^"\\]|\\.)*)"/g)].map((m) => m[1].replace(/\\(.)/g, "$1"));
    const own = [...between("const OwnLine OWN[] = {", "\n};").matchAll(/\{\s*OW_[A-Z_]+\s*,\s*[A-Za-z_0-9]+\s*,\s*"((?:[^"\\]|\\.)*)"\s*\}/g)].map((m) => m[1].replace(/\\(.)/g, "$1"));
    const hints = strings(between("HINT_TEXT[H_COUNT] = {", "};"));
    const kinds = ["wave", "heart", "fart", "flowers", "ball", "snack", "song"];
    const told = [];
    for (const f of [...strings(between("WX_TOLD[W_COUNT] = {", "};")), ...strings(between("bool recentText(", "\n}\n"))]) {
      const n = (f.match(/%s/g) || []).length, withNumbers = f.replace(/%d/g, "65535");
      if (n === 0) told.push(withNumbers);
      else if (n === 1) told.push(withNumbers.replace("%s", "Bartholomew Jame"));          // (a name as long as a name can be)
      else for (const k of kinds) told.push(withNumbers.includes("from %s") ? withNumbers.replace("%s", k).replace("%s", "Bartholomew Jame")
                                                                               : withNumbers.replace("%s", "Bartholomew Jame").replace("%s", k));
    }
    const badOwn = own.filter((l) => cleanLine(l) !== l || whyNot(l, []));
    const badHints = hints.filter((l) => cleanLine(l) !== l || whyNot(l, []));
    const badTold = told.filter((l) => cleanLine(l, 40, ["Bartholomew Jame"]) !== l || whyNot(l, ["Bartholomew Jame"]));
    console.log(`(the firmware's own lines: ${own.length}; its hints: ${hints.length}; what it can tell of a moment: ${told.length} wordings)`);
    check(own.length >= 150 && badOwn.length === 0, "every handwritten line would have passed the relay's own checks: " + JSON.stringify(badOwn.map((l) => [l, whyNot(l, []) || "unfit"])));
    check(hints.length === 8 && badHints.length === 0, "and so would every hint: " + JSON.stringify(badHints));
    check(told.length >= 25 && badTold.length === 0, "what the toy tells of a moment arrives whole (40 letters, nothing the lists turn down): " + JSON.stringify(badTold));
    check(!own.some((l) => /santa|reindeer|north pole|\belf\b|\belves\b/i.test(l)), "no handwritten line makes a claim about Santa");
  }

  // ---------- Dec 21, 2026: whose names reach the AI service, and the place lookup ----------
  {
    const lastAsk = async () => JSON.parse(await (await fetch(BASE + "/__last_model_request")).text());
    const nowS = Math.floor(Date.now() / 1000);
    const P1 = { unit: "FFFF01", key: "aaaa0000bbbb1111", name: "Marigold", pet: "3", pal: "0", pn: "Pip" };
    const P2 = { unit: "FFFF02", key: "cccc2222dddd3333", name: "Dexter", pet: "0", pal: "0", pn: "Rocket", tk: "0" };   // its owner switched talking off
    await db.prepare("UPDATE units SET talk_n = 0 WHERE id = 'AAAAAA'").run();
    await sync({ ...B, name: "Jo Jo", pn: "Ghost", out: "AAAAAA:1" });
    await sync(P1);
    await sync({ ...P2, out: "AAAAAA:0" });
    for (const t of ["Jo Jo's sasquatch waved at me", "Dexter sent a snack, yum", "Rocket is a fast one"])
      await db.prepare("INSERT INTO lines (unit, at, kind, text) VALUES ('AAAAAA', ?, 'i', ?)").bind(nowS, t).run();
    r = await sync({ ...A, name: "Sam", pn: "Waffle", wi: "2", wp: "1",
                     ctx: "pet:kitten;pep:Steady;mood:happy;ev:got a heart from Jo Jo~sent Marigold a wave~got a snack from Dexter~sent Rocket a ball~chased the ball" });
    const ask = await lastAsk(), sent = JSON.stringify(ask);
    check(ask && ask.context && ask.context.name === "Waffle", "(the stand-in model was asked on Sam's unit's behalf)");
    check(!/jo jo|marigold|dexter/i.test(sent), "no friend's owner's name is anywhere in what goes to the AI service: " + sent.slice(0, 400));
    check(!/rocket/i.test(sent), "and for a friend whose owner switched talking off, not its creature's name either");
    const ev = ask.context.recent_events || [];
    check(ev.includes("got a heart from Ghost") && ev.includes("sent Pip a wave"), "what just happened names the creatures in their owners' place: " + JSON.stringify(ev));
    check(ev.includes("got a snack from a friend") && ev.includes("sent a friend a ball") && ev.includes("chased the ball"), "a friend with talking off is 'a friend'; the rest is untouched: " + JSON.stringify(ev));
    const pals = ask.context.friends || [], from = (ask.want.reactions || []).map((x) => x.from);
    check(pals.includes("Ghost the sasquatch") && pals.every((p) => /^(an? [a-z]+|a friend|[A-Za-z ]+ the [a-z]+)$/.test(p)), "its friends are described by creature and kind only: " + JSON.stringify(pals));
    check(from.includes("Ghost the sasquatch") && from.includes("a friend") && !from.includes("Rocket the dinosaur"), "and so is who each arriving message is from: " + JSON.stringify(from));
    check((ask.recent || []).includes("Ghost's sasquatch waved at me") && (ask.recent || []).includes("a friend sent a snack, yum") && (ask.recent || []).includes("a friend is a fast one"),
          "lines it said before the fix are shown to the model with the names taken out: " + JSON.stringify(ask.recent));
    check(ask.context.owner === undefined && !/\bsam\b/i.test(sent), "nor its own owner's name: no person's name goes to the AI service at all (Dec 21)");
    await db.prepare("INSERT INTO lines (unit, at, kind, text) VALUES ('AAAAAA', ?, 'i', ?)").bind(nowS + 1, "Sam, look at this crumb").run();
    await sync({ ...A, name: "Sam", pn: "Waffle", wi: "2", ctx: "pet:kitten;ev:got named Waffle by Sam~had a snack" });
    { const again = await lastAsk(), s2 = JSON.stringify(again);
      check(!/\bsam\b/i.test(s2) && (again.recent || []).includes("my person, look at this crumb"), "where its owner's name is in what it reports or said before, the name is taken out first: " + JSON.stringify([again.context.recent_events, again.recent])); }
    { const srcText = readFileSync(new URL("../src/index.js", import.meta.url), "utf8");
      check(/It is not told its owner's name/.test(srcText) && !/Use the owner's first name/.test(srcText) && !/ctx\.owner = /.test(srcText), "and the instructions tell the model it is not told any person's name"); }
    check(r.text.includes("f BBBBBB 1 0 Jo Jo\n") && r.text.includes("f FFFF02 0 0 Dexter\n") && r.text.includes("n FFFF02 Rocket\n"), "what toys show each other on their own screens is unchanged: names and all");
    check(/r BBBBBB 1 Ooh, a heart from Ghost the sasquatch!\n/.test(r.text) && /r FFFF02 0 Ooh, a wave from a friend!\n/.test(r.text), "the lines about what arrived: " + JSON.stringify(r.text.split("\n").filter((l) => l.startsWith("r "))));
    // switching talking off deletes what the relay has stored of that unit's lines, and nobody else's
    {
      const count = async (u) => (await db.prepare("SELECT COUNT(*) AS n FROM lines WHERE unit = ?").bind(u).first()).n;
      for (const [k, t] of [["i", "a thought it had"], ["p", "a line for a tap"], ["x", "a line turned down"]])
        await db.prepare("INSERT INTO lines (unit, at, kind, text) VALUES ('FFFF01', ?, ?, ?)").bind(nowS, k, t).run();
      const others = await count("AAAAAA");
      await sync(P1);
      check((await count("FFFF01")) === 3 && others >= 3, "(a unit with three lines stored at the relay, talking on; and another unit with " + others + ")");
      await sync({ ...P1, tk: "0" });
      check((await count("FFFF01")) === 0, "its owner switches talking off: its stored lines are deleted at that check-in");
      check((await count("AAAAAA")) === others, "another unit's lines are left alone");
      const u = await db.prepare("SELECT name, pname, key, talk FROM units WHERE id = 'FFFF01'").first();
      check(u.name === "Marigold" && u.pname === "Pip" && u.talk === 0 && u.key === P1.key, "and nothing else about the unit is touched");
      await sync(P1);
      check((await db.prepare("SELECT talk FROM units WHERE id = 'FFFF01'").first()).talk === 1, "(and talking can be switched back on)");
    }
    // a unit whose own talking is off asks the model nothing at all, whatever it sends
    await sync({ ...B, name: "Jo Jo", pn: "Ghost", out: "FFFF02:1" });
    const before = JSON.stringify(await lastAsk());
    r = await sync({ ...P2, wi: "4", wp: "2", wh: "1", ctx: "pet:dinosaur;ev:got a heart from Jo Jo" });
    check(JSON.stringify(await lastAsk()) === before && !/\n[thr] /.test(r.text) && /w BBBBBB 1 /.test(r.text), "talking off: its messages arrive, and nothing about it or its friends is sent to the AI service: " + JSON.stringify(r.text));

    // GET /where: a rough place for the weather, to a tenth of a degree, nothing kept
    const cf = (o) => ({ headers: { "x-test-cf": JSON.stringify(o) } });
    const unitsBefore = (await db.prepare("SELECT COUNT(*) AS n FROM units").first()).n;
    let w = await fetch(BASE + "/where", cf({ latitude: "33.44838", longitude: "-112.07404", region: "Arizona", city: "Phoenix", postalCode: "85001" }));
    check(w.status === 200 && (await w.text()) === "ok\np 33.4 -112.1 Arizona\n", "the place is rounded to a tenth of a degree, with the region and no city or postcode");
    w = await fetch(BASE + "/where", cf({ latitude: "47.6062", longitude: "-122.3321", region: "Washington" }));
    check((await w.text()) === "ok\np 47.6 -122.3 Washington\n", "another place");
    w = await fetch(BASE + "/where", cf({ latitude: "-0.04", longitude: "0.02", region: "<b>N\u00famero 5</b>" }));
    check((await w.text()) === "ok\np 0.0 0.0 bNmero b\n", "nothing odd gets through in the region's name, and there is no minus zero");
    w = await fetch(BASE + "/where", cf({}));
    check(w.status === 404 && (await w.text()) === "err unknown\n", "no place known: it says so");
    w = await fetch(BASE + "/where", cf({ latitude: "abc", longitude: "999" }));
    check(w.status === 404, "nor a place that is not a place");
    w = await fetch(BASE + "/where", { method: "POST", body: "x" });
    check(w.status === 405, "POST /where is refused");
    check((await db.prepare("SELECT COUNT(*) AS n FROM units").first()).n === unitsBefore, "asking where stores nothing");

    // Dec 23, 2026 (firmware v0.11.20): house cards and the meeting place, here with the real clock. The full checks,
    // with a clock the test sets, are further down.
    const meetNow = async (fields) => { const x = await fetch(`${BASE}/meet`, { method: "POST", body: new URLSearchParams(fields).toString(), headers: { "content-type": "application/x-www-form-urlencoded" } }); return { status: x.status, text: await x.text() }; };
    const who = (u) => ({ unit: u.unit, key: u.key });
    await sync({ ...P1, lv: "4", sc: "1", ht: "3", bs: "42" });
    r = await sync({ ...P2, sc: "0" });
    check(r.text.includes("f FFFF01 3 0 Marigold\nn FFFF01 Pip\nc FFFF01 1 4 3 42\n"), "a friend's house card follows its f and n lines: " + JSON.stringify(r.text));
    r = await meetNow({ ...who(P1), x: "50", e: "2", n: "1" });
    check(r.status === 200 && r.text === "ok\n", "the first one into the meeting place is told nobody else is there: " + JSON.stringify(r.text));
    r = await meetNow({ ...who(P2), x: "9", e: "0", n: "0" });
    check(r.status === 200 && /^ok\nm FFFF01 3 0 3 50 2 1 \d\n$/.test(r.text), "the second is told about the first: " + JSON.stringify(r.text));
    r = await sync({ ...P2, sc: "0" });
    check(r.text.includes("\np 1\n"), "and an ordinary check-in says one friend is there: " + JSON.stringify(r.text));
    r = await sync(C);
    check(!/\n[cp] /.test(r.text), "a unit on older firmware is told none of it: " + JSON.stringify(r.text));
    await meetNow({ ...who(P1), bye: "1" });
    r = await meetNow({ ...who(P2), x: "9", e: "0", n: "0" });
    check(r.text === "ok\n", "the first says bye and is gone at once: " + JSON.stringify(r.text));
  }
} catch (e) {
  fail++; console.log("ERROR:", e.message);
} finally {
  await mf.dispose();
}

// ---------- Dec 23, 2026 (firmware v0.11.20): visits and the meeting place ----------
// These checks need to say what time it is (two seconds between writes, twenty for who is shown, sixty for who is
// counted, an hour, fourteen days). So the relay is run behind a few lines that set its clock from a header of the
// request. The relay itself is the same file, unchanged, and knows nothing of it.
const CLOCK = (relay) => `import relay from "${relay}";
const real = Date.now;
export default { async fetch(request, env) {
  const t = request.headers.get("x-test-now");
  Date.now = t ? () => Number(t) * 1000 : real;
  return relay.fetch(request, env);
} };`;
const NEW_RELAY = "src/index.js", OLD_RELAY = "test/relay_before_visits.js";   // the old one: see "Older firmware" below
function clocked(relay, bindings) {
  const mf = new Miniflare(convertV4MiniflareOptions({
    cf: false, modulesRoot: ".", compatibilityDate: "2026-12-01", d1Databases: ["DB"], bindings: { FAKE_MODEL: "1", ...bindings },
    modules: [{ type: "ESModule", path: "test/clock.mjs", contents: CLOCK("../" + relay) }, { type: "ESModule", path: relay }],
  }));
  // One call: POST form fields (or a body given as it is) at a moment the test names, or GET when fields is null
  const call = async (path, fields, now) => {
    const headers = { "content-type": "application/x-www-form-urlencoded", "x-test-now": String(now) };
    const r = await mf.dispatchFetch(BASE + path, fields === null ? { headers } : { method: "POST", headers, body: typeof fields === "string" ? fields : new URLSearchParams(fields).toString() });
    return { status: r.status, text: await r.text() };
  };
  return { mf, call, sync: (fields, now) => call("/sync", fields, now), meet: (fields, now) => call("/meet", fields, now) };
}
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

{
  const V = clocked(NEW_RELAY, { GROUP: "AA0001,AA0002,AA0003,AA0004,AA0005,AA0006,AA0007,AA0008,AA0009,AA000A", TALK_UNITS: "AA0002,AA0003" });
  try {
    const db = await V.mf.getD1Database("DB");
    const rowOf = (id) => db.prepare("SELECT sc, ht, bs, lv, meet_at, meet_x, meet_e, meet_n, meet_w FROM units WHERE id = ?").bind(id).first();
    const place = async (id) => { const u = await rowOf(id); return [u.meet_at, u.meet_x, u.meet_e, u.meet_n]; };
    const lastAsk = async () => (await V.call("/__last_model_request", null, T)).text;
    const U = (n, more) => ({ unit: "AA000" + n, key: "00000000000000a" + n, ...more });
    const who = (u) => ({ unit: u.unit, key: u.key });
    const sam = U(1, { name: "Sam", pet: "3", pal: "1" });                                    // on older firmware: it never sends a card
    const jo = U(2, { name: "Jo Jo", pet: "1", pal: "0", pn: "Pip", v: "0.11.20", lv: "7", sc: "2", ht: "5", bs: "120" });
    const mari = U(3, { name: "Marigold", pet: "2", pal: "4", pn: "Rocket", v: "0.11.20", lv: "3", sc: "0" });   // (no hat, no score sent)
    const dex = U(4, { name: "Dexter", pet: "0", pal: "2", sc: "1" });                        // (no level sent either)
    const juni = U(5, { name: "Juniper", pet: "2", pal: "1", sc: "3" });
    let T = 1798000000;                                                                       // a made-up moment; the clock only moves forward from here
    let r, u;

    // --- House cards ---
    r = await V.sync(sam, T);
    r = await V.sync(jo, T);
    check(r.status === 200 && r.text === "ok\nf AA0001 3 1 Sam\n", "a friend without a card has no c line: " + JSON.stringify(r.text));
    u = await rowOf("AA0002");
    check(u.sc === 2 && u.ht === 5 && u.bs === 120, "a unit's scene, hat and best score are stored: " + JSON.stringify(u));
    r = await V.sync(mari, T);
    check(r.text === "ok\nf AA0001 3 1 Sam\nf AA0002 1 0 Jo Jo\nn AA0002 Pip\nc AA0002 2 7 5 120\n", "a friend's card comes after its f and n lines: scene, level, hat, best: " + JSON.stringify(r.text));
    r = await V.sync(dex, T);
    check(r.text.includes("f AA0003 2 4 Marigold\nn AA0003 Rocket\nc AA0003 0 3 0 0\n"), "a hat and a score that were not sent are 0: " + JSON.stringify(r.text));
    r = await V.sync(jo, T);
    check(r.text.includes("f AA0004 0 2 Dexter\nc AA0004 1 0 0 0\n"), "and so is a level that was not sent (no n line here: its creature has no name): " + JSON.stringify(r.text));
    r = await V.sync(sam, T);
    check(r.text === "ok\nf AA0002 1 0 Jo Jo\nn AA0002 Pip\nf AA0003 2 4 Marigold\nn AA0003 Rocket\nf AA0004 0 2 Dexter\n",
          "a unit that sent no scene of its own is told no cards: its answer is as it always was: " + JSON.stringify(r.text));
    u = await rowOf("AA0001");
    check(u.sc === -1 && u.ht === 0 && u.bs === 0, "and it has no card itself: " + JSON.stringify(u));
    // values that are not a scene, a hat or a score
    let wrong = [];
    for (const bad of ["16", "99", "-1", "abc", "", "3.5", "1e1", " 2", "0x1", "99999999999", "2;DROP TABLE units", "two", "\u0662"]) {
      r = await V.sync({ ...dex, sc: bad, ht: "9", bs: "77" }, T);
      u = await rowOf("AA0004");
      if (r.status !== 200 || u.sc !== -1 || /\n[cp] /.test(r.text) || !r.text.includes("f AA0002 1 0 Jo Jo\n") || u.ht !== 9 || u.bs !== 77) wrong.push([bad, r.status, u.sc, r.text]);
    }
    check(wrong.length === 0, "a scene that is not 0 to 15 is treated as not sent, and the check-in goes ahead: " + JSON.stringify(wrong));
    r = await V.sync(jo, T);
    check(!r.text.includes("c AA0004"), "so that unit has no card for its friends to see: " + JSON.stringify(r.text));
    wrong = [];
    for (const [k, bad] of [["ht", "64"], ["ht", "-1"], ["ht", "x"], ["ht", ""], ["ht", "6.5"], ["ht", "999999999"], ["bs", "10000"], ["bs", "-5"], ["bs", "1.5"], ["bs", "abc"], ["bs", ""], ["bs", "1e3"]]) {
      r = await V.sync({ ...dex, ht: "9", bs: "77", [k]: bad }, T);
      u = await rowOf("AA0004");
      if (r.status !== 200 || u.sc !== 1 || u[k] !== 0 || u[k === "ht" ? "bs" : "ht"] !== (k === "ht" ? 77 : 9)) wrong.push([k, bad, r.status, u]);
    }
    check(wrong.length === 0, "a hat that is not 0 to 63 or a score that is not 0 to 9999 is 0, and the card stands: " + JSON.stringify(wrong));
    wrong = [];
    for (const [sc, ht, bs] of [["0", "0", "0"], ["15", "63", "9999"], ["3", "1", "1"]]) {
      await V.sync({ ...dex, sc, ht, bs }, T);
      u = await rowOf("AA0004");
      if (u.sc !== Number(sc) || u.ht !== Number(ht) || u.bs !== Number(bs)) wrong.push([sc, ht, bs, u]);
    }
    check(wrong.length === 0, "the smallest and the largest of each are taken: " + JSON.stringify(wrong));
    // the card is whatever the unit last said
    await V.sync(dex, T);
    r = await V.sync(jo, T);
    check(r.text.includes("c AA0004 1 0 0 0\n"), "(Dexter's unit has its card again)");
    await V.sync({ ...dex, sc: undefined }, T);                    // (as if it went back to older firmware)
    await V.sync({ unit: dex.unit, key: dex.key, name: "Dexter", pet: "0", pal: "2" }, T);
    r = await V.sync(jo, T);
    check(!r.text.includes("c AA0004") && r.text.includes("f AA0004 0 2 Dexter\n"), "a unit that stops sending a scene stops having a card: " + JSON.stringify(r.text));
    await V.sync(dex, T);
    await V.sync(juni, T);

    // --- The meeting place: who may call ---
    T += 100;
    const unitsBefore = (await db.prepare("SELECT COUNT(*) AS n FROM units").first()).n;
    r = await V.meet({ unit: "AA000A", key: "00000000000000aa", x: "5", e: "0", n: "0" }, T);
    check(r.status === 403 && r.text === "err wrong key\n", "a unit the relay has never seen is refused at the meeting place: " + JSON.stringify(r));
    check((await db.prepare("SELECT COUNT(*) AS n FROM units").first()).n === unitsBefore, "and is not enrolled by asking");
    wrong = [];
    for (const [what, fields] of [["a wrong key", { ...who(jo), key: "ffffffffffffffff" }], ["a unit outside the group", { unit: "AA00FF", key: jo.key }], ["a malformed unit", { ...who(jo), unit: "XYZ" }],
                                  ["a malformed key", { ...who(jo), key: "short" }], ["no fields at all", {}], ["a body that is too long", { ...who(jo), x: "1".repeat(2100) }], ["GET", null]]) {
      const a = await V.call("/meet", fields, T), b = await V.call("/sync", fields, T);
      if (a.status === 200 || a.status !== b.status || a.text !== b.text || a.text.startsWith("ok")) wrong.push([what, a, b]);
    }
    check(wrong.length === 0, "/meet refuses what /sync refuses, with the same answers (wrong key, not in the group, malformed, too long, GET): " + JSON.stringify(wrong));
    check(same(await place("AA0002"), [0, 0, 0, 0]), "(none of those put anyone in the place)");
    wrong = [];
    for (const body of ["%%%&&&===", "", "{\"unit\":\"AA0002\"}", "unit=%FF%FE&key=%00", "\u0000\u0001\u0002", "unit=AA0002", "=&=&="]) {
      r = await V.call("/meet", body, T);
      if (r.status !== 400 || !r.text.startsWith("err ")) wrong.push([body, r]);
    }
    check(wrong.length === 0, "a body that makes no sense gets a plain error, never a crash: " + JSON.stringify(wrong));

    // --- The meeting place: who is there ---
    r = await V.meet({ ...who(jo), x: "100", e: "1", n: "7" }, T);
    check(r.status === 200 && r.text === "ok\n", "the first one in is told nobody else is there: " + JSON.stringify(r));
    check(same(await place("AA0002"), [T, 100, 1, 7]), "when it was heard from, where it stands, what it did and its counter are stored");
    r = await V.meet({ ...who(mari), x: "30", e: "0", n: "0" }, T + 3);
    check(r.text === "ok\nm AA0002 1 0 5 100 1 7 3\n", "the next is told about it: creature, color, hat, where, what, counter, and how many seconds ago: " + JSON.stringify(r.text));
    r = await V.meet({ ...who(jo), x: "101", e: "1", n: "7" }, T + 4);
    check(r.text === "ok\nm AA0003 2 4 0 30 0 0 1\n", "and the first about the second, never about itself (a hat never sent is 0): " + JSON.stringify(r.text));
    r = await V.sync(sam, T + 5);
    check(r.text === "ok\nf AA0002 1 0 Jo Jo\nn AA0002 Pip\nf AA0003 2 4 Marigold\nn AA0003 Rocket\nf AA0004 0 2 Dexter\nf AA0005 2 1 Juniper\n",
          "a unit on older firmware is not told who is in the place: " + JSON.stringify(r.text));
    r = await V.sync(juni, T + 5);
    check(r.text === "ok\nf AA0001 3 1 Sam\nf AA0002 1 0 Jo Jo\nn AA0002 Pip\nc AA0002 2 7 5 120\nf AA0003 2 4 Marigold\nn AA0003 Rocket\nc AA0003 0 3 0 0\nf AA0004 0 2 Dexter\nc AA0004 1 0 0 0\np 2\n",
          "one on v0.11.20 is: how many, on a p line after the roster: " + JSON.stringify(r.text));
    r = await V.sync(jo, T + 5);
    check(r.text.includes("\np 1\n"), "a unit that is there itself is not counted in its own answer: " + JSON.stringify(r.text));
    // shown for 20 seconds (Jo Jo's was heard from at T+4, Marigold's at T+3)
    r = await V.meet({ ...who(dex), x: "200", e: "0", n: "0" }, T + 23);
    check(r.text === "ok\nm AA0002 1 0 5 101 1 7 19\nm AA0003 2 4 0 30 0 0 20\n", "after 19 and 20 seconds both are still shown, the latest heard from first: " + JSON.stringify(r.text));
    r = await V.meet({ ...who(dex), x: "200", e: "0", n: "0" }, T + 24);
    check(r.text === "ok\nm AA0002 1 0 5 101 1 7 20\n", "after 21 seconds one is no longer shown: " + JSON.stringify(r.text));
    r = await V.meet({ ...who(dex), x: "200", e: "0", n: "0" }, T + 25);
    check(r.text === "ok\n", "and then neither: " + JSON.stringify(r.text));
    // counted for 60 seconds, then forgotten (Dexter's was last written at T+25)
    r = await V.sync(juni, T + 63);
    check(r.text.includes("\np 3\n"), "after 59 and 60 seconds they still count as there: " + JSON.stringify(r.text));
    check(same(await place("AA0003"), [T + 3, 30, 0, 0]), "and what the relay holds is still held");
    r = await V.sync(juni, T + 64);
    check(r.text.includes("\np 2\n"), "after 61 seconds one does not: " + JSON.stringify(r.text));
    u = await rowOf("AA0003");
    check(same(await place("AA0003"), [0, 0, 0, 0]) && u.meet_w === 0, "and what the relay held about its time there is forgotten at that call: " + JSON.stringify(u));
    check(same(await place("AA0002"), [T + 4, 101, 1, 7]), "(the one heard from 60 seconds ago is not forgotten yet)");
    r = await V.sync(sam, T + 65);
    check(!r.text.includes("\np ") && same(await place("AA0002"), [0, 0, 0, 0]), "any unit's call does the forgetting, one on older firmware too");
    r = await V.sync(juni, T + 65);
    check(r.text.includes("\np 1\n"), "one left (20 seconds old is not shown, but counts)");
    r = await V.sync(juni, T + 86);
    check(!r.text.includes("\np "), "with nobody there, there is no p line at all: " + JSON.stringify(r.text));

    // --- The meeting place: one write in two seconds ---
    T += 200;
    await V.meet({ ...who(jo), x: "10", e: "1", n: "1" }, T);
    r = await V.meet({ ...who(jo), x: "20", e: "2", n: "2" }, T + 1);
    check(r.status === 200 && r.text === "ok\n", "a call one second after the last is still answered: " + JSON.stringify(r));
    check(same(await place("AA0002"), [T, 10, 1, 1]), "but nothing is written: " + JSON.stringify(await place("AA0002")));
    await V.meet({ ...who(mari), x: "31", e: "0", n: "0" }, T + 1);
    r = await V.meet({ ...who(mari), x: "32", e: "0", n: "0" }, T + 1);
    check(r.text === "ok\nm AA0002 1 0 5 10 1 1 1\n" && same(await place("AA0003"), [T + 1, 31, 0, 0]), "a call in the same second is answered from what is stored: " + JSON.stringify(r.text));
    await V.meet({ ...who(jo), x: "30", e: "3", n: "3" }, T + 2);
    check(same(await place("AA0002"), [T + 2, 30, 3, 3]), "two seconds after the last write, it is written again: " + JSON.stringify(await place("AA0002")));
    const pair = await Promise.all([V.meet({ ...who(jo), x: "40", e: "3", n: "4" }, T + 4), V.meet({ ...who(jo), x: "41", e: "3", n: "4" }, T + 4)]);
    u = await rowOf("AA0002");
    check(pair.every((x) => x.status === 200 && x.text.startsWith("ok\nm AA0003 ")) && u.meet_at === T + 4 && (u.meet_x === 40 || u.meet_x === 41), "two calls at the same moment are both answered: " + JSON.stringify(u));
    // values that are not a place, a thing done or a counter: what is held stays
    await V.meet({ ...who(jo), x: "50", e: "4", n: "200" }, T + 6);
    wrong = [];
    let step = 8;
    for (const bad of [{ x: "240", e: "7", n: "256" }, { x: "-1", e: "-1", n: "-1" }, { x: "abc", e: "abc", n: "abc" }, { x: "", e: "", n: "" }, {}, { x: "1e2", e: "2.0", n: "0x10" }, { x: "99999999999", e: "14", n: " 7" }]) {
      r = await V.meet({ ...who(jo), ...bad }, T + step);
      const got = await place("AA0002");
      if (r.status !== 200 || !same(got, [T + step, 50, 4, 200])) wrong.push([bad, r.status, got]);
      step += 2;
    }
    check(wrong.length === 0, "a value that is missing or out of range is treated as not sent: the unit is still there, with what it last said: " + JSON.stringify(wrong));
    await V.meet({ ...who(jo), x: "239", e: "6", n: "255" }, T + step);
    check(same(await place("AA0002"), [T + step, 239, 6, 255]), "the largest of each is taken");
    await V.meet({ ...who(jo), x: "0", e: "0", n: "0" }, T + step + 2);
    check(same(await place("AA0002"), [T + step + 2, 0, 0, 0]), "and the smallest");
    T += step + 2;
    await V.meet({ ...who(sam), x: "999", e: "9", n: "999" }, T);
    check(same(await place("AA0001"), [T, 0, 0, 0]), "for a unit that was not there, values that make no sense are 0");
    await V.meet({ ...who(sam), x: "77", e: "3", n: "8" }, T + 2);
    await V.meet(who(sam), T + 62);                                    // (nobody has called in between, so nothing has been forgotten yet)
    check(same(await place("AA0001"), [T + 62, 77, 3, 8]), "60 seconds after it was last heard from, what is held for a unit still stands");
    await V.meet(who(sam), T + 123);
    check(same(await place("AA0001"), [T + 123, 0, 0, 0]), "after 61 it does not: the unit starts from nothing, though no call in between did the forgetting");
    T += 123;

    // --- The meeting place: leaving ---
    T += 100;
    await V.meet({ ...who(jo), x: "60", e: "2", n: "9" }, T);
    await V.meet({ ...who(mari), x: "70", e: "0", n: "0" }, T);
    { const before = await rowOf("AA0003");                             // (found in review: nothing pinned this)
      r = await V.meet({ unit: "AA0003", key: "ffffffffffffffff", bye: "1" }, T);
      check(r.status !== 200 && !r.text.startsWith("ok") && same(await rowOf("AA0003"), before), "a bye with the wrong key is refused and changes nothing: " + JSON.stringify(r)); }
    r = await V.meet({ ...who(jo), bye: "1" }, T + 1);
    check(r.status === 200 && r.text === "ok\nm AA0003 2 4 0 70 0 0 1\n", "bye is answered like any other call: " + JSON.stringify(r));
    check(same(await place("AA0002"), [0, 0, 0, 0]), "and the unit is gone at once, a second after its last write: " + JSON.stringify(await place("AA0002")));
    r = await V.meet({ ...who(mari), x: "70", e: "0", n: "0" }, T + 1);
    check(r.text === "ok\n", "nobody is shown it any more: " + JSON.stringify(r.text));
    r = await V.sync(juni, T + 1);
    check(r.text.includes("\np 1\n"), "and it is not counted any more: " + JSON.stringify(r.text));
    await V.meet({ ...who(jo), x: "61", e: "2", n: "9" }, T + 2);
    check(same(await place("AA0002"), [0, 0, 0, 0]), "coming straight back, one second after leaving, is not written (bye was a write)");
    await V.meet({ ...who(jo), x: "62", e: "2", n: "9" }, T + 3);
    check(same(await place("AA0002"), [T + 3, 62, 2, 9]), "a second later it is");
    await V.meet({ ...who(jo), bye: "1" }, T + 5);
    u = await rowOf("AA0002");
    await V.meet({ ...who(jo), bye: "1" }, T + 9);
    check(same(await rowOf("AA0002"), u) && u.meet_at === 0 && u.meet_w === T + 5, "bye from a unit that is not there writes nothing");
    await V.meet({ ...who(jo), x: "63", bye: "0" }, T + 11);
    check(same(await place("AA0002"), [T + 11, 63, 0, 0]), "only bye=1 is a bye");
    await V.meet({ ...who(jo), x: "64", bye: "yes" }, T + 13);
    check(same(await place("AA0002"), [T + 13, 64, 0, 0]), "(bye=yes is not one either)");

    // --- The meeting place: only the group, at most six, the latest first ---
    T += 100;
    await V.meet({ ...who(jo), x: "1", e: "0", n: "0" }, T);
    await V.meet({ ...who(mari), x: "2", e: "0", n: "0" }, T);
    await db.prepare("INSERT INTO settings (k, v) VALUES ('group', 'AA0001,AA0002,AA0004,AA0005')").run();     // Marigold's unit is taken out of the group
    r = await V.meet({ ...who(dex), bye: "1" }, T + 1);
    check(r.text === "ok\nm AA0002 1 0 5 1 0 0 1\n", "a unit taken out of the group is not shown to the others: " + JSON.stringify(r.text));
    r = await V.sync(juni, T + 1);
    check(r.text.includes("\np 1\n"), "nor counted: " + JSON.stringify(r.text));
    r = await V.meet({ ...who(mari), x: "2", e: "0", n: "0" }, T + 2);
    check(r.status === 403 && r.text === "err not in the group\n", "and may not ask who is there: " + JSON.stringify(r));
    await db.prepare("DELETE FROM settings").run();
    T += 100;
    for (let i = 6; i <= 9; i++) await V.sync(U(i, { name: "", pet: String(i % 4), pal: "0" }), T);
    for (let i = 1; i <= 8; i++) await V.meet({ ...who(U(i)), x: String(i * 10), e: "0", n: String(i) }, T + (i === 8 ? 7 : i));   // (the last two at the same second)
    r = await V.meet({ ...who(U(9)), x: "0", e: "0", n: "0" }, T + 8);
    check(r.text === "ok\nm AA0007 3 0 0 70 0 7 1\nm AA0008 0 0 0 80 0 8 1\nm AA0006 2 0 0 60 0 6 2\nm AA0005 2 1 0 50 0 5 3\nm AA0004 0 2 0 40 0 4 4\nm AA0003 2 4 0 30 0 3 5\n",
          "with eight others there, the six heard from latest are listed, latest first: " + JSON.stringify(r.text));
    r = await V.sync(juni, T + 8);
    check(r.text.includes("\np 8\n"), "all of them count on a p line: " + JSON.stringify(r.text));

    // --- The meeting place: no AI service, no log, nothing else touched ---
    T += 100;
    await V.sync({ ...dex, out: "AA0002:1" }, T);                    // (a heart waiting for Jo Jo's unit, which has the voice)
    const before = { ask: await lastAsk(), lines: (await db.prepare("SELECT COUNT(*) AS n FROM lines").first()).n, waves: (await db.prepare("SELECT COUNT(*) AS n FROM waves").first()).n,
                     unit: await db.prepare("SELECT seen, talk_day, talk_n, sent_at, sent_n, sc, ht, bs, lv, name, pname, key FROM units WHERE id = 'AA0002'").first() };
    for (let i = 0; i < 5; i++) r = await V.meet({ ...who(jo), x: String(10 + i), e: String(i), n: String(i), wi: "4", wp: "4", wh: "1", out: "AA0003:1", ctx: "pet:kitten", name: "Zed", sc: "9" }, T + 2 * i);
    const after = { ask: await lastAsk(), lines: (await db.prepare("SELECT COUNT(*) AS n FROM lines").first()).n, waves: (await db.prepare("SELECT COUNT(*) AS n FROM waves").first()).n,
                    unit: await db.prepare("SELECT seen, talk_day, talk_n, sent_at, sent_n, sc, ht, bs, lv, name, pname, key FROM units WHERE id = 'AA0002'").first() };
    check(!/\n[^m]/.test(r.text) && same(before, after), "/meet asks the AI service nothing, logs no line, takes and sends no message, and changes nothing else about the unit: " + JSON.stringify([r.text, before, after]));
    r = await V.sync({ ...jo, tk: "0" }, T + 10);
    check(r.text.includes("w AA0004 1 10\n"), "(the heart was still waiting for an ordinary check-in)");

    // --- The meeting place: whose call does the forgetting ---
    // (Two holes an independent review found in these checks on Dec 23. The relay was right, but no check failed if
    // /meet stopped tidying up, or if a check-in stopped tidying up after the very unit that made it.)
    T += 1000;
    await V.sync(sam, T);                                              // (any call at all: whatever was held from earlier is forgotten here)
    const held = async () => (await db.prepare("SELECT id FROM units WHERE meet_at != 0 OR meet_w != 0 ORDER BY id").all()).results.map((x) => x.id);
    check(same(await held(), []), "(nothing is held about anyone's time in the place: " + JSON.stringify(await held()) + ")");
    await V.meet({ ...who(jo), x: "11", e: "1", n: "1" }, T + 1);
    await V.meet({ ...who(dex), x: "22", e: "0", n: "0" }, T + 61);
    check(same(await place("AA0002"), [T + 1, 11, 1, 1]), "60 seconds on, another unit's call to the place leaves what is held: " + JSON.stringify(await place("AA0002")));
    r = await V.meet({ ...who(dex), x: "22", e: "0", n: "0" }, T + 62);  // (no check-in in between: only /meet has been called)
    check(r.text === "ok\n" && same(await held(), ["AA0004"]), "after 61, a call to /meet does the forgetting by itself, with no check-in from anyone: " + JSON.stringify(await held()));
    await V.sync(dex, T + 121);                                         // (Dexter's unit was last written down at T + 61; nobody else is held, and nobody has called since)
    check(same(await held(), ["AA0004"]), "a unit's own check-in, 60 seconds after it was last in the place, leaves what is held about it");
    r = await V.sync(dex, T + 122);
    check(same(await held(), []) && !r.text.includes("\np "), "after 61, its own check-in forgets it, though no other unit's time there was due: " + JSON.stringify(await held()));
    T += 200;

    // --- A visit is a message: kinds 7 to 14 ---
    T += 4000;                                                         // (more than an hour on, so the hour's 30 start afresh)
    const wavesOf = (text) => text.split("\n").filter((l) => l.startsWith("w "));
    const waiting = async (id) => (await db.prepare("SELECT COUNT(*) AS n FROM waves WHERE dest = ?").bind(id).first()).n;
    await V.sync({ ...dex, out: "AA0005:7,AA0005:8,AA0005:9,AA0005:10,AA0005:11,AA0005:12" }, T);   // (six in one call: five are taken)
    await V.sync({ ...dex, out: "AA0005:12,AA0005:13,AA0005:14,AA0005:15" }, T);
    r = await V.sync(juni, T + 1);
    check(same(wavesOf(r.text), ["w AA0004 7 1", "w AA0004 8 1", "w AA0004 9 1", "w AA0004 10 1", "w AA0004 11 1", "w AA0004 12 1"]),
          "visits are taken in out= and handed over in w lines like any other message (and five a call, as ever): " + JSON.stringify(wavesOf(r.text)));
    r = await V.sync(juni, T + 2);
    check(same(wavesOf(r.text), ["w AA0004 13 2", "w AA0004 14 2", "w AA0004 15 2"]), "the rest on the next call, each once: " + JSON.stringify(wavesOf(r.text)));
    for (let i = 0; i < 4; i++) await V.sync({ ...dex, out: "AA0005:7,AA0005:8,AA0005:11,AA0005:14,AA0005:13" }, T + 3);
    await V.sync({ ...dex, out: "AA0005:14,AA0005:9" }, T + 3);        // the 30th this hour, and one too many
    check((await waiting("AA0005")) === 21, "visits count toward the 30 an hour: the 31st is not taken (" + (await waiting("AA0005")) + " waiting)");
    await V.sync({ ...dex, out: "AA0005:7" }, T + 3599);
    check((await waiting("AA0005")) === 21, "nor one sent a second before the hour is up");
    await V.sync({ ...dex, out: "AA0005:10" }, T + 3600);
    check((await waiting("AA0005")) === 22, "an hour after the first, visits are taken again");
    r = await V.sync(juni, T + 3 + 14 * 86400);
    check(wavesOf(r.text).length === 6 && wavesOf(r.text)[0] === `w AA0004 7 ${14 * 86400}`, "a visit waits 14 days: " + JSON.stringify(wavesOf(r.text)));
    r = await V.sync(juni, T + 3 + 14 * 86400 + 1);
    check(same(wavesOf(r.text), [`w AA0004 10 ${14 * 86400 + 4 - 3600}`]), "and not a second longer (the one sent an hour later is still there): " + JSON.stringify(wavesOf(r.text)));
    T += 15 * 86400;

    // --- Visits and the voice (Jo Jo's unit and Marigold's have it) ---
    const talkN = async (id) => (await db.prepare("SELECT talk_n FROM units WHERE id = ?").bind(id).first()).talk_n;
    const linesN = async (id) => (await db.prepare("SELECT COUNT(*) AS n FROM lines WHERE unit = ?").bind(id).first()).n;
    const said = (text) => text.split("\n").filter((l) => l.startsWith("r "));
    await V.sync(jo, T);                                               // (nothing waiting, and talking back on)
    let ask0 = await lastAsk(), n0 = await talkN("AA0002"), l0 = await linesN("AA0002");
    await V.sync({ ...dex, out: "AA0002:7,AA0002:9,AA0002:14" }, T);
    r = await V.sync(jo, T + 1);
    check(same(wavesOf(r.text), ["w AA0004 7 1", "w AA0004 9 1", "w AA0004 14 1"]) && !/\n[rth] /.test(r.text), "three visits arrive, and the creature says nothing about them: " + JSON.stringify(r.text));
    check((await lastAsk()) === ask0 && (await talkN("AA0002")) === n0 && (await linesN("AA0002")) === l0, "with only visits arriving, the AI service is not asked at all and nothing is logged");
    await V.sync({ ...dex, out: "AA0002:1,AA0002:9,AA0002:2,AA0002:14,AA0002:31" }, T + 2);
    r = await V.sync(jo, T + 3);
    let ask = JSON.parse(await lastAsk());
    check(same(said(r.text), ["r AA0004 1 Ooh, a heart from a dinosaur!", "r AA0004 2 Ooh, a fart from a dinosaur!"]),
          "a heart and a fart among visits: a line about each, against the right message, and none about a visit: " + JSON.stringify(said(r.text)));
    check(same(ask.want.reactions, [{ from: "a dinosaur", kind: "heart" }, { from: "a dinosaur", kind: "fart" }]) && ask.want.songs === 0,
          "and the AI service was asked about those two only, by name: " + JSON.stringify(ask.want));
    await V.sync({ ...dex, out: "AA0002:0,AA0002:7,AA0002:1,AA0002:8,AA0002:2" }, T + 4);
    await V.sync({ ...dex, out: "AA0002:3" }, T + 4);
    r = await V.sync(jo, T + 5);
    ask = JSON.parse(await lastAsk());
    check(same(said(r.text).map((l) => l.split(" ").slice(1, 5).join(" ")), ["AA0004 0 Ooh, a", "AA0004 1 Ooh, a", "AA0004 2 Ooh, a", "AA0004 3 Ooh, a"]) && same(ask.want.reactions.map((x) => x.kind), ["wave", "heart", "fart", "flowers"]),
          "visits do not use up the four lines an answer may carry: " + JSON.stringify(said(r.text)));
    check(!/undefined|null/.test(JSON.stringify(ask.want)), "(nothing without a name went to the AI service: " + JSON.stringify(ask.want) + ")");
    // a visit that leaves a song (14) carries no written tune; a song (6) still does
    await V.sync({ ...jo, out: "AA0003:14,AA0003:6,AA0003:14" }, T + 6);
    ask = JSON.parse(await lastAsk());
    const stored = (await db.prepare("SELECT kind, data FROM waves WHERE dest = 'AA0003' ORDER BY n").all()).results;
    check(ask.want.songs === 1 && same(stored.map((x) => [x.kind, x.data.split("|")[0]]), [[14, ""], [6, "Song 1"], [14, ""]]), "one tune is asked for and written, for the song; none for a visit that leaves a song: " + JSON.stringify(stored));
    ask0 = await lastAsk(); n0 = await talkN("AA0002");
    await V.sync({ ...jo, out: "AA0003:14" }, T + 7);
    check((await lastAsk()) === ask0 && (await talkN("AA0002")) === n0, "a visit that leaves a song, on its own, asks the AI service nothing");
    r = await V.sync(mari, T + 8);
    check(same(wavesOf(r.text).map((l) => l.split("|")[0]), ["w AA0002 14 2", "w AA0002 6 2 Song 1", "w AA0002 14 2", "w AA0002 14 1"]) && same(said(r.text), ["r AA0002 6 Ooh, a song from Pip the sasquatch!"]),
          "so it arrives with no tune (the toy plays its own), beside a song that has one: " + JSON.stringify(r.text));
  } catch (e) {
    fail++; console.log("ERROR (visits):", e.stack || e.message);
  } finally {
    await V.mf.dispose();
  }
}

// ---------- Older firmware (v0.11.19 and before) gets, byte for byte, the answers it always got ----------
// test/relay_before_visits.js is the relay exactly as it was before visits (src/index.js at commit e1374b5; the
// check below fails if a single byte of it changes). Both relays are run side by side. The old one first works
// alone for a while, as the real one has; its database is then copied to the new one, as a deploy would find it.
// From there every call is made to both, at the same moment by the test's clock. Wherever the call carries no valid
// "sc" (which is every call older firmware can make), the two answers must be the same, byte for byte, whatever the
// units on v0.11.20 have been doing in between: sending cards, standing in the meeting place, leaving visits.
{
  const { createHash } = await import("node:crypto");
  const oldSource = readFileSync(new URL("./relay_before_visits.js", import.meta.url));
  check(createHash("sha256").update(oldSource).digest("hex") === "b09b8898d75db56298d6c42be7796c898fa9d1b522e07d0b2df1f54c3e91cee1", "(the copy of the relay as it was before visits has not been touched)");
  const bindings = { GROUP: "0A1B2C,0D4E5F,0F6A7B,0C8D9E,0B1A2D,0E3F4A", TALK_UNITS: "0A1B2C,0F6A7B" };
  const Old = clocked(OLD_RELAY, bindings), New = clocked(NEW_RELAY, bindings);
  try {
    const oldDb = await Old.mf.getD1Database("DB"), newDb = await New.mf.getD1Database("DB");
    let T = 1798500000;
    // Three on older firmware for good: one with the voice, one from before v0.11 (five fields), one with talking off
    const sam = { unit: "0A1B2C", key: "00112233445566aa", name: "Sam", pet: "3", pal: "0", pn: "Biscuit", v: "0.11.19", bt: "80", ch: "0", lv: "5", up: "42", rs: "power on" };
    const avery = { unit: "0F6A7B", key: "0123456789abcdef", name: "Avery", pet: "0", pal: "2" };
    const wren = { unit: "0C8D9E", key: "aabbccddeeff0011", name: "Wren", pet: "1", pal: "3", pn: "Moss", v: "0.11.18", lv: "2", tk: "0" };
    // Two that will be updated to v0.11.20 after the deploy
    const juni = { unit: "0D4E5F", key: "8899aabbccddeeff", name: "Juniper", pet: "2", pal: "1", pn: "Pickle", v: "0.11.19", lv: "9" };
    const otis = { unit: "0B1A2D", key: "1020304050607080", name: "Otis", pet: "1", pal: "5", v: "0.11.19", lv: "1" };
    const who = (u) => ({ unit: u.unit, key: u.key });
    const card = (u, sc, ht, bs) => ({ ...u, v: "0.11.20", sc, ht, bs });

    // The old relay on its own: everyone checks in, and a few messages are left waiting
    for (const u of [sam, avery, wren, juni, otis]) await Old.sync(u, T);
    await Old.sync({ ...juni, out: "0A1B2C:1,0F6A7B:0,0C8D9E:2" }, T + 1);
    await oldDb.prepare("INSERT INTO settings (k, v) VALUES ('talk_units', '0A1B2C,0F6A7B')").run();
    // Its database, copied whole (tables, indexes, rows) to where the new relay will find it
    const made = (await oldDb.prepare("SELECT type, name, sql FROM sqlite_master WHERE sql IS NOT NULL AND name NOT LIKE 'sqlite_%' AND name NOT LIKE '_cf_%' AND name NOT LIKE 'd1_%' ORDER BY type DESC").all()).results;
    for (const m of made) await newDb.prepare(m.sql).run();
    let copied = 0;
    for (const m of made.filter((x) => x.type === "table")) {
      for (const row of (await oldDb.prepare(`SELECT * FROM ${m.name}`).all()).results) {
        const cols = Object.keys(row);
        await newDb.prepare(`INSERT INTO ${m.name} (${cols.join(", ")}) VALUES (${cols.map(() => "?").join(", ")})`).bind(...cols.map((c) => row[c])).run();
        copied++;
      }
    }
    const oldColumns = (await oldDb.prepare("PRAGMA table_info(units)").all()).results.map((x) => x.name);
    const unitsAsLeft = (await oldDb.prepare(`SELECT ${oldColumns.join(", ")} FROM units ORDER BY id`).all()).results;
    check(made.length >= 6 && copied >= 9 && unitsAsLeft.length === 5 && !oldColumns.includes("sc"), `(the old relay's database was copied: ${made.length} tables and indexes, ${copied} rows)`);

    // The deploy. The first call of all is the one the README gives for checking a deploy: /meet as a unit that is
    // not in the group. It tells the two relays apart, changes nothing a unit can see, and makes the new relay add
    // its columns. Then the meeting place, from a unit just updated, and then a unit on older firmware.
    let compared = 0, linesSeen = "";
    const differ = [];
    const both = async (path, fields, now, what) => {
      const a = await Old.call(path, fields, now), b = await New.call(path, fields, now);
      const mustMatch = path !== "/meet" && !(fields && typeof fields === "object" && /^\d+$/.test(fields.sc || "") && Number(fields.sc) <= 15);
      if (mustMatch) {
        compared++;
        if (a.status !== b.status || a.text !== b.text) differ.push([what, a, b]);
        if (path === "/sync") for (const l of b.text.split("\n")) if (l[1] === " " && !linesSeen.includes(l[0])) linesSeen += l[0];
      }
      return b;
    };
    let r = await Old.call("/meet", "unit=000000&key=0000000000000000", T + 2);
    check(r.status === 404 && r.text === "err not found\n", "the README's check of a deploy, on the old relay: " + JSON.stringify(r));
    r = await New.call("/meet", "unit=000000&key=0000000000000000", T + 2);
    check(r.status === 403 && r.text === "err not in the group\n", "and on the new one, with the database as the old relay left it: " + JSON.stringify(r));
    const newColumns = (await newDb.prepare("PRAGMA table_info(units)").all()).results.map((x) => x.name);
    check(oldColumns.every((c) => newColumns.includes(c)) && ["sc", "ht", "bs", "meet_at", "meet_x", "meet_e", "meet_n", "meet_w"].every((c) => newColumns.includes(c)),
          "and it added the new columns by itself, with nothing run by hand: " + newColumns.slice(oldColumns.length).join(", "));
    const kept = (await newDb.prepare(`SELECT ${oldColumns.join(", ")} FROM units ORDER BY id`).all()).results;
    check(same(kept, unitsAsLeft), "every row already there is as it was");
    const fresh = (await newDb.prepare("SELECT sc, ht, bs, meet_at, meet_x, meet_e, meet_n, meet_w FROM units ORDER BY id").all()).results;
    check(fresh.length === 5 && fresh.every((x) => same(x, { sc: -1, ht: 0, bs: 0, meet_at: 0, meet_x: 0, meet_e: 0, meet_n: 0, meet_w: 0 })), "and no unit has a card or is in the meeting place until it says so");
    r = await both("/meet", { ...who(juni), x: "5", e: "0", n: "0" }, T + 2);
    check(r.status === 200 && r.text === "ok\n", "a unit just updated can go straight to the meeting place: " + JSON.stringify(r));
    r = await both("/sync", avery, T + 2, "the first check-in after the deploy");
    check(r.status === 200 && r.text.includes("w 0D4E5F 0 1\n"), "(a message left before the deploy arrives after it: " + JSON.stringify(r.text) + ")");

    await both("/sync", { ...sam, wi: "2", wp: "1", wh: "1", ctx: "pet:kitten;pep:Steady;mood:happy;ev:had a snack~played fetch;day:12" }, T + 3, "older firmware with the voice, a heart waiting");
    await both("/sync", wren, T + 3, "older firmware, talking off, a fart waiting");
    // Two units are updated: they send cards, and stand in the meeting place
    r = await both("/sync", card(juni, "2", "5", "120"), T + 10);
    r = await both("/sync", card(otis, "1", "0", "30"), T + 10);
    check(r.text.includes("c 0D4E5F 2 9 5 120\n"), "(on the new relay the updated units see each other's cards: " + JSON.stringify(r.text) + ")");
    r = await both("/meet", { ...who(juni), x: "40", e: "1", n: "1" }, T + 11);
    r = await both("/meet", { ...who(otis), x: "90", e: "0", n: "0" }, T + 12);
    check(r.text === "ok\nm 0D4E5F 2 1 5 40 1 1 1\n", "(and each other in the meeting place: " + JSON.stringify(r.text) + ")");
    r = await both("/sync", card(juni, "2", "5", "120"), T + 13);
    check(r.text.includes("\np 1\n"), "(and are told one friend is there)");
    for (const [u, what] of [[sam, "with the voice"], [avery, "from before v0.11"], [wren, "talking off"]]) {
      r = await both("/sync", u, T + 14, "older firmware " + what + ", while two friends have cards and are in the meeting place");
      check(!/\n[cpm] /.test(r.text), `older firmware ${what} is sent no c, p or m line: ` + JSON.stringify(r.text));
    }
    // Visits (and a heart, a song, and kinds from the future) left for units on older firmware by an updated one.
    // A new unit never offers a visit to a friend without a card, so this should not happen; if it does, older
    // firmware shows each visit as a wave, and its answer is what the old relay would have given.
    await both("/sync", { ...card(juni, "2", "5", "120"), out: "0A1B2C:7,0A1B2C:9,0A1B2C:1,0A1B2C:14,0A1B2C:6" }, T + 20);
    await both("/sync", { ...card(otis, "1", "0", "30"), out: "0F6A7B:8,0F6A7B:14,0C8D9E:10,0C8D9E:14,0F6A7B:31" }, T + 20);
    r = await both("/sync", { ...sam, wi: "3", wp: "2", ctx: "pet:kitten;pep:Peppy;mood:sad;ev:got a heart from Juniper" }, T + 21, "older firmware with the voice: visits, a heart and a song waiting, lines asked for");
    check(r.text.includes("w 0D4E5F 9 1\n") && r.text.includes("r 0D4E5F 9 Ooh, a wave from Pickle the axolotl!\n") && r.text.includes("r 0D4E5F 14 Ooh, a wave from Pickle the axolotl!\n"),
          "older firmware shows a visit as a wave, and is still given a line about a wave, as before: " + JSON.stringify(r.text));
    await both("/sync", { ...avery, wi: "2" }, T + 22, "older firmware from before v0.11, with the voice: visits and a future kind waiting");
    await both("/sync", wren, T + 22, "older firmware, talking off: visits waiting");
    await both("/sync", { ...sam, out: "0F6A7B:6,0C8D9E:6,0F6A7B:14,0D4E5F:3,0B1A2D:12" }, T + 23, "older firmware sends songs, and kinds it could not really send");
    await both("/sync", avery, T + 24, "a song with a tune arrives on older firmware");
    await both("/sync", wren, T + 24, "and on one with talking off, without its tune");
    r = await both("/sync", card(juni, "2", "5", "120"), T + 25);
    // An updated unit that goes back to older firmware, or sends a scene that is not one: the old answers again
    await both("/sync", { ...sam, out: "0B1A2D:4,0B1A2D:9" }, T + 26, "older firmware sends a ball and a visit");
    r = await both("/sync", { ...otis, v: "0.11.19" }, T + 27, "a unit that went back to older firmware");
    check(r.text.includes("w 0A1B2C 12 4\n") && !/\n[cp] /.test(r.text), "a unit that went back to older firmware is answered as the old relay would: " + JSON.stringify(r.text));
    for (const bad of ["16", "-1", "", "x", "1.0"]) await both("/sync", { ...otis, v: "0.11.20", sc: bad, ht: "3", bs: "4" }, T + 28, "a scene that is not a scene: " + JSON.stringify(bad));
    r = await both("/sync", card(juni, "2", "5", "120"), T + 29);
    check(!r.text.includes("c 0B1A2D"), "(and its friends no longer see a card for it)");
    // What is refused, and the other addresses
    await both("/sync", { ...sam, key: "ffffffffffffffff" }, T + 30, "a wrong key");
    await both("/sync", { unit: "ABCDEF", key: sam.key, name: "X" }, T + 30, "a unit outside the group");
    await both("/sync", { ...sam, unit: "XYZ" }, T + 30, "a malformed unit");
    await both("/sync", { ...sam, key: "short" }, T + 30, "a malformed key");
    await both("/sync", { ...sam, ctx: "x".repeat(2100) }, T + 30, "a body that is too long");
    await both("/sync", null, T + 30, "GET /sync");
    await both("/", null, T + 30, "the front page");
    await both("/v2/sync", null, T + 30, "another address");
    await both("/where", null, T + 30, "GET /where");
    await both("/sync", "%%%&&&===", T + 30, "a body that makes no sense");
    // Later: the meeting place has emptied and been forgotten; an hour on; the next day
    await both("/meet", { ...who(juni), x: "41", e: "2", n: "2" }, T + 40);
    await both("/sync", sam, T + 100, "older firmware, 60 seconds after a friend was last in the meeting place");
    await both("/sync", avery, T + 101, "and 61 seconds after (what the relay held is forgotten at this call)");
    check(same(await newDb.prepare("SELECT meet_at, meet_x, meet_w FROM units WHERE id = '0D4E5F'").first(), { meet_at: 0, meet_x: 0, meet_w: 0 }), "(it was: a call from older firmware does the forgetting too)");
    await both("/meet", { ...who(juni), x: "42", e: "2", n: "3" }, T + 110);
    await both("/meet", { ...who(juni), bye: "1" }, T + 111);
    for (let i = 0; i < 7; i++) await both("/sync", { ...sam, out: "0F6A7B:0,0F6A7B:1,0F6A7B:2,0F6A7B:3,0F6A7B:4" }, T + 120 + i, "older firmware sends five more (30 an hour)");
    await both("/sync", avery, T + 130, "six of many waiting");
    await both("/sync", avery, T + 131, "the next six");
    await both("/sync", { ...sam, wi: "4", wp: "4", wh: "1", out: "0F6A7B:5", ctx: "pet:kitten;mood:glum" }, T + 3700, "older firmware an hour later");
    await both("/sync", { ...avery, wi: "1", wp: "1", wh: "1" }, T + 90000, "the next day");
    await both("/sync", wren, T + 15 * 86400, "fifteen days on: what waited too long is gone");
    await both("/sync", { ...wren, tk: undefined, pn: "Moss" }, T + 15 * 86400 + 1, "talking switched back on");

    check(differ.length === 0, `older firmware gets the old answers, byte for byte (${compared} calls compared); these differ: ` + JSON.stringify(differ));
    check(compared >= 40 && ["f", "n", "w", "t", "h", "r"].every((c) => linesSeen.includes(c)) && !/[cpm]/.test(linesSeen), `(the answers to its check-ins held every kind of line older firmware knows, and no other: ${linesSeen})`);
    // And the two databases agree on everything the old relay knows about
    const dump = async (db) => ({
      units: (await db.prepare(`SELECT ${oldColumns.join(", ")} FROM units ORDER BY id`).all()).results,
      waves: (await db.prepare("SELECT dest, src, kind, at, data FROM waves ORDER BY n").all()).results,
      lines: (await db.prepare("SELECT unit, at, kind, text FROM lines ORDER BY n").all()).results,
      settings: (await db.prepare("SELECT k, v FROM settings ORDER BY k").all()).results,
    });
    const a = await dump(oldDb), b = await dump(newDb);
    for (const t of Object.keys(a)) check(same(a[t], b[t]), `after all that the two databases hold the same ${t} (${a[t].length} rows), new columns aside`);
  } catch (e) {
    fail++; console.log("ERROR (older firmware):", e.stack || e.message);
  } finally {
    await Old.mf.dispose(); await New.mf.dispose();
  }
}

// The answers recorded for the people writing the phone app (integration/fixtures/relay_sync_v1.json, captured from
// the real relay before visits by test/capture_fixtures.mjs): the same requests, in the same order, get the same
// answers from this relay.
{
  const file = fileURLToPath(new URL("../../integration/fixtures/relay_sync_v1.json", import.meta.url));
  if (!existsSync(file)) console.log("(the recorded answers are not beside the relay here: they were not replayed)");
  else {
    const R = clocked(NEW_RELAY, { GROUP: "0A1B2C,0D4E5F,0F6A7B", TALK_UNITS: "0A1B2C" });
    try {
      const differ = [];
      const steps = JSON.parse(readFileSync(file, "utf8"));
      for (const s of steps) {
        const r = await R.call(s.request.path, s.request.method === "POST" ? s.request.body : null, 1798900000);
        if (r.status !== s.response.status || r.text !== s.response.body) differ.push([s.name, r, s.response]);
      }
      check(steps.length >= 20 && differ.length === 0, `the ${steps.length} recorded requests get the recorded answers, byte for byte; these differ: ` + JSON.stringify(differ));
    } catch (e) {
      fail++; console.log("ERROR (recorded answers):", e.stack || e.message);
    } finally {
      await R.mf.dispose();
    }
  }
}

console.log(`relay: ${pass} checks passed, ${fail} failed`);
if (fail) { console.log(log.slice(-3000)); process.exitCode = 1; }
