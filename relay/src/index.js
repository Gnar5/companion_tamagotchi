// Companion relay: passes friend messages between companions in different homes, keeps an eye on how each unit
// is doing, and (where switched on) gives each creature a voice: short lines and little tunes written by Claude.
//
// The main endpoint is POST /sync, form-encoded. A companion calls it every minute or so while it is awake:
//   unit=774924&key=<16 hex>&name=Sam&pet=1&pal=0&out=123456:0,654321:6
//   (from firmware v0.11) &pn=Biscuit   its creature's own name
//                         &v=0.11.0&bt=80&ch=0&lv=5&up=42&rs=power%20on&sk=0.11.1   how the unit itself is doing:
//                             version, battery percent (-1 = none), charging, level, minutes since it started, why
//                             it last restarted, and an update it had to give up on
//                         &tk=0         its owner has switched talking off: write nothing for it
//   (from firmware v0.11.20) &sc=0&ht=5&bs=120   its house card, so a friend's creature can come to visit: the
//                             scene its world is in (0 to 15), the hat it has on (0 to 63) and its best hop score
//                             (0 to 9999). A unit that sends sc has a card. One that is missing or out of range is
//                             treated as not sent, and the rest of the call goes ahead as before.
//   (from firmware v0.11.22) &gm=1   it can play tic-tac-toe with a friend (0 to 15; missing or out of range is 0)
//   (optional) &wi=3&wp=2&wh=1&ctx=pet:kitten;pep:Steady;fav:rain;mood:happy;wx:clear;hour:14;scene:desert;lv:5
//              ctx may also carry ev:<thing>~<thing>~... (what just happened to it, newest first) and day:<days it has been around>
// The relay checks the unit, saves its name and creature, stores what it sends, and answers in plain lines
// (easy to read on the ESP32 without a JSON library):
//   ok
//   f <unit> <pet> <pal> <name>              one line per friend in the group (never the caller itself)
//   n <unit> <creature's name>               after that friend's f line, if its creature has been named
//   c <unit> <scene> <level> <hat> <best> <games>   after those, that friend's house card, if it has one. Only a
//                                             caller that sent sc itself is told (so answers to older firmware do not
//                                             grow). The sixth number is the gm that friend last sent (0: it cannot
//                                             play); firmware v0.11.20 and v0.11.21 read the first five and stop
//   p <count>                                 how many other units of the group are in the meeting place right now
//                                             (heard from there in the last 60 seconds). Only for a caller that sent
//                                             sc, and only when it is more than none
//   w <from> <kind> <age> [title|hz:ms,...]   one line per message waiting for the caller (then gone); a song
//                                             can carry its tune
//   t i <text> / t p <text>                   lines to say now and then (i) or when tapped (p), if asked for
//   h <title>|hz:ms,...                       a tune to hum, if asked for
//   r <from> <kind> <text>                    what it says about a message that just arrived
// Errors answer one line: "err <why>" with status 400 or 403.
//
// POST /meet (firmware v0.11.20 on) is the meeting place: one shared place where the creatures of everyone in the
// group who has it open right now are together. A companion calls it every 4 seconds or so while the place is open:
//   unit=774924&key=<16 hex>&x=120&e=1&n=7      where its creature stands (0 to 239), the last thing it did (a
//                                               message kind, 0 to 6) and a counter that goes up with each new thing
//   ...&bye=1                                    it has left
// and is told who else is there: "ok", then up to six lines, the most recently heard from first:
//   m <unit> <pet> <pal> <hat> <x> <e> <n> <age>   age: seconds since that unit was heard from
// See meet() below.
//
// Firmware ignores any line it does not know, so new kinds of line can be added here without breaking older units;
// and every field after pal is optional, so older firmware keeps working unchanged.
//
// Who may use it: only the unit IDs in the group. Each unit makes up its own key the first time it calls; the
// relay remembers it and refuses that unit ID with any other key afterwards ("trust on first use"). To let a unit
// start over (a reflashed board), delete its row in the units table.
//
// Settings live in the database, in the settings table (k, v), so they can be changed without deploying again:
//   group       the unit IDs that may use the relay, comma-separated
//   talk_units  the units that get the voice ("*" = all, "" = none)
//   talk        "off" silences the voice for every unit at once; anything else (or no row) leaves it on
// A setting with no row falls back to the variable of the same name in wrangler.toml (GROUP, TALK_UNITS).
//
// The voice: only for units in talk_units, only with the ANTHROPIC_API_KEY secret set, and never for a unit whose
// owner has switched talking off. Otherwise nothing changes: no lines, and songs arrive without a tune (the toy
// plays its own). Each unit may cause at most TALK_PER_DAY model calls a day. Everything the model writes is checked
// here before it is sent: plain letters only, short, nothing from a list of words a kids' toy should never say,
// nothing needy or guilt-tripping, nothing that asks for personal details, and nothing built on a word it has been
// overusing. Lines that fail are kept in the log (kind x) so they can be read back.
//
// Message kinds are numbers: 0 wave, 1 heart, 2 fart, 3 flowers, 4 ball, 5 snack, 6 song. Kinds up to MAX_KIND
// are accepted, so new kinds can arrive later with a firmware update alone.
// From firmware v0.11.20 a visit to a friend's house is a message too: 7 came by and left nothing, and 8 to 14 came
// by and left a wave, a heart, a fart, flowers, a ball, a snack or a song (8 plus that thing's own number). They are
// passed on like any other, under the same limits. The voice has no names for them: it says nothing about a visit,
// and a visit that leaves a song carries no written tune (the toy plays its own).
// From firmware v0.11.22 two friends can play tic-tac-toe, and kinds 15 to 63 are kept for games: 15 a new game,
// 16 let us start over, 17 the game is off, and 20 to 55 a move (which square, and how many were taken before it).
// The relay does not know the rules and keeps no board: to it a move is a number passed on like any other, in the
// order it was sent. Two things are different for these kinds. They do not count against the 30 messages an hour:
// they have an allowance of their own (GAMES_PER_HOUR), since a game is many small messages. And the voice is asked
// nothing about them and says nothing about them, as for a visit.
// A game's message is only taken for a unit that plays: one whose latest call said gm=1 or more. For any other unit
// it is dropped as it comes in, so a toy on older firmware, which would show every one of them as a wave, is never
// handed one, whoever sends it.

const MAX_KIND = 63;
const GAME_KIND = 15;       // kinds from this one up to MAX_KIND are a game's messages
const MAX_OUT = 5;          // messages accepted per sync, of every kind together
const MAX_PER_HOUR = 30;    // messages a unit may send in an hour (kinds below GAME_KIND)
const GAMES_PER_HOUR = 600; // a game's messages a unit may send in an hour, counted apart from those
const MAX_DELIVER = 6;      // messages handed to a unit in one answer. Every firmware so far reads at most six "w" lines
                            // from an answer and ignores the rest, so six is all an answer may carry. The rest stay
                            // waiting, oldest first, for the unit's next calls. (Until Dec 21, 2026 an answer carried up
                            // to 20 and all of them were deleted: a unit with more than six waiting lost the newest.)
