// Companion: Bluetooth bench sketch.
//
// AN EXPERIMENT, FOR DEVELOPMENT BOARDS ONLY. Never flash this to a unit that is, or will be, a gift.
// It is not the firmware and shares no code with it: no creature, no screen, no updates over the air.
// The screen stays dark. Everything happens over the USB serial monitor (115200).
//
// What it is for: the questions in integration/BLE_PROTOCOL.md section 15 that only a real board and a real
// phone can answer, before any production Bluetooth code is written on either side.
//   - Does the core's own BLE library pair with a six-digit passkey, and refuse a phone that has not? (A1, A2)
//   - Does the board's address change between sessions, and does a paired phone still find it? (A3)
//   - What happens to a link when the board naps the way the firmware naps? (A4)
//   - How much memory does the stack take: idle, linked, and with a WiFi visit and a checked HTTPS request? (A5)
//   - What packet size do real iPhones settle on, and how fast do 4,096 bytes go? (A7)
//   - How much of the settings store does one bond take? (A8)
// bench/README.md has the steps and a sheet to fill in.
//
// bench 3 (Dec 21): it now follows integration/M2_PROFILE.md revision 3, so that it can show whether the owner
// and session gate holds on a real board (question H9 there):
//   - one enrolled owner (the phone that paired with the code while pairing mode was open), checked before every
//     frame sent on TX and before anything written to RX is looked at;
//   - frames, sessions, and a stand-in for hello, status.get and identify; silence and a dropped link for anything
//     else that comes first; one remembered answer per link;
//   - RX takes writes with response only; nothing can be sent on TX around the gate;
//   - three failed pairing attempts close pairing mode for five minutes; after every attempt and disconnect it
//     says whether the owner's bond is still in the stack's store (H5);
//   - advertising by the profile's table, in exact units; the standard Device Information service (H8).
// The stand-in reads compact JSON by looking for pieces of text. It is NOT the production reader.
// bench 2 (Dec 21) added the Gate value and pairing mode.
//
// What it leaves alone: the creature's saved progress and diary (settings namespace "world"), the storage
// area, and the saved WiFi network. In the settings store it keeps one thing of its own, which phone is the owner
// (namespace "blebench"); the Bluetooth stack stores bonds there, and keys o and x delete both again.
//
// Board settings: the same as the firmware (ESP32S3 Dev Module, OPI PSRAM, 16M flash,
// "16M Flash (3MB APP/9.9MB FATFS)", USB CDC On Boot enabled, Hardware CDC), ESP32 core 4.0.0.
// Written against the BLE library that ships with core 4.0.0 (BLE.h, the new interface).

#include <Arduino.h>
#include <BLE.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <nvs.h>
#include <esp_sleep.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_random.h>
#include <esp_bt.h>
#include <esp_rom_sys.h>
#include <host/ble_hs.h>     // (bench 3.4) the stack's own settings: its pairing security level is not offered by the Arduino library
#include <Preferences.h>

#define BENCH_VERSION "bench 3.6"
#define NAP_POLL_MS 250          // the firmware's naps: light sleep, woken by a timer every 250 ms

// The proposed numbers (integration/BLE_PROTOCOL.md section 3). Proposed, not agreed.
static const BLEUUID SVC_UUID("876B0001-2353-428A-87E6-5A76983E7BBB");
static const BLEUUID INFO_UUID("876B0002-2353-428A-87E6-5A76983E7BBB");
static const BLEUUID RX_UUID("876B0003-2353-428A-87E6-5A76983E7BBB");
static const BLEUUID TX_UUID("876B0004-2353-428A-87E6-5A76983E7BBB");
static const BLEUUID GATE_UUID("876B0005-2353-428A-87E6-5A76983E7BBB");   // (bench 2, M2 profile) a small value only a passkey-paired
                                                                          // phone may read: reading it is what asks iOS for the code

// The certificates the core carries, used exactly as the firmware uses them
extern const uint8_t rootca_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t rootca_crt_bundle_end[] asm("_binary_x509_crt_bundle_end");

// Choices that take a restart to change. They survive a restart from the keyboard (key R and the keys that
// restart by themselves), not a power cycle: after power-on the defaults below apply.
struct Keep { uint32_t magic; uint8_t privateAddr, txPlain, autoStart, stackPolicy; };
RTC_NOINIT_ATTR static Keep keep;
#define KEEP_MAGIC 0xB1E0BE7DUL             // (changed in bench 3.4: one more choice)

// (bench 3.3) A trail that outlives a restart, so that a test which ends in one can still say how far it got.
// Bench 3.2 restarted in the nap test (test 16) and could not say after which nap. The trail is in memory the chip
// keeps through a restart that is not a power cycle, so nothing is written to flash while napping. One flash note
// says only THAT a test began (written once per test, removed when it ends), in case that memory is not kept.
// An unfinished test stays on record, and is printed at every start and by key i, until the next test begins.
enum : uint8_t { TT_NONE = 0, TT_NAP_OFF, TT_NAP_ORDERLY, TT_NAP_LIVE };
enum : uint8_t { TS_NONE = 0, TS_BEGIN, TS_HINT, TS_DROPPING, TS_STOPPING, TS_STOPPED, TS_NAPPING, TS_WOKE, TS_STARTING, TS_DONE };
struct Trail { uint32_t magic; uint16_t run; uint8_t test, stage, radioOn, linked; uint16_t tried, done; int32_t lastErr; uint32_t atMs; uint32_t sum; };
RTC_NOINIT_ATTR static Trail trail;
#define TRAIL_MAGIC 0x7A11B00CUL
static bool keptIntact = false;            // whether that memory came through the restart that began this run
static unsigned long lastStopMs = 0;       // how long the last stop of Bluetooth took
static char lastSummary[200] = "";         // (bench 3.4) the last finished test's result line, for key i: the serial port often misses it after a nap

static BLEServer server;
static BLECharacteristic chInfo, chRx, chTx, chGate;
static volatile uint16_t dropConn = 0xFFFF; static volatile bool dropBond = false; static BTAddress dropAddr;   // work for loop(), asked for by the stack's callbacks
static uint16_t runId = 0;                 // a random label for this start, to match these lines with the phone's log
static bool bleUp = false, advOn = false, advSlow = false, bleEverUp = false;   // (bleEverUp: started at any time in this run)
// ---------- bench 3: the owner and session gate of the M2 profile (revision 3, sections 2, 5 and 6) ----------
// One enrolled owner: the phone that paired with the code while pairing mode was open. Kept in this sketch's own
// settings ("blebench"; never the Companion's "world"), by the identity address the stack resolves for it.
static Preferences benchStore;
static uint8_t ownerAddr[6]; static volatile bool ownerSet = false;   // six bytes, compared as bytes (no text is made of an address on the stack's task); set the moment pairing completes
static volatile bool enrollWanted = false, ownerCheckWanted = false, infoWanted = false;
static uint32_t linkGen = 0;                         // every connection gets the next number: work queued for one is never done for another that reuses its handle
static unsigned long wakeAt = 0;
static bool advAlways = false;                       // key A: advertise even while the owner is linked (for the two-phone test)
static int advMsNow = -1;
// What the bench keeps for each link. A new connection starts with none of it, whatever its handle was used for before.
// ---- PAIRING RULES, part 1 of 2 (types): begin ----
// (bench 3.6) Plain C++: no Arduino, no Bluetooth, no printing, no clock of its own, so that it can be tested
// off the board (bench/rules_test). The functions are part 2, further down.
//
// A pairing ATTEMPT is one link on which the stack either showed a code or reported a pairing failure. It gets
// exactly ONE outcome, whichever comes first, and anything later on the same link changes nothing:
//   enrolled  the code was proved, in the same opening of pairing mode that showed it
//   failed    the stack reported a failure, or the link ended with the code unanswered (a cancelled sheet does
//             that, and bench 3.5 did not count it: test 9)
//   void      pairing mode closed while the code was unanswered (bench 3.5 could then enrol, or call it H9)
//   refused   a pairing completed that this toy does not accept
enum : uint8_t { CH_NONE = 0, CH_OUT, CH_DONE };     // this link's attempt: none yet; a code is shown and unanswered; it has had its outcome
struct Challenge { uint8_t state; uint32_t window; };
struct PairRules { volatile bool open; volatile uint32_t window, openedAt, lockedUntil; volatile uint8_t failed; };   // window: which opening of pairing mode this is
enum : uint16_t { PR_COUNTED = 1, PR_LOCKED = 2, PR_ENROLL = 4, PR_DROP = 8, PR_FORGET = 16, PR_LATE = 32, PR_OWNER = 64, PR_H4 = 128, PR_H9 = 256, PR_NO_CODE = 512 };
#define PR_WINDOW_MS 120000UL                        // pairing mode stays open two minutes
#define PR_LOCK_MS 300000UL                          // after three failed attempts it cannot be opened for five
#define PR_TRIES 3
// ---- PAIRING RULES, part 1 of 2 (types): end ----
static PairRules pr;                                 // closed until key p opens it; while closed the stack refuses every pairing request
static portMUX_TYPE prMux = portMUX_INITIALIZER_UNLOCKED;   // each rule is applied as one step, whichever task applies it
#define PR_LOCK() portENTER_CRITICAL(&prMux)
#define PR_UNLOCK() portEXIT_CRITICAL(&prMux)
struct Link {
  bool used; uint16_t h; uint32_t gen; unsigned long connAt, protAt, bornAt; bool session; Challenge chal;   // (bornAt: when it connected; connAt is moved on by the deadlines)
  int rxMid, rxNext, rxCount; size_t rxLen; unsigned long rxAt; uint8_t rx[256];
  uint8_t txMid; long lastId; size_t lastReqLen; uint8_t lastReq[256]; char lastRes[320]; unsigned long identAt; uint32_t evtSeq;
};
static Link links[3];
// Frames written to RX wait here for loop(): the stack's own task has a small stack, so nothing is worked out there.
struct Wrote { uint16_t h; uint32_t gen; bool owner; uint16_t n; uint8_t d[253]; };
// (bench 3.2) What a callback leaves for loop() to print. Declared up here, before any function, as the Arduino build wants.
enum : uint8_t { BE_CONNECT = 1, BE_DISCONNECT, BE_MTU, BE_PARAMS, BE_IDENTITY, BE_PASSKEY_REFUSED, BE_PASSKEY_NOROOM, BE_SECURED, BE_PAIR_FAILED,
                 BE_FAIL_COUNTED, BE_PAIR_LOCKED, BE_ABANDONED, BE_LATE, BE_BLOCK_H4, BE_OWNER_LINK, BE_PAIRED, BE_BLOCK_H9, BE_BOND_FULL, BE_SUBSCRIBE, BE_GATE };
