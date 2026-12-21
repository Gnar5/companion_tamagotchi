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
  }
} catch (e) {
  fail++; console.log("ERROR:", e.message);
} finally {
  await mf.dispose();
}
console.log(`relay: ${pass} checks passed, ${fail} failed`);
if (fail) { console.log(log.slice(-3000)); process.exitCode = 1; }
