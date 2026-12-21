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
// What it does NOT do: it speaks none of the proposed message protocol (no frames, no "hello"). The service
// and characteristic numbers are the proposed ones so the app's first experiments have something to find,
// but whatever is written to RX simply comes back on TX. The contract is still under review.
// bench 2 (Dec 21): adds the Gate value and pairing mode from integration/M2_PROFILE.md, and refuses to keep a
// bond that was not made with the passkey.
//
// What it leaves alone: the creature's saved progress and diary (settings namespace "world"), the storage
// area, and the saved WiFi network. It writes nothing of its own to the settings store; the Bluetooth stack
// stores bonds there, and key x deletes them again.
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

#define BENCH_VERSION "bench 2"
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
struct Keep { uint32_t magic; uint8_t privateAddr, txPlain, autoStart; };
RTC_NOINIT_ATTR static Keep keep;
#define KEEP_MAGIC 0xB1E0BE7CUL

static BLEServer server;
static BLECharacteristic chInfo, chRx, chTx, chGate;
static volatile bool pairingOpen = true;   // "pairing mode": while closed, the bench refuses every new pairing (key p)
static volatile uint16_t dropConn = 0xFFFF; static volatile bool dropBond = false; static BTAddress dropAddr;   // work for loop(), asked for by the stack's callbacks
static uint16_t runId = 0;                 // a random label for this start, to match these lines with the phone's log
static bool bleUp = false, advOn = false, advSlow = false;
static bool gateOn = true;           // send on TX only to phones that paired with the passkey
static bool beatOn = false;          // a counter on TX every two seconds
static bool frameOn = false;         // the stand-in for drawing a picture every 33 ms
static volatile uint16_t echoConn = 0xFFFF;
static uint8_t echoBuf[600]; static volatile size_t echoLen = 0;
static volatile bool nvsAfterPair = false; static unsigned long nvsAfterAt = 0;
static size_t nvsUsedBeforePair = 0;
static uint32_t beatN = 0; static unsigned long beatAt = 0;

