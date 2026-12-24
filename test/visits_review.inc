// Checks added after the independent review of the merged build (v0.11.20): one for each thing it found and had fixed.
// Included by tests.cpp after the three parts' own files, so their helpers can be used here.

// What a request says about this toy is the copy made before it was handed over, not whatever a picture has borrowed
static void t_vrev_self() {
  vdBoot();
  CHECK(vdSync(), "(a sync)");
  { const std::string& b = sim::relayPosts.back();
    CHECK(vdField(b, "&pet=") == std::to_string(petKind) && vdField(b, "&pal=") == std::to_string((int)petPal) && vdField(b, "&lv=") == std::to_string(level) &&
          vdField(b, "&sc=") == std::to_string(scene) && vdField(b, "&bs=") == std::to_string((int)bestScore), ("an ordinary sync says what is so: " + b).c_str()); }
  CHECK(!netSelf.fresh, "and the copy made for it is done with once it is back");
  int kPet = petKind, kLevel = level, kScene = scene; uint8_t kPal = petPal; uint16_t kBest = bestScore;
  petKind = PK_KITTEN; petPal = 2; level = 5; scene = SC_BEACH; bestScore = 321;
  netSelfSnap();                                         // the main loop hands a request over...
  petKind = PK_DINO; petPal = 4; level = 9; scene = SC_CITY; bestScore = 7;   // ...and a friend's house is being painted while it is built
  WiFi.mode(WIFI_STA); WiFi.begin();                     // (the radio up, as it is when the internet task builds a request)
  size_t p = sim::relayPosts.size(); friendSync();
  CHECK(sim::relayPosts.size() == p + 1, "(a request)");
  { const std::string& b = sim::relayPosts.back();
    CHECK(vdField(b, "&pet=") == "3" && vdField(b, "&pal=") == "2" && vdField(b, "&lv=") == "5" && vdField(b, "&sc=") == "2" && vdField(b, "&bs=") == "321",
          ("a request built while a friend's values are borrowed still says this toy's own: " + b).c_str()); }
  { std::string c = talkContext().c_str();
    CHECK(c.find("pet:kitten") != std::string::npos && c.find("scene:beach") != std::string::npos && c.find("lv:5") != std::string::npos, ("and so does what its voice is told: " + c).c_str()); }
  netSelf.fresh = false;
  p = sim::relayPosts.size(); friendSync();
  { const std::string& b = sim::relayPosts.back();
    CHECK(sim::relayPosts.size() == p + 1 && vdField(b, "&pet=") == "0" && vdField(b, "&lv=") == "9" && vdField(b, "&sc=") == "3", ("asked for straight from the main loop, with no copy, it reads the real ones: " + b).c_str()); }
  petKind = kPet; petPal = kPal; level = kLevel; scene = kScene; bestScore = kBest;
}

// At a friend's house a tap on its own creature is not a tap on the door behind it
static void t_vrev_door() {
  vscrBoot(5);
  CHECK(vscrArrive(0), "(at Sam's)");
  int q = visitQueued;
  tap(172, 178);
  CHECK(ui == UI_VISIT && visitQueued == q, "a tap low on its own creature, under the door: still there, nothing sent");
  tap(visitX + 8, VISIT_FLOOR - 26);
  CHECK(ui == UI_VISIT && visitQueued == q, "a tap on its own creature where it overlaps the door: still there");
  visitLayout(); { const Target* d = friendsTarget(VT_DOOR); CHECK(d != nullptr, "(the door)"); if (d) tap(d->x + d->w - 8, d->y + 10); }
  CHECK(ui == UI_WORLD && visitQueued == q + 1, "a tap on the door itself, clear of the creature: home, the visit sent");
}

// A visit that could not go into the queue is not counted as made
static void t_vrev_full() {
  vscrBoot(5);
  for (int i = 0; i < MAX_OUTBOX; i++) { strlcpy(outbox[i].who, friends[0].id, sizeof(outbox[0].who)); outbox[i].kind = MK_WAVE; }
  outboxN = MAX_OUTBOX;
  int log0 = msgLogN;
  CHECK(vscrArrive(0), "(at Sam's, five things already waiting to go out)");
  drawNow(); CHECK(vscrHas(VT_GIFT), "(the present is offered)");
  vscrPick(VT_DOOR); run(400);
  CHECK(ui == UI_WORLD && msgLogN == log0 && outboxN == MAX_OUTBOX, "home: nothing could be queued, and nothing was");
  CHECK(vscrArrive(0), "back at once");
  drawNow(); CHECK(vscrHas(VT_GIFT), "the present is offered again: that visit did not count as made");
  outboxN = 0;
  vscrPick(VT_DOOR); run(400);
  CHECK(ui == UI_WORLD && msgLogN == log0 + 1 && outboxN == 1, "with room in the queue the visit goes");
  CHECK(vscrArrive(0), "back again");
  drawNow(); CHECK(!vscrHas(VT_GIFT), "and now it is a second visit inside ten minutes: no present");
}

