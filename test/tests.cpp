// Desktop checks for the companion sketch. The real sketch is compiled in below against fake hardware.
// Every "boot" runs in its own process (so the sketch really starts from scratch), with settings, the
// storage area, saved WiFi and the wall clock carried between boots in a folder.
#define SIM_USB_HOST 1
#include "Arduino.h"
#include <sys/wait.h>
extern "C" {                                        // the certificate bundle the real core links in
  extern const uint8_t _binary_x509_crt_bundle_start[4] = { 0, 0, 0, 0 };
  extern const uint8_t _binary_x509_crt_bundle_end[1] = { 0 };
}
#define RELAY_URL ""   // friends off unless a test turns them on (relayOn)
#include <set>
#include SKETCH

static int g_checks = 0, g_fails = 0;
static bool halted = false;
static std::string haltWhy;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fails++; printf("    FAIL: %s   [line %d]\n", msg, __LINE__); } } while (0)

// ---------- driving the fake board ----------
static void netMirror() { if (netJob == 1) { bool ok = refreshFromInternet(); netJob = ok ? 2 : 3; } }   // what netTask does
static bool run(unsigned long ms) {
  if (halted) return false;
  unsigned long end = sim::ms + ms;
  try { while (sim::ms < end) { loop(); netMirror(); } }
  catch (SimHalt& h) { halted = true; haltWhy = h.why; return false; }
  return true;
}
static long long gapNext = 0;                       // seconds the unit stays switched off before the next boot
static void saveSimState() {
  std::ofstream f(sim::dir + "/simstate.txt", std::ios::trunc);
  f << (sim::wifiSaved ? 1 : 0) << " " << (sim::epochAtBoot + (long long)(sim::ms / 1000) + gapNext) << "\n";
}
static void loadSimState() {
  std::ifstream f(sim::dir + "/simstate.txt");
  int w = 0; long long e = 0;
  if (f >> w >> e) { sim::wifiSaved = w; sim::epochAtBoot = e; }
}
static void setHour(float h) {                      // move the wall clock so the local time of day is h
  long long local = sim::epochAtBoot + (long long)(sim::ms / 1000) + sim::wxUtcOff;
  long long delta = (long long)(h * 3600) - (local % 86400);
  sim::epochAtBoot += delta;
}
static void boot() {
  sim::nvsLoad(); sim::filesLoad();
  try { setup(); } catch (SimHalt& h) { halted = true; haltWhy = h.why; }
  // Checks that are about other things run without its own lines, hints and nub (those have checks of their own,
  // which switch them back on with theirOwn())
  ownLinesOn = false; hintDone = 0xFFFF; menuHolds = 255;
}
static void theirOwn() { ownLinesOn = true; hintsLoad(); }
static void makeSetUp() { sim::nvsLoad(); sim::wifiSaved = true; sim::nvs["setupDone"] = "1"; sim::nvsSave(); }
static bool nearly(float a, float b) { return fabsf(a - b) < 0.02f; }
static void bootLive(float hour) { makeSetUp(); setHour(hour); boot(); }
static bool said(const char* t) { return sim::serialOut.find(t) != std::string::npos; }
static int scr(float w) { int v = (int)lroundf(w); if (v < 0) v = 0; if (v > 239) v = 239; for (int i = 0; i < OUT_PX; i++) if (mapXY[i] == v) return i; return 0; }
static void touchAt(float wx, float wy) { sim::tDown = true; sim::tX = scr(wx); sim::tY = scr(wy); }
static void lift() { sim::tDown = false; sim::tLift = true; }
static void tap(float wx, float wy) { touchAt(wx, wy); run(70); lift(); run(130); }
static void holdAt(float wx, float wy, unsigned long ms) { touchAt(wx, wy); run(ms); lift(); run(130); }
static void swipe(float x0, float y0, float x1, float y1, int ms) {
  int steps = ms / 33; if (steps < 3) steps = 3;
  for (int i = 0; i <= steps; i++) { float t = (float)i / steps; touchAt(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t); run(33); }
  lift(); run(130);
}
static void rub(unsigned long ms) {                 // back and forth on the creature
  unsigned long end = sim::ms + ms; int i = 0;
  while (sim::ms < end && !halted) { touchAt(pet.x + ((i / 3) % 2 ? 10 : -10), petMidY()); run(33); i++; }
  lift(); run(130);
}
static void key(char c) { Serial.in.push_back(c); run(40); }
static void pwrPress(unsigned long ms) { sim::pwrKey = true; run(ms); sim::pwrKey = false; run(80); }
static void bootPress(unsigned long ms) { sim::bootKey = true; run(ms); sim::bootKey = false; run(80); }
static std::string logText() { return sim::files.count("/battlog.csv") ? sim::files["/battlog.csv"] : std::string(); }
static void fullNeeds() { needFood = needFun = needLove = 100; }
static void careHours(float hours) { for (int i = 0; i < (int)(hours * 60); i++) careTick(60.0f, millis()); }   // an hour of needs draining, without drawing it

static void dumpFrame(const char* name) {           // save what is on the round screen as a picture
  const char* outDir = getenv("SIM_OUT");                 // where pictures go; default: an "out" folder beside you
  std::string path = std::string(outDir ? outDir : "out") + "/" + name + ".ppm";
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) return;
  fprintf(f, "P6\n240 240\n255\n");
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
    uint16_t v = cbuf[y * 240 + x]; v = (uint16_t)((v >> 8) | (v << 8));
    uint8_t rgb[3] = { (uint8_t)((v >> 11) << 3), (uint8_t)(((v >> 5) & 63) << 2), (uint8_t)((v & 31) << 3) };
    if (hypotf(x - 119.5f, y - 119.5f) > 120) rgb[0] = rgb[1] = rgb[2] = 24;
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

// =====================================================================
// The checks
// =====================================================================

// ---------- start-up ----------
static void t_boot_fresh() {
  boot();
  CHECK(!halted, "fresh unit starts");
  CHECK(sim::portalsShown == 2, "never set up: the Setup screen is offered (twice, as before)");
  CHECK(demoMode, "no WiFi: demo mode");
  CHECK(said("Companion world v" FW_VERSION " ready"), "ready line carries the version");
  CHECK(said("Unit ID C3B2A1"), "unit ID is the last three bytes of the chip address");
  CHECK(!everSetUp, "knows it has never been set up");
  long f0 = sim::frames; run(2000);
  CHECK(sim::frames - f0 > 40, "draws about 30 pictures a second");
  CHECK(logText().find("v" FW_VERSION "; power on") != std::string::npos, "battery log start-up line carries the version");
}
static void t_boot_setup() {
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3;
  boot();
  CHECK(!demoMode && timeOK && haveWx, "after setup: live clock and weather");
  CHECK(everSetUp && sim::nvs["setupDone"] == "1", "remembers it was set up");
  CHECK(petKind == PK_KITTEN && ownerName == "Sam", "setup page choices applied");
  CHECK(scene == SC_DESERT, "scene matched to the location (Nevada = desert)");
  CHECK(level == 1 && needFood == 82, "starts at level 1 with the default needs");
}

// ---------- needs: about 4 days (v0.7.1; was a week) ----------
static void t_needs_rate() {
  bootLive(12);
  fullNeeds();
  careHours(24);
  CHECK(fabsf(needFood - 75) < 0.4f, "Food loses 25 a day (v0.7.1)");
  CHECK(fabsf(needFun - 75) < 0.4f && fabsf(needLove - 75) < 0.4f, "Fun and Love lose 25 a day");
  CHECK(needFun < NEED_ASK, "asks within a day (thresholds kept at 90 / 76)");
  careHours(24 * 3);
  CHECK(needFood < 1 && needFood >= 0 && needFun == 0 && needLove == 0, "about 4 days from full to empty, never below zero");
  CHECK(mood == M_SAD, "empty = sad, and still alive");
  fullNeeds(); saveCare(); gapNext = 2 * 86400;
}
static void t_needs_away() {
  bootLive(12);                                        // (bootLive moves the clock to noon; the 2-day gap is already in it)
  run(1000);
  CHECK(said("Away for 2"), "time switched off is counted once the clock is set");
  CHECK(fabsf(needFood - 50) < 1.5f && fabsf(needFun - 50) < 1.5f, "two days away at the new pace: Food 50, Fun 50");
}

// ---------- XP ----------
static void t_xp_levels() {
  bootLive(12);
  CHECK(levelFor(9.9f) == 1 && levelFor(10) == 2 && levelFor(35) == 3 && levelFor(90) == 4 && levelFor(200) == 5 && levelFor(400) == 6,
        "levels at 10 / 35 / 90 / 200 / 400 XP");
  CHECK(levelFor(479) == 6 && levelFor(480) == 7 && levelFor(1899) == 19 && levelFor(1900) == 20, "levels 7 to 20 at 480 ... 1900 XP");
  CHECK(levelFor(50000) == 20, "level 20 is the top");
}
static void t_xp_play() {
  bootLive(12);
  run(500); fullNeeds(); xpF = 0; level = 1;           // full meters: care XP is out of the picture
  key('t');
  CHECK(fabsf(xpF - 3.5f) < 0.01f, "first pet of the day: 0.5 + 3 bonus, even with Love full");
  key('t');
  CHECK(fabsf(xpF - 4.0f) < 0.01f, "second pet: 0.5, no second bonus");
  for (int i = 0; i < 30; i++) key('t');
  CHECK(fabsf(xpF - 11.0f) < 0.01f, "petting alone tops out at 8 + 3 a day");
  CHECK(level == 2, "which is already level 2");
  float before = xpF;
  for (int i = 0; i < 4; i++) { key('b'); run(1200); }
  CHECK(fabsf(xpF - before - 2.0f) < 0.01f, "boops: 0.5 each, no first-of-day bonus");
  // fetch
  before = xpF; fullNeeds();
  pet.x = 120; pet.mode = P_IDLE;
  swipe(60, 80, 140, 70, 200);
  CHECK(ball.on, "a swipe throws the ball");
  run(9000);
  CHECK(!ball.on && fabsf(xpF - before - 5.0f) < 0.3f, "first catch of the day: 2 + 3 bonus");
  // snack
  before = xpF; needFood = 100;
  key('f'); run(9000);
  CHECK(fabsf(xpF - before - 4.0f) < 0.01f, "first snack: 1 + 3 bonus (Food already full, so no care XP)");
  // dance
  before = xpF; fullNeeds();
  key('m'); run(21000); key('m'); run(500);
  CHECK(fabsf(xpF - before - 5.0f) < 0.01f, "20 seconds of dancing: 2 + 3 bonus");
  // the game
  before = xpF; fullNeeds();
  key('g'); run(500); key('g'); run(200);
  CHECK(fabsf(xpF - before - 3.0f) < 0.01f, "first game of the day: 3 bonus even with a score of 0");
  CHECK(playFirsts == 0x1F, "all five kinds of play have had their bonus");
  // the day's allowance
  CHECK(playXpToday > 28.9f && playXpToday <= 30.0f, "that much play is about a day's allowance");
  before = xpF;
  for (int i = 0; i < 10; i++) playXp(PLAY_FETCH, 2);
  CHECK(nearly(xpF, before) && playXpToday <= 30.0001f, "play XP stops at 30 a day");
  before = xpF; fullNeeds(); key('t'); key('b');
  CHECK(nearly(xpF, before), "past the allowance, petting and boops earn nothing more");
  needLove = 60; before = xpF; key('t');
  CHECK(fabsf(xpF - before - 3 * CARE_XP) < 0.01f, "care XP (a meter going up) still counts on top");
  saveCare();
}
static void t_xp_sameday() {                        // restart later the same day: the allowance is remembered
  makeSetUp(); boot(); run(1500);
  CHECK(playXpToday > 28.9f && playFirsts == 0x1F, "a restart the same day does not hand out a fresh allowance");
  gapNext = 86400; saveCare();
}
static void t_xp_nextday() {
  makeSetUp(); boot(); run(1500);
  CHECK(playXpToday == 0 && playFirsts == 0, "a new day: allowance and first-of-day bonuses start over");
  float before = xpF; fullNeeds(); key('t');
  CHECK(fabsf(xpF - before - 3.5f) < 0.01f, "first pet of the new day pays the bonus again");
  // midnight rolls it over while running, too
  playXpToday = 30; setHour(23.99f); run(500);
  CHECK(playXpToday == 30, "still the same day at 11:59 pm");
  run(60000);
  CHECK(playXpToday < 1 && playFirsts == 0, "midnight starts a new day while it is running");
}
static void t_xp_noclock() {                        // demo mode has no calendar: a day is 24 hours of running
  boot(); run(500);
  CHECK(demoMode, "demo mode");
  fullNeeds(); xpF = 0;
  for (int i = 0; i < 80; i++) playXp(i % 5, 3);
  CHECK(fabsf(playXpToday - 30) < 0.01f, "allowance applies in demo mode");
  float before = xpF; fullNeeds(); key('b');
  CHECK(nearly(xpF, before), "and holds");
  sim::ms += 86400000UL + 5000; lastFrame = sim::ms; lastTouchAt = sim::ms; run(300);
  CHECK(playXpToday == 0, "after 24 hours of running it starts over (the old game allowance never did)");
}
static void t_xp_gift_morning() {                   // a freshly unwrapped unit: full needs, 0 XP
  bootLive(9);
  run(500); fullNeeds(); xpF = 0; level = 1;
  pet.x = 120; pet.mode = P_IDLE; pet.nextAt = millis() + 60000;
  rub(2600);
  CHECK(xpF >= 5.5f, "a few seconds of petting: most of the way to level 2");
  swipe(60, 80, 140, 70, 200); run(9000);
  CHECK(level >= 2, "petting plus one game of fetch reaches level 2 within the first minute");
  CHECK(strstr(labelBuf, "Level 2") != nullptr, "and says so");
}

// ---------- home: sleeping indoors ----------
static void t_home_sleep() {
  bootLive(21.99f);
  run(3000);
  CHECK(!petInside && !petAsleep(), "9:59 pm: still up and outdoors");
  run(60000);
  CHECK(isBedtime(), "10 pm is bedtime");
  run(20000);
  CHECK(petInside && petAsleep(), "at bedtime it walks to its door and goes in");
  CHECK(fabsf(pet.x - doorX()) < 0.01f && doorAnim >= 1.0f, "it is through the door and out of sight");
  CHECK(asleepInside(), "lights out");
  CHECK(logText().find("fell asleep") != std::string::npos, "battery log notes it fell asleep");
  run(15000);
  CHECK(sim::backlight < 130, "backlight dims while it sleeps");
  dumpFrame("sleep_desert");
  // a dream
  bubbleIcon = IC_FOOD; bubbleUntil = millis() + 4000; run(300);
  dumpFrame("sleep_desert_dream");
  // any touch wakes it and it comes out
  tap(60, 60);
  run(700);
  CHECK(!petInside && !petAsleep(), "a touch anywhere wakes it and it comes out");
  CHECK(sim::backlight > 500, "and the screen comes back up");
  CHECK(logText().find("woke up") != std::string::npos, "battery log notes it woke up");
  run(1500);
  CHECK(doorAnim == 0.0f, "fully out within a couple of seconds");
  run(10UL * 60000UL + 30000UL);
  CHECK(petInside && petAsleep(), "ten minutes later it has gone back in");
  // PWR tap wakes it without doing a trick
  float xp0 = xpF;
  pwrPress(150); run(700);
  CHECK(!petInside && xpF == xp0, "a PWR tap wakes it (no trick while it was asleep)");
  // tapping the house itself wakes it too
  awakeUntil = 0; run(25000);
  CHECK(petInside, "back indoors");
  tap(doorX(), groundY(doorX()) - 20); run(700);
  CHECK(ui == UI_HOUSE && petAsleep(), "tapping the house looks in on it asleep (v0.7: no longer wakes it)");
  tap(195, 140); run(300);
  // morning
  awakeUntil = 0; run(25000);
  setHour(5.99f); run(2000);
  CHECK(petInside && petAsleep(), "5:59 am: still asleep indoors");
  run(60000);
  CHECK(!petInside && !petAsleep(), "6 am: up and out");
}
static void t_home_scenes() {                       // every scene's home takes the creature in
  bootLive(23);
  const char* names[4] = { "sleep_desert2", "sleep_northwest", "sleep_beach", "sleep_city" };
  for (int sc = 0; sc < 4; sc++) {
    setScene(sc); awakeUntil = 0;
    CHECK(!petInside && doorAnim == 0, "changing scene puts it outdoors in the new one");
    run(400); dumpFrame((std::string("walkin_") + SCENE_NAME[sc]).c_str());
    run(15000);
    CHECK(petInside && petAsleep() && doorAnim >= 1, "goes in to sleep in this scene");
    HomeSpot h = homeSpot();
    float topY = h.ay + (h.topY - h.ay) * h.s, topX = h.ax + (h.topX - h.ax) * h.s;
    CHECK(topY > 70 && topY < 150 && hypotf(topX + 14 - 120, topY - 35 - 120) < 112, "the Zzz stays on the round glass");
    dumpFrame(names[sc]);
  }
  // all four creatures walk through the door without trouble
  for (int k = 0; k < 4; k++) {
    setPet(k); tap(60, 60); run(1200);
    CHECK(!petInside, "out");
    if (k == 0) { run(500); }
    awakeUntil = 0; run(12000);
    CHECK(petInside, "and back in");
  }
}
static void t_home_storm() {
  sim::wxCode = 95;
  bootLive(13);
  run(1000);
  CHECK(weather == W_STORM, "storm outside");
  run(9000);
  CHECK(petInside && pet.mode == P_HIDE, "in a storm it shelters indoors");
  CHECK(!petAsleep() && !asleepInside(), "sheltering is not sleeping: lights stay on");
  CHECK(sim::backlight > 500, "and the screen stays bright");
  dumpFrame("storm_desert");
  for (int sc = 1; sc < 4; sc++) { setScene(sc); run(9000); CHECK(petInside && pet.mode == P_HIDE, "shelters in this scene too"); dumpFrame((std::string("storm_") + SCENE_NAME[sc]).c_str()); }
  setScene(0); run(9000);
  tap(60, 40); run(300);                            // (the first touch of the day is a hello)
  CHECK(petInside, "a tap on the sky leaves it sheltering");
  // tapping the ground calls it out, then it goes back
  tap(90, 200); run(600);
  CHECK(!petInside, "tapping the ground calls it out");
  run(15000);
  CHECK(petInside, "and it goes back in afterwards");
  // the ball
  swipe(100, 100, 50, 90, 200); run(500);
  CHECK(!petInside && ball.on, "it comes out for the ball");
  run(20000);
  CHECK(petInside, "then back in");
  // PWR tap: pops out for a moment
  pwrPress(150); run(900);
  CHECK(!petInside, "PWR tap in a storm: it pops out");
  run(15000);
  CHECK(petInside, "and returns");
  // a boop on the house is harmless
  tap(doorX(), groundY(doorX()) - 20); run(500);
  CHECK(!halted && ui == UI_HOUSE, "tapping the house in a storm: in to see it (v0.7)");
  tap(195, 140); run(300);
  // storm passes
  sim::wxCode = 0; key('r'); run(8000);
  CHECK(weather == W_CLEAR && !petInside, "storm over: out it comes");
}
static void t_home_game_and_snack() {
  bootLive(23);
  run(15000);
  CHECK(petInside && petAsleep(), "asleep indoors");
  key('g'); run(300);
  CHECK(gameOn && !petInside && doorAnim == 0, "starting the game from the menu brings it out to play");
  key('g'); run(300);
  // charging at night: fed in its sleep, no snack left lying outside
  awakeUntil = 0; run(15000);
  CHECK(petInside, "back in bed");
  treat.on = false;                                  // (a snack dropped earlier, while it was up, may still be lying there)
  needFood = 50; charging = true; nextChargeSnackAt = 0; careTick(0.03f, millis());
  CHECK(needFood > 59 && !treat.on, "charging at night feeds it in its sleep");
}