// ---------- printing ----------
static void say(const char* fmt, ...) {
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
static void sayConn(const char* what, const BLEConnInfo& c) {
  unsigned iv = (unsigned)c.getInterval() * 125u;                   // the interval comes in 1.25 ms steps (whole numbers only here: this
                                                                    // runs on the Bluetooth stack's own small task)
  say("%s  handle %u  address %s  identity %s  packet size (MTU) %u  encrypted %d  passkey-paired %d  bonded %d  interval %u.%02u ms  latency %u  timeout %u ms  signal %d dBm",
      what, (unsigned)c.getHandle(), c.getAddress().toString().c_str(), c.getIdAddress().toString().c_str(), (unsigned)c.getMTU(),
      (int)c.isEncrypted(), (int)c.isAuthenticated(), (int)c.isBonded(), iv / 100u, iv % 100u, (unsigned)c.getLatency(),
      (unsigned)c.getSupervisionTimeout() * 10u, (int)c.getRSSI());
}
static bool trusted(const BLEConnInfo& c) { return c.isEncrypted() && c.isAuthenticated(); }

// ---------- Bluetooth ----------
static void advStart() {
  BLEAdvertising adv = BLE.getAdvertising();
  if (advSlow) adv.setInterval(1023, 1023); else adv.setInterval(153, 153);   // near two of the intervals Apple asks accessories to use
                                                                              // (1022.5 and 152.5 ms; this call takes whole milliseconds)
  BTStatus st = adv.start();
  advOn = (bool)st;
  say("ADVERTISING %s, every %s  (%s)", advOn ? "on" : "FAILED", advSlow ? "about 1022 ms" : "about 152 ms", st.toString());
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
  sec.onPassKeyDisplay([](const BLEConnInfo& c, uint32_t key) {
    if (!pairingOpen) {                                             // nobody opened pairing on the toy: the code is not shown and the link is dropped
      say("PAIRING REFUSED: pairing mode is closed (p opens it). Dropping handle %u.", (unsigned)c.getHandle());
      dropConn = c.getHandle();
      return;
    }
    say("PASSKEY  >>>  %06lu  <<<   type this on the phone (for %s)", (unsigned long)key, c.getAddress().toString().c_str());
  });
  sec.onAuthenticationComplete([](const BLEConnInfo& c, bool ok) {
    sayConn(ok ? "SECURED" : "PAIRING FAILED", c);
    if (ok && !c.isAuthenticated()) {                               // encrypted, but not by a passkey ("Just Works"): such a bond is not kept
      say("NOT A PASSKEY BOND: deleting it and dropping handle %u.", (unsigned)c.getHandle());
      dropAddr = c.getIdAddress(); dropBond = true; dropConn = c.getHandle();
      return;
    }
    if (ok) nvsAfterPair = true;
  });
  sec.onBondStoreOverflow([](const BTAddress& oldest) {
    say("BOND STORE FULL: the oldest bond (%s) is about to be dropped", oldest.toString().c_str());
  });

  server = BLE.createServer();
  server.onConnect([](BLEServer&, const BLEConnInfo& c) { nvsUsedBeforePair = nvsUsed(); sayConn("CONNECTED", c); });
  server.onDisconnect([](BLEServer&, const BLEConnInfo& c, uint8_t reason) {
    say("DISCONNECTED  handle %u  address %s  reason 0x%02X", (unsigned)c.getHandle(), c.getAddress().toString().c_str(), (unsigned)reason);
  });
  server.onMtuChanged([](BLEServer&, const BLEConnInfo& c, uint16_t mtu) { say("PACKET SIZE (MTU) now %u for handle %u", (unsigned)mtu, (unsigned)c.getHandle()); });
  server.onConnParamsUpdate([](BLEServer&, const BLEConnInfo& c) { sayConn("LINK TIMING changed", c); });
  server.onIdentity([](BLEServer&, const BLEConnInfo& c) { sayConn("RECOGNISED a bonded phone", c); });
  server.advertiseOnDisconnect(true);

  BLEService svc = server.createService(SVC_UUID);
  // Info: 16 bytes anyone may read (the proposed layout). Unit zeros, firmware 0.0.0: this is not a Companion.
  static const uint8_t info[16] = { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0x00, 0x10, 0, 0 };
  chInfo = svc.createCharacteristic(INFO_UUID, BLEProperty::Read, BLEPermission::ReadOpen);
  chInfo.setValue(info, sizeof(info));
  // RX: only a phone that paired with the passkey may write
  chRx = svc.createCharacteristic(RX_UUID, BLEProperty::Write | BLEProperty::WriteNR, BLEPermission::WriteAuthenticated);
  chRx.onWrite([](BLECharacteristic& chr, const BLEConnInfo& c) {
    size_t n = 0; const uint8_t* d = chr.getValue(&n);
    char hex[3 * 16 + 1] = ""; for (size_t i = 0; i < n && i < 16; i++) snprintf(hex + i * 3, 4, "%02X ", d[i]);
    say("RX write  handle %u  %u bytes  passkey-paired %d  first bytes: %s", (unsigned)c.getHandle(), (unsigned)n, (int)c.isAuthenticated(), hex);
    if (d && n && n <= sizeof(echoBuf) && echoLen == 0) { memcpy(echoBuf, d, n); echoConn = c.getHandle(); echoLen = n; }   // sent back from loop()
  });
  // TX. Two ways to declare it, to find out what the stack enforces by itself (key t switches and restarts):
  //   as proposed: notify, plus a read that demands a passkey pairing;
  //   plain: notify only, no permission (what the library's own notes suggest for a notify-only value).
  if (keep.txPlain) chTx = svc.createCharacteristic(TX_UUID, BLEProperty::Notify, BLEPermission::None);
  else chTx = svc.createCharacteristic(TX_UUID, BLEProperty::Notify | BLEProperty::Read, BLEPermission::ReadAuthenticated);
  chTx.setValue((uint32_t)0);
  chTx.onSubscribe([](BLECharacteristic&, const BLEConnInfo& c, uint16_t v) {
    say("TX %s  handle %u  encrypted %d  passkey-paired %d  bonded %d%s", v ? "SUBSCRIBED" : "unsubscribed", (unsigned)c.getHandle(),
        (int)c.isEncrypted(), (int)c.isAuthenticated(), (int)c.isBonded(), (v && !trusted(c)) ? "   <-- a phone that has NOT paired was allowed to subscribe" : "");
  });
  say("TX declared %s", keep.txPlain ? "plain (notify only, no permission)" : "as proposed (notify + read that demands a passkey pairing)");
  // Gate (M2 profile): two bytes, readable only over a passkey-paired link. A phone that has not paired gets
  // "insufficient authentication", which is what makes iOS ask for the code.
  static const uint8_t gate[2] = { 1, 0 };
  chGate = svc.createCharacteristic(GATE_UUID, BLEProperty::Read, BLEPermission::ReadAuthenticated);
  chGate.setValue(gate, sizeof(gate));
  chGate.onRead([](BLECharacteristic&, const BLEConnInfo& c) {
    say("GATE read  handle %u  encrypted %d  passkey-paired %d  bonded %d", (unsigned)c.getHandle(), (int)c.isEncrypted(), (int)c.isAuthenticated(), (int)c.isBonded());
  });

  st = server.start();
  if (!st) { say("THE SERVICE DID NOT START: %s", st.toString()); return; }
  bleUp = true;
  BLE.getAdvertising().addServiceUUID(SVC_UUID);
  advStart();
  mem("Bluetooth on, advertising");
  store("with Bluetooth on");
}
// Send on TX. With the gate on: only to subscribers that paired with the passkey, one by one.
// With it off: to every subscriber, so the stack's own rules are the only ones in play.
static int txSend(const uint8_t* d, size_t n) {
  int sent = 0;
  if (!gateOn) { if (chTx.notify(d, n)) sent = (int)chTx.getSubscribedCount(); return sent; }
  for (const BLEConnInfo& c : server.getConnections())
    if (trusted(c) && chTx.isSubscribed(c.getHandle()) && chTx.notify(c.getHandle(), d, n)) sent++;
  return sent;
}
static void burst() {                              // 4,096 bytes (the proposed largest message) to the first paired subscriber
  for (const BLEConnInfo& c : server.getConnections()) {
    if (!trusted(c) || !chTx.isSubscribed(c.getHandle())) continue;
    size_t chunk = c.getMTU() > 3 ? (size_t)c.getMTU() - 3 : 20; if (chunk > 512) chunk = 512;
    static uint8_t buf[512]; for (size_t i = 0; i < sizeof(buf); i++) buf[i] = (uint8_t)i;
    size_t left = 4096; int packets = 0, retries = 0; unsigned long t0 = millis();
    while (left && millis() - t0 < 30000) {
      size_t n = left < chunk ? left : chunk;
      if (chTx.notify(c.getHandle(), buf, n)) { left -= n; packets++; } else { retries++; delay(5); }
    }
    unsigned long ms = millis() - t0;
    say("BURST to handle %u: %u of 4096 bytes in %lu ms, %d packets of up to %u bytes, %d waits%s", (unsigned)c.getHandle(), (unsigned)(4096 - left), ms, packets,
        (unsigned)chunk, retries, left ? "  (gave up after 30 s)" : "");
    return;
  }
  say("BURST: no phone that has paired and subscribed to TX.");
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

// ---------- the nap test ----------
// Twenty seconds of the firmware's kind of nap: light sleep, a timer wake every 250 ms, and nothing else.
static void napTest() {
  size_t before = bleUp ? server.getConnectedCount() : 0;
  say("NAP TEST: 20 s of light sleep in 250 ms pieces. Linked phones now: %u. The serial monitor may drop and come back.", (unsigned)before);
  Serial.flush(); delay(200);
  int64_t t0 = esp_timer_get_time(); int naps = 0, refused = 0, firstErr = 0;
  while (esp_timer_get_time() - t0 < 20000000LL) {
    esp_sleep_enable_timer_wakeup((uint64_t)NAP_POLL_MS * 1000ULL);
    int r = esp_light_sleep_start();
    if (r != 0) { refused++; if (!firstErr) firstErr = r; delay(NAP_POLL_MS); } else naps++;
  }
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  delay(1500);                                      // give the USB port time to come back before printing
  size_t after = bleUp ? server.getConnectedCount() : 0;
  say("NAP TEST over: %d naps taken, %d refused (first error %d). Linked phones before %u, after %u. Advertising %s.", naps, refused, firstErr,
      (unsigned)before, (unsigned)after, (bleUp && BLE.getAdvertising().isAdvertising()) ? "on" : "off");
  if (bleUp) for (const BLEConnInfo& c : server.getConnections()) sayConn("STILL LINKED", c);
  mem("after the nap test");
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
static void help() {
  Serial.println();
  Serial.println("Companion Bluetooth bench (" BENCH_VERSION "). DEVELOPMENT BOARDS ONLY. Keys:");
  Serial.println("  ?  this list                     i  everything about the state now");
  Serial.println("  b  start Bluetooth               e  stop Bluetooth (then R to start again)");
  Serial.println("  a  advertising on/off            v  advertising interval about 152 ms / 1022 ms");
  Serial.println("  p  pairing mode open/closed (closed: every new pairing is refused)");
  Serial.println("  l  list bonds                    x  delete all bonds");
  Serial.println("  k  drop every linked phone       c  ask for a slow link    C  ask for a fast link");
  Serial.println("  h  counter on TX every 2 s       n  send 4,096 bytes on TX (speed)");
  Serial.println("  g  gate: send only to phones that paired (on) / to any subscriber (off)");
  Serial.println("  s  nap test (20 s)               w  WiFi visit with a checked HTTPS request");
  Serial.println("  f  stand-in pictures on/off      m  memory now");
  Serial.println("  r  address private/public (restarts)    t  TX as proposed/plain (restarts)");
  Serial.println("  R  restart");
  Serial.println();
}
static void state() {
  say("STATE  %s  run %04X  pairing mode %s", BENCH_VERSION, (unsigned)runId, pairingOpen ? "open" : "closed");
  say("STATE  %s  Bluetooth %s  advertising %d (%s)  address %s  TX %s  gate %s  counter %s", BENCH_VERSION, bleUp ? "on" : "off", (int)advOn, advSlow ? "about 1022 ms" : "about 152 ms",
      keep.privateAddr ? "private" : "public", keep.txPlain ? "plain" : "as proposed", gateOn ? "on" : "OFF", beatOn ? "on" : "off");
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
      mem("before stopping Bluetooth"); BLE.end(false); bleUp = false; advOn = false; keep.autoStart = 0; delay(300);
      mem("Bluetooth stopped"); say("To start it again: R, then b."); break;
    case 'a':
      if (!bleUp) { say("Start Bluetooth first (b)."); break; }
      if (advOn) { BTStatus st = BLE.getAdvertising().stop(); advOn = false; say("ADVERTISING off (%s)", st.toString()); } else advStart();
      break;
    case 'v':
      advSlow = !advSlow;
      if (bleUp && advOn) { BLE.getAdvertising().stop(); advStart(); } else say("Advertising interval will be %s.", advSlow ? "about 1022 ms" : "about 152 ms");
      break;
    case 'l': if (bleUp) bonds(); else say("Start Bluetooth first (b)."); break;
    case 'x':
      if (!bleUp) { say("Start Bluetooth first (b)."); break; }
      { store("before deleting bonds"); BTStatus st = BLE.getSecurity().deleteAllBonds(); say("ALL BONDS deleted (%s). On each phone: Settings, Bluetooth, forget \"Companion bench\".", st.toString()); store("after deleting bonds"); }
      break;
    case 'k': if (bleUp) for (const BLEConnInfo& c : server.getConnections()) { BTStatus st = server.disconnect(c.getHandle()); say("DROPPING handle %u (%s)", (unsigned)c.getHandle(), st.toString()); } break;
    case 'c': if (bleUp) linkTiming(true); break;
    case 'C': if (bleUp) linkTiming(false); break;
    case 'p': pairingOpen = !pairingOpen; say("PAIRING MODE %s", pairingOpen ? "open: a phone may pair with the code" : "closed: every new pairing is refused"); break;
    case 'h': beatOn = !beatOn; say("Counter on TX every 2 s: %s", beatOn ? "on" : "off"); break;
    case 'n': if (bleUp) burst(); break;
    case 'g': gateOn = !gateOn; say("GATE %s", gateOn ? "on: TX goes only to phones that paired with the passkey" : "OFF: TX goes to any subscriber. Only the stack's own rules protect it now."); break;
    case 's': napTest(); break;
    case 'w': wifiTest(); break;
    case 'f':
      frameOn = !frameOn;
      if (frameOn && !fbuf) fbuf = (uint16_t*)ps_malloc(240 * 240 * 2);
      if (frameOn && !fbuf) { frameOn = false; say("No memory for the stand-in picture."); break; }
      fNext = millis(); fWinAt = millis(); fN = 0; fSumUs = 0; fMaxUs = 0; fLateMaxMs = 0;
      say("Stand-in pictures %s", frameOn ? "on: a line every 10 s" : "off"); break;
    case 'r': keep.privateAddr = !keep.privateAddr; restartWith(keep.privateAddr ? "Address: private." : "Address: public."); break;
    case 't': keep.txPlain = !keep.txPlain; restartWith(keep.txPlain ? "TX: plain." : "TX: as proposed."); break;
    case 'R': restartWith("As asked."); break;
    default: break;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  if (keep.magic != KEEP_MAGIC) { keep.magic = KEEP_MAGIC; keep.privateAddr = 1; keep.txPlain = 0; keep.autoStart = 0; }
  help();
  runId = (uint16_t)esp_random();
  say("Started. Run %04X. Reset reason %d. Built with ESP32 core %s.", (unsigned)runId, (int)esp_reset_reason(), ESP_ARDUINO_VERSION_STR);
  mem("at start, Bluetooth off");
  store("at start");
  if (keep.autoStart) bleStart(); else say("Bluetooth is OFF. Press b to start it.");
}

void loop() {
  while (Serial.available()) { int k = Serial.read(); if (k > ' ') key((char)k); }
  if (echoLen) {                                    // what came in on RX goes back on TX, to the phone that sent it
    size_t n = echoLen; bool ok = false;
    BLEConnInfo c = server.getConnInfo(echoConn);
    if (c && (!gateOn || trusted(c))) ok = (bool)chTx.notify(echoConn, echoBuf, n);
    say("ECHO %u bytes to handle %u: %s", (unsigned)n, (unsigned)echoConn, ok ? "sent" : "not sent (not subscribed, or not paired)");
    echoLen = 0;
  }
  if (dropConn != 0xFFFF) {                         // a link the callbacks asked to be dropped, and a bond that is not to be kept
    uint16_t h = dropConn; dropConn = 0xFFFF;
    if (bleUp) { BTStatus st = server.disconnect(h); say("DROPPED handle %u (%s)", (unsigned)h, st.toString()); }
    if (dropBond) { dropBond = false; BTStatus st = BLE.getSecurity().deleteBond(dropAddr); say("BOND for %s deleted (%s)", dropAddr.toString().c_str(), st.toString()); }
  }
  if (nvsAfterPair) { nvsAfterPair = false; nvsAfterAt = millis() + 1500; }
  if (nvsAfterAt && millis() > nvsAfterAt) {
    nvsAfterAt = 0;
    size_t now = nvsUsed();
    say("STORE after pairing: entries used %u (were %u when it connected): this pairing took %d", (unsigned)now, (unsigned)nvsUsedBeforePair, (int)now - (int)nvsUsedBeforePair);
    bonds();
  }
  if (bleUp && beatOn && millis() - beatAt >= 2000) {
    beatAt = millis(); beatN++;
    int n = txSend((const uint8_t*)&beatN, sizeof(beatN));
    if (n) say("COUNTER %lu sent to %d phone(s)%s", (unsigned long)beatN, n, gateOn ? "" : "  (gate OFF)");
  }
  if (frameOn) frameStep(); else delay(5);
}
