// Checks for the meeting place, part C.
// Included by tests.cpp just above its list of groups, so everything tests.cpp defines can be used here.

// ---------- what goes to the internet, and when ----------
// Every request the toy makes is listed as "<ms since the trace began><letter>": S the relay's /sync, M its /meet,
// W the weather, G the place for a city, P the relay's rough place, U the update manifest, ? anything else.
// The time is that of the loop the request was made in, so a trace is the count, the order and the timing at once.
static char meetUrlLetter(const std::string& u) {
  auto ends = [&](const char* tail) { size_t n = strlen(tail); return u.size() >= n && u.compare(u.size() - n, n, tail) == 0; };
  if (ends("/sync")) return 'S';
  if (ends("/meet")) return 'M';
  if (ends("/where")) return 'P';
  if (u.find("api.open-meteo.com") != std::string::npos) return 'W';
  if (u.find("geocoding-api") != std::string::npos) return 'G';
  if (u.find("/ota/manifest.json") != std::string::npos) return 'U';
  return '?';
}
struct MeetTrace {
  size_t seen = 0; unsigned long t0 = 0; std::string text; int n = 0;
  void begin() { seen = sim::urls.size(); t0 = sim::ms; text.clear(); n = 0; }
  // Runs the toy for this long, a loop at a time, noting every request as it is made
  void go(unsigned long ms) {
    unsigned long end = sim::ms + ms;
    while (sim::ms < end && !halted) {
      unsigned long at = sim::ms - t0;
      run(1);
      for (; seen < sim::urls.size(); seen++) { char b[24]; snprintf(b, sizeof(b), "%s%lu%c", n ? " " : "", at, meetUrlLetter(sim::urls[seen])); text += b; n++; }
    }
  }
};
static int meetCount(const std::string& trace, char letter) { int n = 0; for (char c : trace) if (c == letter) n++; return n; }

// An hour with the meeting place never opened: awake on a desk the whole time, and left alone with two touches
// (so it naps and is woken twice). Measured on the sketch as it was before the meeting place was built.
static void meetHourAwake(MeetTrace& tr) {
  srand(4242);                                           // (its own dice, so the trace does not depend on where this check stands in the list)
  relayOn(); bootLive(12);
  noNaps = true;
  tr.begin(); tr.go(3600000UL);
}
static void meetHourNaps(MeetTrace& tr) {
  srand(4242);
  relayOn(); bootLive(12);
  tr.begin();
  tr.go(25UL * 60000UL); tap(60, 60);
  tr.go(20UL * 60000UL); tap(60, 60);
  tr.go(15UL * 60000UL);
}
static void t_meet_measure() {                           // MEET_MEASURE=1 ./run.sh "meet: measure" prints the two traces
  if (!getenv("MEET_MEASURE")) return;
  if (atoi(getenv("MEET_MEASURE")) == 2) { MeetTrace tr; meetHourNaps(tr); printf("NAPS %d: %s\n", tr.n, tr.text.c_str()); return; }
  MeetTrace tr; meetHourAwake(tr); printf("AWAKE %d: %s\n", tr.n, tr.text.c_str());
}

// ---------- a stand-in for the relay's /meet ----------
// The same protocol as docs/visits.md: form fields in, "ok" and one "m" line per other creature out.
struct MeetRelay {
  std::vector<std::string> here;                    // the "m ..." lines it answers with
  std::vector<std::string> bodies;                  // what each POST /meet said
  std::vector<unsigned long> at;                    // and when it arrived
  int status = 200;
  bool useRaw = false; std::string raw;             // useRaw: it answers exactly this instead
  int byes = 0;
  int count = 0;                                    // the "p" line on an ordinary sync (0: no line)
};
static MeetRelay g_meet;
static void meetRelayOn() {
  relayUrl = "https://relay.test";
  sim::relay = [](const std::string& url, const std::string& body, std::string& reply) {
    if (url == "https://relay.test/sync") {
      int r = g_relay.answer(body, reply);
      if (r == 200 && g_meet.count > 0) reply += "p " + std::to_string(g_meet.count) + "\n";
      return r;
    }
    if (url != "https://relay.test/meet") return 404;
    g_meet.bodies.push_back(body); g_meet.at.push_back(sim::ms);
    if (body.find("&bye=1") != std::string::npos) g_meet.byes++;
    if (g_meet.status != 200) { reply = "err no\n"; return g_meet.status; }
    if (g_meet.useRaw) { reply = g_meet.raw; return 200; }
    reply = "ok\n";
    for (auto& l : g_meet.here) reply += l + "\n";
    return 200;
  };
}
static int meetShown() { int n = 0; for (int i = 1; i <= MEET_MAX; i++) if (meetWho[i].used && meetWho[i].shown && !meetWho[i].leaving) n++; return n; }
static int meetSlot(const char* id) { for (int i = 1; i <= MEET_MAX; i++) if (meetWho[i].used && strcmp(meetWho[i].id, id) == 0) return i; return 0; }
static void meetKeepOpen() { lastTouchAt = millis(); uiUntil = millis() + MEET_IDLE_MS; }   // somebody is there (what a touch does to the clocks, without a tap that would do something)
static void meetStay(unsigned long ms) {                 // this long in the place, with somebody there the whole time
  unsigned long end = sim::ms + ms;
  while (sim::ms < end && !halted) { meetKeepOpen(); run(end - sim::ms < 1000 ? end - sim::ms : 1000); }
}
static bool meetRadioOff() { return !wifiBusy && !WiFi.on && netJob == 0 && !meetHeld && !netMeetJob; }
static void meetSomeoneThere(int n) { g_meet.count = n; netMeetHere = n; }   // what an ordinary sync's "p" line says
// A set-up toy at noon with the relay answering, three seconds after its start
static void meetBoot(float hour = 12) { meetRelayOn(); bootLive(hour); run(3000); }
// One look, answered with exactly this. True if the toy took it for an answer.
static bool meetAnswer(const std::string& raw) {
  g_meet.useRaw = true; g_meet.raw = raw;
  size_t n0 = g_meet.bodies.size();
  meetNextAt = millis();
  for (int i = 0; i < 40 && g_meet.bodies.size() == n0; i++) { meetKeepOpen(); run(100); }
  run(100);
  return g_meet.bodies.size() > n0 && netMeetN >= 0;
}
// The look that follows whatever is on its way now, with the relay's answer as it stands
static void meetNextLook() {
  size_t n0 = g_meet.bodies.size();
  meetNextAt = millis();
  for (int i = 0; i < 60 && g_meet.bodies.size() == n0; i++) { meetKeepOpen(); run(100); }
  run(100);
}

// ---------- the radio: when it asks, how often, and that it stops ----------
static void t_meet_pace() {
  meetBoot();
  run(70000);
  CHECK(g_meet.bodies.empty() && meetRadioOff(), "shut: nobody asks the relay who is there, and the radio is off between visits");
  enterMeet(millis());
  CHECK(ui == UI_MEET && meetOpen, "enterMeet opens the place");
  unsigned long t0 = sim::ms;
  meetStay(60000);
  int n = (int)g_meet.bodies.size();
  long lo = 1000000, hi = 0;
  for (size_t i = 1; i < g_meet.at.size(); i++) { long g = (long)(g_meet.at[i] - g_meet.at[i - 1]); lo = std::min(lo, g); hi = std::max(hi, g); }
  printf("    %d looks in a minute, %ld to %ld ms apart, the first after %lu ms\n", n, lo, hi, n ? g_meet.at[0] - t0 : 0UL);
  CHECK(n >= 13 && n <= 16, "open: a look about every four seconds");
  CHECK(lo >= (long)MEET_POLL_MS && hi <= (long)MEET_POLL_MS + 1100, "never sooner than MEET_POLL_MS after the one before, and at most one usual visit later");
  CHECK(n && g_meet.at[0] - t0 < 1500, "the first as soon as the WiFi is up");
  CHECK(wifiBusy && WiFi.on && sim::wifiConnected, "and the radio stays up between looks");
  CHECK(g_meet.byes == 0, "no goodbye while it is there");
  leaveMeet(millis());
  CHECK(ui == UI_WORLD && !meetOpen, "leaveMeet is back in the world");
  run(3000);
  CHECK(g_meet.byes == 1 && g_meet.bodies.back().find("&bye=1") != std::string::npos, "leaving: one goodbye, the last thing said");
  CHECK(meetRadioOff(), "then the radio goes off, as after any visit");
  size_t after = g_meet.bodies.size(), sync0 = sim::relayPosts.size();
  run(5 * 60000);
  CHECK(g_meet.bodies.size() == after, "and the relay is not asked again");
  int syncs = (int)(sim::relayPosts.size() - sync0);
  CHECK(syncs >= 4 && syncs <= 6, "the usual visit for waves goes on once a minute");
}