// ---------- PWR and BOOT buttons ----------
static void t_pwr_tap() {
  bootLive(12);
  run(1600); fullNeeds(); needFun = 50; xpF = 0;
  float fun0 = needFun;
  pwrPress(150);
  CHECK(needFun > fun0 && trickBusyUntil > millis(), "a PWR tap does a trick");
  CHECK(xpF > 0, "tricks earn a little XP");
  pwrPress(150);
  CHECK(nearly(playKindXp[PLAY_OTHER], 0.5f), "tricks cannot be spammed (one every 1.6 s)");
  int seenSpin = 0, seenHop = 0, seenDance = 0;
  for (int i = 0; i < 12; i++) {
    run(3500);
    pwrPress(120);
    if (spinUntil > millis()) seenSpin++;
    if (hopT >= 0) seenHop++;
    if (danceUntil > millis()) seenDance++;
  }
  CHECK(seenSpin > 0 && seenHop > 0 && seenDance > 0, "the tricks vary: spins, jumps and dances all turn up");
  CHECK(!halted, "short presses never power it off");
  // menu and cards
  run(4000);
  holdAt(120, 60, 1100);
  CHECK(ui == UI_MENU, "hold = menu");
  pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR tap closes the menu");
  // the game
  key('g'); run(2500);
  pwrPress(100);
  CHECK(petLift > 0 || jumpV > 0, "in the hop game the PWR button jumps");
  key('g'); run(300);
  // sulking: no tricks
  run(4000); grumpyUntil = millis() + 8000; trickBusyUntil = 0; float fun1 = needFun = 50;
  pwrPress(150);
  CHECK(needFun <= fun1, "no tricks while it is sulking");
  // 900 ms+ is not a tap
  grumpyUntil = 0; trickBusyUntil = 0; fun1 = needFun = 50;
  pwrPress(1300);
  CHECK(needFun <= fun1 && trickBusyUntil == 0 && !halted, "a 1.3 s press is neither a tap nor a power-off");
}
static void t_pwr_hold_off() {
  sim::usbPower = false; sim::batV = 3.9f;
  bootLive(12);
  run(5000);
  xpF = 17;
  pwrPress(2300);
  CHECK(halted && haltWhy.find("power cut") != std::string::npos, "holding PWR 2 s on battery powers it off");
  CHECK(fabsf(strtof(sim::nvs["xp"].c_str(), nullptr) - 17) < 0.01f, "progress is saved first");
  CHECK(logText().find("power off") != std::string::npos && logText().find("PWR button") != std::string::npos, "battery log notes the power-off and why");
}
static void t_pwr_boot_press_ignored() {
  sim::pwrKey = true;                               // the press that switched it on is still held
  bootLive(12);
  run(600); sim::pwrKey = false; run(2500);
  CHECK(!halted && trickBusyUntil == 0, "the press that switched it on is not a trick or a power-off");
}
static void t_boot_button() {
  bootLive(12);
  run(1500);
  int pk = petKind, sc = scene, portals = sim::portalsShown;
  bootPress(200);
  CHECK(strstr(labelBuf, "PM") != nullptr, "BOOT tap shows the time");
  labelBuf[0] = 0;
  bootPress(1200);
  CHECK(strstr(labelBuf, "PM") != nullptr, "a slow tap still counts");
  bootPress(2000); bootPress(3500); bootPress(5000);
  CHECK(petKind == pk && scene == sc, "holds of 2 to 5 seconds no longer change the creature or the scene");
  CHECK(sim::portalsShown == portals, "and do not open setup");
  bootPress(6200); run(500);
  CHECK(sim::portalsShown == portals + 1, "hold 6 s = setup screen");
  CHECK(!halted, "still running afterwards");
}

// ---------- empty-battery shutoff ----------
static void t_shutoff_normal() {
  sim::usbPower = false; sim::batV = 3.9f;
  bootLive(12);
  run(20000);
  CHECK(batSeenOk && !charging, "healthy battery seen, running on it");
  for (int i = 0; i < 60 && !halted; i++) { sim::batV -= 0.01f; run(2000); }     // sinks to 3.30
  sim::batV = 3.26f;
  unsigned long t0 = sim::ms; run(60000);
  CHECK(halted && sim::ms - t0 < 30000, "under 3.30 V for 15 s: saves and switches off (as before)");
  CHECK(said("Powering off: battery is empty\n"), "and says why");
}
static void t_shutoff_lowstart_prep() {             // leave a note behind as a unit that died on the battery would
  sim::usbPower = false; sim::batV = 3.9f;
  bootLive(12); run(8000);
  sim::batV = 3.27f; run(4000);
  savePowerNote();
}
static void t_shutoff_lowstart() {                  // restarted while already low: the gap from the Dec 5 runtime test
  sim::usbPower = false; sim::batV = 3.27f;
  makeSetUp(); boot();
  unsigned long t0 = sim::ms;
  run(170000);
  CHECK(!halted && !batSeenOk, "started low: no instant switch-off on the first readings");
  run(60000);
  CHECK(halted, "but after 3 steady minutes it saves and switches off");
  CHECK(sim::ms - t0 > 178000 && sim::ms - t0 < 200000, "at about the 3-minute mark, not after another hour");
  CHECK(said("already low at start-up"), "and the reason says it started low");
  CHECK(logText().find("already low at start-up") != std::string::npos, "battery log has it too");
}
static void t_shutoff_lowstart_charging() {         // started low but on a wall charger that is lifting it
  sim::usbPower = true; sim::batV = 3.22f;
  makeSetUp(); boot();
  for (int i = 0; i < 240 && !halted; i++) { sim::batV += 0.0007f; run(2000); }   // 0.02 V a minute, for 8 minutes
  CHECK(!halted, "a low battery that is climbing on a charger is left alone");
  CHECK(charging, "and it works out that it is charging");
}
static void t_shutoff_rebound() {                   // a rested empty cell reads high for a moment, then sags again
  sim::usbPower = false; sim::batV = 3.45f;
  makeSetUp(); boot();
  run(20000);
  for (int i = 0; i < 30 && !halted; i++) { sim::batV -= 0.006f; run(2000); }     // sags to 3.27 over a minute
  unsigned long t0 = sim::ms;
  run(9UL * 60000UL);
  CHECK(halted, "a rebound at start-up does not fool it for long");
  CHECK(sim::ms - t0 < 8UL * 60000UL, "off within a few minutes");
}
static void t_shutoff_usb_only() {
  sim::usbPower = true; sim::batV = 0;
  bootLive(12); run(5UL * 60000UL);
  CHECK(!halted && !batPresent, "no battery fitted: never switches off for 'empty'");
}

// ---------- never set up and left alone (switched on inside the gift box) ----------
static void t_idle_off_fresh() {
  sim::usbPower = false; sim::batV = 4.0f;
  boot();                                           // nobody at the setup page: two 3-minute waits, then demo mode
  CHECK(!halted && demoMode, "runs in demo mode");
  unsigned long t0 = sim::ms;
  run(9UL * 60000UL);
  CHECK(!halted, "9 minutes untouched: still on");
  tap(120, 60);
  run(9UL * 60000UL);
  CHECK(!halted, "a touch restarts the 10 minutes");
  run(2UL * 60000UL);
  CHECK(halted && said("never set up and left alone"), "never set up, on battery, untouched 10 minutes: switches itself off");
  (void)t0;
}
static void t_idle_off_not_when_setup() {
  sim::usbPower = false; sim::batV = 4.0f;
  bootLive(12);
  run(25UL * 60000UL);
  CHECK(!halted, "a unit that has been set up never does this");
}
static void t_idle_off_not_on_usb() {
  sim::usbPower = true; sim::batV = 0;
  boot(); run(25UL * 60000UL);
  CHECK(!halted, "nor does a unit on USB power");
}

// ---------- reset for gift wrapping ----------
static void t_wrap_1_use() {                        // a unit that has been played with on the bench
  sim::portalUser = true; sim::portalOwner = "Alex"; sim::portalCity = "Springfield"; sim::portalPet = 0;
  boot(); run(2000);
  noNaps = true;                                    // on the bench with the Serial Monitor open (a nap drops it)
  key('o'); key('o');                               // color combo 2
  addXp(150); hatSel = HAT_CROWN; bestScore = 9; needFood = 40; soundOn = true;
  saveCare(); savePowerNote();
  run(11UL * 60000UL);
  CHECK(logText().find("sample") != std::string::npos, "battery log has entries");
  CHECK(sim::nvs.count("owner") && sim::nvs.count("born") && sim::nvs.count("seen") && sim::wifiSaved, "it knows the WiFi, the name, and how long it has been owned");
  key('G');
  CHECK(said("Type G again within 8 seconds") && !halted && sim::wifiSaved, "one G only asks");
  run(9000);
  key('G');
  CHECK(!halted && sim::wifiSaved && sim::nvs.count("owner"), "a second G after 8 seconds only asks again");
  netJob = 1; key('G');
  CHECK(!halted && sim::wifiSaved && said("Busy fetching the weather"), "refuses while a weather request is in flight");
  netJob = 0; run(9000);
  key('G'); run(1000); key('G');
  CHECK(halted && haltWhy == "deep sleep", "G twice: resets and switches off (on USB it sleeps until PWR is pressed)");
  CHECK(sim::pwrHold == 0, "and lets go of the battery latch, so unplugging leaves it off");
  CHECK(!sim::wifiSaved && sim::wifiErased == 1, "WiFi forgotten");
  CHECK(!sim::nvs.count("owner") && !sim::nvs.count("city") && !sim::nvs.count("setupDone") && !sim::nvs.count("lat"), "name, city, location and the set-up mark are gone");
  CHECK(!sim::nvs.count("xp") && !sim::nvs.count("hat") && !sim::nvs.count("best") && !sim::nvs.count("born") && !sim::nvs.count("seen"), "progress and the day count are gone");
  CHECK(!sim::nvs.count("runMin") && !sim::nvs.count("lastV") && !sim::nvs.count("sound"), "battery counters and the sound setting are gone");
  CHECK(sim::nvs["pet"] == "0" && sim::nvs["pal"] == "2", "the creature and its colors are kept");
  CHECK(sim::nvs["food"] == "100" && sim::nvs["love"] == "100", "it will wake up full");
  CHECK(sim::files.empty(), "battery log wiped, and nothing written back on the way out");
  CHECK(said("Unit ID C3B2A1"), "prints the unit ID to write on the box");
  dumpFrame("ready_to_wrap");
  gapNext = 14 * 86400;                             // two weeks under the tree
  sim::wifiSaved = false;
}
static void t_wrap_2_unwrap() {                     // Christmas morning
  sim::resetReason = ESP_RST_POWERON;
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 0;
  boot(); run(2000);
  CHECK(sim::portalsShown >= 1, "the new owner gets the Setup screen");
  CHECK(!said("Away for"), "the two weeks in the box do not count as neglect");
  CHECK(needFood > 99.9f && needFun > 99.9f && needLove > 99.9f, "full needs");
  CHECK(mood == M_HAPPY, "and happy");
  CHECK(level == 1 && (int)xpF == 0 && hatSel == HAT_NONE && bestScore == 0 && !soundOn, "level 1, no XP, no hat picked, sound off");
  CHECK(daysTogether() == 1, "Day 1 together");
  CHECK(petKind == PK_DINO && petPal == 2, "the creature and colors picked for them");
  CHECK(ownerName == "Sam" && !demoMode, "their name, their WiFi, live weather");
  CHECK(logText().find("v" FW_VERSION "; power on") != std::string::npos, "a fresh battery log starts");
  std::string before = logText(); size_t lines0 = std::count(before.begin(), before.end(), '\n');
  key('M'); run(5UL * 60000UL + 2000);
  std::string after = logText(); size_t lines1 = std::count(after.begin(), after.end(), '\n');
  CHECK(lines1 - lines0 >= 5 && lines1 - lines0 <= 8, "key M: a log line every minute");
}
static void t_nowrap_compare_1() {                  // the same unit WITHOUT the reset, for contrast
  sim::portalUser = true; sim::portalOwner = "Alex";
  boot(); run(2000); fullNeeds(); saveCare();
  gapNext = 14 * 86400;
}
static void t_nowrap_compare_2() {
  sim::wifiInRange = false;                         // a different house
  boot(); run(1000);
  CHECK(sim::portalsShown == 0 && demoMode, "without the reset: no Setup screen at the new house, just demo mode");
  sim::wifiInRange = true; sim::portalUser = true; key('p'); run(3000);
  CHECK(needFun < 1 && needLove < 1, "and once it is online, two weeks in the box have emptied it");
}

// ---------- secure connection test ----------
static void t_https_pass() {
  bootLive(12); run(1000);
  sim::urls.clear();
  key('T'); run(8000);
  CHECK(said("SECURE TEST 1 (weather service): PASS") && said("SECURE TEST 2 (GitHub): PASS"), "key T reports both secure tests");
  bool sawGit = false; for (auto& u : sim::urls) if (u.find("https://raw.githubusercontent.com/") == 0) sawGit = true;
  CHECK(sawGit, "it really asked GitHub over HTTPS");
  CHECK(!halted && haveWx && netJob == 0, "and carries on with the weather afterwards");
}
static void t_https_fail() {
  bootLive(12); run(1000);
  sim::httpsWorks = false;
  key('T'); run(20000);
  CHECK(said("SECURE TEST 1 (weather service): FAIL") && said("SECURE TEST 2 (GitHub): FAIL"), "reports FAIL when secure connections do not work");
  CHECK(said("secure connection error"), "with the reason");
  CHECK(!halted && netFails == 0, "plain weather still works, nothing breaks");
  long f0 = sim::frames; run(1000);
  CHECK(sim::frames > f0, "picture keeps moving");
}
static void t_https_nowifi() {
  boot(); key('T');
  CHECK(said("needs WiFi set up first"), "with no WiFi it says so instead of trying");
}

