// Checks for visits, part A (data): the house card, sending a visit, one arriving, the mail and the diary.
// Included by tests.cpp just above its list of groups, so everything tests.cpp defines can be used here.
// (Everything here is named vd... or t_vd_..., so that it cannot collide with the other two files of checks.)

// A group of two: Sam's kitten has a house card (beach, level 7, a crown, best score 412), the axolotl has none
static void vdRelay() { relayOn(); g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 2 7 3 412", "f CCCCCC 2 0 " }; }
static void vdBoot() { vdRelay(); onBattery(); bootLive(12); quiet(); run(2000); }
static bool vdSync() { size_t p = sim::relayPosts.size(); friendNextAt = millis(); run(4000); return sim::relayPosts.size() > p; }
static std::string vdField(const std::string& body, const char* key) {      // "&sc=2&..." -> "2" ("?" if the body has no such field)
  size_t p = body.find(key);
  if (p == std::string::npos) return "?";
  size_t e = body.find('&', p + 1);
  return body.substr(p + strlen(key), e == std::string::npos ? std::string::npos : e - p - strlen(key));
}
static const Friend* vdFriend(const char* id) { for (int i = 0; i < friendN; i++) if (strcmp(friends[i].id, id) == 0) return &friends[i]; return nullptr; }
static bool vdCard(const char* id, int sc, int lv, int hat, int best) {
  const Friend* f = vdFriend(id);
  bool ok = f && f->card == 1 && f->scene == sc && f->lv == lv && f->hat == hat && f->best == best;
  if (!ok) { if (f) printf("      %s: card %d scene %d level %d hat %d best %d\n", id, f->card, f->scene, f->lv, f->hat, f->best); else printf("      %s is not in the list\n", id); }
  return ok;
}
static bool vdNoCard(const char* id) { const Friend* f = vdFriend(id); return f && !f->card && !f->scene && !f->lv && !f->hat && !f->best; }
static int vdDayMsgs() { int n = 0; for (int i = 0; i < dDays.n; i++) n += dDays.d[i].msgs; return n; }
static int vdColor(Col c, int x0, int y0, int x1, int y1) {                 // how many dots of one color a box of the canvas holds
  int n = 0; uint16_t v = px565(c);
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < 240; y++) for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < 240; x++) if (pxAt(x, y) == v) n++;
  return n;
}
static const Col VD_ROOF = { 214, 96, 80 };                                 // the roof of the little house that stands for a visit

// The creature standing still out in the open, needs half full, nothing going on, today's play XP not yet earned
static void vdCalm(float x = 100) {
  ball.on = false; treat.on = false; flowersUntil = 0; grumpyUntil = 0; danceUntil = 0; heardUntil = 0; eatUntil = 0; hopT = -1;
  visitorUntil = 0; waveT = -1; inboxN = 0; sayUntil = 0; sayText[0] = 0;
  parkPet(x);
  needFood = needFun = needLove = 50; playXpToday = 0; memset(playKindXp, 0, sizeof(playKindXp));
  labelBuf[0] = 0; labelUntil = 0;
}
// Something lands, as when the paper plane gets there
static void vdLand(const char* who, int kind, bool again = false, const char* tune = "", const char* react = "") {
  memset(&waveNow, 0, sizeof(waveNow));
  strlcpy(waveNow.who, who, sizeof(waveNow.who)); waveNow.kind = (uint8_t)kind; waveNow.again = again;
  strlcpy(waveNow.tune, tune, sizeof(waveNow.tune)); strlcpy(waveNow.react, react, sizeof(waveNow.react));
  waveArrive(millis());
}
// What one arrival did, measured across it
struct VdDid { float love, fun, xp; bool ball, treat, flowers, grumpy, dance, visitor; int visitsIn, msgsIn, dayMsgs, notes; std::string label; };
static VdDid vdArrive(const char* who, int kind, bool again = false, const char* tune = "") {
  float love0 = needLove, fun0 = needFun, xp0 = xpF; int v0 = dCore.count[EV_VISIT_IN], m0 = dCore.count[EV_MSG_IN], d0 = vdDayMsgs(), n0 = sim::notes;
  vdLand(who, kind, again, tune);
  unsigned long now = millis();
  VdDid d;
  d.love = needLove - love0; d.fun = needFun - fun0; d.xp = xpF - xp0;
  d.ball = ball.on; d.treat = treat.on; d.flowers = now < flowersUntil; d.grumpy = now < grumpyUntil; d.dance = now < danceUntil;
  d.visitor = visitorUntil != 0;
  d.visitsIn = dCore.count[EV_VISIT_IN] - v0; d.msgsIn = dCore.count[EV_MSG_IN] - m0; d.dayMsgs = vdDayMsgs() - d0; d.notes = sim::notes - n0;
  d.label = now < labelUntil ? labelBuf : "";
  return d;
}
// Did the thing g (a MsgKind; -1: a visit that left nothing) do what that thing does, once and no more?
static bool vdGiftRight(const VdDid& d, int g, bool news) {
  float love = g == MK_WAVE ? 2 : (g == MK_HEART ? 3 : (g == MK_FLOWERS ? 4 : (g < 0 ? 2 : 0)));
  float fun = (g == MK_FART || g == MK_SONG) ? 2 : 0;
  float xp = (news ? 1.0f : 0.0f) + (love + fun) * CARE_XP;
  bool ok = fabsf(d.love - love) < 0.001f && fabsf(d.fun - fun) < 0.001f && fabsf(d.xp - xp) < 0.001f &&
            d.ball == (g == MK_BALL) && d.treat == (g == MK_SNACK) && d.flowers == (g == MK_FLOWERS) && d.grumpy == (g == MK_FART) && d.dance == (g == MK_SONG);
  if (!ok) printf("      thing %d: love %+.2f (want %+.0f), fun %+.2f (want %+.0f), XP %+.3f (want %+.3f), ball %d snack %d flowers %d face %d dance %d\n",
                  g, d.love, love, d.fun, fun, d.xp, xp, (int)d.ball, (int)d.treat, (int)d.flowers, (int)d.grumpy, (int)d.dance);
  return ok;
}