// Every way out says goodbye once and lets the radio go, also the ways that only change the screen
static void t_meet_exits() {
  meetBoot();
  auto in = [&]() { enterMeet(millis()); meetStay(6000); return ui == UI_MEET && wifiBusy && !g_meet.bodies.empty(); };
  auto out = [&](int byes) { run(3000); return !meetOpen && g_meet.byes == byes && meetRadioOff(); };
  CHECK(in(), "in");
  ui = UI_WORLD;                                         // a card's own way of closing (the cards' clock, a swipe down)
  CHECK(out(1), "the screen changed behind its back: goodbye said, radio off");
  CHECK(in(), "in again");
  pwrPress(150);
  CHECK(ui == UI_WORLD && out(2), "a PWR tap: the same");
  CHECK(in(), "in again");
  holdAt(120, 100, 1100);
  CHECK(ui == UI_MENU && out(3), "a long press opens the menu: the place is shut behind it");
  ui = UI_WORLD; run(200);
  CHECK(in(), "in again");
  swipe(150, 60, 150, 125, 200);
  CHECK(ui == UI_WORLD && out(4), "a swipe down: the same");
  CHECK(in(), "in again");
  tap(120, 36);
  CHECK(ui == UI_WORLD && out(5), "the sign with the arrow: home");
  // Left while a look is on its way: the goodbye waits for it, and still goes once
  enterMeet(millis());
  bool caught = false;
  try { for (int i = 0; i < 400 && !caught; i++) { meetKeepOpen(); loop(); caught = netJob == 1 && netMeetJob; if (!caught) netMirror(); } } catch (SimHalt&) { halted = true; }
  CHECK(caught && !meetOutBye, "(a look is on its way)");
  leaveMeet(millis());
  netMirror();
  CHECK(out(6), "left in the middle of a look: one goodbye after it");
  // Back in before the goodbye has gone: there is nothing to take back, and no goodbye is said
  CHECK(in(), "in again");
  leaveMeet(millis()); enterMeet(millis()); meetStay(6000);
  CHECK(ui == UI_MEET && g_meet.byes == 6 && wifiBusy, "out and straight back in: no goodbye, the looks go on");
  size_t n0 = g_meet.bodies.size(); meetStay(9000);
  CHECK(g_meet.bodies.size() >= n0 + 2, "(they do)");
  leaveMeet(millis());
  CHECK(out(7), "and out");
  // Opened by something that only set the screen: it is opened properly all the same
  ui = UI_MEET; uiUntil = millis() + 60000; lastTouchAt = millis(); n0 = g_meet.bodies.size(); meetStay(6000);
  CHECK(meetOpen && g_meet.bodies.size() > n0, "the screen set without enterMeet: it opens and looks");
  leaveMeet(millis());
  CHECK(out(8), "and out");
}

// The usual visits keep their schedule while the place is open for ten minutes, and afterwards
static void t_meet_ordinary() {
  srand(4242);
  meetRelayOn(); bootLive(12); noNaps = true;
  MeetTrace tr; tr.begin();
  tr.go(15UL * 60000UL);
  enterMeet(millis());
  unsigned long in = sim::ms - tr.t0;
  for (int i = 0; i < 20; i++) { meetKeepOpen(); tr.go(30000); }
  CHECK(ui == UI_MEET, "in use for ten minutes, it is still open");
  // The update check, when it falls due while the place is open, gets its turn between two looks
  sim::otaManifest = manifest("0.0.1"); otaNextCheckAt = millis(); fetchNow = true;
  meetKeepOpen(); tr.go(4000);
  CHECK(said("Up to date: this is v") && ui == UI_MEET, "the update check is made while the place is open");
  leaveMeet(millis());
  unsigned long out = sim::ms - tr.t0;
  tr.go(10UL * 60000UL);
  std::vector<long> S, W, M; int other = 0;
  { const char* p = tr.text.c_str();
    while (*p) { char* e; long t = strtol(p, &e, 10); char c = *e; (c == 'S' ? S : c == 'W' ? W : c == 'M' ? M : S).push_back(t); if (c != 'S' && c != 'W' && c != 'M' && c != 'U') other++; if (c == 'U') S.pop_back(); p = e + 1; while (*p == ' ') p++; } }
  // The quick visits for waves: one a minute, each a minute after the one before came back (so a look that
  // was on its way can hold one up by a second, never more)
  long gLo = 1000000, gHi = 0; int inside = 0;
  for (size_t i = 1; i < S.size(); i++) {
    bool twice = false; for (long w : W) if (w == S[i] || w == S[i - 1]) twice = true;   // (the 20-minute visit carries a sync of its own)
    if (S[i] > (long)in && S[i] <= (long)out) inside++;
    if (twice) continue;
    long g = S[i] - S[i - 1]; gLo = std::min(gLo, g); gHi = std::max(gHi, g);
  }
  printf("    %zu syncs, %ld to %ld ms apart (%d of them while the place was open); weather at", S.size(), gLo, gHi, inside);
  for (long w : W) printf(" %ld", w);
  printf("; %zu looks\n", M.size());
  CHECK(inside >= 9 && inside <= 11, "while it is open: still a visit for waves every minute");
  CHECK(gLo >= 60000 && gHi <= 62200, "each about a minute after the one before, open or shut");
  CHECK(W.size() == 2 && W[0] >= 1200000 && W[0] <= 1202000, "the 20-minute visit (clock, weather, update check) is made when it falls due, the place open or not");
  CHECK(W.size() == 2 && W[1] > (long)out - 5000 && W[1] <= (long)out, "(and the one asked for by hand)");
  CHECK(other == 0, "nothing else is asked of anyone");
  bool allInside = true; for (long m : M) if (m < (long)in || m > (long)out + 3000) allInside = false;
  CHECK(allInside && M.size() > 120 && M.size() < 156, "looks into the place only while it is open, about one every four seconds less the time the visits take");
  CHECK(meetRadioOff() || netFriendsOnly || wifiBusy, "(nothing left hanging)");
  CHECK(friendFails == 0 && netFails == 0, "and none of it counted as a failure of anything");
}