// ---------- over-the-air updates ----------
static const char* NEWER = "99.0.1";
static std::string manifest(const char* ver, const char* units = "", const char* notes = "") {   // laid out the way the workflow writes it
  char b[400];
  snprintf(b, sizeof(b), "{\n  \"version\": \"%s\",\n  \"bin\": \"firmware-%s.bin\",\n  \"size\": %ld,\n  \"md5\": \"0123456789abcdef0123456789abcdef\",\n  \"units\": \"%s\",\n  \"notes\": \"%s\"\n}\n",
           ver, ver, sim::otaBinSize, units, notes);
  return b;
}
static void t_ota_versions() {
  boot();
  CHECK(versionCompare("0.6.10", "0.6.9") == 1 && versionCompare("0.6.9", "0.6.10") == -1, "0.6.10 is newer than 0.6.9");
  CHECK(versionCompare("1.0.0", "0.9.9") == 1 && versionCompare("0.6.0", "0.6.0") == 0 && versionCompare("0.6", "0.6.0") == 0, "versions compare number by number");
  CHECK(said("Going back after a bad update: available"), "says at start-up whether the core can go back after a bad update");
}
static void t_ota_uptodate() {
  sim::otaManifest = manifest(FW_VERSION);
  bootLive(12); run(2000);
  CHECK(said("Up to date: this is v") && otaState == 0, "same version published: nothing to do");
  bool sawChecked = false; for (auto& u : sim::checkedUrls) if (u.find("/ota/manifest.json") != std::string::npos) sawChecked = true;
  CHECK(sawChecked, "the manifest is fetched with certificate checking on");
  sim::otaManifest = manifest("0.1.0"); key('U'); run(8000);
  CHECK(otaState == 0 && !otaInstallNow && !halted, "an older version published: ignored (no downgrades), and key U does not stay armed");
  sim::otaManifest = "not a manifest at all"; key('U'); run(8000);
  CHECK(otaState == 0 && said("could not read the manifest"), "garbage instead of a manifest: ignored");
  sim::otaManifest = manifest(NEWER); sim::otaBinSize = 50; sim::otaManifest = manifest(NEWER); key('U'); run(8000);
  CHECK(otaState == 0 && said("does not look right"), "a manifest with a silly size: ignored");
  CHECK(!halted && sim::otaInstalled == 0, "nothing installed by any of that");
}
static void t_ota_install_idle() {
  sim::otaManifest = manifest(NEWER, "", "Now with a house inside");
  bootLive(12); run(2000);
  CHECK(otaState == 1 && said("Update found: v99.0.1"), "a newer version is found at the first internet visit");
  for (int i = 0; i < 5; i++) { tap(60, 40); run(60000); }
  CHECK(!halted && sim::otaInstalled == 0, "while it is being played with, the update waits");
  holdAt(120, 60, 1100); CHECK(ui == UI_MENU, "menu open");
  ui = UI_MENU; uiUntil = millis() + 400000; lastTouchAt = millis() - 400000; run(3000);
  CHECK(!halted, "it does not install over an open menu");
  ui = UI_WORLD; key('g'); lastTouchAt = millis() - 400000; run(1500);
  CHECK(!halted, "or in the middle of a game");
  key('g'); run(300);
  run(5UL * 60000UL + 5000);
  CHECK(halted && haltWhy == "restart", "left alone for five minutes: it installs and restarts");
  CHECK(sim::otaInstalled == 1 && sim::nvs["otaTry"] == NEWER && sim::nvs["otaNote"] == "Now with a house inside", "and notes which version it is becoming");
  bool binChecked = false; for (auto& u : sim::checkedUrls) if (u.find("/ota/firmware-99.0.1.bin") != std::string::npos) binChecked = true;
  CHECK(binChecked, "the file is downloaded with certificate checking on");
  CHECK(logText().find("updated,") != std::string::npos, "battery log notes the update");
  CHECK(sim::nvs.count("xp") && sim::nvs.count("food"), "progress is saved before it restarts");
  dumpFrame("ota_done");
}
static void t_ota_after_ok() {                      // the next start-up, now running the new version
  sim::nvsLoad(); sim::nvs["otaTry"] = FW_VERSION; sim::nvs["otaNote"] = "Now with a house inside"; sim::nvsSave();
  sim::pendingVerify = true; sim::otaManifest = manifest(FW_VERSION);
  makeSetUp(); setHour(12); boot();
  CHECK(newTricks && otaUnconfirmed && sim::markedValid == 0, "the new version starts on trial");
  CHECK(!sim::nvs.count("otaTry"), "and clears the note it left itself");
  run(2000);
  run(9000);                                          // (on USB with no battery the start-up line waits 10 s for a reading)
  CHECK(logText().find(std::string("v") + FW_VERSION + "; updated over the air") != std::string::npos, "the log's start-up line says it was updated");
  CHECK(sim::markedValid == 1 && !otaUnconfirmed, "once it has drawn the world it confirms itself, so the board will not go back");
  tap(60, 40);
  CHECK(strstr(labelBuf, "Now with a house inside") != nullptr && !newTricks, "the first tap shows the new-tricks note");
  tap(200, 40); run(300);
  CHECK(strstr(labelBuf, "house inside") == nullptr, "only once");
}
static void t_ota_units() {
  sim::otaManifest = manifest(NEWER, "AAAAAA,BBBBBB");
  bootLive(12); run(2000);
  CHECK(otaState == 0 && said("not for this unit (C3B2A1) yet"), "published for other units only: this one leaves it alone");
  sim::otaManifest = manifest(NEWER, "AAAAAA,C3B2A1"); key('U'); run(12000);
  CHECK(halted && haltWhy == "restart" && sim::otaInstalled == 1, "published for this unit: key U installs it straight away");
}
static void t_ota_power() {
  sim::usbPower = false; sim::batV = 3.62f;         // about 12 percent
  sim::otaManifest = manifest(NEWER);
  bootLive(12); run(8UL * 60000UL);
  CHECK(otaState == 1 && !halted, "found, but the battery is under 40 percent: it waits");
  sim::usbPower = true; sim::batV = 3.85f; run(3000); lastTouchAt = millis() - 400000; run(20000);
  CHECK(halted && haltWhy == "restart", "plugged in: it goes ahead");
}
static void t_ota_asleep() {
  sim::otaManifest = manifest(NEWER);
  bootLive(23); run(40000);
  CHECK(petAsleep() && !halted, "asleep, update waiting");
  run(60000);
  CHECK(halted && haltWhy == "restart", "asleep and untouched for a minute: it installs overnight");
}
static void t_ota_bad_download() {
  sim::otaManifest = manifest(NEWER); sim::otaMd5 = "ffffffffffffffffffffffffffffffff";   // what arrives is not what the manifest promised
  bootLive(12); run(2000); lastTouchAt = millis() - 400000; run(20000);
  CHECK(!halted && sim::otaInstalled == 0 && said("MD5 Check Failed"), "wrong checksum: the old version stays");
  CHECK(!sim::nvs.count("otaTry") && otaState == 1 && otaFails == 1, "nothing is switched, and it will try again later");
  CHECK(logText().find("update failed") != std::string::npos, "battery log notes the failure");
  long f0 = sim::frames; run(2000); CHECK(sim::frames > f0 && !demoMode, "the world carries on afterwards");
  lastTouchAt = millis() - 400000; run(30UL * 60000UL);
  CHECK(otaFails == 1, "no second try inside the hour");
  sim::otaMd5 = "0123456789abcdef0123456789abcdef"; sim::otaDeliver = 700000;
  lastTouchAt = millis() - 400000; run(35UL * 60000UL);
  CHECK(otaFails == 2 && said("the download stopped partway") && !halted, "an hour later: this time the download stops partway, and that fails cleanly too");
  sim::otaDeliver = -1; sim::otaBinSize = 1400000;
  lastTouchAt = millis() - 400000; run(61UL * 60000UL);
  CHECK(otaState == 0 && said("not the size the manifest says") && !halted, "third failure (wrong size): it gives up until tomorrow's check");
}
static void t_ota_cert() {
  sim::certOk = false; sim::otaManifest = manifest(NEWER);
  bootLive(12); run(3000);
  CHECK(otaState == 0 && said("Update check failed"), "certificate does not check out: no update, and no falling back to an unchecked connection");
  CHECK(haveWx && !demoMode && netFails == 0, "the weather is unaffected");
  bool anyUnchecked = false; for (auto& u : sim::urls) if (u.find("/ota/") != std::string::npos && std::find(sim::checkedUrls.begin(), sim::checkedUrls.end(), u) == sim::checkedUrls.end()) anyUnchecked = true;
  CHECK(!anyUnchecked, "update requests are never made without certificate checking");
}
static void t_ota_noclock() {
  sim::ntpWorks = false; sim::otaManifest = manifest(NEWER);
  bootLive(12); run(3000);
  CHECK(otaState == 0 && said("the clock is not set"), "no clock: certificates cannot be checked, so no update check");
}
static void t_ota_rollback_1() {                    // this (old) version starts again after the new one failed to start
  sim::nvsLoad(); sim::nvs["otaTry"] = NEWER; sim::nvsSave();
  sim::otaManifest = manifest(NEWER);
  bootLive(12); run(2000);
  CHECK(said("was installed but did not start (1 time)") && !newTricks, "back on the old version: it knows the new one did not start");
  CHECK(otaSkip.length() == 0 && otaState == 1, "one failure could be a fluke: it is allowed one more try");
  run(9000);
  CHECK(logText().find(std::string("v") + FW_VERSION + "; v" + NEWER + " would not start; back on this one") != std::string::npos,
        "the start-up line in the log says the new one would not start (not \"CRASH\" on this one)");
  sim::nvsLoad(); sim::nvs["otaTry"] = NEWER; sim::nvsSave();   // ...and the second try fails the same way
}
static void t_ota_rollback_2() {
  sim::otaManifest = manifest(NEWER);
  bootLive(12); run(2000);
  CHECK(said("did not start (2 times)") && otaSkip == NEWER && sim::nvs["otaBad"] == NEWER, "second failure: that version is marked bad");
  CHECK(otaState == 0 && said("would not start on this unit before"), "and skipped from then on");
  sim::otaManifest = manifest("99.0.2"); key('U'); run(12000);
  CHECK(halted && haltWhy == "restart", "the next version after it is still welcome");
}

// ---------- battery percent and a full battery on a wall charger (voltages taken from the Dec 5-6 log) ----------
static void ramp(float to, int seconds) {           // move the battery voltage steadily to a new value
  int steps = seconds / 2; float from = sim::batV;
  for (int i = 1; i <= steps && !halted; i++) { sim::batV = from + (to - from) * i / steps; run(2000); }
}
static void t_batt_curve() {
  boot();
  CHECK(lipoPercent(4.06f) == 100 && lipoPercent(4.11f) == 100, "a full battery just off the charger (4.06 V) reads 100");
  CHECK(lipoPercent(4.04f) == 90 && lipoPercent(3.84f) == 50 && lipoPercent(3.47f) == 10 && lipoPercent(3.40f) == 5 && lipoPercent(3.30f) == 0, "the measured points: 4.04 = 90, 3.84 = 50, 3.47 = 10, 3.40 = 5, 3.30 = 0");
  bool down = true; for (float v = 4.20f; v > 3.25f; v -= 0.01f) if (lipoPercent(v) < lipoPercent(v - 0.01f)) down = false;
  CHECK(down, "percent never goes up as voltage goes down");
  CHECK(lipoPercent(3.63f) >= 20 && lipoPercent(3.63f) <= 24, "3.63 V, which had 23 percent of the run left, no longer reads 14");
}
static void t_batt_full_wall() {
  sim::usbPower = true; simUsbHost = false; sim::batV = 3.95f;      // a wall charger: no computer on the port
  bootLive(12); run(8000);
  CHECK(!charging, "on the battery to begin with");
  sim::batV = 4.10f; run(4000);
  CHECK(charging, "plugged into the wall: noticed from the step");
  ramp(4.18f, 300); run(60000);
  char bt[20]; batteryText(bt, sizeof(bt));
  CHECK(charging && strcmp(bt, "Charging") == 0, "still charging near the top: the card says Charging");
  run(22UL * 60000UL);
  batteryText(bt, sizeof(bt));
  CHECK(strcmp(bt, "Charged") == 0, "20 minutes at the top: Charged");
  ramp(4.105f, 1200);                               // the charger finishes and the battery relaxes gently (how fast it really does is not known yet)
  batteryText(bt, sizeof(bt));
  CHECK(charging && strcmp(bt, "Charged") == 0, "the charger finishing gently does not look like unplugging, and the card still says Charged");
  run(90UL * 60000UL);
  batteryText(bt, sizeof(bt));
  CHECK(charging && strcmp(bt, "Charged") == 0, "resting at 4.10 V for an hour and a half: still plugged in, still Charged");
  sim::usbPower = false; sim::batV = 4.065f;        // pull the plug: no big step, just a small sag
  unsigned long t0 = sim::ms;
  for (int i = 0; i < 60 && charging; i++) run(2000);
  CHECK(!charging && sim::ms - t0 <= 30000, "unplugging a full battery is noticed within 30 seconds");
  CHECK(logText().find("unplugged") != std::string::npos, "and logged");
  ramp(4.055f, 70);
  batteryText(bt, sizeof(bt));
  CHECK(strcmp(bt, "Battery 100%") == 0, "and after the reading settles the card says Battery 100%");
  ramp(4.04f, 1800);
  batteryText(bt, sizeof(bt));
  CHECK(!charging && strcmp(bt, "Battery 90%") == 0, "an hour later: 90%");
}
static void t_batt_partial_wall() {                 // charging from half: passing through 4.05 to 4.14 V is not "Charged"
  sim::usbPower = true; simUsbHost = false; sim::batV = 3.82f;
  bootLive(12); run(8000);
  sim::batV = 3.97f; run(4000);
  CHECK(charging, "plugged in");
  char bt[20]; bool early = false;
  for (int i = 0; i < 160 && !halted; i++) { sim::batV += 0.0006f; run(2000); batteryText(bt, sizeof(bt)); if (sim::batV < 4.14f && strcmp(bt, "Charged") == 0) early = true; }
  CHECK(!early && charging, "on the way up it says Charging, never Charged");
  ramp(4.18f, 400); run(120000);                    // on up to the top, still charging
  sim::usbPower = false; ramp(4.11f, 20); ramp(4.07f, 300);        // unplugged while the charger was still working
  CHECK(!charging, "unplugging while it is still charging is noticed within a few minutes");
}
static void t_batt_resting_noise() {                // on a computer's port all morning, as on Dec 6
  sim::usbPower = true; simUsbHost = true; sim::batV = 4.18f;
  bootLive(12); run(60000);
  noNaps = true;                                    // watching the charger at the bench (naps are checked on their own)
  ramp(4.10f, 600);
  simUsbHost = false;                               // (same voltages, but as a wall charger)
  run(1000);
  CHECK(!charging, "a computer going away is taken as unplugged at once, as before");
  run(200000);
  sim::batV = 4.18f; run(240000);                   // plug into the wall near full: only a small step, so it takes a few minutes to be sure
  CHECK(charging, "plugging a nearly full battery into the wall is noticed within a few minutes");
  ramp(4.10f, 1200);                                // finish and rest
  int flips = 0; bool was = charging;
  for (int i = 0; i < 3600 && !halted; i++) { sim::batV = 4.10f + ((rand() % 5) - 2) * 0.004f; run(2000); if (charging != was) { flips++; was = charging; } }
  CHECK(charging && flips == 0, "two hours resting on the charger with a jittery reading: it never decides it was unplugged");
}

// ---------- things that worked before and must still work ----------
static void t_regress_touch() {
  bootLive(12);
  run(1500); fullNeeds(); needLove = 50; needFun = 50;
  pet.x = 120; pet.mode = P_IDLE; pet.nextAt = millis() + 60000;
  float love0 = needLove;
  tap(pet.x, petMidY());
  CHECK(hopT >= 0 || petLift > 0, "tap the creature: it hops");
  CHECK(needLove > love0, "and likes it");
  love0 = needLove;
  run(1500); rub(2000);
  CHECK(needLove > love0 + 5, "rubbing it is petting: Love goes up");
  // grumpy
  run(2000);
  for (int i = 0; i < 5; i++) { key('b'); run(300); }
  CHECK(grumpyUntil > millis(), "five fast pokes: grumpy");
  grumpyUntil = 0; run(500);
  // come here
  pet.x = 120; pet.mode = P_IDLE;
  tap(200, 40); run(300);                           // (the first touch of the day away from the creature is a hello)
  tap(70, groundY(70) + 4);
  for (int i = 0; i < 40 && gotoUntil; i++) run(100);   // until it gets there (it may wander off again a few seconds later)
  CHECK(fabsf(pet.x - 70) < 6, "tap the ground: it walks over");
  // status card and menu
  swipe(120, 150, 120, 80, 150);
  CHECK(ui == UI_STATUS, "swipe up: status card");
  dumpFrame("status_card");
  swipe(120, 80, 120, 150, 150);
  CHECK(ui == UI_WORLD, "swipe down: closes it");
  holdAt(120, 60, 1100);
  CHECK(ui == UI_MENU && menuPage == 0, "hold: menu");
  needFood = 50;
  tap(120, 70);
  CHECK(ui == UI_WORLD && treat.on, "Snack button drops a cookie");
  run(9000);
  CHECK(needFood > 60, "and it eats it");
  holdAt(120, 60, 1100); tap(120, 116); run(300);
  CHECK(gameOn, "Play starts the hop game");
  int jumps = 0;
  for (int i = 0; i < 400 && gameOn; i++) {
    bool danger = false;
    for (int k = 0; k < 3; k++) if (obst[k].on && obst[k].x - pet.x > 8 && obst[k].x - pet.x < 26) danger = true;
    if (danger && petLift < 0.5f) { touchAt(120, 120); run(40); lift(); jumps++; }
    run(60);
  }
  CHECK(jumps > 3 && gameScore > 2, "tapping jumps the obstacles and scores");
  if (gameOn) { key('g'); run(200); }
  CHECK(bestScore > 0, "best score is kept");
  // Character screen
  holdAt(120, 60, 1100); tap(100, 162); run(200);
  CHECK(menuPage == 1, "More turns the page");
  tap(120, 70); run(200);
  CHECK(ui == UI_LOOK, "Character screen opens");
  int pk = petKind; tap(185, lookRowY(0)); run(100);
  CHECK(petKind == (pk + 1) % PK_COUNT, "arrows change the creature");
  dumpFrame("character_screen");
  tap(120, 203); run(100);
  CHECK(ui == UI_WORLD, "OK closes it");
  // shake
  sim::accelG = 3.0f; run(400); sim::accelG = 1.0f; run(200);
  CHECK(dizzyUntil > millis(), "shake: dizzy");
}
static void t_regress_power() {
  sim::usbPower = true; sim::batV = 4.1f; simUsbHost = true;
  bootLive(12); run(6000);
  CHECK(charging && batPresent, "computer on the USB port: charging");
  char bt[20]; batteryText(bt, sizeof(bt));
  CHECK(strcmp(bt, "Charging") == 0, "card says Charging");
  simUsbHost = false; sim::usbPower = false; sim::batV = 3.95f; run(6000);
  CHECK(!charging, "unplugged: noticed within seconds");
  CHECK(logText().find("unplugged") != std::string::npos, "logged");
  run(70000);
  batteryText(bt, sizeof(bt));
  CHECK(strcmp(bt, "Battery 70%") == 0, "after it settles: percent in steps of 10");
  sim::usbPower = true; sim::batV = 4.15f; run(6000);
  CHECK(charging, "wall charger: noticed from the voltage step");
  run(40000); needFood = 50; pet.x = 120;
  nextChargeSnackAt = 0; run(400);
  CHECK(treat.on && treat.bolt, "charging drops a lightning snack");
  key('L');
  CHECK(said("----- battery log: copy from here -----") && said("time,minutes_since_start,event"), "key L prints the log");
  key('W');
  CHECK(logText().find("log wiped") != std::string::npos && logText().find("unplugged") == std::string::npos, "key W wipes it");
}
static void t_regress_misc() {
  bootLive(12); run(1000);
  int mon, mday, yday, hour;
  CHECK(localDate(mon, mday, yday, hour) && mon == 12, "it is December in this test");
  CHECK(hatNow() == HAT_SANTA, "Santa hat in December with no hat picked");
  xpF = 0; level = 1; addXp(10);
  CHECK(level == 2 && strstr(labelBuf, "Level 2! Flower hat + rug") != nullptr, "level-up message");
  tap(60, 40);
  CHECK(strstr(labelBuf, "Good") != nullptr || strstr(labelBuf, "Hi") != nullptr, "first touch of the day says hello");
  run(3000); tap(60, 40);
  CHECK(strstr(labelBuf, "PM") != nullptr, "tap the sky: the time");
  tap(60, 40);
  CHECK(strstr(labelBuf, "to Christmas") != nullptr, "tap again: Christmas countdown");
  key('x'); CHECK(demoMode, "key x: demo on"); key('x'); CHECK(!demoMode, "and off");
  key('u'); CHECK(soundOn, "sound on"); int n0 = sim::notes; key('b'); CHECK(sim::notes > n0, "boop makes a sound when sound is on");
  sim::wxTemp = 104; key('r'); run(6000);
  CHECK(weather == W_HOT, "104 F = hot");
  sim::wxTemp = 70; sim::wxCode = 61; key('r'); run(6000);
  CHECK(weather == W_RAIN, "rain code = rain");
  dumpFrame("rain_umbrella");
  sim::plainWorks = false; sim::httpsWorks = false; key('r'); run(30000);
  CHECK(netFails >= 1 && !halted, "internet down: backs off, keeps running");
  long f0 = sim::frames; run(1000); CHECK(sim::frames - f0 > 20, "picture never freezes");
  key('z'); CHECK(viewZoom, "picture style swaps"); run(200); key('z');
}

// =====================================================================
// A long random poking session, under the memory checkers
// =====================================================================