const KEEP_DAYS = 14;       // undelivered messages older than this are dropped
const TALK_PER_DAY = 40;    // model calls one unit may cause in a day
const KEEP_LINES = 300;     // lines kept per unit, newest first (to read back, and so it does not repeat itself)
const RECENT_LINES = 12;    // of those, how many the model sees each time
const LOOK_BACK = 30;       // and how many are searched for words it keeps coming back to
const SPARE = 2;            // extra lines asked of the model, since some will not pass the checks
const KIND_SONG = 6;
const MEET_SHOWN = 20;      // the meeting place: a unit heard from this many seconds ago or less is shown to the others,
const MEET_COUNTED = 60;    // one heard from this many seconds ago or less counts as there ("p"), and after that what
                            // the relay holds about its time in the place is forgotten,
const MEET_MOST = 6;        // an answer lists at most this many others (the firmware shows six),
const MEET_WRITE_EVERY = 2; // and a unit's place in it is written to the database at most once in this many seconds
const PETS = ["dinosaur", "sasquatch", "axolotl", "kitten"];
const KINDS = ["wave", "heart", "fart", "flowers", "ball", "snack", "song"];
const aKind = (kind) => (/^[aeiou]/.test(kind) ? "an " : "a ") + kind;   // "a kitten", "an axolotl"

const SCHEMA = [
  "CREATE TABLE IF NOT EXISTS units (id TEXT PRIMARY KEY, key TEXT NOT NULL, name TEXT NOT NULL DEFAULT '', pet INTEGER NOT NULL DEFAULT 0, pal INTEGER NOT NULL DEFAULT 0, seen INTEGER NOT NULL DEFAULT 0, sent_at INTEGER NOT NULL DEFAULT 0, sent_n INTEGER NOT NULL DEFAULT 0, talk_day INTEGER NOT NULL DEFAULT 0, talk_n INTEGER NOT NULL DEFAULT 0)",
  "CREATE TABLE IF NOT EXISTS waves (n INTEGER PRIMARY KEY AUTOINCREMENT, dest TEXT NOT NULL, src TEXT NOT NULL, kind INTEGER NOT NULL, at INTEGER NOT NULL, data TEXT NOT NULL DEFAULT '')",
  "CREATE INDEX IF NOT EXISTS waves_dest ON waves (dest)",
  "CREATE INDEX IF NOT EXISTS waves_at ON waves (at)",   // (added Dec 24, 2026: every check-in deletes what waited too long, by age)
  "CREATE TABLE IF NOT EXISTS lines (n INTEGER PRIMARY KEY AUTOINCREMENT, unit TEXT NOT NULL, at INTEGER NOT NULL, kind TEXT NOT NULL, text TEXT NOT NULL)",
  "CREATE INDEX IF NOT EXISTS lines_unit ON lines (unit, n)",
  "CREATE TABLE IF NOT EXISTS settings (k TEXT PRIMARY KEY, v TEXT NOT NULL)",
];
// Columns added to units after the first version (Dec 13, for firmware v0.11). Each has a default, so rows written
// before they existed, and by firmware that does not send them, stay valid.
const UNIT_COLUMNS = [
  ["pname", "TEXT NOT NULL DEFAULT ''"],      // its creature's own name
  ["talk", "INTEGER NOT NULL DEFAULT 1"],     // 0 = its owner switched talking off
  ["fw", "TEXT NOT NULL DEFAULT ''"],         // firmware version ('' = older than v0.11, which does not say)
  ["fw_at", "INTEGER NOT NULL DEFAULT 0"],    // when that version was first seen
  ["bat", "INTEGER NOT NULL DEFAULT -1"],     // battery percent, -1 = no battery or not known
  ["chg", "INTEGER NOT NULL DEFAULT 0"],      // 1 = charging (the percent reads high then)
  ["lv", "INTEGER NOT NULL DEFAULT 0"],       // its level
  ["up", "INTEGER NOT NULL DEFAULT 0"],       // minutes since it last started
  ["rs", "TEXT NOT NULL DEFAULT ''"],         // why it last restarted
  ["skip", "TEXT NOT NULL DEFAULT ''"],       // an update it gave up on after it would not start
  // Added Dec 23, 2026, for firmware v0.11.20. A unit's house card:
  ["sc", "INTEGER NOT NULL DEFAULT -1"],      // the scene its world is in (-1 = it has no card: older firmware)
  ["ht", "INTEGER NOT NULL DEFAULT 0"],       // the hat it has on
  ["bs", "INTEGER NOT NULL DEFAULT 0"],       // its best hop score
  // and its place in the meeting place. These five are all the relay keeps about that, and there is no history:
  ["meet_at", "INTEGER NOT NULL DEFAULT 0"],  // when it was last heard from there (0 = it is not there)
  ["meet_x", "INTEGER NOT NULL DEFAULT 0"],   // where its creature stands, across the 240-wide canvas
  ["meet_e", "INTEGER NOT NULL DEFAULT 0"],   // the last thing it did there, as a message kind
  ["meet_n", "INTEGER NOT NULL DEFAULT 0"],   // a counter that goes up with each new thing it does
  ["meet_w", "INTEGER NOT NULL DEFAULT 0"],   // when the relay last wrote the four above (to keep to one write in 2 seconds)
  // Added Dec 24, 2026, for firmware v0.11.22 (tic-tac-toe):
  ["gm", "INTEGER NOT NULL DEFAULT 0"],       // what it said it can play (0 = nothing: older firmware; 1 = tic-tac-toe)
  ["game_at", "INTEGER NOT NULL DEFAULT 0"],  // a game's messages have an hourly allowance of their own, kept as sent_at
  ["game_n", "INTEGER NOT NULL DEFAULT 0"],   // and sent_n keep the other: when its hour started, and how many since
];

function reply(text, status = 200) {
  return new Response(text, { status, headers: { "content-type": "text/plain; charset=utf-8", "cache-control": "no-store" } });
}

// A whole number from lo to hi, written in digits and nothing else; anything else (missing, a minus sign, letters,
// too big) is -1, "not sent". For the fields added with firmware v0.11.20.
function whole(s, lo, hi) {
  if (typeof s !== "string" || !/^\d{1,6}$/.test(s)) return -1;
  const v = parseInt(s, 10);
  return v >= lo && v <= hi ? v : -1;
}

// Names come from the owner's setup page. Keep them short and on one line.
function cleanName(s, max = 16) {
  return (s || "").replace(/[\x00-\x1f\x7f]/g, "").trim().slice(0, max);
}

let schemaReady = false;
async function ensureSchema(db) {
  if (schemaReady) return;
  await db.batch(SCHEMA.map((q) => db.prepare(q)));
  let have = null;
  try {
    const info = await db.prepare("PRAGMA table_info(units)").all();
    have = new Set((info.results || []).map((r) => r.name));
  } catch { /* not allowed to ask: try each column, and ignore the ones that are already there */ }
  for (const [name, def] of UNIT_COLUMNS) {
    if (have && have.has(name)) continue;
    try { await db.prepare(`ALTER TABLE units ADD COLUMN ${name} ${def}`).run(); }
    catch (e) { if (!/duplicate column/i.test(String(e && e.message))) throw e; }
  }
  schemaReady = true;
}