// What is said to the relay is what the contract says, and nothing else
static void t_meet_body() {
  meetBoot();
  enterMeet(millis()); meetWho[0].tx = 77;
  meetStay(3000);
  CHECK(friendKey[0] && !g_meet.bodies.empty(), "(it has a key, and has looked)");
  auto body = [&](int x, int e, int n, bool bye) { return std::string("unit=") + unitId + "&key=" + friendKey + "&x=" + std::to_string(x) + "&e=" + std::to_string(e) + "&n=" + std::to_string(n) + (bye ? "&bye=1" : ""); };
  int n0 = meetN;
  if (!g_meet.bodies.empty()) printf("    %s\n", g_meet.bodies[0].c_str());
  CHECK(!g_meet.bodies.empty() && g_meet.bodies[0] == body(77, MK_WAVE, n0, false), "unit, key, where it stands, the last thing it did and how many: nothing more");
  CHECK(sim::checkedUrls.back() == "https://relay.test/meet", "over a connection whose certificate is checked");
  // A button: it does it at once, the count goes up by one, and the relay hears within about a second
  meetStay(2500);
  size_t k = g_meet.bodies.size(); unsigned long t = sim::ms;
  tap(98, 160);
  CHECK(meetE == MK_HEART && meetN == (uint8_t)(n0 + 1) && meetWho[0].emote == MK_HEART && meetWho[0].emoteUntil > millis(), "the heart button: its own creature does it at once");
  int hearts = 0; for (auto& f : fx) if (f.on && f.kind == FX_HEART) hearts++;
  CHECK(hearts >= 3, "with hearts on its own glass");
  meetStay(2200);
  CHECK(g_meet.bodies.size() > k && g_meet.bodies[k] == body(77, MK_HEART, n0 + 1, false) && g_meet.at[k] - t <= 2200, "and the relay is told within about a second (plus the request itself)");
  if (g_meet.bodies.size() > k) printf("    told %lu ms after the tap\n", g_meet.at[k] - t);
  // Tapped again and again: every tap plays here, the count keeps up, and the relay is not asked more than once a second
  k = g_meet.bodies.size(); t = sim::ms;
  for (int i = 0; i < 10; i++) { tap(54, 160); run(100); }
  meetStay(1500);
  int asked = (int)(g_meet.bodies.size() - k); long span = (long)(sim::ms - t);
  CHECK(meetN == (uint8_t)(n0 + 11) && meetE == MK_WAVE, "ten quick waves: the count is eleven up");
  CHECK(asked >= 2 && asked <= span / (long)MEET_FAST_MS + 1, "and the relay was asked at most once a second meanwhile");
  CHECK(g_meet.bodies.back() == body(77, MK_WAVE, n0 + 11, false), "the last look carries the last of them");
  // The other two buttons
  tap(142, 160); CHECK(meetE == MK_FART && meetWho[0].shutUntil > millis(), "the fart button");
  run(600);
  tap(186, 160); CHECK(meetE == MK_SONG && meetWho[0].danceUntil > millis(), "the song button: it dances");
  CHECK(meetN == (uint8_t)(n0 + 13), "each one counted once");
  // Walking: where the ground is tapped, kept on the glass, and told to the relay
  meetStay(2500); k = g_meet.bodies.size();
  tap(170, 110); meetStay(2500);
  CHECK(meetWho[0].tx == 170 && g_meet.bodies.back() == body(170, MK_SONG, n0 + 13, false), "a tap on the ground: it walks there, and that is where the relay hears it stands");
  CHECK(fabsf(meetWho[0].x - 170) < 1, "(and it gets there)");
  tap(24, 112); meetStay(2500);
  CHECK(meetWho[0].tx == MEET_X_MIN && g_meet.bodies.back() == body(MEET_X_MIN, MK_SONG, n0 + 13, false), "a tap at the very edge: as far as it can stand and still be whole");
  // The counter wraps at 255
  meetN = 255; tap(54, 160); meetStay(2500);
  CHECK(meetN == 0 && g_meet.bodies.back() == body(MEET_X_MIN, MK_WAVE, 0, false), "after 255 the count is 0 again");
  leaveMeet(millis()); run(3000);
  CHECK(g_meet.bodies.back() == body(MEET_X_MIN, MK_WAVE, 0, true), "the goodbye is the same with bye=1");
  bool clean = true;
  for (auto& b : g_meet.bodies) { for (char c : b) if (!(isalnum((unsigned char)c) || c == '=' || c == '&')) clean = false; if (std::count(b.begin(), b.end(), '&') > 5) clean = false; }
  CHECK(clean, "nothing in any of them but those fields: letters, digits, = and &");
}

// The relay's answer: read, brought into range, and harmless whatever it is
static void t_meet_parse() {
  meetBoot();
  enterMeet(millis()); meetStay(3000);
  CHECK(meetAnswer("ok\nm BBBBBB 3 1 2 100 1 7 3\n") && netMeetN == 1, "one line, one creature");
  { const MeetGuest& g = netMeet[0];
    CHECK(strcmp(g.id, "BBBBBB") == 0 && g.pet == 3 && g.pal == 1 && g.hat == 2 && g.x == 100 && g.emote == 1 && g.n == 7 && g.age == 3, "id, kind, colors, hat, place, thing, count, age: each where the contract puts it"); }
  CHECK(meetAnswer("ok\r\nm  CCCCCC   2 0 0 0 0 0 0   \r\nm ABCDEFG 0 0 0 0 0 0 0 and more to come\n") && netMeetN == 2 && strcmp(netMeet[1].id, "ABCDEFG") == 0, "blanks, line endings and fields added later do not put it off");
  CHECK(meetAnswer("ok\nm CCCCCC 99 99 99 999 99 999 99999\n") && netMeetN == 1, "values far out of range are still a line");
  { const MeetGuest& g = netMeet[0];
    CHECK(g.pet == 99 % PK_COUNT && g.pal == 99 % PAL_COUNT && g.hat == HAT_NONE && g.x == 239 && g.emote == MK_WAVE && g.n == (999 & 255) && g.age == 65535, "and each is brought into range: a kind and colors that exist, no hat, the edge of the canvas, a wave");
    CHECK((!meetSlot("CCCCCC") || meetWho[meetSlot("CCCCCC")].leaving) && meetShown() == 0, "one last heard from 18 hours ago is not there (it was, a look ago: it is on its way out)"); }
  CHECK(meetAnswer("ok\nm CCCCCC 99 99 99 999 99 999 0\n") && meetSlot("CCCCCC") && meetWho[meetSlot("CCCCCC")].tx == MEET_X_MAX, "one that is: on the glass it stands no further out than a creature can");
  CHECK(meetAnswer("ok\nm CCCCCC 1 1 1 0 0 0 0\n") && meetWho[meetSlot("CCCCCC")].tx == MEET_X_MIN, "to either side");
  CHECK(meetAnswer("ok\nm DDDDDD 123456789012345678901234567890 1 1 50 1 1 1\n") && netMeetN == 1 && netMeet[0].pet == 99999 % PK_COUNT && netMeet[0].x == 50, "thirty digits where a small number belongs: no overflow");
  CHECK(meetAnswer("ok\nm\nm \nm BBBBBB\nm BBBBBB 1 2\nmm BBBBBB 1 1 1 1 1 1 1\nx y z\n\n\nm TOOLONG8 1 1 1 1 1 1 1\nm BBBBBB -1 1 1 1 1 1 1\nm BBBBBB a b c d e f g\nm BB;BBB 1 1 1 1 1 1 1\nM BBBBBB 1 1 1 1 1 1 1\nm BBBBBB 1 1 1 1 1 1\n") && netMeetN == 0,
        "lines that are not what the contract says are passed over, every one");
  CHECK(meetLink == MEET_LINK_OK && meetShown() == 0, "(the relay answered, and nobody is there)");
  { std::string many = "ok\n"; for (int i = 0; i < 9; i++) many += "m AAAAA" + std::to_string(i) + " " + std::to_string(i % 4) + " 1 1 " + std::to_string(40 + i * 18) + " 0 1 0\n";
    CHECK(meetAnswer(many) && netMeetN == MEET_MAX && strcmp(netMeet[0].id, "AAAAA0") == 0 && strcmp(netMeet[5].id, "AAAAA5") == 0, "nine lines: the first six are taken");
    CHECK(meetShown() == MEET_MAX, "and six are shown"); }
  CHECK(meetAnswer(std::string("ok\nm ") + unitId + " 1 1 1 1 1 1 1\nm BBBBBB 1 1 1 60 1 1 1\nm BBBBBB 2 2 2 90 2 2 2\n") && netMeetN == 1 && netMeet[0].x == 60, "its own line and a line for somebody already listed are not guests");
  { std::string wide = "ok\nm BBBBBB 1 1 1 60 1 1 1 " + std::string(300, '7') + "\nm CCCCCC 1 1 1 90 1 1 1\n";
    CHECK(meetAnswer(wide) && netMeetN == 1 && strcmp(netMeet[0].id, "CCCCCC") == 0, "a line far longer than any real one is passed over, and the next one is read"); }
  { std::string nul = std::string("ok\nm BBBBBB 1 1", 15) + std::string(1, '\0') + " 1 60 1 1 1\nm CCCCCC 1 1 1 90 1 1 1\n";
    CHECK(meetAnswer(nul) && netMeetN == 1 && strcmp(netMeet[0].id, "CCCCCC") == 0, "a zero byte in the middle: the line it is in is passed over"); }
  { std::string edge = "ok\n"; while (edge.size() < MEET_REPLY_MAX - 26) edge += "x\n"; edge += "m BBBBBB 1 1 1 60 1 1 1\n";
    CHECK(edge.size() <= MEET_REPLY_MAX && meetAnswer(edge) && netMeetN == 1, "an answer just under the longest allowed is read to its end"); }
  long f0 = sentAll();
  { std::string huge = "ok\n"; for (int i = 0; i < 400; i++) huge += "m BBBBBB 1 1 1 60 1 1 1\n";
    CHECK(!meetAnswer(huge) && netMeetN == -1 && meetShown() == 0 && meetLink == MEET_LINK_NONE, "an answer far longer than the relay's can be is not read at all: nobody is shown"); }
  CHECK(!meetAnswer("") && netMeetN == -1, "an empty answer is no answer");
  CHECK(!meetAnswer("m BBBBBB 1 1 1 60 1 1 1\n") && netMeetN == -1, "nor is one that does not begin with ok");
  CHECK(!meetAnswer(std::string(900, '\xff')) && netMeetN == -1, "nor are 900 bytes of nothing at all");
  g_meet.useRaw = false; g_meet.status = 403; g_meet.here = { "m BBBBBB 1 1 1 60 1 1 1" };
  meetNextLook();
  CHECK(netMeetN == -1 && meetShown() == 0, "a refusal (wrong key) shows nobody");
  g_meet.status = 200; meetStay(20000);
  CHECK(netMeetN == 1 && meetShown() == 1 && meetLink == MEET_LINK_OK, "and when the relay answers again they are back");
  CHECK(!halted && sentAll() - f0 > 300 && ui == UI_MEET, "through all of that the picture kept moving");
  // The line reader on its own
  CHECK(meetParse("m ZZZZZZ 0 0 0 0 0 0 0") && strcmp(meetLine.id, "ZZZZZZ") == 0, "(meetParse: the smallest values)");
  CHECK(!meetParse("") && !meetParse("m") && !meetParse("m ") && !meetParse("f BBBBBB 1 1") && !meetParse("m 1 1 1 1 1 1 1"), "(meetParse: nothing, too little, another kind of line, no id)");
}