// Switched off at a friend's house: the visit still goes
static void t_vrev_off() {
  vscrBoot(5);
  CHECK(vscrArrive(0), "(at Sam's)");
  int log0 = msgLogN, q = visitQueued;
  sim::pwrKey = true; run(4000); sim::pwrKey = false;
  CHECK(halted, "(PWR held: it switches off)");
  CHECK(visitQueued == q + 1 && msgLogN == log0 + 1 && msgLog[msgLogN - 1].kind == MK_VISIT && (msgLog[msgLogN - 1].flags & MSG_PENDING), "and the visit is in the mail's list, waiting to go out");
}

// In the meeting place the way home is the sign itself, not the sky under it; and one stay has an end
static void t_vrev_sign() {
  meetBoot();
  enterMeet(millis()); meetStay(6000);
  CHECK(ui == UI_MEET, "(in the place)");
  tap(132, 78);
  CHECK(ui == UI_MEET, "a tap on the sun, just under the sign: still there");
  // looks are spaced from when the last one came back
  meetNextAt = millis(); meetNetDone(millis());
  CHECK((long)(meetNextAt - millis()) >= (long)MEET_GAP_MS - 1, "after a look comes back the next is at least two seconds off");
  meetLayout(); { const Target* b = friendsTarget(MT_BACK); CHECK(b != nullptr, "(the sign)"); if (b) tap(b->x + b->w / 2.0f, b->y + b->h / 2.0f); }
  CHECK(ui == UI_WORLD, "a tap on the sign: home");
}
static void t_vrev_stay() {
  meetBoot();
  enterMeet(millis());
  for (int i = 0; i < 19 * 6; i++) meetStay(10000);       // nineteen minutes, with somebody there the whole time
  CHECK(ui == UI_MEET && meetOpen, "nineteen minutes with a finger never far away: still there");
  for (int i = 0; i < 2 * 6 && ui == UI_MEET; i++) meetStay(10000);
  CHECK(ui == UI_WORLD, "past twenty: home, however much it is touched");
  run(4000);
  CHECK(!meetOpen && meetRadioOff(), "goodbye said and the radio off");
  enterMeet(millis()); meetStay(3000);
  CHECK(ui == UI_MEET, "and it can go straight back");
}

#define VISITS_REVIEW_TESTS \
  { "visits: review: a request says this toy's own values", { t_vrev_self } }, \
  { "visits: review: the door is not behind its own creature", { t_vrev_door } }, \
  { "visits: review: a visit that cannot be queued", { t_vrev_full } }, \
  { "visits: review: switched off at a friend's house", { t_vrev_off } }, \
  { "meet: review: the sign, and the quiet between looks", { t_vrev_sign } }, \
  { "meet: review: twenty minutes at the most", { t_vrev_stay } },

// (v0.11.21) The clock that came late: at start-up the weather and the relay answered but the internet clock did not
// answer in its five seconds. It used to stay in demo mode until the next full visit, twenty minutes on.
static void t_v1121_late_clock() {
  vdRelay(); onBattery();
  sim::ntpWorks = false;                                  // the clock does not answer in time at start-up
  bootLive(12); quiet(); run(2000);
  CHECK(haveWx && !timeOK && demoMode && !userDemo, "(started with the weather but no clock: demo mode)");
  size_t posts0 = sim::relayPosts.size();
  run(3UL * 60000UL);
  CHECK(sim::relayPosts.size() >= posts0 + 2 && demoMode && !timeOK, "while the clock still does not answer it stays as it is, and goes on visiting the relay each minute");
  sim::ntpWorks = true;                                   // now it would answer
  run(75000UL);
  CHECK(timeOK && !demoMode && !fastClock && !autoWeather, "the clock answers: live within one visit for waves, not twenty minutes later");
  CHECK(said("Clock set."), "and it says so once on the serial line");
  CHECK(weather == pickWeather(), "with the real weather it already had");
}
// The answer that arrives by itself after the five seconds (the usual case on a board): found at the next visit
static void t_v1121_arrived() {
  vdRelay(); onBattery();
  sim::ntpWorks = false;
  bootLive(12); quiet(); run(2000);
  CHECK(haveWx && !timeOK && demoMode, "(started with the weather but no clock)");
  sim::clockSet = true;                                   // the answer came in by itself a moment later; nobody asked again
  run(75000UL);
  CHECK(timeOK && !demoMode, "found at the next visit: live");
}
// Demo mode switched on by hand is left alone, and a toy with a clock asks nothing extra
static void t_v1121_by_hand() {
  vdRelay(); onBattery();
  sim::ntpWorks = false;
  bootLive(12); quiet(); run(2000);
  userDemo = true;                                        // (as key x leaves it)
  sim::ntpWorks = true; run(75000UL);
  CHECK(timeOK && demoMode, "demo mode chosen by hand stays, clock or no clock");
}

#undef VISITS_REVIEW_TESTS
#define VISITS_REVIEW_TESTS \
  { "visits: review: a request says this toy's own values", { t_vrev_self } }, \
  { "visits: review: the door is not behind its own creature", { t_vrev_door } }, \
  { "visits: review: a visit that cannot be queued", { t_vrev_full } }, \
  { "visits: review: switched off at a friend's house", { t_vrev_off } }, \
  { "meet: review: the sign, and the quiet between looks", { t_vrev_sign } }, \
  { "meet: review: twenty minutes at the most", { t_vrev_stay } }, \
  { "v0.11.21: the clock that came late", { t_v1121_late_clock, t_v1121_arrived, t_v1121_by_hand } },