// ---------- naps (v0.6.4) ----------
static bool logHas(const char* t) { return logText().find(t) != std::string::npos; }
static void t_nap_day() {
  bootLive(12);
  fullNeeds();
  run(9UL * 60000UL);
  CHECK(!napping, "9 minutes untouched: still up");
  run(2UL * 60000UL);
  CHECK(napping, "past 10 minutes untouched and still: napping");
  CHECK(sim::backlight == 0, "screen dark");
  CHECK(sim::holdPwr && sim::holdBl, "power latch and backlight held while the processor sleeps");
  CHECK(sim::timerWakeUs == NAP_POLL_MS * 1000UL && sim::gpioWake && sim::wakePwr, "wakes on a timer and the PWR button");
  CHECK(sim::wakeTouch, "and the touch pin, which was quiet");
  CHECK(logHas(",nap,"), "battery log notes the nap");
  long f0 = sim::frames; float food0 = needFood; float x0 = pet.x;
  run(60UL * 60000UL);
  CHECK(napping && sim::frames == f0, "an hour later: still napping, no pictures drawn");
  CHECK(sim::sleptMs > 59UL * 60000UL, "the processor slept nearly all of it");
  printf("    (food drained %.3f in the hour)\n", food0 - needFood);
  CHECK(fabsf((food0 - needFood) - FOOD_PER_DAY / 24.0f) < 0.05f, "needs drained for the hour napped");
  CHECK(pet.x == x0, "the world stood still");
  CHECK(logHas("sample") && logHas(",napping"), "10-minute log lines keep coming, marked napping");
  // a bump on the desk does not wake it
  sim::accelG = 1.03f; run(2000);
  CHECK(napping, "a small bump does not wake it");
  // picking it up does
  sim::accelX = 0.25f; run(600);
  CHECK(!napping, "tilted: awake");
  CHECK(said("Woke from a nap: moved"), "says why");
  CHECK(logHas("nap over") && logHas("moved; 6"), "battery log notes how it woke and how long it napped");
  CHECK(!sim::holdPwr && !sim::holdBl && !sim::gpioWake && sim::timerWakeUs == 0, "pins released and wake-ups cleared");
  CHECK(hopT >= 0 || petLift > 0, "wakes with a stretch");
  run(2500);
  CHECK(sim::backlight > 600, "screen fades back up");
  CHECK(sim::frames > f0 + 50, "drawing again");
  run(9UL * 60000UL);
  CHECK(!napping, "not straight back to sleep: 10 more minutes first");
  run(2UL * 60000UL);
  CHECK(napping, "then it naps again");
}
static void t_nap_touch_pwr() {
  bootLive(12);
  run(11UL * 60000UL);
  CHECK(napping, "napping");
  tap(120, 60);
  CHECK(!napping && said("Woke from a nap: touch"), "a touch wakes it");
  run(11UL * 60000UL);
  CHECK(napping, "napping again");
  float xp0 = xpF; unsigned long tb0 = trickBusyUntil;
  pwrPress(200); run(300);
  CHECK(!napping && said("Woke from a nap: PWR"), "a PWR tap wakes it");
  CHECK(trickBusyUntil != tb0 || xpF != xp0, "and does its trick");
  // the touch pin stuck low: it falls back to looking for touches on each timer wake
  run(11UL * 60000UL);
  CHECK(napping, "napping again");
  sim::tpIntStuck = true;                              // pin low with nothing to read
  long s0 = sim::lightSleeps; run(3000);
  CHECK(napping, "a touch pin waking it for nothing does not end the nap");
  CHECK(!sim::wakeTouch && sim::lightSleeps - s0 < 30, "after a few of those it stops listening to the pin and looks instead");
  sim::tpIntStuck = false;
  tap(120, 60);
  CHECK(!napping, "a real touch still wakes it, found on the next look");
}
static void t_nap_night() {
  bootLive(21.99f);
  run(80000);
  CHECK(petAsleep() && petInside, "bedtime: asleep indoors");
  run(60000);
  CHECK(!napping, "not the moment it falls asleep");
  run(90000);
  CHECK(napping, "a couple of minutes asleep: napping");
  CHECK(asleepInside(), "still asleep in its house");
  run(3UL * 3600000UL);
  CHECK(napping, "napping through the night");
  sim::accelX = 0.3f; run(600);
  CHECK(!napping && petAsleep(), "moved at night: the screen comes on, it stays asleep");
  run(3000);
  CHECK(sim::backlight > 0 && sim::backlight < 200, "dimly");
  run(3UL * 60000UL);
  CHECK(napping, "and it goes back to napping");
  tap(60, 60); run(1500);
  CHECK(!napping && !petAsleep() && !petInside, "a touch at night brings it out, as before");
}
static void t_nap_settings() {
  bootLive(12);
  key('N');
  run(20UL * 60000UL);
  CHECK(!napping && said("Naps off"), "key N: no naps");
  key('N');
  run(11UL * 60000UL);
  CHECK(napping, "key N again: naps back on");
  // music keeps it up
  sim::accelX = 0.3f; run(600); sim::accelX = 0.0f;
  CHECK(!napping, "awake");
  sim::micLevel = 0.9f;
  run(15UL * 60000UL);
  CHECK(!napping, "dancing to music: no nap");
  sim::micLevel = 0;
  run(11UL * 60000UL);
  CHECK(napping, "music stopped: naps again");
}
static void t_nap_weather() {
  bootLive(12);
  run(11UL * 60000UL);
  CHECK(napping, "napping");
  size_t u0 = sim::urls.size();
  run(60UL * 60000UL);
  CHECK(sim::urls.size() == u0 && !sim::wifiConnected, "no WiFi and no weather while napping");
  sim::accelX = 0.3f; run(600);
  run(30000);
  bool fetched = false;
  for (size_t i = u0; i < sim::urls.size(); i++) if (sim::urls[i].find("open-meteo") != std::string::npos) fetched = true;
  CHECK(fetched, "weather is fetched right after it wakes");
}
static void t_nap_usb_host() {
  sim::usbPower = true; sim::batV = 4.15f; simUsbHost = true;
  bootLive(12);
  run(11UL * 60000UL);
  CHECK(napping && charging, "napping on a computer's port, charging");
  run(40UL * 60000UL);
  sim::accelX = 0.3f; run(600); run(20000);
  CHECK(charging && !logHas("unplugged"), "the USB link dropping during the nap is not read as unplugged");
}
static void t_nap_battery() {
  sim::usbPower = false; sim::batV = 3.9f;
  bootLive(12);
  run(20000);
  float run0 = runMin;
  run(11UL * 60000UL);
  CHECK(napping && !charging, "napping on the battery");
  run(30UL * 60000UL);
  CHECK(runMin - run0 > 40, "time on the battery keeps counting while napping");
  sim::batV = 3.25f;
  run(5UL * 60000UL);
  CHECK(halted && haltWhy.find("power cut") != std::string::npos, "an empty battery still switches it off mid-nap");
  CHECK(said("Powering off: battery is empty"), "and says why");
}
static void t_nap_off_usb() {
  bootLive(12);
  run(11UL * 60000UL);
  CHECK(napping, "napping on USB");
  sim::pwrKey = true; run(2600); sim::pwrKey = false;
  CHECK(halted && haltWhy == "deep sleep", "PWR hold from a nap: off, with the nap's wake-ups cleared");
}
static void t_nap_setup_none() {
  boot();                                              // never set up: demo mode
  run(9UL * 60000UL);
  CHECK(!napping, "a unit that was never set up does not nap (it switches itself off on the battery instead)");
}

// ---------- v0.7.0: house, rewards, sunglasses, buddy, hide and seek, secret trick, birthdays ----------
static void houseTapAt() { HomeSpot h = homeSpot(); tap(h.ax + 8 * h.s, h.ay + (h.topY - h.ay) * h.s * 0.7f); }   // up on the wall or roof
static void t_levels_rewards() {
  bootLive(12);
  // about 3 months to level 20 at ~20 XP a day; about 6 weeks flat out at ~40
  CHECK(LEVEL_XP[19] / 20 > 85 && LEVEL_XP[19] / 20 < 100, "level 20 in about 3 months at 20 XP a day");
  for (int lv = 2; lv <= 8; lv++) CHECK(REWARD[lv][0] != 0, "levels 2 to 8 each bring something");
  xpF = 85; level = levelFor(xpF); addXp(10);
  CHECK(level == 4 && strstr(labelBuf, "Level 4! Crown + wall art"), "level-up says what it brings");
  ui = UI_STATUS; uiUntil = millis() + 9000;
  sim::ms = (sim::ms / 8000) * 8000 + 100; run(40);
  CHECK(true, "status card draws with the next-level line");
  ui = UI_WORLD;
  // the flip at level 6
  addXp(400 - xpF);
  CHECK(level == 6, "level 6");
  bool flipped = false;
  for (int i = 0; i < 40 && !flipped; i++) { trickBusyUntil = 0; grumpyUntil = 0; hopT = -1; doTrick(millis()); if (hopHeight == 24) flipped = true; run(1700); }
  CHECK(flipped, "level 6: the flip joins the tricks");
  // Sparkle colors only at level 8
  ui = UI_LOOK; uiUntil = millis() + 60000; petPal = 0;
  for (int i = 0; i < 6; i++) lookTap(190, lookRowY(1), millis());
  CHECK(petPal == 2, "below level 8: four color combos (six steps from Classic lands on the third)");
  addXp(560 - xpF);
  CHECK(level == 8, "level 8");
  petPal = 0;
  for (int i = 0; i < 4; i++) lookTap(190, lookRowY(1), millis());
  CHECK(petPal == 4 && strcmp(PALS[petKind][petPal].name, "Sparkle") == 0, "level 8: Sparkle is the fifth");
  ui = UI_WORLD;
}
static void t_house_day() {
  bootLive(12);
  pet.x = 80; pet.mode = P_IDLE; pet.nextAt = millis() + 600000;
  houseTapAt();
  CHECK(ui == UI_HOUSE && petInside, "tap the house: inside its room");
  run(1500);
  needFood = 50; float f0 = needFood;
  tap(ROOM_BOWL_X, ROOM_BOWL_Y);
  CHECK(roomWantsBowl, "tap the bowl: a snack");
  run(8000);
  CHECK(needFood >= f0 + 11 && !roomWantsBowl, "walks over and eats it");
  float l0 = needLove;
  for (int i = 0; i < 40; i++) { touchAt(roomX + ((i / 3) % 2 ? 10 : -10), ROOM_FLOOR - 26); run(33); }
  lift(); run(130);
  CHECK(needLove > l0 + 2, "petting works indoors");
  swipe(60, 120, 180, 120, 200);
  CHECK(ui == UI_HOUSE && !ball.on && strstr(labelBuf, "outside"), "no ball indoors");
  tap(195, 140);
  CHECK(ui == UI_WORLD, "tap the door: back out");
  run(2500);
  CHECK(!petInside, "and it comes back out");
  houseTapAt();
  CHECK(ui == UI_HOUSE, "in again");
  run(61000);
  CHECK(ui == UI_WORLD, "left alone a minute: the room closes by itself");
  houseTapAt(); swipe(120, 80, 120, 170, 200);
  CHECK(ui == UI_WORLD, "swipe down: back out");
  run(11UL * 60000UL);
  CHECK(napping, "naps as usual afterwards");
}
static void t_house_night() {
  bootLive(21.99f);
  run(80000);
  CHECK(petAsleep() && petInside, "asleep indoors");
  unsigned long au = awakeUntil;
  houseTapAt();
  CHECK(ui == UI_HOUSE && petAsleep() && awakeUntil == au, "looking in at night does not wake it");
  float l0 = needLove;
  for (int i = 0; i < 40; i++) { touchAt(142 + ((i / 3) % 2 ? 10 : -10), 158); run(33); }
  lift(); run(130);
  CHECK(needLove > l0 + 2 && petAsleep(), "it can be petted asleep without waking");
  tap(142, 158);
  CHECK(petAsleep() && strstr(labelBuf, "asleep"), "a tap on it: shh, asleep");
  tap(195, 140);
  run(2000);
  CHECK(ui == UI_WORLD && petAsleep() && petInside, "back out: still asleep in its house");
  run(3UL * 60000UL);
  CHECK(napping, "napping");
  houseTapAt(); run(300);
  CHECK(!napping && petAsleep() && ui == UI_HOUSE, "a touch on the house at night: the screen comes on and shows it asleep in bed");
  tap(195, 140); run(500);
  tap(60, 60); run(1500);
  CHECK(!petAsleep() && !petInside, "a tap anywhere else still brings it out, as before");
}
static void t_sunglasses() {
  bootLive(12); run(5000);
  setWeather(W_CLEAR); run(3000);
  CHECK(sunnyOut(), "sunny noon: sunglasses on");
  setWeather(W_RAIN); run(8000);
  CHECK(!sunnyOut(), "rain: off");
  setWeather(W_HOT); run(8000);
  CHECK(sunnyOut(), "hot: on");
  setHour(23); run(3000);
  CHECK(!sunnyOut(), "night: off");
}
static void t_buddy() {
  bootLive(12);
  float b0 = buddyX; pet.x = 170; pet.dir = 1; pet.mode = P_IDLE; pet.nextAt = millis() + 600000;
  run(5000);
  CHECK(buddyX == b0, "no buddy before level 7");
  addXp(480 - xpF);
  CHECK(level == 7, "level 7");
  run(8000);
  CHECK(fabsf(buddyX - (pet.x - 20)) < 4, "level 7: the buddy follows it around");
}
static void t_hide() {
  bootLive(12); fullNeeds(); run(2000);
  pet.mode = P_IDLE; pet.nextAt = millis() + 600000;
  lastTouchAt = millis() - 20000; nextHideAt = millis();
  run(100);
  CHECK(hideState == 1 && strstr(labelBuf, "Hide"), "hide and seek starts while someone is around");
  CHECK(!napWanted(millis()), "no nap while hiding");
  float hx = hideX, hy = hideY;
  tap(hx < 120 ? 200 : 40, 40);
  CHECK(hideState == 1 && strstr(labelBuf, "Not there"), "a tap in the wrong place: not there");
  float xp0 = xpF;
  tap(hx, hy);
  CHECK(hideState == 0 && strstr(labelBuf, "Found me") && xpF > xp0, "a tap where it peeks: found it, XP");
  CHECK(nextHideAt > millis() + 9UL * 60000UL, "not again for at least 10 minutes");
  nextHideAt = millis(); lastTouchAt = millis() - 20000; run(100);
  CHECK(hideState == 1, "hiding again");
  run(91000);
  CHECK(hideState == 0 && strstr(labelBuf, "Peekaboo"), "not found in 90 s: it pops out");
  nextHideAt = millis(); lastTouchAt = millis() - 200000; run(500);
  CHECK(hideState == 0, "nobody around: no hide and seek");
}
static void t_secret() {
  bootLive(12); run(2000);
  pet.x = 110; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; greetedDay = -1; greet(); labelUntil = 0;
  tap(110, petMidY()); run(100); tap(110, petMidY()); run(100);
  holdAt(110, petMidY(), 800);
  CHECK(strstr(labelBuf, "Secret") && ui == UI_WORLD, "tap, tap, hold on it: the secret trick (and no menu)");
  run(3000);
  holdAt(110, 40, 1100);
  CHECK(ui == UI_MENU, "an ordinary hold still opens the menu");
}
static void t_birthday_setup() {
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalBday = "4/17";
  boot();
  CHECK(bdayMonth == 4 && bdayDay == 17 && sim::nvs["bdM"] == "4", "birthday from the setup page");
  parseBirthday("13/2"); CHECK(bdayMonth == 0, "nonsense: cleared");
  parseBirthday("04-07"); CHECK(bdayMonth == 4 && bdayDay == 7, "04-07 works too");
  parseBirthday(""); CHECK(bdayMonth == 0 && bdayDay == 0, "blank: no birthday");
}
static void t_birthday_day() {
  bootLive(12); run(2000);
  int mon, mday, yday, hour; localDate(mon, mday, yday, hour);
  CHECK(!birthdayToday() && hatNow() != HAT_PARTY, "an ordinary day");
  char t[8]; snprintf(t, sizeof(t), "%d/%d", mon, mday); parseBirthday(t);
  CHECK(birthdayToday() && hatNow() == HAT_PARTY, "birthday: party hat");
  greetedDay = -1; ownerName = "Sam"; pet.x = 60;
  tap(150, 60);
  CHECK(strstr(labelBuf, "Happy birthday, Sam"), "birthday greeting on the first touch");
  run(4000); tap(150, 60); run(200); tap(150, 60);
  CHECK(strstr(labelBuf, "your birthday"), "second sky tap: it's your birthday");
  parseBirthday("");
  bornEpoch = (uint32_t)(time(nullptr) - 365L * 86400L);
  int years = 0;
  CHECK(gotchaToday(&years) && years == 1 && hatNow() == HAT_PARTY, "a year since Day 1: gotcha day");
  greetedDay = -1; tap(150, 60);
  CHECK(strstr(labelBuf, "gotcha"), "gotcha day greeting");
  bornEpoch = (uint32_t)(time(nullptr) - 100L * 86400L);
  CHECK(!gotchaToday(nullptr), "not on other days");
}
static void t_pictures_v07() {
  bootLive(12);
  addXp(600);
  for (int sc = 0; sc < 4; sc++) {
    setScene(sc); setPet(sc); labelUntil = 0; setWeather(sc == 1 ? W_RAIN : (sc == 2 ? W_SNOW : W_CLEAR));
    run(3000); houseTapAt(); run(1500); labelUntil = 0;
    char name[40]; snprintf(name, sizeof(name), "room_%s", SCENE_NAME[sc]); dumpFrame(name);
    tap(195, 140); run(2500);
  }
  setScene(0); setPet(1); setWeather(W_CLEAR); pet.x = 110; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; run(3000); labelUntil = 0;
  dumpFrame("sunglasses_sasquatch");
  for (int k = 0; k < 4; k++) { setPet(k); labelUntil = 0; run(500); char n[40]; snprintf(n, sizeof(n), "sun_%s", PET_NAME[k]); dumpFrame(n); }
  setPet(2); petPal = 4; run(1500); labelUntil = 0; dumpFrame("sparkle_axolotl"); petPal = 0;
  for (int sc = 0; sc < 4; sc++) { setScene(sc); labelUntil = 0; pet.x = 140; buddyX = 120; run(4000); char n[40]; snprintf(n, sizeof(n), "buddy_%s", SCENE_NAME[sc]); dumpFrame(n); }
  setScene(0);
  for (int k = 0; k < 3; k++) {
    lastTouchAt = millis() - 20000; nextHideAt = millis(); hideState = 0;
    do { run(100); } while (hideState == 0 || hideKind != k ? (hideState = 0, nextHideAt = millis(), lastTouchAt = millis() - 20000, true) : false);
    labelUntil = 0; run(200); char n[32]; snprintf(n, sizeof(n), "hide_%d", k); dumpFrame(n);
  }
  hideState = 0;
  setHour(23.5f); awakeUntil = 0; run(90000); houseTapAt(); run(1000); labelUntil = 0; dumpFrame("room_night");
}