// A look that fails, a relay that is down, WiFi that goes away
static void t_meet_fail() {
  meetBoot();
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 1", "m DDDDDD 0 3 1 60 0 4 2" };
  enterMeet(millis()); meetStay(6000);
  CHECK(meetShown() == 2 && meetLink == MEET_LINK_OK, "two friends are there");
  g_meet.status = 500;
  size_t k = g_meet.bodies.size();
  meetNextLook();
  CHECK(netMeetN == -1 && meetShown() == 0 && meetLink == MEET_LINK_NONE, "the relay fails once: nobody is shown, and the picture says no connection");
  long f0 = sentAll(); unsigned long t0 = sim::ms; meetStay(2000);
  CHECK(sentAll() - f0 > 40 && ui == UI_MEET && !halted, "the place stays open and goes on drawing");
  meetStay(58000);
  std::vector<long> gaps; for (size_t i = k + 1; i < g_meet.at.size(); i++) gaps.push_back((long)(g_meet.at[i] - g_meet.at[i - 1]));
  printf("    looks while the relay is down:"); for (long g : gaps) printf(" %ld", g); printf(" ms apart\n");
  CHECK(gaps.size() >= 4 && gaps.size() <= 6 && gaps[0] >= 8000 && gaps[1] >= 12000 && gaps[2] >= 16000 && gaps.back() <= 17200, "a relay that is down is asked less often: after 8 seconds, 12, then every 16");
  (void)t0;
  CHECK(!meetSlot("BBBBBB") && !meetSlot("DDDDDD"), "(after a minute of that they are forgotten)");
  g_meet.here[0] = "m BBBBBB 3 1 3 150 2 2 1";
  g_meet.status = 200; meetStay(17000);
  CHECK(meetShown() == 2 && meetLink == MEET_LINK_OK, "the relay is back: so are they");
  { int b = meetSlot("BBBBBB"), d = meetSlot("DDDDDD");
    CHECK(b && d && meetWho[b].emoteUntil == 0 && meetWho[d].emoteUntil == 0 && meetWho[b].n == 2, "seen for the first time again: what they did while it was down is not played"); }
  // One look lost, and somebody did something in that time: they are hidden, then back, and it is played once
  g_meet.status = 500; meetNextLook();
  CHECK(meetShown() == 0 && meetSlot("BBBBBB") && !meetWho[meetSlot("BBBBBB")].shown, "one look fails: hidden, but not forgotten yet");
  g_meet.here[0] = "m BBBBBB 3 1 3 150 2 3 1";
  g_meet.status = 200; meetStay(9000);
  { int b = meetSlot("BBBBBB"), d = meetSlot("DDDDDD");
    CHECK(meetShown() == 2 && b && meetWho[b].emote == MK_FART && meetWho[b].n == 3 && meetWho[b].emoteUntil != 0, "the next one answers: back where they stood, and what one did meanwhile is played");
    CHECK(d && meetWho[d].emoteUntil == 0, "the other, who did nothing, does nothing"); }
  // Secure connections failing altogether (as with a bad certificate)
  sim::httpsWorks = false; meetStay(12000);
  CHECK(meetShown() == 0 && meetLink == MEET_LINK_NONE && !halted, "secure connections fail: nobody shown, no connection");
  sim::httpsWorks = true; meetStay(20000);
  CHECK(meetShown() == 2 && meetLink == MEET_LINK_OK, "and back");
  // The WiFi drops while the radio is being held
  friendFails = 0; friendNextAt = millis() + 60000;
  sim::wifiConnected = false; meetStay(5000);
  CHECK(wifiBusy && meetLink == MEET_LINK_OK, "the WiFi drops: it is given a few seconds to come back");
  sim::wifiConnected = true; meetStay(5000);
  CHECK(wifiBusy && meetLink == MEET_LINK_OK && meetShown() == 2, "it does: nothing is seen of it");
  sim::wifiConnected = false; sim::wifiInRange = false; meetStay(10000);
  CHECK(!wifiBusy && !WiFi.on && meetLink == MEET_LINK_NONE && meetShown() == 0, "gone for more than eight seconds: radio off, nobody shown, no connection");
  int fails0 = friendFails, nf0 = netFails;
  meetStay(40000);
  CHECK(friendFails == fails0 && netFails == nf0, "its looking for the WiFi counts against none of the usual visits");
  sim::wifiInRange = true; meetStay(65000);
  CHECK(meetLink == MEET_LINK_OK && meetShown() == 2 && wifiBusy, "the WiFi is back: within a minute it has found it and the friends");
  // Left with no WiFi: no goodbye can be said, and the radio is let go
  sim::wifiConnected = false; sim::wifiInRange = false; meetStay(10000);
  int byes = g_meet.byes; leaveMeet(millis()); run(25000);
  CHECK(g_meet.byes == byes && meetRadioOff() && !meetByeOwed, "left while the WiFi is away: no goodbye, radio off");
}

// A place with no way to the relay at all still opens
static void t_meet_alone_nowifi() {
  boot(); run(2000);                                     // never set up: no WiFi
  enterMeet(millis()); run(3000);
  CHECK(ui == UI_MEET && meetLink == MEET_LINK_NONE && meetShown() == 0, "no WiFi saved: the place opens, with nobody else and the no-connection picture");
  tap(54, 160); CHECK(meetWho[0].emoteUntil > millis(), "its own creature still does things");
  float to = meetWho[0].tx < 120 ? 170 : 70;             // (somewhere it is not standing)
  tap(to, 110); run(2500); CHECK(fabsf(meetWho[0].x - to) < 1, "and walks where it is sent");
  drawNow(); CHECK(roundFaults(true).total() == 0, "by the round-screen rules");
  CHECK(sim::relayPosts.empty() && sim::urls.empty() && !wifiBusy && netJob == 0, "nothing is asked of anyone and the radio is left alone");
  leaveMeet(millis()); run(2000);
  CHECK(ui == UI_WORLD && sim::relayPosts.empty() && !wifiBusy, "and out again");
}
static void t_meet_alone_norelay() {
  bootLive(12); run(3000);                               // set up, on WiFi, but no relay (friends off)
  size_t urls = sim::urls.size();
  enterMeet(millis()); meetStay(30000);
  CHECK(ui == UI_MEET && meetLink == MEET_LINK_NONE && sim::urls.size() == urls && !wifiBusy, "no relay set: the place opens, shows no connection, and asks nothing");
  leaveMeet(millis()); run(1000);
  CHECK(ui == UI_WORLD && !wifiBusy, "and out");
}