// ---------- what a toy tells the relay ----------
static void t_vd_body() {
  vdBoot();
  CHECK(!sim::relayPosts.empty(), "(it checked in)");
  CHECK(vdField(sim::relayPosts[0], "&sc=") != "?" && vdField(sim::relayPosts[0], "&ht=") != "?" && vdField(sim::relayPosts[0], "&bs=") == "0", "its very first check-in has the three new fields");
  CHECK(vdSync(), "(another check-in, now that it knows the date and so its holiday hat)");
  const std::string b0 = sim::relayPosts.back();
  CHECK(vdField(b0, "&sc=") == std::to_string(scene) && vdField(b0, "&ht=") == std::to_string(hatNow()) && vdField(b0, "&bs=") == "0",
        "a check-in carries its scene, the hat it has on and its best hop score (none yet)");
  CHECK(vdField(b0, "&lv=") == std::to_string(level) && b0.find(std::string("unit=") + unitId) == 0, "beside everything it carried before");
  setScene(SC_BEACH); noHat = false; hatSel = HAT_CROWN; bestScore = 412;
  CHECK(vdSync(), "(another check-in)");
  { const std::string b = sim::relayPosts.back();
    CHECK(vdField(b, "&sc=") == "2" && vdField(b, "&ht=") == std::to_string(hatNow()) && hatNow() == HAT_CROWN && vdField(b, "&bs=") == "412", "a beach, a crown and a best of 412 are told as 2, 3 and 412"); }
  noHat = true; bestScore = 20000; setScene(SC_CITY); vdSync();
  { const std::string b = sim::relayPosts.back();
    CHECK(vdField(b, "&sc=") == "3" && vdField(b, "&ht=") == "0" && vdField(b, "&bs=") == "9999", "no hat is 0, and a score past what the relay takes is told as 9999"); }
  voiceOn = false; vdSync();
  { const std::string b = sim::relayPosts.back();
    CHECK(b.find("&tk=0") != std::string::npos && vdField(b, "&sc=") == "3" && vdField(b, "&ht=") == "0" && vdField(b, "&bs=") == "9999", "with talking switched off the three are still sent"); }
  voiceOn = true; friendSel = 0; queueVisit(MK_HEART, millis()); run(4000);
  { const std::string b = sim::relayPosts.back();
    CHECK(vdField(b, "&out=") == "BBBBBB:9" && vdField(b, "&sc=") == "3", "and they ride along with things going out"); }
  for (auto& b : sim::relayPosts) if (vdField(b, "&sc=") == "?" || vdField(b, "&ht=") == "?" || vdField(b, "&bs=") == "?") { CHECK(false, "every check-in has all three"); break; }
}

// ---------- what it reads back: house cards ----------
static void t_vd_cards() {
  vdBoot();
  CHECK(friendN == 2 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412), "a c line fills that friend's card: scene, level, hat, best score");
  CHECK(vdNoCard("CCCCCC"), "a friend with no c line has no card, and nothing in its place");
  CHECK(strcmp(friends[0].name, "Sam") == 0 && friends[0].pet == 3 && friends[0].pal == 1, "and the rest of what is known of a friend is as it was");
  // Numbers out of range are cut down to what this version can draw
  g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 99 0 77 123456", "f CCCCCC 2 0 ", "c CCCCCC -3 55 -1 -20", "f DDDDDD 0 2 Ana", "n DDDDDD Pebble", "c DDDDDD 3 20 12 9999 1 2",
                     "f EEEEEE 1 3 Kit", "c EEEEEE 4 21 13 10000", "f FFFFFF 1 0 Lee",
                     "c FFFFFF 99999999999999999999999 99999999999999999999999 99999999999999999999999 99999999999999999999999",
                     "f GGGGGG 2 2 Bo", "c GGGGGG -99999999999999999999999 -99999999999999999999999 -99999999999999999999999 -99999999999999999999999" };
  vdSync();
  CHECK(friendN == 6, "(six friends)");
  CHECK(vdCard("BBBBBB", SC_DESERT, 1, HAT_NONE, 9999), "a scene and a hat it has no art for become the first scene and no hat; level 0 is 1; a best too big is 9999");
  CHECK(vdCard("CCCCCC", SC_DESERT, 20, HAT_NONE, 0), "numbers below zero: the first scene, no hat, best 0; a level past 20 is 20");
  CHECK(vdCard("DDDDDD", SC_CITY, 20, HAT_PILGRIM, 9999) && strcmp(vdFriend("DDDDDD")->pname, "Pebble") == 0, "the largest of each is taken as it is (and more numbers after them, from a newer relay, are let be)");
  CHECK(vdCard("EEEEEE", SC_DESERT, 20, HAT_NONE, 9999), "one past the largest of each is cut down");
  CHECK(vdCard("FFFFFF", SC_DESERT, 20, HAT_NONE, 9999) && vdCard("GGGGGG", SC_DESERT, 1, HAT_NONE, 0), "numbers far too long to hold are cut down like any other");
  // Lines that are not a card at all
  g_relay.roster = { "c BBBBBB 1 2 3 4", "f BBBBBB 3 1 Sam", "f CCCCCC 2 0 ", "c CCCCCC 1 2", "c CCCCCC x y z w", "c CCCCCC 1 2 3 4x", "c CCCCCC 1.5 2 3 4", "c CCCCCC 1 2 3", "c CCCCCC", "c ", "c", "cc CCCCCC 1 2 3 4",
                     "c ZZZZZZ 1 2 3 4", "c CCCCCCCCCCCC 1 2 3 4", "c  1 2 3 4", "cCCCCCC 1 2 3 4", "c CCCCCC 1 2 3 " + std::string(900, 'x'), std::string("c ") + std::string(3000, 'C'), "c CCCCCC , , , ,",
                     "f DDDDDD 0 2 Ana", "c DDDDDD 1 5 2 77" };
  vdSync();
  CHECK(friendN == 3 && !halted, "garbage where a card should be: the check-in is still read, and nothing breaks");
  CHECK(vdNoCard("BBBBBB"), "a card that comes before its friend's own line is for nobody");
  CHECK(vdNoCard("CCCCCC"), "a line that is short, has letters for numbers, or is for a name too long gives no card");
  CHECK(vdCard("DDDDDD", SC_NORTHWEST, 5, HAT_PARTY, 77) && strcmp(vdFriend("DDDDDD")->name, "Ana") == 0, "and the good line after all that is read");
  // A card is not kept from one answer to the next: someone else in that place in the list must not inherit it
  g_relay.roster = { "f CCCCCC 2 0 ", "f DDDDDD 0 2 Ana", "f BBBBBB 3 1 Sam" };
  vdSync();
  CHECK(friendN == 3 && vdNoCard("CCCCCC") && vdNoCard("DDDDDD") && vdNoCard("BBBBBB"), "an answer with no c lines leaves nobody with a card, whoever stood there in the list before");
  // Read whether talking is on or off
  voiceOn = false;
  g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 2 7 3 412", "f CCCCCC 2 0 " };
  vdSync();
  CHECK(vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412) && vdNoCard("CCCCCC"), "with talking switched off cards are read all the same");
  // A check-in that fails keeps the cards it had (a visit can still be made against them)
  g_relay.status = 500; g_relay.why = "down"; vdSync();
  CHECK(friendN == 2 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412), "and a check-in that fails leaves the last cards as they were");
}

// ---------- what it reads back: who is in the meeting place ----------
static void t_vd_here() {
  vdBoot();
  CHECK(netMeetHere == 0, "no p line: nobody is in the meeting place");
  auto with = [&](const char* line) { g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 2 7 3 412", "f CCCCCC 2 0 " }; if (line) g_relay.roster.push_back(line); vdSync(); return (int)netMeetHere; };
  CHECK(with("p 3") == 3, "p 3: three friends are there");
  CHECK(with(nullptr) == 0, "a later answer without the line: nobody is");
  CHECK(with("p 1") == 1 && with("p 12") == 12, "one, and twelve");
  CHECK(with("p 99") == 12 && with("p 99999999999999999999999") == 12, "more than a group can hold is twelve");
  CHECK(with("p 4") == 4 && with("p -4") == 0 && with("p 4") == 4 && with("p 0") == 0, "below zero is nobody, and zero is nobody");
  with("p 5");
  CHECK(with("p x") == 0 && !halted, "letters for a number: no count, and nothing breaks");
  with("p 5"); CHECK(with("p") == 0, "the letter alone");
  with("p 5"); CHECK(with("p ") == 0, "the letter and a space");
  with("p 5"); CHECK(with("p 3x") == 0 && with("pp 3") == 0 && with("p3") == 0, "a number run into letters, and lines that only look like it");
  CHECK(friendN == 2 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412), "(the friends and their cards came through all of that)");
  CHECK(with("p 6") == 6, "(six there)");
  g_relay.status = 500; g_relay.why = "down"; vdSync();
  CHECK(friendFails > 0 && netMeetHere == 6, "a check-in that fails leaves the count as it was");
  g_relay.status = 403; g_relay.why = "wrong key"; vdSync();
  CHECK(netMeetHere == 6, "so does one the relay refuses");
  g_relay.status = 200;
  CHECK(with(nullptr) == 0, "and the next good answer without the line clears it");
  voiceOn = false;
  CHECK(with("p 2") == 2, "with talking switched off the line is read all the same");
}