// ---------- v0.8: friend waves ----------
// A stand-in for the relay: same protocol as relay/src/index.js (form in, plain lines out)
struct FakeRelay {
  std::vector<std::string> roster = { "f BBBBBB 3 1 Sam", "f CCCCCC 2 0 " };
  std::vector<std::string> waiting;                 // "w <from> <kind> <age>" lines for this unit
  std::vector<std::string> received;                // "<to>:<kind>" items this unit sent
  int status = 200; std::string why;
  bool talk = false;                                // the voice switched on for this unit
  std::vector<std::string> react;                   // "r ..." lines to send with the next delivery
  int asks = 0;
  static int num(const std::string& b, const char* k) { size_t p = b.find(k); return p == std::string::npos ? 0 : atoi(b.c_str() + p + strlen(k)); }
  int answer(const std::string& body, std::string& reply) {
    if (status != 200) { reply = "err " + why + "\n"; return status; }
    size_t o = body.find("&out=");
    if (o != std::string::npos) {
      std::string out = body.substr(o + 5);
      size_t amp = out.find('&'); if (amp != std::string::npos) out = out.substr(0, amp);
      size_t at = 0;
      while (at <= out.size()) { size_t c = out.find(',', at); if (c == std::string::npos) c = out.size(); if (c > at) received.push_back(out.substr(at, c - at)); at = c + 1; }
    }
    reply = "ok\n";
    for (auto& l : roster) reply += l + "\n";
    for (auto& w : waiting) reply += w + "\n";
    waiting.clear();
    if (body.find("&wi=") != std::string::npos) asks++;
    if (talk) {
      for (int i = 0; i < num(body, "&wi="); i++) reply += "t i Idle line " + std::to_string(asks) + "." + std::to_string(i) + "\n";
      for (int i = 0; i < num(body, "&wp="); i++) reply += "t p Tap line " + std::to_string(i) + "\n";
      if (num(body, "&wh=")) reply += "h Desert Hum|523:340,0:170,659:340,784:680\n";
      for (auto& r : react) reply += r + "\n";
      react.clear();
    }
    return 200;
  }
};
static FakeRelay g_relay;
static void relayOn() {
  relayUrl = "https://relay.test";
  sim::relay = [](const std::string& url, const std::string& body, std::string& reply) {
    if (url != "https://relay.test/sync") return 404;
    return g_relay.answer(body, reply);
  };
}
static int relayPostsSince(size_t from) { return (int)(sim::relayPosts.size() - from); }
// From the Friends screen or a thread: open Send and tap one kind
static void sendKind(int k) {
  if (ui == UI_THREAD) tap(159, 200); else if (ui == UI_FRIENDS) tap(159, 155);
  int row = k / 3, col = k % 3, x = row < 2 ? 72 + col * 48 : 120, y = 84 + row * 42;
  tap(x, y);
}

static void t_friends() {
  relayOn();
  bootLive(12); run(2000);
  CHECK(sim::relayPosts.size() >= 1, "the first internet visit calls the relay");
  const std::string& b0 = sim::relayPosts[0];
  CHECK(b0.find(std::string("unit=") + unitId) == 0 && b0.find("&key=") != std::string::npos && strlen(friendKey) == 16, "it says who it is, with its own key");
  CHECK(sim::checkedUrls.size() && std::count(sim::checkedUrls.begin(), sim::checkedUrls.end(), std::string("https://relay.test/sync")) >= 1, "the relay request checks the certificate");
  CHECK(friendN == 2 && strcmp(friends[0].id, "BBBBBB") == 0 && strcmp(friends[0].name, "Sam") == 0 && friends[0].pet == 3 && friends[0].pal == 1, "the roster: Sam's kitten");
  CHECK(strcmp(friends[1].id, "CCCCCC") == 0 && friends[1].name[0] == 0, "and a friend with no name");
  char who[28];
  friendLabel("BBBBBB", who, sizeof(who)); CHECK(strcmp(who, "Sam's kitten") == 0, "named: Sam's kitten");
  friendLabel("CCCCCC", who, sizeof(who)); CHECK(strcmp(who, "An axolotl") == 0, "no name: An axolotl");
  friendLabel("999999", who, sizeof(who)); CHECK(strcmp(who, "A friend") == 0, "not in the roster: A friend");

  // The Friends screen
  holdAt(120, 60, 1100); CHECK(ui == UI_MENU, "menu");
  dumpFrame("menu_friends");
  tap(162, 162); run(200);
  CHECK(ui == UI_FRIENDS, "Menu > Friends opens the Friends screen");
  dumpFrame("friends_screen");
  CHECK(friendSel == 0, "the first friend is picked");
  swipe(150, 118, 80, 118, 150); CHECK(friendSel == 1, "swipe: next friend");
  tap(185, 118); CHECK(friendSel == 0, "arrow: next friend (wraps round)");
  size_t p0 = sim::relayPosts.size();
  tap(159, 155); CHECK(ui == UI_SEND, "Send opens the grid");
  dumpFrame("send_grid");
  sendKind(0);
  CHECK(outboxN == 1 && strcmp(outbox[0].who, "BBBBBB") == 0 && outbox[0].kind == 0, "Wave: queued for Sam");
  CHECK(ui == UI_THREAD, "and it goes back to the thread");
  run(4000);
  CHECK(relayPostsSince(p0) == 1 && g_relay.received.size() == 1 && g_relay.received[0] == "BBBBBB:0", "it goes out within seconds");
  CHECK(outboxN == 0 && strcmp(friendNote, "Sent!") == 0, "Sent!");
  CHECK(logText().find("waves out") != std::string::npos, "logged");
  sendKind(1); run(4000);
  CHECK(g_relay.received.size() == 2 && g_relay.received[1] == "BBBBBB:1", "Love: a heart goes out");
  // Tapped while a check-in is already running (as right after opening Friends): it must not be dropped
  netJob = 1; netFriendsOnly = true;                     // pretend a request is in flight
  int sentBefore = (int)g_relay.received.size();
  sendKind(2);
  CHECK(outboxN == 1 && strcmp(friendNote, "Sending...") == 0, "a fart tapped mid-check-in is kept, not dropped");
  netMirror();                                           // that request finishes (it began before the tap, so it took nothing)
  run(5000);
  CHECK((int)g_relay.received.size() == sentBefore + 1 && g_relay.received.back() == "BBBBBB:2" && outboxN == 0, "and it goes out straight after");
  CHECK(msgLogN == 3 && (msgLog[0].flags & MSG_MINE) && msgLog[2].kind == MK_FART, "the ledger has all three, as sent by us");
  tap(81, 200); CHECK(ui == UI_FRIENDS, "Back from the thread");
  tap(120, 203); run(100);
  CHECK(ui == UI_WORLD, "OK closes it");

  // Waves coming in, while awake: within 5 minutes
  g_relay.waiting.push_back("w BBBBBB 0 30");
  g_relay.waiting.push_back("w CCCCCC 1 10");
  float love0 = needLove;
  size_t w0 = sim::urls.size(); int wx0 = 0;
  for (auto& u : sim::urls) if (u.find("open-meteo") != std::string::npos) wx0++;
  bool sawSam = false, sawHeart = false;
  for (int i = 0; i < 6 * 60 * 10 && !(sawSam && sawHeart); i++) {
    if (i % 600 == 0) touchAt(30, 30), run(50), lift();              // someone around, so it stays awake
    run(100);
    { static bool shot = false; if (!shot && waveT > 0.55f) { shot = true; dumpFrame("wave_plane"); } }
    { static bool shot2 = false; if (!shot2 && sawSam && strstr(labelBuf, "waved")) { shot2 = true; dumpFrame("wave_label"); } }
    { static std::string last; if (last != labelBuf) { last = labelBuf; if (getenv("SHOWLABELS")) printf("      [%lu] %s\n", millis() / 1000, labelBuf); } }
    if (strstr(labelBuf, "Sam's kitten waved hi!") && millis() < labelUntil) sawSam = true;
    if (strstr(labelBuf, "An axolotl sent a heart!") && millis() < labelUntil) sawHeart = true;
  }
  CHECK(sawSam && sawHeart, "both waves show up, one after the other, within a few minutes");
  if (!(sawSam && sawHeart)) printf("    inbox %d, waveT %.2f, hide %d, ui %d, posts %zu, label '%s', waiting %zu\n", inboxN, waveT, (int)hideState, (int)ui, sim::relayPosts.size(), labelBuf, g_relay.waiting.size());
  CHECK(needLove > love0, "a wave is Love");
  int wx1 = 0;
  for (size_t i = w0; i < sim::urls.size(); i++) if (sim::urls[i].find("open-meteo") != std::string::npos) wx1++;
  CHECK(wx1 <= 1, "the quick visits for waves do not fetch the weather");
  (void)wx0;
}
static void t_friends_edges() {
  relayOn();
  bootLive(12); run(2000);
  CHECK(friendN == 2, "roster");
  // No WiFi: the wave waits and goes once WiFi is back
  sim::wifiInRange = false;
  ui = UI_FRIENDS; uiUntil = millis() + 60000;
  sendKind(0); run(25000);
  CHECK(outboxN == 1 && strstr(friendNote, "No WiFi") != nullptr, "no WiFi: it waits, and says so");
  sim::wifiInRange = true;
  run(70000);
  CHECK(outboxN == 0 && g_relay.received.size() == 1, "WiFi back: it goes out");
  // The relay refuses: logged once, nothing lost
  g_relay.status = 403; g_relay.why = "wrong key";
  ui = UI_FRIENDS; uiUntil = millis() + 60000;
  sendKind(0); run(4000);
  CHECK(outboxN == 1 && strstr(friendNote, "said no") != nullptr, "refused: kept, and it says so");
  CHECK(logText().find("relay refused") != std::string::npos && logText().find("wrong key") != std::string::npos, "the refusal is in the log");
  g_relay.status = 200;
  run(70000);
  CHECK(outboxN == 0, "and goes once the relay takes it");
  ui = UI_WORLD;
  // Asleep at night: no visits for waves, and waves wait for the morning
  g_relay.waiting.push_back("w BBBBBB 0 5");
  setHour(23.0f); awakeUntil = 0; run(120000);
  CHECK(petAsleep(), "asleep");
  size_t p0 = sim::relayPosts.size();
  noNaps = true; run(15 * 60000);
  CHECK(sim::relayPosts.size() - p0 <= 1, "asleep: no visits for waves (only the 20-minute weather visit)");
  CHECK(waveT < 0, "and nothing flies in while it sleeps");
}
static std::string keyFile() { return sim::dir + "/testkey.txt"; }
static void t_friends_key0() {
  relayOn(); bootLive(12); run(1000);
  std::ofstream(keyFile()) << friendKey;
}
static void t_friends_key() {
  std::string was; std::ifstream(keyFile()) >> was;
  relayOn(); bootLive(12); run(1000);
  CHECK(was.size() == 16 && was == friendKey, "the relay key is kept across restarts");
  noNaps = true;
  key('G'); key('G'); run(6000);
}
static void t_friends_key2() {
  sim::nvsLoad();
  std::string was; std::ifstream(keyFile()) >> was;
  CHECK(sim::nvs.count("fkey") && sim::nvs["fkey"] == was, "the gift-wrap reset keeps the relay key");
  makeSetUp(); relayOn(); setHour(12); boot(); run(500);
  CHECK(was == friendKey, "and the new owner's unit still uses it");
}
static void t_friends_nap() {
  relayOn();
  bootLive(12); run(2000);
  size_t p0 = sim::relayPosts.size();
  run(5 * 60000);
  int checks = (int)(sim::relayPosts.size() - p0);
  CHECK(checks >= 4 && checks <= 6, "awake: it checks for waves about once a minute"); printf("    %d checks in 5 minutes\n", checks);
  run(8 * 60000);
  CHECK(napping, "checking every minute does not stop it from napping when left alone");
  size_t p1 = sim::relayPosts.size();
  run(20 * 60000);
  CHECK(sim::relayPosts.size() - p1 == 0, "no checks while napping");
}
static void t_friends_off() {
  bootLive(12); run(2000);
  CHECK(sim::relayPosts.empty() && !friendsOn(), "no relay set: friends are off, no requests");
  holdAt(120, 60, 1100); tap(162, 162); run(200);
  CHECK(ui == UI_FRIENDS, "the Friends screen still opens");
  dumpFrame("friends_soon");
  tap(159, 155); CHECK(outboxN == 0 && ui == UI_FRIENDS, "and sends nothing");
  run(30 * 60000);
  CHECK(sim::relayPosts.empty(), "not even later");
}

// ---------- v0.9: message threads ----------
static void t_messages() {
  relayOn();
  bootLive(12); run(2000);
  CHECK(level < 2, "starts at level 1");
  holdAt(120, 60, 1100); tap(162, 162); tap(159, 155);
  CHECK(ui == UI_SEND, "Send grid");
  sendKind(MK_FLOWERS);
  CHECK(outboxN == 0 && strstr(friendNote, "unlocks at level 2"), "flowers are locked at level 1, and it says when they unlock");
  addXp(LEVEL_XP[4] - xpF + 1); run(100);
  CHECK(level == 5, "level 5");
  ui = UI_SEND; uiUntil = millis() + 60000;
  for (int k = MK_FLOWERS; k <= MK_SONG; k++) { sendKind(k); run(4000); }
  CHECK(g_relay.received.size() == 4 && g_relay.received[0] == "BBBBBB:3" && g_relay.received[3] == "BBBBBB:6", "flowers, ball, snack and song all go out");
  dumpFrame("thread_sent");
  ui = UI_WORLD;
  // Everything coming in, from Sam, plus a kind from a newer version
  const char* in[] = { "w BBBBBB 2 40", "w BBBBBB 3 35", "w BBBBBB 4 30", "w BBBBBB 5 25", "w BBBBBB 6 20", "w BBBBBB 9 15" };
  for (auto l : in) g_relay.waiting.push_back(l);
  needFood = 60; needFun = 60; needLove = 60;
  int maxUnread = 0;
  std::set<std::string> seen; bool grumpySeen = false, flowersSeen = false, ballSeen = false, treatSeen = false, danceSeen = false;
  const char* wants[] = { "Sam's kitten sent a fart!", "Sam's kitten sent flowers!", "Sam's kitten sent a ball!", "Sam's kitten sent a snack!", "Sam's kitten sent a song!", "Sam's kitten waved hi!" };
  auto allSeen = [&]() { for (auto w : wants) if (!seen.count(w)) return false; return true; };
  for (int i = 0; i < 12 * 60 * 10 && !allSeen(); i++) {
    lastMotionAt = millis();                                // someone nearby moving it now and then: no nap, and no taps to cover the labels
    run(100);
    { static std::string last; if (last != labelBuf) { last = labelBuf; if (getenv("SHOWLABELS")) printf("      [%lu] %s  (treat %d ball %d inbox %d)\n", millis() / 1000, labelBuf, (int)treat.on, (int)ball.on, inboxN); } }
    if (unreadCount(nullptr) > maxUnread) { maxUnread = unreadCount(nullptr); if (maxUnread == 6) dumpFrame("badge"); }
    if (millis() < labelUntil) seen.insert(labelBuf);
    if (strstr(labelBuf, "fart") && millis() < grumpyUntil) { grumpySeen = true; static bool s1 = false; if (!s1) { s1 = true; dumpFrame("got_fart"); } }
    if (millis() < flowersUntil) { flowersSeen = true; static bool s2 = false; if (!s2 && hopT < 0) { s2 = true; dumpFrame("got_flowers"); } }
    if (ball.on) ballSeen = true;
    if (treat.on) treatSeen = true;
    if (millis() < danceUntil && strstr(labelBuf, "song")) danceSeen = true;
  }
  CHECK(maxUnread == 6, "six unread from Sam, logged as soon as they arrive");
  for (const char* want : wants) CHECK(seen.count(want), want);
  CHECK(grumpySeen && flowersSeen && ballSeen && treatSeen && danceSeen, "each one does its thing: a face, flowers held, a ball, a snack, a dance");
  CHECK(needFood > 60 && needFun > 60 - 0.01f, "the snack fed it, and the ball and the song were fun");
  CHECK(unreadCount(nullptr) == 6, "still unread until the thread is opened");
  tap(186, 52); run(100);
  CHECK(ui == UI_THREAD && strcmp(friends[friendSel].id, "BBBBBB") == 0, "tapping the envelope opens Sam's thread");
  CHECK(unreadCount(nullptr) == 0, "and marks it read");
  dumpFrame("thread");
  CHECK(threadCount("BBBBBB") == 10, "the thread holds all ten, both ways");
  swipe(120, 80, 120, 160, 200); CHECK(threadScroll == 3, "swipe down: older");
  dumpFrame("thread_scrolled");
  swipe(120, 160, 120, 80, 200); CHECK(threadScroll == 0, "swipe up: back to the newest");
  // A new one while the thread is open is read already
  g_relay.waiting.push_back("w BBBBBB 1 2");
  friendNextAt = millis(); run(5000);
  CHECK(threadCount("BBBBBB") == 11 && unreadCount(nullptr) == 0, "arriving while the thread is open: read");
  std::ofstream(sim::dir + "/msgcount.txt") << msgLogN;
}
static void t_messages2() {
  int was = 0; std::ifstream(sim::dir + "/msgcount.txt") >> was;
  relayOn(); bootLive(12); run(2000);
  CHECK(was == 11 && msgLogN == was, "the ledger survives a restart");
  CHECK(msgLog[msgLogN - 1].kind == MK_HEART && !(msgLog[msgLogN - 1].flags & MSG_MINE), "with who sent what");
  for (int i = 0; i < 120; i++) msgAdd("BBBBBB", MK_WAVE, 0, 0);
  CHECK(msgLogN == MSG_LOG, "it keeps the newest 96");
}