// What a guest does is played once each time its count changes, and never on first sight
static void t_meet_actions() {
  meetBoot();
  g_meet.here = { "m BBBBBB 3 1 3 150 1 5 1" };
  enterMeet(millis()); meetStay(6000);
  int b = meetSlot("BBBBBB");
  CHECK(b && meetWho[b].shown && meetWho[b].n == 5, "a friend is there, having done five things before it was seen");
  CHECK(b && meetWho[b].emoteUntil == 0, "its old heart is not played");
  int hearts = 0; for (auto& f : fx) if (f.on && f.kind == FX_HEART) hearts++;
  CHECK(hearts == 0, "(no hearts anywhere)");
  meetStay(9000);
  CHECK(meetWho[b].emoteUntil == 0, "nor on the looks after that, the count being the same");
  g_meet.here = { "m BBBBBB 3 1 3 150 2 6 0" };
  meetNextLook();
  CHECK(meetWho[b].emote == MK_FART && meetWho[b].emoteUntil > millis() && meetWho[b].shutUntil > millis() && meetWho[b].n == 6, "the count goes up: what it did is played");
  int stink = 0; for (auto& f : fx) if (f.on && f.kind == FX_STINK) stink++;
  CHECK(stink >= 5, "a fart, as a fart looks in the world");
  unsigned long until = meetWho[b].emoteUntil;
  meetStay(9000);
  CHECK(meetWho[b].emoteUntil == until && until < millis(), "once: the looks that follow do not play it again");
  g_meet.here = { "m BBBBBB 3 1 3 150 6 7 0" }; meetNextLook();
  CHECK(meetWho[b].emote == MK_SONG && meetWho[b].danceUntil > millis(), "a song: it dances");
  g_meet.here = { "m BBBBBB 3 1 3 150 0 255 0" }; meetNextLook(); until = meetWho[b].emoteUntil;
  CHECK(meetWho[b].emote == MK_WAVE && until > millis(), "the count jumps to 255: played");
  g_meet.here = { "m BBBBBB 3 1 3 150 1 0 0" }; meetNextLook();
  CHECK(meetWho[b].emote == MK_HEART && meetWho[b].emoteUntil > until, "and wraps to 0: played");
  for (int kind = 3; kind <= 5; kind++) {                 // things a newer toy might do there
    g_meet.here = { "m BBBBBB 3 1 3 150 " + std::to_string(kind) + " " + std::to_string(kind) + " 0" }; meetNextLook();
    CHECK(meetWho[b].emote == kind && meetWho[b].emoteUntil > millis(), "flowers, a ball, a snack: each shows its picture");
  }
  // It left and came back: seen for the first time again, so nothing is played
  g_meet.here.clear(); meetNextLook(); meetStay(3000);
  CHECK(!meetSlot("BBBBBB"), "it says goodbye: it walks off and is forgotten");
  g_meet.here = { "m BBBBBB 3 1 3 150 2 9 0" }; meetNextLook();
  b = meetSlot("BBBBBB");
  CHECK(b && meetWho[b].emoteUntil == 0 && meetWho[b].n == 9, "back again with a different count: first sight, nothing played");
  // Its looks change with what the relay says of it
  g_meet.here = { "m BBBBBB 1 2 4 60 2 9 0" }; meetNextLook();
  CHECK(meetWho[b].pet == 1 && meetWho[b].pal == 2 && meetWho[b].hat == 4 && meetWho[b].tx == 60, "another kind, other colors, another hat, another spot: taken as told");
  float x0 = meetWho[b].x; run(200);
  CHECK(meetWho[b].x < x0 && meetWho[b].x > 60, "it walks to the new spot, it does not jump");
  meetStay(3000);
  CHECK(fabsf(meetWho[b].x - 60) < 1, "and gets there");
  // Stroking and tapping somebody else's creature: hearts here, nothing said to anyone
  int n0 = meetN; size_t looks = g_meet.bodies.size(); unsigned long t = sim::ms;
  for (auto& f : fx) f.on = false;
  tap(60, 100);
  hearts = 0; for (auto& f : fx) if (f.on && f.kind == FX_HEART) hearts++;
  CHECK(hearts == 1 && meetWho[b].hopT >= 0 && meetN == n0 && meetWho[0].tx != 60, "a tap on a guest: a heart and a hop, and its own creature stays where it is");
  for (auto& f : fx) f.on = false;
  { unsigned long end = sim::ms + 1500; int i = 0; while (sim::ms < end) { touchAt(60 + ((i / 3) % 2 ? 9 : -9), 104); run(33); i++; } lift(); run(130); }
  hearts = 0; for (auto& f : fx) if (f.on && f.kind == FX_HEART) hearts++;
  CHECK(hearts >= 2 && meetN == n0 && ui == UI_MEET, "rubbing it: hearts, as petting gives");
  CHECK(meetWho[0].tx != 60, "(and that was not a tap on the ground)");
  CHECK(g_meet.bodies.size() - looks <= (sim::ms - t) / MEET_POLL_MS + 1, "none of which is told to the relay any sooner");
  // Its own creature
  for (auto& f : fx) f.on = false;
  meetWho[0].x = meetWho[0].tx = 150;                    // (well away from the guest)
  float mx = meetWho[0].x; tap(mx, 104);
  CHECK(meetWho[0].hopT >= 0 && meetN == n0 && meetWho[0].tx == meetWho[0].x, "a tap on its own creature: a little hop, nothing more");
}

// Somebody not heard from for twenty seconds is no longer there
static void t_meet_gone() {
  meetBoot();
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 0", "m DDDDDD 0 3 1 60 0 4 18" };
  enterMeet(millis()); meetStay(6000);
  CHECK(meetShown() == 2, "two are there, one of them last heard from 18 seconds ago");
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 0", "m DDDDDD 0 3 1 60 0 4 22" };
  meetNextLook();
  int d = meetSlot("DDDDDD");
  CHECK(meetShown() == 1 && (!d || meetWho[d].leaving), "22 seconds: it is going");
  meetStay(2500);
  CHECK(!meetSlot("DDDDDD") && meetShown() == 1, "and gone, and forgotten");
  // By the toy's own clock, when the looks stop saying anything new of it
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 0", "m DDDDDD 0 3 1 60 0 4 12" };
  meetNextLook(); d = meetSlot("DDDDDD");
  CHECK(d && meetShown() == 2 && millis() - meetWho[d].seenAt >= 12000 && millis() - meetWho[d].seenAt < 13000, "heard from 12 seconds ago, says the relay: the toy counts from then");
  meetNextAt = millis() + 60000; friendNextAt = millis() + 60000;       // (no look for a while)
  meetStay(7000);
  CHECK(meetShown() == 2, "19 seconds: still there");
  meetStay(1150);
  CHECK(meetShown() == 1 && (!meetSlot("DDDDDD") || meetWho[meetSlot("DDDDDD")].leaving), "past 20: it goes to the side and off");
  meetStay(2500);
  CHECK(!meetSlot("DDDDDD"), "and is gone");
  int b = meetSlot("BBBBBB");
  CHECK(b && !meetWho[b].leaving, "(the other, heard from since, stays a while yet)");
  meetStay(12000);
  CHECK(meetShown() == 0, "until its own twenty seconds are up");
  // One the relay lists although it was last heard from 25 seconds ago never turns up at all
  for (auto& f : fx) f.on = false;
  g_meet.here = { "m EEEEEE 1 1 2 120 0 1 25" }; meetNextLook();
  { int puffs = 0; for (auto& f : fx) if (f.on && f.kind == FX_PUFF) puffs++;
    CHECK(netMeetN == 1 && !meetSlot("EEEEEE") && meetShown() == 0 && puffs == 0, "listed, but 25 seconds stale: it is not let in, not even for a puff"); }
  // Everybody goes when the place is left
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 0" }; meetNextLook();
  CHECK(meetShown() == 1, "(one is back)");
  leaveMeet(millis()); run(3000); g_meet.here.clear();
  enterMeet(millis()); meetStay(6000);
  CHECK(meetShown() == 0, "leaving forgets them all: coming back to an empty place shows an empty place");
}