// ---------- sending a visit ----------
static void t_vd_send() {
  vdBoot();
  friendSel = 0;
  CHECK(friendN == 2 && friends[0].card && !friends[1].card, "(Sam's kitten has a card, the axolotl has none)");
  CHECK(visitKind(-1) == 7 && visitKind(MK_WAVE) == 8 && visitKind(MK_SONG) == 14 && isVisit(7) && isVisit(14) && !isVisit(6) && !isVisit(15) && visitGift(7) == -1 && visitGift(11) == MK_FLOWERS,
        "(the kinds: 7 came by, 8 to 14 came by and left a thing)");
  int right = 0;
  for (int g = -1; g < MK_COUNT; g++) {
    int want = g < 0 ? 7 : 8 + g;
    int log0 = msgLogN, out0 = dCore.count[EV_VISIT_OUT], msg0 = dCore.count[EV_MSG_OUT], day0 = vdDayMsgs(); size_t got0 = g_relay.received.size();
    playXpToday = 0; memset(playKindXp, 0, sizeof(playKindXp)); float xp0 = xpF;
    queueVisit(g, millis());
    bool queued = outboxN == 1 && strcmp(outbox[0].who, "BBBBBB") == 0 && outbox[0].kind == want;
    bool row = msgLogN == log0 + 1 && msgLog[msgLogN - 1].kind == want && strcmp(msgLog[msgLogN - 1].who, "BBBBBB") == 0 &&
               (msgLog[msgLogN - 1].flags & (MSG_MINE | MSG_PENDING | MSG_UNREAD)) == (MSG_MINE | MSG_PENDING);
    bool diary = dCore.count[EV_VISIT_OUT] == out0 + 1 && dCore.count[EV_MSG_OUT] == msg0 && vdDayMsgs() == day0 + 1 && dCore.first[EV_VISIT_OUT] != 0;
    bool xp = fabsf((xpF - xp0) - 0.5f) < 0.001f;
    run(4000);
    bool gone = g_relay.received.size() == got0 + 1 && g_relay.received.back() == "BBBBBB:" + std::to_string(want) && outboxN == 0 && !(msgLog[msgLogN - 1].flags & MSG_PENDING);
    if (queued && row && diary && xp && gone) right++;
    else printf("      thing %d: queued %d, ledger row %d, diary %d, XP %d (%+.3f), went out %d (%s)\n", g, (int)queued, (int)row, (int)diary, (int)xp, xpF - xp0, (int)gone, g_relay.received.empty() ? "-" : g_relay.received.back().c_str());
  }
  CHECK(right == 8, "nothing left, and each of the seven things: the right kind in out=, a row in the mail marked ours and on its way, one visit in the diary and in the day's messages, half a point of XP, and it goes at the next check-in");
  CHECK(strcmp(friendNote, "Sent!") == 0, "and it says Sent!, as for anything sent");
  { float xp0 = xpF; playXpToday = 0; memset(playKindXp, 0, sizeof(playKindXp)); int m0 = dCore.count[EV_MSG_OUT], v0 = dCore.count[EV_VISIT_OUT];
    queueWave(MK_HEART, millis()); float xpWave = xpF - xp0; run(4000);
    CHECK(fabsf(xpWave - 0.5f) < 0.001f && g_relay.received.back() == "BBBBBB:1" && dCore.count[EV_MSG_OUT] == m0 + 1 && dCore.count[EV_VISIT_OUT] == v0,
          "an ordinary heart still goes as a heart, is a message out in the diary and no visit, and earns what a visit earns"); }
  // Things that are not a thing at all are a visit that left nothing
  queueVisit(99, millis()); CHECK(outboxN == 1 && outbox[0].kind == 7, "a thing there is no such thing as: came by, left nothing");
  run(4000);
  queueVisit(-7, millis()); CHECK(outboxN == 1 && outbox[0].kind == 7, "and the same for any number below zero");
  run(4000);
  // What its voice is told
  { char t[48]; bool found = false;
    for (int i = 0; i < recentN; i++) if (recent[i].kind == EV_VISIT_OUT && recentText(recent[i], t, sizeof(t))) found = true;
    CHECK(found && strcmp(t, "visited a kitten") == 0, "what just happened: visited a kitten"); }
  // No card: refused, quietly
  { size_t got0 = g_relay.received.size(); int log0 = msgLogN, out0 = dCore.count[EV_VISIT_OUT], day0 = vdDayMsgs(); float xp0 = xpF;
    friendSel = 1; friendNote[0] = 0; friendNoteUntil = 0; labelBuf[0] = 0;
    queueVisit(-1, millis()); queueVisit(MK_HEART, millis()); queueVisit(MK_SONG, millis());
    CHECK(outboxN == 0 && msgLogN == log0 && dCore.count[EV_VISIT_OUT] == out0 && vdDayMsgs() == day0 && xpF == xp0, "a friend without a card: nothing is queued, nothing is written down, nothing is earned");
    CHECK(!friendNote[0] && !labelBuf[0], "and nothing is said about it");
    run(4000);
    CHECK(g_relay.received.size() == got0, "and nothing goes out");
    queueWave(MK_WAVE, millis()); run(4000);
    CHECK(g_relay.received.size() == got0 + 1 && g_relay.received.back() == "CCCCCC:0", "(a wave to that friend still goes)"); }
  // Nobody at all, or a selection that points nowhere
  { int keepN = friendN, log0 = msgLogN;
    friendN = 0; friendSel = 0; queueVisit(MK_HEART, millis());
    friendN = keepN; friendSel = 7; queueVisit(MK_HEART, millis()); friendSel = -1; queueVisit(MK_HEART, millis());
    friendSel = 0;
    CHECK(outboxN == 0 && msgLogN == log0 && !halted, "no friends, or nobody picked: nothing happens"); }
  // The queue is full
  sim::wifiInRange = false;
  for (int i = 0; i < MAX_OUTBOX; i++) queueVisit(i, millis());
  { int log0 = msgLogN, out0 = dCore.count[EV_VISIT_OUT];
    queueVisit(MK_SONG, millis());
    CHECK(outboxN == MAX_OUTBOX && msgLogN == log0 && dCore.count[EV_VISIT_OUT] == out0 && strcmp(friendNote, "Slow down!") == 0, "with five already waiting a sixth is turned away, as a sixth wave is"); }
}
// Without WiFi the visit waits in the mail and goes later, even across a restart
static void t_vd_later1() {
  vdBoot();
  sim::wifiInRange = false; friendSel = 0;
  queueVisit(MK_FLOWERS, millis()); queueVisit(-1, millis());
  run(30000);
  CHECK(outboxN == 2 && g_relay.received.empty() && (msgLog[msgLogN - 1].flags & MSG_PENDING), "no WiFi: the two visits wait");
  msgAdd("BBBBBB", (uint8_t)visitKind(MK_SNACK), MSG_UNREAD, epochNow() - 300);     // and two that came in, one of them not yet seen
  msgAdd("BBBBBB", (uint8_t)visitKind(-1), 0, epochNow() - 200);
  msgAdd("BBBBBB", 20, 0, epochNow() - 100);                                         // and a kind no version knows yet
  diarySave(true); saveCare();
  std::ofstream(sim::dir + "/vdcount.txt") << msgLogN << " " << dCore.count[EV_VISIT_OUT];
}
static void t_vd_later2() {
  int was = 0, visits = 0; std::ifstream(sim::dir + "/vdcount.txt") >> was >> visits;
  vdRelay(); onBattery(); bootLive(12); quiet();
  CHECK(was == 5 && msgLogN == 5, "after a restart the mail has all five rows");
  CHECK(msgLog[0].kind == 11 && msgLog[1].kind == 7 && msgLog[2].kind == 13 && msgLog[3].kind == 7 && msgLog[4].kind == 20, "each with its kind, visits and all");
  CHECK((msgLog[0].flags & MSG_MINE) && (msgLog[1].flags & MSG_MINE) && msgLog[2].flags == MSG_UNREAD && msgLog[3].flags == 0, "and whose it was, and whether it has been seen");
  CHECK(visits == 2 && dCore.count[EV_VISIT_OUT] == 2, "the diary still counts the two visits made");
  run(6000);
  CHECK(g_relay.received.size() == 2 && g_relay.received[0] == "BBBBBB:11" && g_relay.received[1] == "BBBBBB:7" && outboxN == 0, "and the two that were waiting when it was switched off go out, as the visits they were");
  CHECK(!(msgLog[0].flags & MSG_PENDING) && !(msgLog[1].flags & MSG_PENDING), "and are no longer marked as waiting");
  CHECK(unreadCount(nullptr) == 1, "the one not yet seen is still unread");
}