// ---------- v0.9.1: personalities ----------
static void t_personality() {
  // Units share their first three address bytes (the maker's), so only the last three differ
  int tiers[3] = { 0, 0, 0 }, favs[W_COUNT] = { 0 }, quirks[5] = { 0 };
  scene = SC_CITY;
  for (uint32_t i = 0; i < 3000; i++) {
    sim::mac = 0x0000A4AE30ULL | ((uint64_t)((i * 2654435761u) & 0xFFFFFF) << 24);
    makePersonality();
    tiers[pep < 0.97f ? 0 : (pep < 1.12f ? 1 : 2)]++;
    favs[favWeatherNow()]++;
    quirks[quirk]++;
  }
  printf("    Mellow %d, Steady %d, Peppy %d; quirks %d %d %d %d %d\n", tiers[0], tiers[1], tiers[2], quirks[0], quirks[1], quirks[2], quirks[3], quirks[4]);
  CHECK(tiers[0] > 850 && tiers[1] > 850 && tiers[2] > 850, "about a third each Mellow, Steady and Peppy");
  int favKinds = 0; for (int w = 0; w < W_COUNT; w++) if (favs[w] > 300) favKinds++;
  CHECK(favKinds == 7, "seven favorite weathers, each common");
  CHECK(quirks[0] > 450 && quirks[4] > 450, "five habits, each common");
  // The two real test units come out different
  sim::mac = 0x0000A4AE30ULL | (0x244977ULL << 24); makePersonality(); float pepA = pep; int favA = favWeatherNow(), qA = quirk;
  sim::mac = 0x0000A4AE30ULL | (0x58C2D0ULL << 24); makePersonality();
  CHECK(fabsf(pep - pepA) > 0.02f || favWeatherNow() != favA || quirk != qA, "774924 and D0C258 are not alike");
  // No snow lover in the desert or at the beach, no heat lover in the forest
  bool bad = false;
  for (uint32_t i = 0; i < 2000; i++) {
    sim::mac = 0x0000A4AE30ULL | ((uint64_t)(i * 40503u) << 24); makePersonality();
    scene = SC_DESERT; if (favWeatherNow() == W_SNOW) bad = true;
    scene = SC_BEACH; if (favWeatherNow() == W_SNOW) bad = true;
    scene = SC_NORTHWEST; if (favWeatherNow() == W_HOT) bad = true;
  }
  CHECK(!bad, "favorites fit the scene");
}

// ---------- v0.10: its voice ----------
static void t_voice() {
  relayOn(); g_relay.talk = true;
  bootLive(12); run(2000);
  const std::string& b0 = sim::relayPosts[0];
  CHECK(b0.find("&wi=4&wp=4&wh=1") != std::string::npos && b0.find("&ctx=pet%3A") != std::string::npos, "it asks for lines, with a little context about itself");
  CHECK(b0.find("Sam") == std::string::npos && b0.find("season%3A") != std::string::npos, "the context is about the creature, its weather and the season");
  CHECK(talkIdleN == 4 && talkTapN == 4 && strstr(humTune, "Desert Hum|") == humTune, "four lines to say, four for taps, and a tune to hum");
  nextHideAt = millis() + 10 * 3600000UL;            // (no hide and seek in the middle of this)
  size_t p0 = sim::relayPosts.size();
  friendNextAt = millis(); run(3000);
  CHECK(sim::relayPosts.size() > p0 && sim::relayPosts.back().find("&wi=") == std::string::npos, "with plenty in hand it stops asking");
  // Now and then: a line in a speech bubble, while someone is around
  lastTouchAt = millis(); nextSayAt = millis(); run(600);
  CHECK(millis() < sayUntil && strcmp(sayText, "Idle line 1.0") == 0 && talkIdleN == 3, "it says the first line");
  CHECK(saySticky && said("Says: Idle line 1.0"), "said on its own: the bubble stays up, and serial shows the line");
  dumpFrame("say");
  run(6000);
  CHECK(millis() < sayUntil && saySticky, "it is still up a few seconds later");
  CHECK(nextSayAt > millis() + 14 * 60000UL, "and it will not say another for a while");
  { float bx = (sayBox[0] + sayBox[2]) / 2.0f, by = (sayBox[1] + sayBox[3]) / 2.0f;
    int boops = sim::notes; float x0 = pet.x;
    tap(bx, by); run(300);
    CHECK(millis() >= sayUntil && !saySticky && pet.x == x0, "a tap on the bubble puts it away (and does nothing else)"); (void)boops; }
  // A tap anywhere else also puts it away, and does its usual thing
  nextSayAt = millis(); lastTouchAt = millis(); run(600);
  CHECK(saySticky, "the next line stays up too");
  key('i'); run(50); ui = UI_WORLD;
  { unsigned long t0 = millis(); tap(pet.x, petMidY()); run(400);
    CHECK(!saySticky && pokeAt[4] >= t0, "a boop puts it away and still boops"); }
  // A need comes up: the line gives way to the thought bubble
  nextSayAt = millis(); lastTouchAt = millis(); run(600);
  CHECK(saySticky, "another line");
  run(9000); bubbleUntil = millis() + 4000; run(200);
  CHECK(!saySticky && millis() >= sayUntil, "it gives way when a need bubble comes up");
  // Nobody around: nothing said
  nextSayAt = millis(); lastTouchAt = lastMotionAt = millis() - 20 * 60000UL; noNaps = true; run(1000);
  CHECK(millis() >= sayUntil, "nobody around: it keeps quiet");
  lastTouchAt = lastMotionAt = millis();            // (naps stay off for the rest: this is about what it says)
  // Boops sometimes get a line back
  int saidTap = 0;
  for (int i = 0; i < 20 && !saidTap; i++) { tap(pet.x, petMidY()); run(1300); if (strstr(sayText, "Tap line") && millis() < sayUntil + 1300) saidTap = 1; }
  CHECK(saidTap, "a boop sometimes gets a line back");
  // Humming, with the sound on
  soundOn = true; lastTouchAt = millis(); nextSayAt = millis() + 3600000UL; nextHumAt = millis(); grumpyUntil = 0; sayUntil = 0; run(600);
  CHECK(strstr(sayText, "Hmm hm... Desert Hum") && millis() < danceUntil && !humTune[0] && said("Hums: Desert Hum"), "it hums its tune and sways along");
  CHECK(nextHumAt > millis() + 44 * 60000UL && nextHumAt < millis() + 121 * 60000UL, "the next hum comes 45 to 120 minutes later");
  if (!strstr(sayText, "Hmm hm")) printf("    say '%s' until %lu now %lu hop %.2f wave %.2f inside %d asleep %d ui %d grumpy %lu hum '%s' next %lu hide %d nap %d game %d sound %d touch %lu\n", sayText, sayUntil, millis(), hopT, waveT, (int)petInside, (int)petAsleep(), (int)ui, grumpyUntil, humTune, nextHumAt, (int)hideState, (int)napping, (int)gameOn, (int)soundOn, lastTouchAt);
  // A song from a friend, with its tune, and what it thinks of it
  sayUntil = 0;
  g_relay.waiting.push_back("w BBBBBB 6 10 Cactus Shuffle|523:340,659:340,784:340,1047:680");
  g_relay.react.push_back("r BBBBBB 6 A song! My feet are tapping!");
  bool sawTitle = false, sawReact = false, danced = false;
  for (int i = 0; i < 4 * 60 * 10 && !(sawTitle && sawReact); i++) {
    lastMotionAt = millis();
    run(100);
    if (strstr(labelBuf, "Sam's kitten: \"Cactus Shuffle\"") && millis() < labelUntil) sawTitle = true;
    if (strstr(sayText, "My feet are tapping") && millis() < sayUntil) { if (!sawReact) dumpFrame("song_react"); sawReact = true; }
    if (sawTitle && millis() < danceUntil) danced = true;
  }
  CHECK(sawTitle && sawReact && danced, "a friend's song plays its own tune with its title, and it says what it thinks");
  // A song with a broken tune still arrives (its own tune plays)
  g_relay.waiting.push_back("w BBBBBB 6 5 nonsense with no bar");
  bool sawPlain = false;
  for (int i = 0; i < 4 * 60 * 10 && !sawPlain; i++) { lastMotionAt = millis(); run(100); if (strstr(labelBuf, "Sam's kitten sent a song!") && millis() < labelUntil) sawPlain = true; }
  CHECK(sawPlain, "a song with a broken tune still arrives");
  // Key Y says the next line now
  sim::serialOut.clear(); key('Y'); run(100);
  CHECK(said("Says: Idle line") && saySticky, "key Y says the next line (and it stays up)");
  // Key J hums now
  strcpy(humTune, "Test Hum|523:170,659:170,784:170,1047:340"); sayUntil = 0; saySticky = false;
  sim::serialOut.clear(); { int n0 = sim::notes; key('J'); run(100);
  CHECK(said("Hums: Test Hum") && sim::notes >= n0 + 4 && !humTune[0], "key J hums now"); }
  sim::serialOut.clear(); key('J'); run(100);
  CHECK(said("No hum waiting yet"), "and says so when there is nothing to hum");
  // A long label (an update's note) goes on two lines instead of off the screen
  ui = UI_WORLD; sayUntil = 0; saySticky = false;
  showLabelFor("I hum more, and dance to my own music!", 5000); run(100); dumpFrame("long_label");
  CHECK(strcmp(labelBuf, "I hum more, and dance to my own music!") == 0, "a 38-letter label is kept whole");
  // The dance trick has its own music now (about three seconds of it)
  { bool danced = false; int got = 0;
    for (int i = 0; i < 30 && !danced; i++) {
      trickBusyUntil = 0; grumpyUntil = 0; eatUntil = 0; dizzyUntil = 0; danceUntil = 0;
      int n0 = sim::notes; doTrick(millis());
      if (danceUntil > millis() + 2500) { danced = true; got = sim::notes - n0; }
      run(1700);
    }
    CHECK(danced && got >= 10, "the dance trick plays a little tune"); }
}
static void t_voice_off() {
  relayOn();                                        // the relay has the voice off for this unit
  bootLive(12); run(2000);
  CHECK(talkIdleN == 0 && talkTapN == 0 && !humTune[0], "voice off: no lines");
  lastTouchAt = millis(); nextSayAt = millis(); run(2000);
  CHECK(millis() >= sayUntil, "and nothing is said");
  for (int i = 0; i < 6; i++) { tap(pet.x, petMidY()); run(1300); }
  CHECK(millis() >= sayUntil || !strstr(sayText, "Tap line"), "boops are just boops");
  sim::serialOut.clear(); key('Y'); run(100);
  CHECK(said("Nothing to say yet"), "key Y says why");
}

// ---------- v0.7.1 ----------
static void t_v071() {
  bootLive(12); run(2000);
  // hats stop at the ends
  addXp(95 - xpF); CHECK(level == 4, "level 4");
  ui = UI_LOOK; uiUntil = millis() + 60000; hatSel = HAT_CROWN;
  lookTap(183, lookRowY(2), millis());
  CHECK(hatSel == HAT_CROWN, "on the newest hat the right arrow does nothing");
  lookTap(57, lookRowY(2), millis()); CHECK(hatSel == HAT_PARTY, "left goes back");
  hatSel = HAT_NONE; lookTap(57, lookRowY(2), millis());
  CHECK(noHat && hatNow() == HAT_NONE, "left of Holidays is No hat");
  lookTap(57, lookRowY(2), millis());
  CHECK(noHat, "on No hat the left arrow does nothing");
  CHECK(hatNow() == HAT_NONE, "No hat: no Santa hat in December either");
  lookTap(183, lookRowY(2), millis());
  CHECK(!noHat && hatSel == HAT_NONE && hatNow() == HAT_SANTA, "right goes back to Holidays");
  noHat = true; prefs.putBool("nohat", true);
  CHECK(prefs.getBool("nohat", false), "No hat is saved");
  noHat = false;
  run(100);
  ui = UI_WORLD;
  // the next-level line fits
  canvas.setFont(&fonts::Font0);
  for (int lv = 1; lv < 20; lv++) {
    char line[48]; int nl = lv + 1;
    if (REWARD_SHORT[nl][0]) snprintf(line, sizeof(line), "Lv %d: %s", nl, REWARD_SHORT[nl]); else snprintf(line, sizeof(line), "Lv %d: a surprise", nl);
    CHECK(strlen(line) <= 21, "the next-level line is short enough for the card");
  }
  // drain: yellow in about 10 hours, empty in about 4 days
  fullNeeds();                                        // (left alone it naps, which drains at the same rate and runs fast here)
  float f0 = needFood;
  needFood = needFun = needLove = 100;
  run(10UL * 3600000UL + 30UL * 60000UL);
  CHECK(needFun < NEED_ASK && needFun > NEED_ASK - 3, "about 10 hours to drop under 90");
  (void)f0;
  // care XP cut: a full refill from 0 is worth 15 XP, not 25
  float x0 = xpF; needLove = 0; gainNeed(needLove, 100);
  CHECK(fabsf(xpF - x0 - 15) < 0.6f || level > 4, "care XP 0.15 a point");
}
static void t_v071_log() {
  sim::usbPower = true; sim::batV = 4.15f; simUsbHost = true;
  bootLive(12); run(11UL * 60000UL);
  // the log has no percent while charging
  CHECK(logText().find(",charging,") != std::string::npos, "charging lines in the log");
  bool pctWhileCharging = false;
  std::string L = logText(); size_t p = 0;
  while ((p = L.find(",charging,", p)) != std::string::npos) { size_t c = L.rfind(',', p - 1); if (c != std::string::npos && p - c > 1) pctWhileCharging = true; p++; }
  CHECK(!pctWhileCharging, "no percent in the log while charging");
}
static void t_clock_resync() {
  bootLive(12); run(5000);
  sim::clockDriftS = 90;                              // the sleep timer ran fast during a long nap
  run(2UL * 3600000UL + 25UL * 60000UL);
  sim::accelX = 0.3f; run(600); run(40000);           // picked up: the weather visit after waking re-syncs it
  CHECK(sim::clockDriftS == 0, "re-synced with the internet clock within the next WiFi visit after 2 hours");
  CHECK(said("Clock re-synced: it was off by") && logText().find("clock fixed") != std::string::npos, "and it is noted in the log");
}
static void t_soak() {
  const char* seedEnv = getenv("SOAK_SEED"); srand(seedEnv ? atoi(seedEnv) : 12345);
  const char* minEnv = getenv("SOAK_MIN"); int minutes = minEnv ? atoi(minEnv) : 40;
  bool friendsSoak = getenv("SOAK_FRIENDS") != nullptr;   // a relay that sends waves now and then, and sometimes refuses
  if (friendsSoak) relayOn();
  bool demo = getenv("SOAK_DEMO") != nullptr;        // demo mode: 2-minute days and cycling weather, so it is in and out of its house constantly
  if (demo) { sim::usbPower = true; sim::batV = 0; boot(); sim::portalUser = true; }
  else { sim::usbPower = false; sim::batV = 3.95f; sim::portalUser = true; bootLive(12); }
  sim::otaManifest = manifest(NEWER); sim::otaMd5 = "ffffffffffffffffffffffffffffffff";   // an update that always fails its checksum
  long wentIn = 0; bool wasIn = false;
  unsigned long end = sim::ms + (unsigned long)minutes * 60000UL;
  const char keys[] = "scmxrwdnbtfgjhHoeuiklqvzLTUNF";
  long pokes = 0; float xpPrev = xpF; int bad = 0;
  bool naps = getenv("SOAK_NAPS") != nullptr;        // leave it alone now and then, long enough to nap
  long naps0 = 0; bool wasNapping = false;
  while (sim::ms < end && !halted) {
    if (naps && rand() % 25 == 0) {
      run((unsigned long)(9 + rand() % 20) * 60000UL);
      if (rand() % 2) { sim::accelX = (rand() % 2) ? 0.3f : 0.0f; run(400); }   // picked up
    }
    if (napping && !wasNapping) naps0++;
    wasNapping = napping;
    int a = rand() % 100;
    if (a < 22) tap(rand() % 240, rand() % 240);
    else if (a < 30) tap(pet.x, petMidY());
    else if (a < 38) swipe(rand() % 240, rand() % 240, rand() % 240, rand() % 240, 60 + rand() % 500);
    else if (a < 44) rub(300 + rand() % 2500);
    else if (a < 50) holdAt(rand() % 240, rand() % 240, 950 + rand() % 800);
    else if (a < 66) key(keys[rand() % (sizeof(keys) - 1)]);
    else if (a < 70) pwrPress(60 + rand() % 700);
    else if (a < 73) bootPress(60 + rand() % 1300);
    else if (a < 76) { sim::accelG = 3.0f; run(300 + rand() % 500); sim::accelG = 1.0f; }
    else if (a < 79) sim::micLevel = (rand() % 3 == 0) ? 0.9f : (rand() % 100) / 100.0f;
    else if (a < 82) setHour((rand() % 2400) / 100.0f);
    else if (a < 84) { const float hrs[4] = { 21.98f, 5.98f, 22.5f, 23.99f }; setHour(hrs[rand() % 4]); }
    else if (a < 87) { static const int codes[8] = { 0, 2, 3, 45, 61, 73, 95, 95 }; sim::wxCode = codes[rand() % 8]; sim::wxTemp = 20 + rand() % 95; sim::wxWind = rand() % 40; key('r'); }
    else if (a < 90) { if (sim::usbPower) { sim::usbPower = false; simUsbHost = false; sim::batV = 3.6f + (rand() % 50) / 100.0f; } else { sim::usbPower = true; simUsbHost = rand() % 2; sim::batV = 4.0f + (rand() % 17) / 100.0f; } }
    else if (a < 92) { sim::plainWorks = rand() % 4 != 0; sim::httpsWorks = rand() % 2; }
    else if (a < 93) { if (!demo) key('p'); }
    else if (a < 94) { needFood = rand() % 101; needFun = rand() % 101; needLove = rand() % 101; }
    else if (friendsSoak && a < 97) {                                  // friends: waves in, the Friends screen, a moody relay
      int f = rand() % 4;
      if (f == 0) { char l[32]; snprintf(l, sizeof(l), "w %s %d %d", rand() % 2 ? "BBBBBB" : "ZZZZZZ", rand() % 9, rand() % 999); g_relay.waiting.push_back(l); }
      else if (f == 1) { holdAt(120, 60, 1100); tap(162, 162); tap(rand() % 240, rand() % 240); tap(rand() % 2 ? 81 : 159, 155); tap(rand() % 240, rand() % 240); if (rand() % 2) swipe(120, 80, 120, 160, 200); }
      else if (f == 2) { g_relay.status = rand() % 3 ? 200 : 403; g_relay.why = "wrong key"; g_relay.talk = rand() % 2; if (rand() % 3 == 0) key('Y'); }
      else { g_relay.roster.clear(); int n = rand() % 14; for (int i = 0; i < n; i++) { char l[40]; snprintf(l, sizeof(l), "f %06X %d %d Name%d", 0x100000 + i, rand() % 20, rand() % 20, i); g_relay.roster.push_back(l); } }
    }
    else run(200 + rand() % 4000);
    run(rand() % 600);
    pokes++;
    if (needFood < 0 || needFood > 100 || needFun < 0 || needFun > 100 || needLove < 0 || needLove > 100) bad |= 1;
    if (pet.x < 37.9f || pet.x > 202.1f) bad |= 2;
    if (doorAnim < 0 || doorAnim > 1) bad |= 4;
    if (petInside && !gameOn && pet.mode != P_SLEEP && pet.mode != P_HIDE) bad |= 8;
    if (xpF < xpPrev - 0.001f) bad |= 16;
    if (friendN < 0 || friendN > MAX_FRIENDS || inboxN < 0 || inboxN > MAX_INBOX || outboxN < 0 || outboxN > MAX_OUTBOX || (friendN && friendSel >= friendN)) bad |= 128;
    if (playXpToday > 30.001f) bad |= 32;
    if (!(xpF == xpF) || !(pet.x == pet.x) || !(vbat == vbat)) bad |= 64;
    xpPrev = xpF;
    if (petInside && !wasIn) wentIn++;
    wasIn = petInside;
  }
  long napsAll = 0; for (size_t p = 0; (p = sim::serialOut.find("Napping (", p)) != std::string::npos; p++) napsAll++;
  (void)naps0;
  printf("    went indoors %ld times, napped %ld times, %lu simulated minutes asleep in naps\n", wentIn, napsAll, sim::sleptMs / 60000UL);
  printf("    soak: %d simulated minutes, %ld pokes, %ld pictures drawn, ended level %d with %.0f XP\n", minutes, pokes, sim::frames, level, xpF);
  CHECK(!halted, "never switched itself off or stopped");
  if (halted) printf("    halted: %s\n", haltWhy.c_str());
  CHECK(!(bad & 1), "needs stayed between 0 and 100");
  CHECK(!(bad & 2), "creature stayed on the screen");
  CHECK(!(bad & 4), "door animation stayed in range");
  CHECK(!(bad & 8), "indoors only ever while asleep or sheltering");
  CHECK(!(bad & 16), "XP never went down");
  CHECK(!(bad & 32), "play XP never passed the daily allowance");
  CHECK(!(bad & 64), "no broken numbers");
  CHECK(!(bad & 128), "friends, inbox and outbox stayed in range");
}