// Every frame keeps to the round-screen rules, whoever is there
static void t_meet_round() {
  g_relay.roster = { "f BBBBBB 3 1 Sam", "f CCCCCC 2 0 ", "f DDDDDD 0 3 Wilhelmina", "f EEEEEE 1 1 Bo", "f FFFFFF 2 4 WWWWWWWWWWWWWWWW", "f GGGGGG 3 2 Ada" };
  meetBoot();
  int bad = 0, frames = 0;
  int outside = 0;
  auto look = [&]() {
    drawNow(); frames++;
    if (roundFaults(true).total() || targetN != 5) bad++;
    for (int i = 0; i <= MEET_MAX; i++) if (meetWho[i].used && meetWho[i].shown && (meetWho[i].x < MEET_X_MIN || meetWho[i].x > MEET_X_MAX || meetWho[i].headX < 24 || meetWho[i].headX > 216)) outside++;
  };
  enterMeet(millis());
  CHECK(meetWho[0].x >= MEET_X_MIN && meetWho[0].x <= MEET_X_MAX, "its own creature comes in on the glass, not from beyond it");
  look();
  CHECK(targetN == 5, "five things to tap: the way home and four things to do");
  { bool big = true; for (int i = 0; i < targetN; i++) if (targets[i].w < TARGET_MIN || targets[i].h < TARGET_MIN) big = false; CHECK(big, "each at least 44 pixels each way"); }
  meetStay(4000); look();
  // every kind, every set of colors, every hat, at the far left, the middle and the far right, alone and in a crowd
  for (int n = 1; n <= MEET_MAX; n += (n == 1 ? 2 : 3)) for (int round = 0; round < 7; round++) {
    g_meet.here.clear();
    const char* ids[MEET_MAX] = { "BBBBBB", "CCCCCC", "DDDDDD", "EEEEEE", "FFFFFF", "GGGGGG" };
    for (int i = 0; i < n; i++) {
      int x = round % 3 == 0 ? 0 : round % 3 == 1 ? 239 : 20 + ((i * 53 + round * 31) % 200);
      char l[64]; snprintf(l, sizeof(l), "m %s %d %d %d %d %d %d 0", ids[i], (i + round) % PK_COUNT, (i * 2 + round) % PAL_COUNT, (i * 5 + round * 2) % HAT_END, x, (i + round) % MK_COUNT, round);
      g_meet.here.push_back(l);
    }
    meetNextLook(); look();
    meetWho[0].tx = round % 2 ? MEET_X_MIN : MEET_X_MAX; tap(54 + 44 * (round % 4), 160); look();
    meetStay(1500); look();
    if (round == 3) { setHour(21); meetStay(500); look(); }
    if (round == 5) { setHour(12); meetStay(500); look(); }
  }
  // no connection, and looking for one
  g_meet.status = 500; meetNextLook(); look();
  sim::wifiConnected = false; sim::wifiInRange = false; meetStay(10000); look();
  meetNextAt = millis(); meetStay(1500); look();
  CHECK(meetLink == MEET_LINK_NONE, "(no connection)");
  printf("    %d frames looked at\n", frames);
  CHECK(bad == 0 && frames > 60, "every frame: all text inside 83%, everything tapped at least 44 pixels and inside 90%, nothing overlapping");
  CHECK(outside == 0, "and in every one of them every creature stands on the glass, head and all, whatever the relay said of where it is");
  { // the glass at the height of a creature's middle is 239 wide; with the rim of the case taken off, a body 15 either way fits at these two spots
    float half = roundHalfAt(MEET_FEET_Y - 18, SAFE_CONTENT);
    CHECK(MEET_X_MIN - 15 >= ROUND_MID - half && MEET_X_MAX + 15 <= ROUND_MID + half, "(the two outermost spots keep a body inside 90% of the radius)"); }
  // Names, for those who can read: only when they are plain
  sim::wifiInRange = true; sim::wifiConnected = true; g_meet.status = 200;
  auto there = [&](std::vector<std::string> lines) { g_meet.here = lines; meetStay(4000); meetNextLook(); meetStay(4000); meetNextLook(); meetStay(2500); drawNow(); return meetShown() == (int)lines.size(); };
  meetStay(20000);
  CHECK(there({ "m DDDDDD 0 3 1 60 0 1 0", "m EEEEEE 1 1 2 190 0 1 0", "m BBBBBB 3 1 3 125 0 1 0" }), "(three are there, well apart)");
  CHECK(drew("Wilhelm") && !drew("Wilhelmi") && drew("Bo") && drew("Sam"), "three guests well apart: each has its name under it, a long one cut to seven letters");
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  CHECK(there({ "m DDDDDD 0 3 1 100 0 1 0", "m FFFFFF 2 4 1 104 0 1 0", "m EEEEEE 1 1 2 190 0 1 0" }), "(three, two of them side by side)");
  CHECK(!drew("Wilhelm") && !drew("WWWWWWW") && drew("Bo"), "two whose names would run into each other: neither is named; the third still is");
  CHECK(there({ "m CCCCCC 2 0 0 60 0 1 0", "m ZZZZZZ 1 1 1 150 0 1 0" }), "(a friend with no name, and somebody the roster does not know)");
  CHECK(sim::texts.empty() && meetWho[meetSlot("ZZZZZZ")].shown, "both are drawn, neither with a name (not its kind, not \"Friend\")");
  CHECK(there({ "m DDDDDD 0 3 1 50 0 1 0", "m EEEEEE 1 1 2 96 0 1 0", "m BBBBBB 3 1 3 144 0 1 0", "m GGGGGG 3 2 0 190 0 1 0" }), "(four are there, well apart)");
  CHECK(sim::texts.empty(), "more than three guests: no names at all, the creatures are who they are");
  CHECK(roundFaults(true).total() == 0, "and the rules hold");
}

// Drawing other creatures borrows the world's own and puts everything back; and draws no random number
static void t_meet_borrowed() {
  meetBoot();
  g_meet.here = { "m BBBBBB 3 1 3 150 6 1 0", "m DDDDDD 0 4 1 60 0 4 0", "m EEEEEE 1 1 2 190 0 9 0", "m FFFFFF 2 4 4 120 0 2 0", "m GGGGGG 3 2 12 66 0 2 0", "m CCCCCC 2 0 5 176 0 2 0" };
  enterMeet(millis()); meetStay(6000);
  g_meet.here[0] = "m BBBBBB 3 1 3 150 6 2 0"; meetNextLook();           // (one of them dancing, one in Sparkle colors)
  CHECK(meetShown() == 6 && meetWho[meetSlot("BBBBBB")].danceUntil > millis(), "six guests of four kinds are being drawn");
  setPet(PK_KITTEN); petPal = 2; hatSel = HAT_CROWN; noHat = false;
  weather = W_RAIN; dayAmt = 0.37f; scene = SC_BEACH; pet.x = 91.5f; pet.dir = -1; petLift = 3.25f; hopT = 0.4f;
  Pet pet0 = pet;
  srand(77); long want = rand(), want2 = rand();
  srand(77);
  long dots0 = sim::dotsPainted;
  for (int i = 0; i < 5; i++) drawMeet(millis());
  long got = rand(), got2 = rand();
  CHECK(sim::dotsPainted - dots0 > 5 * 57600, "(the place was painted five times)");
  CHECK(got == want && got2 == want2, "the next random numbers are the ones that would have come anyway");
  CHECK(petKind == PK_KITTEN && petPal == 2 && weather == W_RAIN && dayAmt == 0.37f, "its kind, its colors, the weather and the daylight are as they were");
  CHECK(scene == SC_BEACH && hatSel == HAT_CROWN && !noHat && memcmp(&pet0, &pet, sizeof(Pet)) == 0 && petLift == 3.25f && hopT == 0.4f, "and so are the scene, its hat, where it stands in the world and its hop");
  CHECK(!xfOn && slideY == 0 && !drawOff, "nothing is left enlarged, shifted or switched off");
  // And through the whole loop, with everything going on at once
  for (int i = 0; i < 6; i++) { g_meet.here[i] = g_meet.here[i].substr(0, g_meet.here[i].rfind(' ') - 1) + "3 0"; }
  petKind = PK_SQUATCH; petPal = 4; weather = W_SNOW;
  meetStay(5000);
  CHECK(petKind == PK_SQUATCH && petPal == 4 && weather == W_SNOW && !xfOn, "after five seconds of the real loop, six guests acting: still its own kind, colors and weather");
  CHECK(meetWho[0].pet == PK_SQUATCH && meetWho[0].pal == 4 && meetWho[0].hat == hatNow(), "and in the place it is drawn as what it is");
}