// ---------- a visit arriving ----------
static void t_vd_arrive() {
  vdBoot();
  int right = 0, labelled = 0, counted = 0, stood = 0, again = 0;
  for (int k = 7; k <= 14; k++) {
    int g = k - 8;                                         // (-1 for kind 7)
    vdCalm();
    VdDid d = vdArrive("BBBBBB", k);
    if (vdGiftRight(d, g, true)) right++;
    if (d.label == "Sam's kitten came to visit!") labelled++; else printf("      kind %d: label '%s'\n", k, d.label.c_str());
    if (d.visitsIn == 1 && d.msgsIn == 0 && d.dayMsgs == 1) counted++; else printf("      kind %d: visits in %+d, messages in %+d, the day's messages %+d\n", k, d.visitsIn, d.msgsIn, d.dayMsgs);
    if (d.visitor && visitor.pet == 3 && visitor.pal == 1 && strcmp(visitor.id, "BBBBBB") == 0) stood++;
    run(700);                                              // (and it is drawn, with whatever the thing set going)
    // The same one played again from the envelope: the thing happens, but it is not news twice
    vdCalm();
    VdDid e = vdArrive("BBBBBB", k, true);
    if (vdGiftRight(e, g, false) && e.visitsIn == 0 && e.msgsIn == 0 && e.dayMsgs == 0 && e.visitor && e.label == "Sam's kitten came to visit!") again++;
    else printf("      kind %d played again: visits in %+d, the day's messages %+d, label '%s'\n", k, e.visitsIn, e.dayMsgs, e.label.c_str());
    run(300);
  }
  CHECK(!halted, "kinds 7 to 14 all arrive without a crash");
  CHECK(labelled == 8, "each says who came to visit");
  CHECK(stood == 8, "each time the visitor (that friend's kind and colors) is standing by the house");
  CHECK(right == 8, "each thing left does what it does as a message, once: love, a face, flowers held, a ball, a snack, a dance; nothing left is a little love; one point of XP");
  CHECK(counted == 8, "each is one visit in the diary and one of the day's messages, and not a message in as well");
  CHECK(again == 8, "played again from the envelope: the visitor and the thing again, but no second diary entry and no second point");
  CHECK(dCore.count[EV_VISIT_IN] == 8 && dCore.first[EV_VISIT_IN] != 0 && noteCount(EV_FRIEND) == 1 && noteOf(EV_FRIEND)->a == 0xBB && noteOf(EV_FRIEND)->b == 0xBBBB,
        "eight visits in all; the first thing ever to come from this friend was a visit, and that first is a dated moment");
  // On the glass
  vdCalm(70);
  vdLand("BBBBBB", 7); drawNow();
  CHECK(drew("came to visit!") && drew("Sam's kitten"), "the label is on the glass");
  { RoundFaults f = roundFaults(true); CHECK(f.textOut == 0, "inside the round screen's text area"); }
  CHECK(fabsf(visitorX() - houseX()) < 60 && visitorX() > roamMin() && visitorX() < houseX(), "the visitor's place is beside the house, on the side the creature walks about on");
  { long d0 = sim::dotsPainted; drawVisitor(millis()); long with = sim::dotsPainted - d0;
    CHECK(with > 300, "and the visitor is painted there"); }
  run(3000);
  { Shot a = shot(); unsigned long keep = visitorUntil; visitorUntil = 0; run(60); Shot b = shot(); visitorUntil = keep;
    int x = (int)visitorX(), gy = (int)groundY(visitorX()), differ = 0;
    for (int y = gy - 34; y <= gy; y++) for (int xx = x - 14; xx <= x + 14; xx++) if (a[y * 240 + xx] != b[y * 240 + xx]) differ++;
    CHECK(differ > 200, "it is part of the world's picture (the same picture without it differs there)"); }
  run(60); dumpFrame("vd_visitor");
  CHECK(visitorUntil != 0, "three seconds on it is still there");
  run(4000); CHECK(visitorUntil != 0, "seven seconds on, still");
  run(1500); CHECK(visitorUntil == 0, "after about eight seconds it has gone");
  { long d0 = sim::dotsPainted; drawVisitor(millis()); CHECK(sim::dotsPainted == d0, "and is painted no more"); }
  // The knock
  { soundOn = true; vdCalm(); VdDid d = vdArrive("BBBBBB", 7);
    CHECK(d.notes == 3, "a visit that left nothing: knock, knock (and no other sound)");
    vdCalm(); d = vdArrive("BBBBBB", 9);
    CHECK(d.notes == 5, "one that left a heart: the knock, then the heart's own sound");
    vdCalm(); d = vdArrive("BBBBBB", MK_HEART);
    CHECK(d.notes == 2, "(an ordinary heart: its own sound and no knock)");
    soundOn = false; }
  // A song left on a visit has no tune written for it, even if one came along
  { vdCalm(); VdDid d = vdArrive("BBBBBB", 14, false, "Desert Hum|523:340,0:170,659:340");
    CHECK(d.label == "Sam's kitten came to visit!" && d.dance, "a song left on a visit plays the toy's own tune: the label still says who came"); }
  // What it thinks of it
  { vdCalm(); vdLand("BBBBBB", 11, false, "", "Oh! Company!");
    CHECK(strcmp(sayText, "Oh! Company!") == 0 && millis() < sayUntil, "a line the relay wrote about it is said, as for a message"); }
  // What its voice is told
  { char t[48]; bool found = false;
    for (int i = 0; i < recentN && !found; i++) if (recent[i].kind == EV_VISIT_IN) found = recentText(recent[i], t, sizeof(t));
    CHECK(found && strcmp(t, "a kitten visited and left flowers") == 0, "what just happened: a kitten visited and left flowers"); }
  // The creature minds its visitor: it does not stand on it, or with its back to it
  { vdCalm(visitorX() + 4); float x0 = pet.x; vdLand("BBBBBB", 7); run(3500);
    CHECK(x0 > visitorX() - 40 && pet.x < visitorX() - 40 && pet.x > roamMin() && pet.dir == 1, "standing where the visitor turns up, the creature walks round to the open side and faces it");
    run(60); dumpFrame("vd_face_to_face");
    vdCalm(roamMax() - 2); vdLand("BBBBBB", 9); run(4500);
    CHECK(pet.x < visitorX() - 40 && pet.dir == 1, "from between the visitor and the house, the same");
    vdCalm(60); pet.dir = -1; vdLand("BBBBBB", 7); run(1500);
    CHECK(fabsf(pet.x - 60) < 1 && pet.dir == 1 && gotoUntil == 0, "already out in the open it stays where it is and turns to look");
    vdCalm(60); pet.dir = 1; vdLand("BBBBBB", 10); run(1000);
    CHECK(pet.dir == -1 && millis() < grumpyUntil, "left a fart, it turns its back as it does to any fart");
    run(3000); CHECK(pet.dir == 1, "and looks round again once it is over it");
    vdCalm(visitorX()); goTo(UI_MENU); vdLand("BBBBBB", 7);
    CHECK(gotoUntil == 0, "(with a card over the world it is sent nowhere)");
    goTo(UI_WORLD); run(100); }
  // In the four scenes
  for (int sc = 0; sc < SC_COUNT; sc++) {
    setScene(sc); vdCalm(70); vdLand("CCCCCC", 7); run(1500); labelUntil = 0; run(100);
    long d0 = sim::dotsPainted; drawVisitor(millis());
    char n[32]; snprintf(n, sizeof(n), "vd_visitor_scene%d", sc); dumpFrame(n);
    CHECK(sim::dotsPainted - d0 > 300 && visitor.pet == 2 && !halted, "the visitor stands by the house in every scene");
  }
  setScene(SC_DESERT); setHour(18.6f); vdCalm(70); run(20000); vdLand("BBBBBB", 11); run(1500); labelUntil = 0; run(100); dumpFrame("vd_visitor_dusk");
}
// Someone who is no longer in the group, and other odd corners
static void t_vd_strangers() {
  vdBoot();
  vdCalm();
  VdDid d = vdArrive("ZZZZZZ", 11);
  CHECK(!halted && d.label == "A friend came to visit!", "a visit from someone not in the group: a friend came to visit");
  CHECK(!d.visitor && visitorUntil == 0, "there is nobody to draw, so nobody is drawn");
  CHECK(vdGiftRight(d, MK_FLOWERS, true) && d.visitsIn == 1 && d.dayMsgs == 1, "the flowers it left are still flowers, and it is still a visit in the diary");
  { long d0 = sim::dotsPainted; drawVisitor(millis()); CHECK(sim::dotsPainted == d0, "(nothing is painted by the house)"); }
  run(1000);
  // The group is empty
  { int keep = friendN; friendN = 0; vdCalm(); d = vdArrive("BBBBBB", 12); run(500); friendN = keep;
    CHECK(!halted && d.label == "A friend came to visit!" && !d.visitor && d.ball, "with no friends known at all: the same, and the ball still comes"); }
  // An empty name, and every kind there could be, from someone known and from nobody
  { vdCalm(); d = vdArrive("", 7); CHECK(!halted && !d.visitor, "a visit from nobody in particular is harmless"); }
  for (int k = 0; k < 256; k++) { vdCalm(); vdLand(k % 2 ? "BBBBBB" : "QQQQQQ", k); run(60); }
  CHECK(!halted, "every kind from 0 to 255 lands without a crash");
  // A second visitor takes the place of the first
  vdCalm(); vdLand("BBBBBB", 7); run(2000); vdLand("CCCCCC", 7);
  CHECK(visitorUntil != 0 && visitor.pet == 2 && strcmp(visitor.id, "CCCCCC") == 0, "a second visitor while the first is still there takes its place");
  // The friend leaves the group while its creature stands there
  { g_relay.roster = { "f CCCCCC 2 0 " }; vdCalm(); vdLand("BBBBBB", 8); vdSync();
    CHECK(friendN == 1 && visitorUntil != 0 && visitor.pet == 3, "the list changing under it does not change who is standing there");
    run(9000); CHECK(visitorUntil == 0 && !halted, "and it goes when its time is up"); }
}
// It waits for the creature to be free, as a wave does
static void t_vd_waits() {
  vdBoot();
  auto put = [&](int kind) { memset(&inbox[0], 0, sizeof(inbox[0])); strlcpy(inbox[0].who, "BBBBBB", sizeof(inbox[0].who)); inbox[0].kind = (uint8_t)kind; inboxN = 1; nextWaveShowAt = 0; };
  auto waiting = [&]() { return inboxN == 1 && waveT < 0 && visitorUntil == 0; };
  auto lands = [&]() { for (int i = 0; i < 200 && !visitorUntil && !halted; i++) run(100); return visitorUntil != 0 && inboxN == 0; };
  int v0 = dCore.count[EV_VISIT_IN];
  // Mid-game
  vdCalm(); put(12); startGame(millis()); run(2500);
  CHECK(gameOn && waiting(), "in the middle of the hop game a visit waits");
  vdLand("BBBBBB", 9); run(400);
  { long d0 = sim::dotsPainted; drawVisitor(millis()); CHECK(visitorUntil != 0 && sim::dotsPainted == d0 && !halted, "(one that lands anyway is harmless, and the visitor is not drawn on the game's ground)"); }
  endGame(millis()); vdCalm(); put(12);
  CHECK(lands() && ball.on, "and comes once the game is over");
  // Hiding
  vdCalm(); put(8); hideState = 1; hideUntil = millis() + 90000UL; run(3000);
  CHECK(hideState && waiting(), "while it hides a visit waits");
  vdLand("BBBBBB", 13); run(400); CHECK(!halted, "(one that lands anyway is harmless)");
  hideState = 0; vdCalm(); put(8);
  CHECK(lands(), "and comes once it is found");
  // Looking into its house, and other cards over the world
  vdCalm(); put(8); enterHouse(millis()); run(3000);
  CHECK(ui == UI_HOUSE && waiting(), "while its house is on the glass a visit waits");
  vdLand("BBBBBB", 10); run(400);
  { int puffs = 0; for (int i = 0; i < 28; i++) if (fx[i].on && fx[i].kind == FX_PUFF) puffs++;
    CHECK(!halted && puffs == 0, "(one that lands anyway is harmless, and no puff from outside drifts through the room)"); }
  for (UiMode m : { UI_MENU, UI_STATUS, UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) { goTo(m); vdLand("BBBBBB", 9); run(300); }
  CHECK(!halted, "(nor on the menu, the status card, the Character screen or the Friends screens)");
  goTo(UI_WORLD); petInside = false; doorAnim = 0; vdCalm(); put(8);
  CHECK(lands(), "and comes once the world is back");
  // Indoors out of a storm
  vdCalm(); setWeather(W_STORM);
  for (int i = 0; i < 600 && !petInside && !halted; i++) run(100);
  put(8); run(3000);
  CHECK(petInside && waiting(), "indoors out of a storm a visit waits");
  vdLand("BBBBBB", 12); run(400); CHECK(!halted, "(one that lands anyway is harmless)");
  setWeather(W_CLEAR); vdCalm(); put(8);
  CHECK(lands(), "and comes when it is out again");
  // Asleep
  int counted = dCore.count[EV_VISIT_IN];
  vdCalm(); setHour(23.0f); awakeUntil = 0; run(120000); put(11);
  noNaps = true; run(60000);
  CHECK(petAsleep() && waiting() && dCore.count[EV_VISIT_IN] == counted, "asleep at night a visit waits for the morning, and is not yet in the diary");
  vdLand("BBBBBB", 9, true); run(400); CHECK(!halted, "(one that lands anyway is harmless)");
  setHour(8.0f); visitorUntil = 0;
  for (int i = 0; i < 3000 && !visitorUntil && !halted; i++) { lastMotionAt = millis(); run(100); }
  CHECK(!petAsleep() && visitorUntil != 0 && millis() < flowersUntil && dCore.count[EV_VISIT_IN] == counted + 1, "and comes in the morning, flowers and all");
  CHECK(dCore.count[EV_VISIT_IN] > v0, "(visits were counted along the way)");
}
// From the relay to the glass, and again from the envelope
static void t_vd_relay() {
  vdBoot();
  g_relay.talk = true; g_relay.react.push_back("r BBBBBB 11 Ooh, flowers!");
  g_relay.waiting.push_back("w BBBBBB 11 30");
  int v0 = dCore.count[EV_VISIT_IN], m0 = dCore.count[EV_MSG_IN];
  bool plane = false, house = false, label = false;
  for (int i = 0; i < 5 * 60 * 10 && !label && !halted; i++) {
    lastMotionAt = millis(); run(100);
    if (waveT > 0.35f && waveT < 0.75f && !house) {          // the paper plane on its way: a little house rides on it
      plane = true; drawNow();
      float px = lerpf(-12, pet.x - 10, waveT), py = lerpf(36, petTopY() - 6, waveT) - 26 * sinf(waveT * PI);
      house = vdColor(VD_ROOF, (int)px - 40, (int)py - 16, (int)px, (int)py + 16) >= 8;
      if (house) dumpFrame("vd_plane");
    }
    label = millis() < labelUntil && !strcmp(labelBuf, "Sam's kitten came to visit!");
  }
  CHECK(plane && house, "a visit comes in on the paper plane, with a little house riding on it");
  CHECK(label && visitorUntil != 0 && millis() < flowersUntil, "then the visitor is by the house, the label says who came, and the flowers it left are held");
  CHECK(dCore.count[EV_VISIT_IN] == v0 + 1 && dCore.count[EV_MSG_IN] == m0, "one visit in the diary, and no message beside it");
  CHECK(msgLogN == 1 && msgLog[0].kind == 11 && (msgLog[0].flags & MSG_UNREAD) && !(msgLog[0].flags & MSG_MINE) && unreadCount(nullptr) == 1, "the mail has a row for it, unread, with its kind");
  CHECK(strcmp(sayText, "Ooh, flowers!") == 0, "and what the relay wrote for it to say about it is said");
  run(2500); dumpFrame("vd_arrived");
  // Again from the envelope
  run(9000); labelBuf[0] = 0; labelUntil = 0; flowersUntil = 0;
  CHECK(visitorUntil == 0, "(the visitor has gone)");
  float xp0 = xpF; playXpToday = 0; memset(playKindXp, 0, sizeof(playKindXp));
  tap(BADGE_X, BADGE_Y); run(100);
  CHECK(ui == UI_WORLD && unreadCount(nullptr) == 0 && inboxN + (waveT >= 0 ? 1 : 0) == 1, "tapping the envelope lines the unread visit up to play again");
  label = false;
  for (int i = 0; i < 300 && !label && !halted; i++) { lastMotionAt = millis(); run(100); label = millis() < labelUntil && !strcmp(labelBuf, "Sam's kitten came to visit!"); }
  CHECK(label && visitorUntil != 0 && millis() < flowersUntil, "and it plays again: the visitor, the label, the flowers");
  CHECK(dCore.count[EV_VISIT_IN] == v0 + 1 && xpF - xp0 < 1.0f, "without a second diary entry or a second point");
  run(9000);
  CHECK(inboxN == 0 && unreadCount(nullptr) == 0 && visitorUntil == 0, "and then it is over");
  // A visit and ordinary messages in one answer, from both friends
  for (auto l : { "w CCCCCC 7 50", "w BBBBBB 1 40", "w CCCCCC 14 30", "w BBBBBB 20 20" }) g_relay.waiting.push_back(l);
  std::set<std::string> seen;
  for (int i = 0; i < 8 * 60 * 10 && seen.size() < 4 && !halted; i++) { lastMotionAt = millis(); run(100); if (millis() < labelUntil) seen.insert(labelBuf); }
  CHECK(seen.count("An axolotl came to visit!") && seen.count("Sam's kitten sent a heart!") && seen.count("Sam's kitten waved hi!"), "visits and ordinary messages in one answer each show as what they are (a kind no version knows is still a wave)");
  CHECK(dCore.count[EV_VISIT_IN] == v0 + 3 && dCore.count[EV_MSG_IN] == m0 + 2, "and are counted as what they are");
}

// ---------- ordinary messages behave as before ----------
static void t_vd_ordinary() {
  vdBoot();
  int right = 0, quiet2 = 0, again = 0;
  for (int k = 0; k < MK_COUNT; k++) {
    vdCalm();
    VdDid d = vdArrive("BBBBBB", k);
    std::string want = std::string("Sam's kitten ") + MSG_GOT[k];
    if (vdGiftRight(d, k, true) && d.label == want && d.msgsIn == 1 && d.dayMsgs == 1) right++;
    else printf("      kind %d: label '%s', messages in %+d\n", k, d.label.c_str(), d.msgsIn);
    if (!d.visitor && d.visitsIn == 0) quiet2++;
    run(300); vdCalm();
    VdDid e = vdArrive("BBBBBB", k, true);
    if (vdGiftRight(e, k, false) && e.msgsIn == 0 && e.dayMsgs == 0 && e.label == want && !e.visitor) again++;
    run(200);
  }
  CHECK(right == MK_COUNT, "kinds 0 to 6 each show their own label, do their own thing once, earn one point and are one message in");
  CHECK(quiet2 == MK_COUNT, "none of them brings a visitor or counts as a visit");
  CHECK(again == MK_COUNT, "and played again they are the thing without the news, as before");
  for (int k : { 15, 16, 20, 31, 200, 255 }) {
    vdCalm(); VdDid d = vdArrive("BBBBBB", k);
    CHECK(vdGiftRight(d, MK_WAVE, true) && d.label == "Sam's kitten waved hi!" && d.msgsIn == 1 && !d.visitor && d.visitsIn == 0, "a kind from a version yet to come still shows as a wave");
  }
  { vdCalm(); VdDid d = vdArrive("BBBBBB", MK_SONG, false, "Desert Hum|523:340,0:170,659:340,784:680");
    CHECK(d.label == "Sam's kitten: \"Desert Hum\"" && d.dance && fabsf(d.fun - 2) < 0.001f, "a song with a tune written for it still shows the tune's name"); }
  { vdCalm(); VdDid d = vdArrive("BBBBBB", MK_SONG, false, "not a tune");
    CHECK(d.label == "Sam's kitten sent a song!" && d.dance, "and one whose tune cannot be read is still a song"); }
  { vdCalm(); VdDid d = vdArrive("ZZZZZZ", MK_HEART);
    CHECK(d.label == "A friend sent a heart!" && vdGiftRight(d, MK_HEART, true), "from someone not in the group: a friend, as before"); }
  { soundOn = true; vdCalm(); VdDid d = vdArrive("BBBBBB", MK_WAVE); soundOn = false;
    CHECK(d.notes == 2, "and there is no knock for a wave"); }
  { vdCalm(); vdLand("BBBBBB", MK_FART); CHECK(hopT < 0, "a fart still gets no hop");
    vdCalm(); vdLand("BBBBBB", 10); CHECK(hopT < 0, "(nor does a visit that left one)");
    vdCalm(); vdLand("BBBBBB", MK_HEART); CHECK(hopT >= 0, "(a heart does)"); }
}

// ---------- the mail ----------
static void t_vd_mail() {
  vdBoot();
  uint32_t e = epochNow();
  msgAdd("BBBBBB", 11, 0, e - 7200);                       // Sam's kitten came by and left flowers
  msgAdd("BBBBBB", 7, MSG_MINE, e - 3600);                 // we went to theirs and left nothing
  msgAdd("BBBBBB", MK_WAVE, 0, e - 60);                    // and an ordinary wave
  friendSel = 0; openThread(millis()); drawNow();
  dumpFrame("vd_mail");
  struct Row { std::string label; int mid; };
  std::vector<Row> rows;
  for (auto& d : sim::texts) {                             // (a frame or two were drawn: each card once)
    if ((d.t != "Visit" && d.t != "Wave") || !isBold(d)) continue;
    bool have = false; for (auto& r : rows) if (abs(r.mid - (d.iy0 + d.iy1) / 2) < 4) have = true;
    if (!have) rows.push_back({ d.t, (d.iy0 + d.iy1) / 2 });
  }
  std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.mid < b.mid; });
  CHECK(rows.size() == 3 && rows[0].label == "Visit" && rows[1].label == "Visit" && rows[2].label == "Wave", "the mail: a visit in, a visit out and a wave, each a card of its own, the visits labelled Visit");
  if (rows.size() == 3) {
    // theirs is on the left (its picture at 53), ours on the right (at 73); the pictures are twice the size of the icons
    int in = vdColor(VD_ROOF, 53 - 16, rows[0].mid - 16, 53 + 16, rows[0].mid + 16), out = vdColor(VD_ROOF, 73 - 16, rows[1].mid - 16, 73 + 16, rows[1].mid + 16);
    int wave = vdColor(VD_ROOF, 35, rows[2].mid - 16, 185, rows[2].mid + 16);
    CHECK(in > 60 && out > 60 && in == out, "each visit has the little house as its picture");
    CHECK(wave == 0, "and the wave has not");
    CHECK(vdColor({ 255, 120, 170 }, 35 + 88, rows[0].mid - 10, 35 + 108, rows[0].mid + 10) > 0 && vdColor({ 255, 120, 170 }, 55 + 88, rows[1].mid - 10, 55 + 108, rows[1].mid + 10) == 0,
          "the visit that left flowers shows the flowers beside the word; the one that left nothing shows nothing there");
  }
  { RoundFaults f = roundFaults(true); CHECK(f.textOut == 0, "everything written on it is inside the round screen's text area"); }
  // Every kind there could be in the ledger draws
  msgLogN = 0;
  for (int k = 0; k < 256; k++) {
    msgLogN = 0; msgAdd("BBBBBB", (uint8_t)k, k % 3 == 0 ? MSG_MINE : 0, e - 60); msgAdd("BBBBBB", (uint8_t)(255 - k), MSG_MINE | MSG_PENDING, e);
    drawNow();
    bool visit = isVisit(k);
    if (drew("Visit") != (visit || isVisit(255 - k))) { CHECK(false, "a row is labelled Visit exactly when it is one"); printf("      kind %d\n", k); break; }
  }
  CHECK(!halted && strcmp(msgLabel(7), "Visit") == 0 && strcmp(msgLabel(14), "Visit") == 0 && strcmp(msgLabel(15), "Wave") == 0 && strcmp(msgLabel(6), "Song") == 0 && strcmp(msgLabel(-1), "Wave") == 0 && strcmp(msgLabel(255), "Wave") == 0,
        "the mail draws a row of every kind from 0 to 255; what it has no name for is a wave");
  // An unread visit in the mail counts on the envelope and on the friend's page like any other
  msgLogN = 0; msgAdd("BBBBBB", 9, MSG_UNREAD, e - 30);
  ui = UI_WORLD; run(100);
  CHECK(unreadCount(nullptr) == 1 && unreadCount("BBBBBB") == 1, "an unread visit is counted as unread");
  friendSel = 0; openThread(millis()); run(100);
  CHECK(unreadCount(nullptr) == 0, "and opening that friend's mail reads it");
}