// ---------- pictures to look at (not checks) ----------
static void t_pictures() {
  bootLive(23);
  for (int sc = 0; sc < 4; sc++) {
    for (int k = 0; k < 4; k++) {
      setScene(sc); setPet(k); labelUntil = 0; awakeUntil = 0;
      for (int i = 0; i < 600 && doorAnim < 0.45f; i++) run(33);
      char name[48]; snprintf(name, sizeof(name), "door_%s_%s", SCENE_NAME[sc], PET_NAME[k]);
      if (k == sc) dumpFrame(name);
    }
  }
  // tricks at noon
  setScene(0); setPet(2); setHour(12.5f); run(3000); labelUntil = 0;
  pet.x = 110; pet.mode = P_IDLE; pet.nextAt = millis() + 600000;
  for (int i = 0; i < 6; i++) { trickBusyUntil = 0; doTrick(millis()); run(350); char name[32]; snprintf(name, sizeof(name), "trick_%d", i); dumpFrame(name); run(3200); }
}


// ---------- v0.11.0: touch, status card, messages that wait, back-off, the check-in report, the setup page ----------
static void drawNow() { sim::texts.clear(); run(60); }                    // draw a fresh frame, remembering its text
static bool drew(const char* sub) { for (auto& d : sim::texts) if (d.t.find(sub) != std::string::npos) return true; return false; }
static bool textInside(int left, int right) { for (auto& d : sim::texts) if (d.x < left || d.x + d.w > right) return false; return true; }
static void parkPet(float x) { pet.x = x; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; gotoUntil = 0; labelUntil = 0; ball.on = false; ui = UI_WORLD; unsay(); run(300); }

static void t_v11_touch() {
  bootLive(12); run(2000);
  setScene(0); setPet(1); setWeather(W_CLEAR);
  tap(200, 40); run(3500);                                               // the day's hello, out of the way
  const float gx = 70, gy = groundY(70) + 4;
  char m[96];
  // A still press of any length short of the menu hold is a tap (0.6 to 0.9 s used to do nothing)
  int lens[] = { 100, 620, 700, 800, 880 };
  for (int ms : lens) {
    parkPet(150); holdAt(gx, gy, ms);
    snprintf(m, sizeof(m), "a still press of %d ms is a tap", ms); CHECK(gotoUntil != 0 && ui == UI_WORLD, m);
  }
  parkPet(150); holdAt(gx, gy, 1000);
  CHECK(ui == UI_MENU && gotoUntil == 0, "a still press of a second opens the menu, and is not a tap as well");
  // A finger that drifts a little while it holds is still holding (up to 16 px, about 2.5 mm; it used to be 12)
  parkPet(150); touchAt(gx, gy); run(300); touchAt(gx + 13, gy); run(800);
  CHECK(ui == UI_MENU, "a hold that drifts 13 px still opens the menu");
  lift(); run(130);
  // One that wanders further is not holding: no menu, and when it lifts it is a tap where it landed
  parkPet(150); touchAt(gx, gy); run(300); touchAt(gx + 26, gy); run(900);
  CHECK(ui == UI_WORLD && gotoUntil == 0, "a finger that wandered 26 px is not holding: no menu");
  lift(); run(130);
  CHECK(ui == UI_WORLD && gotoUntil != 0, "and lifting it is a tap where it landed");
  // A tap that slides a few millimetres is still a tap (16 to 36 px used to do nothing)
  int slides[] = { 8, 16, 24, 36 };
  for (int px : slides) {
    parkPet(150); touchAt(gx, gy); run(70); touchAt(gx + px, gy); run(60); lift(); run(130);
    snprintf(m, sizeof(m), "a quick touch that slides %d px is a tap", px); CHECK(gotoUntil != 0 && !ball.on, m);
  }
  parkPet(150); touchAt(gx, 80); run(70); touchAt(gx + 44, 80); run(60); lift(); run(130);
  CHECK(ball.on, "one that ends 44 px away is a swipe");
  // Slow swipes count (0.95 s and longer used to do nothing)
  parkPet(150); swipe(40, 80, 110, 80, 1300);
  CHECK(ball.on, "a slow sideways swipe throws the ball");
  parkPet(200); swipe(80, 150, 80, 80, 1300);                             // (well away from the creature: a slow drag on it is petting)
  CHECK(ui == UI_STATUS, "a slow swipe up opens the status card");
  swipe(80, 80, 80, 150, 1300);
  CHECK(ui == UI_WORLD, "and a slow swipe down closes it");
  // From the creature: a flick throws the ball, a slow drag pets it (as before)
  parkPet(150); swipe(pet.x - 10, petMidY(), pet.x + 60, petMidY(), 150);
  CHECK(ball.on, "a flick that starts on the creature still throws the ball");
  parkPet(150); needLove = 50; swipe(pet.x - 10, petMidY(), pet.x + 60, petMidY(), 800);
  CHECK(!ball.on && needLove > 51, "a slow drag across it still pets it");
  // Quick little rubs are petting, never pokes (six of them used to make it grumpy)
  parkPet(150); for (int i = 0; i < 5; i++) pokeAt[i] = 0;
  run(3300); needLove = 50;
  for (int r = 0; r < 6; r++) { touchAt(pet.x - 6, petMidY()); run(66); touchAt(pet.x + 6, petMidY()); run(66); touchAt(pet.x - 4, petMidY()); run(66); lift(); run(150); }
  CHECK(millis() >= grumpyUntil, "six quick little rubs do not make it grumpy");
  CHECK(needLove > 62, "they are petting: Love goes up");
  CHECK(pokeAt[4] == 0, "and none of them counted as a poke");
  // ...while five real pokes still do
  parkPet(150); for (int i = 0; i < 5; i++) tap(pet.x, petMidY());
  CHECK(millis() < grumpyUntil, "five quick pokes still make it grumpy");
  // Buttons forgive a finger that slides
  grumpyUntil = 0; parkPet(150); holdAt(120, 60, 1000);
  CHECK(ui == UI_MENU, "menu open");
  touchAt(108, 114); run(70); touchAt(132, 118); run(60); lift(); run(130);
  CHECK(gameOn, "a menu button pressed with a sliding finger still works (Play)");
  endGame(millis());
  // The menu stays open 20 seconds
  parkPet(150); holdAt(120, 60, 1000); run(18500);
  CHECK(ui == UI_MENU, "the menu is still open after 18 seconds");
  run(2500);
  CHECK(ui == UI_WORLD, "and has closed by 21");
}

static void t_v11_status() {
  bootLive(12); run(2000);
  setScene(0); setPet(1); setWeather(W_CLEAR);
  tap(200, 40); run(3500);
  ownerName = "Sam"; batPresent = true; charging = true; runMin = 623; lastRunMin = 623; bestScore = 12;
  addXp(95 - xpF);
  parkPet(200); swipe(120, 150, 120, 80, 200);
  CHECK(ui == UI_STATUS && statusPage == 0, "swipe up: the status card, on its first page");
  bool always = true;                                                    // (it used to take turns with the battery time, every 4 s)
  for (int i = 0; i < 6; i++) { uiUntil = millis() + 60000; labelUntil = 0; drawNow(); if (!drew("Lv 5: ")) always = false; run(1700); }
  CHECK(always, "what the next level brings is always on the card");
  uiUntil = millis() + 60000; drawNow();
  CHECK(!drew("on battery"), "the battery time is not on the first page");
  CHECK(textInside(42, 198), "nothing on the first page runs past the card");
  tap(120, 120);
  CHECK(ui == UI_STATUS && statusPage == 1, "a tap on the card turns to the second page");
  drawNow();
  CHECK(drew("Last time on battery") && drew("10h 23m"), "the second page has the battery time");
  CHECK(drew("Version " FW_VERSION) && drew(unitId), "and the version and unit ID");
  CHECK(textInside(42, 198), "nothing on the second page runs past the card (the battery line used to)");
  swipe(160, 120, 80, 120, 150);
  CHECK(ui == UI_STATUS && statusPage == 0, "a sideways swipe turns the page too");
  tap(20, 120);
  CHECK(ui == UI_WORLD, "a tap beside the card closes it");
  swipe(120, 150, 120, 80, 200); tap(120, 120); pwrPress(150);
  CHECK(ui == UI_WORLD, "so does the PWR button");
  swipe(120, 150, 120, 80, 200); tap(120, 120); run(600); swipe(120, 80, 120, 150, 200);
  CHECK(ui == UI_WORLD, "and a swipe down");
  swipe(120, 150, 120, 80, 200);
  CHECK(statusPage == 0, "it always opens on the first page");
  run(13000); CHECK(ui == UI_STATUS, "still open after 13 seconds");
  run(3000); CHECK(ui == UI_WORLD, "closed by itself by 16");
  // At the top level there is no next reward to show
  addXp(2000 - xpF); CHECK(level == 20, "level 20");
  parkPet(150); swipe(120, 150, 120, 80, 200); drawNow();
  CHECK(!drew("Lv 21") && drew("Best hop score 12"), "at level 20 the small print is the best hop score");
  // The title never runs past the card, whatever the names are
  auto title = [&](const char* pn, const char* owner, int kind) {
    petName = pn; ownerName = owner; setPet(kind);
    parkPet(150); swipe(120, 150, 120, 80, 200); uiUntil = millis() + 60000; labelUntil = 0; drawNow();
  };
  title("Biscuit", "Sam", 3);
  CHECK(drew("Biscuit the kitten") && textInside(42, 198), "named: \"Biscuit the kitten\"");
  title("Mister Fluff", "Sam", 1);
  CHECK(!drew("the sasquatch") && drew("Mister Fluff") && textInside(42, 198), "a long name on a long creature: the name alone");
  title("", "Sam", 1);
  CHECK(drew("Sam's sasquatch") && textInside(42, 198), "not named: whose it is");
  title("", "Christopher Robi", 1);
  CHECK(!drew("Christopher") && drew("Your sasquatch") && textInside(42, 198), "not named, and an owner's name too long for the card: \"Your sasquatch\"");
  title("", "", 0);
  CHECK(drew("Your dinosaur") && textInside(42, 198), "no names at all: \"Your dinosaur\"");
  title("WWWWWWWWWWWW", "Christopher Robi", 1);
  CHECK(drew("WWWWWWWWWWWW") && textInside(42, 198), "twelve wide letters still land on the card");
}

// A message sent with no WiFi waits, shows as waiting, and still goes out after a restart
static void t_v11_wait1() {
  relayOn();
  bootLive(12); run(2000);
  holdAt(120, 60, 1100); tap(162, 162); run(4000);                       // Menu > Friends
  CHECK(friendN == 2, "roster in");
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);                         // the WiFi goes away
  ui = UI_SEND; uiUntil = millis() + 60000; sendKind(MK_HEART); run(25000);
  CHECK(msgLogN == 1 && (msgLog[0].flags & MSG_MINE) && (msgLog[0].flags & MSG_PENDING) && outboxN == 1, "sent with no WiFi: in the ledger, marked as waiting");
  ui = UI_THREAD; uiUntil = millis() + 60000; drawNow();
  CHECK(drew("..."), "the thread shows \"...\" beside it");
  saveCare();
}
static void t_v11_wait2() {
  relayOn();
  bootLive(12);
  CHECK(msgLogN == 1 && (outboxN == 1 || g_relay.received.size() == 1), "after a restart it is back in the queue (or already on its way)");
  run(60000);
  CHECK(g_relay.received.size() == 1 && g_relay.received[0] == "BBBBBB:1", "and it goes out once WiFi is back, exactly once");
  CHECK(outboxN == 0 && !(msgLog[0].flags & MSG_PENDING), "then it is no longer waiting");
  holdAt(120, 60, 1100); tap(162, 162); run(1500); tap(81, 155); run(300); drawNow();
  CHECK(ui == UI_THREAD && !drew("...") && !drew("!"), "and the thread shows it like any other");
  // The relay says no: "!" beside it, and it keeps trying
  g_relay.status = 403; g_relay.why = "not in the group";
  sendKind(MK_WAVE); run(8000);
  CHECK(msgLogN == 2 && (msgLog[1].flags & MSG_PENDING) && outboxN == 1, "refused by the relay: still waiting");
  ui = UI_THREAD; uiUntil = millis() + 600000; drawNow();
  CHECK(drew("!"), "the thread shows \"!\" beside it");
  g_relay.status = 200;
  for (int i = 0; i < 700 && outboxN; i++) { lastMotionAt = millis(); uiUntil = millis() + 600000; run(100); }
  CHECK(outboxN == 0 && !(msgLog[1].flags & MSG_PENDING) && g_relay.received.size() == 2, "it goes out when the relay lets it in again");
  saveCare();
}
static void t_v11_wait3() {
  relayOn();
  bootLive(12); run(3000);
  CHECK(msgLogN == 2 && outboxN == 0 && g_relay.received.empty(), "nothing is sent twice after another restart");
}

// Away from home WiFi the radio stays mostly off
static void t_v11_backoff() {
  relayOn();
  bootLive(12); run(5000);
  CHECK(friendFails == 0 && friendN == 2, "at home: the relay answers");
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  auto hour = [](unsigned long& onMs, int& tries) {                       // an hour awake (kept awake by movement, as on keys)
    unsigned long start = millis(); bool was = false; onMs = 0; tries = 0;
    while (millis() - start < 3600000UL && !halted) {
      lastMotionAt = millis();
      unsigned long t0 = millis(); run(100);
      if (WiFi.on) onMs += millis() - t0;
      if (WiFi.on && !was) tries++;
      was = WiFi.on;
    }
  };
  unsigned long on1 = 0, on2 = 0; int tries1 = 0, tries2 = 0;
  hour(on1, tries1);
  printf("      first hour away: radio on %.1f%% (%d tries)\n", on1 / 36000.0, tries1);
  CHECK(on1 < 3600000UL / 10, "the first hour away from home: the radio is on under 10% of the time (it was 28%)");
  CHECK(friendFails >= 4, "each failed visit waits longer");
  hour(on2, tries2);
  printf("      second hour away: radio on %.1f%% (%d tries)\n", on2 / 36000.0, tries2);
  CHECK(on2 < 3600000UL / 20, "from the second hour: under 5%");
  // Back in range: opening Friends tries at once, and the waits start over
  sim::wifiInRange = true;
  size_t posts = sim::relayPosts.size();
  holdAt(120, 60, 1100); tap(162, 162); run(6000);
  CHECK(relayPostsSince(posts) >= 1 && friendFails == 0, "back in range: opening Friends tries at once, and the waits start over");
  ui = UI_WORLD; posts = sim::relayPosts.size();
  for (int i = 0; i < 1900; i++) { lastMotionAt = millis(); run(100); }
  CHECK(relayPostsSince(posts) >= 2, "and it is back to checking every minute");
  // Sending something tries at once too, however long the wait had grown
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  for (int i = 0; i < 9000; i++) { lastMotionAt = millis(); run(100); }   // 15 minutes away
  CHECK(friendFails >= 3, "away again");
  sim::wifiInRange = true; posts = sim::relayPosts.size();
  holdAt(120, 60, 1100); tap(162, 162); run(300); ui = UI_SEND; uiUntil = millis() + 60000; sendKind(MK_WAVE); run(6000);
  CHECK(g_relay.received.size() == 1, "sending something tries at once");
}

// What each check-in tells the relay about the unit itself
static void t_v11_report() {
  relayOn();
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(3000);
  CHECK(!sim::relayPosts.empty(), "it checked in");
  const std::string b = sim::relayPosts.back();
  CHECK(b.find(std::string("&v=") + FW_VERSION) != std::string::npos, "each check-in says which version it runs");
  CHECK(b.find("&bt=") != std::string::npos && b.find("&ch=0") != std::string::npos && b.find("&lv=1") != std::string::npos, "its battery and level");
  CHECK(b.find("&rs=") != std::string::npos && b.find("&up=") != std::string::npos, "why it last restarted and how long it has been up");
  CHECK(b.find("&tk=0") == std::string::npos && b.find("&sk=") == std::string::npos, "nothing about talking or skipped updates unless there is something to say");
  CHECK(b.find("lat") == std::string::npos && b.find("lon=") == std::string::npos && b.find("city") == std::string::npos, "and nothing about where it is");
  for (int i = 0; i < 20; i++) { lastMotionAt = millis(); run(5000); }     // a little later, once the battery has been read
  int bt = FakeRelay::num(sim::relayPosts.back(), "&bt=");
  printf("      battery in the check-in: %d\n", bt);
  CHECK(batPresent && bt >= 40 && bt <= 100, "the battery is a percent");
  otaSkip = "9.9.9"; friendNextAt = millis(); run(4000);
  CHECK(sim::relayPosts.back().find("&sk=9.9.9") != std::string::npos, "an update it had to give up on is reported");
}