// It goes home by itself: one clock, the cards' own (uiUntil), which entering sets and every touch sets again
static void t_meet_timeout() {
  meetBoot();
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 0" };
  unsigned long t = millis();
  enterMeet(t);
  CHECK(uiUntil == t + 180000UL && MEET_IDLE_MS == 180000UL, "entering gives it three minutes on the cards' own clock");
  run(8000);
  CHECK(uiUntil == t + 180000UL && ui == UI_MEET, "which nothing in the place shortens, or pushes out, while nobody touches it");
  auto fresh = [&]() { long left = (long)(uiUntil - millis()); return left > 179000 && left <= 180000; };
  run(90000);
  tap(100, 100); CHECK(fresh(), "a tap on the ground: three minutes from then");
  run(20000); tap(98, 160); CHECK(fresh(), "a tap on a button: again");
  run(20000); tap(150, 100); CHECK(fresh(), "a tap on a guest: again");
  run(20000);
  { unsigned long end = sim::ms + 900; int i = 0; while (sim::ms < end) { touchAt(150 + ((i / 3) % 2 ? 9 : -9), 104); run(33); i++; } lift(); run(130); }
  CHECK(fresh(), "stroking a guest: again");
  run(20000); touchAt(70, 110); run(300);
  CHECK((long)(uiUntil - millis()) > 179900, "a finger resting on the glass: for as long as it is there");
  lift(); run(200);
  CHECK(ui == UI_MEET && g_meet.byes == 0, "(three minutes after entering, and still there: it has been in use)");
  // That clock is what sends it home
  uiUntil = millis() + 3000; run(4000);
  CHECK(ui == UI_WORLD && !meetOpen, "past its time alone: home");
  run(3000);
  CHECK(g_meet.byes == 1 && meetRadioOff(), "with a goodbye, and the radio off");
  enterMeet(millis());
  run(175000);
  CHECK(ui == UI_MEET && g_meet.bodies.size() > 35, "untouched for 175 seconds: still there, still looking");
  run(6000);
  CHECK(ui == UI_WORLD && !meetOpen, "three minutes without a touch: home");
  run(3000);
  CHECK(g_meet.byes == 2 && meetRadioOff(), "goodbye, radio off");
  // a nap comes when it always did
  run(7UL * 60000UL + 30000UL);
  CHECK(napping, "left alone, ten minutes after it was last touched it naps, as ever");
  CHECK(meetRadioOff(), "(radio off)");
}
static void t_meet_bedtime() {
  meetBoot(21); setHour(21.97f);                         // 9:58:12 pm
  enterMeet(millis());
  meetStay(100000);                                      // someone is using it until 9:59:52
  CHECK(ui == UI_MEET && !isBedtime(), "eight seconds before bedtime: there");
  run(15000);
  CHECK(isBedtime() && ui == UI_MEET, "bedtime, touched 15 seconds ago: not thrown out in the middle of a tap");
  tap(150, 100); run(60000);
  CHECK(ui == UI_MEET && !petAsleep(), "a touch after bedtime keeps it up, here as everywhere");
  run(125000);
  CHECK(ui == UI_WORLD, "left alone: home after the usual three minutes");
  run(3000);
  CHECK(g_meet.byes == 1 && meetRadioOff(), "(goodbye said, radio off)");
}
static void t_meet_bedtime2() {
  meetBoot(21); setHour(21.97f);
  enterMeet(millis());
  meetStay(60000);                                       // last touched at 9:59:15
  run(40000);
  CHECK(!isBedtime() && ui == UI_MEET, "9:59:52, untouched for 40 seconds: there");
  run(12000);
  CHECK(isBedtime() && ui == UI_WORLD && !meetOpen, "bedtime, and nobody has touched it for 20 seconds: it goes home to bed");
  run(30000);
  CHECK(g_meet.byes == 1 && meetRadioOff() && petAsleep(), "goodbye said, radio off, and it is asleep indoors");
  // Looked in on in the middle of the night: it gets up for it, as for any touch
  enterMeet(millis()); run(1500);
  CHECK(ui == UI_MEET && !petAsleep(), "opened at night: it is up, and there");
  meetStay(30000);
  CHECK(ui == UI_MEET, "and stays while it is being used");
}
static void t_meet_battery() {
  sim::usbPower = false; sim::batV = 3.9f;
  meetBoot(); run(20000);
  CHECK(batSeenOk && !charging, "(on a healthy battery)");
  enterMeet(millis()); meetStay(6000);
  CHECK(ui == UI_MEET && wifiBusy, "there");
  sim::batV = 3.26f; meetStay(6000);
  CHECK(lowBatSince != 0 && ui == UI_WORLD && !meetOpen && !halted, "the battery sinks to where the toy starts counting down to switching off: it goes home first");
  CHECK(g_meet.byes == 1 && meetRadioOff(), "with a goodbye, and the radio off");
  enterMeet(millis());
  CHECK(ui == UI_WORLD && !meetOpen, "and will not go back while it is that low");
  run(15000);
  CHECK(halted && said("Powering off: battery is empty\n"), "then it switches off as it always did");
}
static void t_meet_update() {
  sim::otaManifest = manifest(NEWER);
  meetBoot();
  CHECK(otaState == 1, "(a newer version is waiting)");
  enterMeet(millis());
  meetStay(6UL * 60000UL);
  CHECK(!halted && ui == UI_MEET && sim::otaInstalled == 0, "in the place and in use for six minutes: the update waits");
  run(183000);
  for (int i = 0; i < 40 && !meetRadioOff(); i++) run(100);              // (a visit for waves may be under way just then)
  if (!(ui == UI_WORLD && meetRadioOff() && g_meet.byes == 1)) printf("    ui %d, busy %d, on %d, job %d, held %d, byes %d, halted %d %s\n", (int)ui, (int)wifiBusy, (int)WiFi.on, (int)netJob, (int)meetHeld, g_meet.byes, (int)halted, haltWhy.c_str());
  CHECK(!halted && ui == UI_WORLD && meetRadioOff() && g_meet.byes == 1, "left alone: after three minutes it is home, the radio is off");
  run(120000);
  CHECK(halted && haltWhy == "restart" && sim::otaInstalled == 1, "and at five minutes the update goes in, as ever");
}
static void t_meet_update_now() {
  sim::otaManifest = manifest(NEWER);
  meetBoot();
  enterMeet(millis()); meetStay(6000);
  CHECK(otaState == 1 && ui == UI_MEET, "(in the place, a newer version waiting)");
  Serial.in.push_back('U'); meetStay(8000);
  CHECK(halted && haltWhy == "restart" && sim::otaInstalled == 1, "key U: it leaves and the update goes in at once");
  size_t bye = sim::serialOut.find("said goodbye"), inst = sim::serialOut.rfind("Installing v");
  if (!(g_meet.byes == 1 && bye < inst)) printf("    byes %d, goodbye at %zu, installing at %zu\n", g_meet.byes, bye, inst);
  CHECK(g_meet.byes == 1 && bye != std::string::npos && inst != std::string::npos && bye < inst, "after its goodbye, with the radio handed back first");
}

// In the world: the balloon that says someone is there
static uint32_t meetBoxSum() {                           // the dots of the balloon's box
  uint32_t h = 0;
  for (int y = MEET_SIGN_Y - 4; y < MEET_SIGN_Y + TARGET_MIN; y++) for (int x = MEET_SIGN_X; x < MEET_SIGN_X + TARGET_MIN; x++) h = h * 31 + cbuf[y * 240 + x];
  return h;
}
static void t_meet_sign() {
  meetBoot(13);
  setScene(0); setWeather(W_CLEAR); parkPet(120); nowS = 0;
  auto shown = [&]() { labelUntil = 0; run(60); return meetSignShown(); };
  CHECK(!shown(), "nobody in the meeting place: no balloon");
  uint32_t plain = meetBoxSum();
  meetSomeoneThere(2);
  CHECK(shown() && meetBoxSum() != plain, "two friends are there: the balloon is in the sky");
  CHECK(targetN == 1 && targets[0].x == MEET_SIGN_X && targets[0].w >= TARGET_MIN && targets[0].h >= TARGET_MIN && roundFaults(true).total() == 0, "by the round-screen rules: 44 pixels each way, inside 90% of the radius");
  CHECK(sim::notes == 0, "it makes no sound");
  // Clear of the creature, its house, the envelope and the menu nub, in every scene, wherever the creature stands
  { int on = 0;
    for (int sc = 0; sc < SC_COUNT; sc++) for (int k = 0; k < PK_COUNT; k++) {
      setScene(sc); setPet(k);
      for (float px = 38; px <= 202; px += 4) { pet.x = px; if (petTopY() - 22 < MEET_SIGN_Y + TARGET_MIN) on++; }   // (22: the tallest hat)
      for (int y = MEET_SIGN_Y; y < MEET_SIGN_Y + TARGET_MIN; y += 3) for (int x = MEET_SIGN_X; x < MEET_SIGN_X + TARGET_MIN; x += 3) {
        if (overHouse(x, y)) on++;
        if (hypotf(x - BADGE_X, y - BADGE_Y) <= 16) on++;
        if (y > 204 && fabsf(x - 120) < 30) on++;
      }
    }
    CHECK(on == 0, "its box touches none of them");
    setScene(0); setPet(2); parkPet(120); }
  // Only when it should be there
  key('g'); CHECK(gameOn && !shown(), "not during the hop game"); key('g'); run(300);
  CHECK(shown(), "(back after it)");
  holdAt(120, 60, 1100); CHECK(ui == UI_MENU && !shown(), "not under the menu"); ui = UI_WORLD; run(100);
  houseTapAt(); run(500); CHECK(ui == UI_HOUSE && !shown(), "not indoors"); ui = UI_WORLD; run(2500);
  parkPet(120);
  hideState = 1; CHECK(!meetSignShown(), "not during hide and seek"); hideState = 0;
  friendFails = 1; CHECK(!meetSignShown(), "not when the last visit to the relay failed"); friendFails = 0;
  meetSomeoneThere(0); CHECK(!shown() && meetBoxSum() == plain, "not when they have all gone: the sky is as it was"); meetSomeoneThere(1);
  CHECK(shown(), "(one friend: there)");
  // A tap beside it is a tap on the sky; a tap on it goes there
  tap(150, 40); run(200);
  CHECK(ui == UI_WORLD && !meetOpen, "a tap elsewhere in the sky does what it always did");
  labelUntil = 0; ui = UI_WORLD;
  tap(MEET_SIGN_X + 22, MEET_SIGN_Y + 22);
  CHECK(ui == UI_MEET && meetOpen, "a tap on the balloon: off to the meeting place");
  leaveMeet(millis()); run(3000);
  // Asleep
  setHour(23); awakeUntil = 0; run(40000);
  CHECK(petAsleep() && !shown(), "not while it is asleep");
  tap(MEET_SIGN_X + 22, MEET_SIGN_Y + 22);
  CHECK(ui != UI_MEET && !meetOpen, "and the tap that wakes it, though it lands where the balloon would be, only wakes it");
  run(1500);
  CHECK(!petAsleep() && shown(), "(it is up, and now the balloon is there)");
  tap(MEET_SIGN_X + 22, MEET_SIGN_Y + 22);
  CHECK(ui == UI_MEET, "(and can be tapped)");
}