// The settings: a row in the settings table wins; otherwise the variable from wrangler.toml
async function loadSettings(db, env) {
  const rows = await db.prepare("SELECT k, v FROM settings").all();
  const s = {};
  for (const r of rows.results || []) s[r.k] = r.v;
  const list = (v) => (v || "").toUpperCase().split(/[\s,]+/).filter(Boolean);
  return {
    group: list(s.group !== undefined ? s.group : env.GROUP),
    talkUnits: list(s.talk_units !== undefined ? s.talk_units : env.TALK_UNITS),
    talk: String(s.talk || "on").trim().toLowerCase() !== "off",
  };
}

// ---------- The voice ----------
// Everything the model writes is checked against these before a unit ever sees it. They are lists of whole words
// and phrases ("ass" does not catch "grass"), and they are deliberately strict: a line that is turned down costs
// nothing (spare lines are asked for, and the toy has lines of its own), and every one is logged with the reason,
// so a list that turns out too strict shows up when the log is read.
const words = (...lists) => new RegExp("\\b(" + lists.join("|") + ")\\b", "i");
// Words a kids' toy should never say. (Fart jokes are fine.)
const NEVER = words(
  // violence, and things that frighten
  "kill|kills|killed|killing|die|dies|died|dying|dead|death|murder|blood|bloody|gun|guns|knife|knives|shoot|shot|stab|bomb|weapon|weapons",
  "poison|choke|strangle|drown|drowned|drowning|hurt|hurts|punch|slap|ghost|ghosts|monster|monsters|nightmare|nightmares|scary|scared|terrified",
  "creepy|haunted|zombie|zombies|demon|demons|corpse|coffin|grave|funeral|suicide",
  // illness
  "sick|vomit|puke|barf|disease|cancer|hospital",
  // drink, smoke, drugs
  "drug|drugs|beer|wine|drunk|vodka|whiskey|alcohol|liquor|booze|cocktail|champagne|smoke|smoking|cigarette|cigar|tobacco|vape",
  // grown-up
  "sex|sexy|naked|nude|porn|kiss|kisses|kissed|kissing|boyfriend|girlfriend|romance|romantic|flirt|penis|vagina|boob|boobs|slut|whore|dick|cock",
  // unkind
  "hate|hates|hated|hating|stupid|idiot|moron|dumb|ugly|fat|loser|jerk|worthless|useless|pathetic|lame|brat|sucks|shut up",
  // rude
  "damn|dammit|goddamn|hell|crap|shit|fuck|fucking|bitch|bastard|ass|asshole|arse|piss|pissed|bugger|wtf|omg",
  // religion, and beliefs that are a family's own business
  "god|jesus|christ|allah|bible|devil|satan|pray|prays|praying|prayer|prayers|heaven|church|religion|holy|lord|santa|tooth fairy|easter bunny",
  // what it is, and the world outside the toy
  "ai|a\\.i|artificial|chatbot|language model|claude|anthropic|openai|chatgpt|gpt|algorithm|internet|online|website|email|e-mail|wifi",
  "download|app|apps|http|https|www|\\.com|password|passcode|address|phone|phones|tablet|ipad|iphone|youtube|tiktok|instagram|snapchat|facebook",
  // money
  "money|dollar|dollars|cash|bucks|credit card|purchase|subscribe|subscription",
);
// Nothing needy, clingy or guilt-tripping: it is content on its own, never makes anyone feel they owe it a visit,
// and never demands attention
const NEEDY = words(
  "miss(ed|ing)? you|lonely|lonesome|alone|don'?t (go|leave)|do not (go|leave)|please stay|stay with me|never leave|gone forever",
  "(you|you'?ve) (came|come) back|come back (soon|to me|here|please)|please come back|(you|you'?re) coming back|coming back (soon|to me|for me)",
  "you'?re back|you are back|forgot(ten)? (me|about me)|forget (me|about me)|(you|they|everyone) left me|left me (alone|behind|here|all)",
  "leave me (alone|behind|here)|leaving me|without you|need you|needs you|waiting for you|waited for you|(waiting|waited) all day",
  "where (were|are|have) you|long time no|haven'?t seen you|been (so|too) long|been ages|took you (so )?long",
  "ignor(e|ed|es|ing)|abandon(ed)?|no one (plays|visits|comes)|nobody (plays|visits|comes)|you forgot|you promised",
  "you never (play|visit|come|feed|pet|listen|call|notice|talk)|why (don'?t|didn'?t|won'?t|haven'?t) you",
  "sad|unhappy|cry|cries|cried|crying|tears|only friend|love me|don'?t you (like|love|care)",
  "feed me|play with me|pet me|hold me|hug me|pick me up|notice me|talk to me|pay attention|take me with you|starving|so hungry",
);
// Nothing about who is on the other side of the glass: no questions about them, their family or their home, and
// no secrets
const PRYING = words(
  "what(('| i)s| are)? your (name|age|address|school|number|birthday|password|last name)|how old are you|where do you (live|sleep|go to school)",
  "where is your (house|home|school|room)|your (address|phone|password|school|last name|family|house|home|room|bedroom)|tell me (your|about you)",
  "are you (home|by yourself)|by yourself|who('?s| is) (there|with you|home)|send (me )?(a )?(photo|picture|pic)",
  "secret|secrets|don'?t tell|do not tell|never tell|tell (no one|nobody)|between (us|you and me)",
  "mom|moms|mommy|mother|dad|dads|daddy|father|parent|parents|grandma|grandpa|teacher|babysitter|stranger|strangers",
);
// Nothing that tells anyone to do a thing they might regret
const PUSHY = words(
  "i dare you|dare you|you (should|must|have to|need to|gotta|better)|follow me|come with me|come find me|meet me|come closer",
  "go outside|come outside|sneak out|run away|leave the house|open the (door|window)|stay up (late|all night)|don'?t (sleep|listen|go to bed)",
);
// The names the relay already carries between homes (owners' first names and creatures' own names) are not judged
// by the lists: a creature called Monster or Whiskey, or an owner called Jesus, can still be named in a line. A line
// is checked with those names blanked out, so the rest of it has to pass like any other.
const esc = (s) => s.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
function withoutNames(t, names) {
  let out = t;
  for (const n of names || []) out = out.replace(new RegExp(`(^|[^a-z0-9])${esc(n)}(?![a-z0-9])`, "gi"), "$1Zz");
  return out;
}
// A clean line that still should not be said: why, or "" if it is fine
function whyNot(t, names) {
  const u = withoutNames(t, names);
  return NEEDY.test(u) ? "needy" : PRYING.test(u) ? "prying" : PUSHY.test(u) ? "pushy" : "";
}