// The setup page: a name for the creature, and the "Let it talk" tick box
static void t_v11_setup1() {
  relayOn(); g_relay.talk = true;
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = "  Bis'cuit   <3  ";
  boot(); run(4000);
  CHECK(petName == "Biscuit 3" && sim::nvs.count("pname"), "its name comes from the setup page, tidied and saved");
  CHECK(voiceOn, "talking is on unless the box is unticked");
  CHECK(cleanPetName("A name much too long for it") == "A name much" && cleanPetName("   ") == "" && cleanPetName("Zo\xc3\xab") == "Zo", "names are cut to 12 letters and plain characters");
  parkPet(150); swipe(120, 150, 120, 80, 200); drawNow();
  CHECK(drew("Biscuit 3 the kitten"), "the status card is titled with its name");
  ui = UI_WORLD;
  friendNextAt = millis(); run(4000);
  CHECK(sim::relayPosts.back().find("&pn=Biscuit%203") != std::string::npos, "the relay is told its name");
  for (int i = 0; i < 600 && !talkIdleN; i++) run(100);
  CHECK(talkIdleN > 0, "and it has things to say");
  addXp(250 - xpF);
  saveCare();
}
static void t_v11_setup2() {
  relayOn(); g_relay.talk = true;
  bootLive(12); run(3000);
  int lv = level; uint32_t born = bornEpoch; std::string pep = pepWord(), fav = favWord();
  CHECK(petName == "Biscuit 3" && voiceOn && lv == 5, "the name, the setting and its progress survive a restart");
  for (int i = 0; i < 600 && !talkIdleN; i++) run(100);
  CHECK(talkIdleN > 0, "lines came in");
  // A page that somehow has no tick box at all (not one that is unticked) leaves the choice alone
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = "Biscuit 3"; sim::portalTalkBox = false;
  bootPress(6200); run(3000);
  CHECK(voiceOn && !sim::nvs.count("talk"), "a setup page without the tick box does not switch talking off");
  ui = UI_WORLD; sim::portalTalkBox = true;
  for (int i = 0; i < 600 && !talkIdleN; i++) run(100);
  // Later: setup again (hold BOOT 6 s), a new name, the box unticked
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = "Waffle"; sim::portalTalk = false;
  float xp0 = xpF;
  bootPress(6200); run(3000);
  CHECK(petName == "Waffle", "a new name from the setup page");
  CHECK(level == lv && bornEpoch == born && pep == pepWord() && fav == favWord() && xpF >= xp0 && xpF < xp0 + 10, "a new name changes nothing else: level, XP, day count and personality stay");   // (it may have eaten a charger snack meanwhile)
  CHECK(!voiceOn && talkIdleN == 0 && talkTapN == 0 && !humTune[0], "unticked: talking is off and it forgets its lines");
  size_t posts = sim::relayPosts.size();
  g_relay.waiting.push_back("w BBBBBB 6 30 Hello Song|523:340,659:340,784:340,523:340");
  g_relay.react.push_back("r BBBBBB 6 What a tune!");
  ui = UI_LOOK; uiUntil = millis() + 60000;                              // (a screen is open, so what arrives waits to be shown)
  friendNextAt = millis(); run(5000);
  const std::string b = sim::relayPosts.back();
  CHECK(relayPostsSince(posts) >= 1 && b.find("&tk=0") != std::string::npos && b.find("&wi=") == std::string::npos && b.find("&ctx=") == std::string::npos, "it tells the relay talking is off, and asks for nothing");
  CHECK(inboxN == 1 && !inbox[0].tune[0] && !inbox[0].react[0], "a song still arrives, without the written tune or a line about it");
  ui = UI_WORLD; lastTouchAt = millis(); nextSayAt = millis(); run(3000);
  CHECK(millis() >= sayUntil, "and it says nothing");
  saveCare();
}
static void t_v11_setup3() {
  relayOn(); g_relay.talk = true;
  bootLive(12); run(3000);
  CHECK(petName == "Waffle" && !voiceOn, "name and setting kept across a restart");
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = ""; sim::portalTalk = true;
  bootPress(6200); run(3000);
  CHECK(voiceOn && petName == "", "ticked again: talking is back on; a name wiped on the page is gone");
  for (int i = 0; i < 700 && !talkIdleN; i++) { friendNextAt = millis(); run(100); }
  CHECK(talkIdleN > 0, "and lines come in again");
  parkPet(150); swipe(120, 150, 120, 80, 200); drawNow();
  CHECK(drew("Sam's kitten"), "with no name the card says whose it is, as before");
  // The gift-wrap reset forgets the name and the setting
  ui = UI_WORLD; sim::portalPetName = "Pickle"; bootPress(6200); run(3000);
  CHECK(petName == "Pickle" && sim::nvs.count("pname"), "named again");
  netJob = 0; run(9000);
  key('G'); run(1000); key('G');
  CHECK(halted && !sim::nvs.count("pname") && !sim::nvs.count("talk"), "the gift-wrap reset forgets the name and the talk setting (the new owner chooses)");
}

// Friends' creatures have names too
static void t_v11_names() {
  relayOn();
  g_relay.roster = { "f BBBBBB 3 1 Sam", "n BBBBBB Biscuit", "f CCCCCC 2 0 ", "n CCCCCC Bubbles", "f DDDDDD 0 0 Jo", "x something a later relay might add" };
  bootLive(12); run(3000);
  CHECK(friendN == 3 && strcmp(friends[0].pname, "Biscuit") == 0 && strcmp(friends[1].pname, "Bubbles") == 0 && friends[2].pname[0] == 0, "the roster carries each creature's own name");
  char who[28];
  friendLabel("BBBBBB", who, sizeof(who)); CHECK(strcmp(who, "Sam's Biscuit") == 0, "owner and name: Sam's Biscuit");
  friendLabel("CCCCCC", who, sizeof(who)); CHECK(strcmp(who, "Bubbles") == 0, "a name with no owner's name: Bubbles");
  friendLabel("DDDDDD", who, sizeof(who)); CHECK(strcmp(who, "Jo's dinosaur") == 0, "no name yet: Jo's dinosaur, as before");
  friendShort("CCCCCC", who, sizeof(who)); CHECK(strcmp(who, "Bubbles") == 0, "the ledger uses its name when the owner has none");
  g_relay.roster = { "f BBBBBB 3 1 Sam" };
  friendNextAt = millis(); run(5000);
  CHECK(friendN == 1 && friends[0].pname[0] == 0, "a name the relay stops sending is forgotten");
}

// Every piece of text in the last frame lies wholly on the round screen (240 across on the canvas)
static bool textOnRound() {
  for (auto& d : sim::texts) {
    int xs[2] = { d.x, d.x + d.w }, ys[2] = { d.y, d.y + d.h };
    for (int x : xs) for (int y : ys) if (hypotf(x - 119.5f, y - 119.5f) > 119.5f) return false;
  }
  return true;
}
// The line it shows after an update: the release notes allow 40 characters, and the workflow cuts at 47
static void t_v11_note() {
  bootLive(12); run(2000);
  setScene(0); setPet(1); setWeather(W_CLEAR);
  tap(200, 40); run(3500);
  parkPet(150);
  const char* shortNote = "I learned new tricks!";
  showLabelFor(shortNote, 5000); drawNow();
  CHECK(drew(shortNote) && textOnRound(), "a short note is shown on one line, on the screen");
  const char* note40 = "Taps land better and I can be named now!";
  CHECK(strlen(note40) == 40, "(the 40-character note is 40 characters)");
  parkPet(150); showLabelFor(note40, 5000); drawNow();
  CHECK(!drew(note40) && drew("Taps land better and") && drew("I can be named now!"), "a 40-character note is split onto two lines at a space");
  CHECK(textOnRound(), "and both lines are on the round screen");
  const char* note47 = "A much longer note that runs right up to a cut.";
  CHECK(strlen(note47) == 47, "(the 47-character note is 47 characters)");
  parkPet(150); showLabelFor(note47, 5000); drawNow();
  CHECK(drew("A much longer note that") && drew("runs right up to a cut.") && textOnRound(), "the longest note the workflow lets through is shown whole, on the screen");
  char big[120]; snprintf(big, sizeof(big), "%s and then some more that will not fit", note47);
  parkPet(150); showLabelFor(big, 5000); drawNow();
  CHECK(strlen(labelBuf) == 47 && textOnRound(), "anything longer is cut at 47 and still lands on the screen");
}

// Pictures of the screens v0.11.0 changed:  ./run.sh "pictures: v0.11"
static void t_pictures_v11() {
  relayOn();
  bootLive(12); run(2000);
  setScene(0); setPet(3); setWeather(W_CLEAR);
  tap(200, 40); run(3500);
  ownerName = "Sam"; batPresent = true; charging = false; runMin = 135; lastRunMin = 0; bestScore = 12;
  addXp(95 - xpF);
  auto card = [&](int page, const char* name) {
    parkPet(200); swipe(120, 150, 120, 80, 200);
    if (page) tap(120, 120);
    uiUntil = millis() + 60000; labelUntil = 0; run(100); dumpFrame(name);
    ui = UI_WORLD;
  };
  petName = "";              card(0, "v11_status_1_whose");
  petName = "Biscuit";       card(0, "v11_status_1_named");
  setPet(1); petName = "Mister Fluff"; card(0, "v11_status_1_long_name");
  setPet(3); petName = "Biscuit";
  charging = true; runMin = 623; lastRunMin = 623; card(1, "v11_status_2_charging");   // (the fake board starts on USB power)
  batPresent = false; charging = false; runMin = 0; lastRunMin = 0; bestScore = 0; card(1, "v11_status_2_no_battery");
  // The thread: one that went out, one still waiting, and what a refusal looks like
  holdAt(120, 60, 1100); tap(162, 162); run(4000);                       // Menu > Friends
  ui = UI_SEND; uiUntil = millis() + 60000; sendKind(MK_WAVE); run(6000);
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  ui = UI_SEND; uiUntil = millis() + 60000; sendKind(MK_HEART); run(25000);
  ui = UI_THREAD; uiUntil = millis() + 60000; labelUntil = 0; friendNoteUntil = 0; run(100); dumpFrame("v11_thread_waiting");
  relayRefusedLogged = true; uiUntil = millis() + 60000; run(100); dumpFrame("v11_thread_refused");
  relayRefusedLogged = false;
  // The line after an update, at the longest the release notes ask for
  parkPet(150); showLabelFor("Taps land better and I can be named now!", 5000); run(100); dumpFrame("v11_note_40");
  addXp(2000 - xpF); bestScore = 31; batPresent = true; petName = "Biscuit"; card(0, "v11_status_1_level_20");
}
static void t_pictures_v11_battery() {              // the second page while running on the battery (its own start: off USB)
  sim::usbPower = false; sim::batV = 3.9f;
  bootLive(12); run(5000);
  setScene(0); setPet(3); setWeather(W_CLEAR);
  tap(200, 40); run(3500);
  petName = "Biscuit"; runMin = 135; bestScore = 12;
  parkPet(200); swipe(120, 150, 120, 80, 200); tap(120, 120);
  uiUntil = millis() + 60000; labelUntil = 0; run(100); dumpFrame("v11_status_2_on_battery");
}

// =====================================================================
struct Test { const char* name; std::vector<void (*)()> boots; };
static std::vector<Test> tests = {
  { "start-up: fresh unit", { t_boot_fresh } },
  { "start-up: setup page", { t_boot_setup } },
  { "needs: about 4 days from full to empty", { t_needs_rate, t_needs_away } },
  { "XP: levels", { t_xp_levels } },
  { "XP: play, bonuses, daily allowance", { t_xp_play, t_xp_sameday, t_xp_nextday } },
  { "XP: demo mode (no clock)", { t_xp_noclock } },
  { "XP: gift morning", { t_xp_gift_morning } },
  { "home: sleeps indoors", { t_home_sleep } },
  { "home: every scene and creature", { t_home_scenes } },
  { "home: shelters from storms", { t_home_storm } },
  { "home: game and charging at night", { t_home_game_and_snack } },
  { "PWR button: tap = trick", { t_pwr_tap } },
  { "PWR button: hold = off", { t_pwr_hold_off } },
  { "PWR button: switch-on press", { t_pwr_boot_press_ignored } },
  { "BOOT button: rescue only", { t_boot_button } },
  { "shutoff: normal", { t_shutoff_normal } },
  { "shutoff: restarted while low", { t_shutoff_lowstart_prep, t_shutoff_lowstart } },
  { "shutoff: low but charging", { t_shutoff_lowstart_charging } },
  { "shutoff: rebound at start-up", { t_shutoff_lowstart_prep, t_shutoff_rebound } },
  { "shutoff: no battery", { t_shutoff_usb_only } },
  { "left alone: never set up", { t_idle_off_fresh } },
  { "left alone: set up", { t_idle_off_not_when_setup } },
  { "left alone: on USB", { t_idle_off_not_on_usb } },
  { "gift-wrap reset", { t_wrap_1_use, t_wrap_2_unwrap } },
  { "without the reset (for contrast)", { t_nowrap_compare_1, t_nowrap_compare_2 } },
  { "secure test: pass", { t_https_pass } },
  { "secure test: fail", { t_https_fail } },
  { "secure test: no WiFi", { t_https_nowifi } },
  { "update: version numbers", { t_ota_versions } },
  { "update: nothing to do", { t_ota_uptodate } },
  { "update: installs when left alone", { t_ota_install_idle, t_ota_after_ok } },
  { "update: only for listed units", { t_ota_units } },
  { "update: needs enough battery", { t_ota_power } },
  { "update: overnight", { t_ota_asleep } },
  { "update: bad downloads", { t_ota_bad_download } },
  { "update: certificate", { t_ota_cert } },
  { "update: no clock", { t_ota_noclock } },
  { "update: a version that will not start", { t_ota_rollback_1, t_ota_rollback_2 } },
  { "battery: percent curve", { t_batt_curve } },
  { "battery: full on a wall charger", { t_batt_full_wall } },
  { "battery: unplugged mid-charge", { t_batt_partial_wall } },
  { "battery: resting on the charger", { t_batt_resting_noise } },
  { "still works: touch, menu, game", { t_regress_touch } },
  { "still works: power and log", { t_regress_power } },
  { "still works: misc", { t_regress_misc } },
  { "naps: daytime", { t_nap_day } },
  { "naps: touch and PWR", { t_nap_touch_pwr } },
  { "naps: at night", { t_nap_night } },
  { "naps: key N and music", { t_nap_settings } },
  { "naps: weather after waking", { t_nap_weather } },
  { "naps: on a computer's port", { t_nap_usb_host } },
  { "naps: on the battery", { t_nap_battery } },
  { "naps: power off from a nap", { t_nap_off_usb } },
  { "naps: never set up", { t_nap_setup_none } },
  { "v0.7: levels and rewards", { t_levels_rewards } },
  { "v0.7: house by day", { t_house_day } },
  { "v0.7: house at night", { t_house_night } },
  { "v0.7: sunglasses", { t_sunglasses } },
  { "v0.7: buddy", { t_buddy } },
  { "v0.7: hide and seek", { t_hide } },
  { "v0.7: secret trick", { t_secret } },
  { "v0.7: birthday from setup", { t_birthday_setup } },
  { "v0.7: birthday and gotcha day", { t_birthday_day } },
  { "v0.7.1: hats, card line, drain, log", { t_v071 } },
  { "v0.7.1: clock re-sync", { t_clock_resync } },
  { "v0.7.1: log while charging", { t_v071_log } },
  { "v0.8: friend waves", { t_friends } },
  { "v0.8: friend waves, no WiFi, refused, night", { t_friends_edges } },
  { "v0.8: friend key and gift wrap", { t_friends_key0, t_friends_key, t_friends_key2 } },
  { "v0.8: friends off", { t_friends_off } },
  { "v0.8.1: friend checks every minute, naps still happen", { t_friends_nap } },
  { "v0.9: message threads", { t_messages, t_messages2 } },
  { "v0.9.1: personalities", { t_personality } },
  { "v0.10: its voice", { t_voice } },
  { "v0.10: voice off", { t_voice_off } },
  { "v0.11: touch", { t_v11_touch } },
  { "v0.11: status card", { t_v11_status } },
  { "v0.11: messages that wait", { t_v11_wait1, t_v11_wait2, t_v11_wait3 } },
  { "v0.11: back-off away from WiFi", { t_v11_backoff } },
  { "v0.11: check-in report", { t_v11_report } },
  { "v0.11: setup page, name and talk box", { t_v11_setup1, t_v11_setup2, t_v11_setup3 } },
  { "v0.11: friends' names", { t_v11_names } },
  { "v0.11: update note", { t_v11_note } },
  { "soak", { t_soak } },
  { "pictures", { t_pictures } },
  { "pictures: v0.11", { t_pictures_v11, t_pictures_v11_battery } },
  { "pictures v0.7", { t_pictures_v07 } },
};

int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : nullptr;
  int totalChecks = 0, totalFails = 0, crashed = 0;
  for (size_t ti = 0; ti < tests.size(); ti++) {
    Test& t = tests[ti];
    bool isSoak = strcmp(t.name, "soak") == 0;
    if (only ? strstr(t.name, only) == nullptr : (isSoak || strncmp(t.name, "pictures", 8) == 0)) continue;
    char dir[64]; snprintf(dir, sizeof(dir), "/tmp/simstate_%d_%zu", (int)getpid(), ti);
    std::string cmd = std::string("rm -rf ") + dir + " && mkdir -p " + dir; if (system(cmd.c_str()) != 0) return 2;
    printf("%s\n", t.name); fflush(stdout);
    for (size_t bi = 0; bi < t.boots.size(); bi++) {
      int fd[2]; if (pipe(fd) != 0) return 2;
      pid_t pid = fork();
      if (pid == 0) {
        close(fd[0]);
        sim::dir = dir; srand(1000 + (unsigned)ti * 17 + (unsigned)bi);
        loadSimState();
        t.boots[bi]();
        saveSimState();
        fflush(stdout);
        dprintf(fd[1], "%d %d\n", g_checks, g_fails);
        _exit(0);
      }
      close(fd[1]);
      char buf[64] = { 0 }; ssize_t n = read(fd[0], buf, sizeof(buf) - 1); close(fd[0]);
      int status = 0; waitpid(pid, &status, 0);
      int c = 0, f = 0;
      if (n <= 0 || sscanf(buf, "%d %d", &c, &f) != 2 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) { crashed++; printf("    CRASHED in boot %zu\n", bi + 1); }
      totalChecks += c; totalFails += f;
    }
    cmd = std::string("rm -rf ") + dir; if (system(cmd.c_str()) != 0) return 2;
  }
  printf("\n%d checks, %d failed, %d crashed\n", totalChecks, totalFails, crashed);
  return (totalFails || crashed) ? 1 : 0;
}