// With the place never opened, what goes to the internet over an hour, and when, is exactly what it was before the
// meeting place was built. The two traces below were measured on the sketch as it stood then (commit e1374b5).
static const char* const MEET_HOUR_AWAKE =
  "60060S 121053S 182046S 243039S 304032S 365025S 426018S 487011S 548004S 608997S 669990S 730983S 791976S 852969S 913962S 974955S 1035948S 1096941S 1157934S 1200051W "
  "1200051S 1261944S 1322937S 1383930S 1444923S 1505916S 1566909S 1627902S 1688895S 1749888S 1810881S 1871874S 1932867S 1993860S 2054853S 2115846S 2176839S 2237832S "
  "2298825S 2359818S 2400054W 2400054S 2461947S 2522940S 2583933S 2644926S 2705919S 2766912S 2827905S 2888898S 2949891S 3010884S 3071877S 3132870S 3193863S 3254856S "
  "3315849S 3376842S 3437835S 3498828S 3559821S";
static const char* const MEET_HOUR_NAPS =
  "60060S 121053S 182046S 243039S 304032S 365025S 426018S 487011S 548004S 1502020W 1502020S 1561948S 1622941S 1683934S 1744927S 1805920S 1866913S 1927906S 1988899S "
  "2049892S 2704060W 2704060S 2763988S 2824981S 2885974S 2946967S 3007960S 3068953S 3129946S 3190939S 3251932S";
static void meetSame(const MeetTrace& tr, const char* want, const char* what) {
  bool same = tr.text == want;
  if (!same) printf("    was:  %s\n    now:  %s\n", want, tr.text.c_str());
  CHECK(same, what);
  CHECK(meetCount(tr.text, 'M') == 0 && g_meet.bodies.empty(), "and the relay was never asked who is in the meeting place");
  CHECK(!meetOpen && !meetHeld && !netMeetJob && !meetByeOwed, "(nothing of the place was ever switched on)");
}
static void t_meet_hour_awake() { MeetTrace tr; meetHourAwake(tr); CHECK(tr.n == 61, "61 requests in the hour"); meetSame(tr, MEET_HOUR_AWAKE, "awake for an hour: every request at the same millisecond as before"); }
static void t_meet_hour_naps() { MeetTrace tr; meetHourNaps(tr); CHECK(tr.n == 31, "31 requests in the hour"); meetSame(tr, MEET_HOUR_NAPS, "an hour with two naps: every request at the same millisecond as before"); }
// The same hour with a friend in the place the whole time (the balloon is up), still never opened: no different
static void t_meet_hour_sign() {
  MeetTrace tr;
  srand(4242);
  meetRelayOn(); meetSomeoneThere(2); bootLive(12);
  noNaps = true;
  tr.begin(); tr.go(3600000UL);
  CHECK(meetSignShown(), "(the balloon is up)");
  meetSame(tr, MEET_HOUR_AWAKE, "the balloon in the sky for an hour, never tapped: every request at the same millisecond as before");
}

// ---------- pictures ----------
static void t_meet_pictures() {
  srand(99);
  g_relay.roster = { "f BBBBBB 3 1 Sam", "f CCCCCC 2 0 ", "f DDDDDD 0 3 Wilhelmina", "f EEEEEE 1 1 Bo", "f FFFFFF 2 4 Kit", "f GGGGGG 3 2 Ada" };
  meetBoot();
  setScene(0); setPet(2); petPal = 0; hatSel = HAT_PARTY; noHat = false; labelUntil = 0;
  auto shot = [&](const char* name, unsigned long ms) { meetStay(ms); labelUntil = 0; run(60); dumpFrame(name); };
  // looking for the WiFi, then none
  sim::wifiInRange = false;
  enterMeet(millis()); meetWho[0].tx = 84; shot("meet_looking", 4000);
  shot("meet_noconn", 18000);
  leaveMeet(millis()); run(1000); sim::wifiInRange = true;
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 1" };
  enterMeet(millis()); meetWho[0].tx = 84; shot("meet_1_day", 8000);
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 1", "m DDDDDD 0 3 1 46 0 4 2", "m EEEEEE 1 1 2 196 0 9 0" };
  shot("meet_3_day", 9000);
  g_meet.here = { "m BBBBBB 3 1 3 150 0 1 1", "m DDDDDD 0 3 1 40 0 4 2", "m EEEEEE 1 1 2 200 0 9 0", "m FFFFFF 2 4 4 120 0 2 3", "m GGGGGG 3 2 0 66 0 2 3", "m CCCCCC 2 0 5 176 0 2 3" };
  shot("meet_6_day", 9000);
  // somebody sings, somebody farts, and its own sends a heart
  g_meet.here[0] = "m BBBBBB 3 1 3 150 6 2 0"; g_meet.here[2] = "m EEEEEE 1 1 2 200 2 10 0";
  meetNextLook();
  tap(98, 160); shot("meet_6_action", 250);
  setHour(21); shot("meet_6_night", 6000);
  setHour(18.6f); shot("meet_6_dusk", 3000);
  g_meet.here = { "m EEEEEE 1 1 2 150 0 10 0" };
  setHour(21); meetWho[0].tx = 100; shot("meet_1_night", 7000);
  leaveMeet(millis()); run(3000);
  // the world, with the balloon
  setHour(12); run(1500);
  meetSomeoneThere(3); parkPet(120); run(200); labelUntil = 0; run(60); dumpFrame("meet_sign_desert");
  setScene(1); meetSomeoneThere(1); setHour(9.5f); run(1500); parkPet(120); labelUntil = 0; run(60); dumpFrame("meet_sign_forest_morning");
  setScene(2); meetSomeoneThere(4); setHour(15); run(1500); parkPet(120); labelUntil = 0; run(60); dumpFrame("meet_sign_beach");
  setScene(3); meetSomeoneThere(6); setHour(21); run(1500); parkPet(120); labelUntil = 0; run(60); dumpFrame("meet_sign_city_night");
}

#define MEET_TESTS \
  { "meet: looks only while it is open, at their pace, and a goodbye", { t_meet_pace } }, \
  { "meet: every way out", { t_meet_exits } }, \
  { "meet: the usual visits keep their turns", { t_meet_ordinary } }, \
  { "meet: what is said to the relay", { t_meet_body } }, \
  { "meet: what the relay answers", { t_meet_parse } }, \
  { "meet: a look that fails, WiFi that goes", { t_meet_fail } }, \
  { "meet: no WiFi, no relay", { t_meet_alone_nowifi, t_meet_alone_norelay } }, \
  { "meet: what a guest does, once", { t_meet_actions } }, \
  { "meet: gone after twenty seconds", { t_meet_gone } }, \
  { "meet: round-screen rules", { t_meet_round } }, \
  { "meet: borrowed and put back", { t_meet_borrowed } }, \
  { "meet: home by itself after three minutes", { t_meet_timeout } }, \
  { "meet: home at bedtime", { t_meet_bedtime, t_meet_bedtime2 } }, \
  { "meet: home on a low battery", { t_meet_battery } }, \
  { "meet: home for an update", { t_meet_update, t_meet_update_now } }, \
  { "meet: the balloon in the world", { t_meet_sign } }, \
  { "meet: never opened, the hour is as it was", { t_meet_hour_awake, t_meet_hour_naps, t_meet_hour_sign } }, \
  { "meet: measure", { t_meet_measure } }, \
  { "pictures: meet", { t_meet_pictures } },