// ---------- the diary, and what its voice is told ----------
static void t_vd_diary() {
  vdBoot();
  CHECK(sizeof(DiaryCore) == 336 && sizeof(DiaryDay) == 8 && sizeof(DiaryNote) == 8 && sizeof(DiaryDays) == 484 && sizeof(DiaryLog) == 772 && DIARY_VER == 1 && DIARY_KINDS == 40,
        "the diary's saved blocks are the size they were, and call themselves the version they did");
  CHECK(EV_VISIT_OUT == 28 && EV_VISIT_IN == 29 && EV_FRIEND == 27 && EV_MSG_IN == 14 && EV_KINDS <= DIARY_KINDS, "the two new kinds of moment are on the end of the list, in the room that was kept for them");
  int days0 = vdDayMsgs();
  happened(EV_VISIT_OUT, -1, "BBBBBB"); happened(EV_VISIT_OUT, MK_HEART, "BBBBBB"); happened(EV_VISIT_IN, MK_BALL, "CCCCCC");
  CHECK(dCore.count[EV_VISIT_OUT] == 2 && dCore.count[EV_VISIT_IN] == 1 && dCore.first[EV_VISIT_OUT] && dCore.first[EV_VISIT_IN] && vdDayMsgs() == days0 + 3,
        "visits are counted each way, with when the first was, and with the day's messages");
  CHECK(dCore.count[EV_MSG_IN] == 0 && dCore.count[EV_MSG_OUT] == 0, "and are not counted as ordinary messages as well");
  CHECK(noteCount(EV_FRIEND) == 1 && noteOf(EV_FRIEND)->a == 0xCC && noteOf(EV_FRIEND)->b == 0xCCCC, "a friend whose first message is a visit gets its first-message moment");
  happened(EV_VISIT_IN, -1, "CCCCCC"); happened(EV_MSG_IN, MK_WAVE, "CCCCCC");
  CHECK(noteCount(EV_FRIEND) == 1, "once");
  happened(EV_VISIT_OUT, 2, "BBBBBB");
  CHECK(noteCount(EV_FRIEND) == 1, "(going to a friend's is not hearing from them)");
  // The words for its voice: the creature by its own name or its kind, never its owner
  char t[48]; Recent r;
  auto text = [&](int kind, int a, const char* who) { memset(&r, 0, sizeof(r)); r.kind = (uint8_t)kind; r.a = a; strlcpy(r.who, who, sizeof(r.who)); return recentText(r, t, sizeof(t)) ? std::string(t) : std::string("(nothing)"); };
  CHECK(text(EV_VISIT_OUT, -1, "BBBBBB") == "visited a kitten" && text(EV_VISIT_IN, -1, "BBBBBB") == "a kitten came to visit", "visited a kitten; a kitten came to visit");
  CHECK(text(EV_VISIT_OUT, MK_HEART, "BBBBBB") == "visited a kitten and left a heart" && text(EV_VISIT_IN, MK_SNACK, "CCCCCC") == "an axolotl visited and left a snack", "with what was left");
  CHECK(text(EV_VISIT_OUT, MK_FLOWERS, "BBBBBB") == "visited a kitten and left flowers" && text(EV_VISIT_IN, MK_FLOWERS, "BBBBBB") == "a kitten visited and left flowers", "flowers read right both ways");
  CHECK(text(EV_VISIT_IN, -1, "ZZZZZZ") == "a friend came to visit" && text(EV_VISIT_OUT, 99, "ZZZZZZ") == "visited a friend", "someone it does not know is a friend, and a thing it does not know is nothing");
  { bool clean = true, fits = true;
    strlcpy(friends[0].name, "Bartholomew Jr", sizeof(friends[0].name)); strlcpy(friends[0].pname, "Twelve;chars", sizeof(friends[0].pname));
    for (int k : { (int)EV_VISIT_OUT, (int)EV_VISIT_IN }) for (int a = -3; a < 12; a++) {
      std::string s = text(k, a, "BBBBBB");
      if (s.find("Bartholomew") != std::string::npos || s.find(';') != std::string::npos || s.find('~') != std::string::npos || s.find("Twelve chars") == std::string::npos) clean = false;
      if (s.size() > 40) { fits = false; printf("      too long: '%s'\n", s.c_str()); }
    }
    CHECK(clean, "its owner's name is in none of them, and nothing in a name can break up the list they travel in");
    CHECK(fits, "and each fits the 40 letters the relay keeps, with the longest name a creature can have");
    strlcpy(friends[0].name, "Sam", sizeof(friends[0].name)); friends[0].pname[0] = 0; }
  // In what goes to the relay
  talkIdleN = 0; recentN = 0; friendSel = 0;
  queueVisit(MK_SNACK, millis()); run(4000);
  { std::string ev = ctxPart(ctxOf(sim::relayPosts.back()), "ev");
    CHECK(ev.find("visited a kitten and left a snack") != std::string::npos, "the context for its voice tells of the visit it made");
    CHECK(sim::relayPosts.back().find("Sam") == std::string::npos || sim::relayPosts.back().find("&name=Sam") != std::string::npos, "(and names nobody's owner)"); }
  // A line of its own about it
  theirOwn();
  { int wrong = 0, none = 0;
    for (uint8_t k : { (uint8_t)EV_VISIT_IN, (uint8_t)EV_VISIT_OUT }) for (int n = 0; n < 20; n++) {
      ownFresh(); recentN = 0; lastTouchAt = millis(); recentAdd(k, -1, "BBBBBB", millis());
      char line[46];
      if (!ownLine(OWN_REMARK, line, sizeof(line))) { none++; continue; }
      int i = ownIndex(line);
      if (i < 0 || OWN[i].when != OW_AFTER || OWN[i].arg != k) wrong++;
    }
    CHECK(wrong == 0 && none == 0, "after a visit, either way, it has a line of its own about visits"); }
  { int first = -1; for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_AFTER && (OWN[i].arg == EV_VISIT_IN || OWN[i].arg == EV_VISIT_OUT)) { if (first < 0) first = i; } else if (first >= 0) first = -100000;
    CHECK(first >= 0 && OWN_N <= (int)sizeof(ownSaid), "those lines are the last in the list, so every line before them keeps its place in the saved list of lines said"); }
  // Serial key D prints it
  sim::serialOut.clear(); key('D'); run(100);
  CHECK(said("went visiting") && said("had a visitor") && !said("(null)") && !halted, "serial key D prints the two new kinds by name");
  diarySave(true);
  std::ofstream(sim::dir + "/vddiary.txt") << dCore.count[EV_VISIT_OUT] << " " << dCore.count[EV_VISIT_IN] << " " << vdDayMsgs() << " " << (int)dLog.n;
}
static void t_vd_diary2() {
  int out = 0, in = 0, msgs = 0, notes = 0; std::ifstream(sim::dir + "/vddiary.txt") >> out >> in >> msgs >> notes;
  vdBoot();
  CHECK(diaryOn && out == 4 && in == 2 && dCore.count[EV_VISIT_OUT] == out && dCore.count[EV_VISIT_IN] == in && vdDayMsgs() == msgs && dLog.n >= notes, "after a restart the diary has its visits, its day and its notes");
  CHECK(dCore.ver == DIARY_VER && dCore.kinds == DIARY_KINDS && sim::nvs["dcore"].size() >= sizeof(DiaryCore), "in a block of the same version and size as ever");
}

#define VISITS_DATA_TESTS \
  { "visits: data: what a toy tells the relay", { t_vd_body } }, \
  { "visits: data: house cards", { t_vd_cards } }, \
  { "visits: data: who is in the meeting place", { t_vd_here } }, \
  { "visits: data: sending a visit", { t_vd_send } }, \
  { "visits: data: a visit sent without WiFi, and a restart", { t_vd_later1, t_vd_later2 } }, \
  { "visits: data: a visit arriving", { t_vd_arrive } }, \
  { "visits: data: visitors nobody knows", { t_vd_strangers } }, \
  { "visits: data: a visit waits for the creature", { t_vd_waits } }, \
  { "visits: data: from the relay to the glass, and again", { t_vd_relay } }, \
  { "visits: data: ordinary messages as before", { t_vd_ordinary } }, \
  { "visits: data: the mail", { t_vd_mail } }, \
  { "visits: data: the diary and its voice", { t_vd_diary, t_vd_diary2 } },