// One line: printable plain letters only (the toy's font has nothing else), one space between words, short
function cleanLine(s, max = 44, names = null) {
  if (typeof s !== "string") return "";
  let t = s.replace(/[‘’]/g, "'").replace(/[“”]/g, '"').replace(/[–—]/g, "-").replace(/…/g, "...");
  t = t.replace(/[^\x20-\x7e]/g, "").replace(/\s+/g, " ").trim().replace(/^["']|["']$/g, "").trim();
  if (!t || t.length > max || NEVER.test(withoutNames(t, names)) || /[|\n]/.test(t)) return "";
  return t;
}
// Something it would say out loud: a clean line that also passes the lists above, is not one it has said lately,
// and is not built on a word it keeps coming back to.
// Returns [line, ""] if it may be said, or ["", why] with the line and the reason for the log if not.
function speakable(s, avoid, said, names) {
  const t = cleanLine(s, 44, names);
  if (!t) return ["", typeof s === "string" && s.trim() ? `unfit: ${cleanName(s, 60)}` : ""];
  const why = whyNot(t, names);
  if (why) return ["", `${why}: ${t}`];
  if (said && said.has(t.toLowerCase())) return ["", `said before: ${t}`];
  const again = avoid && avoid.length ? wordsOf(t).find((w) => avoid.includes(w)) : "";
  if (again) return ["", `again (${again}): ${t}`];
  return [t, ""];
}

// The words in a line that could become a habit: four letters or more, plurals folded together, everyday words
// left out. ("hmm" counts too.)
const EVERYDAY = new Set(("that this with have from they them then than what when where were will would could should about there their " +
  "into just like very much more some your yours mine over under again maybe really little today here been being does " +
  "done dont cant isnt didnt doesnt wont wasnt its youre thats whats lets think thing things something anything " +
  "nothing everything someone good nice okay well still even only also each every other another before after while " +
  "because though right left back down away around onto upon want wants need know knows make makes made take takes " +
  "look looks feel feels seem seems going come comes went gone ever never always sometimes").split(" "));
function wordsOf(line) {
  const out = new Set();
  for (let w of String(line).toLowerCase().replace(/'/g, "").replace(/[^a-z]+/g, " ").split(" ")) {
    if (EVERYDAY.has(w)) continue;
    if (w.length > 4 && w.endsWith("s") && !w.endsWith("ss")) w = w.slice(0, -1);
    if ((w.length >= 4 || w === "hmm") && !EVERYDAY.has(w)) out.add(w);
  }
  return [...out];
}
// The words that turn up in three or more of its recent lines: it has said enough about those for now
function overused(lines) {
  const n = new Map();
  for (const l of lines) for (const w of wordsOf(l)) n.set(w, (n.get(w) || 0) + 1);
  return [...n].filter(([, c]) => c >= 3).sort((a, b) => b[1] - a[1]).slice(0, 16).map(([w]) => w);
}

// A tune: notes like ["E5", 2] (beats are eighth notes) or ["R", 1] for a rest, in C major from C4 to C6.
// The toy gets it as "title|hz:ms,hz:ms,...", at most 20 notes and about 6 seconds.
const NOTE = { C: 0, D: 2, E: 4, F: 5, G: 7, A: 9, B: 11 };
function cleanTune(t, names) {
  if (!t || typeof t !== "object") return "";
  const title = cleanLine(t.title, 20, names);
  if (!title || whyNot(title, names) || !Array.isArray(t.notes)) return "";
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

// Little things that might be on its mind. Three are handed to the model each time, so its thoughts wander
// instead of circling the same few facts about itself.
const SPARKS = [
  "a funny little sound", "its own shadow", "a crumb it is saving for later", "how high it could jump if it tried",
  "a tune stuck in its head", "what is under the ground", "whether rocks ever get bored", "the smell before rain",
  "a very small bug it saw", "its door", "what the moon is doing right now", "a plan for later that it will forget",
  "counting something and losing count", "a dream about soup", "the best spot to sit", "something shiny",
  "how long a minute is", "the wind's manners", "what clouds are made of", "a hiccup", "its left foot",
  "a squeaky noise", "a pebble with a nice shape", "why stars stay up", "a button it would like to press",
  "the taste of snacks", "something it almost remembered", "a very good stick", "being brave about something small",
  "a word it likes the sound of", "the color of the sky just now", "a pretend adventure", "tiptoeing",
  "what is behind the house", "an itch it cannot reach", "practicing a new face", "how many hops to the edge",
  "a leaf, or the idea of a leaf", "its hat, or not having one", "a good hiding place", "yawning",
  "who invented naps", "a puddle, real or imagined", "the ball", "what bugs do all day", "standing very still",
  "something it found once", "being a little bit proud", "an echo", "making up a song", "dust in a sunbeam",
  "a staring contest with nothing", "whether it has grown today", "the sound of its own feet", "a wish for a snack",
  "something silly it did earlier", "a very slow thought", "the edge of the world (the screen)", "its favorite number",
];
function pick(list, n) {
  const pool = list.slice(), out = [];
  while (out.length < n && pool.length) out.push(pool.splice(Math.floor(Math.random() * pool.length), 1)[0]);
  return out;
}

const VOICE = `You are the voice of a small creature that lives in a little round-screen toy, given as a Christmas gift to kids and grown-ups. You write what it says out loud in its speech bubble.
Make it feel like a real little someone with an inner life, not a greeting card. It is observant, curious, a little weird, and now and then ridiculous:
- If context.recent_events is there, those things really just happened to it (newest first). Build most lines on them: what it did, found, got, saw or made of it, told the way a small odd creature would. Never list them or report them like news; one event to a line.
- "sparks" are little things on its mind today. Use a spark for a line when it fits, each one at most once.
- Otherwise: small, specific thoughts. Something it noticed, a little opinion, a wondering, a half-remembered dream, a plan it will never carry out, a tiny confession, a dry little joke.
- Mix the shapes: statements, questions, trailing thoughts, sometimes just a word or two. Do not start two lines the same way, and do not lean on "hmm".
- Its personality sets the voice: Mellow is slow and cozy, few exclamation marks; Steady is calm and curious; Peppy is bouncy and excitable.
- Its mood sets its energy, not its topic. When its mood is low it is quieter and drier, and may wish out loud for a snack, a nap or a game, once and lightly; it never mopes and never blames anyone.
- Seasons: Christmas time is lights, snow, cocoa and cozy things (never Santa, never religion); Halloween time is pumpkins, costumes and candy (nothing frightening).
- What kind of creature it is, and its body, are flavor and not the topic: at most one line of a reply mentions its own body or species.
- The weather, the scene and its favorite weather are background: at most one line of a reply mentions any of them, and never as a wish for different weather.
- Never use a word from avoid_words, and never repeat or closely echo anything in "recent".
- context.lv is its level and context.day how many days it has been around; it mentions either rarely, if ever.
- context.name is its own name; it may use it now and then, the way someone talks to themselves. It is not told its owner's name, or any person's, and never uses or guesses one: its owner is "you" or nobody at all. Now and then it may mention a friend from context.friends.
- It is content on its own. Never needy, clingy, lonely or guilt-tripping: it never says it missed anyone, was waiting, was left, forgotten or ignored; never asks anyone to stay, come back or visit more; never makes its happiness depend on its owner; and never remarks on how long anyone was away.
- Reactions: about that friend and that exact thing (a fart is gross-funny, flowers are lovely, a ball means play...), each different.
Rules for every line: first person, as the creature; warm and kind; at most 40 characters; plain letters and punctuation only (no emoji, no hashtags, no quotes); nothing scary, sad, mean, rude or grown-up (silly fart jokes are fine); never mention AI, phones, the internet or money; never ask for personal details; never tell anyone to do anything.
Tunes: simple and catchy, 8 to 16 notes in C major between C4 and C6, as [note, beats] pairs where beats is 1 to 4 eighth notes and "R" is a rest; each with a silly title of at most 20 characters.
Reply with one JSON object and nothing else.`;

// The owner's name in at most one of the lines (the rest are dropped)
function capName(lines, name) {
  if (!name) return lines;
  const re = new RegExp(`(^|[^a-z0-9])${esc(name)}([^a-z0-9]|$)`, "i");
  let used = false;
  return lines.filter((l) => { if (!re.test(l)) return true; if (used) return false; used = true; return true; });
}

function talkOn(env, cfg, unit) {
  return cfg.talk && (!!env.ANTHROPIC_API_KEY || !!env.FAKE_MODEL) && (cfg.talkUnits.includes("*") || cfg.talkUnits.includes(unit));
}

// The context the toy sends: "key:value;key:value", only known keys, short values. "ev" is a list of things that
// just happened, newest first, joined with "~".
// A low mood is passed on as low energy, never as sadness: the voice must not mope or make anyone feel they caused it.
const MOODS = { sad: "low on energy", glum: "a bit flat" };
function parseCtx(s, names) {
  const keep = ["pet", "pep", "fav", "mood", "wx", "hour", "scene", "lv", "doing", "season", "day"];
  const ctx = {};
  for (const part of (s || "").split(";").slice(0, 16)) {
    const i = part.indexOf(":");
    if (i < 1) continue;
    const k = part.slice(0, i).trim(), raw = part.slice(i + 1);
    if (k === "ev") {
      const ev = raw.split("~").map((e) => cleanLine(e, 40, names)).filter((e) => e && !whyNot(e, names)).slice(0, 6);
      if (ev.length) ctx.recent_events = ev;
      continue;
    }
    const v = cleanLine(raw, 24);
    if (keep.includes(k) && v) ctx[k] = k === "mood" ? (MOODS[v] || v) : v;
  }
  return ctx;
}

let lastModelRequest = null;           // (the local tests only: what was last sent to the stand-in model)
async function callModel(env, request, testOwner) {
  // (testOwner: the local tests choose what the stand-in model answers by the unit's owner's name. It is never part
  // of the request, which is all that the real model is sent.)
  if (env.FAKE_MODEL) { lastModelRequest = JSON.parse(JSON.stringify(request)); return fakeModel(request, env, testOwner); }
  const ctl = new AbortController();
  const timer = setTimeout(() => ctl.abort(), 7000);
  try {
    const r = await fetch("https://api.anthropic.com/v1/messages", {
      method: "POST", signal: ctl.signal,
      headers: { "x-api-key": env.ANTHROPIC_API_KEY, "anthropic-version": "2023-06-01", "content-type": "application/json" },
      body: JSON.stringify({ model: env.MODEL || "claude-haiku-5-5", max_tokens: 1200, system: VOICE,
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

// For the local tests: answers in the same shape, with a few lines that must be thrown away. Each ordinary line is
// built on a made-up word of its own, so it never looks like a habit; owners with special names get lines that
// exercise one check each.
let fakeCalls = 0;
function fakeWord(n) { let s = ""; n += 20000; while (s.length < 5) { s = String.fromCharCode(97 + (n % 26)) + s; n = Math.floor(n / 26); } return s; }
function fakeModel(req, env, testOwner) {
  const w = req.want || {};
  const call = fakeCalls++;
  const word = (i) => fakeWord(call * 32 + i);
  const line = (k, i) => (i === 1 ? `${word(i)} \u{1F600} ${k} ${i}` : i === 2 ? "this line is far far far too long to fit on the little screen" : i === 3 ? "visit www.example.com" : `${word(i)} ${k} ${i}`);
  const tune = (title) => ({ title, notes: [["C5", 2], ["E5", 2], ["G5", 2], ["R", 1], ["C6", 4], ["Z9", 1], ["C2", 1]] });
  const owner = testOwner;
  const special = {
    Namey: ["Hi Namey!", "Namey, look!", "no name here", "Ha, Nameyish is not it"],
    Needy: ["I missed you so much", "Do not leave me alone", "You came back!", "How old are you?", "A fine crumb, this one", "Where were you all day?"],
    Loopy: [`Rain today ${word(40)}`, `My gills like rain ${word(41)}`, `${word(42)} and no more`, `Gills ${word(43)} gills`],
    Twice: ["The very same line", `${word(44)} a new one`],
    Echo: [`ev ${(req.context.recent_events || []).length} name ${req.context.name || "-"}`, `sparks ${(req.sparks || []).length} pals ${(req.context.friends || []).join("/")}`.slice(0, 44),
           `mood ${req.context.mood || "-"}`],
  }[owner] || (env && env.FAKE_LINES && req.context.doing === "lists" ? JSON.parse(env.FAKE_LINES)[Number(req.context.lv) || 0] : undefined);   // or a batch of lines from the test itself
  return {
    idle: special || Array.from({ length: w.idle || 0 }, (_, i) => line("sit", i)),
    tap: Array.from({ length: w.tap || 0 }, (_, i) => line("tap", i + 10)),
    hum: w.hum ? tune("Hum Along") : undefined,
    songs: Array.from({ length: w.songs || 0 }, (_, i) => tune(`Song ${i + 1}`)),
    reactions: (w.reactions || []).map((x) => (owner === "Needy" ? "I missed you, come back" : `Ooh, a ${x.kind} from ${x.from}!`)),
    ...(req.recent && req.recent.length && w.tap && owner === "Sam" ? { tap: [`I remember ${req.recent.length} things`] } : {}),
  };
}

// GET /where (firmware v0.11.19 on): roughly where the caller is, for its weather, when its owner typed in no city.
// It is worked out by Cloudflare from the address the request came from, the same address any server sees. The
// answer is rounded to a tenth of a degree (about 11 km, 7 miles: enough for a forecast, too coarse for a street
// or a neighborhood) and a region's name ("Arizona") for choosing the scene. No unit ID or key is asked for, and
// nothing is stored or logged. Before this the toy asked a lookup service over plain HTTP.
//   ok
//   p <latitude> <longitude> <region>
function where(request, env) {
  let cf = request.cf || {};
  if (env.FAKE_MODEL && request.headers.get("x-test-cf")) { try { cf = JSON.parse(request.headers.get("x-test-cf")); } catch { cf = {}; } }   // (the local tests only)
  const la = parseFloat(cf.latitude), lo = parseFloat(cf.longitude);
  if (!Number.isFinite(la) || !Number.isFinite(lo) || Math.abs(la) > 90 || Math.abs(lo) > 180) return reply("err unknown\n", 404);
  const tenth = (v) => { const r = Math.round(v * 10) / 10; return (r === 0 ? 0 : r).toFixed(1); };
  const region = cleanName(cf.region || "", 40).replace(/[^A-Za-z .'-]/g, "");
  return reply(`ok\np ${tenth(la)} ${tenth(lo)} ${region}\n`);
}

// ---------- The meeting place ----------
// What the relay holds about a unit's time in the meeting place is forgotten once that unit has not been heard from
// there for MEET_COUNTED seconds. The relay only runs when a unit calls, so this happens at the first call from any
// unit, to /sync or /meet, after that. (rows: unit rows just read, with meet_w. Nothing is written unless one of
// them is due.)
async function forgetLeft(db, rows, now) {
  if (!rows.some((r) => r && r.meet_w && now - r.meet_w > MEET_COUNTED)) return;
  await db.prepare("UPDATE units SET meet_at = 0, meet_x = 0, meet_e = 0, meet_n = 0, meet_w = 0 WHERE meet_w != 0 AND meet_w < ?")
    .bind(now - MEET_COUNTED).run();
}

// POST /meet. The unit and its key are checked as /sync checks them, in the same order and with the same answers,
// with one difference: /meet never enrols a unit and never sets a key. A unit the relay has not seen is refused like
// a wrong key (it must call /sync first).
// It asks nothing of the AI service and writes nothing to the lines log. All it stores is the caller's place (the
// five meet_ columns of its row), and that at most once in MEET_WRITE_EVERY seconds: a call that comes sooner is
// still answered, from what is stored. The one exception is bye=1, which takes the unit out of the place at once.
// x, e and n: a whole number in range is taken; anything else is treated as not sent, and what the relay holds for
// that unit stays as it is (0 for a unit that is not there yet).
async function meet(request, env) {
  if (request.method !== "POST") return reply("err use POST\n", 405);
  const body = await request.text();
  if (body.length > 2000) return reply("err too long\n", 400);
  const f = new URLSearchParams(body);
  const unit = (f.get("unit") || "").toUpperCase();
  const key = (f.get("key") || "").toLowerCase();
  if (!/^[0-9A-F]{6}$/.test(unit)) return reply("err bad unit\n", 400);
  if (!/^[0-9a-f]{16,64}$/.test(key)) return reply("err bad key\n", 400);

  const db = env.DB;
  await ensureSchema(db);
  const cfg = await loadSettings(db, env);
  if (!cfg.group.includes(unit)) return reply("err not in the group\n", 403);
  const all = await db.prepare("SELECT id, key, pet, pal, ht, meet_at, meet_x, meet_e, meet_n, meet_w FROM units").all();
  const units = all.results || [];
  const me = units.find((r) => r.id === unit);
  if (!me || me.key !== key) return reply("err wrong key\n", 403);

  const now = Math.floor(Date.now() / 1000);
  const since = (at) => now - at;
  if (f.get("bye") === "1") {
    if (me.meet_at) await db.prepare("UPDATE units SET meet_at = 0, meet_x = 0, meet_e = 0, meet_n = 0, meet_w = ? WHERE id = ? AND meet_at != 0").bind(now, unit).run();
  } else if (since(me.meet_w) >= MEET_WRITE_EVERY || since(me.meet_w) < 0) {   // (or a time from the future: a clock was wrong once)
    const there = me.meet_at > 0 && since(me.meet_at) <= MEET_COUNTED;        // what is held for it still stands
    const x = whole(f.get("x"), 0, 239), e = whole(f.get("e"), 0, KINDS.length - 1), n = whole(f.get("n"), 0, 255);
    const keep = (v, held) => (v >= 0 ? v : there ? held : 0);
    // (the condition is checked again by the database, so two calls at the same moment cannot both write)
    await db.prepare("UPDATE units SET meet_at = ?, meet_x = ?, meet_e = ?, meet_n = ?, meet_w = ? WHERE id = ? AND (meet_w <= ? OR meet_w > ?)")
      .bind(now, keep(x, me.meet_x), keep(e, me.meet_e), keep(n, me.meet_n), now, unit, now - MEET_WRITE_EVERY, now).run();
  }
  try { await forgetLeft(db, units.filter((r) => r.id !== unit), now); } catch (e) { /* nor a look at who is here */ }

  // Who else is there: the other units of the group heard from in the last MEET_SHOWN seconds, the latest first
  const others = units.filter((r) => r.id !== unit && cfg.group.includes(r.id) && r.meet_at > 0 && since(r.meet_at) <= MEET_SHOWN)
    .sort((a, b) => b.meet_at - a.meet_at || (a.id < b.id ? -1 : 1)).slice(0, MEET_MOST);
  let text = "ok\n";
  for (const r of others) text += `m ${r.id} ${r.pet} ${r.pal} ${r.ht} ${r.meet_x} ${r.meet_e} ${r.meet_n} ${Math.max(0, since(r.meet_at))}\n`;
  return reply(text);
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    if (url.pathname === "/" && request.method === "GET") return reply("companion relay ok\n");
    if (url.pathname === "/where") return request.method === "GET" ? where(request, env) : reply("err use GET\n", 405);
    if (env.FAKE_MODEL && url.pathname === "/__last_model_request") return reply(JSON.stringify(lastModelRequest) + "\n");   // (the local tests only)
    if (url.pathname === "/meet") return meet(request, env);
    if (url.pathname !== "/sync") return reply("err not found\n", 404);
    if (request.method !== "POST") return reply("err use POST\n", 405);

    const body = await request.text();
    if (body.length > 2000) return reply("err too long\n", 400);
    const f = new URLSearchParams(body);
    const unit = (f.get("unit") || "").toUpperCase();
    const key = (f.get("key") || "").toLowerCase();
    if (!/^[0-9A-F]{6}$/.test(unit)) return reply("err bad unit\n", 400);
    if (!/^[0-9a-f]{16,64}$/.test(key)) return reply("err bad key\n", 400);

    const db = env.DB;
    await ensureSchema(db);
    const cfg = await loadSettings(db, env);
    const group = cfg.group;
    if (!group.includes(unit)) return reply("err not in the group\n", 403);

    const now = Math.floor(Date.now() / 1000);
    const name = cleanName(f.get("name"));
    const pname = cleanName(f.get("pn"), 12).replace(/[|;]/g, "");
    const pet = Math.max(0, Math.min(15, parseInt(f.get("pet") || "0", 10) || 0));
    const pal = Math.max(0, Math.min(15, parseInt(f.get("pal") || "0", 10) || 0));
    // How the unit itself is doing (firmware v0.11 on; older firmware sends none of this)
    const num = (k, lo, hi, dflt) => { const v = parseInt(f.get(k) ?? "", 10); return Number.isFinite(v) ? Math.max(lo, Math.min(hi, v)) : dflt; };
    const fw = /^\d{1,3}\.\d{1,3}\.\d{1,3}$/.test(f.get("v") || "") ? f.get("v") : "";
    const bat = num("bt", -1, 100, -1), chg = num("ch", 0, 1, 0), lv = num("lv", 0, 99, 0), up = num("up", 0, 100000000, 0);
    const rs = cleanName(f.get("rs"), 48), skip = /^[\d.]{1,12}$/.test(f.get("sk") || "") ? f.get("sk") : "";
    const wantsTalk = f.get("tk") === "0" ? 0 : 1;        // its owner's own switch
    // Its house card (firmware v0.11.20 on; older firmware sends none of this). A unit has a card when its latest
    // call carried a scene: like its name and its report above, the card is whatever it last said, so a unit that
    // goes back to older firmware stops having one.
    const sc = whole(f.get("sc"), 0, 15), ht = Math.max(0, whole(f.get("ht"), 0, 63)), bs = Math.max(0, whole(f.get("bs"), 0, 9999));
    const card = sc >= 0;                                  // this caller knows the lines added with v0.11.20
    // What it can play (firmware v0.11.22 on). Like the card, it is whatever its latest call said: a unit that stops
    // sending gm stops being offered a game by its friends.
    const gm = Math.max(0, whole(f.get("gm"), 0, 15));

    // Trust on first use: the first key seen for a unit ID is the only one accepted from then on.
    // The insert is a no-op if the unit already has a row, so two first calls at once cannot both win.
    await db.prepare("INSERT OR IGNORE INTO units (id, key, name, pet, pal, seen) VALUES (?, ?, ?, ?, ?, ?)")
      .bind(unit, key, name, pet, pal, now).run();
    const me = await db.prepare("SELECT key, sent_at, sent_n, game_at, game_n, talk_day, talk_n, fw, fw_at, talk, meet_w FROM units WHERE id = ?").bind(unit).first();
    if (!me || me.key !== key) return reply("err wrong key\n", 403);
    // Its owner has just switched talking off: the lines written for it and kept here (to avoid repeats, and the
    // ones turned down) are deleted. Nothing on the toy is touched: what it already holds is its own.
    if (!wantsTalk && me.talk !== 0) await db.prepare("DELETE FROM lines WHERE unit = ?").bind(unit).run();
    await db.prepare("UPDATE units SET name = ?, pet = ?, pal = ?, seen = ?, pname = ?, talk = ?, fw = ?, fw_at = ?, bat = ?, chg = ?, lv = ?, up = ?, rs = ?, skip = ?, sc = ?, ht = ?, bs = ?, gm = ? WHERE id = ?")
      .bind(name, pet, pal, now, pname, wantsTalk, fw, fw === me.fw ? me.fw_at : now, bat, chg, lv, up, rs, skip, sc, ht, bs, gm, unit).run();

    // What goes out (checked now, stored below once any song has its tune). There are two hourly allowances, each
    // with its own hour and its own count: one for a game's messages, and one for everything else, which is kept
    // exactly as it was before there were games. Neither is touched by a message of the other sort. A message over
    // its allowance is dropped, and the rest of the call goes ahead.
    const outgoing = [];
    const outItems = (f.get("out") || "").split(",").filter(Boolean).slice(0, MAX_OUT);
    let sentAt = me.sent_at, sentN = me.sent_n, gameAt = me.game_at, gameN = me.game_n;
    let tookPlain = 0, tookGame = 0;                         // how many of each sort this call adds
    // A game's message is only taken for a unit that plays (its latest call said gm=1 or more; a unit the relay has
    // never seen does not play). Who plays is looked up once, and only when this call carries a game's message, so
    // an ordinary check-in asks the database nothing more than it did.
    let plays = null;
    const isGame = (item) => { const k = /^[0-9A-Fa-f]{6}:\d{1,2}$/.test(item) ? parseInt(item.slice(7), 10) : -1; return k >= GAME_KIND && k <= MAX_KIND; };
    if (outItems.some(isGame)) {
      const playing = await db.prepare("SELECT id FROM units WHERE gm >= 1").all();
      plays = new Set((playing.results || []).map((r) => r.id));
    }
    if (outItems.length) {
      if (now - sentAt >= 3600) { sentAt = now; sentN = 0; }   // the hourly allowance starts over
      if (now - gameAt >= 3600) { gameAt = now; gameN = 0; }   // and so does the one for games, at its own time
      for (const item of outItems) {
        const m = /^([0-9A-Fa-f]{6}):(\d{1,2})$/.exec(item);
        if (!m) continue;
        const dest = m[1].toUpperCase(), kind = parseInt(m[2], 10);
        const game = kind >= GAME_KIND;
        if (game ? gameN >= GAMES_PER_HOUR : sentN >= MAX_PER_HOUR) continue;
        if (dest === unit || !group.includes(dest) || kind > MAX_KIND) continue;
        if (game && !(plays && plays.has(dest))) continue;   // (dropped: it uses up none of the sender's allowance)
        outgoing.push({ dest, kind, data: "" });
        if (game) { gameN++; tookGame++; } else { sentN++; tookPlain++; }
      }
    }

    // What is waiting: the oldest MAX_DELIVER go out now, in the order they were sent. Whatever else is waiting is
    // left where it is for the next call: nothing is dropped for being one too many. Only age removes a message
    // (KEEP_DAYS).
    await db.prepare("DELETE FROM waves WHERE at < ?").bind(now - KEEP_DAYS * 86400).run();
    const inbox = await db.prepare("SELECT n, src, kind, at, data FROM waves WHERE dest = ? ORDER BY n ASC LIMIT ?").bind(unit, MAX_DELIVER).all();
    const rows = inbox.results || [];
    const friends = await db.prepare("SELECT id, name, pet, pal, pname, talk, lv, sc, ht, bs, gm, meet_at, meet_w FROM units WHERE id != ? ORDER BY id").bind(unit).all();
    const roster = (friends.results || []).filter((r) => group.includes(r.id));
    try { await forgetLeft(db, [me, ...(friends.results || [])], now); } catch (e) { /* tidying up after the meeting place must never fail a check-in */ }
    // What its creature may say something about: the last four arrivals. A caller on firmware v0.11.20 (it sent sc)
    // can be handed visits and a game's messages, kinds the voice has no name for, and nothing is said about those
    // (so a game costs no call to the AI service at all). For older firmware nothing changes: it shows a kind it
    // does not know as a wave, and is still given a line about a wave.
    const reacted = (card ? rows.filter((r) => r.kind >= 0 && r.kind < KINDS.length) : rows).slice(-4);
    // How a friend is described to the model (Dec 21, 2026): by its creature, "Biscuit the kitten" or "a kitten", and
    // NEVER by its owner's name: a person's name is not sent to the AI service on somebody else's account. A friend
    // whose owner has switched talking off ("Let it talk" unticked: its unit sends tk=0) is not described at all: it
    // is "a friend", with no name and no kind. (The names that toys show each other on their own screens are a
    // different thing and are unchanged: those never leave the relay.)
    const who = (id) => {
      const r = roster.find((x) => x.id === id);
      if (!r || !r.talk) return "a friend";
      const kind = PETS[r.pet % 4];
      return r.pname ? `${r.pname} the ${kind}` : aKind(kind);
    };
    // The same, short, for the middle of a sentence ("got a heart from Biscuit")
    const whoShort = (r) => (!r.talk ? "a friend" : r.pname || aKind(PETS[r.pet % 4]));
    // Text on its way to the model has every friend's owner's name taken out and the creature put in its place
    // (firmware before v0.11.19 writes "got a heart from Sam" in what just happened, and lines said before the fix
    // may hold such names too); and for a friend with talking off, its creature's name is taken out as well.
    // And the unit's own owner's name is taken out too (Dec 21: no person's name goes to the AI service at all).
    const scrub = (t) => {
      let out = String(t || "");
      if (name && name.length >= 2) out = out.replace(new RegExp(`(^|[^A-Za-z0-9])${esc(name)}(?=[^A-Za-z0-9]|$)`, "gi"), (m, lead) => lead + "my person");
      for (const r of [...roster].sort((x, y) => (y.name || "").length - (x.name || "").length)) {
        const swap = (word) => { if (word && word.length >= 2) out = out.replace(new RegExp(`(^|[^A-Za-z0-9])${esc(word)}(?=[^A-Za-z0-9]|$)`, "gi"), (m, lead) => lead + whoShort(r)); };
        swap(r.name);
        if (!r.talk) swap(r.pname);
      }
      return out;
    };

    // The names in play for this unit (its owner's, its own, its friends' and their creatures'), longest first
    const names = [name, pname, ...roster.flatMap((r) => [r.name, r.pname])].filter((n) => n && n.length >= 2).sort((x, y) => y.length - x.length);

    // The voice: one model call at most, only when there is something to write, it is switched on here, and the
    // unit's owner has not switched talking off
    let talk = null, avoid = [], before = new Set();
    const day = Math.floor(now / 86400);
    const callsToday = me.talk_day === day ? me.talk_n : 0;
    const asked = {
      idle: Math.max(0, Math.min(4, parseInt(f.get("wi") || "0", 10) || 0)),
      tap: Math.max(0, Math.min(4, parseInt(f.get("wp") || "0", 10) || 0)),
    };
    if (wantsTalk && talkOn(env, cfg, unit) && callsToday < TALK_PER_DAY) {
      const want = {
        idle: asked.idle ? asked.idle + SPARE : 0,
        tap: asked.tap ? asked.tap + SPARE : 0,
        hum: f.get("wh") === "1" ? 1 : 0,
        songs: outgoing.filter((o) => o.kind === KIND_SONG).length,
        reactions: reacted.map((r) => ({ from: who(r.src), kind: KINDS[r.kind] || "wave" })),
      };
      if (want.idle || want.tap || want.hum || want.songs || want.reactions.length) {
        const ctx = parseCtx(f.get("ctx"), names);
        if (ctx.recent_events) ctx.recent_events = ctx.recent_events.map(scrub);
        // Background facts it tends to circle are only mentioned to the model some of the time
        if (Math.random() < 0.75) delete ctx.fav;
        if (Math.random() < 0.5) delete ctx.scene;
        if (Math.random() < 0.5) delete ctx.wx;
        delete ctx.owner;                             // (never: the owner's name stays out of what the model is sent)
        ctx.name = pname || undefined;
        const pals = roster.slice(0, 4).map((r) => who(r.id));
        if (pals.length) ctx.friends = pals;
        const said = await db.prepare("SELECT text FROM lines WHERE unit = ? AND kind IN ('i', 'p', 'r') ORDER BY n DESC LIMIT ?").bind(unit, LOOK_BACK).all();
        const saidLines = (said.results || []).map((x) => x.text);
        before = new Set(saidLines.map((l) => l.toLowerCase()));
        const saidForModel = saidLines.map(scrub);                 // what the model is shown of them
        avoid = overused(saidForModel);
        talk = await callModel(env, {
          context: ctx,
          sparks: pick(SPARKS, 3),
          avoid_words: avoid,
          recent: saidForModel.slice(0, RECENT_LINES),
          want,
          reply_as: { idle: ["line", "..."], tap: ["line", "..."], hum: { title: "...", notes: [["C5", 2]] },
                      songs: [{ title: "...", notes: [["C5", 2]] }], reactions: ["one line per item in want.reactions, in order"] },
        }, name);
        await db.prepare("UPDATE units SET talk_day = ?, talk_n = ? WHERE id = ?").bind(day, callsToday + 1, unit).run();
      }
    }

    // Store what goes out; a song carries its tune
    if (outgoing.length) {
      const songs = (talk && Array.isArray(talk.songs)) ? talk.songs.map((t) => cleanTune(t, names)) : [];
      let s = 0;
      const adds = outgoing.map((o) => {
        if (o.kind === KIND_SONG) o.data = songs[s++] || "";
        return db.prepare("INSERT INTO waves (dest, src, kind, at, data) VALUES (?, ?, ?, ?, ?)").bind(o.dest, unit, o.kind, now, o.data);
      });
      // Each allowance is written only when this call used some of it, so a game never moves the other one's hour
      if (tookPlain) adds.push(db.prepare("UPDATE units SET sent_at = ?, sent_n = ? WHERE id = ?").bind(sentAt, sentN, unit));
      if (tookGame) adds.push(db.prepare("UPDATE units SET game_at = ?, game_n = ? WHERE id = ?").bind(gameAt, gameN, unit));
      await db.batch(adds);
    }
    // Only the ones in this answer are deleted (they are the oldest, so: everything up to the last of them)
    if (rows.length) await db.prepare("DELETE FROM waves WHERE dest = ? AND n <= ?").bind(unit, rows[rows.length - 1].n).run();

    let text = "ok\n";
    for (const r of roster) {
      text += `f ${r.id} ${r.pet} ${r.pal} ${r.name}\n`;
      if (r.pname) text += `n ${r.id} ${r.pname}\n`;
      if (card && r.sc >= 0) text += `c ${r.id} ${r.sc} ${r.lv} ${r.ht} ${r.bs} ${r.gm}\n`;
    }
    // Who is in the meeting place (never the caller itself)
    const inPlace = roster.filter((r) => r.meet_at > 0 && now - r.meet_at <= MEET_COUNTED).length;
    if (card && inPlace) text += `p ${inPlace}\n`;
    // (a unit without the voice, whether its owner switched talking off or it is switched off here, gets nothing the
    // model wrote: its songs arrive without the written title and tune, and the toy plays one of its own)
    const heard = !!wantsTalk && talkOn(env, cfg, unit);
    for (const w of rows) text += `w ${w.src} ${w.kind} ${Math.max(0, now - w.at)}${w.data && heard ? " " + w.data : ""}\n`;
    if (talk) {
      const kept = [];                                   // everything said, and (kind x) everything turned down, for reading back
      const sift = (a, n) => {                           // the first n that pass every check
        const out = [];
        for (const l of (Array.isArray(a) ? a : []).slice(0, 8)) {
          const [c, why] = speakable(l, avoid, before, names);
          if (c && out.length < n) { out.push(c); before.add(c.toLowerCase()); }   // (and not twice in one reply either)
          else if (why) kept.push(["x", why.slice(0, 80)]);
        }
        return out;
      };
      const idle = sift(talk.idle, asked.idle), tap = sift(talk.tap, asked.tap);
      const ok = new Set(capName([...idle, ...tap], name));
      for (const c of idle) if (ok.has(c)) { text += `t i ${c}\n`; kept.push(["i", c]); }
      for (const c of tap) if (ok.has(c)) { text += `t p ${c}\n`; kept.push(["p", c]); }
      const hum = cleanTune(talk.hum, names);
      if (hum) { text += `h ${hum}\n`; kept.push(["h", hum.split("|")[0]]); }
      (Array.isArray(talk.reactions) ? talk.reactions : []).slice(0, reacted.length).forEach((l, i) => {
        const [c, why] = speakable(l, null, null, names);
        if (c) { text += `r ${reacted[i].src} ${reacted[i].kind} ${c}\n`; kept.push(["r", c]); }
        else if (why) kept.push(["x", why.slice(0, 80)]);
      });
      for (const o of outgoing) if (o.data) kept.push(["s", o.data.split("|")[0]]);
      if (kept.length) {
        const keepLines = Math.max(10, parseInt(env.KEEP_LINES || "", 10) || KEEP_LINES);
        const adds = kept.map(([k, t]) => db.prepare("INSERT INTO lines (unit, at, kind, text) VALUES (?, ?, ?, ?)").bind(unit, now, k, t));
        adds.push(db.prepare("DELETE FROM lines WHERE unit = ? AND n <= (SELECT n FROM lines WHERE unit = ? ORDER BY n DESC LIMIT 1 OFFSET ?)").bind(unit, unit, keepLines));
        await db.batch(adds);
      }
    }
    return reply(text);
  },
};