struct BenchEvent { uint8_t type, bits; uint16_t h, v, stack; uint32_t at, x; };    // (x: one more number, e.g. how long a link lasted)       // bits: 1 encrypted, 2 passkey-paired, 4 bonded, 8 the owner's, 16 pairing mode open
static Wrote wrote[8]; static volatile uint8_t wroteIn = 0, wroteOut = 0; static volatile uint32_t wroteLost = 0;
static bool frameOn = false;         // the stand-in for drawing a picture every 33 ms
static volatile bool nvsAfterPair = false; static unsigned long nvsAfterAt = 0;
static size_t nvsUsedBeforePair = 0;

// ---- PAIRING RULES, part 2 of 2 (functions): begin ----
static bool prLocked(const PairRules& r, uint32_t now) { return r.lockedUntil != 0 && (int32_t)(r.lockedUntil - now) > 0; }
// Key p. 0: opened. 1: there is an owner. 2: three attempts failed less than five minutes ago.
static uint8_t prOpen(PairRules& r, bool hasOwner, uint32_t now) {
  if (hasOwner) return 1;
  if (prLocked(r, now)) return 2;
  r.open = true; r.window = r.window + 1; r.openedAt = now; r.failed = 0; r.lockedUntil = 0;
  return 0;
}
static void prClose(PairRules& r) { r.open = false; }
// The stack is about to show a code on this link.
static uint16_t prShown(const PairRules& r, Challenge& c) {
  if (!r.open || c.state != CH_NONE) return PR_NO_CODE | PR_DROP;    // closed, or this link has already had its one attempt
  c.state = CH_OUT; c.window = r.window;
  return 0;
}
static uint16_t prCount(PairRules& r, uint32_t now) {                 // one failed attempt in the open window
  uint16_t out = PR_COUNTED;
  r.failed = r.failed + 1;
  if (r.failed >= PR_TRIES) {
    r.open = false; r.lockedUntil = now + PR_LOCK_MS; if (r.lockedUntil == 0) r.lockedUntil = 1;
    out |= PR_LOCKED;
  }
  return out;
}
// Whether an outcome on this link counts as a failed attempt: pairing mode is open, the link has not had its
// outcome yet, and if a code is out it was shown in this opening.
static bool prCounts(const PairRules& r, const Challenge& c) { return r.open && c.state != CH_DONE && (c.state == CH_NONE || c.window == r.window); }
// The stack reported that pairing or encryption FAILED on this link.
static uint16_t prFailed(PairRules& r, Challenge& c, uint32_t now) {
  bool counts = prCounts(r, c);
  c.state = CH_DONE;
  return (uint16_t)(PR_DROP | (counts ? prCount(r, now) : 0));
}
// The link ended.
static uint16_t prGone(PairRules& r, Challenge& c, uint32_t now) {
  if (c.state != CH_OUT) return 0;                                    // no code was waiting: a visit, or an attempt that has had its outcome
  bool counts = prCounts(r, c);
  c.state = CH_DONE;
  return counts ? prCount(r, now) : 0;
}
// Pairing mode is closing (two minutes are up, or Bluetooth is stopping): a code still unanswered is void.
static uint16_t prVoid(Challenge& c) { if (c.state != CH_OUT) return 0; c.state = CH_DONE; return PR_DROP; }
// The stack reported that pairing or encryption SUCCEEDED on this link.
static uint16_t prSucceeded(PairRules& r, Challenge& c, bool authenticated, bool isOwner, bool hasOwner, uint32_t now) {
  if (!authenticated) {                                               // encrypted without the code (H4): never accepted
    bool counts = prCounts(r, c);
    c.state = CH_DONE;
    return (uint16_t)(PR_H4 | PR_FORGET | PR_DROP | (counts ? prCount(r, now) : 0));
  }
  if (isOwner) return PR_OWNER;                                       // the owner's own bond: nothing to decide
  if (c.state == CH_OUT && r.open && c.window == r.window && !hasOwner) {
    c.state = CH_DONE; r.open = false; r.failed = 0;                  // this phone is the owner, and pairing mode closes in the same step
    return PR_ENROLL;
  }
  uint8_t was = c.state; c.state = CH_DONE;
  if (was == CH_NONE) return PR_H9 | PR_FORGET | PR_DROP;              // a passkey bond that is not the owner's, on a link that was shown no code
  return PR_LATE | PR_FORGET | PR_DROP;                               // its attempt had already ended: it failed, or pairing mode closed first
}
// ---- PAIRING RULES, part 2 of 2 (functions): end ----

static uint32_t trailSum(const Trail& t) {
  return t.magic ^ ((uint32_t)t.run << 16) ^ ((uint32_t)t.test << 8) ^ t.stage ^ ((uint32_t)t.radioOn << 24) ^ ((uint32_t)t.linked << 12)
       ^ ((uint32_t)t.tried * 2654435761UL) ^ ((uint32_t)t.done * 40503UL) ^ (uint32_t)t.lastErr ^ (t.atMs << 1) ^ 0x5EEDUL;
}
static bool trailOk() { return trail.magic == TRAIL_MAGIC && trail.sum == trailSum(trail); }
static void trailStage(uint8_t stage) { trail.stage = stage; trail.atMs = millis(); trail.sum = trailSum(trail); }
static void trailBegin(uint8_t test, bool radioOn, size_t linked) {
  memset(&trail, 0, sizeof(trail)); trail.magic = TRAIL_MAGIC; trail.run = runId; trail.test = test; trail.radioOn = radioOn ? 1 : 0; trail.linked = (uint8_t)linked;
  trailStage(TS_BEGIN);
  benchStore.putUChar("t_test", test); benchStore.putUShort("t_run", runId);        // the one flash note of a test
}
static void trailEnd() { trailStage(TS_DONE); benchStore.remove("t_test"); benchStore.remove("t_run"); }
static const char* testName(uint8_t t) {
  switch (t) { case TT_NAP_OFF: return "nap with Bluetooth not started (control)"; case TT_NAP_ORDERLY: return "orderly nap (Bluetooth stopped first)";
               case TT_NAP_LIVE: return "LIVE-RADIO nap (Bluetooth left running)"; default: return "unknown"; }
}
static const char* stageName(uint8_t g) {
  switch (g) { case TS_BEGIN: return "begun"; case TS_HINT: return "sending the sleep hint"; case TS_DROPPING: return "dropping the phone"; case TS_STOPPING: return "stopping Bluetooth";
               case TS_STOPPED: return "Bluetooth stopped, not yet napping"; case TS_NAPPING: return "napping"; case TS_WOKE: return "naps over, awake";
               case TS_STARTING: return "starting Bluetooth again"; case TS_DONE: return "finished"; default: return "nothing"; }
}

// ---------- printing ----------
// bench 3.2: NOTHING is printed or formatted on the Bluetooth stack's own task. Its stack is 4,096 bytes (fixed when
// the core's libraries were built), pairing already uses most of it, and bench 3.1 crashed there, inside printf, in
// the callback that shows the passkey. Callbacks now only note a small fixed-size event; loop() prints it. If this
// function is ever reached from another task it prints nothing and counts it (shown by key i).
static TaskHandle_t loopTaskH = nullptr; static volatile uint32_t saidOffTask = 0;
static void say(const char* fmt, ...) {
  if (loopTaskH && xTaskGetCurrentTaskHandle() != loopTaskH) { saidOffTask = saidOffTask + 1; return; }
  char line[320];
  va_list ap; va_start(ap, fmt); vsnprintf(line, sizeof(line), fmt, ap); va_end(ap);
  Serial.printf("[%9lu ms] %s\n", (unsigned long)millis(), line);
}
static void mem(const char* when) {
  say("MEMORY %-28s free %6u  lowest ever %6u  largest block %6u  (PSRAM free %u)", when,
      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}
static size_t nvsUsed() {
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) != ESP_OK) return 0;
  return st.used_entries;
}
static void store(const char* when) {              // the settings store: read only
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) != ESP_OK) { say("STORE %s: could not be read", when); return; }
  say("STORE %-22s entries used %u, free %u, usable %u, total %u, namespaces %u", when,
      (unsigned)st.used_entries, (unsigned)st.free_entries, (unsigned)st.available_entries, (unsigned)st.total_entries, (unsigned)st.namespace_count);
}
static void sayTrail() {                             // an earlier test that never reached its end, if there is one on record
  uint8_t ft = benchStore.getUChar("t_test", 0); uint16_t fr = benchStore.getUShort("t_run", 0);
  if (trailOk() && trail.stage != TS_NONE && trail.stage != TS_DONE)
    say("UNFINISHED TEST on record, from run %04X: %s. It had reached: %s, %lu ms into that run. Naps tried %u, completed %u, last sleep result %ld. Linked phones when it began: %u.%s",
        (unsigned)trail.run, testName(trail.test), stageName(trail.stage), (unsigned long)trail.atMs, (unsigned)trail.tried, (unsigned)trail.done, (long)trail.lastErr, (unsigned)trail.linked,
        ft ? "" : "  (Its flash note is missing.)");
  else if (ft)
    say("UNFINISHED TEST on record, from run %04X: %s. Only its flash note is left: how far it got was not kept through the restart.", (unsigned)fr, testName(ft));
  else say("No unfinished test on record.");
}
static void sayStart() {                             // why this run began; the chip's own code tells the watchdogs apart (bench/README.md has the table)
  say("START of run %04X: reset reason %d; the chip's own codes %d and %d; kept memory %s.", (unsigned)runId, (int)esp_reset_reason(),
      (int)esp_rom_get_reset_reason(0), (int)esp_rom_get_reset_reason(1), keptIntact ? "came through intact" : "did NOT come through (a power-on, or a restart that clears it)");
}
static void sayConn(const char* what, const BLEConnInfo& c) {
  unsigned iv = (unsigned)c.getInterval() * 125u;                   // the interval comes in 1.25 ms steps (whole numbers only here: this
                                                                    // runs on the Bluetooth stack's own small task)
  say("%s  handle %u  address %s  identity %s  packet size (MTU) %u  encrypted %d  passkey-paired %d  bonded %d  interval %u.%02u ms  latency %u  timeout %u ms  signal %d dBm",
      what, (unsigned)c.getHandle(), c.getAddress().toString().c_str(), c.getIdAddress().toString().c_str(), (unsigned)c.getMTU(),
      (int)c.isEncrypted(), (int)c.isAuthenticated(), (int)c.isBonded(), iv / 100u, iv % 100u, (unsigned)c.getLatency(),
      (unsigned)c.getSupervisionTimeout() * 10u, (int)c.getRSSI());
}
static bool trusted(const BLEConnInfo& c) { return c.isEncrypted() && c.isAuthenticated(); }
static bool isOwner(const BLEConnInfo& c);
// ---------- what the stack's callbacks leave for loop() (bench 3.2) ----------
static BenchEvent evq[48]; static volatile uint8_t evIn = 0, evOut = 0; static volatile uint32_t evLost = 0;
static TaskHandle_t hostTaskH = nullptr;             // the stack's task, learned at its first callback, so that loop() can ask how much of its stack was ever left
static void post(uint8_t type, const BLEConnInfo* c, uint16_t v = 0, uint32_t x = 0) {
  if (!hostTaskH) hostTaskH = xTaskGetCurrentTaskHandle();
  uint8_t next = (uint8_t)((evIn + 1) % 48);
  if (next == evOut) { evLost = evLost + 1; return; }               // never waits: a full queue loses the note, and says so later
  BenchEvent& e = evq[evIn];
  e.type = type; e.v = v; e.x = x; e.at = millis(); e.stack = (uint16_t)uxTaskGetStackHighWaterMark(nullptr);
  e.h = c ? c->getHandle() : 0xFFFF;
  e.bits = c ? (uint8_t)((c->isEncrypted() ? 1 : 0) | (c->isAuthenticated() ? 2 : 0) | (c->isBonded() ? 4 : 0) | (isOwner(*c) ? 8 : 0) | (pr.open ? 16 : 0)) : (uint8_t)(pr.open ? 16 : 0);
  evIn = next;
}
// The six digits, in a place of their own: one attempt's code at a time, tied to that connection, shown once by
// loop() on this serial line only, and wiped when shown, when the attempt ends either way, or when the link goes.
static volatile uint32_t pkCode = 0, pkGen = 0; static volatile bool pkReady = false; static volatile unsigned long pkAt = 0;
// The owner's link: encrypted, by a bond made with the passkey, and that bond is the one enrolled owner's.
static bool isOwner(const BLEConnInfo& c) {
  return c && c.isEncrypted() && c.isAuthenticated() && c.isBonded() && ownerSet && memcmp(ownerAddr, c.getIdAddress().data(), 6) == 0;
}
// (bench 3.5) Every drop this board asks for is noted, so that a DISCONNECTED line can say whether the board asked
// for it or the other side ended the link (in test 8a the computer hung up after 2.5 s, which is not the 5 s timeout).
static volatile unsigned long dropAskedAt[8];
static BTStatus askDrop(uint16_t h);
static Link* linkOf(uint16_t h) { for (auto& L : links) if (L.used && L.h == h) return &L; return nullptr; }
static void linkNew(uint16_t h) {
  Link* L = linkOf(h);
  if (!L) for (auto& x : links) if (!x.used) { L = &x; break; }
  if (!L) return;
  memset(L, 0, sizeof(*L)); L->used = true; L->h = h; L->gen = ++linkGen; L->connAt = millis(); L->bornAt = L->connAt; L->rxMid = -1;
}
static void linkGone(uint16_t h) { Link* L = linkOf(h); if (L) memset(L, 0, sizeof(*L)); }
static bool ownerBondThere() {
  for (auto& a : BLE.getSecurity().getBondedDevices()) if (memcmp(ownerAddr, a.data(), 6) == 0) return true;
  return false;
}
static void infoSet();

// ---------- Bluetooth ----------
// Advertising as section 4 of the profile has it. setInterval takes whole milliseconds and the library turns them
// into units of 0.625 ms rounding down: 20 -> 32 units (20 ms), 153 -> 244 (152.5 ms), 1023 -> 1636 (1022.5 ms).
static int advWanted() {
  bool ownerLinked = false;
  for (const BLEConnInfo& c : server.getConnections()) if (isOwner(c)) ownerLinked = true;
  if (pr.open) {                                                // pairing mode: one phone at a time. While one is linked and trying,
    if (server.getConnectedCount() > 0) return 0;                   // nothing is advertised (as it was, in effect, in bench 3.2 and 3.3)
    return millis() - pr.openedAt < 30000UL ? 20 : 153;
  }
  if (!ownerSet) return 0;                                  // no bonded phone and pairing closed: silent
  if (ownerLinked && !advAlways) return 0;                          // linked to its phone: silent
  if (advSlow) return 1023;                                         // (key v holds it at the slow rate)
  return millis() - wakeAt < 30000UL ? 153 : 1023;
}
// (bench 3.4) The stack stops advertising by itself when any phone connects. Bench 3.3 only looked at whether the
// wanted rate had changed, so after a stranger's visit it believed it was still advertising and was not (found in
// test 6). Now the wanted state is compared with what the library says is really happening, twice a second.
static unsigned long advRetryAt = 0; static uint32_t advRestarts = 0;
static void advApply(bool force = false) {
  int want = advWanted();
  BLEAdvertising adv = BLE.getAdvertising();
  bool really = adv.isAdvertising();
  bool differs = (want != 0) != really;
  if (want == advMsNow && !force && !differs) return;
  if (want == advMsNow && !force && advRetryAt && (long)(millis() - advRetryAt) < 0) return;     // it failed to start a moment ago: not again at once
  if (want && want == advMsNow && !really && !force) { advRestarts++; say("ADVERTISING had stopped by itself (a phone connected, or the stack paused it). Starting it again."); }
  if (really) adv.stop();
  advOn = false; advMsNow = want; advRetryAt = 0;
  if (!want) { say("ADVERTISING off  (%s)", pr.open ? "pairing mode: a phone is linked and trying" : ownerSet ? "linked to its phone" : "no bonded phone and pairing closed"); return; }
  adv.setInterval((uint16_t)want, (uint16_t)want);
  BTStatus st = adv.start();
  advOn = (bool)st;
  if (!advOn) advRetryAt = millis() + 5000UL;
  say("ADVERTISING %s, every %d units of 0.625 ms (asked as %d ms)  %s  (%s)", advOn ? "on" : "FAILED (it will be tried again in 5 s)", want * 1000 / 625, want,
      pr.open ? "pairing mode" : "bonded and awake", st.toString());
}
static void advStart() { advApply(true); }

// ---------- what the stack itself is told about pairing (bench 3.4) ----------
// Bench 3.3, test 8: a computer that claimed "no keyboard" completed a pairing WITHOUT the code while pairing mode
// was open (H4). The sketch saw it only afterwards, deleted the bond and dropped the link. The Arduino library has
// no switch for this, but the stack underneath has a security level that a sketch can set:
//   pairing mode closed: level 1. The stack answers every pairing request with "pairing not supported", before
//                        any key is exchanged. A bonded owner does not pair again, it only re-encrypts, so it is
//                        not affected (to be shown on the board).
//   pairing mode open:   level 4 and "Secure Connections only". The stack refuses the old (legacy) pairing and any
//                        request that does not ask for protection against a man in the middle.
// WHAT THIS DOES NOT DO: while pairing mode is open, a device that ASKS for that protection but claims it cannot
// show or type a code still gets a pairing without the code from this stack (read from its source: it checks the
// request's flag, not the method that results). Only a changed stack can refuse that. Test 8 shows which case is which.
// Key y switches all of this off and on (and restarts), to compare.
// (bench 3.5) The stack is told in the same step in which pairing mode changes, wherever that is: policySet() only
// writes the two settings and may run on the stack's own task; pairPolicy() also says so, from loop().
static int8_t policyNow = -1;                        // what was last announced: -1 nothing, 0 closed, 1 open
static void policySet() {
  if (!keep.stackPolicy) { ble_hs_cfg.sm_sec_lvl = 0; ble_hs_cfg.sm_sc_only = 0; return; }
  ble_hs_cfg.sm_sc_only = 1;
  ble_hs_cfg.sm_sec_lvl = pr.open ? 4 : 1;
}
static void pairPolicy() {
  if (!bleUp) return;
  policySet();
  int8_t want = pr.open ? 1 : 0;
  if (want == policyNow) return;
  policyNow = want;
  if (!keep.stackPolicy) { say("STACK POLICY off (key y): the stack is left as bench 3.3 had it; only the sketch refuses."); return; }
  say(want ? "STACK POLICY, pairing mode open: Secure Connections only, protection flag required (level 4). Legacy pairing and unprotected requests are refused by the stack."
           : "STACK POLICY, pairing mode closed: the stack refuses EVERY pairing request (level 1). A bonded owner only re-encrypts.");
  say("       the stack's own settings now read: level %d, Secure Connections only %d", (int)ble_hs_cfg.sm_sec_lvl, (int)ble_hs_cfg.sm_sc_only);
}
static void bleStart() {
  if (bleUp) { say("Bluetooth is already started."); return; }
  mem("before Bluetooth");
  unsigned long t0 = millis();
  BTStatus st = BLE.begin("Companion bench");
  if (!st) { say("BLUETOOTH DID NOT START: %s", st.toString()); return; }
  say("BLUETOOTH started in %lu ms. Stack: %s. Address: %s", millis() - t0, BLE.getStackName(), BLE.getAddress().toString().c_str());
  if (keep.privateAddr) {
    st = BLE.setOwnAddressType(BTAddress::PublicID);                // a private address that changes, resolvable by a bonded phone
    say("ADDRESS private (changing): %s", st ? "accepted" : st.toString());
  } else say("ADDRESS public (fixed)");

  BLESecurity sec = BLE.getSecurity();
  sec.setIOCapability(BLEIOCapability::DisplayOnly);                // the toy shows six digits, the phone types them
  sec.setAuthenticationMode(true, true, true);                      // bond, passkey protection, LE Secure Connections
  sec.setRandomPassKey();
  sec.regenPassKeyOnConnect(true);                                  // a new passkey for every pairing
  policyNow = -1;                                                   // (told to the stack once bleUp is set, at the end of this function)
  sec.onPassKeyDisplay([](const BLEConnInfo& c, uint32_t key) {
    Link* L = linkOf(c.getHandle());
    if (!L || pkReady) { post(BE_PASSKEY_NOROOM, &c); dropConn = c.getHandle(); return; }   // it cannot be shown safely: the attempt is not begun
    uint16_t out;
    PR_LOCK(); out = prShown(pr, L->chal); PR_UNLOCK();
    if (out & PR_NO_CODE) {                                         // pairing mode is closed, or this link has had its one attempt: no code, and the link is dropped
      post(BE_PASSKEY_REFUSED, &c); dropConn = c.getHandle();
      return;
    }
    pkCode = key; pkGen = L->gen; pkAt = millis(); pkReady = true;
  });
  sec.onAuthenticationComplete([](const BLEConnInfo& c, bool ok) {
    uint16_t h = c.getHandle();
    Link* L = linkOf(h);
    if (L && pkGen == L->gen) { pkReady = false; pkCode = 0; }      // the attempt is over: its code is wiped whether or not it was shown
    bool auth = c.isAuthenticated(), owner = isOwner(c);
    BTAddress ia = c.getIdAddress();
    Challenge unknown = { CH_NONE, 0 };                             // (a link this sketch has no record of is treated as one that was shown no code)
    Challenge& ch = L ? L->chal : unknown;
    uint32_t now = millis();
    uint16_t out; uint8_t failedNow;
    // One step: the outcome is decided, an owner (if this is one) is set, and the stack is told the policy that follows.
    PR_LOCK();
    out = ok ? prSucceeded(pr, ch, auth, owner, ownerSet, now) : prFailed(pr, ch, now);
    if (out & PR_ENROLL) { memcpy(ownerAddr, ia.data(), 6); ownerSet = true; }
    failedNow = pr.failed;
    policySet();
    PR_UNLOCK();
    if (ok) post(BE_SECURED, &c, (uint16_t)c.getSecurityKeySize()); else post(BE_PAIR_FAILED, &c);
    if (out & PR_H4) post(BE_BLOCK_H4, &c);                         // encrypted, but not by a passkey ("Just Works" or legacy)
    if (out & PR_H9) post(BE_BLOCK_H9, &c);
    if (out & PR_LATE) post(BE_LATE, &c);
    if (out & PR_COUNTED) post(BE_FAIL_COUNTED, &c, failedNow);
    if (out & PR_LOCKED) { infoWanted = true; post(BE_PAIR_LOCKED, &c); }
    if (out & PR_OWNER) post(BE_OWNER_LINK, &c);
    if (out & PR_ENROLL) { enrollWanted = true; nvsAfterPair = true; post(BE_PAIRED, &c); }   // loop() only stores it
    if (out & PR_FORGET) { dropAddr = ia; dropBond = true; }        // (never on a mere failure: a refused attempt leaves every stored bond alone)
    if (out & PR_DROP) { dropConn = h; ownerCheckWanted = true; }
  });
  sec.onBondStoreOverflow([](const BTAddress& oldest) { (void)oldest; post(BE_BOND_FULL, nullptr); });

  server = BLE.createServer();
  server.onConnect([](BLEServer&, const BLEConnInfo& c) { linkNew(c.getHandle()); post(BE_CONNECT, &c); });
  server.onDisconnect([](BLEServer&, const BLEConnInfo& c, uint8_t reason) {
    Link* L = linkOf(c.getHandle());
    uint16_t out = 0; uint8_t failedNow = 0;
    uint32_t now = millis();
    if (L) {
      if (pkGen == L->gen) { pkReady = false; pkCode = 0; }         // the link is gone: so is any code that was for it
      // A code still unanswered when the link ends is a failed attempt (a cancelled sheet ends the link and
      // nothing else: bench 3.5 missed it, test 9). If the stack reported the failure first, this does nothing.
      PR_LOCK(); out = prGone(pr, L->chal, now); failedNow = pr.failed; policySet(); PR_UNLOCK();
    }
    uint32_t lived = L ? (uint32_t)(now - L->bornAt) : 0;
    linkGone(c.getHandle());                                        // its session, its half-received message, its remembered answer: all gone
    ownerCheckWanted = true;
    if (out & PR_COUNTED) { post(BE_ABANDONED, &c); post(BE_FAIL_COUNTED, &c, failedNow); }
    if (out & PR_LOCKED) { infoWanted = true; post(BE_PAIR_LOCKED, &c); }
    post(BE_DISCONNECT, &c, reason, lived);
  });
  server.onMtuChanged([](BLEServer&, const BLEConnInfo& c, uint16_t mtu) { post(BE_MTU, &c, mtu); });
  server.onConnParamsUpdate([](BLEServer&, const BLEConnInfo& c) { post(BE_PARAMS, &c); });
  server.onIdentity([](BLEServer&, const BLEConnInfo& c) { post(BE_IDENTITY, &c); });
  server.advertiseOnDisconnect(false);                              // advertising follows the profile's table (advApply), nothing else

  BLEService svc = server.createService(SVC_UUID);
  // Info: 16 bytes anyone may read (the proposed layout). Unit zeros, firmware 0.0.0: this is not a Companion.
  chInfo = svc.createCharacteristic(INFO_UUID, BLEProperty::Read, BLEPermission::ReadOpen);
  infoSet();
  // RX: write WITH response only, and only a phone that paired with the passkey may write. The owner check is made
  // again here, before anything is looked at.
  chRx = svc.createCharacteristic(RX_UUID, BLEProperty::Write, BLEPermission::WriteAuthenticated);
  chRx.onWrite([](BLECharacteristic& chr, const BLEConnInfo& c) {
    size_t n = 0; const uint8_t* d = chr.getValue(&n);
    uint8_t next = (uint8_t)((wroteIn + 1) % 8);
    if (!d || n > sizeof(wrote[0].d) || next == wroteOut) { wroteLost = wroteLost + 1; return; }
    Link* L = linkOf(c.getHandle());
    Wrote& w = wrote[wroteIn]; w.h = c.getHandle(); w.gen = L ? L->gen : 0; w.owner = isOwner(c); w.n = (uint16_t)n; memcpy(w.d, d, n);
    wroteIn = next;
  });
  // TX. Two ways to declare it, to find out what the stack enforces by itself (key t switches and restarts):
  //   as proposed: notify, plus a read that demands a passkey pairing;
  //   plain: notify only, no permission (what the library's own notes suggest for a notify-only value).
  if (keep.txPlain) chTx = svc.createCharacteristic(TX_UUID, BLEProperty::Notify, BLEPermission::None);
  else chTx = svc.createCharacteristic(TX_UUID, BLEProperty::Notify | BLEProperty::Read, BLEPermission::ReadAuthenticated);
  chTx.setValue((uint32_t)0);
  chTx.onSubscribe([](BLECharacteristic&, const BLEConnInfo& c, uint16_t v) { post(BE_SUBSCRIBE, &c, v); });
  say("TX declared %s", keep.txPlain ? "plain (notify only, no permission)" : "as proposed (notify + read that demands a passkey pairing)");
  // Gate (M2 profile): two bytes, readable only over a passkey-paired link. A phone that has not paired gets
  // "insufficient authentication", which is what makes iOS ask for the code.
  static const uint8_t gate[2] = { 1, 0 };
  chGate = svc.createCharacteristic(GATE_UUID, BLEProperty::Read, BLEPermission::ReadAuthenticated);
  chGate.setValue(gate, sizeof(gate));
  chGate.onRead([](BLECharacteristic&, const BLEConnInfo& c) { post(BE_GATE, &c); });

  // The standard Device Information service (Apple's accessory guidelines ask for it; H8). Maker and model only:
  // no serial number, nothing that names a unit. It is not advertised.
  {
    BLEService dis = server.createService(BLEUUID((uint16_t)0x180A));
    BLECharacteristic maker = dis.createCharacteristic(BLEUUID((uint16_t)0x2A29), BLEProperty::Read, BLEPermission::ReadOpen);
    maker.setValue((const uint8_t*)"Companion", 9);
    BLECharacteristic model = dis.createCharacteristic(BLEUUID((uint16_t)0x2A24), BLEProperty::Read, BLEPermission::ReadOpen);
    model.setValue((const uint8_t*)"bench", 5);
  }
  st = server.start();
  if (!st) { say("THE SERVICE DID NOT START: %s", st.toString()); return; }
  bleUp = true; bleEverUp = true;
  pairPolicy();
  BLE.getAdvertising().addServiceUUID(SVC_UUID);
  wakeAt = millis();
  say("OWNER: %s", ownerSet ? (ownerBondThere() ? "enrolled, and its bond is in the stack's store" : "enrolled, BUT ITS BOND IS NOT IN THE STACK'S STORE") : "none. Press p to open pairing mode.");
  advStart();
  mem("Bluetooth on, advertising");
  store("with Bluetooth on");
}
// ---------- TX: the gate, the frames, and a small stand-in for the M2 messages ----------
// The gate, asked before EVERY frame: is this still the current link, is it the owner's (encrypted, passkey bond, the
// enrolled owner), has this link itself subscribed, and has it a session (or is this the one direct answer to a first
// hello)? There is no key that switches this off.
static bool mayTx(uint16_t h, bool direct) {
  Link* L = linkOf(h);
  BLEConnInfo c = server.getConnInfo(h);
  return L && c && isOwner(c) && chTx.isSubscribed(h) && (L->session || direct);
}
static bool sendMsg(uint16_t h, const char* json, bool direct = false) {
  Link* L = linkOf(h); if (!L) return false;
  BLEConnInfo c = server.getConnInfo(h); if (!c) return false;
  size_t n = strlen(json), room = (c.getMTU() > 3 ? (size_t)c.getMTU() - 3 : 20); if (room > 253) room = 253; room -= 3;
  size_t count = (n + room - 1) / room; if (!count || count > 255) return false;
  uint8_t mid = L->txMid++; uint8_t f[253];
  for (size_t i = 0; i < count; i++) {
    size_t at = i * room, len = n - at < room ? n - at : room;
    f[0] = mid; f[1] = (uint8_t)i; f[2] = (uint8_t)count; memcpy(f + 3, json + at, len);
    unsigned long t0 = millis(); bool ok = false;
    while (!ok && millis() - t0 < 2000) {
      if (!mayTx(h, direct)) { say("TX HELD BACK at frame %u of %u for handle %u: the gate says no", (unsigned)i, (unsigned)count, (unsigned)h); return false; }
      ok = (bool)chTx.notify(h, f, len + 3);
      if (!ok) delay(5);
    }
    if (!ok) { say("TX frame %u of %u to handle %u was not taken by the stack in 2 s", (unsigned)i, (unsigned)count, (unsigned)h); return false; }
  }
  say("TX  handle %u  frame msg_id %u  %u frame(s)  %u bytes: %.60s%s", (unsigned)h, (unsigned)mid, (unsigned)count, (unsigned)n, json, n > 60 ? "..." : "");
  return true;
}
static void dropNow(uint16_t h, const char* why) {
  say("DROP handle %u: %s", (unsigned)h, why);
  if (bleUp) askDrop(h);
}
// A bounded look inside a message. THIS IS NOT THE PRODUCTION READER (that will be a pinned JSON library with the
// strict rules of section 8): it only finds what the bench needs, in compact JSON as the fixtures write it.
static bool has(const char* m, const char* part) { return strstr(m, part) != nullptr; }
static long numAfter(const char* m, const char* key) { const char* p = strstr(m, key); return p ? strtol(p + strlen(key), nullptr, 10) : -1; }
static void answer(Link* L, long id, const uint8_t* req, size_t reqLen, const char* res) {
  L->lastId = id; L->lastReqLen = reqLen; memcpy(L->lastReq, req, reqLen); strlcpy(L->lastRes, res, sizeof(L->lastRes));
  sendMsg(L->h, res);
}
static void message(Link* L, const uint8_t* raw, size_t n) {
  char m[257]; memcpy(m, raw, n); m[n] = 0;
  bool req = has(m, "\"t\":\"req\""); long id = numAfter(m, "\"id\":");
  bool hello = has(m, "\"op\":\"hello\""), status = has(m, "\"op\":\"status.get\""), ident = has(m, "\"op\":\"identify\"");
  char r[320];
  if (!L->session) {
    // Before a session: only a well-formed first hello is answered. Anything else: silence, and the link is dropped.
    if (!(req && id == 1 && hello && has(m, "\"proto\":["))) { dropNow(L->h, "something other than hello came first: no answer, no session"); return; }
    const char* p = strstr(m, "\"proto\":[") + 9; long lo = strtol(p, nullptr, 10); const char* q = strchr(p, ','); long hi = q ? strtol(q + 1, nullptr, 10) : lo;
    if (!(lo <= 1 && 1 <= hi)) {
      sendMsg(L->h, "{\"t\":\"res\",\"id\":1,\"ok\":false,\"err\":{\"code\":\"unsupported_version\",\"msg\":\"this toy needs a newer app\",\"min\":1,\"max\":1}}", true);
      delay(200); dropNow(L->h, "no shared version: answered once, no session"); return;
    }
    snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":1,\"ok\":true,\"r\":{\"proto\":1,\"minor\":0,\"fw\":\"0.0.0\",\"unit\":\"000000\",\"caps\":[\"status\",\"identify\"],\"max_msg\":256,\"role\":\"owner\",\"boot\":%u,\"now\":0,\"time_ok\":false}}", (unsigned)runId);
    L->lastId = 1; L->lastReqLen = n; memcpy(L->lastReq, raw, n); strlcpy(L->lastRes, r, sizeof(L->lastRes));
    if (sendMsg(L->h, r, true)) { L->session = true; say("HELLO  handle %u  role owner  SESSION OPEN%s", (unsigned)L->h, has(m, "\"os\":") ? "  (the optional os field was sent)" : ""); }
    return;
  }
  if (!req || id < 1) { sendMsg(L->h, "{\"t\":\"res\",\"id\":0,\"ok\":false,\"err\":{\"code\":\"bad_request\",\"why\":\"json\",\"msg\":\"not a request\"}}"); return; }
  if (id == L->lastId && n == L->lastReqLen && memcmp(raw, L->lastReq, n) == 0) {      // (the bench compares bytes; the contract says by value)
    say("SAME REQUEST AGAIN (id %ld): the remembered answer goes out in a new frame msg_id. Nothing is carried out twice.", id);
    sendMsg(L->h, L->lastRes); return;
  }
  if (id == L->lastId) { snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":false,\"err\":{\"code\":\"bad_request\",\"why\":\"id_reused\",\"msg\":\"that id was something else\"}}", id); sendMsg(L->h, r); return; }
  if (id < L->lastId) { snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":false,\"err\":{\"code\":\"bad_request\",\"why\":\"id_order\",\"msg\":\"ids only go up\"}}", id); sendMsg(L->h, r); return; }
  if (hello) snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":false,\"err\":{\"code\":\"bad_request\",\"why\":\"session_open\",\"msg\":\"already said hello\"}}", id);
  else if (status) snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":true,\"r\":{\"unit\":\"000000\",\"fw\":\"0.0.0\",\"pet\":{\"kind\":\"kitten\",\"pal\":0,\"name\":\"\",\"level\":1,\"asleep\":false},\"bat\":{\"pct\":-1,\"chg\":false}}}", id);
  else if (ident) {
    unsigned long now = millis();
    if (L->identAt && now - L->identAt < 5000UL) snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":false,\"err\":{\"code\":\"busy\",\"msg\":\"just did\",\"retry_ms\":%lu}}", id, 5000UL - (now - L->identAt));
    else {
      L->identAt = now;
      say("IDENTIFY  >>>  handle %u asked. A Companion would show its phone mark here. (The bench has no creature: mark only, no hop.)  <<<", (unsigned)L->h);
      snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":true,\"r\":{\"hop\":false}}", id);
    }
  } else snprintf(r, sizeof(r), "{\"t\":\"res\",\"id\":%ld,\"ok\":false,\"err\":{\"code\":\"unknown_op\",\"msg\":\"not in M2\"}}", id);
  say("REQ  handle %u  id %ld  %s", (unsigned)L->h, id, hello ? "hello (again)" : status ? "status.get" : ident ? "identify" : "an op outside M2");
  answer(L, id, raw, n, r);
}
// One frame from RX, in loop(). The rules of section 7.
static void rxFrame(const Wrote& w) {
  Link* L = linkOf(w.h); if (!L) return;
  if (L->gen != w.gen) { say("RX frame for a connection that has ended (its handle %u is in use again): thrown away, nothing looked at", (unsigned)w.h); return; }
  // The owner check twice: as it was when the write arrived, and again now that it is about to be acted on
  if (!w.owner || !isOwner(server.getConnInfo(w.h))) { dropNow(w.h, "a write on RX from a link that is not the owner's: nothing was looked at"); return; }
  const char* bad = nullptr; unsigned long now = millis();
  if (L->rxMid >= 0 && now - L->rxAt >= 5000UL) L->rxMid = -1;      // five seconds of silence inside a message: the part held is gone
  if (w.n < 4) bad = "too short";
  else {
    int mid = w.d[0], idx = w.d[1], cnt = w.d[2];
    if (cnt == 0 || idx >= cnt) bad = "count or index";
    else if (L->rxMid < 0 || (idx == 0 && mid != L->rxMid)) { if (idx != 0) bad = "does not start a message"; else { L->rxMid = mid; L->rxCount = cnt; L->rxNext = 0; L->rxLen = 0; } }
    else if (mid != L->rxMid || cnt != L->rxCount || idx != L->rxNext) bad = "order";
    if (!bad) {
      if (L->rxLen + (w.n - 3) > sizeof(L->rx)) bad = "over 256 bytes";
      else { memcpy(L->rx + L->rxLen, w.d + 3, w.n - 3); L->rxLen += w.n - 3; L->rxNext++; L->rxAt = now; }
    }
    if (!bad && L->rxNext == L->rxCount) { L->rxMid = -1; message(L, L->rx, L->rxLen); return; }
  }
  if (!bad) return;
  L->rxMid = -1;
  say("RX frames thrown away (handle %u): %s", (unsigned)w.h, bad);
  if (!L->session) { dropNow(w.h, "broken frames before a session: no answer"); return; }
  char r[160]; snprintf(r, sizeof(r), strstr(bad, "256") ? "{\"t\":\"res\",\"id\":0,\"ok\":false,\"err\":{\"code\":\"too_large\",\"msg\":\"256 at most\",\"max\":256}}"
                                                      : "{\"t\":\"res\",\"id\":0,\"ok\":false,\"err\":{\"code\":\"bad_request\",\"why\":\"frame\",\"msg\":\"%s\"}}", bad);
  sendMsg(w.h, r);
}
static void infoSet() {                              // Info: 16 bytes anyone may read. Unit zeros, firmware 0.0.0: this is not a Companion.
  uint8_t info[16] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0x00, 0x01, 0, 0 };      // largest message accepted: 256
  info[10] = (uint8_t)(1 | (pr.open ? 2 : 0) | (ownerSet ? 4 : 0));
  chInfo.setValue(info, sizeof(info));
}
static void sleepHint() {                            // key h: the sleep hint to the owner's session, then the drop 200 ms later
  for (auto& L : links) {
    if (!L.used || !L.session) continue;
    char r[96]; snprintf(r, sizeof(r), "{\"t\":\"evt\",\"seq\":%lu,\"ev\":\"sleep\",\"d\":{\"why\":\"nap\"}}", (unsigned long)++L.evtSeq);
    uint16_t h = L.h; sendMsg(h, r); delay(200); dropNow(h, "after the sleep hint, as a napping toy does");
    return;
  }
  say("No session to send the sleep hint to.");
}
static void burst() {                              // 1,024 bytes of message (the most a toy sends in M2), as frames, to the owner's session
  for (auto& L : links) {
    if (!L.used || !L.session) continue;
    static char big[1025]; int n = snprintf(big, sizeof(big), "{\"t\":\"evt\",\"seq\":%lu,\"ev\":\"bench\",\"d\":{\"pad\":\"", (unsigned long)++L.evtSeq);
    while (n < 1021) big[n++] = 'x';
    big[n++] = '"'; big[n++] = '}'; big[n++] = '}'; big[n] = 0;
    unsigned long t0 = millis(); bool ok = sendMsg(L.h, big);
    say("BURST 1,024 bytes of message to handle %u: %s in %lu ms", (unsigned)L.h, ok ? "sent" : "NOT sent", millis() - t0);
    return;
  }
  say("BURST: no session (the owner's phone must be linked, subscribed and have said hello).");
}
static void linkTiming(bool slow) {
  BLEConnParams p; memset(&p, 0, sizeof(p));
  if (slow) { p.minInterval = 384; p.maxInterval = 408; p.latency = 1; p.timeout = 600; }      // idle: 480 to 510 ms, may skip one, 6 s timeout
  else { p.minInterval = 24; p.maxInterval = 36; p.latency = 0; p.timeout = 600; }             // active: 30 to 45 ms, 6 s timeout
  for (const BLEConnInfo& c : server.getConnections()) {
    BTStatus st = server.updateConnParams(c.getHandle(), p);
    say("ASKED handle %u for a %s link (%s). The phone decides; watch for LINK TIMING.", (unsigned)c.getHandle(), slow ? "slow, 480 to 510 ms" : "fast, 30 to 45 ms", st.toString());
  }
}
static void bonds() {
  std::vector<BTAddress> b = BLE.getSecurity().getBondedDevices();
  say("BONDS: %u", (unsigned)b.size());
  for (auto& a : b) say("   %s", a.toString().c_str());
}

// ---------- the nap tests ----------
static void drainEvents(); static bool bleStop(); static void bleStart();
// The firmware's kind of nap: light sleep, a timer wake every 250 ms, and nothing else, for twenty seconds.
// Bench 3.2 had one test and ran it with Bluetooth left running; with a phone linked, the board restarted (reset
// reason 7, a watchdog). Espressif's documentation says Bluetooth must be stopped before light sleep unless the
// core is built with modem sleep and power management, which this one is not. So bench 3.3 has three, kept apart:
//   s, Bluetooth not started: the control. Nothing but the naps.
//   s, Bluetooth started:     the orderly nap, as a toy would have to do it: sleep hint, drop the phone, STOP
//                             Bluetooth, nap, start Bluetooth again. This is the one that matters for the product.
//   S twice:                  the old live-radio nap, a stress case only. Not to be run unless asked for.
// Each leaves a trail that outlives a restart (see Trail).
static void napRun(int& naps, int& refused, int& firstErr) {
  trailStage(TS_NAPPING);
  int64_t t0 = esp_timer_get_time();
  while (esp_timer_get_time() - t0 < 20000000LL) {
    trail.tried++; trail.sum = trailSum(trail);                     // (memory only: no flash is written here)
    esp_sleep_enable_timer_wakeup((uint64_t)NAP_POLL_MS * 1000ULL);
    int r = esp_light_sleep_start();
    trail.lastErr = r;
    if (r != 0) { refused++; if (!firstErr) firstErr = r; trail.sum = trailSum(trail); delay(NAP_POLL_MS); }
    else { naps++; trail.done++; trail.sum = trailSum(trail); }
  }
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  trailStage(TS_WOKE);
  delay(1500);                                      // give the USB port time to come back before printing
}
static void napTest() {                             // key s
  int naps = 0, refused = 0, firstErr = 0;
  if (!bleUp) {
    say("NAP TEST, control (Bluetooth is not started; in this run it %s): 20 s of light sleep in 250 ms pieces. The serial monitor may drop and come back.",
        bleEverUp ? "WAS started earlier and then stopped" : "has never been started");
    trailBegin(TT_NAP_OFF, false, 0);
    Serial.flush(); delay(200);
    napRun(naps, refused, firstErr);
    say("NAP TEST over (control): %d naps taken, %d refused (first error %d).", naps, refused, firstErr);
    snprintf(lastSummary, sizeof(lastSummary), "nap control, over at %lu ms: %d naps taken, %d refused (first error %d)", (unsigned long)millis(), naps, refused, firstErr);
    mem("after the nap test");
    trailEnd();
    return;
  }
  size_t before = server.getConnectedCount();
  say("NAP TEST, orderly: sleep hint, drop the phone, STOP Bluetooth, 20 s of light sleep in 250 ms pieces, start Bluetooth again. Linked phones now: %u.", (unsigned)before);
  mem("before the orderly nap");
  trailBegin(TT_NAP_ORDERLY, true, before);
  trailStage(TS_HINT);
  bool hinted = false;
  for (auto& L : links) {
    if (!L.used || !L.session) continue;
    char r[96]; snprintf(r, sizeof(r), "{\"t\":\"evt\",\"seq\":%lu,\"ev\":\"sleep\",\"d\":{\"why\":\"nap\"}}", (unsigned long)++L.evtSeq);
    sendMsg(L.h, r); hinted = true;
  }
  say(hinted ? "SLEEP HINT sent to the owner's session." : "No session is open: there is nobody to send the sleep hint to.");
  delay(200);
  trailStage(TS_DROPPING);
  unsigned long t0 = millis();
  for (const BLEConnInfo& c : server.getConnections()) askDrop(c.getHandle());
  while (server.getConnectedCount() && millis() - t0 < 3000UL) delay(20);
  say("PHONES dropped: %u still linked after %lu ms.", (unsigned)server.getConnectedCount(), millis() - t0);
  drainEvents();
  trailStage(TS_STOPPING);
  if (!bleStop()) {
    say("NAP NOT TAKEN: Bluetooth did not stop, and this test does not sleep with the radio running. Press R to restart the board.");
    trailEnd();
    return;
  }
  trailStage(TS_STOPPED);
  mem("Bluetooth stopped");
  Serial.flush(); delay(200);
  napRun(naps, refused, firstErr);
  say("NAP over: %d naps taken, %d refused (first error %d).", naps, refused, firstErr);
  mem("after the naps");
  trailStage(TS_STARTING);
  t0 = millis();
  bleStart();
  unsigned long backMs = millis() - t0;
  say("BLUETOOTH %s, %lu ms after it was asked for.", bleUp ? "is back and advertising as after a wake" : "DID NOT COME BACK", backMs);
  snprintf(lastSummary, sizeof(lastSummary), "orderly nap, over at %lu ms: %d naps taken, %d refused (first error %d); Bluetooth stopped in %lu ms, %s in %lu ms",
           (unsigned long)millis(), naps, refused, firstErr, lastStopMs, bleUp ? "back" : "NOT back", backMs);
  mem("Bluetooth started again");
  trailEnd();
  say("NAP TEST over (orderly). Now let the owner's phone come back: it should link with NO code asked for, and a fresh status should be answered. Then press i.");
}
static void napLive() {                             // key S, twice: the bench 3.2 test, unchanged, with the trail
  int naps = 0, refused = 0, firstErr = 0;
  size_t before = server.getConnectedCount();
  say("LIVE-RADIO NAP (stress case): 20 s of light sleep in 250 ms pieces with Bluetooth left running. Linked phones now: %u. A restart is possible.", (unsigned)before);
  trailBegin(TT_NAP_LIVE, true, before);
  Serial.flush(); delay(200);
  napRun(naps, refused, firstErr);
  size_t after = bleUp ? server.getConnectedCount() : 0;
  say("LIVE-RADIO NAP over: %d naps taken, %d refused (first error %d). Linked phones before %u, after %u. Advertising %s.", naps, refused, firstErr,
      (unsigned)before, (unsigned)after, (bleUp && BLE.getAdvertising().isAdvertising()) ? "on" : "off");
  if (bleUp) for (const BLEConnInfo& c : server.getConnections()) sayConn("STILL LINKED", c);
  snprintf(lastSummary, sizeof(lastSummary), "live-radio nap, over at %lu ms: %d naps taken, %d refused (first error %d); linked before %u, after %u",
           (unsigned long)millis(), naps, refused, firstErr, (unsigned)before, (unsigned)after);
  mem("after the live-radio nap");
  trailEnd();
}

// ---------- the WiFi visit test ----------
// What the firmware does on a visit: join the saved network, one HTTPS request checked against the core's
// certificates, radio off. Uses the network the board already knows; it saves nothing.
static void wifiTest() {
  size_t linked = bleUp ? server.getConnectedCount() : 0;
  mem("before WiFi");
  unsigned long t0 = millis();
  WiFi.mode(WIFI_STA); WiFi.begin();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(100);
  if (WiFi.status() != WL_CONNECTED) {
    say("WIFI: not joined after 20 s (status %d). This board needs a network saved by the normal firmware's setup.", (int)WiFi.status());
  } else {
    say("WIFI joined in %lu ms, signal %d dBm", millis() - t0, (int)WiFi.RSSI());
    mem("WiFi joined");
    WiFiClientSecure tls;
    tls.setCACertBundle(rootca_crt_bundle_start, (size_t)(rootca_crt_bundle_end - rootca_crt_bundle_start));
    HTTPClient http;
    unsigned long t1 = millis();
    if (http.begin(tls, "https://www.cloudflare.com/cdn-cgi/trace")) {
      int code = http.GET();
      mem("during the HTTPS request");
      int len = code > 0 ? (int)http.getString().length() : 0;
      say("HTTPS answer %d, %d bytes, %lu ms", code, len, millis() - t1);
      http.end();
    } else say("HTTPS: could not start the request");
    mem("after the HTTPS request");
  }
  WiFi.disconnect(false); WiFi.mode(WIFI_OFF);      // (false: the saved network stays saved)
  delay(300);
  mem("WiFi off again");
  if (bleUp) say("LINKED PHONES before the visit %u, after %u", (unsigned)linked, (unsigned)server.getConnectedCount());
}

// ---------- a stand-in for drawing ----------
// Every 33 ms: fill a 240x240 16-bit picture and stretch it to 412x412, row by row, in memory. It is NOT the
// firmware's picture (nothing goes to a screen). It only shows whether Bluetooth work makes steady work on
// the main loop late or slow. Prints every ten seconds.
static uint16_t* fbuf = nullptr; static uint16_t frow[412];
static unsigned long fNext = 0, fWinAt = 0; static uint32_t fN = 0, fSumUs = 0, fMaxUs = 0, fLateMaxMs = 0, fChk = 0;
static void frameStep() {
  unsigned long now = millis();
  if (now < fNext) return;
  uint32_t late = (uint32_t)(now - fNext); if (late > fLateMaxMs && fN) fLateMaxMs = late;
  fNext = now + 33;
  int64_t t0 = esp_timer_get_time();
  for (int i = 0; i < 240 * 240; i++) fbuf[i] = (uint16_t)(i * 31 + fN);
  for (int y = 0; y < 412; y++) { const uint16_t* src = fbuf + (y * 240 / 412) * 240; for (int x = 0; x < 412; x++) frow[x] = src[x * 240 / 412]; fChk += frow[y]; }
  uint32_t us = (uint32_t)(esp_timer_get_time() - t0);
  fN++; fSumUs += us; if (us > fMaxUs) fMaxUs = us;
  if (now - fWinAt >= 10000) {
    say("STAND-IN PICTURES  %u in 10 s  average %.1f ms  slowest %.1f ms  latest start %u ms  (linked phones %u, advertising %d)", (unsigned)fN, fSumUs / 1000.0f / fN,
        fMaxUs / 1000.0f, (unsigned)fLateMaxMs, (unsigned)(bleUp ? server.getConnectedCount() : 0), (int)advOn);
    fWinAt = now; fN = 0; fSumUs = 0; fMaxUs = 0; fLateMaxMs = 0;
  }
}

// ---------- keys ----------
static void restartWith(const char* why) { say("%s Restarting...", why); Serial.flush(); delay(300); ESP.restart(); }
// How much of the Bluetooth stack's own task's stack has ever been left (bytes). 4,096 in all in this core.
static void hostStack(const char* when) {
  if (!hostTaskH) { say("HOST STACK %s: not known (Bluetooth is stopped, or no Bluetooth event since it started)", when); return; }
  say("HOST STACK %-22s lowest free ever %u bytes of 4096  (task \"%s\")", when, (unsigned)uxTaskGetStackHighWaterMark(hostTaskH), pcTaskGetName(hostTaskH));
}
// One note from a callback, printed here in loop(). The link's details are read now, if it is still there.
static void showEvent(const BenchEvent& e) {
  BLEConnInfo c = (bleUp && e.h != 0xFFFF) ? server.getConnInfo(e.h) : BLEConnInfo();
  char was[96]; snprintf(was, sizeof(was), "handle %u  (at %lu ms: encrypted %d  passkey-paired %d  bonded %d  owner %d  pairing mode %s; stack free then %u)",
                         (unsigned)e.h, (unsigned long)e.at, e.bits & 1, (e.bits >> 1) & 1, (e.bits >> 2) & 1, (e.bits >> 3) & 1, (e.bits & 16) ? "open" : "closed", (unsigned)e.stack);
  switch (e.type) {
    case BE_CONNECT:    nvsUsedBeforePair = nvsUsed(); if (c) sayConn("CONNECTED", c); else say("CONNECTED  %s  (already gone)", was); break;
    case BE_DISCONNECT: {
      unsigned long asked = dropAskedAt[e.h & 7]; bool ours = (asked && (uint32_t)(e.at - asked) < 3000UL) || e.v == 0x16; dropAskedAt[e.h & 7] = 0;
      say("DISCONNECTED  reason 0x%02X (%s)  after %lu ms linked  %s  %s", (unsigned)e.v, hciName(e.v), (unsigned long)e.x,
          ours ? "ASKED FOR BY THIS BOARD" : "NOT asked for by this board: the other side ended it or the link was lost (this is not the 5-second timeout)", was);
      break; }
    case BE_MTU:        say("PACKET SIZE (MTU) now %u for handle %u", (unsigned)e.v, (unsigned)e.h); break;
    case BE_PARAMS:     if (c) sayConn("LINK TIMING changed", c); break;
    case BE_IDENTITY:   if (c) sayConn("RECOGNISED a bonded phone", c); else say("RECOGNISED a bonded phone  %s", was); break;
    case BE_PASSKEY_REFUSED: say("PAIRING REFUSED: no code is shown (pairing mode is closed, p opens it; or this link has already had its one attempt). Dropping %s", was); break;
    case BE_PASSKEY_NOROOM:  say("PAIRING ENDED: the code could not be shown safely (another attempt's code was waiting). Dropping %s", was); break;
    case BE_SECURED:    if (c) sayConn("SECURED", c); else say("SECURED  %s", was);
                        say("KEY SIZE %u bytes", (unsigned)e.v); hostStack("after pairing"); break;
    case BE_PAIR_FAILED: say("PAIRING FAILED  %s", was); hostStack("after a failed pairing"); break;
    case BE_FAIL_COUNTED: say("FAILED ATTEMPT %u of 3 (a wrong code, a cancelled sheet, a timeout, a pairing the stack refused, and a pairing that finished without the code each count once)", (unsigned)e.v); break;
    case BE_PAIR_LOCKED: say("PAIRING CLOSED after three failed attempts. It cannot be opened for five minutes."); break;
    case BE_BLOCK_H4:   say("BLOCKER (H4): a bond WITHOUT the passkey was completed by the stack. It is deleted and the link dropped, but it should never have been admitted.  Stack policy %s.  STOP THE RUN HERE.  %s", keep.stackPolicy ? "ON" : "off", was); break;
    case BE_OWNER_LINK: say("OWNER's link is protected (its existing bond)"); hostStack("owner reconnected"); break;
    case BE_ABANDONED:  say("ATTEMPT ABANDONED: the link ended with its code unanswered (a cancelled sheet looks like this). It counts as a failed attempt.  %s", was); break;
    case BE_LATE:       say("PAIRING FINISHED TOO LATE: this link's attempt had already ended (it was counted as failed, or pairing mode closed first). Not enrolled; that bond is deleted and the link dropped. This is the rule working, not a blocker.  %s", was); break;
    case BE_PAIRED:     say("PAIRED with the code. Pairing mode closes; this phone is the owner."); break;
    case BE_BLOCK_H9:   say("BLOCKER (H9): a passkey bond that is NOT the owner's was completed. Deleted, link dropped.  %s", was); break;
    case BE_BOND_FULL:  say("BOND STORE FULL: the oldest bond is about to be dropped"); break;
    case BE_SUBSCRIBE:  say("TX %s  %s%s", e.v ? "SUBSCRIBED" : "unsubscribed", was, (e.v && !(e.bits & 8)) ? "   <-- a phone that is NOT the owner was allowed to subscribe by the stack (H2). The gate still sends it nothing." : ""); break;
    case BE_GATE:       say("GATE read  %s", was); break;
    default: break;
  }
}
static BTStatus askDrop(uint16_t h) { unsigned long now = millis(); dropAskedAt[h & 7] = now ? now : 1; return server.disconnect(h); }
static const char* hciName(unsigned r) {            // the usual reasons a link ends (the controller's own codes)
  switch (r) { case 0x05: return "authentication failure, as the other side gives when its pairing was refused"; case 0x08: return "the link was lost (timeout)";
               case 0x13: return "ended by the other side"; case 0x16: return "ended by this board"; case 0x3D: return "the two sides' keys did not match";
               case 0x3E: return "the link never got going"; default: return "see the Bluetooth controller error codes"; }
}
static void drainEvents() { while (evOut != evIn) { showEvent(evq[evOut]); evOut = (uint8_t)((evOut + 1) % 48); } }
// Stop Bluetooth altogether: host and controller. The library allows it to be started again in the same run
// (the services are built again by bleStart). True when the radio is really off.
static bool bleStop() {
  hostStack("before stopping");                     // while that task still exists
  for (const BLEConnInfo& c : server.getConnections()) dropAskedAt[c.getHandle() & 7] = millis() | 1;   // stopping ends every link: that is this board's doing
  unsigned long t0 = millis();
  BLE.end(false);
  unsigned long took = millis() - t0;
  bleUp = false; advOn = false;
  hostTaskH = nullptr;                              // that task is gone; a new one is made when Bluetooth starts again
  drainEvents();                                    // what the callbacks noted on the way down
  memset(links, 0, sizeof(links));
  pkReady = false; pkCode = 0; wroteOut = wroteIn; dropConn = 0xFFFF; dropBond = false; ownerCheckWanted = false;
  policyNow = -1; advMsNow = -1; advRetryAt = 0; lastStopMs = took;
  if (pr.open) { PR_LOCK(); prClose(pr); PR_UNLOCK(); say("PAIRING MODE closed: Bluetooth is stopping."); }
  int cs = (int)esp_bt_controller_get_status();
  bool off = !BLE.isInitialized() && cs != (int)ESP_BT_CONTROLLER_STATUS_ENABLED;
  say("BLUETOOTH stopped in %lu ms. Library: %s. Controller state %d (0 idle, 1 set up, 2 running)%s", took, BLE.isInitialized() ? "STILL STARTED" : "stopped", cs, off ? "." : ": THE RADIO IS NOT OFF.");
  return off;
}
static void help() {
  Serial.println();
  Serial.println("Companion Bluetooth bench (" BENCH_VERSION "). DEVELOPMENT BOARDS ONLY. Keys:");
  Serial.println("  ?  this list                     i  everything about the state now");
  Serial.println("  b  start Bluetooth               e  stop Bluetooth (b starts it again)");
  Serial.println("  p  open pairing mode (2 minutes; only with no owner; three failed attempts close it for 5 minutes)");
  Serial.println("  o  remove the owner (as 'Remove phone' on a toy): deletes its bond, drops it, goes silent");
  Serial.println("  l  list bonds                    x  delete ALL bonds and the owner");
  Serial.println("  W  pretend it just woke (advertising restarts at 152.5 ms for 30 s)");
  Serial.println("  v  hold advertising at 1022.5 ms / follow the table      A  advertise while the owner is linked (two-phone test)");
  Serial.println("  k  drop every linked phone       c  ask for a slow link    C  ask for a fast link");
  Serial.println("  h  sleep hint, then drop         n  1,024 bytes of message on TX (speed)");
  Serial.println("  s  nap test (20 s): the control when Bluetooth is off; when it is on, the ORDERLY nap (hint, drop, stop Bluetooth, nap, start again)");
  Serial.println("  S  live-radio nap, twice to confirm (stress case; restarted the board in bench 3.2; only when asked)");
  Serial.println("  w  WiFi visit with a checked HTTPS request");
  Serial.println("  f  stand-in pictures on/off      m  memory now");
  Serial.println("  r  address private/public (restarts)    t  TX as proposed/plain (restarts)");
  Serial.println("  y  stack policy on/off (restarts): on, the stack itself refuses pairing while pairing mode is closed, and legacy or unprotected pairing while it is open");
  Serial.println("  R  restart");
  Serial.println("  There is no key that sends on TX around the gate, and RX takes writes with response only.");
  Serial.println();
}
static void state() {
  say("STATE  %s  run %04X  pairing mode %s", BENCH_VERSION, (unsigned)runId, pr.open ? "open" : "closed");
  say("STATE  %s  Bluetooth %s  advertising %d (asked as %d ms)  address %s  TX %s  owner %s  failed attempts %d%s", BENCH_VERSION, bleUp ? "on" : "off", (int)advOn, advMsNow,
      keep.privateAddr ? "private" : "public", keep.txPlain ? "plain" : "as proposed", ownerSet ? "enrolled" : "none", (int)pr.failed,
      (pr.lockedUntil && (long)(pr.lockedUntil - millis()) > 0) ? "  PAIRING LOCKED" : "");
  if (bleUp) say("       really advertising now (asked of the library): %s; restarted after stopping by itself: %lu time(s)", BLE.getAdvertising().isAdvertising() ? "yes" : "no", (unsigned long)advRestarts);
  say("       stack policy %s%s", keep.stackPolicy ? "ON" : "off (key y)", !bleUp ? "" : !keep.stackPolicy ? "" : policyNow == 1 ? ": open (level 4, Secure Connections only)" : ": closed (level 1, every pairing request refused)");
  if (bleUp) say("       the stack's own settings read back now: level %d, Secure Connections only %d  (%s)", (int)ble_hs_cfg.sm_sec_lvl, (int)ble_hs_cfg.sm_sc_only,
                 !keep.stackPolicy ? "policy off" : ((int)ble_hs_cfg.sm_sec_lvl == (pr.open ? 4 : 1) && ble_hs_cfg.sm_sc_only) ? "as intended" : "NOT AS INTENDED");
  if (lastSummary[0]) say("       LAST TEST in this run: %s", lastSummary);
  for (auto& L : links) if (L.used) say("       handle %u  session %s  next TX message id %u (one per message, not per frame; wraps at 256)  last request id %ld  pairing attempt: %s", (unsigned)L.h, L.session ? "open" : "none", (unsigned)L.txMid, L.lastId,
      L.chal.state == CH_OUT ? "a code is shown and unanswered" : L.chal.state == CH_DONE ? "has had its outcome" : "none");
  if (wroteLost) say("       RX frames lost before loop() could take them: %lu", (unsigned long)wroteLost);
  if (evLost) say("       notes from the stack lost because loop() was busy: %lu", (unsigned long)evLost);
  if (saidOffTask) say("       PRINTS ATTEMPTED OFF THE MAIN TASK (a fault in this sketch; nothing was printed): %lu", (unsigned long)saidOffTask);
  hostStack("now");
  sayStart();
  sayTrail();
  if (bleUp) {
    say("       stack %s  address now %s  linked phones %u  TX subscribers %u", BLE.getStackName(), BLE.getAddress().toString().c_str(), (unsigned)server.getConnectedCount(),
        (unsigned)chTx.getSubscribedCount());
    for (const BLEConnInfo& c : server.getConnections()) sayConn("LINKED", c);
    bonds();
  }
  mem("now"); store("now");
}
static void key(char k) {
  switch (k) {
    case '?': help(); break;
    case 'i': state(); break;
    case 'm': mem("now"); break;
    case 'b': keep.autoStart = 1; bleStart(); break;
    case 'e':
      if (!bleUp) { say("Bluetooth is not started."); break; }
      mem("before stopping Bluetooth"); bleStop(); keep.autoStart = 0; delay(300);
      mem("Bluetooth stopped"); say("To start it again: b."); break;
    case 'A': advAlways = !advAlways; say("Advertising while the owner is linked: %s", advAlways ? "ON (for the two-phone test; a toy does not do this)" : "off, as the profile has it"); if (bleUp) advApply(); break;
    case 'W': wakeAt = millis(); say("WAKE (pretended)"); if (bleUp) advApply(true); break;
    case 'v': advSlow = !advSlow; say("Advertising: %s", advSlow ? "held at 1022.5 ms" : "following the table"); if (bleUp) advApply(); break;
    case 'o':
      if (!bleUp) { say("Start Bluetooth first (b)."); break; }
      if (!ownerSet) { say("There is no owner."); break; }
      for (const BLEConnInfo& c : server.getConnections()) if (isOwner(c)) askDrop(c.getHandle());
      for (auto& a : BLE.getSecurity().getBondedDevices()) if (memcmp(ownerAddr, a.data(), 6) == 0) { BTStatus st = BLE.getSecurity().deleteBond(a); say("OWNER's bond deleted (%s)", st.toString()); }
      ownerSet = false; benchStore.remove("owner6"); infoSet(); advApply();
      say("OWNER removed. The phone still holds its half: Settings, Bluetooth, forget \"Companion bench\".");
      break;
    case 'l': if (bleUp) bonds(); else say("Start Bluetooth first (b)."); break;
    case 'x':
      if (!bleUp) { say("Start Bluetooth first (b)."); break; }
      { store("before deleting bonds"); BTStatus st = BLE.getSecurity().deleteAllBonds(); ownerSet = false; benchStore.remove("owner6"); infoSet(); advApply(); say("ALL BONDS and the owner deleted (%s). On each phone: Settings, Bluetooth, forget \"Companion bench\".", st.toString()); store("after deleting bonds"); }
      break;
    case 'k': if (bleUp) for (const BLEConnInfo& c : server.getConnections()) { BTStatus st = askDrop(c.getHandle()); say("DROPPING handle %u (%s)", (unsigned)c.getHandle(), st.toString()); } break;
    case 'c': if (bleUp) linkTiming(true); break;
    case 'C': if (bleUp) linkTiming(false); break;
    case 'p':
      if (!bleUp) { say("Start Bluetooth first (b)."); break; }
      if (ownerSet) { say("PAIRING MODE stays closed: there is an owner. Remove it first (o). A second phone is never added."); break; }
      if (pr.lockedUntil && (long)(pr.lockedUntil - millis()) > 0) { say("PAIRING MODE stays closed: three attempts failed. %ld s to go.", (long)(pr.lockedUntil - millis()) / 1000); break; }
      { uint32_t now = millis(); uint8_t why; PR_LOCK(); why = prOpen(pr, ownerSet, now); policySet(); PR_UNLOCK();
        if (why) { say("PAIRING MODE stays closed (reason %u).", (unsigned)why); break; } }
      pairPolicy(); infoSet(); advApply(true);
      say("PAIRING MODE open for two minutes: a phone may pair with the code.");
      break;
    case 'h': if (bleUp) sleepHint(); break;
    case 'n': if (bleUp) burst(); break;
    case 's': napTest(); break;
    case 'S': {
      static unsigned long armedAt = 0;
      if (!bleUp) { say("The live-radio nap needs Bluetooth started. For a nap with it off, press s."); break; }
      if (!armedAt || millis() - armedAt > 10000UL) {
        armedAt = millis() ? millis() : 1;
        say("LIVE-RADIO NAP is a stress case, NOT what a toy does: light sleep with Bluetooth left running. In bench 3.2 it restarted the board (test 16), and Espressif's documentation says Bluetooth must be stopped first. Run it only when asked to: press S again within 10 s. The orderly nap is key s.");
        break;
      }
      armedAt = 0; napLive(); break;
    }
    case 'w': wifiTest(); break;
    case 'f':
      frameOn = !frameOn;
      if (frameOn && !fbuf) fbuf = (uint16_t*)ps_malloc(240 * 240 * 2);
      if (frameOn && !fbuf) { frameOn = false; say("No memory for the stand-in picture."); break; }
      fNext = millis(); fWinAt = millis(); fN = 0; fSumUs = 0; fMaxUs = 0; fLateMaxMs = 0;
      say("Stand-in pictures %s", frameOn ? "on: a line every 10 s" : "off"); break;
    case 'r': keep.privateAddr = !keep.privateAddr; restartWith(keep.privateAddr ? "Address: private." : "Address: public."); break;
    case 't': keep.txPlain = !keep.txPlain; restartWith(keep.txPlain ? "TX: plain." : "TX: as proposed."); break;
    case 'y': keep.stackPolicy = !keep.stackPolicy; restartWith(keep.stackPolicy ? "Stack policy: ON." : "Stack policy: off (as bench 3.3)."); break;
    case 'R': restartWith("As asked."); break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  keptIntact = keep.magic == KEEP_MAGIC;
  if (!keptIntact) { keep.magic = KEEP_MAGIC; keep.privateAddr = 1; keep.txPlain = 0; keep.autoStart = 0; keep.stackPolicy = 1; }
  benchStore.begin("blebench", false);               // this sketch's own settings. It never opens the Companion's ("world")
  ownerSet = benchStore.getBytes("owner6", ownerAddr, 6) == 6;
  if (benchStore.isKey("owner")) benchStore.remove("owner");        // (bench 3 and 3.1 kept it as text)
  loopTaskH = xTaskGetCurrentTaskHandle();
  help();
  runId = (uint16_t)esp_random();
  say("Started. Run %04X. Reset reason %d. Built with ESP32 core %s.", (unsigned)runId, (int)esp_reset_reason(), ESP_ARDUINO_VERSION_STR);
  sayStart();
  sayTrail();
  mem("at start, Bluetooth off");
  store("at start");
  if (keep.autoStart) bleStart(); else say("Bluetooth is OFF. Press b to start it.");
}

void loop() {
  while (Serial.available()) { int k = Serial.read(); if (k > ' ') key((char)k); }
  if (pkReady) {                                    // the six digits: shown here, once, and nowhere else
    uint32_t code = pkCode, gen = pkGen; bool live = false;
    for (auto& L : links) if (L.used && L.gen == gen) live = true;
    pkCode = 0; pkReady = false;
    if (live && pr.open && millis() - pkAt < 30000UL)
      Serial.printf("[%9lu ms] PASSKEY  >>>  %06lu  <<<   type this on the phone. (Shown here only: leave this line out of anything that is shared.)\n", (unsigned long)millis(), (unsigned long)code);
    else say("PASSKEY not shown: its attempt was already over.");
  }
  drainEvents();                                    // what the stack's callbacks noted
  while (wroteOut != wroteIn) { rxFrame(wrote[wroteOut]); wroteOut = (uint8_t)((wroteOut + 1) % 8); }   // frames written to RX
  if (enrollWanted) {                               // a phone just paired with the code: it is the owner from now on
    enrollWanted = false; benchStore.putBytes("owner6", ownerAddr, 6); infoSet();
    say("OWNER enrolled and stored."); hostStack("after enrollment");
  }
  if (infoWanted) { infoWanted = false; if (bleUp) infoSet(); }
  pairPolicy();                                     // the stack is told whenever pairing mode opens or closes
  if (bleUp) {
    unsigned long now = millis();
    if (pr.open && now - pr.openedAt > PR_WINDOW_MS) {
      uint16_t voided[3]; int nv = 0;
      PR_LOCK();
      prClose(pr);
      for (auto& L : links) if (L.used && nv < 3 && (prVoid(L.chal) & PR_DROP)) voided[nv++] = L.h;   // a code still unanswered is void from this step on
      policySet();
      PR_UNLOCK();
      pkReady = false; pkCode = 0;
      pairPolicy(); infoSet(); say("PAIRING MODE closed: two minutes are up.");
      for (int i = 0; i < nv; i++) {
        say("PAIRING ATTEMPT VOID on handle %u: pairing mode closed with its code unanswered. The link is dropped; that attempt can no longer make an owner.", (unsigned)voided[i]);
        askDrop(voided[i]);
      }
    }
    for (const BLEConnInfo& c : server.getConnections()) {           // the deadlines of section 9
      Link* L = linkOf(c.getHandle()); if (!L || L->session) continue;
      if (!trusted(c) && !pr.open && now - L->connAt > 5000UL) { L->connAt = now; dropNow(c.getHandle(), "not protected within 5 seconds, and pairing mode is closed"); }
      else if (isOwner(c)) {                                         // 15 seconds for hello, counted from when the link became protected:
        if (!L->protAt) L->protAt = now ? now : 1;                   // a slow hand typing the code takes nothing from them
        else if (now - L->protAt > 15000UL) { L->protAt = now; dropNow(c.getHandle(), "no hello within 15 seconds of the link being protected"); }
      }
    }
    static unsigned long advAt = 0;
    if (now - advAt > 500) { advAt = now; advApply(); }
    if (ownerCheckWanted && server.getConnectedCount() == 0) {       // after every pairing attempt and every disconnect: is the owner's bond still there? (H5)
      ownerCheckWanted = false;
      if (ownerSet) say(ownerBondThere() ? "OWNER's bond is still in the store." : "BLOCKER (H5): THE OWNER's BOND IS GONE from the stack's store, and nobody removed it at the board.");
    }
  }
  if (dropConn != 0xFFFF) {                         // a link the callbacks asked to be dropped, and a bond that is not to be kept
    uint16_t h = dropConn; dropConn = 0xFFFF;
    if (bleUp) { BTStatus st = askDrop(h); say("DROPPED handle %u (%s)", (unsigned)h, st.toString()); }
    if (dropBond) { dropBond = false; BTStatus st = BLE.getSecurity().deleteBond(dropAddr); say("BOND for %s deleted (%s)", dropAddr.toString().c_str(), st.toString()); }
  }
  if (nvsAfterPair) { nvsAfterPair = false; nvsAfterAt = millis() + 1500; }
  if (nvsAfterAt && millis() > nvsAfterAt) {
    nvsAfterAt = 0;
    size_t now = nvsUsed();
    say("STORE after pairing: entries used %u (were %u when it connected): this pairing took %d", (unsigned)now, (unsigned)nvsUsedBeforePair, (int)now - (int)nvsUsedBeforePair);
    bonds();
  }
  if (frameOn) frameStep(); else delay(5);
}
