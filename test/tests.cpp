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
// What the sketch itself starts with, read before any boot() changes them for the checks
static const bool slideOnAsShipped = slideOn, stripsOnAsShipped = stripsOn, rowsOnAsShipped = rowsOn;
static const int polishAsShipped = polish, rollRowsAsShipped = rollRows;

static int g_checks = 0, g_fails = 0;
static bool halted = false;
static std::string haltWhy;
#define CHECK(cond, msg) do { g_checks++; if (!(cond)) { g_fails++; printf("    FAIL: %s   [line %d]\n", msg, __LINE__); } } while (0)

// What the glass must show for the canvas as it stands: each of its 412x412 dots is the canvas dot the map names
static std::vector<uint16_t> glassWanted() {
  std::vector<uint16_t> g(412 * 412);
  for (int y = 0; y < 412; y++) for (int x = 0; x < 412; x++) { uint16_t v = cbuf[mapXY[y] * 240 + mapXY[x]]; g[y * 412 + x] = (uint16_t)((v >> 8) | (v << 8)); }
  return g;
}
static long glassWrong(const std::vector<uint16_t>& want) { long n = 0; for (size_t i = 0; i < want.size(); i++) if (sim::glass[i] != want[i]) n++; return n; }
// The same without building the picture first, for the watch below
static long glassOff() {
  long n = 0;
  for (int y = 0; y < 412; y++) {
    const uint16_t* row = cbuf + mapXY[y] * 240; const uint16_t* g = sim::glass.data() + (size_t)y * 412;
    for (int x = 0; x < 412; x++) { uint16_t v = row[mapXY[x]]; if (g[x] != (uint16_t)((v >> 8) | (v << 8))) n++; }
  }
  return n;
}
// The watch (v0.11.15): with it on, after every loop in which anything went to the screen, the glass must show
// exactly the canvas. A part of the picture left unsent that should have gone shows here, whatever led to it.
static bool watchGlass = false;
static long watchLooked = 0, watchBadLoops = 0, watchBadDots = 0;
static std::string watchFirst;

// ---------- driving the fake board ----------
// How many times something has gone to the screen: whole pictures and part pictures (since v0.11.17 a picture is as a
// rule only the rows that changed, so "is it drawing?" is asked of both)
static long sentAll() { return sim::frames + sim::bands; }
// For the checks that are about whole pictures (how a picture is cut into strips, what a whole one costs): every
// picture whole, as serial key 2 has it
static void wholePictures() { rowsOn = false; rowsKnown = false; }
static void netMirror() { if (netJob == 1) { bool ok = refreshFromInternet(); netJob = ok ? 2 : 3; } }   // what netTask does
static bool run(unsigned long ms) {
  if (halted) return false;
  unsigned long end = sim::ms + ms;
  try {
    while (sim::ms < end) {
      long sent0 = sim::frames + sim::bands;
      loop(); netMirror();
      if (watchGlass && sim::frames + sim::bands != sent0 && cbuf && sim::glass.size() == 412u * 412u) {
        watchLooked++;
        long off = glassOff();
        if (off) {
          if (!watchBadLoops) { char b[160]; snprintf(b, sizeof(b), "%ld dots at %lu ms on screen %d (strips %d, rows %d, zoom %d)", off, (unsigned long)sim::ms, (int)ui, (int)stripsOn, (int)rowsOn, (int)viewZoom); watchFirst = b; }
          watchBadLoops++; watchBadDots += off;
        }
      }
    }
  }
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
  ownTricksOn = false;                                   // nor tricks of its own (v0.11.5), which have checks of their own
  slideOn = false;                                       // and cards appear at once (v0.11.12 slides them in over 150 ms; those have their own
}                                                        // checks too): what a check measures after a tap is the settled screen
static void theirOwn() { ownLinesOn = true; hintsLoad(); }
static void makeSetUp() { sim::nvsLoad(); sim::wifiSaved = true; sim::nvs["setupDone"] = "1"; sim::nvsSave(); }
static bool nearly(float a, float b) { return fabsf(a - b) < 0.02f; }
static void bootLive(float hour) { makeSetUp(); setHour(hour); boot(); }
static bool said(const char* t) { return sim::serialOut.find(t) != std::string::npos; }
static int scr(float w) { int v = (int)lroundf(w); if (v < 0) v = 0; if (v > 239) v = 239; for (int i = 0; i < OUT_PX; i++) if (mapXY[i] == v) return i; return 0; }
static void touchAt(float wx, float wy) { sim::tDown = true; sim::tX = scr(wx); sim::tY = scr(wy); }
static void lift() { sim::tDown = false; sim::tLift = true; }
static void tap(float wx, float wy) { touchAt(wx, wy); run(70); lift(); run(130); }
// Taps the middle of something on the menu (a tile, the cog, a settings row), found in the list the menu itself
// keeps of what can be tapped. False when the menu has no such thing on the page that is showing.
static bool lookPick(int id) {                          // the same for the Character screen: a cell, the tab button, OK
  lookLayout();
  for (int i = 0; i < targetN; i++) if (targets[i].id == id) { tap(targets[i].x + targets[i].w / 2.0f, targets[i].y + targets[i].h / 2.0f); return true; }
  return false;
}
static bool menuPick(int id) {
  menuLayout();
  for (int i = 0; i < targetN; i++) if (targets[i].id == id) { tap(targets[i].x + targets[i].w / 2.0f, targets[i].y + targets[i].h / 2.0f); return true; }
  return false;
}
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
  long f0 = sentAll(); run(2000);
  CHECK(sentAll() - f0 > 40, "draws about 30 pictures a second");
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
  // PWR tap wakes it, and (v0.11.5) opens the menu like any other PWR tap in the world
  float xp0 = xpF;
  pwrPress(150); run(700);
  CHECK(!petInside && xpF == xp0 && ui == UI_MENU, "a PWR tap wakes it and opens the menu (no trick)");
  ui = UI_WORLD;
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
  // PWR tap: the menu, as anywhere in the world (until v0.11.5 it popped out for a moment); it stays sheltered
  pwrPress(150); run(900);
  CHECK(ui == UI_MENU && petInside, "PWR tap in a storm: the menu, and it stays in");
  pwrPress(150); run(300);
  CHECK(ui == UI_WORLD && petInside, "PWR again: back to the world, still sheltering");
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
static void houseTapAt();
static void t_pwr_tap() {
  bootLive(12);
  run(1600); fullNeeds(); needFun = 50; xpF = 0;
  float fun0 = needFun;
  // v0.11.5: in the world a PWR tap opens the menu. It used to do a trick.
  pwrPress(150);
  CHECK(ui == UI_MENU && menuPage == 0, "a PWR tap in the world opens the menu, at its first page");
  CHECK(needFun <= fun0 && xpF == 0 && trickBusyUntil <= millis() && dCore.count[EV_TRICK] == 0, "and does no trick: no Fun, no XP, nothing in the diary");
  CHECK(uiUntil > millis() + MENU_OPEN_MS - 2000, "the menu stays open as long as it does after a hold");
  pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR again closes it");
  { uint8_t holds0 = menuHolds; pwrPress(150); CHECK(ui == UI_MENU && menuHolds == holds0, "opening it with PWR is not counted as having found the hold (the nub stays)"); pwrPress(150); }
  // From every other screen it goes home, as before
  int home = 0;
  for (UiMode m : { UI_MENU, UI_STATUS, UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) {
    ui = m; uiUntil = millis() + 60000; run(200);
    pwrPress(150);
    if (ui == UI_WORLD) home++;
  }
  CHECK(home == 6, "from the menu, the status card, Character, Friends, a thread and the send grid, PWR goes home");
  houseTapAt(); run(1500);
  if (ui == UI_HOUSE) { pwrPress(150); CHECK(ui == UI_WORLD, "and from inside the house"); }
  else CHECK(false, "(the house did not open)");
  CHECK(!halted, "short presses never power it off");
  // A trick asked for (serial key q) is still play
  run(4000); ui = UI_WORLD; fun0 = needFun = 50; xpF = 0;
  key('q');
  CHECK(needFun > fun0 && trickBusyUntil > millis(), "key q does a trick");
  CHECK(xpF > 0, "tricks that are asked for earn a little XP");
  key('q');
  CHECK(nearly(playKindXp[PLAY_OTHER], 0.5f), "tricks cannot be spammed (one every 1.6 s)");
  int seenSpin = 0, seenHop = 0, seenDance = 0;
  for (int i = 0; i < 30; i++) {
    run(3500);
    key('q');
    if (spinUntil > millis()) seenSpin++;
    if (hopT >= 0) seenHop++;
    if (danceUntil > millis()) seenDance++;
  }
  if (!(seenSpin > 0 && seenHop > 0 && seenDance > 0)) printf("      spins %d, hops %d, dances %d, inside %d, ui %d\n", seenSpin, seenHop, seenDance, (int)petInside, (int)ui);
  CHECK(seenSpin > 0 && seenHop > 0 && seenDance > 0, "the tricks vary: spins, jumps and dances all turn up");
  // menu and cards
  run(4000);
  holdAt(120, 60, 1100);
  CHECK(ui == UI_MENU, "hold = menu");
  pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR tap closes the menu");
  // the game
  key('g'); run(2500);
  pwrPress(100);
  CHECK((petLift > 0 || jumpV > 0) && ui == UI_WORLD, "in the hop game the PWR button jumps (and opens nothing)");
  key('g'); run(300);
  // sulking: no tricks
  run(4000); grumpyUntil = millis() + 8000; trickBusyUntil = 0; float fun1 = needFun = 50;
  key('q');
  CHECK(needFun <= fun1, "no tricks while it is sulking");
  ui = UI_WORLD;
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
  CHECK(!halted, "and nothing breaks: it goes without until secure connections work again (v0.11.19: there is no plain weather to fall back on)");
  long f0 = sentAll(); run(1000);
  CHECK(sentAll() > f0, "picture keeps moving");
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
  long f0 = sentAll(); run(2000); CHECK(sentAll() > f0 && !demoMode, "the world carries on afterwards");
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
  sim::certBad = "/ota/"; sim::otaManifest = manifest(NEWER);      // (the update server's certificate alone: v0.11.19 checks the weather's too)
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
  menuPick(MI_SNACK);
  CHECK(ui == UI_WORLD && treat.on, "Snack button drops a cookie");
  run(9000);
  CHECK(needFood > 60, "and it eats it");
  holdAt(120, 60, 1100); menuPick(MI_PLAY); run(300);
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
  holdAt(120, 60, 1100); menuPick(MI_STYLE); run(200);
  CHECK(ui == UI_LOOK, "Character screen opens");
  int pk = petKind; lookPick(LK_CELL + PAL_COUNT); run(100);
  CHECK(petKind == (pk + 1) % PK_COUNT, "the creature cell changes the creature (it is the first week)");
  dumpFrame("character_screen");
  lookPick(LK_OK); run(100);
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
  long f0 = sentAll(); run(1000); CHECK(sentAll() - f0 > 20, "picture never freezes");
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
  long f0 = sentAll(); float food0 = needFood; float x0 = pet.x;
  run(60UL * 60000UL);
  CHECK(napping && sentAll() == f0, "an hour later: still napping, no pictures drawn");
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
  CHECK(sentAll() > f0 + 50, "drawing again");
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
  CHECK(trickBusyUntil == tb0 && xpF == xp0 && ui == UI_WORLD, "and that is all: the press that wakes it does no trick and opens no menu (v0.11.5)");
  pwrPress(200); run(100);
  CHECK(ui == UI_MENU, "the next PWR tap opens the menu");
  pwrPress(200); run(100);
  CHECK(ui == UI_WORLD, "and the one after closes it");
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
  openLook(millis()); petPal = 0;
  lookPick(LK_CELL + 2);
  CHECK(petPal == 2, "a tap on a swatch picks that color combo");
  lookPick(LK_CELL + 4);
  CHECK(petPal == 2 && lookCellLockLevel(4) == 8, "below level 8 the fifth, Sparkle, cannot be picked: it waits for level 8");
  addXp(560 - xpF);
  CHECK(level == 8, "level 8");
  lookPick(LK_CELL + 4);
  CHECK(petPal == 4 && strcmp(PALS[petKind][petPal].name, "Sparkle") == 0 && lookCellLockLevel(4) == 0, "level 8: Sparkle can be picked");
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
  pet.x = 80; pet.mode = P_IDLE; pet.nextAt = millis() + 600000;   // (away from the house: a tap on a creature standing at its own wall is a boop)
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
  int perAnswer = 6;                                // how many waiting messages one answer carries; the rest stay waiting. Six, as the
                                                    // relay itself (relay/src/index.js, MAX_DELIVER). 0: all of them at once, as it did
                                                    // until Dec 21, 2026
  std::vector<int> gave;                            // how many each answer that carried any carried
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
    int given = 0;
    while (!waiting.empty() && (perAnswer == 0 || given < perAnswer)) { reply += waiting.front() + "\n"; waiting.erase(waiting.begin()); given++; }
    if (given) gave.push_back(given);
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
// Taps the middle of something on a Friends screen (the friend's page, the mail, or the things to send), found in
// the list that screen keeps of what can be tapped. False when the screen showing has no such thing.
static bool friendsPick(int id) {
  friendsLayout(ui);
  for (int i = 0; i < targetN; i++) if (targets[i].id == id) { tap(targets[i].x + targets[i].w / 2.0f, targets[i].y + targets[i].h / 2.0f); return true; }
  return false;
}
static void sendKind(int k) {
  if (ui == UI_THREAD || ui == UI_FRIENDS) friendsPick(FR_SEND);
  friendsPick(FR_KIND + k);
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
  menuPick(MI_FRIENDS); run(200);
  CHECK(ui == UI_FRIENDS, "Menu > Friends opens the Friends screen");
  dumpFrame("friends_screen");
  CHECK(friendSel == 0, "the first friend is picked");
  swipe(150, 118, 80, 118, 150); CHECK(friendSel == 1, "swipe: next friend");
  friendsPick(FR_NEXT); CHECK(friendSel == 0, "arrow: next friend (wraps round)");
  size_t p0 = sim::relayPosts.size();
  friendsPick(FR_SEND); CHECK(ui == UI_SEND, "Send opens the grid");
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
  friendsPick(FR_BACK); CHECK(ui == UI_FRIENDS, "Back from the thread");
  friendsPick(FR_OK); run(100);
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
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(200);
  CHECK(ui == UI_FRIENDS, "the Friends screen still opens");
  dumpFrame("friends_soon");
  CHECK(!friendsPick(FR_SEND) && outboxN == 0 && ui == UI_FRIENDS, "and sends nothing (there is no Send to tap)");
  run(30 * 60000);
  CHECK(sim::relayPosts.empty(), "not even later");
}

// ---------- v0.9: message threads ----------
static void t_messages() {
  relayOn();
  bootLive(12); run(2000);
  CHECK(level < 2, "starts at level 1");
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); friendsPick(FR_SEND);
  CHECK(ui == UI_SEND, "Send grid");
  sendKind(MK_FLOWERS);
  CHECK(outboxN == 0 && strstr(friendNote, "Needs level 2"), "flowers are locked at level 1, and it says when they unlock");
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
  // v0.11.4: the envelope plays the missed ones again (it used to open the thread)
  {
    run(8000); labelBuf[0] = 0; labelUntil = 0;
    int lv0 = level; float xp0 = xpF;
    std::set<std::string> again;
    tap(186, 52); run(100);
    CHECK(ui == UI_WORLD, "tapping the envelope stays in the world");
    CHECK(unreadCount(nullptr) == 0, "and marks them read");
    CHECK(inboxN + (waveT >= 0 ? 1 : 0) == 6, "all six are lined up to play again");
    for (int i = 0; i < 12 * 60 * 10 && again.size() < 6; i++) {
      lastMotionAt = millis(); run(100);
      if (millis() < labelUntil) for (auto w : wants) if (!strcmp(w, labelBuf)) again.insert(w);
    }
    CHECK(again.size() == 6, "each of the six plays again, with who sent it");
    CHECK(level == lv0 && xpF - xp0 < 15.0f, "a second showing earns no message XP (the replayed snack and ball are real, within the daily cap)");
    run(8000);
    CHECK(inboxN == 0 && unreadCount(nullptr) == 0, "and then the envelope is gone");
    friendSel = 0; openThread(millis()); run(100);
    CHECK(ui == UI_THREAD && strcmp(friends[friendSel].id, "BBBBBB") == 0, "(the thread, from Friends)");
  }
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
  openLook(millis()); lookTab = 1; hatSel = HAT_CROWN; noHat = false;     // the wardrobe: No hat, Holidays, Flower, Party, Crown, Spinner
  lookPick(LK_CELL + 5);
  CHECK(hatSel == HAT_CROWN && lookCellLockLevel(5) == 5, "at level 4 the spinner cannot be picked yet: it waits for level 5");
  lookPick(LK_CELL + 3); CHECK(hatSel == HAT_PARTY && !noHat, "a tap on the party hat puts it on");
  lookPick(LK_CELL + 0);
  CHECK(noHat && hatNow() == HAT_NONE, "the first cell is No hat");
  CHECK(hatNow() == HAT_NONE, "No hat: no Santa hat in December either");
  lookPick(LK_CELL + 1);
  CHECK(!noHat && hatSel == HAT_NONE && hatNow() == HAT_SANTA, "the second is Holidays: in December, the Santa hat");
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
  const char keys[] = "scmxrwdnbtfgjhHoeuiklqvzLTUNFDVAKP123456";
  theirOwn();                                          // its own lines, hints and the nub are all on, as on a real unit
  ownTricksOn = true;                                  // and so are tricks of its own
  slideOn = getenv("SOAK_SLIDES") ? true : slideOnAsShipped;   // cards as on a unit (at once, since v0.11.13); SOAK_SLIDES=1: rising and leaving
  sim::glassFaults = 0; sim::glassWhy.clear();
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); watchGlass = true; watchLooked = watchBadLoops = watchBadDots = 0; watchFirst.clear();   // (v0.11.15) and the glass is watched
  if (getenv("SOAK_WHOLE")) wholePictures();          // SOAK_WHOLE=1: every picture whole from the start, as before v0.11.17 (keys 1, 2 and 5 switch between the ways in any soak)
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
      else if (f == 1) { holdAt(120, 60, 1100); menuPick(MI_FRIENDS); tap(rand() % 240, rand() % 240); friendsPick(rand() % 2 ? FR_MAIL : FR_SEND); tap(rand() % 240, rand() % 240); if (rand() % 2) swipe(120, 80, 120, 160, 200); }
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
    if (dDays.n > DIARY_DAYS || dLog.n > DIARY_NOTES || recentN < 0 || recentN > RECENT_N || ownIdleToday > OWN_IDLE_A_DAY || ownTapToday > OWN_TAP_A_DAY) bad |= 256;
    if (millis() < sayUntil && strlen(sayText) > 46) bad |= 256;
    if (!everSetUp && (dCore.first[EV_MET] || dDays.n || dLog.n)) bad |= 512;
    xpPrev = xpF;
    if (petInside && !wasIn) wentIn++;
    wasIn = petInside;
  }
  long napsAll = 0; for (size_t p = 0; (p = sim::serialOut.find("Napping (", p)) != std::string::npos; p++) napsAll++;
  (void)naps0;
  printf("    went indoors %ld times, napped %ld times, %lu simulated minutes asleep in naps\n", wentIn, napsAll, sim::sleptMs / 60000UL);
  printf("    soak: %d simulated minutes, %ld pokes, %ld whole pictures and %ld part pictures sent, ended level %d with %.0f XP\n", minutes, pokes, sim::frames, sim::bands, level, xpF);
  // One switch-off is right: a unit that has never been set up, on its battery, untouched for ten minutes, is taken
  // to have been switched on by accident in its gift box (see "never set up and left alone"). A soak in demo mode
  // that leaves it alone for long stretches can end that way.
  bool giftBox = halted && !everSetUp && said("never set up and left alone");
  if (giftBox) printf("    (never set up, and left alone on its battery for ten minutes: it switched itself off after %lu simulated minutes, as it should)\n", (unsigned long)(sim::ms / 60000UL));
  CHECK(!halted || giftBox, "never switched itself off or stopped (other than as a unit left alone before it is set up should)");
  if (halted && !giftBox) printf("    halted: %s\n", haltWhy.c_str());
  CHECK(!(bad & 1), "needs stayed between 0 and 100");
  CHECK(!(bad & 2), "creature stayed on the screen");
  CHECK(!(bad & 4), "door animation stayed in range");
  CHECK(!(bad & 8), "indoors only ever while asleep or sheltering");
  CHECK(!(bad & 16), "XP never went down");
  CHECK(!(bad & 32), "play XP never passed the daily allowance");
  CHECK(!(bad & 64), "no broken numbers");
  CHECK(!(bad & 128), "friends, inbox and outbox stayed in range");
  CHECK(!(bad & 256), "the diary, what just happened and its own lines stayed within their limits");
  CHECK(!(bad & 512), "nothing was written in the diary before it was set up");
  if (sim::glassFaults) printf("    the screen was sent something out of turn %ld times, first: %s\n", sim::glassFaults, sim::glassWhy.c_str());
  CHECK(sim::glassFaults == 0, "everything went to the screen in order and filled its window, whichever way it was sent");
  watchGlass = false; sim::glassOn = false;
  printf("    the glass was compared with the canvas after %ld loops that sent something; %ld part pictures among them\n", watchLooked, sim::bands);
  if (watchBadLoops) printf("    the glass differed from the canvas after %ld loops (%ld dots in all), first: %s\n", watchBadLoops, watchBadDots, watchFirst.c_str());
  CHECK(watchBadLoops == 0 && watchLooked > 100, "after every loop that sent anything, the glass showed exactly the canvas: strips, the old way, and changed rows only");
  { int own = 0; for (int i = 0; i < OWN_N; i++) if (ownSaid[i]) own++;
    int kindsSeen = 0; for (int k = 1; k < EV_KINDS; k++) if (dCore.first[k]) kindsSeen++;
    bool sorted = true; for (int i = 1; i < dDays.n; i++) if (dDays.d[i].day < dDays.d[i - 1].day) sorted = false;
    printf("    diary: %d kinds of moment, %d days, %d dated moments; %d of its own lines said; travel naps %s at the end\n", kindsSeen, (int)dDays.n, (int)dLog.n, own, travelNap ? "on" : "off");
    CHECK(sorted || !timeOK, "the diary's days are in order"); }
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



// ---------- pictures of the world at each step of the polish (not checks) ----------
static void t_pictures_world() {
  bootLive(12); addXp(600);
  const float hours[3] = { 12.5f, 18.4f, 23.0f }; const char* hn[3] = { "noon", "dusk", "night" };
  const char* lvEnv = getenv("POLISH"); int lv0 = lvEnv ? atoi(lvEnv) : 0, lv1 = lvEnv ? atoi(lvEnv) : 3;
  for (int lv = lv0; lv <= lv1; lv++) for (int sc = 0; sc < 4; sc++) for (int h = 0; h < 3; h++) {
    polish = (uint8_t)lv;
    setHour(hours[h]); setScene(sc); setPet(sc); autoWeather = false; setWeather(W_CLEAR); awakeUntil = millis() + 3600000UL; noNaps = true;
    run(4000); pet.x = 112; pet.dir = 1; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; labelUntil = 0; sayUntil = 0; bubbleUntil = 0;
    run(1500); labelUntil = 0;
    // (step 3's birds, star and aeroplane come and go with the time: wait for one to be in the picture)
    if (lv == 3) { const float every = h == 0 ? 46.0f : (sc == 3 ? 67.0f : 83.0f), at = h == 0 ? 7.0f : (sc == 3 && h ? 9.0f : 0.45f);
      for (int i = 0; i < 4000; i++) { float t = fmodf(nowS, every); if (fabsf(t - at) < 0.04f) break; run(1); } }
    char name[48]; snprintf(name, sizeof(name), "world%d_%s_%s", lv, SCENE_NAME[sc], hn[h]); dumpFrame(name);
  }
  // weather over step 2 and 3: clouds with an underside, snow over the small things, the cabin's smoke
  for (int lv = 0; lv <= 3; lv += 3) {
    polish = (uint8_t)lv;
    setHour(12.5f); setScene(0); setPet(0); setWeather(W_CLOUDY); run(6000); pet.x = 112; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; labelUntil = 0; run(900); labelUntil = 0;
    { char name[48]; snprintf(name, sizeof(name), "wx%d_desert_cloudy", lv); dumpFrame(name); }
    setScene(1); setPet(1); setWeather(W_SNOW); run(20000); pet.x = 112; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; labelUntil = 0; run(900); labelUntil = 0;
    { char name[48]; snprintf(name, sizeof(name), "wx%d_northwest_snow", lv); dumpFrame(name); }
    setScene(2); setPet(2); setWeather(W_RAIN); run(9000); labelUntil = 0; run(300); labelUntil = 0;
    { char name[48]; snprintf(name, sizeof(name), "wx%d_beach_rain", lv); dumpFrame(name); }
    setScene(3); setPet(3); setWeather(W_FOG); run(6000); pet.x = 112; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; labelUntil = 0; run(900); labelUntil = 0;
    { char name[48]; snprintf(name, sizeof(name), "wx%d_city_fog", lv); dumpFrame(name); }
  }
  polish = (uint8_t)polishAsShipped;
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
  touchAt(146, 72); run(70); touchAt(170, 76); run(60); lift(); run(130);   // (across the Play tile, top right since v0.11.8)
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
  tap(5, 120);                                                          // (the card is round since v0.11.9: beside it is the rim)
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
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(4000);                       // Menu > Friends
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
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(1500); friendsPick(FR_MAIL); run(300); drawNow();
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
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(6000);
  CHECK(relayPostsSince(posts) >= 1 && friendFails == 0, "back in range: opening Friends tries at once, and the waits start over");
  ui = UI_WORLD; posts = sim::relayPosts.size();
  for (int i = 0; i < 1900; i++) { lastMotionAt = millis(); run(100); }
  CHECK(relayPostsSince(posts) >= 2, "and it is back to checking every minute");
  // Sending something tries at once too, however long the wait had grown
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  for (int i = 0; i < 9000; i++) { lastMotionAt = millis(); run(100); }   // 15 minutes away
  CHECK(friendFails >= 3, "away again");
  sim::wifiInRange = true; posts = sim::relayPosts.size();
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); ui = UI_SEND; uiUntil = millis() + 60000; sendKind(MK_WAVE); run(6000);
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
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(4000);                       // Menu > Friends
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
// v0.11.1: back in reach of its WiFi, what just happened (for its voice), the diary, lines of its own,
// hints and the menu nub, travel naps
// =====================================================================
static std::string unUrl(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '%' && i + 2 < s.size()) { o += (char)strtoul(s.substr(i + 1, 2).c_str(), nullptr, 16); i += 2; }
    else if (s[i] == '+') o += ' ';
    else o += s[i];
  }
  return o;
}
static std::string ctxOf(const std::string& body) {       // the context a check-in carried ("" if it carried none)
  size_t p = body.find("&ctx=");
  if (p == std::string::npos) return "";
  size_t e = body.find('&', p + 5);
  return unUrl(body.substr(p + 5, e == std::string::npos ? std::string::npos : e - p - 5));
}
static std::string ctxPart(const std::string& ctx, const char* key) {    // one "key:value" of it
  std::string k = std::string(";") + key + ":";
  std::string c = ";" + ctx;
  size_t p = c.find(k);
  if (p == std::string::npos) return "";
  size_t e = c.find(';', p + k.size());
  return c.substr(p + k.size(), e == std::string::npos ? std::string::npos : e - p - k.size());
}
static void setDate(int mon, int mday) {                    // move the wall clock by whole days until the local date is this one
  for (int i = 0; i < 400; i++) {
    time_t local = (time_t)(sim::epochAtBoot + (long long)(sim::ms / 1000) + sim::wxUtcOff);
    struct tm t; gmtime_r(&local, &t);
    if (t.tm_mon + 1 == mon && t.tm_mday == mday) return;
    sim::epochAtBoot += 86400;
  }
}
static void carry(unsigned long ms) {                       // carried: it sways about once a second
  unsigned long end = sim::ms + ms; int i = 0;
  while (sim::ms < end && !halted) { sim::accelX = (i++ % 2) ? 0.25f : -0.05f; run(1000); }
}
// Away from its WiFi and awake (moving, as on keys) until the waits are at their longest and a try has just failed
static void awayUntilBackedOff() {
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  bool was = false;
  for (long i = 0; i < 2 * 36000 && !halted; i++) {
    lastMotionAt = millis(); run(100);
    if (was && !WiFi.on && friendFails >= 5 && (long)(friendNextAt - millis()) > 15 * 60000L) break;
    was = WiFi.on;
  }
  lastFetchTry = millis(); fetchInterval = FETCH_EVERY_MS;  // (and the weather's own look is twenty minutes off, out of the picture)
}
// How long until it next looks for its WiFi (watching the radio), up to a limit
static long msToNextTry(unsigned long limitMs) {
  unsigned long t0 = millis();
  while (millis() - t0 < limitMs && !halted) { if (WiFi.on) return (long)(millis() - t0); lastMotionAt = millis(); run(100); }
  return -1;
}

// ---------- back in reach ----------
static void t_v111_reach() {
  relayOn();
  sim::usbPower = true; simUsbHost = false; sim::batV = 3.95f;      // (a battery, and a wall charger that is not charging yet)
  bootLive(12); run(8000);
  CHECK(!charging && batPresent, "(on its battery)");
  noNaps = true;
  CHECK(friendFails == 0 && friendN == 2, "at home: the relay answers");
  awayUntilBackedOff();
  CHECK(friendFails >= 5 && (long)(friendNextAt - millis()) > 15 * 60000L, "an hour away: the waits are up to twenty minutes");

  // Home again, and someone touches it: it has not looked for five minutes, so it looks at once
  run(6UL * 60000UL);
  sim::wifiInRange = true;
  size_t posts = sim::relayPosts.size();
  unsigned long lastWx = lastFetchTry;
  tap(200, 40); run(8000);
  CHECK(relayPostsSince(posts) >= 1 && friendFails == 0, "home again and touched: it looks at once, and is back");
  run(30000);
  CHECK(lastFetchTry != lastWx && netFails == 0, "and the weather and the clock are fetched straight after");
  CHECK((long)(friendNextAt - millis()) <= FRIEND_CHECK_S * 1000L, "and it is back to checking every minute");

  // Touched while it is still away, a minute after it last looked: the next look comes five minutes after that one, not twenty
  awayUntilBackedOff();
  run(60000);
  tap(200, 40);
  long wait = msToNextTry(30UL * 60000UL);
  printf("      still away, touched a minute after a try: the next try came %ld s later\n", wait / 1000);
  CHECK(wait > 3 * 60000L && wait < 4 * 60000L + 15000L, "in use away from home: it looks again five minutes after the last look");
  run(25000);                                               // (that try fails too)
  CHECK(!WiFi.on && (long)(friendNextAt - millis()) > 15 * 60000L, "and left alone after that, it is back to its long waits");
  // In use for half an hour away from home: a look every five minutes, no more
  { int tries = 0; bool was = false; unsigned long t0 = millis(), onMs = 0;
    while (millis() - t0 < 30UL * 60000UL && !halted) {
      lastMotionAt = millis();
      if ((millis() / 1000) % 20 == 0) tap(200, 40);
      unsigned long a = millis(); run(100);
      if (WiFi.on) onMs += millis() - a;
      if (WiFi.on && !was) tries++;
      was = WiFi.on;
    }
    printf("      half an hour of use away from home: %d tries, radio on %.1f%%\n", tries, onMs / 18000.0);
    CHECK(tries >= 5 && tries <= 8, "half an hour of use away from home: a look about every five minutes (weather visits included)");
    CHECK(onMs < 30UL * 60000UL / 10, "and the radio is on under 10% of that time"); }

}

// Set down after being carried, with nobody touching it
static void t_v111_reach_setdown() {
  relayOn();
  sim::usbPower = true; simUsbHost = false; sim::batV = 3.95f;
  bootLive(12); run(8000);
  noNaps = true;
  // A minute after a failed look: ten minutes after that look, not twenty
  awayUntilBackedOff();
  carry(60000);                                             // a minute of walking after that failed try
  sim::wifiInRange = true;                                  // ...into the house, onto the hook
  size_t posts = sim::relayPosts.size();
  unsigned long t0 = millis();
  bool back = false;
  while (millis() - t0 < 15UL * 60000UL && !back && !halted) { run(1000); back = relayPostsSince(posts) >= 1; }
  printf("      set down at home a minute after a failed try: back %lu s later\n", (millis() - t0) / 1000);
  CHECK(back && millis() - t0 > 8UL * 60000UL && millis() - t0 < 9UL * 60000UL + 30000UL, "set down at home: it looks ten minutes after its last look, not twenty");

  // Set down when it has not looked for ten minutes: a minute after it comes to rest
  awayUntilBackedOff();
  { unsigned long c0 = millis(); while (millis() - c0 < 11UL * 60000UL && !halted) { lastMotionAt = millis(); run(100); } }
  carry(20000);
  sim::wifiInRange = true;
  posts = sim::relayPosts.size(); t0 = millis(); back = false;
  while (millis() - t0 < 5UL * 60000UL && !back && !halted) { run(1000); back = relayPostsSince(posts) >= 1; }
  printf("      set down at home eleven minutes after a failed try: back %lu s later\n", (millis() - t0) / 1000);
  CHECK(back && millis() - t0 >= 55000UL && millis() - t0 < 80000UL, "set down at home, long since it looked: it looks a minute after coming to rest");

}

// The charger going in; and at home none of this changes anything
static void t_v111_reach_home() {
  relayOn();
  sim::usbPower = true; simUsbHost = false; sim::batV = 3.95f;
  bootLive(12); run(8000);
  noNaps = true;
  CHECK(!charging && batPresent, "(on its battery)");
  awayUntilBackedOff();
  { unsigned long c0 = millis(); while (millis() - c0 < 6UL * 60000UL && !halted) { lastMotionAt = millis(); run(100); } }
  sim::wifiInRange = true;
  size_t posts = sim::relayPosts.size();
  sim::batV = 4.10f; run(12000);                            // the charger goes in
  CHECK(charging && relayPostsSince(posts) >= 1 && friendFails == 0, "plugged in at home: it looks at once");

  // At home nothing changes: no extra visits from touches, movement or the charger
  run(70000);
  posts = sim::relayPosts.size();
  { unsigned long c0 = millis();
    while (millis() - c0 < 10UL * 60000UL && !halted) { if ((millis() / 1000) % 15 == 0) tap(200, 40); sim::accelX = ((millis() / 1000) % 90 < 20) ? ((millis() / 1000) % 2 ? 0.25f : 0.0f) : 0.0f; run(100); } }
  int visits = relayPostsSince(posts);
  printf("      ten minutes at home with touches and movement: %d relay visits\n", visits);
  CHECK(visits >= 8 && visits <= 11, "at home, touches and movement change nothing: one visit a minute, as before");
}

// Sending something
static void t_v111_reach_send() {
  relayOn();
  bootLive(12); run(5000);
  noNaps = true;
  awayUntilBackedOff();
  // Away, and it sends something: a try at once (as before), and the message waits
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(ui == UI_FRIENDS, "the Friends screen");
  for (int i = 0; i < 25; i++) { uiUntil = millis() + 60000; run(1000); }      // (opening Friends tried at once; that try fails)
  CHECK(!WiFi.on && ui == UI_FRIENDS, "(the try that opening Friends made has failed)");
  int fails0 = friendFails;
  sendKind(MK_WAVE); run(300);
  CHECK(outboxN == 1 && WiFi.on, "away from home, sending still looks for WiFi at once");
  run(25000);
  CHECK(outboxN == 1 && friendFails == fails0 + 1 && !WiFi.on, "no WiFi: the message waits");
  // Sent while a try was already under way: that try was not for it, so it gets one of its own
  ui = UI_WORLD; run(1000);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);           // (opening Friends starts a try)
  CHECK(ui == UI_FRIENDS && WiFi.on && netFriendsOnly, "(a try is under way)");
  { int tries = 0; bool was = WiFi.on; unsigned long t0 = millis();
    sendKind(MK_HEART);
    while (millis() - t0 < 60000UL && !halted) { run(100); if (WiFi.on && !was) tries++; was = WiFi.on; }
    CHECK(tries == 1 && outboxN == 2, "sent during a try that then fails: one more try straight away");
    CHECK(!WiFi.on && (long)(friendNextAt - millis()) > 10 * 60000L, "and after that the long waits again"); }
  // Opening Friends while the weather's own look is under way: when that fails, the look Friends asked for still comes at once
  ui = UI_WORLD; run(1000);
  { for (int i = 0; i < 300 && WiFi.on; i++) run(100);
    fetchNow = true; run(2000);
    CHECK(WiFi.on && !netFriendsOnly, "(the weather is looking for WiFi)");
    holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
    int tries = 0; bool was = WiFi.on; unsigned long t0 = millis();
    while (millis() - t0 < 50000UL && !halted) { uiUntil = millis() + 60000; run(100); if (WiFi.on && !was) tries++; was = WiFi.on; }
    CHECK(ui == UI_FRIENDS && tries == 1, "Friends opened while the weather was looking: its own look follows at once, not ten minutes later"); }
  // Home: everything that waited goes out within seconds, whatever the wait had been
  sim::wifiInRange = true;
  size_t got = g_relay.received.size();
  ui = UI_WORLD; run(500);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  sendKind(MK_FART); run(8000);
  CHECK(outboxN == 0 && g_relay.received.size() == got + 3 && friendFails == 0, "home again: sending looks at once and everything that waited goes out");
}

// Waking from a nap: by a touch (someone is there) and by being picked up
static void t_v111_reach_nap() {
  relayOn();
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(5000);
  fullNeeds(); nextHideAt = millis() + 100 * 3600000UL;
  noNaps = true;
  awayUntilBackedOff();
  noNaps = false;
  for (int i = 0; i < 15 * 60 && !napping && !halted; i++) run(1000);
  CHECK(napping, "(away from home, left alone: it naps)");
  run(25UL * 60000UL);                                      // carried home asleep in a bag
  CHECK(napping && !WiFi.on, "(asleep, it does not look for its WiFi)");
  sim::wifiInRange = true;
  size_t posts = sim::relayPosts.size();
  tap(120, 60); run(8000);
  CHECK(!napping && relayPostsSince(posts) >= 1 && friendFails == 0, "woken at home by a touch: it looks at once, and is back");
  // Picked up, with nobody touching it, between five and ten minutes after a failed look: it waits out the ten
  noNaps = true; awayUntilBackedOff(); noNaps = false;
  lastMotionAt = lastTouchAt = millis() - 9UL * 60000UL - 30000UL;       // (it has been lying still for nine and a half minutes)
  for (int i = 0; i < 120 && !napping && !halted; i++) run(1000);
  CHECK(napping, "(asleep again, away)");
  run(5UL * 60000UL);
  { unsigned long sinceTry = millis() - friendTriedAt;
    sim::serialOut.clear();
    sim::accelX = sim::accelX > 0.1f ? -0.1f : 0.35f; run(600);
    CHECK(!napping && said("Woke from a nap: moved"), "(picked up)");
    long wait = msToNextTry(15UL * 60000UL);
    printf("      woken by being picked up %lu s after its last look: the next look came %ld s later\n", sinceTry / 1000, wait / 1000);
    CHECK(sinceTry > 5UL * 60000UL && sinceTry < 9UL * 60000UL && wait >= 0 && labs(wait - (long)(600000UL - sinceTry)) < 3000,
          "woken by being picked up, untouched: it looks ten minutes after its last look (a touch would have made it five)"); }
  // ...and long after its last look: at once
  noNaps = true; awayUntilBackedOff(); noNaps = false;
  for (int i = 0; i < 15 * 60 && !napping && !halted; i++) run(1000);
  CHECK(napping, "(asleep again, away)");
  run(10UL * 60000UL);
  sim::accelX = sim::accelX > 0.1f ? -0.1f : 0.35f; run(600);
  { long wait = msToNextTry(5UL * 60000UL);
    CHECK(!napping && wait >= 0 && wait < 3000, "picked up long after its last look: it looks at once"); }
}

// A day in a pocket: the extra looks stay within bounds
static void t_v111_reach_budget() {
  relayOn();
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(5000);
  noNaps = true;
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  auto hour = [](unsigned long& onMs, int& tries) {         // in a pocket: jostled for a while, then still for a while, over and over
    unsigned long start = millis(); bool was = false; onMs = 0; tries = 0;
    while (millis() - start < 3600000UL && !halted) {
      unsigned long s = ((millis() - start) / 1000) % 150;  // 60 s of movement, 90 s still
      sim::accelX = s < 60 ? ((s % 2) ? 0.25f : -0.05f) : 0.0f;
      unsigned long t0 = millis(); run(200);
      if (WiFi.on) onMs += millis() - t0;
      if (WiFi.on && !was) tries++;
      was = WiFi.on;
    }
  };
  unsigned long on1 = 0, on2 = 0, on3 = 0; int n1 = 0, n2 = 0, n3 = 0;
  hour(on1, n1); hour(on2, n2); hour(on3, n3);
  printf("      in a pocket, set down every two and a half minutes: radio on %.1f%% / %.1f%% / %.1f%% of hours 1 / 2 / 3 (%d / %d / %d tries)\n",
         on1 / 36000.0, on2 / 36000.0, on3 / 36000.0, n1, n2, n3);
  CHECK(on1 < 3600000UL / 10, "first hour in a pocket: the radio is on under 10% of the time");
  CHECK(on2 < 3600000UL * 5 / 100 && on3 < 3600000UL * 5 / 100, "after that: under 5%, however often it is set down (as before this version)");
  CHECK(n3 <= 7, "a look every ten minutes at the most, the weather's own included");
}

// ---------- what just happened, for its voice ----------
static void t_v111_events() {
  relayOn(); g_relay.talk = true;
  sim::usbPower = false; sim::batV = 3.95f;               // (on the battery: on USB it is fed "lightning snacks" now and then)
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  std::string c0 = ctxOf(sim::relayPosts[0]);
  CHECK(c0.find("pet:") == 0 && ctxPart(c0, "ev").empty(), "nothing has happened yet: its context carries no events");
  auto ask = [&]() {                                        // run low on lines, so that the next check-in asks for more
    talkIdleN = 0; size_t p = sim::relayPosts.size(); friendNextAt = millis(); run(4000);
    return sim::relayPosts.size() > p ? ctxOf(sim::relayPosts.back()) : std::string();
  };
  std::string c = ask();
  CHECK(ctxPart(c, "day") == "1" && ctxPart(c, "ev").empty(), "its context says how many days it has been around");
  parkPet(120); tap(pet.x, petMidY()); run(1500);
  key('f'); run(9000);
  key('g'); run(500); key('g'); run(500);
  c = ask();
  std::string ev = ctxPart(c, "ev");
  printf("      ev: '%s'\n", ev.c_str());
  CHECK(ev == "played the hop game, scored 0~had a snack~got booped" || ev == "reached level 2~played the hop game, scored 0~had a snack~got booped",
        "what just happened goes with the request for lines, newest first");
  CHECK(ctxPart(c, "pet") == PET_NAME[petKind] && !ctxPart(c, "season").empty() && ctxPart(c, "lv") == std::to_string(level), "after everything it sent before");
  // No more than five, each short, and the whole thing within bounds
  key('t'); run(300);
  key('q'); run(2500);
  sim::accelG = 3.0f; run(400); sim::accelG = 1.0f; run(200); sim::accelG = 3.0f; run(400); sim::accelG = 1.0f; run(4000);
  key('g'); run(500); gameScore = 23; key('g'); run(500);
  c = ask(); ev = ctxPart(c, "ev");
  int parts = ev.empty() ? 0 : 1; size_t longest = 0, at = 0;
  for (size_t i = 0; i <= ev.size(); i++) if (i == ev.size() || ev[i] == '~') { parts += (i < ev.size()); if (i - at > longest) longest = i - at; at = i + 1; }
  printf("      ev: '%s'\n      (%d things, the longest %zu letters; the whole context %zu)\n", ev.c_str(), parts, longest, c.size());
  CHECK(parts == 5, "at most five things");
  CHECK(ev.find("set a new best hop score of 23") == 0, "the newest first (a best score)");
  CHECK(longest <= 40 && c.size() < 460, "each within the 40 letters the relay keeps, and the whole context within its buffer");
  CHECK(ev.find("got booped") == std::string::npos, "the oldest have dropped off the end");
  // The same thing again is the same happening, not a second one
  key('f'); run(9000); key('f'); run(9000);
  c = ask(); ev = ctxPart(c, "ev");
  { size_t a = ev.find("had a snack"); CHECK(a == 0 && ev.find("had a snack", a + 1) == std::string::npos, "two snacks in ten minutes are told once"); }
  // A friend's message, and one sent
  g_relay.waiting.push_back("w BBBBBB 1 10");
  for (int i = 0; i < 4 * 60 * 10 && !dCore.count[EV_MSG_IN] && !halted; i++) { lastMotionAt = millis(); run(100); }
  run(6000);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  sendKind(MK_FLOWERS); run(300);
  CHECK(outboxN == 0 || level < 2, "(flowers need level 2)");
  sendKind(MK_WAVE); run(6000);
  ui = UI_WORLD; run(500);
  c = ask(); ev = ctxPart(c, "ev");
  printf("      ev: '%s'\n", ev.c_str());
  CHECK(ev.find("sent a kitten a wave") != std::string::npos && ev.find("got a heart from a kitten") != std::string::npos, "messages are told by the friend's creature (v0.11.19)");
  CHECK(c.find("Sam") == std::string::npos, "and its owner's name is nowhere in what goes to the relay for the voice");
  { Recent r; memset(&r, 0, sizeof(r)); char t[48];
    r.kind = EV_MSG_IN; r.a = MK_FLOWERS; strcpy(r.who, "BBBBBB"); recentText(r, t, sizeof(t));
    CHECK(strcmp(t, "got flowers from a kitten") == 0, "flowers read right");
    r.kind = EV_MSG_OUT; recentText(r, t, sizeof(t));
    CHECK(strcmp(t, "sent a kitten flowers") == 0, "both ways");
    strlcpy(friends[0].pname, "Ghost", sizeof(friends[0].pname)); recentText(r, t, sizeof(t));
    CHECK(strcmp(t, "sent Ghost flowers") == 0, "a creature with a name goes by it");
    friends[0].pname[0] = 0; strcpy(r.who, "ZZZZZZ"); recentText(r, t, sizeof(t));
    CHECK(strcmp(t, "sent a friend flowers") == 0, "and one it does not know is a friend");
    r.kind = EV_NAMED; strcpy(r.who, "Mo;~x"); recentText(r, t, sizeof(t));
    CHECK(strchr(t, ';') == nullptr && strchr(t, '~') == nullptr, "nothing in a moment can break up the list it travels in");
    bool fit = true; char who[18] = "ABCDEFGHIJKLMNOPQ";
    for (int k = 1; k < EV_KINDS; k++) for (int a = 0; a < 10; a++) {
      memset(&r, 0, sizeof(r)); r.kind = (uint8_t)k; r.a = a == 9 ? 65535 : a; strcpy(r.who, who);
      if (recentText(r, t, sizeof(t)) && strlen(t) > 46) fit = false;
    }
    CHECK(fit, "every kind of moment fits its buffer, whatever the numbers"); }
  // Three hours on they are old news
  for (int i = 0; i < recentN; i++) recent[i].at -= 3UL * 3600000UL + 1000UL;
  c = ask();
  CHECK(!c.empty() && ctxPart(c, "ev").empty(), "three hours later they are no longer told");
  // A unit with talking switched off tells the relay nothing of the kind
  voiceOn = false; tap(pet.x, petMidY()); run(1500);
  size_t p = sim::relayPosts.size(); friendNextAt = millis(); run(4000);
  CHECK(sim::relayPosts.size() > p && sim::relayPosts.back().find("&ctx=") == std::string::npos && sim::relayPosts.back().find("&tk=0") != std::string::npos,
        "talking off: no context goes out at all");
}

static int hintShowing() {                                  // which hint is on the screen now (-1: none)
  if (millis() >= labelUntil) return -1;
  for (int h = 0; h < H_COUNT; h++) if (strcmp(labelBuf, HINT_TEXT[h]) == 0) return h;
  return -1;
}

// ---------- the diary ----------
static uint32_t simNow() { return (uint32_t)sim_time_now(); }
static int noteCount(int kind) { int n = 0; for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == kind) n++; return n; }
static const DiaryNote* noteOf(int kind) { for (int i = dLog.n - 1; i >= 0; i--) if ((dLog.e[i].kind & 0x7F) == kind) return &dLog.e[i]; return nullptr; }
static bool guessed(int bit) { return (dCore.guessed[bit / 32] >> (bit % 32)) & 1; }
static bool anyGuess() {
  if (dCore.guessed[0] || dCore.guessed[1]) return true;
  for (int i = 0; i < dLog.n; i++) if (dLog.e[i].kind & 0x80) return true;
  for (int i = 0; i < dDays.n; i++) if (dDays.d[i].flags & DF_GUESS) return true;
  return false;
}
static void boopIt() { parkPet(120); tap(pet.x, petMidY()); run(1300); }
static void onBattery() { sim::usbPower = false; sim::batV = 3.95f; }   // (on USB it is fed "lightning snacks" now and then, which would be counted)

static void t_v111_diary_setup() {                          // set up from new
  onBattery();
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = "Biscuit";
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  uint32_t now = simNow();
  CHECK(everSetUp && diaryOn && timeOK, "(set up, clock known)");
  if (!(dCore.first[EV_MET] <= now && now - dCore.first[EV_MET] < 120)) printf("      met %u, now %u\n", (unsigned)dCore.first[EV_MET], (unsigned)now);
  CHECK(dCore.first[EV_MET] && dCore.first[EV_MET] <= now && now - dCore.first[EV_MET] < 120 && dCore.count[EV_MET] == 1,
        "the day they met is written down as it is set up");
  CHECK(!anyGuess(), "and once the clock is known nothing about it is a guess");
  CHECK(dLog.n >= 1 && (dLog.e[0].kind & 0x7F) == EV_MET, "it is the first dated moment");
  CHECK(dCore.first[EV_NAMED] && noteCount(EV_NAMED) == 1, "being given its name is another");
  CHECK(dDays.n == 1 && dDays.d[0].day == diaryDayOf(now), "one line for today");
  for (int i = 0; i < 3; i++) boopIt();
  CHECK(dCore.count[EV_BOOP] == 3 && dDays.d[0].boops == 3 && dCore.first[EV_BOOP] >= dCore.first[EV_MET], "three boops: counted, on today's line, the first one dated");
  parkPet(120); rub(3000); run(500);
  if (dCore.count[EV_PET] != 1) printf("      pettings %d, boops %d\n", (int)dCore.count[EV_PET], (int)dCore.count[EV_BOOP]);
  CHECK(dCore.count[EV_PET] == 1 && dDays.d[0].pets == 1 && dCore.count[EV_BOOP] == 3, "a long rub is one petting, and no boop");
  key('f'); run(9000);
  if (dCore.count[EV_SNACK] != 1) printf("      snacks counted: %d\n", (int)dCore.count[EV_SNACK]);
  CHECK(dCore.count[EV_SNACK] == 1 && dDays.d[0].snacks == 1, "a snack");
  key('g'); run(500); gameScore = 7; key('g'); run(500);
  CHECK(dCore.count[EV_GAME] == 1 && (dDays.d[0].flags & DF_GAME) && dDays.d[0].plays == 1, "a game");
  CHECK(dCore.count[EV_BEST] == 1 && noteOf(EV_BEST) && noteOf(EV_BEST)->b == 7, "a best score is a dated moment, with the score");
  key('g'); run(500); gameScore = 9; key('g'); run(500);
  key('g'); run(500); gameScore = 12; key('g'); run(500);
  CHECK(noteCount(EV_BEST) == 1 && noteOf(EV_BEST)->b == 12 && dCore.count[EV_BEST] == 3, "better and better the same day: one dated moment, the day's best");
  addXp(40 - xpF);
  bool lv = level >= 3;
  for (int l = 2; l <= level; l++) if (!dCore.levelAt[l]) lv = false;
  CHECK(lv && noteCount(EV_LEVEL) == level - 1 && (dDays.d[0].flags & DF_LEVEL), "each new level is dated");
  CHECK(dCore.count[EV_HOLIDAY] == 0 && !(dDays.d[0].flags & DF_SPECIAL), "an ordinary day is not marked as special");
  saveCare();
  CHECK(sim::nvs["dcore"].size() == 2 * 336 && sim::nvs["ddays"].size() == 2 * 484 && sim::nvs["dlog"].size() == 2 * 772,
        "three blocks in the settings store: 336, 484 and 772 bytes");
  printf("      %d dated moments, level %d\n", (int)dLog.n, level);
  sim::nvs["t_notes"] = std::to_string((int)dLog.n); sim::nvs["t_met"] = std::to_string(dCore.first[EV_MET]); sim::nvsSave();
}
static void t_v111_diary_sameday() {                        // a restart the same day
  onBattery();
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  CHECK(diaryOn && dCore.count[EV_BOOP] == 3 && dCore.count[EV_PET] == 1 && dCore.count[EV_SNACK] == 1 && dCore.count[EV_GAME] == 3 && dCore.count[EV_MET] == 1,
        "after a restart the counts are all still there");
  CHECK(dCore.first[EV_MET] == (uint32_t)strtoul(sim::nvs["t_met"].c_str(), nullptr, 10) && (int)dLog.n == atoi(sim::nvs["t_notes"].c_str()), "and the dates, and the dated moments");
  CHECK(dDays.n == 1 && dDays.d[0].boops == 3 && (dDays.d[0].flags & DF_GAME), "and today's line");
  boopIt();
  CHECK(dDays.n == 1 && dDays.d[0].boops == 4, "which carries on");
  CHECK(noteCount(EV_MET) == 1 && noteCount(EV_NAMED) == 1 && noteCount(EV_BEST) == 1, "nothing is written down twice");
  key('g'); run(500); gameScore = 15; key('g'); run(500);
  CHECK(noteCount(EV_BEST) == 1 && noteOf(EV_BEST)->b == 15, "a better score after the restart is still that day's one best");
  run(25000);
  setWeather(weather == W_FOG ? W_WIND : W_FOG);            // its first fog: a dated moment that nothing else saves
  CHECK(dLogDirty && dCoreDirty, "(a new dated moment)");
  run(25000);
  CHECK(!dCoreDirty && !dLogDirty, "a dated moment is saved within half a minute, without waiting for the quarter-hour save");
  sim::serialOut.clear(); key('D'); run(100);
  CHECK(said("Diary: ") && said("first met") && said("first boop") && said("best score 15") && said("level 2"), "key D prints the diary");
  saveCare(); gapNext = 86400;
}
static void t_v111_diary_nextday() {
  onBattery();
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  boopIt();
  CHECK(dDays.n == 2 && dDays.d[1].day == dDays.d[0].day + 1 && dDays.d[1].boops == 1 && dDays.d[0].boops == 4, "the next day gets a line of its own");
  CHECK(diaryDayOf(dCore.first[EV_MET]) == dDays.d[0].day && dCore.count[EV_BOOP] == 5, "and the rest carries on");
  key('g'); run(500); gameScore = 20; key('g'); run(500);
  CHECK(noteCount(EV_BEST) == 2 && noteOf(EV_BEST)->b == 20, "a best score on another day is another dated moment");
  // A block that came back damaged (right version, wrong length) starts afresh; the others are kept
  saveCare();
  sim::nvs["ddays"] = sim::nvs["ddays"].substr(0, 40); sim::nvsSave();
}
static void t_v111_diary_damaged() {
  onBattery();
  boot(); run(3000);
  noNaps = true;
  CHECK(diaryOn && dCore.count[EV_BOOP] == 5 && noteCount(EV_BEST) == 2, "a damaged block: the others are kept");
  CHECK(dDays.n <= 1, "and that block starts afresh");
  boopIt(); saveCare();
  CHECK(dDays.n == 1 && dDays.d[0].boops == 1 && sim::nvs["ddays"].size() == 2 * 484, "and is written whole again");
}

// The clock unknown: dated from the last time it knew, marked as a guess, and put right when the clock is set
static void t_v111_diary_noclock() {
  onBattery();
  makeSetUp(); sim::nvsLoad();
  long long nowE = sim::epochAtBoot;
  uint32_t born = (uint32_t)(nowE - 3 * 86400), seen = (uint32_t)(nowE - 86400 - 3600);
  sim::nvs["born"] = std::to_string(born); sim::nvs["seen"] = std::to_string(seen); sim::nvsSave();
  sim::wifiInRange = false;
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  CHECK(!timeOK && diaryOn && everSetUp, "(set up three days ago, last knew the time yesterday, and starts up away from its WiFi)");
  CHECK(dCore.first[EV_MET] == born && !guessed(EV_MET), "the day they met comes from its day count, and is no guess");
  boopIt();
  unsigned long boopMs = millis();
  uint32_t g = dCore.first[EV_BOOP];
  CHECK(guessed(EV_BOOP) && g >= seen && g < seen + 120, "a moment with the clock unknown is dated from the last time it knew, and marked as a guess");
  CHECK(dDays.n == 2 && (dDays.d[1].flags & DF_GUESS) && dDays.d[1].day == diaryDayOf(seen) && dDays.d[1].boops == 1, "and so is its day");
  key('g'); run(500); gameScore = 5; key('g'); run(500);
  CHECK(noteOf(EV_BEST) && (noteOf(EV_BEST)->kind & 0x80) && guessed(EV_GAME), "and its dated moments");
  sim::serialOut.clear(); key('D'); run(100);
  CHECK(said("~20"), "key D shows a guess with a ~");
  saveCare();
  CHECK(sim::nvs["seen"] == std::to_string(seen), "(it does not pretend to have seen the time)");
  // Forty minutes later it is home: the clock is set, and this run's guesses are put right
  for (int i = 0; i < 40 * 60 && !halted; i++) { lastMotionAt = millis(); run(1000); }
  sim::wifiInRange = true; fetchNow = true; run(8000);
  CHECK(timeOK, "(home: the clock is set)");
  uint32_t real = (uint32_t)((long long)simNow() - (long long)((millis() - boopMs) / 1000));
  if (labs((long)dCore.first[EV_BOOP] - (long)real) > 3) printf("      boop dated %u, really %u\n", (unsigned)dCore.first[EV_BOOP], (unsigned)real);
  CHECK(!guessed(EV_BOOP) && labs((long)dCore.first[EV_BOOP] - (long)real) <= 3, "the boop is now dated when it really happened");
  CHECK(!anyGuess(), "and nothing is marked as a guess any more");
  CHECK(noteOf(EV_BEST) && labs((long)noteOf(EV_BEST)->when - (long)real) < 60, "the dated moments moved with it");
  CHECK(dDays.n == 2 && dDays.d[1].day == diaryDayOf(simNow()) && dDays.d[1].boops == 1 && (dDays.d[1].flags & DF_GAME), "and the guessed day became today");
  boopIt();
  CHECK(dDays.n == 2 && dDays.d[1].boops == 2, "which carries on");
  CHECK(dCore.first[EV_MET] == born, "what was no guess has not moved");
  saveCare();
  gapNext = 2 * 86400;
}
// Twice running with no clock: an earlier run's guesses stay guesses (nobody knows when that was)
static void t_v111_diary_noclock2() {
  onBattery();
  sim::wifiInRange = false;
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  CHECK(!timeOK && dDays.n == 2, "(two days later it starts up away from home)");
  key('f'); run(9000);
  CHECK(guessed(EV_SNACK) && dDays.n == 3 && (dDays.d[2].flags & DF_GUESS) && dDays.d[2].day == dDays.d[1].day && dDays.d[2].snacks == 1,
        "a guessed day gets a line of its own, beside the last day it knew");
  CHECK(dDays.d[1].snacks == 0 && !(dDays.d[1].flags & DF_GUESS), "and does not add to that day");
  saveCare();
}
static void t_v111_diary_noclock3() {
  onBattery();
  sim::wifiInRange = false;
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  CHECK(!timeOK && guessed(EV_SNACK) && dDays.n == 3 && (dDays.d[2].flags & DF_GUESS), "(restarted, still away: the guesses were kept as guesses)");
  key('f'); run(9000);
  CHECK(dDays.n == 3 && dDays.d[2].snacks == 2 && dCore.count[EV_SNACK] == 2, "still away: the same guessed day carries on");
  key('q'); run(2500);
  CHECK(guessed(EV_TRICK) && dCore.count[EV_TRICK] == 1, "(and something new: a trick)");
  sim::wifiInRange = true; fetchNow = true; run(15000);     // (15 s: from v0.11.19 the place and the weather are HTTPS requests, and a visit takes that much longer)
  CHECK(timeOK && !guessed(EV_TRICK), "home: this run's guess is put right");
  CHECK(guessed(EV_SNACK), "the earlier run's guess stays a guess");
  bool sorted = true; for (int i = 1; i < dDays.n; i++) if (dDays.d[i].day < dDays.d[i - 1].day) sorted = false;
  int guesses = 0; for (int i = 0; i < dDays.n; i++) if (dDays.d[i].flags & DF_GUESS) guesses++;
  CHECK(sorted && guesses == 1 && (dDays.d[2].flags & DF_GUESS) && dDays.d[2].snacks == 2, "the days stay in order, and the guessed day stays marked");
  boopIt();
  CHECK(dDays.n == 4 && dDays.d[3].day == diaryDayOf(simNow()) && !(dDays.d[3].flags & DF_GUESS) && dDays.d[3].boops == 1, "today, with the clock known, is a day of its own");
}

// Limits
static void t_v111_diary_limits() {
  bootLive(12); run(3000);
  noNaps = true;
  uint16_t day0 = diaryDayOf(simNow());
  for (int d = 0; d < 80; d++) { happened(EV_BOOP); happened(EV_SNACK); run(50); sim::epochAtBoot += 86400; }
  sim::epochAtBoot -= 86400;
  CHECK(dDays.n == DIARY_DAYS && DIARY_DAYS == 60, "eighty days on: sixty days are kept");
  bool firstWeek = true; for (int i = 0; i < DIARY_KEEP; i++) if (dDays.d[i].day != day0 + i || dDays.d[i].boops != 1) firstWeek = false;
  CHECK(firstWeek && DIARY_KEEP == 7, "the first week is kept for good");
  bool newest = true; for (int i = DIARY_KEEP; i < DIARY_DAYS; i++) if (dDays.d[i].day != day0 + 80 - (DIARY_DAYS - i)) newest = false;
  CHECK(newest && dDays.d[DIARY_DAYS - 1].day == day0 + 79, "and the newest fifty-three after it");
  CHECK(dCore.count[EV_BOOP] == 80 && dCore.count[EV_SNACK] == 80 && diaryDayOf(dCore.first[EV_BOOP]) == day0, "the counts and the firsts are not touched by that");
  printf("      special days marked in those eighty: %d\n", (int)dCore.count[EV_HOLIDAY]);
  CHECK(dCore.count[EV_HOLIDAY] == 3 && noteCount(EV_HOLIDAY) == 3, "(Christmas, New Year and Valentine's Day fell in them, each marked once)");
  // Dated moments: the newest ninety-six
  for (int i = 0; i < 130; i++) happened(EV_UPDATE, i);
  CHECK(dLog.n == DIARY_NOTES && DIARY_NOTES == 96 && dLog.e[DIARY_NOTES - 1].b == 129 && dLog.e[0].b == 34, "of dated moments the newest ninety-six are kept");
  happened(EV_UPDATE, 129);
  CHECK(dLog.n == DIARY_NOTES && dLog.e[DIARY_NOTES - 2].b == 128 && dCore.count[EV_UPDATE] == 131, "the same thing twice running is written once");
  // Counts stop at their tops
  dCore.count[EV_BOOP] = 65534;
  for (int i = 0; i < 300; i++) happened(EV_BOOP);
  CHECK(dCore.count[EV_BOOP] == 65535 && dDays.d[DIARY_DAYS - 1].boops == 255, "counts stop at their tops instead of starting over");
  happened(EV_NONE); happened(200, 5); happened(EV_KINDS + 3, 1, "x");
  CHECK(dDays.n == DIARY_DAYS && dLog.n == DIARY_NOTES, "a kind of moment it does not know is harmless");
  // The settings store nearly full: the diary waits, and loses nothing
  saveCare();
  std::string before = sim::nvs["dcore"];
  sim::nvsFree = NVS_SPARE + DIARY_ROOM - 1;
  sim::serialOut.clear();
  happened(EV_TRICK); saveCare(); happened(EV_TRICK); saveCare();
  CHECK(sim::nvs["dcore"] == before && dCoreDirty && said("nearly full"), "with the settings store nearly full the diary does not write");
  CHECK(sim::serialOut.find("nearly full") == sim::serialOut.rfind("nearly full"), "(and says so once)");
  CHECK(sim::nvs.count("food") && sim::nvs.count("xp"), "(everything else is saved as usual)");
  sim::nvsFree = NVS_SPARE + DIARY_ROOM;
  saveCare();
  CHECK(sim::nvs["dcore"] != before && !dCoreDirty, "with room again it writes, and nothing was lost meanwhile");
  // A write that fails is tried again
  sim::nvsFailBytes = true; before = sim::nvs["dcore"];
  happened(EV_TRICK); saveCare();
  CHECK(dCoreDirty && sim::nvs["dcore"] == before, "a write that fails leaves it waiting");
  sim::nvsFailBytes = false; saveCare();
  CHECK(!dCoreDirty && sim::nvs["dcore"] != before, "and it goes in the next time");
  CHECK(sizeof(DiaryCore) + sizeof(DiaryDays) + sizeof(DiaryLog) + sizeof(ownSaid) == 336 + 484 + 772 + 200, "all told 1,792 bytes, however long it is kept");
}
static void t_v111_diary_limits2() {                        // and all of that comes back
  boot(); run(3000);
  CHECK(diaryOn && dDays.n == DIARY_DAYS && dLog.n == DIARY_NOTES && dCore.count[EV_BOOP] == 65535 && dCore.count[EV_TRICK] == 3, "a full diary comes back whole after a restart");
}

// Special days, bedtime and morning, the weather, friends
static void t_v111_diary_days() {
  onBattery();
  relayOn();
  bootLive(12); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  uint32_t born0 = bornEpoch;
  setDate(12, 25);
  happened(EV_BOOP); run(100);
  CHECK((dDays.d[dDays.n - 1].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1 && noteOf(EV_HOLIDAY)->a == HAT_SANTA && dCore.count[EV_HOLIDAY] == 1,
        "Christmas Day is marked on its line, with the first thing that happens on it");
  happened(EV_BOOP); happened(EV_SNACK); run(100);
  CHECK(noteCount(EV_HOLIDAY) == 1 && dCore.count[EV_HOLIDAY] == 1, "once");
  setDate(12, 26); happened(EV_BOOP); run(100);
  CHECK(!(dDays.d[dDays.n - 1].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1, "the day after is an ordinary day");
  setDate(3, 9); bdayMonth = 3; bdayDay = 9; happened(EV_BOOP); run(100);
  CHECK((dDays.d[dDays.n - 1].flags & DF_SPECIAL) && noteCount(EV_BIRTHDAY) == 1 && dCore.first[EV_BIRTHDAY], "its owner's birthday");
  { time_t b = (time_t)born0 + utcOffset; struct tm tb; gmtime_r(&b, &tb);
    setDate(tb.tm_mon + 1, tb.tm_mday); happened(EV_BOOP); run(100);
    CHECK(daysTogether() > 360 && noteCount(EV_GOTCHA) == 1 && (dDays.d[dDays.n - 1].flags & DF_SPECIAL), "a year to the day since they met"); }
  CHECK(noteCount(EV_HOLIDAY) == 1 && dCore.count[EV_BOOP] == 5 && dDays.n == 5, "(days on which nothing happened are not in it)");
  // The clock is known but it is still in demo mode: it does not ask what day it is until it is live
  { setDate(10, 31); demoMode = true; userDemo = true;
    happened(EV_BOOP); run(300);
    CHECK(timeOK && !(dDays.d[dDays.n - 1].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1, "in demo mode it does not know it is Halloween");
    demoMode = false; userDemo = false; run(300);
    CHECK((dDays.d[dDays.n - 1].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 2 && noteOf(EV_HOLIDAY)->a == HAT_WITCH, "out of demo mode, the day is marked after all"); }
  // Bedtime and morning
  setHour(21.95f);
  for (int i = 0; i < 300 && !dCore.count[EV_BED] && !halted; i++) run(1000);
  CHECK(petAsleep() && dCore.count[EV_BED] == 1 && dCore.first[EV_BED], "going to bed is written down");
  setHour(5.98f);
  for (int i = 0; i < 300 && !dCore.count[EV_MORNING] && !halted; i++) run(1000);
  CHECK(!petAsleep() && dCore.count[EV_MORNING] == 1, "and getting up");
  tap(120, 60); run(500); setHour(23.5f); run(4000); awakeUntil = 0;
  for (int i = 0; i < 300 && !petAsleep() && !halted; i++) run(1000);
  setHour(12); run(20000);
  CHECK(dCore.count[EV_BED] == 1 && dCore.count[EV_MORNING] == 1, "being woken in the night and nodding off again are not new days");
  // The weather: the first time it sees each kind
  setWeather(W_CLEAR);
  int wx0 = noteCount(EV_WX);
  setWeather(W_SNOW);
  CHECK(noteCount(EV_WX) == wx0 + 1 && noteOf(EV_WX)->a == W_SNOW && (dCore.wxSeen & (1 << W_SNOW)), "its first snow is a dated moment");
  setWeather(W_CLEAR); setWeather(W_SNOW); setWeather(W_SNOW);
  { int snows = 0; for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == EV_WX && dLog.e[i].a == W_SNOW) snows++;
    CHECK(snows == 1 && noteCount(EV_WX) <= wx0 + 2, "snow again is not"); }
  // Friends: the first message from each
  g_relay.waiting.push_back("w BBBBBB 1 10");
  for (int i = 0; i < 4 * 60 * 10 && !dCore.count[EV_MSG_IN] && !halted; i++) { lastMotionAt = millis(); run(100); }
  CHECK(dCore.count[EV_MSG_IN] == 1 && noteCount(EV_FRIEND) == 1 && noteOf(EV_FRIEND)->a == 0xBB && noteOf(EV_FRIEND)->b == 0xBBBB && dDays.d[dDays.n - 1].msgs == 1,
        "the first message from a friend is a dated moment");
  run(8000);
  setWeather(W_FOG); setWeather(W_CLEAR);                   // (something else dated in between)
  g_relay.waiting.push_back("w BBBBBB 0 10"); g_relay.waiting.push_back("w CCCCCC 1 10");
  for (int i = 0; i < 6 * 60 * 10 && dCore.count[EV_MSG_IN] < 3 && !halted; i++) { lastMotionAt = millis(); run(100); }
  CHECK(dCore.count[EV_MSG_IN] == 3 && noteCount(EV_FRIEND) == 2 && dDays.d[dDays.n - 1].msgs == 3, "a second from the same friend is not; a first from another is");
}

// Christmas morning: switched on before it has found its WiFi. The day's line is made on a guess (it thinks it is
// still the evening before), and must end up as Christmas Day, marked as such
static void t_v111_diary_xmas_eve() {
  onBattery();
  setDate(12, 24);
  bootLive(20); run(3000);
  noNaps = true;
  boopIt();
  CHECK(timeOK && dDays.n == 1 && dDays.d[0].boops == 1 && !(dDays.d[0].flags & DF_SPECIAL), "(Christmas Eve, eight in the evening: a boop, and it is switched off)");
  saveCare(); gapNext = 12 * 3600;
}
static void t_v111_diary_xmas_morning() {
  onBattery();
  sim::wifiInRange = false;
  boot(); run(3000);
  noNaps = true;
  boopIt(); boopIt();
  CHECK(!timeOK && dDays.n == 2 && (dDays.d[1].flags & DF_GUESS) && dDays.d[1].day == dDays.d[0].day && dDays.d[1].boops == 2,
        "(switched on in the morning, not yet on its WiFi: two boops go on a guessed line, dated the evening before)");
  sim::wifiInRange = true; fetchNow = true; run(30000);
  CHECK(timeOK && !demoMode, "(it finds its WiFi)");
  CHECK(dDays.n == 2 && dDays.d[1].day == dDays.d[0].day + 1 && dDays.d[1].day == diaryDayOf(simNow()) && dDays.d[1].boops == 2 && dDays.d[0].boops == 1 && !anyGuess(),
        "the guessed line turns out to be the next day: Christmas Day");
  CHECK((dDays.d[1].flags & DF_SPECIAL) && !(dDays.d[0].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1 && noteOf(EV_HOLIDAY)->a == HAT_SANTA && dCore.count[EV_HOLIDAY] == 1,
        "and is marked as Christmas, once");
  boopIt(); run(2000);
  CHECK(dDays.n == 2 && dDays.d[1].boops == 3 && noteCount(EV_HOLIDAY) == 1, "the day carries on");
}

// An update: a unit from before the diary starts one; a diary from a later version is left alone
static void t_v111_diary_update() {
  onBattery();
  makeSetUp(); sim::nvsLoad();
  long long nowE = sim::epochAtBoot;
  uint32_t born = (uint32_t)(nowE - 30 * 86400);
  sim::nvs["born"] = std::to_string(born); sim::nvs["seen"] = std::to_string(nowE - 600);
  sim::nvs["otaTry"] = FW_VERSION; sim::nvs["otaNote"] = "I keep a diary now"; sim::nvsSave();
  sim::pendingVerify = true; sim::otaManifest = manifest(FW_VERSION);
  setDate(12, 25); nowE = sim::epochAtBoot;
  born = (uint32_t)(nowE - 30 * 86400);
  sim::nvs["born"] = std::to_string(born); sim::nvs["seen"] = std::to_string(nowE - 600); sim::nvsSave();
  setHour(12); boot(); run(4000);
  noNaps = true;
  CHECK(newTricks && diaryOn, "(a unit set up a month ago restarts on this version, after its update, on Christmas Day)");
  if (dDays.n != 2 || noteCount(EV_HOLIDAY) != 1) { printf("      days %d:", (int)dDays.n); for (int i = 0; i < dDays.n; i++) printf(" %d(%02x)", (int)dDays.d[i].day, (int)dDays.d[i].flags); printf("; holiday notes %d, today %d, hat %d\n", noteCount(EV_HOLIDAY), (int)diaryDayOf(simNow()), holidayHat(nullptr)); }
  CHECK(dDays.n == 2 && !(dDays.d[0].flags & DF_SPECIAL) && (dDays.d[1].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1 && diaryDayOf(noteOf(EV_HOLIDAY)->when) == dDays.d[1].day,
        "today is marked as Christmas; the day they met, a month ago, is not");
  CHECK(dCore.first[EV_MET] == born && !guessed(EV_MET) && dDays.n >= 1 && dDays.d[0].day == diaryDayOf(born), "the day they met comes from its day count");
  const DiaryNote* u = noteOf(EV_UPDATE);
  int va = 0, vb = 0, vc = 0; sscanf(FW_VERSION, "%d.%d.%d", &va, &vb, &vc);
  CHECK(u && dCore.count[EV_UPDATE] == 1 && u->a == va && (u->b >> 8) == vb && (u->b & 0xFF) == vc && !anyGuess(), "the update itself is a dated moment, with its version");
  CHECK(dLog.n >= 2 && (dLog.e[0].kind & 0x7F) == EV_MET && (dLog.e[1].kind & 0x7F) == EV_UPDATE, "after the day they met, which comes first");
  CHECK(labs((long)u->when - (long)simNow()) < 30, "dated when it happened (it started before the clock was set)");
  sim::serialOut.clear(); key('D'); run(100);
  CHECK(said(std::string("update to v" FW_VERSION).c_str()), "key D shows it");
  saveCare();
  // The same unit later gets a version whose diary this one cannot read, and then falls back to this one.
  // First: one block that is longer than anything this version writes (the others as they are)
  sim::nvs["t_dlog"] = sim::nvs["dlog"];
  sim::nvs["dlog"] = "02" + std::string(2 * 900 - 2, '5');
  sim::nvsSave();
}
static void t_v111_diary_newer() {
  onBattery();
  sim::nvsLoad();
  const std::string core = sim::nvs["dcore"], logB = sim::nvs["dlog"], daysB = sim::nvs["ddays"];
  boot(); run(3000);
  noNaps = true;
  CHECK(!diaryOn && said("from a newer version"), "a diary written by a newer version: hands off");
  theirOwn();
  for (int i = 0; i < 3; i++) boopIt();
  key('f'); run(9000);
  addXp(60);
  saveCare(); run(70000); saveCare();
  CHECK(sim::nvs["dcore"] == core && sim::nvs["dlog"] == logB && sim::nvs["ddays"] == daysB, "it is left exactly as it was, however much happens");
  CHECK(recentN >= 2, "(what just happened is still told to its voice)");
  sim::serialOut.clear(); key('D'); run(100);
  CHECK(said("written by a newer version, left alone"), "key D says so");
  // Next: a block of the same length, with a newer version number (the others as this version wrote them)
  sim::nvs["dlog"] = sim::nvs["t_dlog"];
  sim::nvs["dcore"] = "02" + sim::nvs["dcore"].substr(2);
  sim::nvsSave();
}
static void t_v111_diary_newer2() {
  onBattery();
  sim::nvsLoad();
  const std::string core = sim::nvs["dcore"], logB = sim::nvs["dlog"], daysB = sim::nvs["ddays"];
  boot(); run(3000);
  noNaps = true;
  CHECK(!diaryOn && core.substr(0, 2) == "02" && logB.substr(0, 2) == "01", "one block with a newer version number, of the usual length: hands off all of it");
  for (int i = 0; i < 3; i++) boopIt();
  addXp(60);
  saveCare(); run(30000); saveCare();
  CHECK(sim::nvs["dcore"] == core && sim::nvs["dlog"] == logB && sim::nvs["ddays"] == daysB, "nothing is written over any of it");
  // And back on a version that can read it (here: the block put back as it was), the diary carries on where it stopped
  sim::nvs["dcore"] = "01" + core.substr(2); sim::nvsSave();
}
static void t_v111_diary_newer3() {
  onBattery();
  boot(); run(3000);
  noNaps = true;
  int boops = dCore.count[EV_BOOP];
  CHECK(diaryOn && dCore.first[EV_MET] && dCore.count[EV_UPDATE] == 1, "readable again: the diary is all there");
  boopIt();
  CHECK(dCore.count[EV_BOOP] == boops + 1, "and carries on");
}

// The gift-wrap reset
static void t_v111_diary_wrap() {
  sim::portalUser = true; sim::portalOwner = "Alex"; sim::portalPet = 1;
  boot(); run(3000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  theirOwn();
  for (int i = 0; i < 3; i++) boopIt();
  { char line[46]; lastTouchAt = millis(); CHECK(ownLine(OWN_IDLE, line, sizeof(line)), "(it has said a line of its own)"); }
  key('V');
  holdAt(120, 60, 1100); ui = UI_WORLD; run(300);
  saveCare();
  CHECK(sim::nvs.count("dcore") && sim::nvs.count("ddays") && sim::nvs.count("dlog") && sim::nvs.count("dsaid") && sim::nvs.count("hdone") && sim::nvs.count("mholds") && sim::nvs["tnap"] == "1",
        "(a unit that has been played with on the bench: diary, said-list, hints, travel naps on)");
  netJob = 0; run(9000);
  key('G'); run(1000); key('G');
  CHECK(halted, "gift-wrap reset");
  CHECK(!sim::nvs.count("dcore") && !sim::nvs.count("ddays") && !sim::nvs.count("dlog") && !sim::nvs.count("dsaid"), "the diary and the said-list are gone, and nothing wrote them back on the way out");
  CHECK(!sim::nvs.count("hdone") && !sim::nvs.count("hseen") && !sim::nvs.count("mholds") && !sim::nvs.count("tnap"), "so are the hints, the nub and the travel nap switch: the new owner starts from the beginning");
}
static void t_v111_diary_wrap2() {                          // on the shelf, not set up yet
  onBattery();
  boot(); run(3000);
  CHECK(!everSetUp, "(wrapped: not set up)");
  for (int i = 0; i < 3; i++) { tap(pet.x, petMidY()); run(1300); }
  key('f'); run(9000);
  saveCare(); run(30000);
  holdAt(120, 60, 1100); ui = UI_WORLD; run(300);
  CHECK(!dCore.first[EV_MET] && dCore.count[EV_BOOP] == 0 && dDays.n == 0 && dLog.n == 0, "before it is set up nothing is written down");
  CHECK(!sim::nvs.count("dcore") && !sim::nvs.count("ddays") && !sim::nvs.count("dlog"), "and nothing goes into the settings store");
  theirOwn();
  bool hinted = false;
  for (int i = 0; i < 12 && !halted; i++) { tap(200, 40); for (int j = 0; j < 80; j++) { run(100); if (hintShowing() >= 0) hinted = true; } }
  { bool spoke = false; ownLinesOn = true; nextSayAt = millis(); ownTryAt = 0; lastTouchAt = millis();
    for (int k = 0; k < 100; k++) { run(100); if (millis() < sayUntil && sayText[0]) spoke = true; }
    char line[46];
    CHECK(voiceOn && !spoke && !ownLine(OWN_IDLE, line, sizeof(line)) && !ownLine(OWN_TAP, line, sizeof(line)), "it does not talk before it is set up: its owner has not been asked yet"); }
  CHECK(!hinted, "no hints before it is set up either");
  CHECK(!nubShown(), "and no nub");
  CHECK(!sim::nvs.count("hdone") && !sim::nvs.count("mholds") && !sim::nvs.count("hseen"), "and what is done to it now does not count as its owner having learned anything");
}
static void t_v111_diary_wrap3() {                          // set up by its new owner, on Christmas morning
  setDate(12, 25); setHour(8);
  sim::portalUser = true; sim::portalOwner = "Jo"; sim::portalPet = 2;
  boot(); run(3000);
  uint32_t now = simNow();
  CHECK(everSetUp && diaryOn && dCore.first[EV_MET] && now - dCore.first[EV_MET] < 120 && dCore.count[EV_BOOP] == 0 && dLog.n >= 1 && (dLog.e[0].kind & 0x7F) == EV_MET,
        "its story starts the day its new owner sets it up");
  if (travelNap || sim::nvs.count("hdone") || sim::nvs.count("tnap") || sim::nvs.count("dsaid")) printf("      travel %d, hdone %d ('%s'), tnap %d, dsaid %d\n", (int)travelNap, (int)sim::nvs.count("hdone"), sim::nvs["hdone"].c_str(), (int)sim::nvs.count("tnap"), (int)sim::nvs.count("dsaid"));
  CHECK(!travelNap && !sim::nvs.count("hdone") && !sim::nvs.count("tnap") && !sim::nvs.count("dsaid"), "(and the rest starts from the beginning)");
  CHECK(daysTogether() == 1, "day 1");
  CHECK(dDays.n == 1 && (dDays.d[0].flags & DF_SPECIAL) && noteCount(EV_HOLIDAY) == 1 && noteOf(EV_HOLIDAY)->a == HAT_SANTA && dCore.count[EV_HOLIDAY] == 1 && !anyGuess(),
        "set up on Christmas morning: the day they met is marked as Christmas (though its line was made before the clock was known)");
  saveCare(); gapNext = 3600;
}
static void t_v111_diary_wrap4() {                          // switched on again an hour later, out of reach of its WiFi at first
  sim::wifiInRange = false;
  boot(); run(3000);
  for (int i = 0; i < 2; i++) { parkPet(120); tap(pet.x, petMidY()); run(1300); }
  CHECK(!timeOK && dDays.n == 2 && (dDays.d[1].flags & DF_GUESS) && dDays.d[1].boops == 2, "(switched on again that day with the clock unknown: a guessed line)");
  sim::wifiInRange = true; fetchNow = true; run(30000);     // (a look for WiFi that began out of reach has to give up first)
  if (dDays.n != 1 || noteCount(EV_HOLIDAY) != 1 || anyGuess()) { printf("      clock %d, days %d:", (int)timeOK, (int)dDays.n); for (int i = 0; i < dDays.n; i++) printf(" %d(%02x, boops %d)", (int)dDays.d[i].day, (int)dDays.d[i].flags, (int)dDays.d[i].boops); printf("; holiday notes %d, count %d, guesses %08x %08x, today %d\n", noteCount(EV_HOLIDAY), (int)dCore.count[EV_HOLIDAY], (unsigned)dCore.guessed[0], (unsigned)dCore.guessed[1], (int)diaryDayOf(simNow())); }
  CHECK(timeOK && dDays.n == 1 && noteCount(EV_HOLIDAY) == 1 && dCore.count[EV_HOLIDAY] == 1 && dDays.d[0].boops == 2 && (dDays.d[0].flags & DF_SPECIAL) && !anyGuess(),
        "the clock is set, the guessed line joins the day's own, and Christmas is still marked once");
}

// ---------- lines of its own ----------
static int ownIndex(const char* text) { for (int i = 0; i < OWN_N; i++) if (strcmp(OWN[i].text, text) == 0) return i; return -1; }
static void ownFresh() { memset(ownSaid, 0, sizeof(ownSaid)); ownIdleToday = ownTapToday = 0; ownDayNo = 0; }
static bool bubbleUp() { return millis() < sayUntil && sayText[0]; }

// The lines themselves
static void t_v111_own_table() {
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL;
  std::set<std::string> seen; size_t longest = 0; bool ok = true; int taps = 0, kinds[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
  for (int i = 0; i < OWN_N; i++) {
    const char* t = OWN[i].text; size_t n = strlen(t);
    if (n < 4 || n > 44) { ok = false; printf("      length: %s\n", t); }
    if (!seen.insert(t).second) { ok = false; printf("      twice: %s\n", t); }
    if (n > longest) longest = n;
    if (OWN[i].when == OW_TAP) taps++;
    if (OWN[i].when <= OW_DAY) kinds[OWN[i].when]++; else ok = false;
    for (const char* p = t; *p; p++) if ((unsigned char)*p < 32 || (unsigned char)*p > 126) ok = false;   // plain letters: the fonts have nothing else
    std::string low(t); for (auto& ch : low) ch = (char)tolower(ch);
    if (low.find("santa") != std::string::npos || low.find("elf") != std::string::npos || low.find("reindeer") != std::string::npos || low.find("north pole") != std::string::npos) { ok = false; printf("      names someone: %s\n", t); }
  }
  printf("      %d lines of its own, the longest %zu letters: %d any time, %d for boops, %d time of day, %d weather, %d species, %d personality, %d after something, %d mood, %d special days\n",
         OWN_N, longest, kinds[OW_ANY], taps, kinds[OW_TIME], kinds[OW_WX], kinds[OW_PET], kinds[OW_PEP], kinds[OW_AFTER], kinds[OW_MOOD], kinds[OW_DAY]);
  CHECK(ok && OWN_N <= (int)sizeof(ownSaid) && OWN_N >= 150, "every line is short, in plain letters, and there once; none makes a claim about Santa");
  for (int w = 0; w < W_COUNT; w++) { int n = 0; for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_WX && OWN[i].arg == w) n++; if (n < 2) ok = false; }
  for (int k = 0; k < PK_COUNT; k++) { int n = 0; for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_PET && OWN[i].arg == k) n++; if (n < 3) ok = false; }
  for (int k = 0; k < 3; k++) { int n = 0; for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_PEP && OWN[i].arg == k) n++; if (n < 3) ok = false; }
  for (int k = 0; k < 4; k++) { int n = 0; for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_TIME && OWN[i].arg == k) n++; if (n < 3) ok = false; }
  CHECK(ok, "every kind of weather, every creature, every personality and every time of day has lines");
  for (int i = 0; i < OWN_N; i++) if (OWN[i].when == OW_AFTER) { Recent r; memset(&r, 0, sizeof(r)); r.kind = OWN[i].arg; char t[48]; if (!ownRemarks(OWN[i].arg) || !recentText(r, t, sizeof(t))) { ok = false; printf("      never said: %s\n", OWN[i].text); } }
  CHECK(ok, "every line about something that happened belongs to something that can happen");
  // Each fits on the round screen in its bubble, wherever the creature stands
  int off = 0;
  for (int i = 0; i < OWN_N; i++) {
    pet.x = (i % 3 == 0) ? 38 : (i % 3 == 1 ? 120 : 202); pet.mode = P_IDLE; pet.nextAt = millis() + 600000; gotoUntil = 0; labelUntil = 0; ui = UI_WORLD;
    say(OWN[i].text, 0); drawNow();
    bool drawn = false; for (auto& d : sim::texts) if (!d.t.empty() && strstr(OWN[i].text, d.t.c_str())) drawn = true;
    if (!textOnRound() || !drawn) { off++; if (off < 4) printf("      off the screen or not drawn: %s\n", OWN[i].text); }
  }
  unsay();
  CHECK(off == 0, "each one is drawn whole on the round screen, wherever the creature stands");
  off = 0;
  for (int h = 0; h < H_COUNT; h++) { showLabelFor(HINT_TEXT[h], 3200); drawNow(); if (!textOnRound() || strlen(HINT_TEXT[h]) > 46) off++; }
  labelUntil = 0;
  CHECK(off == 0, "and so is each hint");
}

// A line is only said when it fits
struct OwnScene { const char* name; int mon, mday; float hour; Weather wx; int pet; float pep; int moodLow; bool firstDay; int slot; uint8_t d1, d2, season; bool bday; };
static bool ownAllowed(const OwnLine& L, const OwnScene& s) {
  switch (L.when) {
    case OW_ANY:  return true;
    case OW_TIME: return L.arg == s.slot;
    case OW_WX:   return L.arg == (uint8_t)s.wx;
    case OW_PET:  return L.arg == s.pet;
    case OW_PEP:  return L.arg == (s.pep < 0.97f ? 0 : (s.pep < 1.12f ? 1 : 2));
    case OW_MOOD: return s.moodLow < 0 ? false : L.arg == (s.moodLow ? 0 : 1);
    case OW_DAY:  return L.arg == s.d1 || L.arg == s.d2 || L.arg == s.season;
    default:      return false;                               // (boop lines, and lines about something that has just happened: nothing has)
  }
}
static void t_v111_own_fit() {
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  const OwnScene scenes[] = {
    { "a rainy June afternoon, a peppy kitten in a good mood",            6, 10, 14.0f, W_RAIN,   PK_KITTEN,  1.20f, 0, false, 1, 200, 200, OD_SUMMER, false },
    { "Christmas morning, its first day: snow, a mellow dinosaur",       12, 25,  8.0f, W_SNOW,   PK_DINO,    0.90f, 0, true,  0, OD_FIRST, OD_XMAS, 200, false },
    { "late on Christmas Eve: a steady axolotl, low",                    12, 24, 21.5f, W_CLEAR,  PK_AXOLOTL, 1.05f, 1, false, 3, OD_XMAS_EVE, 200, 200, false },
    { "a foggy evening in mid-December, a sasquatch",                    12, 15, 18.0f, W_FOG,    PK_SQUATCH, 1.05f, 0, false, 2, 200, 200, OD_DECEMBER, false },
    { "a cold morning between Christmas and New Year",                   12, 28, 10.0f, W_COLD,   PK_KITTEN,  1.05f, 0, false, 0, 200, 200, OD_AFTER_XMAS, false },
    { "New Year's Day",                                                   1,  1,  9.0f, W_CLOUDY, PK_DINO,    1.20f, 0, false, 0, OD_NEWYEAR, 200, OD_WINTER, false },
    { "a windy Halloween afternoon",                                     10, 31, 15.0f, W_WIND,   PK_SQUATCH, 0.90f, 0, false, 1, OD_HALLOWEEN, 200, OD_FALL, false },
    { "its owner's birthday in April, a storm, neither happy nor low",    4, 12, 13.0f, W_STORM,  PK_AXOLOTL, 1.20f, -1, false, 1, OD_BIRTHDAY, 200, OD_SPRING, true },
    { "a hot dusty July the Fourth",                                      7,  4, 16.0f, W_DUST,   PK_DINO,    1.05f, 0, false, 1, OD_JULY4, 200, OD_SUMMER, false },
  };
  for (const OwnScene& s : scenes) {
    setDate(s.mon, s.mday); setHour(s.hour); run(300);
    setWeather(s.wx); setPet(s.pet); pep = s.pep;
    bornEpoch = simNow() - (s.firstDay ? 100 : 40 * 86400);
    bdayMonth = s.bday ? s.mon : 0; bdayDay = s.bday ? s.mday : 0;
    needFood = needFun = needLove = s.moodLow < 0 ? 80 : (s.moodLow ? 25 : 100);
    careTick(0.03f, millis()); run(200);
    recentN = 0;
    int wrong = 0, silent = 0, cat[9] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    for (int n = 0; n < 2000; n++) {
      ownFresh(); lastTouchAt = millis();
      char line[46];
      if (!ownLine(OWN_IDLE, line, sizeof(line))) { silent++; continue; }
      int i = ownIndex(line);
      if (i < 0 || !ownAllowed(OWN[i], s)) { if (wrong++ < 3) printf("      does not fit (%s): %s\n", s.name, line); }
      else cat[OWN[i].when]++;
    }
    bool every = cat[OW_ANY] && cat[OW_TIME] && cat[OW_WX] && cat[OW_PET] && cat[OW_PEP] && cat[OW_DAY] && (s.moodLow < 0 ? !cat[OW_MOOD] : cat[OW_MOOD] > 0);
    if (!every) printf("      %s: any %d, time %d, weather %d, species %d, personality %d, mood %d, day %d\n", s.name, cat[OW_ANY], cat[OW_TIME], cat[OW_WX], cat[OW_PET], cat[OW_PEP], cat[OW_MOOD], cat[OW_DAY]);
    CHECK(wrong == 0 && silent == 0 && every, s.name);
    if (s.d1 != 200 || s.d2 != 200) CHECK(cat[OW_DAY] > cat[OW_ANY], "(what is special about the day comes up more than a line for any day)");
    { int wrongDay = 0, gotDay = 0;                          // a line for the day (the kind that takes turns with the relay's)
      bool should = s.d1 != 200 || s.d2 != 200 || s.season == OD_DECEMBER || s.season == OD_AFTER_XMAS;
      for (int n = 0; n < 200; n++) {
        ownFresh(); lastTouchAt = millis(); char line[46];
        if (!ownLine(OWN_THE_DAY, line, sizeof(line))) continue;
        const OwnLine& L = OWN[ownIndex(line)]; gotDay++;
        if (L.when != OW_DAY || !(L.arg == s.d1 || L.arg == s.d2 || (L.arg == s.season && (s.season == OD_DECEMBER || s.season == OD_AFTER_XMAS)))) wrongDay++;
      }
      CHECK(wrongDay == 0 && gotDay == (should ? 200 : 0), should ? "(asked for a line for the day, it has one for this day)" : "(an ordinary day has no line for the day)"); }
  }
  // Boops get boop lines, and nothing else does
  { int wrong = 0; for (int n = 0; n < 500; n++) { ownFresh(); lastTouchAt = millis(); char line[46]; if (!ownLine(OWN_TAP, line, sizeof(line)) || OWN[ownIndex(line)].when != OW_TAP) wrong++; }
    CHECK(wrong == 0, "a boop gets a boop line, never another kind"); }
  // A remark is only ever about the thing that happened
  { int wrong = 0, none = 0;
    const uint8_t kinds[] = { EV_SNACK, EV_GAME, EV_BEST, EV_BALL, EV_PET, EV_HIDE, EV_HOUSE, EV_DANCE, EV_DIZZY, EV_MSG_IN, EV_MSG_OUT, EV_CHARGE, EV_LEVEL, EV_TRICK, EV_WOKE, EV_MORNING };
    for (uint8_t k : kinds) for (int n = 0; n < 30; n++) {
      ownFresh(); recentN = 0; lastTouchAt = millis();
      recentAdd(k, 0, "BBBBBB", millis());
      char line[46];
      if (!ownLine(OWN_REMARK, line, sizeof(line))) { none++; continue; }
      int i = ownIndex(line);
      if (i < 0 || OWN[i].when != OW_AFTER || OWN[i].arg != k) wrong++;
      if (!recent[0].told) wrong++;
    }
    CHECK(wrong == 0 && none == 0, "a remark is about the thing that just happened, whatever it was");
    wrong = 0;
    for (int n = 0; n < 60; n++) {
      ownFresh(); recentN = 0; lastTouchAt = millis();
      recentAdd(EV_SNACK, 0, nullptr, millis() - 30000UL); recentAdd(EV_BOOP, 0, nullptr, millis() - 20000UL); recentAdd(EV_GAME, 3, nullptr, millis() - 10000UL);
      if (n % 2) recentAdd(EV_WX, W_RAIN, nullptr, millis());              // (something newer that it has no remark for does not get in the way)
      char line[46];
      if (!ownLine(OWN_REMARK, line, sizeof(line)) || OWN[ownIndex(line)].arg != EV_GAME) wrong++;
    }
    CHECK(wrong == 0, "of two things that happened, the remark is about the newer");
    ownFresh(); recentN = 0; char line[46];
    CHECK(!ownLine(OWN_REMARK, line, sizeof(line)), "nothing has happened: no remark");
    recentAdd(EV_SNACK, 0, nullptr, millis() - 5 * 60000UL);
    CHECK(!ownLine(OWN_REMARK, line, sizeof(line)), "it happened five minutes ago: too late to remark on");
    recentN = 0; recentAdd(EV_BOOP, 0, nullptr, millis()); recentAdd(EV_GRUMPY, 0, nullptr, millis());
    CHECK(!ownLine(OWN_REMARK, line, sizeof(line)), "it has no remark for being poked (nothing that could read as a complaint)");
    int fresh = 0, stale = 0;
    for (int n = 0; n < 300; n++) {
      ownFresh(); recentN = 0; lastTouchAt = millis();
      recentAdd(EV_SNACK, 0, nullptr, millis() - (n % 2 ? 5 * 60000UL : 30000UL));
      if (ownLine(OWN_IDLE, line, sizeof(line)) && OWN[ownIndex(line)].when == OW_AFTER) { if (n % 2) stale++; else fresh++; }
    }
    CHECK(fresh > 50 && stale == 0, "said on its own, a line about a snack is only for a snack in the last few minutes"); }
  // With the clock unknown it knows of no special days
  timeOK = false; ownFresh(); recentN = 0;
  { int days = 0; for (int n = 0; n < 600; n++) { ownFresh(); lastTouchAt = millis(); char line[46]; if (ownLine(OWN_IDLE, line, sizeof(line)) && OWN[ownIndex(line)].when == OW_DAY) days++; }
    CHECK(days == 0, "with the clock unknown it says nothing about the day or the season"); }
  timeOK = true;
}

// Never the same line twice in a week; a daily allowance; silence when nothing fresh fits
static void t_v111_own_days() {
  bootLive(14); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  setDate(6, 10); setHour(14); run(300);
  setWeather(W_CLEAR); setPet(PK_KITTEN); pep = 1.05f; fullNeeds(); careTick(0.03f, millis()); run(200);
  bornEpoch = simNow() - 40 * 86400; recentN = 0;
  int pool = 0, tapPool = 0;
  for (int i = 0; i < OWN_N; i++) {
    const OwnLine& L = OWN[i];
    if (L.when == OW_TAP) tapPool++;
    if (L.when == OW_ANY || (L.when == OW_TIME && L.arg == 1) || (L.when == OW_WX && L.arg == W_CLEAR) || (L.when == OW_PET && L.arg == PK_KITTEN) ||
        (L.when == OW_PEP && L.arg == 1) || (L.when == OW_MOOD && L.arg == 1) || (L.when == OW_DAY && L.arg == OD_SUMMER)) pool++;
  }
  std::vector<int> lastDay(OWN_N, -100);
  int perDay[16], tapsPerDay[16], repeats = 0, total7 = 0, taps7 = 0;
  for (int day = 0; day < 16; day++) {
    perDay[day] = tapsPerDay[day] = 0;
    for (int n = 0; n < 60; n++) {
      char line[46]; lastTouchAt = millis();
      if (!ownLine(OWN_IDLE, line, sizeof(line))) break;
      int i = ownIndex(line);
      if (day - lastDay[i] < OWN_REST_DAYS) repeats++;
      lastDay[i] = day; perDay[day]++;
    }
    for (int n = 0; n < 60; n++) {
      char line[46]; lastTouchAt = millis();
      if (!ownLine(OWN_TAP, line, sizeof(line))) break;
      int i = ownIndex(line);
      if (day - lastDay[i] < OWN_REST_DAYS) repeats++;
      lastDay[i] = day; tapsPerDay[day]++;
    }
    if (day < 7) { total7 += perDay[day]; taps7 += tapsPerDay[day]; }
    sim::epochAtBoot += 86400;
  }
  printf("      the same afternoon every day for sixteen days, %d lines fit: said per day", pool);
  for (int d = 0; d < 16; d++) printf(" %d", perDay[d]);
  printf("\n      boop lines (%d in all) per day:", tapPool);
  for (int d = 0; d < 16; d++) printf(" %d", tapsPerDay[d]);
  printf("\n");
  bool within = true; for (int d = 0; d < 16; d++) if (perDay[d] > OWN_IDLE_A_DAY || tapsPerDay[d] > OWN_TAP_A_DAY) within = false;
  CHECK(repeats == 0, "no line is said twice within a week");
  CHECK(within && perDay[0] == OWN_IDLE_A_DAY && tapsPerDay[0] == OWN_TAP_A_DAY, "twelve lines a day at most, and ten for boops");
  CHECK(total7 == pool && taps7 == tapPool, "in a week it says each line that fits once");
  CHECK(perDay[5] == 0 && perDay[6] == 0 && tapsPerDay[5] == 0, "and when it has none left that fit, it keeps quiet rather than say one again");
  CHECK(perDay[7] == OWN_IDLE_A_DAY && tapsPerDay[7] == OWN_TAP_A_DAY, "a week on, the first day's lines are fresh again");
  // A change of scene brings lines it has not used
  { setWeather(W_RAIN); char line[46]; lastTouchAt = millis(); ownIdleToday = 0;
    int rain = 0; for (int n = 0; n < 40; n++) { ownIdleToday = 0; if (ownLine(OWN_IDLE, line, sizeof(line)) && OWN[ownIndex(line)].when == OW_WX) rain++; }
    CHECK(rain == 2, "when the weather changes, the lines for the new weather are there (two for rain), once each"); }
}

// Said in the world: with nothing from the relay it talks on its own; remarks; boops; nobody there
static void t_v111_own_talk() {
  onBattery();
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  parkPet(120);
  CHECK(talkIdleN == 0 && talkTapN == 0 && voiceOn, "(no relay: nothing to say from there)");
  lastTouchAt = millis(); nextSayAt = millis(); run(1500);
  int i = ownIndex(sayText);
  CHECK(bubbleUp() && saySticky && i >= 0 && OWN[i].when != OW_TAP && OWN[i].when != OW_AFTER, "with nothing from the relay it says a line of its own, and the bubble stays up as the relay's do");
  CHECK(said((std::string("Says: ") + sayText).c_str()), "serial shows the line");
  CHECK(nextSayAt >= millis() + 19 * 60000UL && nextSayAt <= millis() + 51 * 60000UL, "the next comes 20 to 50 minutes later");
  CHECK(ownSaidDirty, "(the said-list has something to save)");
  run(65000);
  CHECK(!ownSaidDirty && sim::nvs["dsaid"].size() == 400, "the said-list is saved within about a minute");
  tap((sayBox[0] + sayBox[2]) / 2.0f, (sayBox[1] + sayBox[3]) / 2.0f); run(300);
  CHECK(!bubbleUp(), "a tap puts the bubble away");
  // Nobody has touched it for ten minutes: it keeps quiet, however much it is moved (a keyring)
  nextSayAt = millis(); ownTryAt = 0; lastTouchAt = millis() - 11 * 60000UL;
  { bool spoke = false; for (int k = 0; k < 600 && !halted; k++) { lastMotionAt = millis(); run(100); if (bubbleUp()) spoke = true; }
    CHECK(!spoke, "nobody has touched it for ten minutes: it says nothing, however much it is carried about"); }
  // Something happens: a remark about it a few seconds later, for a few seconds
  lastTouchAt = millis(); nextSayAt = millis() + 3600000UL;
  key('f');
  { int idx = -1; unsigned long ate = 0, spokeAt = 0;
    for (int k = 0; k < 400 && idx < 0 && !halted; k++) { run(100); if (!ate && dCore.count[EV_SNACK]) ate = millis(); if (bubbleUp()) { idx = ownIndex(sayText); spokeAt = millis(); } }
    printf("      after a snack, %lu s later: \"%s\"\n", ate ? (spokeAt - ate) / 1000 : 0, sayText);
    CHECK(idx >= 0 && OWN[idx].when == OW_AFTER && OWN[idx].arg == EV_SNACK, "after a snack it says something about the snack");
    CHECK(ate && spokeAt - ate >= 5500 && spokeAt - ate <= 16000, "six to fifteen seconds afterwards");
    CHECK(!saySticky && sayUntil - millis() <= 4500, "a remark shows for a few seconds and goes by itself");
    run(5000);
    CHECK(!bubbleUp(), "(gone)"); }
  // Something else straight after: no second remark
  key('g'); run(500); key('g');
  { bool again = false; for (int k = 0; k < 300 && !halted; k++) { run(100); if (bubbleUp()) again = true; }
    CHECK(!again, "something else straight after goes without remark: one in twenty minutes at most"); }
  // Twenty minutes on, it has something to say about a trick
  ownRemarkAt = millis() - 21 * 60000UL;
  { int tricks0 = dCore.count[EV_TRICK];
    key('q');
    int idx = -1; for (int k = 0; k < 300 && idx < 0 && !halted; k++) { run(100); if (bubbleUp()) idx = ownIndex(sayText); }
    if (idx < 0 || !recentN || OWN[idx].arg != recent[0].kind) { printf("      tricks %d -> %d, said '%s' (%d), recent:", tricks0, (int)dCore.count[EV_TRICK], sayText, idx); for (int r = 0; r < recentN; r++) printf(" %d%s@%lus", (int)recent[r].kind, recent[r].told ? "t" : "", (millis() - recent[r].at) / 1000); printf("\n"); }
    CHECK(idx >= 0 && OWN[idx].when == OW_AFTER && recentN && OWN[idx].arg == recent[0].kind && dCore.count[EV_TRICK] == tricks0 + 1 &&
          (OWN[idx].arg == EV_TRICK || OWN[idx].arg == EV_LEVEL || OWN[idx].arg == EV_DANCE),
          "twenty minutes on, it remarks again: on the newest thing (its trick, the dance if that was the trick, or the level it earned)"); }
  run(125000);
  // A remark waits while it is busy with something else, and is dropped if the moment has passed
  ownRemarkAt = millis() - 21 * 60000UL; lastTouchAt = millis();
  key('f'); for (int k = 0; k < 150 && !ownSoonAt; k++) run(100);
  CHECK(ownSoonAt != 0, "(a remark about the snack is on its way)");
  holdAt(120, 60, 1100);
  { bool inMenu = false; for (int k = 0; k < 250 && !halted; k++) { uiUntil = millis() + 20000; run(100); if (bubbleUp()) inMenu = true; }
    CHECK(ui == UI_MENU && !inMenu, "it does not talk over the menu");
    ui = UI_WORLD; lastTouchAt = millis();
    int idx = -1; for (int k = 0; k < 50 && idx < 0; k++) { run(100); if (bubbleUp()) idx = ownIndex(sayText); }
    CHECK(idx >= 0 && OWN[idx].arg == EV_SNACK, "it says it once the menu has closed, if that is soon enough"); }
  run(125000);
  ownRemarkAt = millis() - 21 * 60000UL; lastTouchAt = millis();
  key('f'); for (int k = 0; k < 150 && !ownSoonAt; k++) run(100);
  CHECK(ownSoonAt != 0, "(another snack, another remark on its way)");
  holdAt(120, 60, 1100);
  for (int k = 0; k < 5 * 60 && !halted; k++) { uiUntil = millis() + 20000; lastTouchAt = millis(); run(1000); }
  ui = UI_WORLD;
  { bool late = false; for (int k = 0; k < 100; k++) { run(100); if (bubbleUp()) late = true; }
    CHECK(!late && !ownSoonAt, "five minutes on the moment has passed: nothing is said"); }
  // Boops: now and then a line back, a boop line, three and a half seconds; ten a day
  ownTapToday = 0; lastTouchAt = millis();
  { int got = 0, wrong = 0; unsigned long longest = 0;
    for (int k = 0; k < 90 && !halted; k++) {
      sayUntil = 0; saySticky = false; parkPet(120);
      tap(pet.x, petMidY());
      if (bubbleUp()) { int x = ownIndex(sayText); if (x >= 0 && OWN[x].when == OW_TAP) got++; else wrong++; if (sayUntil - millis() > longest) longest = sayUntil - millis(); }
      run(1100);
    }
    printf("      90 boops: %d got a line back\n", got);
    CHECK(got == OWN_TAP_A_DAY && wrong == 0, "now and then a boop gets a boop line back: ten in a day, then just the boop");
    CHECK(longest > 3000 && longest <= 3500, "each shows for three and a half seconds"); }
  // Key K says one now
  sayUntil = 0; saySticky = false; lastTouchAt = millis();
  sim::serialOut.clear(); key('K'); run(100);
  CHECK(bubbleUp() && ownIndex(sayText) >= 0 && said("Says: "), "key K says a line of its own now");
  // In the night, asleep: not a word
  unsay(); setHour(23.5f); awakeUntil = 0;
  for (int k = 0; k < 300 && !petAsleep() && !halted; k++) run(1000);
  { bool spoke = false; nextSayAt = millis(); ownTryAt = 0; ownSoonAt = millis();
    for (int k = 0; k < 100; k++) { lastTouchAt = millis(); run(100); if (bubbleUp()) spoke = true; }
    CHECK(petAsleep() && !spoke, "asleep at night it says nothing"); }
  saveCare();
  { std::string saidList; for (int k = 0; k < OWN_N; k++) if (ownSaid[k]) saidList += std::to_string(k) + ",";
    sim::nvs["t_said"] = saidList; sim::nvsSave(); }
}
static void t_v111_own_talk2() {                            // what it has said is remembered through a restart
  onBattery();
  boot(); run(2000);
  noNaps = true; theirOwn();
  std::set<int> before; { std::string l = sim::nvs["t_said"]; size_t at = 0; while (at < l.size()) { size_t c = l.find(',', at); before.insert(atoi(l.substr(at, c - at).c_str())); at = c + 1; } }
  setHour(12); run(300);
  int again = 0, n = 0;
  for (int k = 0; k < 40; k++) { char line[46]; lastTouchAt = millis(); ownIdleToday = 0; if (!ownLine(OWN_IDLE, line, sizeof(line))) break; n++; if (before.count(ownIndex(line))) again++; }
  printf("      before the restart it had said %zu lines; after it, %d more, %d of them again\n", before.size(), n, again);
  CHECK(before.size() >= 5 && n >= 10 && again == 0, "after a restart it still does not repeat what it said earlier that day");
}

// The relay's lines come first; its own fill in when there are none
static void t_v111_own_relay() {
  onBattery();
  relayOn(); g_relay.talk = true;
  setDate(6, 10);                                           // an ordinary day in June
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  bornEpoch = simNow() - 40 * 86400;                        // (and not its first day)
  parkPet(120);
  CHECK(talkIdleN == 4 && talkTapN == 4, "(the relay has given it lines)");
  { int relayLines = 0, ownLines = 0;
    for (int k = 0; k < 12 && !halted; k++) {
      sayUntil = 0; saySticky = false; lastTouchAt = millis(); nextSayAt = millis(); run(600);
      if (bubbleUp()) { if (strstr(sayText, "Idle line") == sayText) relayLines++; else if (ownIndex(sayText) >= 0) ownLines++; }
      unsay(); friendNextAt = millis(); run(4000);          // (the relay tops it up)
    }
    if (relayLines != 12 || ownLines) printf("      relay %d, own %d, last '%s', idle queue %d\n", relayLines, ownLines, sayText, talkIdleN);
    CHECK(relayLines == 12 && ownLines == 0, "on an ordinary day, with the relay's lines in hand, it says those and none of its own"); }
  unsay();
  nextSayAt = millis() + 3600000UL;
  key('f');
  { bool own = false; for (int k = 0; k < 300 && !halted; k++) { run(100); if (bubbleUp() && ownIndex(sayText) >= 0) own = true; }
    CHECK(!own && !ownSoonAt, "and makes no remarks of its own (the relay is told what happened instead)"); }
  { int relayTap = 0, ownTap = 0;
    for (int k = 0; k < 40 && talkTapN > 0 && !halted; k++) { sayUntil = 0; saySticky = false; parkPet(120); tap(pet.x, petMidY()); if (bubbleUp()) { if (strstr(sayText, "Tap line")) relayTap++; else if (ownIndex(sayText) >= 0) ownTap++; } run(1100); }
    CHECK(relayTap >= 1 && ownTap == 0, "boops get the relay's lines while it has them"); }
  // The relay stops answering for its voice (switched off there, or it is away from home): when those run out, its own take over
  g_relay.talk = false; talkIdleN = 0; talkTapN = 0;
  sayUntil = 0; saySticky = false; lastTouchAt = millis(); nextSayAt = millis(); ownTryAt = 0; run(1500);
  CHECK(bubbleUp() && ownIndex(sayText) >= 0, "when the relay's lines have run out, it carries on with its own");
  unsay();
  // The relay answers again: back to the relay's
  g_relay.talk = true; friendNextAt = millis(); run(4000);
  CHECK(talkIdleN == 4, "(lines from the relay again)");
  sayUntil = 0; saySticky = false; lastTouchAt = millis(); nextSayAt = millis(); run(600);
  CHECK(bubbleUp() && strstr(sayText, "Idle line") == sayText, "and when the relay has lines again it says those");
  unsay();
  // Christmas Day: the relay's voice is kept off the subject, so its own lines for the day take turns with the relay's
  setDate(12, 25); setHour(9); run(2000);
  { int relayLines = 0, dayLines = 0, other = 0; std::set<std::string> seen;
    for (int k = 0; k < 30 && !halted; k++) {
      sayUntil = 0; saySticky = false; lastTouchAt = millis(); nextSayAt = millis(); run(600);
      if (bubbleUp()) {
        int x = ownIndex(sayText);
        if (strstr(sayText, "Idle line") == sayText) relayLines++;
        else if (x >= 0 && OWN[x].when == OW_DAY && OWN[x].arg == OD_XMAS && seen.insert(sayText).second) dayLines++;
        else other++;
      }
      unsay(); friendNextAt = millis(); run(4000);
    }
    printf("      Christmas Day with the relay's voice on: %d of the relay's lines, %d of its own for the day\n", relayLines, dayLines);
    CHECK(dayLines == 3 && other == 0 && relayLines == 27, "on Christmas Day its three Christmas lines are said too, once each, between the relay's"); }
  // Its first day is such a day too
  setDate(6, 20); setHour(10); run(2000); bornEpoch = simNow() - 3600;
  { int firstDay = 0;
    for (int k = 0; k < 20 && !halted; k++) {
      sayUntil = 0; saySticky = false; lastTouchAt = millis(); nextSayAt = millis(); run(600);
      if (bubbleUp()) { int x = ownIndex(sayText); if (x >= 0 && OWN[x].when == OW_DAY && OWN[x].arg == OD_FIRST) firstDay++; }
      unsay(); friendNextAt = millis(); run(4000);
    }
    CHECK(firstDay == 3, "on its first day its three hello lines are said, between the relay's"); }
  // ...but not by a unit with nobody near (not touched for ten minutes), and not with talking off
  setDate(12, 24); setHour(9); run(2000);
  { int dayLines = 0;
    for (int k = 0; k < 10 && !halted; k++) {
      sayUntil = 0; saySticky = false; lastTouchAt = millis() - 11 * 60000UL; lastMotionAt = millis(); nextSayAt = millis(); run(600);
      if (bubbleUp() && ownIndex(sayText) >= 0) dayLines++;
      unsay(); friendNextAt = millis(); run(4000);
    }
    CHECK(dayLines == 0, "carried about untouched, it keeps its lines for the day until someone is there"); }
}

// "Let it talk" unticked: silent
static void t_v111_own_off() {
  onBattery();
  makeSetUp(); sim::nvsLoad(); sim::nvs["talk"] = "0"; sim::nvsSave();
  setHour(12); boot(); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  CHECK(!voiceOn && ownLinesOn, "(a unit whose owner unticked Let it talk)");
  bool spoke = false;
  for (int k = 0; k < 150 && !halted; k++) {
    lastTouchAt = millis(); nextSayAt = millis(); ownTryAt = 0; ui = UI_WORLD;
    switch (k % 5) {
      case 0: parkPet(120); tap(pet.x, petMidY()); break;
      case 1: key('f'); break;
      case 2: key('t'); break;
      case 3: key('q'); break;
      default: key('g'); run(300); key('g'); break;
    }
    for (int j = 0; j < 40; j++) { run(100); if (bubbleUp()) spoke = true; }
  }
  char line[46];
  CHECK(!spoke, "ten minutes of everything: not a word");
  CHECK(!ownLine(OWN_IDLE, line, sizeof(line)) && !ownLine(OWN_TAP, line, sizeof(line)) && !ownLine(OWN_REMARK, line, sizeof(line)) && !ownSoonAt, "it has nothing to say, whatever it is asked for");
  saveCare();
  CHECK(!sim::nvs.count("dsaid") && !ownSaidDirty, "and nothing is marked as said");
  sim::serialOut.clear(); key('K'); run(100);
  CHECK(!bubbleUp() && said("talking is off"), "key K says why");
  CHECK(dCore.count[EV_SNACK] >= 1 && dCore.count[EV_BOOP] >= 1, "(its diary is kept all the same)");
  // Ticked again (setup page, hold BOOT): it talks
  voiceOn = true; lastTouchAt = millis(); nextSayAt = millis(); ownTryAt = 0; ui = UI_WORLD; run(1500);
  CHECK(bubbleUp() && ownIndex(sayText) >= 0, "ticked again, it talks");
}

// ---------- hints for a new owner, and the menu nub ----------
static int waitHint(unsigned long ms) { for (unsigned long t = 0; t < ms && !halted; t += 100) { run(100); int h = hintShowing(); if (h >= 0) return h; } return -1; }
static void t_v111_hints() {
  onBattery();
  relayOn();
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  parkPet(120);
  CHECK(hintDone == 0 && hintSeen == 0 && everSetUp, "(a unit that has shown no hints)");
  // (The end of start-up counts as a touch, and start-up now takes over a second longer in the rig: v0.11.19 asks
  // for the place and the weather over HTTPS. So how long ago "the last touch" was is set here, not left to chance.)
  { bool early = false;
    while (millis() < 19800 && !halted) { lastTouchAt = millis() - 3000UL; run(100); if (hintShowing() >= 0) early = true; }   // someone is there all along: the twenty seconds alone hold a hint back
    lastTouchAt = millis() - 60000UL;
    for (int k = 0; k < 400; k++) { run(100); if (hintShowing() >= 0) early = true; }
    CHECK(!early, "no hint in the first twenty seconds, and none while nobody is touching it"); }
  // Someone touches it, then a quiet moment: the first hint
  tap(60, 215);
  int h = waitHint(14000);
  CHECK(h == H_BOOP, "a touch, then a quiet moment: the first hint is to tap it");
  CHECK(((hintSeen >> (H_BOOP * 3)) & 7) == 1 && sim::nvs["hseen"] == std::to_string(hintSeen), "it has been shown once, and that is kept");
  drawNow(); CHECK(drew("Tap me to say hi") && textOnRound(), "(on the screen)");
  run(3500);
  CHECK(hintShowing() < 0, "it goes after three seconds");
  tap(60, 215); h = waitHint(30000);
  CHECK(h < 0, "no second hint within a minute");
  run(50000); tap(60, 215); h = waitHint(14000);
  CHECK(h == H_PET, "the next one is a different hint (the same one rests ten minutes)");
  run(4000);
  // Doing the thing ends its hint for good
  tap(pet.x, petMidY()); run(1300);
  CHECK((hintDone & (1 << H_BOOP)) && sim::nvs["hdone"] == std::to_string(hintDone), "booping it ends that hint for good, and that is kept");
  parkPet(120); rub(2500); run(500);
  CHECK(hintDone & (1 << H_PET), "petting it ends that one");
  parkPet(200); swipe(120, 150, 120, 80, 200);
  CHECK(ui == UI_STATUS && (hintDone & (1 << H_STATUS)), "swiping up for the status card ends that one");
  ui = UI_WORLD; run(300);
  // Waiting hints, in order: the menu hold, the house, the ball, the sky, sending
  auto next = [&]() { memset(hintLastAt, 0, sizeof(hintLastAt)); hintNextAt = 0; labelUntil = 0; ui = UI_WORLD; parkPet(120); tap(60, 215); int r = waitHint(14000); run(3500); return r; };
  CHECK(next() == H_MENU, "next: hold for the menu");
  holdAt(120, 60, 1100);
  CHECK(ui == UI_MENU && (hintDone & (1 << H_MENU)), "holding for the menu ends that one");
  ui = UI_WORLD; run(300);
  CHECK(next() == H_HOUSE, "next: the house");
  enterHouse(millis()); run(500); ui = UI_WORLD; run(300);
  CHECK(hintDone & (1 << H_HOUSE), "going in ends that one");
  CHECK(next() == H_BALL, "next: the ball");
  parkPet(120); swipe(60, 80, 140, 70, 200); run(9000);
  CHECK(hintDone & (1 << H_BALL), "throwing it ends that one");
  // (the tap on the ground that started each wait was not a tap on the sky)
  CHECK(!(hintDone & (1 << H_SKY)), "(the sky has not been tapped yet)");
  CHECK(next() == H_SKY, "next: the sky");
  tap(200, 40); run(4000);
  CHECK(hintDone & (1 << H_SKY), "tapping the sky ends that one");
  CHECK(friendN > 0 && next() == H_SEND, "last, with friends to send to: sending");
  // A hint is given three times at most
  { int shows = 1; for (int k = 0; k < 6; k++) if (next() == H_SEND) shows++;
    CHECK(shows == HINT_TIMES && HINT_TIMES == 3, "a hint that is never acted on is given three times, then dropped"); }
  CHECK(next() < 0, "after that there is nothing left to hint at");
  // Sending ends it too (start over to see)
  sim::serialOut.clear(); key('A');
  CHECK(hintDone == 0 && hintSeen == 0 && menuHolds == 0 && said("Hints start over") && sim::nvs["hdone"] == "0", "key A starts the hints over");
  hintDone = (uint16_t)~(1 << H_SEND);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); sendKind(MK_WAVE); run(500);
  CHECK(hintDone == 0xFFFF, "sending something ends the last one");
  ui = UI_WORLD; run(300);
  // Hints wait their turn: not over the menu, a game, a bubble, another label, or at night
  hintDone = 0; hintSeen = 0;
  auto quiet = [&](const char* why) { memset(hintLastAt, 0, sizeof(hintLastAt)); hintNextAt = 0; lastTouchAt = millis() - 3000; bool shown = false; for (int k = 0; k < 60; k++) { run(100); if (hintShowing() >= 0) shown = true; } if (shown) printf("      hint shown %s\n", why); return !shown; };
  { bool ok = true;
    ui = UI_MENU; uiUntil = millis() + 60000; ok &= quiet("over the menu"); ui = UI_WORLD;
    say("Hello there", 8000); ok &= quiet("over a bubble"); unsay();
    showLabelFor("Good morning, Sam!", 8000); ok &= quiet("over another label"); labelUntil = 0;
    key('g'); run(300); ok &= quiet("during the game"); key('g'); run(500);
    CHECK(ok, "a hint waits its turn: not over the menu, a bubble, another label or the game"); }
  setHour(23.5f); awakeUntil = 0;
  for (int k = 0; k < 300 && !petAsleep() && !halted; k++) run(1000);
  CHECK(petAsleep() && quiet("while it sleeps"), "and not while it sleeps");
  // Up late (someone woke it): everything but the house, which it would not come out of
  hintDone = (uint16_t)~(1 << H_HOUSE); awakeUntil = millis() + 600000UL;
  for (int k = 0; k < 200 && petAsleep() && !halted; k++) run(100);
  { memset(hintLastAt, 0, sizeof(hintLastAt)); hintNextAt = 0; lastTouchAt = millis() - 3000; int r = -1; for (int k = 0; k < 60 && r < 0; k++) { run(100); r = hintShowing(); }
    CHECK(!petAsleep() && isBedtime() && r < 0, "past bedtime the house hint waits for morning"); }
  hintDone = 0x0003; saveCare();
  prefs.putUShort("hdone", hintDone);
}
static void t_v111_hints2() {                               // remembered; and with no friends there is nothing to send
  onBattery();
  boot(); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  CHECK(hintDone == 0x0003, "what has been learned is remembered through a restart");
  setHour(12); run(21000);
  hintDone = (uint16_t)~(1 << H_SEND); hintSeen = 0; parkPet(120);
  tap(60, 215);
  CHECK(!friendsOn() && waitHint(14000) < 0, "with no friends there is no hint about sending");
}

static void t_v111_nub() {
  onBattery();
  bootLive(12); run(2000);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  parkPet(60);
  CHECK(menuHolds == 0 && nubShown(), "a new owner's screen has the nub");
  drawNow(); uint16_t withNub = cbuf[220 * 240 + 120], edge = cbuf[220 * 240 + 106];
  menuHolds = 3; drawNow(); uint16_t without = cbuf[220 * 240 + 120];
  CHECK(withNub != without && withNub != edge, "it is drawn at the bottom of the screen: a small dark pill with three light dots");
  menuHolds = 0;
  tap(120, 226); run(200);
  CHECK(ui == UI_MENU && menuHolds == 0, "a tap on it opens the menu (that is not a hold)");
  tap(120, 30); run(300); ui = UI_WORLD; run(200);
  tap(96, 212); run(200);
  CHECK(ui == UI_MENU, "a tap near it will do");
  ui = UI_WORLD; run(200);
  tap(60, 215); run(200);
  CHECK(ui == UI_WORLD, "a tap further off is an ordinary tap");
  // The hold still works, and after three holds the nub goes
  for (int k = 0; k < 3; k++) {
    ui = UI_WORLD; run(300);
    holdAt(120, 60, 1100);
    CHECK(ui == UI_MENU && menuHolds == k + 1 && sim::nvs["mholds"] == std::to_string(k + 1), k == 0 ? "the hold opens the menu as ever, and is counted" : (k == 1 ? "(twice)" : "(three times)"));
  }
  ui = UI_WORLD; run(300);
  CHECK(!nubShown(), "after three holds the nub is gone");
  parkPet(60); tap(120, 226); run(200);
  CHECK(ui == UI_WORLD && gotoUntil > millis(), "and a tap where it was calls the creature over, as before");
  holdAt(120, 60, 1100);
  CHECK(menuHolds == 3 && sim::nvs["mholds"] == "3", "(further holds are not counted)");
  ui = UI_WORLD; run(300);
  // Not during the game, hide and seek, or on other screens
  menuHolds = 0;
  key('g'); run(300);
  CHECK(gameOn && !nubShown(), "no nub during the hop game");
  tap(120, 226); run(100);
  CHECK(ui == UI_WORLD && gameOn, "(a tap there is a jump)");
  key('g'); run(500);
  parkPet(60); swipe(120, 150, 120, 80, 200);
  CHECK(ui == UI_STATUS && !nubShown(), "nor on the status card");
  ui = UI_WORLD; run(300);
  CHECK(nubShown(), "back in the world it is there again");
  // A speech bubble that is up does not swallow the tap
  say("I had a plan. It got away.", 0); run(200);
  tap(120, 226); run(200);
  CHECK(ui == UI_MENU, "with a bubble up the nub still opens the menu");
  ui = UI_WORLD; unsay(); run(200);
  prefs.putUChar("mholds", 2);
}
static void t_v111_nub2() {
  boot(); run(2000);
  theirOwn();
  CHECK(menuHolds == 2 && nubShown(), "the count is remembered through a restart");
}

// ---------- travel naps (switched off unless key V switches them on) ----------
static bool logNote(const char* event, const char* note) {  // a line of the battery log with this event and this note
  std::string all = logText(), ev = std::string(",") + event + ",", tail = std::string(",") + note;
  size_t at = 0;
  while (at < all.size()) {
    size_t e = all.find('\n', at); if (e == std::string::npos) e = all.size();
    std::string line = all.substr(at, e - at);
    if (line.find(ev) != std::string::npos && line.size() >= tail.size() && line.compare(line.size() - tail.size(), tail.size(), tail) == 0) return true;
    at = e + 1;
  }
  return false;
}
static void t_v111_travel() {
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(3000);
  fullNeeds(); nextHideAt = millis() + 100 * 3600000UL;
  CHECK(!travelNap && !sim::nvs.count("tnap") && TRAVEL_NAP_DEFAULT == 0, "travel naps are off unless switched on");
  tap(120, 60); run(500);
  carry(12UL * 60000UL);
  CHECK(!napping && !logHas(",nap,"), "off: being carried keeps it awake, as it always has");
  sim::serialOut.clear(); key('V');
  CHECK(travelNap && sim::nvs["tnap"] == "1" && said("Travel nap on") && logNote("travel nap", "on"), "key V switches them on; it is kept, and noted in the log");
  tap(120, 60); run(500);
  carry(9UL * 60000UL);
  CHECK(!napping, "on: nine minutes after the last touch it is still up");
  carry(2UL * 60000UL);
  CHECK(napping && napTravel && logNote("nap", "travel"), "ten minutes after the last touch it naps, though it is being carried");
  CHECK(sim::backlight == 0, "screen dark");
  { unsigned long slept0 = sim::sleptMs; carry(20UL * 60000UL);
    CHECK(napping && sim::sleptMs - slept0 > 19UL * 60000UL, "twenty minutes of being carried do not wake it"); }
  tap(120, 60);
  CHECK(!napping && said("Woke from a nap: touch"), "a touch wakes it");
  carry(11UL * 60000UL);
  CHECK(napping && napTravel, "back in the pocket: asleep again ten minutes after that touch");
  pwrPress(200); run(300);
  CHECK(!napping && said("Woke from a nap: PWR"), "the PWR button wakes it");
  // Set down: after two still minutes it is an ordinary nap, and picking it up wakes it to be looked at
  carry(11UL * 60000UL);
  CHECK(napping && napTravel, "(carried, asleep)");
  run(90000);
  CHECK(napping && napTravel && !logNote("nap", "set down"), "set down for a minute and a half: still a travel nap");
  run(60000);
  CHECK(napping && !napTravel && logNote("nap", "set down"), "set down for two minutes: from then on an ordinary nap");
  run(20UL * 60000UL);
  CHECK(napping, "(it stays asleep on the table)");
  sim::serialOut.clear();
  sim::accelX = sim::accelX > 0.1f ? -0.1f : 0.35f; run(600);
  CHECK(!napping && said("Woke from a nap: moved"), "picked up again: it wakes, to be looked at");
  // Nobody touches it and it is carried on: asleep again after three minutes, not ten
  carry(2UL * 60000UL);
  CHECK(!napping, "two minutes on: still up");
  carry(90000);
  CHECK(napping && napTravel, "woken by being picked up, untouched and carried on: asleep again after three minutes");
  // Woken by movement and then left still: the usual ten minutes
  run(3UL * 60000UL);
  sim::accelX = sim::accelX > 0.1f ? -0.1f : 0.35f; run(600);
  CHECK(!napping, "(set down, then nudged awake)");
  run(4UL * 60000UL);
  CHECK(!napping, "woken by a nudge and left still: it is not a pocket, so no three-minute nap");
  run(7UL * 60000UL);
  CHECK(napping && !napTravel, "it naps after the usual ten minutes");
  // Woken by movement, then touched: someone is looking, the usual ten minutes from the touch
  sim::accelX = sim::accelX > 0.1f ? -0.1f : 0.35f; run(600);
  CHECK(!napping, "(picked up)");
  tap(120, 60); run(300);
  carry(8UL * 60000UL);
  CHECK(!napping, "picked up and touched: someone is looking, so it stays up the usual ten minutes even while carried");
  carry(3UL * 60000UL);
  CHECK(napping, "and naps after them");
  tap(120, 60); run(300);
  // At night, asleep: the same short night wait as before, carried or not
  CHECK(travelNap, "(still on)");
}
static void t_v111_travel2() {                              // kept through a restart; on a desk it behaves as before; off again
  sim::usbPower = false; sim::batV = 3.95f;
  boot(); run(3000);
  fullNeeds(); nextHideAt = millis() + 100 * 3600000UL;
  CHECK(travelNap, "the switch is kept through a restart");
  run(9UL * 60000UL);
  CHECK(!napping, "on a desk, nine minutes untouched: still up");
  run(2UL * 60000UL);
  CHECK(napping && !napTravel, "ten minutes untouched and still: an ordinary nap");
  sim::accelX = 0.3f; run(600);
  CHECK(!napping && said("Woke from a nap: moved"), "which movement ends, as before");
  sim::serialOut.clear(); key('V');
  CHECK(!travelNap && sim::nvs["tnap"] == "0" && said("Travel nap off") && logNote("travel nap", "off"), "key V switches them off again");
  tap(120, 60); run(500);
  carry(12UL * 60000UL);
  CHECK(!napping, "off again: being carried keeps it awake");
  run(11UL * 60000UL);
  CHECK(napping && !napTravel, "and it naps when left alone, as ever");
}

// ---------- v0.11.2: a unit whose habit is a wiggle naps like the rest ----------
// Found in D0C258's battery log (Dec 14): it never napped by day and ran flat in under 9 hours. Its habit
// ("wiggles now and then") set the dance timer every 40 to 90 seconds, and the nap rule counted dancing as company.
static void t_v112_wiggle() {
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(3000);
  nextHideAt = millis() + 100 * 3600000UL;
  quirk = 3; fullNeeds();
  tap(120, 60); run(500);
  int wiggles = 0; bool wasDancing = false;
  for (int i = 0; i < 9 * 60 * 4 && !napping; i++) {           // nine minutes, looked at every quarter second
    fullNeeds(); run(250);
    bool d = millis() < danceUntil; if (d && !wasDancing) wiggles++; wasDancing = d;
  }
  CHECK(wiggles >= 4, "its habit: it wiggled every minute or so while left alone");
  CHECK(!napping, "nine minutes after the last touch it is still up");
  for (int i = 0; i < 2 * 60 && !napping; i++) { fullNeeds(); run(1000); }
  CHECK(napping && logHas(",nap,"), "ten minutes after the last touch it naps, wiggles and all");
  tap(120, 60);
  CHECK(!napping, "(a touch wakes it)");
  // A morning left alone on the desk: mostly asleep, as the other habits are
  unsigned long slept0 = sim::sleptMs;
  for (int i = 0; i < 120; i++) { fullNeeds(); run(60000); }
  CHECK(sim::sleptMs - slept0 > 100UL * 60000UL, "two hours left alone: asleep for most of them");
}
static void v112Habit(int q) {
  // This habit naps ten minutes after the last touch, and music still keeps it up
  sim::usbPower = false; sim::batV = 3.95f;
  bootLive(12); run(3000);
  nextHideAt = millis() + 100 * 3600000UL;
  quirk = q; fullNeeds();
  tap(120, 60); run(500);
  for (int i = 0; i < 11 * 60 && !napping; i++) { fullNeeds(); run(1000); }
  char what[64]; snprintf(what, sizeof(what), "habit %d: naps ten minutes after the last touch", q);
  CHECK(napping, what);
  tap(120, 60); run(500);
  sim::micLevel = 0.9f;
  for (int i = 0; i < 15; i++) { fullNeeds(); run(60000); }
  snprintf(what, sizeof(what), "habit %d: music playing nearby keeps it up", q);
  CHECK(!napping, what);
  sim::micLevel = 0;
  for (int i = 0; i < 11 * 60 && !napping; i++) { fullNeeds(); run(1000); }
  snprintf(what, sizeof(what), "habit %d: music stopped, it naps again", q);
  CHECK(napping, what);
}
static void t_v112_habit0() { v112Habit(0); }
static void t_v112_habit1() { v112Habit(1); }
static void t_v112_habit2() { v112Habit(2); }
static void t_v112_habit3() { v112Habit(3); }
static void t_v112_habit4() { v112Habit(4); }

// ---------- v0.11.3: each unit's setup network has its own name ----------
static void t_v113_ssid_a() {
  boot();
  std::string want = std::string("Companion-Setup-") + unitId;
  CHECK(strlen(unitId) == 6, "the unit ID is six characters");
  CHECK(sim::portalName == want, "the setup network is Companion-Setup plus the unit ID");
  CHECK(said(("Join the WiFi network \"" + want + "\"").c_str()), "the setup screen names the same network");
  CHECK(said((std::string("Unit ID ") + unitId).c_str()), "and it matches the ID it reports");
}
static void t_v113_ssid_b() {
  sim::mac = 0x0000F1E2D3C4B5A6ULL;                    // another board, opened beside the first (that one is C3B2A1)
  boot();
  CHECK(sim::portalName == std::string("Companion-Setup-") + unitId && sim::portalName != "Companion-Setup-C3B2A1",
        "another board offers a network of its own name");
}
static void t_v113_ssid_c() {
  bootLive(12); run(3000);
  int portals = sim::portalsShown;
  bootPress(6200); run(500);
  CHECK(sim::portalsShown == portals + 1 && sim::portalName == std::string("Companion-Setup-") + unitId,
        "holding BOOT later opens setup on the same named network");
}

// ---------- pictures:  ./run.sh "pictures: v0.11.1" ----------
static void t_pictures_v111() {
  bootLive(12); run(2500);
  noNaps = true; nextHideAt = millis() + 10 * 3600000UL; theirOwn();
  setScene(0); setPet(3); setWeather(W_CLEAR);
  tap(200, 40); run(3500);
  const int hs[] = { H_BOOP, H_STATUS, H_MENU, H_BALL, H_SEND };
  for (int h : hs) { parkPet(110); showLabelFor(HINT_TEXT[h], 3200); run(100); char n[40]; snprintf(n, sizeof(n), "v111_hint_%d", h); dumpFrame(n); }
  labelUntil = 0;
  parkPet(110); say("I had a plan. It got away.", 0); run(100); dumpFrame("v111_own_line");
  parkPet(60); say("Snack: complete. Mood: excellent.", 4500); run(100); dumpFrame("v111_own_remark_left");
  parkPet(200); say("Right on the nose. Do I have one?", 3500); run(100); dumpFrame("v111_own_tap_right");
  setPet(1); setScene(2); parkPet(120); say("Nobody ever gets a clear photo of me.", 0); run(100); dumpFrame("v111_own_long");
  unsay(); menuHolds = 3; parkPet(120); run(100); dumpFrame("v111_no_nub");
  menuHolds = 0; setHour(23.2f); awakeUntil = millis() + 600000UL; run(3000); parkPet(120); showLabelFor(HINT_TEXT[H_STATUS], 3200); run(100); dumpFrame("v111_night_hint");
}

// ---------- The rig's own text: the real fonts ----------
// The numbers below were read from the real library (LovyanGFX 1.3.1, compiled for the desktop by
// fonts/verify.sh): how wide each piece of text is, how tall its font, and the box of the dots it lights.
// They pin the rig's text to the library's, so that nobody can quietly go back to guessing.
struct FontAnchor { const lgfx::IFont* f; int datum, x, y; const char* t; int w, h, x0, y0, x1, y1; };
static void t_rig_fonts() {
  boot();
  static const FontAnchor A[] = {
    { &fonts::Font0, middle_center, 120, 120, "Hold a finger down for more", 162, 8, 39, 116, 199, 123 },
    { &fonts::Font2, middle_center, 120, 120, "Biscuit the kitten", 106, 16, 67, 115, 171, 124 },
    { &fonts::Font2, middle_left, 30, 100, "You: wave", 62, 16, 30, 95, 90, 104 },
    { &fonts::Font4, middle_center, 120, 60, "12:45", 63, 26, 92, 49, 150, 65 },
    { &fonts::FreeSansBold9pt7b, middle_center, 120, 120, "Sam's kitten", 106, 18, 68, 112, 171, 124 },
    { &fonts::FreeSansBold9pt7b, middle_right, 200, 150, "Send", 44, 18, 157, 142, 198, 154 },
    { &fonts::FreeSansBold12pt7b, middle_center, 120, 70, "Friends 3", 108, 23, 68, 59, 173, 76 },
    { &fonts::FreeSansBold12pt7b, top_left, 10, 10, "Character", 113, 23, 11, 10, 122, 27 },
    { &fonts::Font2, middle_center, 120, 120, "WWWWWWWWWWWW", 120, 16, 60, 115, 178, 124 },
    { &fonts::Font2, middle_center, 120, 120, "iiiiiiiiiiii", 48, 16, 97, 116, 141, 124 },
    { &fonts::FreeSansBold9pt7b, middle_center, 120, 120, "Jj", 15, 18, 114, 112, 126, 128 },
  };
  int wrongW = 0, wrongH = 0, wrongBox = 0, wrongDots = 0;
  for (const FontAnchor& a : A) {
    canvas.setFont(a.f); canvas.setTextDatum(a.datum); canvas.setTextColor(0xFFFF);
    canvas.fillScreen(0);
    sim::texts.clear();
    int w = canvas.textWidth(a.t);
    canvas.drawString(a.t, a.x, a.y);
    if (w != a.w) { wrongW++; printf("      \"%s\" in %s is %d wide here, %d in the library\n", a.t, a.f->name, w, a.w); }
    if (canvas.fontHeight() != a.h) wrongH++;
    const sim::Drawn& d = sim::texts.back();
    if (d.ix0 != a.x0 || d.iy0 != a.y0 || d.ix1 != a.x1 || d.iy1 != a.y1) { wrongBox++; printf("      \"%s\" in %s lights %d,%d to %d,%d here; %d,%d to %d,%d in the library\n", a.t, a.f->name, d.ix0, d.iy0, d.ix1, d.iy1, a.x0, a.y0, a.x1, a.y1); }
    int x0 = 999, y0 = 999, x1 = -1, y1 = -1;                 // and the dots are really on the canvas, where it says
    for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) if (cbuf[y * 240 + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    if (x0 != a.x0 || y0 != a.y0 || x1 != a.x1 || y1 != a.y1) wrongDots++;
    if (std::string(d.font) != a.f->name || d.w != a.w || d.h != a.h) wrongBox++;
  }
  CHECK(wrongW == 0, "every piece of text is as wide as the real library makes it");
  CHECK(wrongH == 0, "every font is as tall as in the library (8, 16, 26, 18 and 23)");
  CHECK(wrongBox == 0, "each piece of text is recorded with its font and the box of the dots it lit, as the library lights them");
  CHECK(wrongDots == 0, "and those dots are on the canvas");
  canvas.setFont(&fonts::Font2);
  CHECK(canvas.textWidth("WWWW") > 2 * canvas.textWidth("iiii"), "letters have their own widths: W is far wider than i");
  canvas.setFont(&fonts::Font0);
  CHECK(canvas.textWidth("WWWW") == 24 && canvas.textWidth("iiii") == 24, "except in the smallest font, where every letter is 6 wide");
  canvas.setFont(&fonts::FreeSansBold9pt7b);
  CHECK(canvas.textWidth("") == 0 && canvas.textWidth("a b") == canvas.textWidth("ab") + 5, "an empty text has no width, and a space has one (5 in this font)");
  long odd0 = sim::oddLetters;
  canvas.drawString("Biscuit", 120, 120);
  CHECK(sim::oddLetters == odd0, "plain letters are all in the fonts");
  int plain = canvas.textWidth("Jos"), withAccent = canvas.textWidth("Jos\xC3\xA9");
  CHECK(sim::oddLetters == odd0 + 1 && withAccent > plain, "a letter the fonts lack is counted, as one letter, and takes room");
}

// ---------- v0.11.5: round-screen layout rules ----------
// What a frame gets wrong against the rules: text whose dots leave 83% of the radius, and targets (what the
// screen listed as tappable while drawing) that are under 44 pixels on the short side, leave 90% of the
// radius, or overlap. Call drawNow() first. It sees text and targets only: a card or a picture that strays
// outside 90% has to be caught by eye on a picture sheet (sheet.py --zones draws both circles).
struct RoundFaults {
  int textOut = 0, small = 0, targetOut = 0, overlap = 0;
  int total() const { return textOut + small + targetOut + overlap; }
};
static RoundFaults roundFaults(bool say = false) {
  RoundFaults f;
  std::vector<std::string> seen;
  for (auto& d : sim::texts) {
    if (d.ix1 < d.ix0) continue;                               // lit nothing
    if (roundHolds(d.ix0, d.iy0, d.ix1 - d.ix0 + 1, d.iy1 - d.iy0 + 1, SAFE_TEXT)) continue;
    char key[96]; snprintf(key, sizeof(key), "%s@%d,%d", d.t.c_str(), d.ix0, d.iy0);
    if (std::find(seen.begin(), seen.end(), key) != seen.end()) continue;   // the same text in the same place, drawn again in the next frame
    seen.push_back(key); f.textOut++;
    if (say) {
      float worst = 0;
      for (int x : { d.ix0, d.ix1 }) for (int y : { d.iy0, d.iy1 }) worst = std::max(worst, hypotf(x - ROUND_MID, y - ROUND_MID));
      printf("        text \"%s\" (%s) reaches %.0f%% of the radius\n", d.t.c_str(), d.font, worst / ROUND_R * 100);
    }
  }
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    if (std::min(t.w, t.h) < TARGET_MIN) { f.small++; if (say) printf("        target %d is %dx%d: under %d on the short side\n", t.id, t.w, t.h, TARGET_MIN); }
    if (!roundHolds(t.x, t.y, t.w, t.h, SAFE_CONTENT)) { f.targetOut++; if (say) printf("        target %d (%d,%d %dx%d) leaves 90%% of the radius\n", t.id, t.x, t.y, t.w, t.h); }
    for (int j = i + 1; j < targetN; j++) {
      const Target& u = targets[j];
      if (t.x < u.x + u.w && u.x < t.x + t.w && t.y < u.y + u.h && u.y < t.y + t.h) { f.overlap++; if (say) printf("        targets %d and %d overlap\n", t.id, u.id); }
    }
  }
  return f;
}
[[maybe_unused]] static bool roundOk() { return roundFaults(true).total() == 0; }   // for a screen built to the rules: says what is wrong when something is

static void t_v115_round_math() {
  boot();
  // Rows: as wide as the circle allows at their height, and no wider
  int bad = 0, rowsTried = 0, uneven = 0;
  for (float frac : { SAFE_CONTENT, SAFE_TEXT, 1.0f }) for (int h : { 1, 8, 16, 24, 44, 60 }) for (int y = -4; y < 244; y++) {
    int x = 0, w = 0;
    bool fits = roundRow(y, h, frac, x, w);
    bool couldFit = roundHolds(119, y, 2, h, frac);              // a 2-pixel sliver down the middle fits
    if (fits != couldFit && !(fits && w == 1)) bad++;
    if (!fits) continue;
    rowsTried++;
    if (!roundHolds(x, y, w, h, frac)) bad++;                   // the row it gives is inside
    if (roundHolds(x - 1, y, w + 1, h, frac) || roundHolds(x, y, w + 1, h, frac)) bad++;   // and one pixel wider either way is not
    if (x + (x + w - 1) != 239) uneven++;                       // and it is centred
  }
  CHECK(bad == 0 && rowsTried > 2000, "a row is exactly as wide as the circle allows at its height, for every height and position");
  CHECK(uneven == 0, "and sits in the middle");
  int x, w, wTop, wMid;
  roundRow(98, 44, SAFE_CONTENT, x, w); wMid = w;
  roundRow(20, 24, SAFE_CONTENT, x, w); wTop = w;
  CHECK(wMid >= 210 && wMid <= 212 && wTop > 80 && wTop < 110, "middle rows are wide (about 211) and top rows narrow (about 95)");
  CHECK(!roundRow(2, 24, SAFE_CONTENT, x, w) && !roundRow(230, 24, SAFE_CONTENT, x, w), "no row fits above or below the safe circle");
  roundRow(108, 24, SAFE_TEXT, x, w);
  CHECK(w >= 196 && w <= 199, "text gets about 197 pixels across the middle (83% of the radius)");
  CHECK(roundHolds(44, 44, 152, 152, SAFE_CONTENT) && !roundHolds(43, 43, 154, 154, SAFE_CONTENT), "the biggest square inside 90%: 152 across");
  CHECK(roundHolds(100, 100, 40, 40, SAFE_TEXT) && !roundHolds(0, 100, 40, 40, 1.0f) && !roundHolds(100, 100, 0, 40, 1.0f), "a box is inside only if all four corners are");

  // Targets: a tap finds the one it is on, or the nearest within a fingertip
  targetsClear();
  targetAdd(1, 46, 46, 70, 70); targetAdd(2, 124, 46, 70, 70); targetAdd(3, 46, 124, 70, 70); targetAdd(4, 124, 124, 70, 70);
  CHECK(targetAt(80, 80) == 1 && targetAt(160, 80) == 2 && targetAt(80, 160) == 3 && targetAt(160, 160) == 4, "a tap on a target finds it");
  CHECK(targetAt(118, 80) == 1 && targetAt(122, 80) == 2, "a tap in the gap goes to the nearer one");
  CHECK(targetAt(20, 20) == -1 && targetAt(120, 220) == -1, "a tap well away from all of them finds none");
  CHECK(targetAt(43, 80) == 1 && targetAt(40, 80) == -1, "just beside a target still counts (4 pixels), further does not");
  for (int i = 0; i < 40; i++) targetAdd(9, 0, 0, 1, 1);
  CHECK(targetN == TARGET_MAX, "the list cannot overflow");
  targetsClear(); CHECK(targetN == 0 && targetAt(80, 80) == -1, "an emptied list answers nothing");
}

// The checker itself: it passes a frame built to the rules and names each kind of fault
static void t_v115_round_checker() {
  boot();
  auto frame = [](void (*draw)()) { canvas.fillScreen(0); sim::texts.clear(); targetsClear(); draw(); };
  frame([] {
    canvas.setFont(&fonts::FreeSansBold9pt7b); canvas.setTextDatum(middle_center); canvas.setTextColor(0xFFFF);
    canvas.drawString("Snack", 81, 81); canvas.drawString("Play", 159, 81);
    targetAdd(1, 46, 46, 70, 70); targetAdd(2, 124, 46, 70, 70); targetAdd(3, 46, 124, 70, 70); targetAdd(4, 124, 124, 70, 70);
  });
  CHECK(roundFaults().total() == 0, "a 2x2 of 70-pixel tiles with labels in the middle breaks no rule");
  frame([] { canvas.setFont(&fonts::FreeSansBold9pt7b); canvas.setTextDatum(middle_center); canvas.drawString("Snack", 120, 16); });
  CHECK(roundFaults().textOut == 1 && roundFaults().total() == 1, "text near the top edge: caught");
  frame([] { canvas.setFont(&fonts::FreeSansBold9pt7b); canvas.setTextDatum(middle_left); canvas.drawString("Last time on battery 10h 23m", 12, 120); });
  CHECK(roundFaults().textOut == 1, "a line too long for the middle of the screen: caught");
  frame([] { canvas.setFont(&fonts::Font2); canvas.setTextDatum(middle_center); canvas.drawString("          ", 120, 6); });
  CHECK(roundFaults().total() == 0, "a line of spaces lights nothing and is no fault");
  frame([] { targetAdd(1, 60, 100, 120, 24); });
  CHECK(roundFaults().small == 1 && roundFaults().total() == 1, "a target 24 pixels tall: caught");
  frame([] { targetAdd(1, 100, 100, 43, 60); });
  CHECK(roundFaults().small == 1, "a target 43 pixels wide: caught (44 is the floor)");
  frame([] { targetAdd(1, 100, 100, 44, 44); });
  CHECK(roundFaults().total() == 0, "44 by 44 in the middle is fine");
  frame([] { targetAdd(1, 20, 20, 60, 60); });
  CHECK(roundFaults().targetOut == 1 && roundFaults().total() == 1, "a target in the corner, past 90% of the radius: caught");
  frame([] { targetAdd(1, 60, 60, 60, 60); targetAdd(2, 110, 90, 60, 60); });
  CHECK(roundFaults().overlap == 1 && roundFaults().total() == 1, "two targets that overlap: caught");
}

// Where the eight screens stand against the rules. In v0.11.5 this was only a measurement of v0.11.4's screens (three
// pieces of text past 83%, and no screen listing what could be tapped). They were replaced one by one (menu, status
// card, Character, Friends); since v0.11.11 all of them are, and this is a check.
static void t_v115_round_audit() {
  relayOn();
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR);
  struct Shot { const char* name; int texts, faults, targets; };
  std::vector<Shot> shots;
  auto look = [&](const char* name) {
    labelUntil = 0;                                            // no weather or time label left over the screen
    drawNow();
    printf("      %s\n", name);
    RoundFaults f = roundFaults(true);
    int n = 0; std::vector<std::string> seen;
    for (auto& d : sim::texts) if (std::find(seen.begin(), seen.end(), d.t) == seen.end()) { seen.push_back(d.t); n++; }
    shots.push_back({ name, n, f.total(), targetN });
    char file[48]; snprintf(file, sizeof(file), "v115_now_%s", name); dumpFrame(file);
  };
  unsigned long now = millis();
  ui = UI_MENU; menuPage = 0; uiUntil = now + 600000UL; look("menu_1");
  menuPage = 1; look("menu_2");
  openStatus(millis()); uiUntil = millis() + 600000UL; look("status_1");
  statusPage = 1; look("status_2");
  ui = UI_LOOK; uiUntil = millis() + 600000UL; look("character");
  ui = UI_FRIENDS; uiUntil = millis() + 600000UL; friendSel = 0; look("friends");
  ui = UI_SEND; uiUntil = millis() + 600000UL; look("send");
  ui = UI_THREAD; uiUntil = millis() + 600000UL; look("thread");
  ui = UI_WORLD; run(200);
  int total = 0, listed = 0;
  for (auto& s : shots) { total += s.faults; if (s.targets > 0) listed++; }
  printf("      %d faults over %zu screens; %d of them list what can be tapped\n", total, shots.size(), listed);
  CHECK(shots.size() == 8, "all eight screens were drawn and measured");
  CHECK(total == 0, "none of the eight breaks a round-screen rule (v0.11.4 had three pieces of text past 83%)");
  CHECK(listed == 8, "and every one lists what can be tapped (in v0.11.4 none did)");
}

// ---------- v0.11.5: what it said on its own shrinks to "..." after 45 seconds ----------
static void t_v115_bubble() {
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0;
  nextHideAt = millis() + 10 * 3600000UL; nextSayAt = millis() + 10 * 3600000UL;
  static float stayX; stayX = 120;
  // It stands still, someone is around, and no need comes up (parkPet() would also put the bubble away)
  auto still = [] { fullNeeds(); pet.x = stayX; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; gotoUntil = 0; labelUntil = 0; ball.on = false; lastTouchAt = millis(); bubbleUntil = 0; };
  parkPet(120); still();
  say("I counted every cloud today.", 0);                    // said on its own: it stays up
  drawNow();
  CHECK(saySticky && drew("I counted") && !saySmall(millis()), "a line it says on its own is shown in full");
  int fullW = sayBox[2] - sayBox[0];
  dumpFrame("v115_bubble_full");
  for (int i = 0; i < 43; i++) { still(); run(1000); }
  drawNow();
  CHECK(!saySmall(millis()) && drew("I counted"), "43 seconds on it is still there in full");
  for (int i = 0; i < 3; i++) { still(); run(1000); }
  drawNow();
  CHECK(saySmall(millis()) && saySticky && millis() < sayUntil, "after 45 seconds it has shrunk");
  CHECK(!drew("I counted") && sim::texts.empty(), "the words are off the screen");
  CHECK(strcmp(sayText, "I counted every cloud today.") == 0, "but it has not forgotten them");
  int bw = sayBox[2] - sayBox[0] + 1, bh = sayBox[3] - sayBox[1] + 1;
  CHECK(bw == TARGET_MIN && bh == TARGET_MIN && bw < fullW, "the \"...\" answers a tap over 44 by 44 pixels, small as it looks");
  CHECK(roundHolds(sayBox[0], sayBox[1], bw, bh, SAFE_CONTENT), "and that is inside 90% of the radius");
  CHECK(sayBox[3] < petTopY(), "above its head, not over it");
  float dotX = (sayBox[0] + sayBox[2]) / 2.0f, dotY = sayBox[3] - 8 - 8;
  uint16_t dot = cbuf[(int)lroundf(dotY) * 240 + (int)lroundf(dotX)], beside = cbuf[(int)lroundf(dotY) * 240 + (int)lroundf(dotX) + 4];
  CHECK(dot != beside, "three dots are drawn in a small bubble");
  dumpFrame("v115_bubble_small");

  // A tap on the dots: the line again, and nothing else
  { float x0 = pet.x; unsigned long t0 = millis();
    still(); tap((sayBox[0] + sayBox[2]) / 2.0f, (sayBox[1] + sayBox[3]) / 2.0f); still(); drawNow();
    CHECK(saySticky && !saySmall(millis()) && drew("I counted"), "a tap on the \"...\" shows the line again");
    CHECK(pet.x == x0 && pokeAt[4] < t0 && ui == UI_WORLD, "and does nothing else (no boop, no walk)"); }
  for (int i = 0; i < 42; i++) { still(); run(1000); }
  CHECK(!saySmall(millis()), "the line stays for another 45 seconds");
  for (int i = 0; i < 5; i++) { still(); run(1000); }
  drawNow();
  CHECK(saySmall(millis()), "then shrinks again");
  // A tap anywhere else: the dots go, and the tap does its usual thing
  { unsigned long t0 = millis(); still(); tap(pet.x, petMidY()); run(300);
    CHECK(!saySticky && millis() >= sayUntil && !sayText[0], "a tap somewhere else puts the \"...\" away");
    CHECK(pokeAt[4] >= t0, "and still boops"); }

  // Near the edge of the world the dots stay on the screen and still take a fingertip
  parkPet(34); stayX = 34; still(); say("Edge of the world.", 0);
  for (int i = 0; i < 46; i++) { still(); run(1000); }
  drawNow();
  CHECK(saySmall(millis()) && sayBox[2] - sayBox[0] + 1 == TARGET_MIN && roundHolds(sayBox[0], sayBox[1], TARGET_MIN, TARGET_MIN, SAFE_CONTENT), "beside the left edge: still 44 across and inside 90%");
  unsay(); parkPet(120); stayX = 120;

  // A line with a time of its own never shrinks: it just ends
  still(); say("Nice snack.", 60000);
  for (int i = 0; i < 50; i++) { still(); run(1000); }
  drawNow();
  CHECK(!saySticky && !saySmall(millis()) && drew("Nice snack."), "a timed line is still shown in full at 50 seconds");
  for (int i = 0; i < 12; i++) { still(); run(1000); }
  drawNow();
  CHECK(millis() >= sayUntil && !drew("Nice snack."), "and is gone when its time is up");

  // The full bubble is put away by a tap, as before; and a shrunk one still gives way to sleep
  still(); say("Before the dots.", 0); drawNow();
  tap((sayBox[0] + sayBox[2]) / 2.0f, (sayBox[1] + sayBox[3]) / 2.0f); run(200);
  CHECK(!saySticky, "a tap on the full bubble still puts it away");
  still(); say("Goodnight thought.", 0);
  for (int i = 0; i < 46; i++) { still(); run(1000); }
  if (!saySmall(millis())) printf("      sticky %d, text \"%s\", until in %ld ms, said %ld ms ago, asleep %d, inside %d\n", (int)saySticky, sayText, (long)(sayUntil - millis()), (long)(millis() - saidAt), (int)petAsleep(), (int)petInside);
  CHECK(saySmall(millis()), "(shrunk)");
  setHour(23.5f); awakeUntil = 0; run(120000);
  CHECK(!saySticky && !sayText[0], "at bedtime the \"...\" goes with it");
}

// ---------- v0.11.5: tricks are its own idea now (PWR opens the menu) ----------
// Minutes of it being watched or not, counting the tricks it does by itself
static int ownTricksOver(int minutes, bool touched, float needs) {
  int n = 0; unsigned long busy0 = trickBusyUntil;
  for (int sec = 0; sec < minutes * 60 && !halted; sec++) {
    needFood = needFun = needLove = needs;
    if (touched) lastTouchAt = millis();
    bubbleUntil = 0; nextHideAt = millis() + 3600000UL; nextSayAt = millis() + 3600000UL;
    run(1000);
    if (trickBusyUntil != busy0) { n++; busy0 = trickBusyUntil; }
  }
  return n;
}
static void t_v115_own_tricks() {
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); noNaps = true;
  ownTricksOn = true; xpF = 0; level = 1;
  float xp0 = xpF;
  unsigned long first = 0, prev = 0, minGap = 0xFFFFFFFFUL; int n = 0; unsigned long busy0 = trickBusyUntil, t0 = millis();
  for (int sec = 0; sec < 40 * 60; sec++) {                    // forty minutes with someone there and all needs full
    fullNeeds(); lastTouchAt = millis(); bubbleUntil = 0; nextHideAt = millis() + 3600000UL; nextSayAt = millis() + 3600000UL;
    run(1000);
    if (trickBusyUntil != busy0) { busy0 = trickBusyUntil; n++; if (!first) first = millis() - t0; if (prev) minGap = std::min(minGap, millis() - prev); prev = millis(); }
  }
  printf("      forty minutes, happy, with someone there: %d tricks of its own, the first after %lu s, never closer than %lu s\n", n, first / 1000, minGap / 1000);
  CHECK(n >= 6 && n <= 14, "happy and watched, it does a trick of its own every few minutes (7 to 13 in forty minutes)");
  CHECK(first >= 100000UL && minGap >= (unsigned long)TRICK_OWN_MIN_S * 1000UL - 2000, "never sooner than three minutes after the last one");
  CHECK(xpF == xp0 && nearly(playKindXp[PLAY_OTHER], 0) && dCore.count[EV_TRICK] == 0, "its own tricks earn no XP and are not written in the diary");
  lastTouchAt = lastMotionAt = millis() - 6 * 60000UL;
  CHECK(ownTricksOver(30, false, 100) == 0, "nobody has touched it for five minutes: no tricks to an empty room");
  CHECK(ownTricksOver(30, true, 70) == 0, "not happy (needs at 70): no tricks");
  CHECK(ownTricksOver(12, true, 100) >= 1, "happy and touched again: they come back");
  ui = UI_MENU;
  { int n2 = 0; unsigned long b = trickBusyUntil; for (int sec = 0; sec < 15 * 60; sec++) { fullNeeds(); lastTouchAt = millis(); ui = UI_MENU; uiUntil = millis() + 60000; run(1000); if (trickBusyUntil != b) { n2++; b = trickBusyUntil; } }
    CHECK(n2 == 0, "none while the menu is open"); }
  ui = UI_WORLD;
  say("A line on the screen.", 0);
  { int n3 = 0; unsigned long b = trickBusyUntil; for (int sec = 0; sec < 40; sec++) { fullNeeds(); lastTouchAt = millis(); bubbleUntil = 0; nextOwnTrickAt = millis(); run(1000); if (trickBusyUntil != b) { n3++; b = trickBusyUntil; } }
    CHECK(n3 == 0, "none while its speech bubble is up"); }
  unsay();
  ownTricksOn = false;
  CHECK(ownTricksOver(15, true, 100) == 0, "(and the rig's switch really switches them off)");
  ownTricksOn = true;
  // The flip that level 6 brings still turns up
  // (Looked for at each trick's start, by the height of the hop it began, for up to four hours. Until v0.11.19 this
  // looked once a second for a flip in mid-air over ninety minutes: about one in eight orders of tricks got past
  // that, and the longer start-up visit of v0.11.19 (HTTPS for the place and the weather) dealt it one of those.)
  level = 6; bool flipped = false; int tricks6 = 0;
  { unsigned long b = trickBusyUntil; hopHeight = 10;
    for (int sec = 0; sec < 240 * 60 && !flipped; sec++) {
      fullNeeds(); lastTouchAt = millis(); bubbleUntil = 0; nextHideAt = millis() + 3600000UL; nextSayAt = millis() + 3600000UL; run(1000);
      if (trickBusyUntil != b) { b = trickBusyUntil; tricks6++; if (hopHeight == 24) flipped = true; }
    } }
  printf("      at level 6: the flip was trick number %d\n", tricks6);
  CHECK(flipped, "at level 6 the flip is among them");
  // Asleep at night: none
  setHour(23.5f); awakeUntil = 0; run(120000);
  { unsigned long b = trickBusyUntil; nextOwnTrickAt = millis(); for (int sec = 0; sec < 300; sec++) { fullNeeds(); run(1000); }
    CHECK(petAsleep() && trickBusyUntil == b, "none while it sleeps"); }
}
static void t_v115_own_tricks_demo() {
  boot(); run(2000);                                           // never set up: the demo
  ownTricksOn = true; noNaps = true;
  bool was = everSetUp; int n = ownTricksOver(20, true, 100);
  if (was || n) printf("      set up %d, tricks %d, halted %d (%s)\n", (int)was, n, (int)halted, haltWhy.c_str());
  CHECK(!was && n == 0, "before it is set up it does none (a wrapped unit poked on the bench)");
}

// ---------- v0.11.6: which creature it is settles after the first week ----------
static void lookOpen() { openLook(millis()); uiUntil = millis() + 600000UL; labelUntil = 0; drawNow(); }
static void t_v116_kind_week() {
  bootLive(12); run(4000);                                    // set up, on WiFi, the clock known: day 1
  setPet(3);
  CHECK(timeOK && bornEpoch && daysTogether() == 1 && !kindLocked(), "day 1: which creature it is can still be changed");
  lookOpen();
  CHECK(lookCells() == PAL_COUNT + 1, "the Character screen has a sixth cell on its colors tab: the next kind of creature");
  CHECK(lookPick(LK_CELL + PAL_COUNT) && petKind != 3, "a tap on it changes the creature");
  setPet(3);
  sim::epochAtBoot += 6 * 86400LL + 23 * 3600LL;             // six days and 23 hours on
  run(1000); lookOpen();
  CHECK(!kindLocked() && !sim::nvs.count("klock"), "a week less an hour: still open");
  CHECK(lookPick(LK_CELL + PAL_COUNT) && petKind != 3, "and the cell still works");
  setPet(3);
  sim::epochAtBoot += 2 * 3600LL;                             // past the week
  run(1000); lookOpen();
  CHECK(kindLocked() && sim::nvs.count("klock"), "after seven days it is settled, and that is written down");
  CHECK(lookCells() == PAL_COUNT && !lookPick(LK_CELL + PAL_COUNT), "the creature cell is gone (v0.11.7: nothing about its kind is shown): five swatches");
  CHECK(sim::texts.empty() || !drew("Kitten"), "and its kind is not named");
  CHECK(roundFaults(true).total() == 0, "the screen keeps to the round-screen rules");
  dumpFrame("v116_kind_settled");
  int k0 = petKind;
  for (int i = 0; i < 6; i++) { lookTab = 0; lookTap(170, 143, millis()); }   // where the creature cell was
  CHECK(petKind == k0 && sim::nvs["pet"] == std::to_string(k0), "a tap where the creature cell was cannot change the creature");
  petPal = 0; lookTab = 0; lookPick(LK_CELL + 1);
  CHECK(petPal == 1, "colors are still free");
  level = 5; noHat = true; lookTab = 1; lookPick(LK_CELL + 4);
  CHECK(!noHat && hatSel == HAT_CROWN, "and so are hats");
  lookPick(LK_OK);
  CHECK(ui == UI_WORLD, "OK still closes the screen");
  // Settled stays settled with no clock: switched on away from WiFi
  sim::wifiInRange = false;
  boot(); run(3000);
  CHECK(demoMode && kindLocked(), "started up away from its WiFi: still settled");
  lookOpen();
  CHECK(lookCells() == PAL_COUNT, "and the screen has no creature cell");
  ui = UI_WORLD;
}
// The Setup page can still change it, and the gift-wrap reset gives the new owner a week of their own
static void t_v116_kind_setup() {
  sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3;
  boot(); run(4000);
  sim::epochAtBoot += 9 * 86400LL; run(1000);
  CHECK(everSetUp && petKind == 3 && kindLocked(), "nine days after setup: a settled kitten");
  ui = UI_WORLD; sim::portalPet = 1; bootPress(6200); run(4000);
  CHECK(petKind == 1 && kindLocked(), "the Setup page changes the creature, and it stays settled");
  lookOpen(); int k0 = petKind;
  CHECK(!lookPick(LK_CELL + PAL_COUNT) && petKind == k0, "the Character screen still cannot");
  ui = UI_WORLD; netJob = 0; run(9000);
  key('G'); run(1000); key('G');
  CHECK(halted && !sim::nvs.count("klock"), "the gift-wrap reset forgets that it was settled");
  gapNext = 30 * 86400;                                       // a month in the box
  sim::wifiSaved = false;
}
static void t_v116_kind_setup_b() {
  sim::portalUser = true; sim::portalOwner = "Robin"; sim::portalPet = 1;
  boot(); run(4000);
  CHECK(everSetUp && !kindLocked() && daysTogether() == 1, "the new owner sets it up: day 1, and the creature is open again");
  lookOpen(); int k0 = petKind; lookPick(LK_CELL + PAL_COUNT);
  CHECK(petKind != k0, "for them the creature cell works");
  sim::epochAtBoot += 8 * 86400LL; run(1000);
  CHECK(kindLocked(), "and their week ends in its turn");
  ui = UI_WORLD;
}
// A unit updated from v0.11.4: whatever was saved is as it was, and the week counts from the day it was set up
static void t_v116_kind_update() {
  bootLive(12); run(4000);
  setPet(2); petName = "Biscuit"; prefs.putString("pname", petName); level = 4; prefs.putUChar("level", 4);
  sim::nvsLoad(); CHECK(!sim::nvs.count("klock"), "(a unit on v0.11.4 has no such setting)");
  std::string born = sim::nvs["born"], pname = sim::nvs["pname"], pet = sim::nvs["pet"];
  int moments = dCore.count[EV_MET];
  sim::epochAtBoot += 3 * 86400LL;                            // three days old when the update lands
  boot(); run(4000);
  CHECK(!kindLocked() && sim::nvs["born"] == born && sim::nvs["pname"] == pname && sim::nvs["pet"] == pet && dCore.count[EV_MET] == moments, "three days after setup: still open, and its name, creature, first day and diary are as they were");
  sim::epochAtBoot += 5 * 86400LL;                            // eight days old
  boot(); run(4000);
  CHECK(kindLocked() && petKind == 2 && sim::nvs["born"] == born && sim::nvs["pname"] == pname, "eight days after setup: settled, with nothing else touched");
}
// Never set up (the demo), or the clock never known: open
static void t_v116_kind_demo() {
  boot(); run(3000);
  CHECK(!everSetUp && !kindLocked(), "before setup it is open");
  sim::epochAtBoot += 20 * 86400LL; run(1000);
  lookOpen(); int k0 = petKind; lookPick(LK_CELL + PAL_COUNT);
  CHECK(!kindLocked() && petKind != k0, "and stays open however long it sits in the demo");
  ui = UI_WORLD;
  timeOK = true;                                              // (even if it somehow knew the time: there is no first day to count from)
  CHECK(!kindLocked() && !sim::nvs.count("klock"), "with no setup and no first day, knowing the time settles nothing");
  timeOK = false;
}

// ---------- v0.11.8: the menu: four illustrated tiles and a cog ----------
static const Target* menuTarget(int id) { menuLayout(); for (int i = 0; i < targetN; i++) if (targets[i].id == id) return &targets[i]; return nullptr; }
static void t_v118_menu_layout() {
  relayOn();
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0;
  holdAt(120, 60, 1100); drawNow();
  CHECK(ui == UI_MENU && menuPage == 0, "the hold opens the menu at its tiles");
  CHECK(drew("Snack") && drew("Play") && drew("Friends") && drew("Style"), "four tiles: Snack, Play, Friends, Style");
  CHECK(!drew("More") && !drew("Character") && !drew("Setup") && !drew("Back"), "one page: no More, and nothing that belongs behind the cog");
  CHECK(targetN == 5, "five things can be tapped: the four tiles and the cog");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: every label inside 83%, every target at least 44 pixels and inside 90%, none overlapping");
  { const Target* a = menuTarget(MI_SNACK); const Target* b = menuTarget(MI_PLAY); const Target* c = menuTarget(MI_FRIENDS); const Target* d = menuTarget(MI_STYLE); const Target* g = menuTarget(MI_COG);
    CHECK(a && b && c && d && g && a->y == b->y && c->y == d->y && a->x == c->x && b->x == d->x && a->x < b->x && a->y < c->y, "a 2x2: Snack and Play above, Friends and Style below");
    CHECK(a->w == 72 && a->h == 62 && a->w * 1.72f / 10 > 11, "tiles 72 by 62 pixels (12.4 by 10.7 mm on the glass)");
    CHECK(g->w == TARGET_MIN && g->h == TARGET_MIN && g->y > c->y + c->h, "the cog sits under them and takes a fingertip (44 by 44), small as it looks");
    for (auto& t : sim::texts) for (const Target* k : { a, b, c, d }) if (t.t == TILE_NAME[k->id - MI_SNACK] && (t.ix0 < k->x + 2 || t.ix1 > k->x + k->w - 3 || t.iy0 < k->y + 40 || t.iy1 > k->y + k->h - 3)) { printf("      \"%s\" lights %d..%d, %d..%d; its tile is %d..%d, %d..%d\n", t.t.c_str(), t.ix0, t.ix1, t.iy0, t.iy1, k->x, k->x + k->w - 1, k->y, k->y + k->h - 1); CHECK(false, "a tile's name leaves its tile"); }
    for (auto& t : sim::texts) if (std::string(t.font) != "FreeSansBold9pt7b") CHECK(false, "a tile's name is not in the bold body font"); }
  dumpFrame("v118_menu");
  // every creature, with and without a hat, draws on its tile without trouble
  for (int k = 0; k < PK_COUNT; k++) for (int h = 0; h < 2; h++) { setPet(k); noHat = h == 0; hatSel = HAT_CROWN; level = 6; drawNow(); }
  CHECK(ui == UI_MENU && roundFaults().total() == 0, "all four creatures, hat or no hat, sit on the Style tile");
  setPet(3); noHat = false; hatSel = 0;
  // unread messages: a count on the Friends tile
  ui = UI_WORLD; run(200);
  for (auto l : { "w BBBBBB 2 40", "w BBBBBB 3 35", "w BBBBBB 4 30" }) g_relay.waiting.push_back(l);
  for (int i = 0; i < 3000 && unreadCount(nullptr) < 3; i++) { lastMotionAt = millis(); run(100); }
  run(8000); ui = UI_WORLD; labelUntil = 0; unsay();
  holdAt(120, 60, 1100); drawNow();
  { const Target* c = menuTarget(MI_FRIENDS); bool onTile = false;
    for (auto& t : sim::texts) if (t.t == "3" && std::string(t.font) == "Font0" && t.ix0 > c->x + c->w - 20 && t.ix1 < c->x + c->w && t.iy0 >= c->y && t.iy1 < c->y + 20) onTile = true;
    CHECK(unreadCount(nullptr) == 3 && onTile, "three unread messages: a 3 on the corner of the Friends tile");
    CHECK(drew("Friends") && !drew("Friends 3"), "the count is a badge, not part of the name");
    CHECK(roundFaults(true).total() == 0, "still inside the rules"); }
  dumpFrame("v118_menu_unread");
  // the settings, behind the cog
  CHECK(menuPick(MI_COG), "(the cog)"); drawNow();
  CHECK(ui == UI_MENU && menuPage == 1, "the cog opens the settings");
  CHECK(drew("Settings") && drew("Sound") && drew("Setup") && drew("Back") && drew("Off"), "Sound (off, as it ships), Setup and Back");
  CHECK(!drew("Snack") && targetN == 3, "three things to tap there, and no tiles");
  CHECK(roundFaults(true).total() == 0, "the settings keep to the same rules");
  dumpFrame("v118_settings");
  ui = UI_WORLD;
}
static void t_v118_menu_does() {
  relayOn();
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  auto open = [] { ui = UI_WORLD; labelUntil = 0; run(300); holdAt(120, 60, 1100); };
  open(); needFood = 50; menuPick(MI_SNACK);
  CHECK(ui == UI_WORLD && treat.on, "Snack drops a cookie and closes the menu");
  run(9000);
  open(); needFood = 100; treat.on = false; menuPick(MI_SNACK); drawNow();
  CHECK(ui == UI_WORLD && !treat.on && drew("Not hungry"), "full: no cookie, and it says so");
  open(); menuPick(MI_PLAY); run(300);
  CHECK(gameOn && ui == UI_WORLD, "Play starts the hop game");
  key('g'); run(300);
  open(); menuPick(MI_FRIENDS); run(200);
  CHECK(ui == UI_FRIENDS, "Friends opens Friends");
  open(); menuPick(MI_STYLE); run(200);
  CHECK(ui == UI_LOOK, "Style opens the Character screen");
  // behind the cog
  open(); menuPick(MI_COG);
  CHECK(ui == UI_MENU && menuPage == 1, "the cog: the settings");
  bool s0 = soundOn; menuPick(MI_SOUND);
  CHECK(soundOn != s0 && ui == UI_MENU && menuPage == 1 && sim::nvs["sound"] == (soundOn ? "1" : "0"), "Sound flips, is saved, and the settings stay open");
  drawNow(); CHECK(drew(soundOn ? "On" : "Off"), "and the switch shows it");
  menuPick(MI_SOUND);
  CHECK(soundOn == s0 && sim::nvs["sound"] == (soundOn ? "1" : "0"), "and flips back");
  CHECK(!menuPick(MI_SNACK), "(no tiles on the settings page)");
  menuPick(MI_BACK);
  CHECK(ui == UI_MENU && menuPage == 0, "Back returns to the tiles");
  menuPick(MI_COG);
  { const Target* t = menuTarget(MI_SETUP); menuTap(t->x + t->w / 2.0f, t->y + t->h / 2.0f, millis());
    CHECK(wantPortal && ui == UI_WORLD, "Setup closes the menu and asks for the setup page");
    wantPortal = false; }
  // where a finger lands
  open(); tap(16, 120);
  CHECK(ui == UI_WORLD && !treat.on && !gameOn, "a tap beside everything closes the menu and does nothing else");
  open(); needFood = 50; treat.on = false; tap(118, 75);
  CHECK(treat.on, "a tap in the gap, nearer Snack, is Snack");
  run(9000);
  open(); tap(122, 75); run(300);
  CHECK(gameOn, "a tap in the gap, nearer Play, is Play");
  key('g'); run(300);
  open(); tap(120, 180);
  CHECK(ui == UI_MENU && menuPage == 1, "a tap just above the cog is the cog");
  // it closes by itself, and always opens at the tiles
  run(19000);
  CHECK(ui == UI_MENU, "the settings are still open 19 seconds after the last tap");
  run(2500);
  CHECK(ui == UI_WORLD, "and closed by 21.5");
  holdAt(120, 60, 1100);
  CHECK(ui == UI_MENU && menuPage == 0, "opened again, it starts at the tiles");
  menuPick(MI_COG); pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR goes home from the settings");
  pwrPress(150);
  CHECK(ui == UI_MENU && menuPage == 0, "and PWR opens the menu at the tiles");
  swipe(60, 120, 180, 120, 150);
  CHECK(ui == UI_MENU && menuPage == 0, "a sideways swipe turns no page now (there is one)");
  menuPick(MI_COG); swipe(180, 120, 60, 120, 150);
  CHECK(ui == UI_MENU && menuPage == 1, "nor on the settings");
  swipe(120, 80, 120, 170, 150);
  CHECK(ui == UI_WORLD, "a swipe down closes it");
  // a label that was showing does not sit on top of the menu
  run(500); showLabelFor("12:30", 8000); drawNow();
  CHECK(drew("12:30"), "(a label in the world)");
  holdAt(120, 60, 1100); drawNow();
  CHECK(ui == UI_MENU && !drew("12:30"), "the menu opens clean: no label over the tiles");
  menuPick(MI_COG); drawNow();
  CHECK(!drew("12:30"), "nor over the settings");
  ui = UI_WORLD;
}

// ---------- v0.11.9: the status card as a character profile ----------
static uint16_t px565(Col c) { uint16_t v = c565(c); return (uint16_t)((v >> 8) | (v << 8)); }   // a color as the canvas stores it
static uint16_t pxAt(int x, int y) { return cbuf[y * 240 + x]; }
static void cardOpen(int page = 0) { ui = UI_WORLD; labelUntil = 0; openStatus(millis()); statusPage = page; uiUntil = millis() + 600000UL; drawNow(); }
static void t_v119_profile() {
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  petName = "Biscuit"; ownerName = "Sam"; level = 3; xpF = 62; needFood = 100; needFun = 60; needLove = 20; bestScore = 12;
  swipe(120, 150, 120, 80, 200); drawNow();
  CHECK(ui == UI_STATUS && statusPage == 0, "swipe up: the card, on its first page");
  CHECK(drew("Biscuit the kitten") && drew("Lv 3") && drew("Lv 4: Crown + art"), "its name, its level, and what the next level brings");
  { char like[40]; snprintf(like, sizeof(like), "%s, loves %s", pepWord(), favWord()); CHECK(drew(like), "and what it is like"); }
  { char batt[20]; batteryText(batt, sizeof(batt));
    CHECK(!drew(batt) && !drew("attery") && !drew("USB") && !drew("Version") && !drew("Unit ") && !drew("%"), "nothing about the toy on this page"); }
  CHECK(roundFaults(true).total() == 0 && targetN == 1, "by the round-screen rules: all text inside 83%, and the card as the one thing to tap");
  CHECK(pxAt(120, 16) == px565(C_CREAM) && pxAt(120, 224) == px565(C_CREAM) && pxAt(16, 120) == px565(C_CREAM), "a round card that fills the glass");
  CHECK(pxAt(120, 11) != px565(C_CREAM) && pxAt(11, 120) != px565(C_CREAM) && pxAt(228, 120) != px565(C_CREAM) && CARD_R < ROUND_R * SAFE_CONTENT, "and stays inside 90% of the radius");
  { int creature = 0;                                         // the portrait: something other than its backdrop, inside the round window
    for (int y = 24; y <= 80; y++) for (int x = 92; x <= 148; x++) if (hypotf(x - 120, y - 52) < 28 && pxAt(x, y) != px565(C_STAGE)) creature++;
    CHECK(creature > 250 && pxAt(120, 20) == px565(C_HONEY), "its portrait in a round window with a honey rim"); }
  CHECK(pxAt(80, 147) == px565(C_HONEY) && pxAt(80, 162) == px565(C_MINT) && pxAt(80, 177) == px565(C_BERRY), "a bar for each need, each in its own color: honey, mint, berry");
  CHECK(pxAt(190, 147) == px565(C_HONEY) && pxAt(190, 162) != px565(C_MINT) && pxAt(120, 177) != px565(C_BERRY) && pxAt(90, 177) == px565(C_BERRY), "as full as the need: food full, fun 60, love 20");
  { int x0 = 0; for (auto& t : sim::texts) if (t.t == "Lv 3") x0 = t.ix1 + 8;     // the level bar: 62 XP is halfway from 35 to 90
    CHECK(x0 && pxAt(x0 + 6, 130) == px565(C_STAGE) && pxAt((x0 + 196) / 2 - 8, 130) == px565(C_STAGE) && pxAt((x0 + 196) / 2 + 8, 130) != px565(C_STAGE) && pxAt(190, 130) != px565(C_STAGE), "the level bar is half full halfway to the next level"); }
  dumpFrame("v119_profile");
  // Every level's reward line, every creature and hat, every need from empty to full: all inside the rules
  { int bad = 0;
    for (int lv = 1; lv <= 20; lv++) { level = lv; xpF = LEVEL_XP[lv - 1] + 1; cardOpen(); if (roundFaults(true).total()) bad++; if (lv < 20 && !drew("Lv ")) bad++; }
    CHECK(bad == 0, "levels 1 to 20: the level and the next reward always fit");
    level = 20; xpF = 1950; bestScore = 12; cardOpen();
    CHECK(drew("Lv 20") && drew("Best hop score 12") && !drew("Lv 21") && pxAt(190, 130) == px565(C_STAGE), "at level 20: a full bar, and the best hop score where the reward would be");
    bad = 0; level = 6;
    for (int k = 0; k < PK_COUNT; k++) for (int h = 0; h < 2; h++) for (float n : { 0.0f, 3.0f, 50.0f, 100.0f }) { setPet(k); noHat = h == 0; hatSel = HAT_CROWN; needFood = needFun = needLove = n; cardOpen(); if (roundFaults().total()) bad++; }
    CHECK(bad == 0 && ui == UI_STATUS, "every creature, hat or no hat, needs from empty to full"); }
  // Names, long and short (the same rule as before: the first form that fits)
  { auto named = [&](const char* pn, const char* owner, int kind) { petName = pn; ownerName = owner; setPet(kind); cardOpen(); return roundFaults(true).total() == 0; };
    CHECK(named("Biscuit", "Sam", 3) && drew("Biscuit the kitten"), "\"Biscuit the kitten\"");
    CHECK(named("Mister Fluff", "Sam", 1) && drew("Mister Fluff") && !drew("the sasquatch"), "a long name on a long creature: the name alone");
    CHECK(named("", "Sam", 1) && drew("Sam's sasquatch"), "not named: whose it is");
    CHECK(named("", "Christopher Robi", 1) && drew("Your sasquatch"), "an owner's name too long: \"Your sasquatch\"");
    CHECK(named("WWWWWWWWWWWW", "", 1) && drew("WWWWWWWWWWWW"), "twelve wide letters still fit inside the text circle");
    CHECK(named("Biscuit 3", "Sam", 3) && drew("Biscuit 3 the kitten"), "a nine-letter name still gets \"the kitten\": the round card is wider here than the old one");
    bool bold = true;
    for (const char* n : { "Biscuit", "Mister Fluff", "Biscuit 3", "Bo" }) { named(n, "Sam", 1); for (auto& t : sim::texts) if (t.t.rfind(n, 0) == 0 && std::string(t.font) != "FreeSansBold9pt7b") bold = false; }
    CHECK(bold, "and ordinary names are in bold, whichever form fits"); }
  // Page 2: the toy
  petName = "Biscuit"; ownerName = "Sam"; setPet(3); level = 3; xpF = 62; batPresent = true; charging = false; runMin = 187; bestScore = 12;
  cardOpen(1);
  CHECK(drew("together") && drew("On battery") && drew("3h 07m") && drew("Best hop score 12") && drew("Level 3   62/90 XP") && drew("Version " FW_VERSION) && drew(unitId), "page 2: days together, battery time, best score, XP in numbers, version, unit ID");
  CHECK(!drew("Biscuit") && !drew("loves"), "and nothing of page 1");
  CHECK(roundFaults(true).total() == 0, "page 2 keeps to the rules");
  dumpFrame("v119_page2");
  { int bad = 0;                                              // big numbers everywhere
    runMin = 5999; lastRunMin = 5999; bestScore = 9999; level = 19; xpF = 1899;
    for (int c = 0; c < 2; c++) { charging = c; cardOpen(1); if (roundFaults(true).total()) bad++; }
    sim::epochAtBoot += 400 * 86400LL; run(1000); cardOpen(1);
    if (roundFaults(true).total() || !drew("together")) bad++;
    CHECK(bad == 0, "long battery times, a four-digit score, day 400: still inside"); }
  ui = UI_WORLD;
}
static void t_v119_taps() {
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  auto open = [] { ui = UI_WORLD; labelUntil = 0; run(300); swipe(120, 150, 120, 80, 200); };
  open(); tap(120, 120);
  CHECK(ui == UI_STATUS && statusPage == 1, "a tap on the card: page 2");
  tap(120, 120);
  CHECK(ui == UI_WORLD, "a tap on page 2 closes it");
  open(); tap(30, 120);
  CHECK(ui == UI_STATUS && statusPage == 1, "the card is round: a tap near its edge is still on it");
  open(); tap(5, 120);
  CHECK(ui == UI_WORLD, "a tap on the rim beside it closes it");
  open(); swipe(160, 120, 80, 120, 150);
  CHECK(ui == UI_STATUS && statusPage == 1, "a sideways swipe turns to page 2");
  swipe(80, 120, 160, 120, 150);
  CHECK(ui == UI_STATUS && statusPage == 0, "and back");
  swipe(120, 80, 120, 160, 200);
  CHECK(ui == UI_WORLD, "a swipe down closes it");
  open(); pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR closes it");
  open(); tap(120, 120); run(300); ui = UI_WORLD; run(300); open();
  CHECK(ui == UI_STATUS && statusPage == 0, "it always opens on page 1");
  run(13000); CHECK(ui == UI_STATUS, "still open after 13 seconds");
  run(3000); CHECK(ui == UI_WORLD, "closed by itself by 16");
  // no label sits on top of it
  showLabelFor("12:30", 8000); drawNow();
  CHECK(drew("12:30"), "(a label in the world)");
  swipe(120, 150, 120, 80, 200); drawNow();
  CHECK(ui == UI_STATUS && !drew("12:30"), "the card opens clean: no label on top of it");
  ui = UI_WORLD;
}

// ---------- v0.11.10: the Character screen: swatches and a wardrobe ----------
static const Target* lookTarget(int id) { lookLayout(); for (int i = 0; i < targetN; i++) if (targets[i].id == id) return &targets[i]; return nullptr; }
static void t_v1110_look() {
  bootLive(12); run(4000);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  level = 3; petPal = 0; noHat = false; hatSel = HAT_NONE;
  holdAt(120, 60, 1100); menuPick(MI_STYLE); run(200); uiUntil = millis() + 600000UL; drawNow();
  CHECK(ui == UI_LOOK && lookTab == 0, "Style on the menu opens the Character screen, on its colors");
  CHECK(targetN == 8 && lookCells() == 6, "first week: five swatches, the creature cell, the tab button and OK");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: everything tapped is 44 pixels or more and inside 90%, all text inside 83%, nothing overlaps");
  // real swatches: each cell shows that combo's own colors, and the one in use has the honey rim
  { int right = 0, rims = 0;
    for (int i = 0; i < PAL_COUNT; i++) { const Target* t = lookTarget(LK_CELL + i); int cx = t->x + 20, cy = t->y + 20;   // (20, 20: inside the big dot)
      if (lookCellLockLevel(i) == 0 && pxAt(cx, cy) == px565(PALS[petKind][i].a) && pxAt(t->x + 30, t->y + 30) == px565(PALS[petKind][i].b)) right++;
      if (pxAt(t->x + 22, t->y + 1) == px565(C_HONEY)) rims++; }
    CHECK(right == PAL_FREE, "the four free combos are swatches in their own two colors");
    CHECK(rims == 1 && pxAt(lookTarget(LK_CELL + petPal)->x + 22, lookTarget(LK_CELL + petPal)->y + 1) == px565(C_HONEY), "the one it wears has the honey rim, and only that one"); }
  CHECK(drew("Lv 8") && lookCellLockLevel(4) == LV_SPARKLE, "Sparkle is greyed, with the level that unlocks it");
  { const Target* t = lookTarget(LK_CELL + 4); bool grey = pxAt(t->x + 4, t->y + 22) != px565(C_CREAM) && pxAt(t->x + 4, t->y + 22) != px565(C_HONEY);
    CHECK(grey, "(greyed: its cell is not cream)"); }
  dumpFrame("v1110_colors_week1");
  lookPick(LK_CELL + 2); drawNow();
  CHECK(petPal == 2 && sim::nvs["pal"] == "2", "a tap on a swatch: that combo, saved");
  CHECK(pxAt(lookTarget(LK_CELL + 2)->x + 22, lookTarget(LK_CELL + 2)->y + 1) == px565(C_HONEY) && pxAt(lookTarget(LK_CELL + 0)->x + 22, lookTarget(LK_CELL + 0)->y + 1) != px565(C_HONEY), "and the rim moves to it");
  lookPick(LK_CELL + 4);
  CHECK(petPal == 2, "a tap on greyed Sparkle does nothing");
  { int k0 = petKind; lookPick(LK_CELL + 5);
    CHECK(petKind == (k0 + 1) % PK_COUNT && sim::nvs["pet"] == std::to_string(petKind), "the sixth cell turns it into the next creature, saved");
    drawNow(); CHECK(roundFaults(true).total() == 0, "(and the screen still keeps to the rules)"); setPet(3); }
  // the wardrobe
  lookPick(LK_TAB); drawNow();
  CHECK(lookTab == 1 && ui == UI_LOOK && lookCells() == 6, "the tab button: the wardrobe, six cells");
  CHECK(roundFaults(true).total() == 0, "the wardrobe keeps to the rules");
  CHECK(lookCellLockLevel(0) == 0 && lookCellLockLevel(1) == 0 && lookCellLockLevel(2) == 0 && lookCellLockLevel(3) == 0 && lookCellLockLevel(4) == 4 && lookCellLockLevel(5) == 5, "at level 3: No hat, Holidays, the flower and the party hat are open; the crown waits for level 4, the spinner for 5");
  CHECK(drew("Lv 4") && drew("Lv 5") && !drew("Lv 2") && !drew("Lv 3"), "the two not earned yet say so, greyed");
  dumpFrame("v1110_hats_lv3");
  lookPick(LK_CELL + 3);
  CHECK(hatSel == HAT_PARTY && !noHat && sim::nvs["hat"] == std::to_string(HAT_PARTY) && hatNow() == HAT_PARTY, "a tap on the party hat: it wears it, saved");
  lookPick(LK_CELL + 4);
  CHECK(hatSel == HAT_PARTY, "a tap on the greyed crown does nothing");
  lookPick(LK_CELL + 0);
  CHECK(noHat && sim::nvs["nohat"] == "1" && hatNow() == HAT_NONE, "No hat: none, saved");
  lookPick(LK_CELL + 1);
  CHECK(!noHat && hatSel == HAT_NONE, "Holidays: the hat of the day, when there is one");
  level = 5; drawNow();
  CHECK(!drew("Lv 4") && !drew("Lv 5") && lookCellLockLevel(5) == 0, "at level 5 nothing in the wardrobe is greyed");
  lookPick(LK_CELL + 5);
  CHECK(hatSel == HAT_SPINNER, "and the spinner can be worn");
  dumpFrame("v1110_hats_lv5");
  lookPick(LK_TAB);
  CHECK(lookTab == 0, "the tab button again: back to the colors");
  // every creature, every combo, every hat, both tabs: inside the rules
  { int bad = 0;
    for (int k = 0; k < PK_COUNT; k++) for (int tab = 0; tab < 2; tab++) for (int lv : { 1, 4, 8 }) for (int pick = 0; pick < 5; pick++) {
      setPet(k); lookTab = tab; level = lv; petPal = (uint8_t)pick; noHat = pick == 0; hatSel = (uint8_t)(pick % HAT_COUNT); uiUntil = millis() + 600000UL; drawNow();
      if (roundFaults(true).total()) bad++;
    }
    CHECK(bad == 0 && ui == UI_LOOK, "every creature, level and choice on both tabs"); }
  setPet(3); level = 3; lookTab = 0;
  // taps beside everything do nothing; OK, PWR and a swipe down leave
  { uint8_t p0 = petPal; int k0 = petKind; lookTap(120, 40, millis()); lookTap(20, 120, millis()); lookTap(200, 190, millis());
    CHECK(ui == UI_LOOK && petPal == p0 && petKind == k0, "a tap on the preview or beside the cells and the buttons changes nothing");   // (straight under OK is OK's since v0.11.17: its own checks)
  }
  lookPick(LK_OK);
  CHECK(ui == UI_WORLD, "OK closes it");
  holdAt(120, 60, 1100); menuPick(MI_STYLE); lookPick(LK_TAB); pwrPress(150);
  CHECK(ui == UI_WORLD, "PWR goes home");
  holdAt(120, 60, 1100); menuPick(MI_STYLE);
  CHECK(ui == UI_LOOK && lookTab == 0, "opened again, it starts at the colors");
  ui = UI_WORLD;
}
// After the first week the colors tab has no creature cell: five swatches, two of them centred under three
static void t_v1110_look_settled() {
  bootLive(12); run(4000);
  setPet(3); sim::epochAtBoot += 9 * 86400LL; run(1000);
  level = 8; lookOpen();
  CHECK(kindLocked() && lookCells() == PAL_COUNT && targetN == PAL_COUNT + 2, "settled: five swatches, the tab button and OK");
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  { const Target* a = lookTarget(LK_CELL + 3); const Target* b = lookTarget(LK_CELL + 4);
    CHECK(a && b && a->y == b->y && (a->x + b->x + b->w) == 240 - 1 + 1, "the two in the second row sit in the middle"); }
  CHECK(!drew("Lv 8") && lookCellLockLevel(4) == 0, "at level 8 Sparkle is a swatch like the rest");
  lookPick(LK_CELL + 4);
  CHECK(petPal == 4, "and can be picked");
  dumpFrame("v1110_colors_settled");
  ui = UI_WORLD;
}

// ---------- v0.11.11: Friends is a mailbox ----------
static const Target* friendsTargetT(int id) { friendsLayout(ui); for (int i = 0; i < targetN; i++) if (targets[i].id == id) return &targets[i]; return nullptr; }
static void friendsShow(UiMode m) { ui = m; uiUntil = millis() + 600000UL; labelUntil = 0; drawNow(); }
static const Col MAIL_BG = { 30, 34, 60 };
static bool isBold(const sim::Drawn& d) { return std::string(d.font) == "FreeSansBold9pt7b"; }
// What is written on the top line of a Friends screen: in the name pill of a friend's page, or over the mail or the things to send
static const sim::Drawn* topText() {
  int y0 = ui == UI_FRIENDS ? 90 : 34, y1 = ui == UI_FRIENDS ? 114 : 54;
  for (auto& d : sim::texts) if (d.ix1 >= d.ix0 && d.iy0 >= y0 && d.iy1 <= y1) return &d;
  return nullptr;
}
// The cards of mail on the screen, top to bottom, read back from what was drawn
struct MailCard { std::string label, right; int y = 0; bool mine = false, bold = false; };
static std::vector<MailCard> mailCards() {
  std::vector<MailCard> v;
  for (auto& d : sim::texts) {
    bool isLabel = false;
    for (int k = 0; k < MK_COUNT; k++) if (d.t == MSG_LABEL[k]) isLabel = true;
    if (!isLabel || d.iy0 < MAIL_CARD_Y0 || d.iy1 >= MAIL_CARD_Y0 + 4 * MAIL_CARD_STEP) continue;
    int y = MAIL_CARD_Y0 + ((d.iy0 + d.iy1) / 2 - MAIL_CARD_Y0) / MAIL_CARD_STEP * MAIL_CARD_STEP;
    bool have = false;
    for (auto& c : v) if (c.y == y) have = true;
    if (have) continue;
    MailCard c; c.label = d.t; c.y = y; c.bold = isBold(d);
    c.mine = pxAt(200, y + MAIL_CARD_H / 2) != px565(MAIL_BG);   // ours reach further right
    for (auto& e : sim::texts) if (e.iy0 >= y && e.iy1 < y + MAIL_CARD_H && e.ix0 > d.ix1) c.right = e.t;
    v.push_back(c);
  }
  std::sort(v.begin(), v.end(), [](const MailCard& a, const MailCard& b) { return a.y < b.y; });
  return v;
}
static int pixelsOf(Col c, int x0, int y0, int x1, int y1) { int n = 0; for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (pxAt(x, y) == px565(c)) n++; return n; }
static void friendsBoot(int lv) {
  relayOn();
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  level = (uint8_t)lv; friendNoteUntil = 0;
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); friendNoteUntil = 0; friendsShow(UI_FRIENDS);
}
// Messages come in and have played (so the world is quiet again), still unread
static void mailArrives(std::initializer_list<const char*> lines) {
  int want = unreadCount(nullptr) + (int)lines.size();
  ui = UI_WORLD; run(200);
  for (auto l : lines) g_relay.waiting.push_back(l);
  for (int i = 0; i < 3000 && unreadCount(nullptr) < want; i++) { lastMotionAt = millis(); run(100); }
  run(9000); ui = UI_WORLD; labelUntil = 0; unsay();
}

// More messages waiting at the relay than one answer carries. The firmware reads six "w" lines from an answer
// (MAX_INBOX) and ignores any more, so the relay hands over six at a time and keeps the rest (Dec 21, 2026; before
// that it sent up to 20 and deleted them all, and whatever came after the sixth was lost).
static void t_more_than_six_waiting() {
  friendsBoot(1);
  ui = UI_WORLD; run(200);
  CHECK(MAX_INBOX == 6, "the firmware takes six messages from one answer (if this changes, so must MAX_DELIVER in the relay)");
  int log0 = msgLogN, unread0 = unreadCount(nullptr);
  g_relay.gave.clear();
  for (int i = 0; i < 10; i++) { char l[32]; snprintf(l, sizeof(l), "w BBBBBB %d %d", i % 6, 100 - i); g_relay.waiting.push_back(l); }   // (kinds 0 to 5: no songs)
  for (int i = 0; i < 3000 && msgLogN - log0 < 10; i++) { lastMotionAt = millis(); run(100); }
  CHECK(msgLogN - log0 == 10, "ten waiting: all ten reach the mail");
  CHECK(g_relay.waiting.empty() && g_relay.gave.size() == 2 && g_relay.gave[0] == 6 && g_relay.gave[1] == 4, "in two visits: six, then the other four");
  { bool inOrder = msgLogN - log0 == 10;
    for (int i = 0; inOrder && i < 10; i++) inOrder = msgLog[log0 + i].kind == i % 6 && strcmp(msgLog[log0 + i].who, "BBBBBB") == 0 && !(msgLog[log0 + i].flags & MSG_MINE);
    CHECK(inOrder, "each once, in the order they were sent"); }
  CHECK(unreadCount(nullptr) - unread0 == 10, "and all ten count as unread until they are looked at");
  // twenty-five: five visits, none lost
  run(20000); ui = UI_WORLD; unsay();
  log0 = msgLogN; g_relay.gave.clear();
  for (int i = 0; i < 25; i++) { char l[32]; snprintf(l, sizeof(l), "w %s %d %d", i % 2 ? "CCCCCC" : "BBBBBB", i % 6, 300 - i); g_relay.waiting.push_back(l); }
  for (int i = 0; i < 6000 && msgLogN - log0 < 25; i++) { lastMotionAt = millis(); run(100); }
  CHECK(msgLogN - log0 == 25 && g_relay.waiting.empty(), "twenty-five waiting: all twenty-five reach the mail");
  CHECK(g_relay.gave.size() == 5 && g_relay.gave[0] == 6 && g_relay.gave[3] == 6 && g_relay.gave[4] == 1, "six at a time over five visits");
  { bool inOrder = msgLogN - log0 == 25;
    for (int i = 0; inOrder && i < 25; i++) inOrder = msgLog[log0 + i].kind == i % 6 && strcmp(msgLog[log0 + i].who, i % 2 ? "CCCCCC" : "BBBBBB") == 0;
    CHECK(inOrder, "in the order they were sent, from both friends"); }
  // What went wrong before, kept as a record of why the relay sends six: ten in one answer, and only six are kept
  run(20000); ui = UI_WORLD; unsay();
  log0 = msgLogN; g_relay.gave.clear(); g_relay.perAnswer = 0;
  for (int i = 0; i < 10; i++) { char l[32]; snprintf(l, sizeof(l), "w BBBBBB %d %d", i % 6, 100 - i); g_relay.waiting.push_back(l); }
  for (int i = 0; i < 1500 && !g_relay.waiting.empty(); i++) { lastMotionAt = millis(); run(100); }
  run(90000);
  CHECK(g_relay.gave.size() == 1 && g_relay.gave[0] == 10 && msgLogN - log0 == 6, "(a relay that puts ten in one answer: the firmware keeps the first six and the other four are gone)");
  g_relay.perAnswer = 6;
}

// A friend's page
static void t_v1111_page() {
  friendsBoot(1);
  CHECK(ui == UI_FRIENDS && friendN == 2 && targetN == 5, "a friend's page: the two arrows, Mail, Send and OK");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: all text inside 83%, everything tapped at least 44 pixels and inside 90%, nothing overlapping");
  CHECK(drew("Sam's kitten") && drew("Mail") && drew("Send") && drew("OK") && !drew("Chat"), "whose it is, Mail (it was Chat), Send and OK");
  { const Target* m = friendsTargetT(FR_MAIL); const Target* sd = friendsTargetT(FR_SEND); const Target* ok = friendsTargetT(FR_OK); const Target* a = friendsTargetT(FR_PREV); const Target* b = friendsTargetT(FR_NEXT);
    CHECK(m && sd && ok && a && b && m->y == sd->y && m->w == 88 && sd->w == 88 && m->h == TARGET_MIN && m->x + m->w < sd->x && ok->y >= m->y + m->h, "Mail and Send side by side, 88 by 44 pixels each (15 by 7.6 mm on the glass), OK under them");
    CHECK(a && b && a->x < 70 && b->x > 170 && a->y == b->y && a->w == TARGET_MIN && a->h == TARGET_MIN, "the arrows at either end of the name take a fingertip each");
    bool allBold = true;
    for (auto& t : sim::texts) if (!isBold(t)) allBold = false;
    CHECK(allBold, "everything written on it is in the bold body font");
    const sim::Drawn* n = topText();
    CHECK(n && n->t == "Sam's kitten" && n->ix0 > 50 && n->ix1 < 190, "the name sits between the arrows");
    CHECK(n && m && n->iy1 < m->y - 4 && n->iy0 > 84, "in its pill, clear of the buttons under it"); }
  CHECK(pxAt(120, 60) != px565(MAIL_BG) && pixelsOf(MAIL_BG, 100, 30, 140, 72) < 41 * 43 - 300, "their creature stands above its name");
  dumpFrame("v1111_friends");
  // what each thing does
  friendsPick(FR_NEXT); CHECK(friendSel == 1, "the right arrow: the next friend");
  friendsPick(FR_NEXT); CHECK(friendSel == 0, "again: round to the first");
  friendsPick(FR_PREV); CHECK(friendSel == 1, "the left arrow: round the other way");
  friendsPick(FR_PREV); CHECK(friendSel == 0, "and back");
  swipe(150, 118, 80, 118, 150); CHECK(friendSel == 1, "a sideways swipe still turns to the next friend");
  friendSel = 0;
  friendsPick(FR_MAIL); CHECK(ui == UI_THREAD, "Mail opens the mail with that friend");
  friendsPick(FR_BACK); CHECK(ui == UI_FRIENDS, "the arrow there comes back");
  friendsPick(FR_SEND); CHECK(ui == UI_SEND, "Send opens the things to send");
  friendsPick(FR_BACK); CHECK(ui == UI_THREAD, "the arrow there goes to the mail (as Back did)");
  friendsPick(FR_BACK);
  { int sel = friendSel; friendsTap(120, 50, millis()); friendsTap(10, 120, millis()); friendsTap(190, 205, millis());
    CHECK(ui == UI_FRIENDS && friendSel == sel, "a tap on the creature or beside everything does nothing");   // (straight under OK is OK's since v0.11.17: its own checks)
  }
  { const Target* m = friendsTargetT(FR_MAIL); const Target* sd = friendsTargetT(FR_SEND);
    friendsTap(m->x + m->w + 2, m->y + 20, millis()); CHECK(ui == UI_THREAD, "a tap in the gap, nearer Mail, is Mail");
    friendsShow(UI_FRIENDS); friendsTap(sd->x - 2, sd->y + 20, millis()); CHECK(ui == UI_SEND, "nearer Send, Send"); }
  friendsShow(UI_FRIENDS);
  friendsPick(FR_OK); CHECK(ui == UI_WORLD, "OK closes it");
  // one friend only: no arrows, and more room for the name
  friendsShow(UI_FRIENDS);
  { int n0 = friendN; friendN = 1; drawNow();
    CHECK(targetN == 3 && !friendsTargetT(FR_PREV) && !friendsTargetT(FR_NEXT) && roundFaults(true).total() == 0, "with one friend there are no arrows");
    dumpFrame("v1111_friends_one");
    friendN = 0; drawNow();
    CHECK(targetN == 1 && friendsTargetT(FR_OK) && drew("No friends here yet.") && roundFaults(true).total() == 0, "nobody yet: it says so, and only OK can be tapped");
    friendN = n0; }
  { const char* url0 = relayUrl; relayUrl = ""; drawNow();
    CHECK(targetN == 1 && drew("Coming soon!") && roundFaults(true).total() == 0, "no relay: Coming soon!, and only OK");
    relayUrl = url0; }
  // names of every length, on all three screens
  { Friend keep = friends[0]; int bad = 0, nameless = 0;
    struct N { const char* name; const char* pname; };
    for (N n : { N{ "Sam", "" }, N{ "Juniper", "" }, N{ "Juniper", "Biscuit" }, N{ "Jo", "Mr Whiskers" }, N{ "Christopher Robi", "Biscuit Three" }, N{ "", "" }, N{ "", "Biscuit Three" }, N{ "WWWWWWWWWWWWWWWW", "WWWWWWWWWWWW" }, N{ "iiiiiiiiiiiiiiii", "llllllllllll" } })
      for (int many = 0; many < 2; many++) for (UiMode m : { UI_FRIENDS, UI_THREAD, UI_SEND }) {
        strlcpy(friends[0].name, n.name, sizeof(friends[0].name)); strlcpy(friends[0].pname, n.pname, sizeof(friends[0].pname));
        int n0 = friendN; if (!many) friendN = 1;
        friendSel = 0; friendNoteUntil = 0; friendsShow(m);
        char who[28], shortName[17]; friendLabel("BBBBBB", who, sizeof(who)); friendShort("BBBBBB", shortName, sizeof(shortName));
        const sim::Drawn* t = topText();
        if (roundFaults(true).total()) { bad++; printf("        (\"%s\" / \"%s\", screen %d)\n", n.name, n.pname, (int)m); }
        if (!t || (m != UI_SEND && t->t != who && t->t != shortName) || (m == UI_SEND && t->t != std::string("Send to ") + shortName && t->t != "Send")) { nameless++; printf("        (\"%s\" / \"%s\", screen %d: top line \"%s\")\n", n.name, n.pname, (int)m, t ? t->t.c_str() : "nothing"); }
        if (m == UI_FRIENDS && many && t && (t->ix0 <= 48 || t->ix1 >= 192)) { bad++; printf("        (\"%s\": the name runs under an arrow)\n", t->t.c_str()); }
        friendN = n0;
      }
    CHECK(bad == 0, "names of every length, with one friend or several: all three screens stay inside the rules");
    CHECK(nameless == 0, "and the top line is always the whole name or its short form, never a cut one");
    // which form, in which letters
    strlcpy(friends[0].name, "Juniper", sizeof(friends[0].name)); strlcpy(friends[0].pname, "Biscuit", sizeof(friends[0].pname));
    friendsShow(UI_FRIENDS); { const sim::Drawn* t = topText(); CHECK(t && t->t == "Juniper's Biscuit" && std::string(t->font) == "Font2", "a long name on the page: whole, in the thinner letters (its own name is shown nowhere else)"); }
    dumpFrame("v1111_friends_long");
    friendsShow(UI_THREAD); { const sim::Drawn* t = topText(); CHECK(t && t->t == "Juniper" && isBold(*t), "over the mail: just whose it is, bold"); }
    friendsShow(UI_SEND); { const sim::Drawn* t = topText(); CHECK(t && t->t == "Send to Juniper" && std::string(t->font) == "Font2", "over the things to send: Send to Juniper, thinner"); }
    strlcpy(friends[0].name, "Christopher Robi", sizeof(friends[0].name));
    friendsShow(UI_SEND); { const sim::Drawn* t = topText(); CHECK(t && t->t == "Send" && isBold(*t), "and with the longest name of all, just Send"); }
    strlcpy(friends[0].name, "Juniper", sizeof(friends[0].name)); friends[0].pname[0] = 0;
    friendsShow(UI_FRIENDS); { const sim::Drawn* t = topText(); CHECK(t && t->t == "Juniper's kitten" && isBold(*t), "Juniper's kitten fits between the arrows in bold (it did not in v0.11.10)"); }
    friends[0] = keep; }
  // what it has to say goes on the top line of whichever screen is showing, and fits there
  { int bad = 0, shown = 0;
    for (const char* note : { "Sent!", "Sending...", "Slow down!", "The relay said no", "Not sent yet", "No WiFi yet", "Needs level 5" })
      for (UiMode m : { UI_FRIENDS, UI_THREAD, UI_SEND }) {
        friendNoteSet(note, 5000); friendsShow(m);
        const sim::Drawn* t = topText();
        if (t && t->t == note) shown++;
        if (roundFaults(true).total()) bad++;
      }
    CHECK(shown == 21 && bad == 0, "each of the seven things it can say, on each of the three screens: on the top line, inside 83%");
    friendNoteSet("Sent!", 5000); friendsShow(UI_THREAD);
    CHECK(drew("Sent!") && !drew("Sam's kitten"), "while it says something, that takes the title's place");
    dumpFrame("v1111_mail_note");
    run(5200); drawNow();
    CHECK(!drew("Sent!") && drew("Sam's kitten"), "and the title is back when it is done"); }
  ui = UI_WORLD;
}

// The mail with one friend
static void t_v1111_mail() {
  friendsBoot(5);
  friendsPick(FR_MAIL); friendNoteUntil = 0; friendsShow(UI_THREAD);
  CHECK(drew("Nothing yet.") && drew("Tap Send to say hi!") && targetN == 2 && mailCards().empty(), "no mail yet: it says so, with the way back and Send under it");
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  { const sim::Drawn* t = topText(); CHECK(t && t->t == "Sam's kitten" && isBold(*t), "titled with whose it is, in bold (and now inside 83%: it reached 87%)"); }
  { const Target* bk = friendsTargetT(FR_BACK); const Target* sd = friendsTargetT(FR_SEND);
    CHECK(bk && sd && bk->y == sd->y && bk->x + bk->w < sd->x && bk->w == TARGET_MIN && sd->w >= 60 && !drew("Back"), "the way back is an arrow of its own 44 pixels; Send beside it is wider");
    CHECK(pxAt(bk->x + 4, bk->y + 22) == px565(C_DUSK) && pixelsOf(C_INK, bk->x + 8, bk->y + 8, bk->x + 35, bk->y + 35) >= 40, "drawn as a grey pill with an arrow head"); }
  dumpFrame("v1111_mail_empty");
  // two come in from Sam, one from the other friend
  mailArrives({ "w BBBBBB 3 4000", "w BBBBBB 1 90", "w CCCCCC 0 30" });
  CHECK(unreadCount("BBBBBB") == 2 && unreadCount("CCCCCC") == 1, "(two from Sam and one from the axolotl, unread)");
  friendSel = 0; friendsShow(UI_FRIENDS);
  { const Target* m = friendsTargetT(FR_MAIL); bool badge = false;
    for (auto& t : sim::texts) if (t.t == "2" && std::string(t.font) == "Font0" && t.ix0 > m->x + m->w - 14 && t.ix1 < m->x + m->w + 4 && t.iy0 >= m->y - 4 && t.iy1 < m->y + 14) badge = true;
    CHECK(badge && pxAt(m->x + m->w - 5, m->y - 1) == px565(C_ALERT), "unread from this friend: a red 2 on the corner of Mail (theirs, not everyone's 3)");
    { float gap = 99;
      for (auto& t : sim::texts) if (t.t == "Mail") gap = std::min(gap, hypotf(std::max(0, (m->x + m->w - 5) - t.ix1), std::max(0, t.iy0 - (m->y + 5))) - 9);
      CHECK(gap >= 2 && gap < 99, "and the count stands clear of the word (2 pixels or more)"); }
    CHECK(pxAt(207, 92) == px565(C_ALERT) && pxAt(33, 92) != px565(C_ALERT), "and a dot on the arrow towards the other friend, who has one waiting too");
    CHECK(roundFaults(true).total() == 0, "still inside the rules"); }
  dumpFrame("v1111_friends_unread");
  friendsPick(FR_NEXT); drawNow();
  { bool badge = false;
    for (auto& t : sim::texts) if (t.t == "1" && std::string(t.font) == "Font0") badge = true;
    CHECK(badge && pxAt(33, 92) == px565(C_ALERT) && pxAt(207, 92) != px565(C_ALERT), "on the axolotl's page: a 1, and the dot is on the arrow back towards Sam"); }
  friendsPick(FR_PREV);
  friendsPick(FR_MAIL); run(200); friendNoteUntil = 0; friendsShow(UI_THREAD);
  CHECK(unreadCount("BBBBBB") == 0 && unreadCount("CCCCCC") == 1, "opening the mail reads that friend's, and nobody else's");
  { auto c = mailCards();
    CHECK(c.size() == 2 && c[0].label == "Flowers" && c[1].label == "Love" && !c[0].mine && !c[1].mine, "two cards, oldest first: Flowers, then Love, both theirs");
    CHECK(c.size() == 2 && c[0].right == "1h" && c[1].right == "1m", "each says how long ago");
    CHECK(c.size() == 2 && c[0].bold && c[1].bold, "what was sent is written in bold");
    CHECK(c.size() == 2 && c[0].y == MAIL_CARD_Y0 + MAIL_CARD_STEP && c[1].y == MAIL_CARD_Y0 + 2 * MAIL_CARD_STEP, "a short thread sits at the bottom, newest last");
    if (c.size() == 2) {
      int mid = c[1].y + MAIL_CARD_H / 2;
      CHECK(pxAt(37, mid) == px565(C_CREAM) && pxAt(200, mid) == px565(MAIL_BG), "theirs are cream cards on the left");
      int heart = pixelsOf({ 236, 64, 100 }, 35, c[1].y, 75, c[1].y + MAIL_CARD_H - 1);
      printf("      the heart on a card covers %d pixels\n", heart);
      CHECK(heart >= 150, "with a big picture of what it was: the heart covers 150 pixels or more (about 50 in the old rows)");
    } }
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  dumpFrame("v1111_mail_two");
  // one of ours
  sendKind(MK_BALL);
  CHECK(ui == UI_THREAD && outboxN == 1, "something sent from the mail comes back to the mail");
  run(5000); friendNoteUntil = 0; drawNow();
  { auto c = mailCards();
    CHECK(c.size() == 3 && c[2].label == "Ball" && c[2].mine && c[2].right == "now" && c[0].y == MAIL_CARD_Y0, "ours is the third card, at the bottom, with its age");
    if (c.size() == 3) { int mid = c[2].y + MAIL_CARD_H / 2;
      CHECK(pxAt(200, mid) == px565({ 64, 86, 140 }) && pxAt(37, mid) == px565(MAIL_BG), "ours are blue cards on the right"); } }
  CHECK(roundFaults(true).total() == 0, "three cards: inside the rules");
  { bool apart = true; const sim::Drawn* t = topText(); const Target* bk = friendsTargetT(FR_BACK); auto c = mailCards();
    for (auto& k : c) if (!t || !bk || k.y <= t->iy1 + 2 || k.y + MAIL_CARD_H > bk->y - 2) apart = false;
    for (size_t i = 1; i < c.size(); i++) if (c[i].y < c[i - 1].y + MAIL_CARD_H + 2) apart = false;
    CHECK(apart && c.size() == 3, "the three cards sit between the title and the buttons, touching neither, nor each other"); }
  dumpFrame("v1111_mail_three");
  // waiting to go: no WiFi
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  sendKind(MK_HEART); drawNow();
  CHECK(drew("Sending...") && !drew("Sam's kitten"), "sending: it says so on the top line");
  run(25000); friendNoteUntil = 0; drawNow();
  CHECK(outboxN == 1 && (msgLog[msgLogN - 1].flags & MSG_PENDING), "(no WiFi: it waits)");
  { auto c = mailCards();
    CHECK(c.size() == 3 && c[0].label == "Love" && !c[0].mine && c[1].label == "Ball" && c[2].label == "Love" && c[2].mine, "three cards at a time, the newest three: their Love, our Ball, our Love");
    CHECK(c.size() == 3 && c[2].right == "..." && pxAt(200, c[2].y + MAIL_CARD_H / 2) == px565({ 48, 60, 100 }), "the one waiting to go: \"...\", on a darker card");
    CHECK(pxAt(120, 57) == px565({ 180, 186, 210 }) && pxAt(120, 167) != px565({ 180, 186, 210 }), "a small arrow over the cards: there is older mail above"); }
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  dumpFrame("v1111_mail_waiting");
  swipe(120, 80, 120, 160, 200); drawNow();
  { auto c = mailCards();
    CHECK(threadScroll == 1 && c.size() == 3 && c[0].label == "Flowers" && c[2].label == "Ball", "a swipe down: the older ones (as far as there are any)");
    CHECK(pxAt(120, 57) != px565({ 180, 186, 210 }) && pxAt(120, 167) == px565({ 180, 186, 210 }), "now the arrow is under the cards: newer mail below"); }
  dumpFrame("v1111_mail_older");
  swipe(120, 160, 120, 80, 200); drawNow();
  CHECK(threadScroll == 0 && mailCards().size() == 3 && mailCards()[2].right == "...", "a swipe up: back to the newest");
  // the relay says no
  sim::wifiInRange = true; g_relay.status = 403; g_relay.why = "wrong key";
  for (int i = 0; i < 1500 && !relayRefusedLogged; i++) { lastMotionAt = millis(); uiUntil = millis() + 600000UL; run(100); }
  drawNow();
  CHECK(relayRefusedLogged && outboxN == 1 && drew("The relay said no"), "the relay refuses it: it says so on the top line");
  { auto c = mailCards();
    CHECK(c.size() == 3 && c[2].right == "!" && pxAt(55 + 134 - 5, c[2].y + MAIL_CARD_H / 2) == px565(C_ALERT), "and its card has a red \"!\""); }
  CHECK(roundFaults(true).total() == 0, "inside the rules");
  dumpFrame("v1111_mail_refused");
  g_relay.status = 200;
  for (int i = 0; i < 1500 && outboxN; i++) { lastMotionAt = millis(); uiUntil = millis() + 600000UL; run(100); }
  friendNoteUntil = 0; drawNow();
  { auto c = mailCards();
    CHECK(outboxN == 0 && c.size() == 3 && c[2].right != "!" && c[2].right != "..." && pxAt(200, c[2].y + MAIL_CARD_H / 2) == px565({ 64, 86, 140 }), "let in again, it goes, and its card is like any other"); }
  // a new one while the mail is open is read at once, and shows
  g_relay.waiting.push_back("w BBBBBB 5 2");
  friendNextAt = millis();
  for (int i = 0; i < 100 && threadCount("BBBBBB") < 5; i++) { uiUntil = millis() + 600000UL; run(100); }
  run(300); friendNoteUntil = 0; drawNow();
  { auto c = mailCards();
    CHECK(threadCount("BBBBBB") == 5 && unreadCount("BBBBBB") == 0 && ui == UI_THREAD && c.size() == 3 && c[2].label == "Snack" && !c[2].mine, "mail that arrives while it is open is read, and is the bottom card"); }
  // taps
  { int n0 = msgLogN; threadTap(120, 100, millis()); threadTap(20, 120, millis()); threadTap(120, 40, millis());
    CHECK(ui == UI_THREAD && msgLogN == n0 && outboxN == 0, "a tap on a card, the title or beside everything does nothing"); }
  friendsPick(FR_SEND); CHECK(ui == UI_SEND, "Send: the things to send");
  friendsPick(FR_BACK); CHECK(ui == UI_THREAD, "back to the mail");
  swipe(120, 80, 120, 160, 200); friendsPick(FR_BACK); friendsPick(FR_MAIL);
  CHECK(ui == UI_THREAD && threadScroll == 0, "opened again, the mail starts at the newest");
  pwrPress(150); CHECK(ui == UI_WORLD, "PWR goes home");
}

// The things to send
static void t_v1111_send() {
  friendsBoot(1);
  friendsPick(FR_SEND); friendNoteUntil = 0; friendsShow(UI_SEND);
  CHECK(ui == UI_SEND && targetN == MK_COUNT + 1, "the seven things to send, and the way back");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: all text inside 83%, everything tapped at least 44 pixels and inside 90%, nothing overlapping");
  { int cells = 0;
    for (int i = 0; i < MK_COUNT; i++) { const Target* t = friendsTargetT(FR_KIND + i); if (t && t->w == TARGET_MIN && t->h == TARGET_MIN) cells++; }
    CHECK(cells == MK_COUNT, "each is a 44-pixel cell (they were 44 by 38)"); }
  { const sim::Drawn* t = topText(); CHECK(t && t->t == "Send to Sam" && isBold(*t), "titled Send to Sam");
    bool apart = t != nullptr; friendsLayout(ui);
    for (int i = 0; i < targetN; i++) if (t && targets[i].y <= t->iy1 + 2) apart = false;
    CHECK(apart, "and the title stands clear of the cells"); }
  CHECK(drew("Lv 2") && drew("Lv 3") && drew("Lv 4") && drew("Lv 5"), "at level 1, Flowers, Ball, Snack and Song show the level that unlocks them");
  { int cream = 0, grey = 0;
    for (int i = 0; i < MK_COUNT; i++) { const Target* t = friendsTargetT(FR_KIND + i); if (pxAt(t->x + 3, t->y + 22) == px565(C_CREAM)) cream++; else grey++; }
    CHECK(cream == 3 && grey == 4, "three open, on cream (Wave, Love, Fart); four greyed"); }
  { bool small = false;
    for (auto& t : sim::texts) if (std::string(t.font) == "Font0") small = true;
    CHECK(!small && !drew("Wave") && !drew("Back"), "nothing is written in the small letters any more: the pictures are the labels"); }
  { const Target* t = friendsTargetT(FR_KIND + (int)MK_HEART);
    int heart = pixelsOf({ 236, 64, 100 }, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1);
    CHECK(heart >= 150, "and they are big: the heart covers 150 pixels or more"); }
  dumpFrame("v1111_send_lv1");
  // greyed: nothing goes, and it says what is needed
  friendsPick(FR_KIND + (int)MK_FLOWERS); drawNow();
  CHECK(outboxN == 0 && msgLogN == 0 && ui == UI_SEND && strcmp(friendNote, "Needs level 2") == 0, "a tap on greyed Flowers sends nothing");
  { const sim::Drawn* t = topText(); CHECK(t && t->t == "Needs level 2" && roundFaults(true).total() == 0, "and the top line says what it needs"); }
  // open: it goes
  friendsPick(FR_KIND + (int)MK_WAVE);
  CHECK(outboxN == 1 && outbox[0].kind == MK_WAVE && strcmp(outbox[0].who, "BBBBBB") == 0 && ui == UI_THREAD, "a tap on Wave: queued for Sam, and the mail shows");
  run(5000);
  CHECK(outboxN == 0 && g_relay.received.size() == 1 && g_relay.received[0] == "BBBBBB:0" && strcmp(friendNote, "Sent!") == 0, "and it goes out: Sent!");
  // level by level
  { int bad = 0, wrong = 0;
    for (int lv = 1; lv <= 6; lv++) {
      level = (uint8_t)lv; friendNoteUntil = 0; friendsShow(UI_SEND);
      int locked = 0, said = 0;
      for (int i = 0; i < MK_COUNT; i++) if (lv < MSG_LEVEL[i]) locked++;
      std::vector<std::string> seen;
      for (auto& t : sim::texts) if (t.t.rfind("Lv ", 0) == 0 && std::find(seen.begin(), seen.end(), t.t) == seen.end()) { seen.push_back(t.t); said++; }
      if (said != locked) wrong++;
      if (roundFaults(true).total()) bad++;
      if (lv == 3) dumpFrame("v1111_send_lv3");
    }
    CHECK(wrong == 0 && bad == 0, "at every level: the ones not earned yet are marked, the rest are not, inside the rules"); }
  level = 5; friendNoteUntil = 0; friendsShow(UI_SEND);
  CHECK(!drew("Lv "), "at level 5 nothing is greyed");
  dumpFrame("v1111_send_lv5");
  // each cell sends its own kind
  { size_t r0 = g_relay.received.size(); int right = 0;
    for (int k = 0; k < MK_COUNT; k++) { friendsShow(UI_SEND); friendsPick(FR_KIND + k); run(4500); }
    for (int k = 0; k < MK_COUNT; k++) if (g_relay.received.size() == r0 + MK_COUNT && g_relay.received[r0 + k] == std::string("BBBBBB:") + std::to_string(k)) right++;
    CHECK(right == MK_COUNT, "each of the seven cells sends its own thing"); }
  // too many at once
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  for (int k = 0; k < MAX_OUTBOX; k++) { friendsShow(UI_SEND); friendsPick(FR_KIND + (int)MK_WAVE); }
  friendsShow(UI_SEND); friendsPick(FR_KIND + (int)MK_WAVE); drawNow();
  CHECK(outboxN == MAX_OUTBOX && strcmp(friendNote, "Slow down!") == 0 && drew("Slow down!") && roundFaults(true).total() == 0, "a sixth while five wait: Slow down!, on the top line");
  run(30000);
  CHECK(strcmp(friendNote, "No WiFi yet") == 0, "with no WiFi it says No WiFi yet (it was \"No WiFi; trying again\", too long for any line here)");
  sim::wifiInRange = true; g_relay.status = 500; g_relay.why = "busy";
  for (int i = 0; i < 1500 && strcmp(friendNote, "Not sent yet") != 0; i++) { lastMotionAt = millis(); uiUntil = millis() + 600000UL; run(100); }
  CHECK(strcmp(friendNote, "Not sent yet") == 0 && outboxN == MAX_OUTBOX, "the relay in trouble: Not sent yet, and nothing is lost");
  g_relay.status = 200;
  for (int i = 0; i < 3000 && outboxN; i++) { lastMotionAt = millis(); uiUntil = millis() + 600000UL; run(100); }
  CHECK(outboxN == 0, "and they all go once it answers");
  // the way back, and taps beside everything
  friendsShow(UI_SEND);
  { int n0 = msgLogN; sendTap(20, 120, millis()); sendTap(120, 228, millis()); sendTap(120, 40, millis());
    CHECK(ui == UI_SEND && msgLogN == n0, "a tap on the title or beside everything does nothing"); }
  { const Target* a = friendsTargetT(FR_KIND + 0); const Target* b = friendsTargetT(FR_KIND + 1); int n0 = msgLogN;
    sendTap(a->x + a->w + 1, a->y + 20, millis());
    CHECK(msgLogN == n0 + 1 && msgLog[msgLogN - 1].kind == MK_WAVE, "a tap in the gap between two cells goes to the nearer one");
    (void)b; run(4500); }
  friendsShow(UI_SEND);
  { const Target* bk = friendsTargetT(FR_BACK);
    CHECK(bk && pxAt(bk->x + 4, bk->y + 22) == px565(C_DUSK) && pixelsOf(C_INK, bk->x + 8, bk->y + 8, bk->x + 35, bk->y + 35) >= 40, "the way back is the same grey pill with an arrow head"); }
  CHECK(friendsPick(FR_BACK) && ui == UI_THREAD, "the arrow goes to the mail");
  ui = UI_WORLD;
}

// ---------- v0.11.12: cards rise and leave ----------
typedef std::vector<uint16_t> Shot;
static Shot shot() { return Shot(cbuf, cbuf + 240 * 240); }
static void dumpShot(const Shot& f, const char* name) { Shot keep = shot(); memcpy(cbuf, f.data(), 240 * 240 * 2); dumpFrame(name); memcpy(cbuf, keep.data(), 240 * 240 * 2); }
// ---------- v0.11.90 (groundwork for v0.12): the ground and far ranges are painted by rows ----------
// band() fills everything under a curve. It used to go down each column; now it goes along each row, which is
// kinder to the canvas's memory on the board. The picture must be the same dot for dot, and so must the number
// of dots painted. Serial key 7 switches back to columns for the bench.
static float curveFlat0(int) { return 0; }
static float curveAbove(int) { return -40; }                       // starts above the canvas: the whole canvas
static float curveLastRow(int) { return 239; }
static float curveBelow(int) { return 240; }                       // starts under the canvas: nothing
static float curveFarBelow(int) { return 5000; }
static float curveSaw(int x) { return 60 + (x * 7) % 150; }
static float curveNoise(int x) { return hash3(x, 5, 9) * 300 - 30; }   // every column on its own, some off both ends
static float curveStep(int x) { return x < 120 ? 100.9f : 30.2f; }
static float curveOneLow(int x) { return x == 77 ? 12 : 238; }
static void t_v1190_band_rows() {
  bootLive(12); run(3000); addXp(600);
  CHECK(bandRows, "as built, bands are painted by rows");
  // 1. band() by itself, over a canvas with a pattern on it, for curves of every awkward kind
  CurveFn curves[] = { curveFlat0, curveAbove, curveLastRow, curveBelow, curveFarBelow, curveSaw, curveNoise, curveStep, curveOneLow, groundFn };
  int curveWrong = 0, curveCountsOff = 0;
  for (CurveFn fn : curves) {
    Shot got[2]; long dots[2];
    for (int rows = 0; rows < 2; rows++) {
      for (int i = 0; i < 240 * 240; i++) cbuf[i] = (uint16_t)(i * 31 + 7);
      bandRows = rows; long d0 = sim::dotsPainted;
      band(fn, { 200, 40, 90 });
      dots[rows] = sim::dotsPainted - d0; got[rows] = shot();
    }
    if (got[0] != got[1]) curveWrong++;
    if (dots[0] != dots[1]) curveCountsOff++;
  }
  CHECK(curveWrong == 0, "ten curves (flat, off the top, off the bottom, a sawtooth, noise, a step, one deep column, the real ground): rows and columns paint the same picture");
  CHECK(curveCountsOff == 0, "and the same number of dots: nothing is painted twice");
  { for (int i = 0; i < 240 * 240; i++) cbuf[i] = 0; bandRows = true; band(curveBelow, { 255, 255, 255 }); bool clean = true; for (int i = 0; i < 240 * 240; i++) if (cbuf[i]) clean = false;
    CHECK(clean, "a curve that starts under the canvas paints nothing");
    band(curveAbove, { 255, 255, 255 }); bool full = true; for (int i = 0; i < 240 * 240; i++) if (cbuf[i] != 0xFFFF) full = false;
    CHECK(full, "and one that starts above it paints every dot"); }
  // 2. the world's scenery, every scene at noon, dusk and night, in fair weather, snow, rain and a storm: drawn both ways
  const float hours[3] = { 12.5f, 18.4f, 23.0f };
  const Weather wxs[4] = { W_CLEAR, W_SNOW, W_RAIN, W_STORM };
  int sceneWrong = 0, sceneCountsOff = 0, looked = 0; long bandDots = 0, allDots = 0;
  for (int sc = 0; sc < 4; sc++) for (int h = 0; h < 3; h++) for (int w = 0; w < 4; w++) {
    setHour(hours[h]); setScene(sc); setPet(sc); autoWeather = false; setWeather(wxs[w]); awakeUntil = millis() + 3600000UL; noNaps = true;
    run(w == 1 ? 12000 : 3000); labelUntil = 0;
    unsigned long now = millis(); Shot got[2]; long dots[2];
    for (int rows = 0; rows < 2; rows++) {
      for (int i = 0; i < 240 * 240; i++) cbuf[i] = 0;
      bandRows = rows; srand(77); long d0 = sim::dotsPainted;
      drawSky(now); sceneBack(); drawGround(); sceneProps(); sceneFront();
      dots[rows] = sim::dotsPainted - d0; got[rows] = shot();
    }
    bandRows = true; looked++;
    if (got[0] != got[1]) sceneWrong++;
    if (dots[0] != dots[1]) sceneCountsOff++;
    if (w == 0 && h == 0) { long d0 = sim::dotsPainted; drawGround(); bandDots += sim::dotsPainted - d0; allDots += dots[1]; }
  }
  CHECK(looked == 48 && sceneWrong == 0, "four scenes, three times of day, four kinds of weather: the scenery is the same dot for dot either way");
  CHECK(sceneCountsOff == 0, "with the same number of dots painted");
  printf("    (the ground alone is %ld of the %ld dots of scenery painted in the four scenes at noon)\n", bandDots, allDots);
  // 3. whole pictures from the running toy: the same moment drawn both ways
  setScene(1); setPet(1); setWeather(W_CLEAR); setHour(12.5f); run(3000); parkPet(112); run(500);
  int liveWrong = 0;
  for (int i = 0; i < 20; i++) {
    run(33);
    unsigned long now = millis(); Shot got[2];
    for (int rows = 0; rows < 2; rows++) { bandRows = rows; srand(5); for (int k = 0; k < 240 * 240; k++) cbuf[k] = 0; drawSky(now); sceneBack(); drawClouds(0); drawSkyLife(); drawGround(); sceneProps(); drawGroundLife(); sceneFront(); got[rows] = shot(); }
    bandRows = true;
    if (got[0] != got[1]) liveWrong++;
  }
  CHECK(liveWrong == 0, "twenty moments of the forest with its river moving: the same both ways");
  // 4. the bench key
  run(200); sim::serialOut.clear(); key('7');
  CHECK(!bandRows && said("a column at a time"), "serial key 7 goes back to columns, and says so");
  key('7');
  CHECK(bandRows && said("a row at a time"), "and 7 again to rows");
  key('7');
}
static void t_v1190_band_rows_restart() {
  boot(); run(300);
  CHECK(bandRows, "what key 7 switched does not outlast a restart");
  CHECK(said("Companion world v0.11.90"), "this is the development line toward v0.12 (never published)");
}

static const Col SHEET = { 30, 34, 60 }, RIM = { 74, 82, 128 };
// The pictures drawn while a card is on its way, one loop at a time: how far down the card was in each, the
// pictures themselves, and the first one in which it had come to rest
struct Slide { std::vector<int> ys; std::vector<Shot> frames; Shot rest; unsigned long ms = 0; bool worldShifted = false; };
// Steps one loop at a time until the screen is the one wanted (the loop in which it changes already draws the first
// picture of the slide), then on until the card is at rest
static Slide watchSlide(UiMode want) {
  Slide s; unsigned long first = 0; bool changed = false;
  for (int i = 0; i < 90; i++) {
    run(1);
    if (slideY != 0) s.worldShifted = true;                    // (it must be back at zero once the picture is done)
    if (!changed) { if (ui != want) continue; changed = true; }
    if (!slideWas) { s.rest = shot(); s.ms = first ? millis() - first : 0; return s; }
    if (!first) first = millis();
    s.ys.push_back(slideWas); s.frames.push_back(shot());
  }
  s.rest = shot(); s.ms = 999999;
  return s;
}
static void goTo(UiMode m) { ui = m; uiUntil = millis() + 600000UL; labelUntil = 0; }
// One screen settled with nothing moving, then a change to another, watched. "before" is the first screen at rest.
static Slide slideBetween(UiMode from, UiMode to, Shot* before = nullptr) {
  slideOn = false; goTo(from); run(100);
  if (before) *before = shot();
  slideOn = true; goTo(to);
  return watchSlide(to);
}
// The parts of each card where nothing moves by itself (no creature, no weather showing through), as they lie at rest
struct Box { int x0, y0, x1, y1; };
static std::vector<Box> cardBoxes(UiMode m) {
  std::vector<Box> v;
  if (m == UI_STATUS) v.push_back({ 60, 100, 180, 200 });
  else if (m == UI_LOOK) v.push_back({ 0, 74, 239, 239 });
  else if (m == UI_FRIENDS) v.push_back({ 0, 84, 239, 239 });
  else if (m == UI_THREAD || m == UI_SEND) v.push_back({ 0, 40, 239, 239 });
  else if (m == UI_MENU) {
    menuLayout();
    for (int i = 0; i < targetN; i++) { const Target& t = targets[i];
      if (t.id == MI_STYLE) continue;                          // (its tile has the creature on it, which breathes)
      v.push_back({ t.x + 14, t.y + 14, t.x + t.w - 15, t.y + t.h - 15 });
      if (t.id == MI_FRIENDS && unreadCount(nullptr)) v.push_back({ t.x + t.w - 14, t.y + 4, t.x + t.w - 4, t.y + 14 }); }   // the count on its corner
  }
  return v;
}
// Is a moving card, in those parts, the card at rest moved down by y pixels? (Dots that would be off the canvas are skipped.)
static int rigidFaults(const Shot& moving, const Shot& rest, int y, UiMode card) {
  int bad = 0;
  for (const Box& b : cardBoxes(card)) for (int yy = b.y0; yy <= b.y1 && yy + y < 240; yy++) for (int xx = b.x0; xx <= b.x1; xx++) if (moving[(yy + y) * 240 + xx] != rest[yy * 240 + xx]) bad++;
  return bad;
}
static bool falling(const std::vector<int>& v) { for (size_t i = 1; i < v.size(); i++) if (v[i] >= v[i - 1]) return false; return !v.empty(); }
static bool climbing(const std::vector<int>& v) { for (size_t i = 1; i < v.size(); i++) if (v[i] <= v[i - 1]) return false; return !v.empty(); }
static bool inTime(const Slide& s) { return s.ys.size() >= 3 && s.ys.size() <= 5 && s.ms >= 120 && s.ms <= 180 && !s.worldShifted; }
static void slideBoot(int lv) {
  relayOn();
  bootLive(12); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  level = (uint8_t)lv; friendNoteUntil = 0; nextHideAt = millis() + 10 * 3600000UL; nextSayAt = millis() + 10 * 3600000UL;
  noNaps = true; fullNeeds(); unsay(); bubbleUntil = 0;
  statusPage = 0; menuPage = 0; lookTab = 0; kindSettled = true; friendSel = 0;   // (Character: its colors, one of them greyed, and no cell with a creature in it)
  run(300);
  slideOn = true;
}

static void t_v1112_rise() {
  slideBoot(3);
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, MSG_UNREAD, epochNow() - 4000);   // two unread, so the counts on the menu and
  run(100);                                                                                                               // on Mail are there to move too, and the mail has cards with ages
  CHECK(ui == UI_WORLD && slideWas == 0 && slideY == 0 && unreadCount(nullptr) == 2, "(the world, nothing moving, two unread)");
  Shot world0 = shot();
  // the menu, opened the real way: a hold
  touchAt(120, 60);
  Slide up = watchSlide(UI_MENU); lift();
  CHECK(ui == UI_MENU, "(a hold opens the menu)");
  printf("      the menu rises: %zu pictures on the way, at", up.ys.size()); for (int y : up.ys) printf(" %d", y); printf(" pixels down; %lu ms from the first of them to rest\n", up.ms);
  CHECK(up.ys.size() >= 3 && up.ys.size() <= 5 && falling(up.ys), "the menu comes up over 3 to 5 pictures, higher in each");
  CHECK(!up.ys.empty() && up.ys[0] < 200 && up.ys[0] > 60, "the first picture already shows it well on its way (not a blank step)");
  CHECK(up.ms >= 120 && up.ms <= 180, "and it is at rest 120 to 180 ms after it first shows");
  CHECK(!up.worldShifted && slideY == 0, "nothing else is shifted: the offset is back at zero after every picture");
  CHECK(up.ys.size() >= 2 && up.ys[0] - up.ys[1] > up.ys[up.ys.size() - 2] - up.ys.back(), "quick at first, settling at the end");
  { int bad = 0;
    for (size_t f = 0; f < up.frames.size(); f++) bad += rigidFaults(up.frames[f], up.rest, up.ys[f], UI_MENU);
    CHECK(bad == 0 && cardBoxes(UI_MENU).size() == 5, "it moves as one piece: every dot of the tiles, the cog and the unread count is the settled menu, moved down"); }
  { // behind it the world goes dark step by step
    auto bright = [](const Shot& f) { long n = 0; for (int y = 4; y < 30; y++) for (int x = 60; x < 180; x++) { uint16_t v = (uint16_t)((f[y * 240 + x] >> 8) | (f[y * 240 + x] << 8)); n += ((v >> 11) << 3) + (((v >> 5) & 63) << 2) + ((v & 31) << 3); } return n; };
    bool darker = true; long last = bright(world0);
    for (auto& f : up.frames) { long b = bright(f); if (b > last) darker = false; last = b; }
    CHECK(darker && !up.frames.empty() && bright(up.frames[0]) < bright(world0) && bright(up.rest) < bright(up.frames[0]) && bright(up.rest) <= last, "the world behind dims as the menu comes up: a little in the first picture, fully once it has settled"); }
  for (size_t f = 0; f < up.frames.size(); f++) { char n[40]; snprintf(n, sizeof(n), "v1112_menu_up_%zu", f); dumpShot(up.frames[f], n); }
  dumpShot(up.rest, "v1112_menu_rest");
  // and it leaves the same way
  sim::pwrKey = true; run(150); sim::pwrKey = false;                    // (PWR closes it)
  { Slide down = watchSlide(UI_WORLD);
    CHECK(ui == UI_WORLD, "(PWR closes the menu)");
    printf("      the menu leaves: at"); for (int y : down.ys) printf(" %d", y); printf(" pixels down; %lu ms\n", down.ms);
    CHECK(inTime(down) && climbing(down.ys), "closed, it goes back down over 3 to 5 pictures, lower in each, in the same time");
    CHECK(down.ys.size() >= 2 && down.ys[1] - down.ys[0] < down.ys.back() - down.ys[down.ys.size() - 2], "slow at first, then away");
    int bad = 0;
    for (size_t f = 0; f < down.frames.size(); f++) bad += rigidFaults(down.frames[f], up.rest, down.ys[f], UI_MENU);
    CHECK(bad == 0, "all of a piece on the way down too");
    int tiles = 0; for (int id : { MI_SNACK, MI_PLAY, MI_FRIENDS, MI_STYLE }) { const Target* t = menuTarget(id); if (down.rest[(t->y + 50) * 240 + t->x + 4] == px565(C_CREAM)) tiles++; }
    CHECK(tiles == 0 && slideY == 0, "and then it is gone: the world, undimmed"); }
  run(200);

  // every card, from the world or from the card under it: it rises, all of a piece, and comes to rest exactly where
  // it is drawn when nothing moves
  struct Case { const char* name; UiMode from, to; };
  int bad = 0, cases = 0, wrongWay = 0, notRest = 0;
  for (Case c : { Case{ "status card", UI_WORLD, UI_STATUS }, Case{ "Character", UI_MENU, UI_LOOK }, Case{ "Friends", UI_MENU, UI_FRIENDS }, Case{ "Friends, from the world", UI_WORLD, UI_FRIENDS },
                  Case{ "things to send, from a friend's page", UI_FRIENDS, UI_SEND }, Case{ "the mail", UI_FRIENDS, UI_THREAD }, Case{ "things to send", UI_THREAD, UI_SEND } }) {
    Slide sl = slideBetween(c.from, c.to); cases++;
    if (!(inTime(sl) && falling(sl.ys))) { wrongWay++; printf("        %s: %zu pictures, %lu ms\n", c.name, sl.ys.size(), sl.ms); }
    for (size_t f = 0; f < sl.frames.size(); f++) { int n = rigidFaults(sl.frames[f], sl.rest, sl.ys[f], c.to); if (n) { bad++; printf("        %s, %d down: %d dots are not the settled card moved down\n", c.name, sl.ys[f], n); } }
    slideOn = false; run(1); Shot still = shot(); slideOn = true;          // the same screen, drawn with nothing moving
    if (rigidFaults(still, sl.rest, 0, c.to)) { notRest++; printf("        %s: at rest it differs from the screen drawn without sliding\n", c.name); }
    if (c.to == UI_FRIENDS && c.from == UI_MENU) {
      bool count = false; for (int y = 124; y < 142 && !count; y++) for (int x = 102; x < 120; x++) if (sl.rest[y * 240 + x] == px565(C_ALERT)) { count = true; break; }
      CHECK(count, "(the friend's page has its unread count on Mail, so that moved too)"); }
  }
  CHECK(cases == 7 && wrongWay == 0, "the status card, Character, Friends, the mail and the things to send all rise the same way, in the same time");
  CHECK(bad == 0, "each moves as one piece: text, pictures, greyed cells and counts all shift together");
  CHECK(notRest == 0, "and each comes to rest exactly as it is drawn when nothing moves");
  goTo(UI_WORLD); slideOn = false; run(100);
}

// Cards leave, cards lie on cards, and what is not a card's coming or going does not slide
static void t_v1112_stack() {
  slideBoot(1);
  msgAdd("BBBBBB", MK_FLOWERS, 0, epochNow() - 8000); msgAdd("BBBBBB", MK_HEART, MSG_MINE, epochNow() - 4000);   // some mail both ways, so its cards (pictures, names,
  msgAdd("BBBBBB", MK_WAVE, MSG_MINE | MSG_PENDING, epochNow() - 4000);                                            // ages, "...") are there to move
  // leaving: back down all of a piece, and what was under it is there
  { struct Case { const char* name; UiMode from, to; int page; };
    int wrongWay = 0, cases = 0, notRest = 0, bad = 0;
    for (Case c : { Case{ "status card to the world", UI_STATUS, UI_WORLD, 0 }, Case{ "status card, page 2, to the world", UI_STATUS, UI_WORLD, 1 }, Case{ "Character to the world", UI_LOOK, UI_WORLD, 0 },
                    Case{ "the wardrobe to the world", UI_LOOK, UI_WORLD, 1 }, Case{ "Friends to the world", UI_FRIENDS, UI_WORLD, 0 }, Case{ "the settings to the world", UI_MENU, UI_WORLD, 1 },
                    Case{ "the mail to the friend's page", UI_THREAD, UI_FRIENDS, 0 }, Case{ "things to send to the mail", UI_SEND, UI_THREAD, 0 },
                    Case{ "the mail to the world", UI_THREAD, UI_WORLD, 0 }, Case{ "things to send to the world", UI_SEND, UI_WORLD, 0 } }) {
      statusPage = (uint8_t)c.page; menuPage = (uint8_t)c.page; lookTab = c.page; level = 1;
      Shot before; Slide sl = slideBetween(c.from, c.to, &before); cases++;
      if (!(inTime(sl) && climbing(sl.ys) && slideY == 0)) { wrongWay++; printf("        %s: %zu pictures, %lu ms\n", c.name, sl.ys.size(), sl.ms); }
      bool wardrobe = c.from == UI_LOOK && c.page == 1;                    // (the spinner hat spins: its cell is left out by looking only at the buttons under the cells)
      if (c.from == UI_STATUS && c.page == 1) { for (size_t f = 0; f < sl.frames.size(); f++) for (int yy = 60; yy <= 190 && yy + sl.ys[f] < 240; yy++) for (int xx = 70; xx <= 170; xx++) if (sl.frames[f][(yy + sl.ys[f]) * 240 + xx] != before[yy * 240 + xx]) { bad++; xx = 999; yy = 999; } }
      else if (wardrobe) { for (size_t f = 0; f < sl.frames.size(); f++) for (int yy = 172; yy <= 212 && yy + sl.ys[f] < 240; yy++) for (int xx = 68; xx <= 172; xx++) if (sl.frames[f][(yy + sl.ys[f]) * 240 + xx] != before[yy * 240 + xx]) { bad++; xx = 999; yy = 999; } }
      else for (size_t f = 0; f < sl.frames.size(); f++) { int n = rigidFaults(sl.frames[f], before, sl.ys[f], c.from); if (n) { bad++; printf("        %s, %d down: %d dots are not the card as it was, moved down\n", c.name, sl.ys[f], n); } }
      slideOn = false; run(1); Shot still = shot(); slideOn = true;
      if (c.to != UI_WORLD && rigidFaults(still, sl.rest, 0, c.to)) { notRest++; printf("        %s: what it uncovers is not the screen under it\n", c.name); }
      if (c.to == UI_WORLD && (sl.rest[120 * 240 + 4] == px565(SHEET) || sl.rest[120 * 240 + 120] == px565(C_CREAM) || ui != UI_WORLD)) { notRest++; printf("        %s: the card is still there\n", c.name); }
    }
    statusPage = 0; menuPage = 0; lookTab = 0; level = 3;
    CHECK(cases == 10 && wrongWay == 0, "every card that closes goes back down the way it came: 3 to 5 pictures, lower in each, 120 to 180 ms");
    CHECK(bad == 0, "each leaves all of a piece: what moves down is the card exactly as it was");
    CHECK(notRest == 0, "and what it uncovers is the screen under it, or the world"); }
  // cards lie on cards: the one underneath stays where it is while another comes up over it or goes
  { Slide sl = slideBetween(UI_MENU, UI_FRIENDS);
    const Target* t = menuTarget(MI_SNACK); int px = t->x + 8, py = t->y + 8;      // (a dot of the Snack tile's honey panel)
    CHECK(!sl.frames.empty() && sl.ys[0] > t->y + t->h && sl.frames[0][py * 240 + px] == px565(C_HONEY), "Friends comes up over the menu: in the first picture the menu's tiles are still there above it");
    CHECK(sl.rest[py * 240 + px] == px565(SHEET), "and are covered once it is up");
    for (size_t f = 0; f < sl.frames.size(); f++) { char n[40]; snprintf(n, sizeof(n), "v1112_friends_up_%zu", f); dumpShot(sl.frames[f], n); }
    dumpShot(sl.rest, "v1112_friends_up_rest"); }
  { Slide sl = slideBetween(UI_FRIENDS, UI_THREAD);
    CHECK(!sl.frames.empty() && sl.ys[0] > 100 && sl.frames[0][88 * 240 + 60] == px565(C_CREAM), "the mail comes up over the friend's page: its name pill is still there in the first picture");
    Slide back = slideBetween(UI_THREAD, UI_FRIENDS);
    CHECK(!back.frames.empty() && back.frames.back()[88 * 240 + 60] == px565(C_CREAM) && back.rest[88 * 240 + 60] == px565(C_CREAM), "and going back, the mail drops away and the page is there under it");
    for (size_t f = 0; f < back.frames.size(); f++) { char n[40]; snprintf(n, sizeof(n), "v1112_mail_down_%zu", f); dumpShot(back.frames[f], n); }
    dumpShot(back.rest, "v1112_mail_down_rest"); }
  // a card that fills the screen is a sheet with round shoulders while it moves
  { Slide sl = slideBetween(UI_WORLD, UI_FRIENDS);
    bool round = !sl.frames.empty();
    for (size_t f = 0; f < sl.frames.size(); f++) { int k = sl.ys[f]; if (k + 3 > 239) continue;
      if (sl.frames[f][(k + 3) * 240 + 120] != px565(SHEET) || sl.frames[f][(k + 3) * 240 + 3] == px565(SHEET) || sl.frames[f][(k + 3) * 240 + 236] == px565(SHEET)) round = false;
      if (sl.frames[f][k * 240 + 120] != px565(RIM) || sl.frames[f][(k + 1) * 240 + 120] != px565(RIM)) round = false; }
    CHECK(round, "on its way, the top corners of the sheet are round (the world shows there) and its top edge has a lighter rim");
    CHECK(sl.rest[3 * 240 + 3] == px565(SHEET) && sl.rest[3 * 240 + 236] == px565(SHEET) && sl.rest[120] == px565(SHEET), "at rest it fills the whole canvas, with no rim, as before");
    for (size_t f = 0; f < sl.frames.size(); f++) { char n[40]; snprintf(n, sizeof(n), "v1112_sheet_up_%zu", f); dumpShot(sl.frames[f], n); } }
  // the world keeps moving behind a card on its way (rain makes that easy to see)
  { slideOn = false; goTo(UI_WORLD); setWeather(W_RAIN); run(3000); slideOn = true;
    float t0 = nowS; goTo(UI_FRIENDS);
    Slide sl = watchSlide(UI_FRIENDS);
    int differ = 0, sheet = 0;
    if (sl.frames.size() >= 2) for (int y = 0; y < sl.ys[1] - 2 && y < sl.ys[0] - 2; y++) for (int x = 60; x < 180; x++) { if (sl.frames[0][y * 240 + x] != sl.frames[1][y * 240 + x]) differ++; if (sl.frames[1][y * 240 + x] == px565(SHEET)) sheet++; }
    CHECK(sl.frames.size() >= 2 && differ > 20 && sheet == 0 && nowS > t0, "above the rising card the world is drawn and has moved on from one picture to the next");
    slideOn = false; goTo(UI_WORLD); setWeather(W_CLEAR); run(3000); slideOn = true; }
  // what is not a card coming or going does not slide
  { int moved = 0;
    slideOn = false; goTo(UI_MENU); menuPage = 0; run(100); slideOn = true;
    menuPick(MI_COG); for (int i = 0; i < 6; i++) { run(1); if (slideWas) moved++; }
    CHECK(ui == UI_MENU && menuPage == 1 && moved == 0, "the cog turns the menu to its settings without a slide");
    menuPick(MI_BACK); for (int i = 0; i < 6; i++) { run(1); if (slideWas) moved++; }
    slideOn = false; goTo(UI_STATUS); statusPage = 0; run(100); slideOn = true;
    statusTurnPage(millis()); for (int i = 0; i < 6; i++) { run(1); if (slideWas) moved++; }
    slideOn = false; goTo(UI_LOOK); run(100); slideOn = true;
    lookPick(LK_TAB); for (int i = 0; i < 6; i++) { run(1); if (slideWas) moved++; }
    slideOn = false; goTo(UI_FRIENDS); run(100); slideOn = true;
    friendsPick(FR_NEXT); for (int i = 0; i < 6; i++) { run(1); if (slideWas) moved++; }
    CHECK(moved == 0, "nor does Back there, the status card's other page, the wardrobe tab or the next friend");
    friendSel = 0; lookTab = 0; statusPage = 0; menuPage = 0; }
  // closing by itself: the same slide, and the screen changes at the same moment it always did
  { slideOn = false; goTo(UI_MENU); run(100); slideOn = true;
    uiUntil = millis() + 100;
    unsigned long t0 = millis();
    Slide sl = watchSlide(UI_WORLD);
    CHECK(ui == UI_WORLD && inTime(sl) && climbing(sl.ys), "left alone, the menu closes when its time is up and slides away");
    CHECK(millis() - t0 <= 100 + 34 + 165, "(on time: the slide starts in the very loop that closes it)"); }
  // a tap while a card is still coming up lands where the card will be
  { slideOn = false; goTo(UI_WORLD); run(100); needFood = 50; treat.on = false; slideOn = true;
    goTo(UI_MENU); menuPage = 0; run(1);
    CHECK(slideWas > 60, "(the menu is still well below its place)");
    menuPick(MI_SNACK);
    CHECK(treat.on && ui == UI_WORLD, "a tap on where Snack will be, while the menu is still rising: a snack");
    run(9000); }
  // changing its mind halfway: a card that is still coming up can be sent away again
  { slideOn = false; goTo(UI_WORLD); run(100); slideOn = true;
    goTo(UI_STATUS); run(1); int up = slideWas;
    goTo(UI_WORLD);
    Slide sl = watchSlide(UI_WORLD);
    CHECK(up > 0 && !sl.ys.empty() && climbing(sl.ys) && !sl.worldShifted && ui == UI_WORLD && sl.rest[120 * 240 + 120] != px565(C_CREAM), "opened and closed again at once: it goes back down and is gone"); }
  // after a pause in the pictures (a nap, the house) a card is simply there
  { slideOn = false; goTo(UI_WORLD); run(100); slideOn = true;
    slideSeenAt = millis() - 1000; goTo(UI_STATUS); run(1);
    CHECK(slideWas == 0 && slideAt == 0 && pxAt(120, 170) == px565(C_CREAM), "when no picture has been drawn for a while, a card that is open is drawn in place, not slid in"); }
  // the rig's switch
  { slideOn = false; goTo(UI_WORLD); run(100);
    int moved = 0; goTo(UI_MENU); for (int i = 0; i < 8; i++) { run(1); if (slideWas) moved++; }
    goTo(UI_WORLD); for (int i = 0; i < 8; i++) { run(1); if (slideWas) moved++; }
    CHECK(moved == 0, "(switched off, as for the other checks, nothing slides)");
    slideOn = true; }
  // the mail, drawn while it leaves, does nothing it should only do while it is open
  { slideOn = false; goTo(UI_THREAD); friendSel = 0; run(100); slideOn = true;
    CHECK(unreadCount("BBBBBB") == 0, "(the mail is open; nothing unread)");
    msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, 0); run(1);
    CHECK(unreadCount("BBBBBB") == 0, "mail that comes in while it is open is read, as before");
    msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, 0); goTo(UI_FRIENDS);
    watchSlide(UI_FRIENDS);
    CHECK(unreadCount("BBBBBB") == 1, "mail that comes in just as it closes is not marked read by the card sliding away");
    markRead("BBBBBB");
    slideOn = false; goTo(UI_THREAD); run(100); slideOn = true;
    int n0 = friendN; friendN = 0; goTo(UI_WORLD);
    watchSlide(UI_WORLD);
    CHECK(ui == UI_WORLD, "closed with no friends left, it stays closed (the sliding card does not open Friends again)");
    friendN = n0; slideOn = false; goTo(UI_SEND); run(100); slideOn = true;
    friendN = 0; goTo(UI_WORLD);
    watchSlide(UI_WORLD);
    CHECK(ui == UI_WORLD, "and the same for the things to send");
    slideOn = false; goTo(UI_THREAD); run(100);
    CHECK(ui == UI_FRIENDS, "open with no friends left, it still turns to the Friends screen, as before");
    goTo(UI_SEND); run(100);
    CHECK(ui == UI_FRIENDS, "and so do the things to send");
    friendN = n0; slideOn = true; }
  // the bench's stopwatch: serial key P says how long the pictures took, screen by screen, and starts over
  { slideOn = false; goTo(UI_WORLD); run(300); slideOn = true; key('P'); run(100); sim::serialOut.clear();
    run(500); goTo(UI_MENU); run(500); goTo(UI_FRIENDS); run(300); goTo(UI_WORLD); run(300);
    key('P'); run(100);
    CHECK(said("the world:") && said("the menu:") && said("Friends:") && said("a card moving:") && !said("the mail:") && !said("Character:"), "serial key P lists the screens that were drawn since it was last asked, and the pictures in which a card was moving");
    int n = 0; size_t at = sim::serialOut.find("a card moving:");
    if (at != std::string::npos) { size_t o = sim::serialOut.find("over ", at); if (o != std::string::npos) n = atoi(sim::serialOut.c_str() + o + 5); }
    CHECK(n == 12, "three slides of four pictures each: twelve moving pictures counted");
    sim::serialOut.clear(); key('P'); run(100);
    CHECK(said("the world:") && !said("the menu:") && !said("a card moving:"), "and the count starts over each time"); }
  goTo(UI_WORLD); slideOn = false; run(200);
}

// ---------- v0.11.13: quicker pictures ----------
static void paceClear() { memset(pace, 0, sizeof(pace)); paceSkip = false; }
static void pictures(int n) { for (int i = 0; i < n; i++) run(1); }               // exactly n loops, one picture each
static void t_v1113_instant() {
  CHECK(!slideOnAsShipped, "as the sketch is built, cards do not slide (a board draws too few pictures a second for 150 ms of movement to show)");
  slideBoot(3); slideOn = slideOnAsShipped;
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000);
  run(100); paceClear();
  // every card, opened and closed: whole in the very next picture, with nothing in between
  const UiMode path[] = { UI_MENU, UI_FRIENDS, UI_THREAD, UI_SEND, UI_THREAD, UI_FRIENDS, UI_MENU, UI_WORLD, UI_STATUS, UI_WORLD, UI_LOOK, UI_WORLD };
  int moved = 0, late = 0, wrong = 0;
  for (UiMode m : path) {
    goTo(m); Slide s = watchSlide(m);
    if (!s.ys.empty() || s.worldShifted || slideY != 0) moved++;
    if (s.ms != 0) late++;
    if (ui != m) wrong++;
    if (m != UI_WORLD) { Shot first = s.rest; pictures(6); if (rigidFaults(shot(), first, 0, m) != 0) moved++; }   // and it is where it stays
  }
  CHECK(wrong == 0, "(the menu, Friends, the mail, the things to send, the status card and Character were all reached)");
  CHECK(moved == 0 && late == 0, "each of them is there whole in the next picture, where it stays, and is gone again in one");
  CHECK(pace[PACE_SLOTS - 1].n == 0 && pace[UI_MENU].n > 0, "no picture had a card on the move");
  // opened the real ways: a hold, and the PWR button
  touchAt(120, 60); Slide up = watchSlide(UI_MENU); lift(); run(60);
  CHECK(ui == UI_MENU && up.ys.empty() && up.ms == 0, "a hold opens the menu in one picture");
  sim::pwrKey = true; run(150); sim::pwrKey = false; Slide down = watchSlide(UI_WORLD);
  CHECK(ui == UI_WORLD && down.ys.empty() && down.ms == 0, "and PWR closes it in one");
  // the slide itself is still there for the day a board can show it
  slideOn = true; goTo(UI_MENU); Slide s = watchSlide(UI_MENU);
  CHECK(inTime(s) && falling(s.ys), "switched on, a card still rises over 3 to 5 pictures as in v0.11.12");
  slideOn = false; goTo(UI_WORLD); run(200);
}

static void t_v1113_dim() {
  bootLive(12); run(500);
  const size_t BYTES = 240 * 240 * 2;
  std::vector<uint16_t> in(240 * 240), ref(240 * 240);
  // every color a dot can have, at every strength: the tables against the dot-by-dot arithmetic they replace
  long bad = 0; int badAt = -1;
  for (int pass = 0; pass < 2; pass++) {
    for (int i = 0; i < 240 * 240; i++) in[i] = (uint16_t)(pass ? 65535 - i : i);   // 0 to 57,599, then 65,535 down to 7,936: all 65,536 between them
    for (int amount = 1; amount <= 255; amount++) {
      memcpy(cbuf, in.data(), BYTES);
      for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) blendPx(x, y, 10, 12, 28, amount);
      memcpy(ref.data(), cbuf, BYTES);
      memcpy(cbuf, in.data(), BYTES);
      slideY = 0; dimWorld(amount);
      if (memcmp(cbuf, ref.data(), BYTES) != 0) { for (int i = 0; i < 240 * 240; i++) if (cbuf[i] != ref[i]) bad++; if (badAt < 0) badAt = amount; }
    }
  }
  if (bad) printf("      %ld dots differ, the first at strength %d\n", bad, badAt);
  CHECK(bad == 0, "all 65,536 colors a dot can have, at every strength from 1 to 255: the tables give exactly what the dot-by-dot arithmetic gave");
  for (int i = 0; i < 240 * 240; i++) in[i] = (uint16_t)(i * 40503u + 977u);
  memcpy(cbuf, in.data(), BYTES); dimWorld(0); dimWorld(-20);
  CHECK(memcmp(cbuf, in.data(), BYTES) == 0, "at strength 0 or less the picture is left alone");
  // while a card is still on its way (v0.11.12), the dim is lighter in proportion
  memcpy(cbuf, in.data(), BYTES);
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) blendPx(x, y, 10, 12, 28, 175 * 120 / 240);
  memcpy(ref.data(), cbuf, BYTES);
  memcpy(cbuf, in.data(), BYTES); slideY = 120; dimWorld(175); slideY = 0;
  CHECK(memcmp(cbuf, ref.data(), BYTES) == 0, "behind a card that is half-way up, half the strength, as before");
  memcpy(cbuf, in.data(), BYTES); slideY = 240; dimWorld(175); slideY = 0;
  CHECK(memcmp(cbuf, in.data(), BYTES) == 0, "and none at all behind one that has not started");
  // on the real screens: the world behind the menu and the status card is the world, dimmed at strength 175
  slideBoot(3); slideOn = false;
  // (By day three birds cross the sky every three quarters of a minute, by the clock. From v0.11.19 the start-up
  // visit is over a second longer in the rig (HTTPS for the place and the weather), which put them in the strip
  // of sky compared below. The comparison is of a still sky, so the birds are left out of it: polish 2.)
  int polishWas = polish; polish = 2;
  for (UiMode m : { UI_MENU, UI_STATUS }) {
    goTo(UI_WORLD); run(100); pet.nextAt = millis() + 600000;
    Shot world = shot();                                              // (clear sky, creature parked: the top of the sky does not move)
    goTo(m); run(100); Shot card = shot();
    memcpy(cbuf, world.data(), BYTES);
    for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) blendPx(x, y, 10, 12, 28, 175);
    int same = 0, n = 0;                                                // the sky above the menu's tiles; round the status card, which is a disc, the rim of sky it leaves
    for (int y = 4; y < 60; y++) for (int x = 0; x < 240; x++) {
      if (m == UI_MENU ? (y >= 22 || x < 90 || x >= 150) : onStatusCard(x, y) || onStatusCard(x + 2, y + 2) || onStatusCard(x - 2, y + 2)) continue;
      n++; if (card[y * 240 + x] == cbuf[y * 240 + x]) same++;
    }
    CHECK(n > 1000 && same == n, m == UI_MENU ? "behind the menu the sky is the sky of the world, dimmed at 175, dot for dot" : "and the same round the status card");
  }
  polish = polishWas;
  goTo(UI_WORLD); run(100);
}

static void t_v1113_stopwatch() {
  slideBoot(3); slideOn = false;
  wholePictures();                                       // (where a whole picture's time goes; a part picture's is checked with v0.11.17's)
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000);
  run(100);
  const int MARKED[] = { PP_NET, PP_MIC, PP_TOUCH, PP_SENSE, PP_RULES, PP_SCENE, PP_ACTORS, PP_FRONT, PP_CARDS, PP_STRETCH, PP_SEND, PP_AFTER };
  // The rig's microsecond clock moves 100 µs at every reading, so a piece's time is 100 µs for each reading in it.
  // The picture goes in 103 strips (v0.11.15), each stretched and then sent: those two pieces are read once a strip.
  sim::usPerCall = 100;
  auto pieces = [&](UiMode m, int n, bool cardsToo) {
    for (int k : MARKED) {
      if (k == PP_CARDS && !cardsToo) continue;
      uint64_t want = (uint64_t)n * 100 * ((k == PP_STRETCH || k == PP_SEND) && stripsOn ? 103 : 1);
      if (pace[m].part[k] != want) return false;
    }
    return true;
  };
  goTo(UI_WORLD); run(100); paceClear(); pictures(10);
  CHECK(stripsOn && pace[UI_WORLD].n == 10 && pieces(UI_WORLD, 10, true) && pace[UI_WORLD].part[PP_DIM] == 0,
        "the world: each of the twelve pieces of a picture is timed (ten once per picture, the stretching and the sending once per strip), and no dimming");
  { unsigned long t0 = sim::ms; pictures(10);
    CHECK(sim::ms - t0 == 330, "the pictures are paced exactly as before: 33 ms apart"); }
  for (UiMode m : { UI_MENU, UI_STATUS }) {
    goTo(m); run(100); paceClear(); pictures(10);
    bool each = pieces(m, 10, false);
    CHECK(pace[m].n == 10 && each && pace[m].part[PP_DIM] == 10 * 100 && pace[m].part[PP_CARDS] == 10 * 200,
          m == UI_MENU ? "the menu: the dimming is timed by itself and taken out of the cards' time" : "the status card: the same");
  }
  hideOn = stillOn = false;                              // (v0.11.14's shortcuts behind these four cards have checks of their own)
  for (UiMode m : { UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) {
    goTo(m); run(100); paceClear(); pictures(10);
    bool each = pieces(m, 10, true);
    CHECK(ui == m && pace[m].n == 10 && each && pace[m].part[PP_DIM] == 0 && pace[m].part[PP_SAME] == 0,
          m == UI_LOOK ? "Character: twelve pieces, no dimming" : m == UI_FRIENDS ? "Friends: the same" : m == UI_THREAD ? "the mail: the same" : "the things to send: the same");
  }
  hideOn = stillOn = true;
  goTo(UI_WORLD); run(100); enterHouse(millis()); run(100); paceClear(); pictures(10);
  CHECK(ui == UI_HOUSE && pace[UI_HOUSE].n == 10 && pace[UI_HOUSE].part[PP_SCENE] == 10 * 100 && pace[UI_HOUSE].part[PP_ACTORS] == 0 && pace[UI_HOUSE].part[PP_FRONT] == 0
        && pace[UI_HOUSE].part[PP_CARDS] == 10 * 100 && pace[UI_HOUSE].part[PP_SEND] == 10 * 103 * 100, "inside the house: the room counts as the scenery, and there is no creature-and-things or foreground piece");
  // a slow piece shows in its own time, and in the picture's
  goTo(UI_WORLD); run(100); sim::micWaitMs = 7; paceClear(); pictures(10);
  CHECK(pace[UI_WORLD].part[PP_MIC] == 10 * 7100 && pace[UI_WORLD].part[PP_NET] == 10 * 100 && pace[UI_WORLD].part[PP_TOUCH] == 10 * 100, "a microphone that takes 7 ms to answer: 7.1 ms under microphone, nothing more under its neighbours");
  CHECK(pace[UI_WORLD].sum == 10 * 7 && pace[UI_WORLD].worst == 7, "and the whole picture is 7 ms");
  { unsigned long t0 = sim::ms; pictures(10);
    CHECK(sim::ms - t0 == 330, "(still 33 ms apart: the pause makes up the rest)"); }
  sim::micWaitMs = 40; paceClear();
  { unsigned long t0 = sim::ms; pictures(10);
    CHECK(sim::ms - t0 == 400 && pace[UI_WORLD].sum == 400 && pace[UI_WORLD].part[PP_MIC] == 10 * 40100, "a picture that takes 40 ms is followed at once by the next: no pause, and all of it counted"); }
  sim::micWaitMs = 0;
  // the microsecond clock starts over every 71.6 minutes on a board: no piece gets a giant time from that
  { uint32_t nowUs = (uint32_t)(sim::ms * 1000UL + sim::usExtra);
    sim::usExtra += (unsigned long)(uint32_t)(0u - nowUs) - 450;         // 450 µs before it starts over: that falls inside the next picture
    paceClear(); pictures(3);
    uint32_t after = (uint32_t)(sim::ms * 1000UL + sim::usExtra);
    CHECK(after < 30000000u && pieces(UI_WORLD, 3, true), "across the start-over of the microsecond clock every piece still gets its 100 µs a reading"); }
  // serial key P: the figures, the pieces, and a fresh start
  goTo(UI_WORLD); run(100); sim::micWaitMs = 7; paceClear(); pictures(10); sim::serialOut.clear();
  key('P');
  CHECK(said("The picture is sent in strips, the whole picture every time (key 2).") && said("the world: 7 ms on average, 7 at most, over 10 pictures"), "serial key P: how the picture is sent, and each screen's pictures as before");
  CHECK(said("of that: keys and network 0.1, microphone 7.1, touch 0.1, other sensors 0.1, the world's rules 0.1, scenery 0.1, creature and things 0.1, foreground 0.1, cards 0.1, dimming 0.0, comparing 0.0, stretching 10.3, sending 10.3, the rest 0.1"),
        "and under it where the time went, piece by piece, in milliseconds and tenths");
  CHECK(said("Counting starts over now.") && pace[UI_WORLD].n == 1, "counting starts over, and the picture in which it was printed is left out (two loops since: one counted)");
  sim::micWaitMs = 0;
  goTo(UI_MENU); run(100); paceClear(); pictures(5); sim::serialOut.clear(); key('P');
  CHECK(said("the menu:") && said("cards 0.2, dimming 0.1,") && !said("the world:"), "on the menu the dimming has a figure of its own");
  // keys 1 and 2: the picture the old way, all at once, and in strips again
  goTo(UI_WORLD); run(100); paceClear(); pictures(10);
  CHECK(stripsOn && pace[UI_WORLD].part[PP_STRETCH] == 10 * 103 * 100 && pace[UI_WORLD].part[PP_SEND] == 10 * 103 * 100 && sim::gwCalls == 103, "in strips: 103 strips a picture, each built and then sent, each timed");
  sim::serialOut.clear(); key('1');
  CHECK(!stripsOn && !rowsOn && said("The picture is now sent the old way, all at once (key 5 or a restart goes back). Counting starts over now.") && pace[UI_WORLD].n == 1,
        "serial key 1: the picture goes the old way, all at once, and counting starts over");
  paceClear(); pictures(10);
  CHECK(pace[UI_WORLD].part[PP_STRETCH] == 10 * 100 && pace[UI_WORLD].part[PP_SEND] == 10 * 100 && sim::gwCalls == 1, "the old way: one stretch and one send a picture");
  sim::serialOut.clear(); key('P');
  CHECK(said("The picture is sent the old way, all at once (key 1).") && said("stretching 0.1, sending 0.1,"), "and P says which way the figures were taken");
  sim::serialOut.clear(); key('2');
  CHECK(stripsOn && !rowsOn && said("The picture is now sent in strips, the whole picture every time (key 5 or a restart goes back). Counting starts over now.") && pace[UI_WORLD].n == 1, "serial key 2: strips again, counting from zero");
  pictures(3); CHECK(sim::gwCalls == 103, "(103 sends a picture)");
  key('1'); CHECK(!stripsOn, "(the old way on)");
  sim::usPerCall = 0;
  boot(); run(300);
  CHECK(stripsOn && stripsOnAsShipped && rowsOn == rowsOnAsShipped, "a restart always begins as built, in strips: what the bench keys switched never outlasts one");
}

static void t_v1113_touchlog() {
  slideBoot(3); slideOn = false;
  CHECK(!touchLogOn, "as the sketch is built, touches are not printed");
  run(100); paceReset(); paceSkip = false; sim::serialOut.clear();
  const TouchTally& t = touchTally;
  // a tap, ended by the chip's word
  tap(200, 40);
  CHECK(t.downs == 1 && t.taps == 1 && t.lifts == 1 && t.timeouts == 0 && t.quick == 0 && t.swipes == 0 && t.holds == 0 && t.rubs == 0, "a tap: one finger down, one tap, gone on the chip's word");
  CHECK(!said("Touch:"), "and nothing is printed about it while the log is off");
  // the same touch with the log on
  key('3');
  CHECK(touchLogOn && said("Touch log on"), "serial key 3 switches the touch log on");
  sim::serialOut.clear(); tap(200, 40);
  CHECK(said("Touch: finger down at 200,40 (the world)") && said("(the chip said so): a tap at 200,40"), "a tap is printed as it lands and as it ends: where, on which screen, and what it was taken for");
  CHECK(t.downs == 2 && t.taps == 2 && t.lifts == 2, "(and counted)");
  // a finger that goes without the chip saying so: taken as gone after 90 ms of silence (150 until v0.11.15)
  sim::serialOut.clear(); touchAt(200, 40); run(70); sim::tDown = false; run(400);
  CHECK(t.downs == 3 && t.taps == 3 && t.timeouts == 1 && t.lifts == 2 && said("(no word from the chip for 90 ms): a tap at 200,40"), "a finger the chip never reports as gone: a tap after 90 ms without word, and counted as such");
  CHECK(t.silent == 3, "the readings that gave nothing while it was still taken as down are counted: three, 33 ms apart, the third past 90 ms");
  // a tap so quick that only the lift is seen
  sim::serialOut.clear(); sim::tX = scr(200); sim::tY = scr(40); sim::tLift = true; run(100);
  CHECK(t.quick == 1 && t.downs == 3 && said("Touch: a tap at 200,40 so quick that only the lift was seen (the world)"), "a tap between two readings: counted and printed as seen only by its lift");
  // a swipe, a long press, petting
  sim::serialOut.clear(); goTo(UI_FRIENDS); run(100); swipe(160, 120, 60, 120, 200);
  CHECK(t.swipes == 1 && said("Touch: finger down at 160,120 (Friends)") && said("a swipe of -100,0 from 160,120"), "a swipe: how far, from where, on which screen");
  goTo(UI_WORLD); run(100); sim::serialOut.clear(); holdAt(200, 40, 1100);
  CHECK(ui == UI_MENU && t.holds == 1 && said(": a long press") && said("the long press, already done"), "a long press: printed when it fires (the menu opens), and when the finger goes");
  goTo(UI_WORLD); run(100); sim::serialOut.clear(); rub(1500);
  CHECK(t.rubs == 1 && said("petting"), "petting is counted once for the touch, however many strokes it had");
  CHECK(t.downs == t.taps + t.swipes + t.holds + t.rubs && t.downs == 6, "every finished touch is exactly one of a tap, a swipe, a long press or petting");
  // the longest wait between two readings of a finger: the pictures are 33 ms apart here; one slow picture shows
  CHECK(t.gapMax == 33, "the longest wait between two readings of a finger: 33 ms, the time between pictures");
  touchAt(200, 40); run(70); sim::micWaitMs = 120; run(1); sim::micWaitMs = 0; run(70); lift(); run(130);
  CHECK(t.gapMax == 120, "one slow picture while a finger is down: the wait is 120 ms, and says so");
  // one reading that gives nothing in the middle of a touch does not end it when pictures come every 33 ms
  { uint32_t taps0 = t.taps, downs0 = t.downs, silent0 = t.silent;
    touchAt(200, 40); run(70); sim::tMute = 1; run(70); lift(); run(130);
    CHECK(t.downs == downs0 + 1 && t.taps == taps0 + 1 && t.silent == silent0 + 1, "a single reading with no word in mid-touch: counted, and the touch is still one tap"); }
  // P prints the tally and starts it over
  sim::serialOut.clear(); key('P');
  CHECK(said("Touches: 8 fingers down, which made 5 taps, 1 swipes, 1 long presses and 1 pettings; 1 more taps were so quick that only the lift was seen."), "serial key P prints the tally: fingers down, and what they were taken for");
  CHECK(said("A finger was taken as gone 7 times on the touch chip's word and 1 times after 90 ms without word.") && said("The longest wait between two readings of a finger was 120 ms."), "and how the fingers were seen to go, and the longest wait");
  CHECK(t.downs == 0 && t.taps == 0 && t.gapMax == 0, "then it starts over");
  sim::serialOut.clear(); key('P');
  CHECK(!said("Touches:"), "with no touches since, P says nothing about them");
  // off again
  sim::serialOut.clear(); key('3');
  CHECK(!touchLogOn && said("Touch log off."), "key 3 again switches the log off");
  sim::serialOut.clear(); tap(200, 40); CHECK(!said("Touch:") && t.taps == 1, "(nothing printed; still counted)");
  key('3'); boot(); run(300);
  CHECK(!touchLogOn, "and a restart switches it off too");
}

static void t_v1113_strips() {
  CHECK(stripsOnAsShipped, "as the sketch is built the picture is sent in strips (a trial in v0.11.13 and 14, the usual way since v0.11.15)");
  slideBoot(3); slideOn = false;
  wholePictures();                                       // (how a whole picture is cut into strips; runs of rows are v0.11.17's)
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); sim::glassFaults = 0; sim::glassWhy.clear();
  // the canvas as it stands, sent both ways without drawing anything in between
  long usualWrong = 0, stripWrong = 0, frameFaults = 0; int shown = 0;
  auto bothWays = [&]() {
    for (int zoom = 0; zoom < 2; zoom++) {
      viewZoom = zoom; buildMap();
      std::vector<uint16_t> want = glassWanted();
      stripsOn = false; std::fill(sim::glass.begin(), sim::glass.end(), (uint16_t)0xDEAD);
      long f0 = sim::frames; presentFrame();
      usualWrong += glassWrong(want); if (sim::frames != f0 + 1 || sim::gwCalls != 1) frameFaults++;
      uint32_t sumUsual = sim::frameSum;
      stripsOn = true; std::fill(sim::glass.begin(), sim::glass.end(), (uint16_t)0xDEAD);
      f0 = sim::frames; presentFrame();
      stripWrong += glassWrong(want); if (sim::frames != f0 + 1 || sim::gwCalls != 103 || sim::frameSum != sumUsual) frameFaults++;
    }
    viewZoom = false; buildMap(); shown++;
  };
  for (int sc = 0; sc < SC_COUNT; sc++) for (Weather w : { W_CLEAR, W_RAIN, W_SNOW }) { goTo(UI_WORLD); setScene(sc); setWeather(w); labelUntil = 0; run(400); bothWays(); }
  setScene(0); setWeather(W_CLEAR);
  for (UiMode m : { UI_MENU, UI_STATUS, UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) { goTo(m); run(100); if (ui == m) bothWays(); }
  goTo(UI_WORLD); run(100); enterHouse(millis()); run(100); if (ui == UI_HOUSE) bothWays();
  goTo(UI_WORLD); run(100);
  for (int i = 0; i < 240 * 240; i++) cbuf[i] = (uint16_t)(i * 40503u + 977u);   // and a canvas on which no two neighbours are alike
  bothWays();
  for (int i = 0; i < 240 * 240; i++) cbuf[i] = (uint16_t)(((i / 240) << 8) | (i % 240));   // and one where every dot names its own row and column
  bothWays();
  CHECK(shown == SC_COUNT * 3 + 6 + 1 + 2, "(twelve views of the world, the six cards, the house and two test patterns were sent)");
  CHECK(usualWrong == 0, "(the old way, all at once, puts each canvas dot where the map says, whole and zoomed: the check's own idea of the glass holds)");
  if (stripWrong) printf("      %ld dots of the glass differ when sent in strips\n", stripWrong);
  CHECK(stripWrong == 0, "sent in strips, every one of the glass's 169,744 dots is the same as the old way, for all of them, whole and zoomed");
  CHECK(frameFaults == 0, "each is one whole picture: one send the old way, 103 strips the other");
  CHECK(sim::glassFaults == 0, "and nothing went to the screen out of turn");
  // left on while it plays: one whole, right picture per loop
  stripsOn = true; stillOn = false; goTo(UI_WORLD); run(100);   // (every picture sent: not sending an unchanged one is v0.11.14's, checked there)
  { long wrong = 0; int whole = 0;
    for (int i = 0; i < 150; i++) {
      if (i == 40) goTo(UI_MENU);
      if (i == 70) goTo(UI_FRIENDS);
      if (i == 100) goTo(UI_WORLD);
      if (i == 120) { viewZoom = true; buildMap(); }
      long f0 = sim::frames; run(1);
      if (sim::frames == f0 + 1 && sim::gwCalls == 103) whole++;
      wrong += glassWrong(glassWanted());
    }
    viewZoom = false; buildMap();
    CHECK(whole == 150 && wrong == 0 && sim::glassFaults == 0, "left on through the world, the menu, Friends and the zoomed view: 150 loops, 150 whole pictures, every dot right"); }
  stillOn = true; run(100);
  // (the rig does notice the screen being told things out of turn)
  { sim::glassFaults = 0;
    uint8_t two[4] = { 1, 2, 3, 4 };
    tft->writeBytes(two, 4);                                             // dots with no window open
    long a = sim::glassFaults;
    tft->startWrite(); tft->writeAddrWindow(0, 0, OUT_PX, OUT_PX); tft->writeBytes(two, 4); tft->endWrite();   // a picture cut short
    long b = sim::glassFaults;
    tft->startWrite(); tft->writeAddrWindow(2, 0, 8, 1); tft->writeBytes(two, 3); tft->endWrite();            // columns not in fours, half a dot, and short
    CHECK(a == 1 && b == 2 && sim::glassFaults >= 5, "(the rig counts dots sent with no window, a picture cut short, columns not in fours and half a dot)");
    sim::glassFaults = 0; sim::glassWhy.clear(); }
  run(100);
  CHECK(sim::glassFaults == 0, "(and the next pictures go out cleanly)");
  sim::glassOn = false;
}

// ---------- v0.11.14: less work behind a card that covers the glass ----------
static uint64_t mix(uint64_t h, uint64_t v) { h ^= v; h *= 1099511628211ULL; return h; }
static uint64_t bitsOf(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
// The picture and the state of the world, boiled down to one number
static uint64_t worldDigest() {
  uint64_t h = 1469598103934665603ULL;
  for (int i = 0; i < 240 * 240; i++) h = mix(h, cbuf[i]);
  h = mix(h, bitsOf(pet.x)); h = mix(h, (uint64_t)pet.dir); h = mix(h, (uint64_t)pet.mode); h = mix(h, bitsOf(pet.tx)); h = mix(h, (uint64_t)pet.nextAt);
  for (auto& c : clouds) h = mix(h, bitsOf(c.x));
  for (int i = 0; i < NPART; i++) { h = mix(h, bitsOf(parts[i].x)); h = mix(h, bitsOf(parts[i].y)); h = mix(h, bitsOf(parts[i].v)); }
  for (auto& f : fx) { h = mix(h, f.on); h = mix(h, bitsOf(f.x)); h = mix(h, bitsOf(f.y)); h = mix(h, bitsOf(f.life)); }
  h = mix(h, ball.on); h = mix(h, bitsOf(ball.x)); h = mix(h, bitsOf(ball.y));
  h = mix(h, bitsOf(needFood)); h = mix(h, bitsOf(needFun)); h = mix(h, bitsOf(needLove)); h = mix(h, bitsOf(xpF));
  h = mix(h, (uint64_t)weather); h = mix(h, (uint64_t)ui); h = mix(h, (uint64_t)sim::ms); h = mix(h, bitsOf(dayHour));
  return h;
}
// A few minutes of use that goes in and out of every card while the weather turns, mail comes in and things are
// tapped: one digest after every loop, and at the end the next number the random generator would give
static std::vector<uint64_t> cardsScenario(long* hiddenLoops, long* paintedHidden) {
  std::vector<uint64_t> d;
  long hid = 0, painted = 0;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) {
    long p0 = sim::dotsPainted; run(1);
    bool full = cardDepth(ui) >= 2 && slideWas == 0;
    if (full) { hid++; painted += sim::dotsPainted - p0; }
    d.push_back(worldDigest()); } };
  setWeather(W_RAIN); goTo(UI_WORLD); loops(40);
  goTo(UI_FRIENDS); loops(45);
  msgAdd("BBBBBB", MK_SNACK, MSG_UNREAD, epochNow() - 60); loops(20);             // mail comes in while Friends is open
  friendsPick(FR_MAIL); loops(40);
  friendsPick(FR_SEND); loops(30);
  sendKind(MK_WAVE); loops(40);                                                  // something is sent from there
  goTo(UI_WORLD); setWeather(W_STORM); loops(60);
  goTo(UI_LOOK); loops(50);
  setWeather(W_SNOW); loops(30);                                                 // the weather turns behind the card
  goTo(UI_MENU); loops(30);
  menuPick(MI_FRIENDS); loops(40);
  sim::pwrKey = true; run(150); sim::pwrKey = false; loops(50);                  // PWR: home
  setWeather(W_FOG); loops(30);
  enterHouse(millis()); loops(30);
  goTo(UI_WORLD); loops(20);
  goTo(UI_STATUS); loops(25);
  goTo(UI_THREAD); loops(35);
  tap(200, 40); loops(20);
  goTo(UI_SEND); loops(25);
  goTo(UI_WORLD); setWeather(W_CLEAR); loops(60);
  d.push_back((uint64_t)rand());
  if (hiddenLoops) *hiddenLoops = hid;
  if (paintedHidden) *paintedHidden = painted;
  return d;
}
// The same scenario twice from the very same start (a copy of this process runs it one way, then this one the
// other): the place where the two courses first differ, or -1 when every loop's picture and state are the same
static long twoCourses(bool slides, long* hidLoops, long* paintedOn, long* paintedOff) {
  std::string path = sim::dir + "/course_off.bin";
  slideOn = slides;
  fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) {
    hideOn = false;
    long hid = 0, painted = 0;
    std::vector<uint64_t> d = cardsScenario(&hid, &painted);
    d.push_back((uint64_t)hid); d.push_back((uint64_t)painted);
    FILE* f = fopen(path.c_str(), "wb");
    if (f) { fwrite(d.data(), 8, d.size(), f); fclose(f); }
    _exit(0);
  }
  int status = 0; waitpid(pid, &status, 0);
  std::vector<uint64_t> off;
  { FILE* f = fopen(path.c_str(), "rb"); uint64_t v; if (f) { while (fread(&v, 8, 1, f) == 1) off.push_back(v); fclose(f); } }
  hideOn = true;
  long hid = 0, painted = 0;
  std::vector<uint64_t> on = cardsScenario(&hid, &painted);
  if (off.size() != on.size() + 2) return -2;
  if (hidLoops) *hidLoops = hid;
  if (paintedOn) *paintedOn = painted;
  if (paintedOff) *paintedOff = (long)off[off.size() - 1];
  if ((long)off[off.size() - 2] != hid) return -3;
  for (size_t i = 0; i < on.size(); i++) if (on[i] != off[i]) return (long)i;
  return -1;
}
static void t_v1114_hidden() {
  slideBoot(3); slideOn = false;
  CHECK(hideOn && stillOn && !drawOff, "as the sketch is built, the world is not painted behind a card that covers the glass");
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  // which pictures count as covered: the four cards at rest, and nothing else
  { int right = 0;
    for (UiMode m : { UI_WORLD, UI_MENU, UI_STATUS, UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) { goTo(m); run(100); if (worldHidden(millis()) == (m == UI_LOOK || m == UI_FRIENDS || m == UI_THREAD || m == UI_SEND)) right++; }
    goTo(UI_WORLD); run(100); enterHouse(millis()); run(100);
    CHECK(right == 7 && ui == UI_HOUSE && !worldHidden(millis()), "Character, Friends, the mail and the things to send cover the glass; the world, the menu, the status card and the house do not");
    goTo(UI_WORLD); run(100); }
  // far fewer dots are painted, and the sky is one of the things left out
  { long on = 0, off = 0;
    goTo(UI_FRIENDS); run(100);
    sim::dotsPainted = 0; pictures(10); on = sim::dotsPainted;
    hideOn = false; sim::dotsPainted = 0; pictures(10); off = sim::dotsPainted; hideOn = true;
    printf("      Friends, ten pictures: %ld dots painted with the world left out, %ld with it painted\n", on, off);
    CHECK(on > 10 * 57600 && off - on >= 10 * 57600, "on Friends at least a whole canvas fewer dots are painted per picture (the sky alone is one), and the card still paints every dot");
    goTo(UI_WORLD); run(100);
    sim::dotsPainted = 0; pictures(10); on = sim::dotsPainted;
    hideOn = false; sim::dotsPainted = 0; pictures(10); off = sim::dotsPainted; hideOn = true;
    CHECK(on > 10 * 57600 && labs(on - off) < 3000, "in the world itself nothing is left out"); }
  // the card really does paint every dot: a canvas scribbled on beforehand shows none of the scribble
  { int left = 0;
    for (UiMode m : { UI_LOOK, UI_FRIENDS, UI_THREAD, UI_SEND }) {
      goTo(m); run(100);
      for (int i = 0; i < 240 * 240; i++) cbuf[i] = 0xB5A7;
      pictures(1);
      for (int i = 0; i < 240 * 240; i++) if (cbuf[i] == 0xB5A7) left++;
    }
    CHECK(left == 0, "each of the four cards paints every dot of the canvas (a scribble put there first is gone after one picture)");
    goTo(UI_WORLD); run(100); }
  // with painting switched off, not one of the drawing helpers changes a dot (and with it on, each one does)
  { goTo(UI_WORLD); run(100);
    const size_t BYTES = 240 * 240 * 2;
    std::vector<uint16_t> blank(240 * 240, 0x1234);
    const Col red = { 255, 40, 40 };
    struct H { const char* name; void (*go)(Col); };
    const H helpers[] = {
      { "fRect", [](Col c) { fRect(40, 40, 60, 30, c); } }, { "fCirc", [](Col c) { fCirc(120, 120, 20, c); } }, { "oCirc", [](Col c) { oCirc(120, 120, 20, c); } },
      { "fEll", [](Col c) { fEll(120, 120, 30, 12, c); } }, { "fRR", [](Col c) { fRR(40, 40, 80, 40, 8, c); } }, { "fTri", [](Col c) { fTri(60, 60, 120, 60, 90, 120, c); } },
      { "fArc", [](Col c) { fArc(120, 120, 20, 30, 0, 180, c); } }, { "dot", [](Col c) { dot(100, 100, c); } }, { "ln", [](Col c) { ln(20, 20, 200, 180, c); } },
      { "lnThick", [](Col c) { lnThick(20, 30, 200, 190, c); } }, { "band", [](Col c) { band([](int) { return 150.0f; }, c); } },
      { "blendPx", [](Col c) { for (int x = 50; x < 90; x++) blendPx(x, 77, (int)c.r, (int)c.g, (int)c.b, 200); } }, { "textAt", [](Col c) { canvas.setFont(&fonts::Font2); textAt("Hello", 120, 120, c); } },
    };
    int quiet = 0, paints = 0; std::string loud;
    for (const H& h : helpers) {
      memcpy(cbuf, blank.data(), BYTES); drawOff = true; h.go(red); drawOff = false;
      if (memcmp(cbuf, blank.data(), BYTES) == 0) quiet++; else loud += std::string(" ") + h.name;
      memcpy(cbuf, blank.data(), BYTES); h.go(red);
      if (memcmp(cbuf, blank.data(), BYTES) != 0) paints++;
    }
    if (!loud.empty()) printf("      painted although painting was off:%s\n", loud.c_str());
    CHECK(quiet == 13 && paints == 13, "the thirteen drawing helpers (boxes, circles, lines, the ground's bands, blended dots, text): each paints when painting is on and changes nothing when it is off");
    run(100); }
  // nothing at all of the world is painted there: in every picture the loop paints exactly as many dots as the card
  // paints by itself, whatever is going on behind it (by day and by night: four scenes, eight kinds of weather, a
  // bolt of lightning in the storm, the stars, and the creature asleep at home with its z's drifting up)
  { long extra[2][2] = { { 0, 0 }, { 0, 0 } }; int asleepAtHome = 0, samples = 0; long least = 1L << 40;
    for (int pass = 0; pass < 2; pass++) {
      hideOn = pass == 0;
      for (int night = 0; night < 2; night++) {
        goTo(UI_WORLD); setHour(night ? 23.5f : 12.0f); run(3000);
        for (int sc = 0; sc < SC_COUNT; sc++) {
          ui = UI_WORLD; setScene(sc); setWeather(W_CLEAR); labelUntil = 0;
          if (night) { pet.nextAt = millis(); run(45000); }                    // (a change of scene puts it outside, awake: give it time to go back to bed)
          for (Weather w : { W_CLEAR, W_RAIN, W_SNOW, W_FOG, W_STORM, W_WIND, W_DUST, W_HOT }) {
            ui = UI_WORLD; setWeather(w); labelUntil = 0; run(100);
            goTo(UI_THREAD); labelUntil = 0; run(100);
            for (int i = 0; i < 4; i++) {
              if (w == W_STORM) flashUntil = millis() + 400;
              sim::dotsPainted = 0; pictures(1); long inLoop = sim::dotsPainted;
              sim::dotsPainted = 0; drawScreen(UI_THREAD, millis()); long own = sim::dotsPainted;   // the mail by itself, painted once more over the same picture
              extra[pass][night] += labs(inLoop - own); samples++;
              if (pass == 1 && inLoop - own < least) least = inLoop - own;
              if (night && petInside && pet.mode == P_SLEEP) asleepAtHome++;
            }
          }
        }
      }
    }
    hideOn = true; goTo(UI_WORLD); setHour(12); setScene(0); setWeather(W_CLEAR); pet.nextAt = millis(); run(3000);
    printf("      the mail, %d pictures: dots painted beyond the card's own: by day %ld, by night %ld; with the world painted never fewer than %ld more; asleep at home in %d of the night's\n", samples / 2, extra[0][0], extra[0][1], least, asleepAtHome / 2);
    CHECK(asleepAtHome >= samples / 4, "(by night the creature is asleep in its house behind the card in most of those pictures)");
    CHECK(extra[0][0] == 0 && extra[0][1] == 0, "under the mail, by day and by night, over every scene and eight kinds of weather: every picture paints exactly the card's own dots and not one of the world's");
    CHECK(least >= 57600, "(with the world painted, every one of those pictures paints at least a canvas more)"); }
  // the whole course of the toy is the same, picture for picture and state for state, with the world painted or not
  { long hid = 0, pOn = 0, pOff = 0;
    long at = twoCourses(false, &hid, &pOn, &pOff);
    printf("      course: %ld loops behind a full card; dots painted in them: %ld left out, %ld painted\n", hid, pOn, pOff);
    if (at != -1) printf("      the two courses differ first at loop %ld\n", at);
    CHECK(at == -1, "a few minutes in and out of every card, with rain, storm, snow, fog, mail coming in and a wave sent: every loop's picture and the world's state are the same as with the world painted");
    CHECK(hid > 300 && pOff - pOn > hid * 57600, "and in the loops behind a full card more than a canvas of dots is saved each time"); }
}
static void t_v1114_hidden_slides() {
  slideBoot(3);
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  // with slides switched on: while a card is on its way the world shows above it, so it has to be painted
  slideOn = true; goTo(UI_WORLD); run(100);
  { goTo(UI_FRIENDS); int seen = 0, hiddenWhileMoving = 0;
    for (int i = 0; i < 12; i++) { bool h = worldHidden(millis()); run(1); if (slideWas) { seen++; if (h) hiddenWhileMoving++; } }
    CHECK(seen >= 3 && hiddenWhileMoving == 0 && worldHidden(millis()), "with slides on, the world counts as showing in every picture in which the card is still moving, and as covered once it rests"); }
  goTo(UI_WORLD); run(300);
  long hid = 0, pOn = 0, pOff = 0;
  long at = twoCourses(true, &hid, &pOn, &pOff);
  if (at != -1) printf("      the two courses differ first at loop %ld\n", at);
  CHECK(at == -1, "and the same few minutes with slides on: every loop's picture and state the same, world painted or not");
  CHECK(hid > 200 && pOff - pOn > hid * 57600, "(with the saving in the loops where the card is at rest)");
}

static void t_v1114_still() {
  slideBoot(3); slideOn = false;
  wholePictures();                                       // (v0.11.14's shortcut is for pictures sent whole, key 2's way: with only the changed
                                                         //  rows sent, as built since v0.11.17, the rows' own sums do this, and v0.11.17's checks cover it)
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  // the sum that stands for a picture
  { for (int i = 0; i < 240 * 240; i++) cbuf[i] = (uint16_t)(i * 40503u + 977u);
    uint64_t a = canvasSum();
    cbuf[1234] ^= 1; uint64_t b = canvasSum(); cbuf[1234] ^= 1;
    std::swap(cbuf[100], cbuf[20000]); uint64_t c = canvasSum(); std::swap(cbuf[100], cbuf[20000]);
    uint16_t first = cbuf[0]; memmove(cbuf, cbuf + 1, (240 * 240 - 1) * 2); cbuf[240 * 240 - 1] = first; uint64_t e = canvasSum();
    CHECK(a != b && a != c && a != e && b != c, "the sum of a picture changes when one dot changes by the least amount, when two dots change places, and when everything moves along by one"); }
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); sim::glassFaults = 0; sim::glassWhy.clear();
  long wrong = 0;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) { run(1); wrong += glassWrong(glassWanted()); } };
  // a card with nothing moving on it: sent once, then left alone
  goTo(UI_WORLD); loops(10);
  goTo(UI_THREAD); loops(3); paceClear();
  { long f0 = sim::frames; loops(30);
    CHECK(sim::frames == f0 && pace[UI_THREAD].n == 30 && pace[UI_THREAD].unsent == 30, "the mail, with nothing changing: thirty loops and not one picture sent");
    CHECK(pace[UI_THREAD].part[PP_STRETCH] == 0 && pace[UI_THREAD].part[PP_SEND] == 0, "so no time goes on stretching or sending");
    CHECK(wrong == 0, "and the glass shows the mail all the while"); }
  // the moment something on it changes, it is sent
  { long f0 = sim::frames; msgAdd("BBBBBB", MK_BALL, MSG_UNREAD, epochNow() - 5); loops(1);
    CHECK(sim::frames == f0 + 1 && wrong == 0, "a message comes in: the very next picture is sent");
    f0 = sim::frames; loops(10);
    CHECK(sim::frames == f0 && wrong == 0, "and then it rests again"); }
  // the same canvas looks different on the glass once the view is zoomed: it has to go again
  { long f0 = sim::frames; viewZoom = true; buildMap(); loops(1);
    CHECK(sim::frames == f0 + 1 && wrong == 0, "the picture style is switched (key z): sent again, though the canvas is the same");
    viewZoom = false; buildMap(); loops(2); CHECK(wrong == 0, "(and back)"); }
  // whichever way pictures are sent
  { stripsOn = false; long f0 = sim::frames; loops(8); long sentOld = sim::frames - f0;
    stripsOn = true; f0 = sim::frames; loops(8);
    CHECK(sentOld == 0 && sim::frames == f0 && wrong == 0, "switching between strips and the old way sends nothing by itself: the glass already has the picture"); }
  // leaving and coming back: the world's pictures in between mean the card has to be sent afresh
  { goTo(UI_WORLD); loops(5); long f0 = sim::frames; goTo(UI_THREAD); loops(4);
    CHECK(sim::frames == f0 + 1 && wrong == 0, "back from the world to the same mail: sent once more, then left alone"); }
  // every screen, in and out, with a label over a card and a card that moves by itself
  { goTo(UI_FRIENDS); loops(20); friendNoteSet("Slow down!", 400); loops(20);
    goTo(UI_LOOK); loops(30); goTo(UI_SEND); loops(15); goTo(UI_MENU); loops(15); goTo(UI_STATUS); loops(15);
    goTo(UI_WORLD); loops(15); enterHouse(millis()); loops(15); goTo(UI_WORLD); loops(10);
    key('1'); wrong += glassWrong(glassWanted()); key('2'); wrong += glassWrong(glassWanted()); goTo(UI_FRIENDS); loops(20); key('1'); loops(5); key('2'); loops(5);
    CHECK(wrong == 0 && sim::glassFaults == 0, "through every screen, with a note on a card, the Character screen's creature moving, and both ways of sending: after every loop the glass shows exactly the canvas"); }
  // the world, the menu, the status card and the house are always sent
  { int always = 0;
    for (UiMode m : { UI_WORLD, UI_MENU, UI_STATUS }) { goTo(m); loops(3); long f0 = sim::frames; loops(10); if (sim::frames == f0 + 10) always++; }
    goTo(UI_WORLD); loops(3); enterHouse(millis()); loops(3); long f0 = sim::frames; loops(10); if (sim::frames == f0 + 10) always++;
    CHECK(always == 4 && wrong == 0, "the world, the menu, the status card and the house: a picture sent in every loop, as before");
    goTo(UI_WORLD); loops(3); }
  sim::glassOn = false;
  // the stopwatch says so
  sim::usPerCall = 100; goTo(UI_THREAD); run(200); paceClear(); pictures(10); sim::serialOut.clear(); key('P');
  CHECK(said("the mail: 0 ms on average, 0 at most, over 10 pictures (10 of them not sent again: nothing had changed)"), "serial key P: how many of a screen's pictures were not sent again");
  CHECK(said("cards 0.1, dimming 0.0, comparing 0.1, stretching 0.0, sending 0.0, the rest 0.1"), "and the comparing has its own figure, with nothing under stretching and sending");
  sim::usPerCall = 0;
  // serial key 4: both shortcuts off, to compare
  goTo(UI_THREAD); run(200); sim::serialOut.clear(); key('4');
  CHECK(!hideOn && !stillOn && said("the world is painted and every picture is sent"), "serial key 4 switches both shortcuts off");
  { paceClear(); long f0 = sim::frames; long p0 = sim::dotsPainted; pictures(10);
    CHECK(sim::frames == f0 + 10 && pace[UI_THREAD].unsent == 0 && sim::dotsPainted - p0 > 10 * 2 * 57600, "then every picture is sent and the world is painted under the mail again"); }
  sim::serialOut.clear(); key('P'); CHECK(said("The shortcuts behind full cards are off (key 4)."), "P says when they are off");
  sim::serialOut.clear(); key('4');
  CHECK(hideOn && stillOn && said("not painted, and an unchanged picture is not sent again"), "key 4 again switches them back on");
  key('4'); boot(); run(300);
  CHECK(hideOn && stillOn, "and a restart always begins with them on");
}

// ---------- v0.11.18: the diary's first day ----------
// The clock is set before the weather report that brings the time zone. A unit that has never had a zone counts its
// days from Greenwich until then.
static int dayLinesFor(uint16_t day) { int n = 0; for (int i = 0; i < dDays.n; i++) if (dDays.d[i].day == day) n++; return n; }
static int boopsInAll() { int n = 0; for (int i = 0; i < dDays.n; i++) n += dDays.d[i].boops; return n; }
static void newOwner() { sim::portalUser = true; sim::portalOwner = "Sam"; sim::portalPet = 3; sim::portalPetName = "Biscuit"; }
static void quiet() { noNaps = true; nextHideAt = millis() + 10 * 3600000UL; }
static void waitForZone() { for (int i = 0; i < 600 && !zoneOK; i++) run(1000); run(3000); }

static void t_v1118_evening() {                             // a new unit, 8 pm on Christmas Day, and the weather does not answer at first
  onBattery();
  setDate(12, 25); setHour(20.0f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;         // the place and the weather do not get through; the clock does
  boot(); run(3000); quiet();
  boopIt(); boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  CHECK(everSetUp && diaryOn && timeOK && !zoneOK && utcOffset == 0 && !haveWx && greenwich == here + 1,
        "(a new unit set up at 8 pm, seven hours west of Greenwich: it knows the time, has no time zone yet, and Greenwich is already on tomorrow)");
  CHECK(dDays.n == 1 && dDays.d[0].day == greenwich && dDays.d[0].boops == 2, "until its first weather report it can only count days from Greenwich: its first moments are on tomorrow's line");
  uint32_t met = dCore.first[EV_MET]; int notes = dLog.n;
  sim::plainWorks = true; sim::httpsWorks = true;
  waitForZone();
  CHECK(zoneOK && utcOffset == sim::wxUtcOff && haveWx, "(a later try gets through: its first weather report, and with it its time zone)");
  CHECK(dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 2 && !(dDays.d[0].flags & DF_GUESS), "that line is now today's, with what was on it");
  boopIt();
  CHECK(dDays.n == 1 && dDays.d[0].boops == 3 && diaryDaysInOrder(), "and the evening goes on on the same line: one line for the day, where there were two, the later day first");
  CHECK(dCore.first[EV_MET] == met && !anyGuess() && dLog.n >= notes, "the dated moments keep their times, and nothing is a guess");
  run(40000);
  if (!((dDays.d[0].flags & DF_SPECIAL) && dCore.count[EV_HOLIDAY] == 1)) printf("      special flag %d, holidays counted %d, notes %d\n", (int)(dDays.d[0].flags & DF_SPECIAL), (int)dCore.count[EV_HOLIDAY], noteCount(EV_HOLIDAY));
  CHECK((dDays.d[0].flags & DF_SPECIAL) && dCore.count[EV_HOLIDAY] == 1 && noteCount(EV_HOLIDAY) == 1, "it is Christmas Day there, and the line says so, once");
  saveCare(); diarySave(true);
  sim::nvs["t_day"] = std::to_string((int)here); sim::nvs["t_met"] = std::to_string(met); sim::nvsSave();
}
static void t_v1118_evening_again() {                       // a restart later the same evening
  onBattery();
  boot();
  bool zoneAtStart = zoneOK && utcOffset == sim::wxUtcOff;  // (before any visit to the internet)
  run(3000); quiet();
  uint16_t here = (uint16_t)atoi(sim::nvs["t_day"].c_str());
  CHECK(diaryOn && zoneAtStart && zoneOK && !wantZoneFirst, "after a restart it has its time zone from the start");
  CHECK(dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 3 && !dDaysDirty, "and the one line for its first day, as saved: a list in order is not written again at start-up");
  CHECK(dCore.first[EV_MET] == (uint32_t)strtoul(sim::nvs["t_met"].c_str(), nullptr, 10) && dCore.count[EV_HOLIDAY] == 1, "the day they met and Christmas are as they were");
  boopIt(); run(40000);
  CHECK(dDays.n == 1 && dDays.d[0].boops == 4 && dCore.count[EV_HOLIDAY] == 1 && noteCount(EV_HOLIDAY) == 1, "a boop goes on that line, and Christmas is not marked twice");
  // the weather failing and coming back changes nothing now that it has a zone
  sim::plainWorks = false; sim::httpsWorks = false; key('r'); run(20000);
  sim::plainWorks = true; sim::httpsWorks = true; key('r'); run(20000);
  CHECK(dDays.n == 1 && dDays.d[0].day == here && !wantZoneFirst, "a weather report that fails and one that follows move nothing: only the first time zone ever does");
  saveCare(); diarySave(true);
}
static void t_v1118_wrap() {                                // gift-wrapped
  onBattery();
  boot(); run(3000); quiet();
  key('G'); run(1000); key('G');
  CHECK(halted && !sim::nvs.count("utcOff") && !sim::nvs.count("ddays"), "the gift-wrap reset forgets the time zone with everything else, and the diary");
}
static void t_v1118_new_owner() {                           // the new owner's first evening, two days later
  onBattery();
  setDate(12, 27); setHour(21.0f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;
  boot(); run(3000); quiet();
  boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  CHECK(everSetUp && timeOK && !zoneOK && dDays.n == 1 && dDays.d[0].day == greenwich && greenwich == here + 1, "(a gift-wrapped unit set up by its new owner at 9 pm: like new, it has no time zone until its first weather report)");
  sim::plainWorks = true; sim::httpsWorks = true;
  waitForZone(); boopIt();
  CHECK(zoneOK && dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 2 && dCore.count[EV_MET] == 1, "and its first evening is one line, under the day it is there");
}

static void t_v1118_gap() {                                 // the seconds between the clock and the weather report, taken apart by hand
  onBattery();
  setDate(12, 20); setHour(21.5f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false; sim::ntpWorks = false;      // at set-up nothing answers, the clock included
  boot(); run(3000); quiet();
  boopIt();
  CHECK(everSetUp && diaryOn && !timeOK && !zoneOK && dDays.n == 1 && (dDays.d[0].flags & DF_GUESS), "(set up with nothing answering: no clock, and its first line's date is a guess)");
  // a later visit as the internet task makes it, one request after another, while the main loop goes on drawing and counting.
  // (The rig makes a whole visit in one step, which is why no check saw this before v0.11.18.)
  bool hadWifi = haveWifi; haveWifi = false;                // (no visit of its own meanwhile)
  sim::ntpWorks = true; sim::plainWorks = true; sim::httpsWorks = true;
  WiFi.mode(WIFI_STA); WiFi.begin();
  syncClock();                                              // first the clock...
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  CHECK(sim::wifiConnected && timeOK && !zoneOK && greenwich == here + 1, "(the clock is set; the weather report with the time zone is still to come)");
  boopIt(); boopIt();                                       // ...and in the seconds before the weather report, two boops
  CHECK(dDays.n == 2 && boopsInAll() == 3 && dayLinesFor(greenwich) == 1, "what happens in those seconds goes on a line for Greenwich's day, which is tomorrow here");
  bool ok = refreshFromInternet();                          // ...then the place and the weather
  applyNetResults(); wifiOff();                             // and the main loop takes in what the visit brought
  haveWifi = hadWifi;
  CHECK(ok && zoneOK && utcOffset == sim::wxUtcOff, "(the weather report is in, with the time zone)");
  if (!(dDays.n == 1 && dDays.d[0].day == here)) { printf("      day lines:"); for (int i = 0; i < dDays.n; i++) printf(" %u%s (%d boops)", (unsigned)dDays.d[i].day, (dDays.d[i].flags & DF_GUESS) ? "?" : "", (int)dDays.d[i].boops); printf("; here it is day %u\n", (unsigned)here); }
  CHECK(dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 3 && !anyGuess(), "one line for the evening, under today's date, with the boop from before the clock was set and the two from before the weather report");
  boopIt(); run(2000);
  CHECK(dDays.n == 1 && dDays.d[0].boops == 4, "and it goes on there");
}

static void t_v1118_gap2() {                                // the weather report is in, and the visit goes on for a few seconds more
  onBattery();
  setDate(12, 20); setHour(21.5f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;         // at set-up the clock answers, the place and the weather do not
  boot(); run(3000); quiet();
  boopIt(); boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  CHECK(timeOK && !zoneOK && dDays.n == 1 && dDays.d[0].day == greenwich && greenwich == here + 1 && !anyGuess(), "(set up at 9:30 pm with a clock and no time zone: one line, under Greenwich's day)");
  bool hadWifi = haveWifi; haveWifi = false;
  sim::plainWorks = true; sim::httpsWorks = true;
  WiFi.mode(WIFI_STA); WiFi.begin();
  bool where = locateByInternet(), wx = fetchWeather();     // a later visit: the place, then the weather report with the time zone...
  CHECK(where && wx && zoneOK && utcOffset == sim::wxUtcOff && wantZoneFirst, "(the report is in; the visit is not over, so the main loop has not been told yet)");
  boopIt();                                                 // ...and while the visit goes on (friends, the update check), a boop
  CHECK(dDays.n == 2 && dDays.d[0].day == greenwich && dDays.d[1].day == here && !diaryDaysInOrder(), "it goes on a new line under today's date, after the line under tomorrow's: as every version before left them");
  applyNetResults(); wifiOff(); haveWifi = hadWifi;         // the visit is over
  if (!(dDays.n == 1 && dDays.d[0].day == here)) { printf("      day lines:"); for (int i = 0; i < dDays.n; i++) printf(" %u%s (%d boops)", (unsigned)dDays.d[i].day, (dDays.d[i].flags & DF_GUESS) ? "?" : "", (int)dDays.d[i].boops); printf("; here it is day %u\n", (unsigned)here); }
  CHECK(!wantZoneFirst && dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 3 && diaryDaysInOrder(), "when the visit is over the two lines are one, under today's date, with all three boops");
}
static void t_v1118_guess() {                               // a day whose date is a guess is not this fix's to move
  onBattery();
  setDate(12, 20); setHour(20.0f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;
  boot(); run(3000); quiet();
  boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  DiaryDay g; memset(&g, 0, sizeof(g)); g.day = greenwich; g.flags = DF_GUESS; g.pets = 9;       // as a run without a clock might have left one
  dDays.d[dDays.n++] = g;
  CHECK(dDays.n == 2 && dDays.d[0].day == greenwich && !(dDays.d[0].flags & DF_GUESS) && greenwich == here + 1, "(a line under Greenwich's day, and beside it a line whose date is a guess, for the same day)");
  sim::plainWorks = true; sim::httpsWorks = true;
  waitForZone();
  CHECK(zoneOK && dDays.n == 2 && dDays.d[0].day == here && dDays.d[0].boops == 1 && dDays.d[1].day == greenwich && (dDays.d[1].flags & DF_GUESS) && dDays.d[1].pets == 9,
        "its first time zone moves the line whose date was known, and leaves the guessed one exactly as it was");
  CHECK(!dDaysDirty, "and the day list is written to the settings store at once");
  sim::nvsLoad(); sim::nvs["t_day"] = std::to_string((int)here); sim::nvsSave();
}                                                           // (switched off here, with nothing else having happened)
static void t_v1118_guess_again() {
  onBattery();
  boot();
  uint16_t here = (uint16_t)atoi(sim::nvs["t_day"].c_str());
  CHECK(diaryOn && zoneOK && dDays.n == 2 && dDays.d[0].day == here && dDays.d[0].boops == 1 && dDays.d[1].day == here + 1 && (dDays.d[1].flags & DF_GUESS),
        "switched off straight after, and on again: the line is under today's date in what was saved");
}
static void t_v1118_morning() {                             // a new unit in the morning: Greenwich and here agree on the day
  onBattery();
  setDate(12, 21); setHour(10.0f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;
  boot(); run(3000); quiet();
  boopIt(); boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff);
  CHECK(timeOK && !zoneOK && diaryDayAt(now, 0) == here && dDays.n == 1 && dDays.d[0].day == here, "(a new unit set up at 10 am: Greenwich is on the same day, so its line is right from the start)");
  diarySave(true); bool clean = !dDaysDirty;
  sim::plainWorks = true; sim::httpsWorks = true;
  waitForZone();
  CHECK(zoneOK && dDays.n == 1 && dDays.d[0].day == here && dDays.d[0].boops == 2 && clean && !dDaysDirty, "its first time zone moves nothing, and the list is not written again for it");
  saveCare(); diarySave(true);
}
static void t_v1118_trip() {                                // the same unit, late that evening, taken two time zones east
  onBattery();
  setHour(23.5f);
  boot(); run(3000); quiet();
  boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, -25200);
  CHECK(zoneOK && utcOffset == -25200 && dDays.d[dDays.n - 1].day == here, "(11:30 pm at home, its zone known)");
  int n0 = dDays.n;
  sim::wxUtcOff = -18000; key('r'); run(20000);             // the next weather report says it is 1:30 am where it is now: tomorrow
  CHECK(utcOffset == -18000 && !wantZoneFirst && dDays.n == n0 && dDays.d[n0 - 1].day == here, "a known time zone that changes moves no line: what was filed under the day at home stays there");
  boopIt();
  CHECK(dDays.n == n0 + 1 && dDays.d[n0].day == here + 1 && dDays.d[n0].boops == 1 && diaryDaysInOrder(), "and what happens next goes under the day where it is now, in order");
  int before = dDays.d[n0 - 1].boops;
  sim::wxUtcOff = -25200; key('r'); run(20000);             // and home again within the hour: there it is still today
  CHECK(utcOffset == -25200 && !wantZoneFirst && dDays.n == n0 + 1 && dDays.d[n0].day == here + 1 && dDays.d[n0].boops == 1 && dDays.d[n0 - 1].day == here && dDays.d[n0 - 1].boops == before,
        "back west over midnight: Greenwich has nothing to do with it, and both lines stay as they are");
  boopIt();
  CHECK(dDays.n == n0 + 1 && dDays.d[n0 - 1].boops == before + 1 && diaryDaysInOrder(), "what happens now goes on today's line, which is still there");
}
static void t_v1118_repair() {                              // a day list an earlier version left out of order
  onBattery();
  sim::wxUtcOff = -25200; setDate(12, 23); setHour(19.0f);  // home again, two evenings later
  boot(); run(20000); quiet();
  boopIt();
  uint16_t today = diaryDayOf(simNow());
  int n0 = dDays.n - 1;                                     // (the lines before today's)
  CHECK(utcOffset == -25200 && n0 >= 1 && dDays.d[n0].day == today && dDays.d[n0].boops == 1, "(a line for today)");
  // as v0.11.17 and before left a first evening: tomorrow's line with the first moments on it, then today's
  DiaryDay a; memset(&a, 0, sizeof(a)); a.day = (uint16_t)(today + 1); a.boops = 2;
  DiaryDay b = dDays.d[n0]; b.boops = 5; b.pets = 1;
  dDays.d[n0] = a; dDays.d[dDays.n++] = b;
  int boops = boopsInAll();
  CHECK(!diaryDaysInOrder() && dDays.n == n0 + 2, "(a saved day list with a later day before an earlier one, as the fault left it)");
  dDaysDirty = true; diarySave(true);
  sim::nvsLoad(); sim::nvs["t_n"] = std::to_string(n0); sim::nvs["t_boops"] = std::to_string(boops); sim::nvs["t_today"] = std::to_string((int)today); sim::nvsSave();
}
static void t_v1118_repaired() {
  onBattery();
  sim::wxUtcOff = -25200;
  boot();
  bool dirtyAtStart = dDaysDirty;
  run(3000); quiet();
  int n0 = atoi(sim::nvs["t_n"].c_str()); uint16_t today = (uint16_t)atoi(sim::nvs["t_today"].c_str());
  if (!(dDays.n == n0 + 2 && diaryDaysInOrder())) { printf("      day lines:"); for (int i = 0; i < dDays.n; i++) printf(" %u (%d boops)", (unsigned)dDays.d[i].day, (int)dDays.d[i].boops); printf("; today %u, n0 %d\n", (unsigned)today, n0); }
  CHECK(diaryOn && dDays.n == n0 + 2 && diaryDaysInOrder() && dDays.d[n0].day == today && dDays.d[n0].boops == 5 && dDays.d[n0].pets == 1 && dDays.d[n0 + 1].day == today + 1 && dDays.d[n0 + 1].boops == 2,
        "at start-up the list is put in order: today first, then tomorrow, each line with what it held");
  CHECK(dirtyAtStart && boopsInAll() == atoi(sim::nvs["t_boops"].c_str()), "nothing is lost, and the list is marked to be written again");
  boopIt();
  CHECK(dDays.n == n0 + 2 && dDays.d[n0].boops == 6 && diaryDaysInOrder(), "a boop goes on today's line");
  diarySave(true);
  CHECK(!dDaysDirty, "(written)");
}
static void t_v1118_repaired_again() {
  onBattery();
  sim::wxUtcOff = -25200;
  boot();
  CHECK(diaryOn && diaryDaysInOrder() && !dDaysDirty, "the next start finds it in order and writes nothing");
}

static void t_v1118_east() {                                // east of Greenwich, in the small hours: Greenwich is still on yesterday
  onBattery();
  sim::wxUtcOff = 9 * 3600;
  setDate(12, 22); setHour(3.0f);
  newOwner();
  sim::plainWorks = false; sim::httpsWorks = false;
  boot(); run(3000); quiet();
  boopIt(); boopIt();
  uint32_t now = simNow(); uint16_t here = diaryDayAt(now, sim::wxUtcOff), greenwich = diaryDayAt(now, 0);
  CHECK(timeOK && !zoneOK && greenwich + 1 == here && dDays.n == 1 && dDays.d[0].day == greenwich, "(a new unit set up at 3 am, nine hours east of Greenwich: its first line is under yesterday's date)");
  sim::plainWorks = true; sim::httpsWorks = true;
  waitForZone(); run(5000);                                 // (its first weather is a dated moment, which begins today's line; at 3 am it is off to bed)
  CHECK(zoneOK && utcOffset == 9 * 3600 && dDays.n == 2 && dDays.d[0].day == greenwich && dDays.d[0].boops == 2 && dDays.d[1].day == here && diaryDaysInOrder(),
        "that line is left where it is (some of a line like it may really have been yesterday), and today's follows it, in order");
}

// =====================================================================
struct Test { const char* name; std::vector<void (*)()> boots; };
// ---------- v0.11.15: strips from the start, a finger gone after 90 ms without word, the gear, and the rows trial ----------
// What has gone to the screen: whole pictures, part pictures (windows less than the whole glass), and the rows in those
struct Sent { long whole, bands, rows; };
static Sent sentNow() { return { sim::frames, sim::bands, sim::bandRows }; }
static Sent operator-(const Sent& a, const Sent& b) { return { a.whole - b.whole, a.bands - b.bands, a.rows - b.rows }; }
static int screenRowsOf(int sy) { int n = 0; for (int dy = 0; dy < OUT_PX; dy++) if (mapXY[dy] == sy) n++; return n; }

static void t_v1115_strips() {
  CHECK(stripsOnAsShipped, "as the sketch is built the picture is sent in strips");
  slideBoot(3); slideOn = false;
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); run(100);
  CHECK(stripsOn, "and so it is after a start");
  wholePictures();                                       // (whole pictures, to count the strips of each; since v0.11.17 only the changed rows go)
  CHECK(STRIP_ROWS == 4 && sizeof(stripBuf) == 4 * 412 * 2 && OUT_PX % STRIP_ROWS == 0, "a strip is four screen rows (3.3 KB of the fast memory), and 103 of them make the glass");
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); sim::glassFaults = 0; sim::glassWhy.clear();
  long wrong = 0; int whole = 0, looped = 0;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) { long f0 = sim::frames; run(1); looped++; if (sim::frames == f0 + 1 && sim::gwCalls == 103) whole++; wrong += glassOff(); } };
  goTo(UI_WORLD); loops(20); goTo(UI_MENU); loops(10); goTo(UI_STATUS); loops(10); goTo(UI_WORLD); loops(3); enterHouse(millis()); loops(10);
  CHECK(looped == 53 && whole == 53 && wrong == 0 && sim::glassFaults == 0, "the world, the menu, the status card and the house: every loop one whole picture in 103 strips, every dot right");
  // the screens drawn outside the loop go the same way
  { long f0 = sim::frames; drawSetupScreen("On your phone, join WiFi:", "Companion-ABCD", "then follow the page");
    bool a = sim::frames == f0 + 1 && sim::gwCalls == 103 && glassOff() == 0;
    f0 = sim::frames; otaScreen("Learning new tricks", 40);
    bool b = sim::frames == f0 + 1 && sim::gwCalls == 103 && glassOff() == 0;
    CHECK(a && b && sim::glassFaults == 0, "the setup screen and the update screen go out in strips too, whole and right"); }
  // key 1 sends the same picture the old way, to compare; key 2 goes back
  goTo(UI_WORLD); run(200);
  { key('1'); long f0 = sim::frames; run(1); bool one = !stripsOn && sim::frames == f0 + 1 && sim::gwCalls == 1 && glassOff() == 0;
    key('2'); f0 = sim::frames; run(1); bool strips = stripsOn && sim::frames == f0 + 1 && sim::gwCalls == 103 && glassOff() == 0;
    CHECK(one && strips, "serial key 1 sends the picture the old way, in one piece; key 2 goes back to 103 strips; the glass is right both ways"); }
  // the start itself: the first picture a unit ever sends is in strips
  sim::glassOn = false;
  { key('1'); long f0 = sim::frames; boot();
    CHECK(stripsOn && sim::frames > f0 && sim::gwCalls == 103 && sim::glassFaults == 0, "a restart with the old way switched on: back in strips, from the very first picture"); }
}

static void t_v1115_touch() {
  slideBoot(3); slideOn = false; run(100);
  const TouchTally& t = touchTally;
  CHECK(TOUCH_GONE_MS == 90, "a finger the touch chip has said nothing about for 90 ms has gone (150 until v0.11.15)");
  // The finger leaves and the chip never says so. How many readings give nothing before it is taken as gone, and how
  // long after the last word that is, with pictures this many ms apart (a slow microphone makes a picture take longer).
  auto gone = [&](unsigned long pictureMs, long& afterMs) {
    goTo(UI_WORLD); parkPet(80); run(200);
    sim::micWaitMs = pictureMs > 33 ? pictureMs : 0;
    touchAt(200, 40); run(1); run(1);
    unsigned long last = tp.lastSeen;
    sim::tDown = false;
    int n = 0; afterMs = -1;
    while (tp.down && n < 40) { unsigned long at = millis(); run(1); n++; if (!tp.down) afterMs = (long)(at - last); }
    sim::micWaitMs = 0; run(200);
    return n;
  };
  { long ms33, ms53, ms75, ms111, ms45; uint32_t timeouts0 = t.timeouts, taps0 = t.taps;
    int n33 = gone(33, ms33), n53 = gone(53, ms53), n75 = gone(75, ms75), n111 = gone(111, ms111), n45 = gone(45, ms45);
    if (n33 != 3 || n53 != 2 || n75 != 2 || n111 != 1) printf("      readings %d %d %d %d after %ld %ld %ld %ld ms\n", n33, n53, n75, n111, ms33, ms53, ms75, ms111);
    CHECK(n33 == 3 && ms33 == 99, "pictures 33 ms apart: gone at the third reading that gives nothing, 99 ms after the last word (it was the fifth, at 165)");
    CHECK(n53 == 2 && ms53 == 106, "pictures 53 ms apart, as in the world on a board: the second, at 106 ms (it was the third, at 159)");
    CHECK(n75 == 2 && ms75 == 150, "pictures 75 ms apart, as on the menu: the second, at 150 ms (it was the third, at 225)");
    CHECK(n111 == 1 && ms111 == 111, "pictures 111 ms apart, as the old way of sending made them: the first, at 111 ms (it was the second, at 222)");
    CHECK(n45 == 3 && ms45 == 135, "pictures 45 ms apart: the third, at 135 ms (at the second it is exactly 90 ms, and the wait is for more than that)");
    CHECK(t.timeouts == timeouts0 + 5 && t.taps == taps0 + 5, "each was one tap, counted as gone without word"); }
  // the tap is acted on in that same loop: the menu's Friends tile, with the chip silent about the lift
  { goTo(UI_WORLD); run(200); ui = UI_MENU; menuPage = 0; uiUntil = millis() + 600000UL; run(100);
    const Target* k = menuTarget(MI_FRIENDS);
    touchAt(k->x + k->w / 2.0f, k->y + k->h / 2.0f); run(1); run(1); sim::tDown = false;
    run(1); run(1); bool notYet = ui == UI_MENU;
    run(1);
    CHECK(notYet && ui == UI_FRIENDS, "a tap on the Friends tile with no word of the lift: nothing for two readings, Friends opens at the third");
    goTo(UI_WORLD); run(200); }
  // readings that give nothing in the middle of a touch do not end it, while pictures come quicker than the wait
  { uint32_t downs0 = t.downs, taps0 = t.taps, holds0 = t.holds, swipes0 = t.swipes;
    goTo(UI_WORLD); parkPet(80); run(200);
    touchAt(200, 40); run(70); sim::tMute = 2; run(100); bool still2 = tp.down; lift(); run(130);
    CHECK(still2 && t.downs == downs0 + 1 && t.taps == taps0 + 1, "pictures 33 ms apart: two readings in a row with no word (66 ms) and the finger is still down; it stays one tap");
    sim::micWaitMs = 53; touchAt(200, 40); run(1); run(1); sim::tMute = 1; run(1); run(1); bool still53 = tp.down; lift(); run(1); run(1); run(1);
    sim::micWaitMs = 75; touchAt(200, 40); run(1); run(1); sim::tMute = 1; run(1); run(1); bool still75 = tp.down; lift(); run(1); run(1); run(1);
    sim::micWaitMs = 0; run(200);
    CHECK(still53 && still75 && t.downs == downs0 + 3 && t.taps == taps0 + 3, "pictures 53 and 75 ms apart: one reading with no word in mid-touch and the finger is still down");
    // a long press with the chip dropping every third reading is still a long press
    goTo(UI_WORLD); parkPet(80); run(200);
    touchAt(200, 40);
    for (int i = 0; i < 36 && ui == UI_WORLD; i++) { if (i % 3 == 2) sim::tMute = 1; run(1); }
    bool menuOpened = ui == UI_MENU; lift(); run(130);
    CHECK(menuOpened && t.holds == holds0 + 1 && t.downs == downs0 + 4, "a long press with every third reading giving nothing: still one touch, and the menu opens");
    // and so is a swipe
    goTo(UI_FRIENDS); friendSel = 0; run(100);
    { int before = friendSel;
      touchAt(170, 120); run(1); sim::tMute = 1; run(1); touchAt(130, 120); run(1); sim::tMute = 2; run(1); run(1); touchAt(70, 120); run(1); lift(); run(130);
      CHECK(t.swipes == swipes0 + 1 && t.downs == downs0 + 5 && (friendN < 2 || friendSel != before), "a swipe across Friends with readings missing along the way: one swipe, and the next friend shows"); }
    goTo(UI_WORLD); run(200); }
  // with pictures slower than the wait, one reading with no word does end it: the board never gave one in mid-touch
  { uint32_t downs0 = t.downs;
    goTo(UI_WORLD); parkPet(80); run(200);
    sim::micWaitMs = 111; touchAt(200, 40); run(1); run(1); sim::tMute = 1; run(1); bool ended = !tp.down; run(1); bool again = tp.down; lift(); run(1); run(1);
    sim::micWaitMs = 0; run(200);
    CHECK(ended && again && t.downs == downs0 + 2, "(pictures 111 ms apart: a single reading with no word is past the wait, and the touch counts as two)"); }
  // the chip's own word still ends a touch at once
  { goTo(UI_WORLD); parkPet(80); run(200);
    uint32_t lifts0 = t.lifts;
    touchAt(200, 40); run(1); run(1); lift(); run(1);
    CHECK(!tp.down && t.lifts == lifts0 + 1, "when the chip does report the lift, the touch ends at that reading, as before"); run(200); }
  // a slow picture while the chip keeps reporting the finger does not end the touch either
  { uint32_t downs0 = t.downs, holds0 = t.holds;
    goTo(UI_WORLD); parkPet(80); run(200);
    touchAt(200, 40); run(70); sim::micWaitMs = 400; run(1); sim::micWaitMs = 0; bool down = tp.down; run(600); bool menu = ui == UI_MENU; lift(); run(130);
    CHECK(down && menu && t.downs == downs0 + 1 && t.holds == holds0 + 1, "one picture of 400 ms with the finger down and reported: the touch carries on into its long press"); }
  // what the log and the tally say
  goTo(UI_WORLD); parkPet(80); run(200);
  key('3'); sim::serialOut.clear(); touchAt(200, 40); run(70); sim::tDown = false; run(200);
  CHECK(said("(no word from the chip for 90 ms): a tap at 200,40"), "the touch log names the 90 ms");
  key('3'); key('P'); sim::serialOut.clear();
  touchAt(200, 40); run(70); sim::tDown = false; run(200); key('P');
  CHECK(said("A finger was taken as gone 0 times on the touch chip's word and 1 times after 90 ms without word. 3 readings gave nothing while a finger was down."), "and so does the tally under P");
}

static void t_v1115_gear() {
  slideBoot(3); slideOn = false; run(100);
  auto openMenu = [&]() { goTo(UI_WORLD); run(100); ui = UI_MENU; menuPage = 0; uiUntil = millis() + 600000UL; run(100); };
  openMenu();
  { const Target* g = menuTarget(MI_COG);
    CHECK(g && g->x == 98 && g->y == 182 && g->w == TARGET_MIN && g->h == TARGET_MIN && targetN == 5, "the gear's own target is the fingertip's square it was, so the round-screen rules hold as before"); }
  // on the gear, beside it, below it, and out to the edges of the tiles above: all on the glass, all under the tiles
  { const int pts[12][2] = { { 120, 204 }, { 88, 204 }, { 152, 204 }, { 70, 200 }, { 170, 200 }, { 120, 234 }, { 100, 232 }, { 140, 232 }, { 50, 204 }, { 190, 204 }, { 60, 215 }, { 180, 215 } };
    int opened = 0, onGlass = 0;
    for (auto& p : pts) {
      if (hypotf(p[0] - 120.0f, p[1] - 120.0f) < 119) onGlass++;
      openMenu(); tap(p[0], p[1]);
      if (ui == UI_MENU && menuPage == 1) opened++; else printf("      a tap at %d,%d did not open the settings (screen %d)\n", p[0], p[1], (int)ui);
    }
    CHECK(onGlass == 12 && opened == 12, "a tap in the strip under the four tiles opens the settings: on the gear, beside it, below it, out to the tiles' edges (all but the 24 rows straight under a tile, the tile's since v0.11.17)"); }
  // eight of those twelve closed the menu before: the gear's square, its 4-pixel margin and (v0.11.17) the rows straight under it take the rest
  { int was = 0; const int pts[12][2] = { { 120, 204 }, { 88, 204 }, { 152, 204 }, { 70, 200 }, { 170, 200 }, { 120, 234 }, { 100, 232 }, { 140, 232 }, { 50, 204 }, { 190, 204 }, { 60, 215 }, { 180, 215 } };
    openMenu(); for (auto& p : pts) if (targetAt(p[0], p[1]) == MI_COG) was++;
    CHECK(was == 4, "(four of those twelve are the gear's by the rules for every target: one on its square and, since v0.11.17, three straight under it; the strip takes the other eight)"); }
  // elsewhere nothing changes
  { const int pts[5][2] = { { 36, 182 }, { 204, 182 }, { 20, 120 }, { 220, 120 }, { 120, 18 } };
    int closed = 0;
    for (auto& p : pts) { openMenu(); tap(p[0], p[1]); if (ui == UI_WORLD) closed++; else printf("      a tap at %d,%d did not close the menu (screen %d, page %d)\n", p[0], p[1], (int)ui, (int)menuPage); }
    CHECK(closed == 5, "beside the strip, beside the tiles and above them a tap still closes the menu"); }
  openMenu(); tap(80, 150); CHECK(ui == UI_FRIENDS, "a tap on a tile is the tile's");
  openMenu(); tap(80, 178); CHECK(ui == UI_FRIENDS, "and so is one just under its edge: the nearest target within the margin wins, as before");
  openMenu(); tap(120, 204); CHECK(ui == UI_MENU && menuPage == 1, "(the settings)");
  tap(50, 200); CHECK(ui == UI_WORLD, "on the settings page the strip means nothing: a tap beside Back, under the rows, closes the menu as before");
  openMenu(); tap(120, 204); tap(120, 228); CHECK(ui == UI_MENU && menuPage == 0, "(a tap just under Back is Back's since v0.11.17; it closed the menu before)");
  // the power button's menu is the same menu
  goTo(UI_WORLD); run(300); pwrPress(150);
  CHECK(ui == UI_MENU && menuPage == 0, "(the power button opens the menu)");
  tap(160, 214); CHECK(ui == UI_MENU && menuPage == 1, "opened with the power button, a thumb that lands beside the gear gets the settings too");
}

// (v0.11.17) What was a trial in v0.11.15 is how the sketch is built. These checks count rows exactly, so they run
// with the band that goes with every picture (t_v1117_roll) switched off.
static void t_v1117_rows() {
  CHECK(rowsOnAsShipped && stripsOnAsShipped, "as the sketch is built only the rows that changed are sent, in strips (a trial in v0.11.15, behind serial key 5)");
  slideBoot(3); slideOn = false;
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  CHECK(rowsOn && stripsOn, "and so it is after a start");
  rollRows = 0;
  rowsKnown = false;                                     // (the rig's glass, switched on below, starts out black: the next picture goes whole)
  // the sum that stands for a canvas row
  { for (int i = 0; i < 240 * 240; i++) cbuf[i] = (uint16_t)(i * 40503u + 977u);
    uint16_t* r = cbuf + 100 * 240;
    uint64_t a = rowSumOf(100);
    r[17] ^= 1; uint64_t b = rowSumOf(100); r[17] ^= 1;
    std::swap(r[5], r[200]); uint64_t c = rowSumOf(100); std::swap(r[5], r[200]);
    uint16_t first = r[0]; memmove(r, r + 1, 239 * 2); r[239] = first; uint64_t e = rowSumOf(100);
    for (int i = 0; i < 240; i++) r[i] = 1000;
    uint64_t f = rowSumOf(100); r[40] += 1; r[60] -= 2; r[80] += 1; uint64_t g = rowSumOf(100);
    cbuf[99 * 240 + 3] ^= 0xFFFF; cbuf[101 * 240 + 3] ^= 0xFFFF; uint64_t h = rowSumOf(100);
    CHECK(a != b && a != c && a != e && b != c, "the sum of a row changes when one dot changes by the least amount, when two dots change places, and when the row moves along by one");
    CHECK(f != g, "and when three dots an equal step apart change by +1, -2 and +1, which a plain sum and a sum of sums both miss");
    CHECK(g == h, "(it is the sum of that row alone: its neighbours do not come into it)"); }
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); sim::glassFaults = 0; sim::glassWhy.clear(); sim::narrow = 0;
  long wrong = 0;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) { run(1); wrong += glassOff(); } };
  goTo(UI_WORLD); loops(10);
  // key 5: the usual way, said so; the first picture after it goes whole
  { sim::serialOut.clear(); Serial.in.push_back('5'); Sent a = sentNow(); run(1); Sent d = sentNow() - a; wrong += glassOff();
    CHECK(rowsOn && stripsOn && said("The picture is now sent in strips, changed rows only (the usual way). Counting starts over now."), "serial key 5: in strips, and only the rows that changed");
    CHECK(d.whole == 1 && d.bands == 0 && sim::gwCalls == 103, "the first picture after that goes out whole: what the glass shows row for row is not known yet"); }
  // calm weather: a fraction of the rows
  { paceClear(); Sent a = sentNow(); loops(60); Sent d = sentNow() - a; long rows = d.rows + 412 * d.whole;
    printf("    clear weather: %ld of 412 rows a picture, in %.1f windows\n", rows / 60, (d.bands + d.whole) / 60.0);
    CHECK(d.whole == 0 && rows > 60 && rows < 60 * 412 / 2, "the world in clear weather: no whole pictures, and fewer than half the glass's rows are sent");
    CHECK(pace[UI_WORLD].n == 60 && pace[UI_WORLD].rows == (uint32_t)rows, "the stopwatch counts the rows sent");
    sim::serialOut.clear(); key('P');
    char want[80]; snprintf(want, sizeof(want), "; %ld of the glass's 412 rows sent per picture", rows / 60);
    CHECK(said("The picture is sent in strips, changed rows only.") && said(want), "and P says which way pictures went and how many rows each took"); }
  { setWeather(W_RAIN); loops(30); Sent a = sentNow(); loops(30); Sent d = sentNow() - a; long rows = d.rows + 412 * d.whole;
    printf("    rain: %ld of 412 rows a picture\n", rows / 30);
    CHECK(rows > 30 * 412 * 7 / 10, "in rain nearly every row changes, and nearly every row is sent");
    setWeather(W_CLEAR); loops(30); }
  CHECK(wrong == 0, "and after every loop of all that the glass shows exactly the canvas");
  // every screen, both picture styles, a note on a card, the house
  { for (int zoom = 0; zoom < 2; zoom++) {
      viewZoom = zoom; buildMap();
      for (int sc = 0; sc < SC_COUNT; sc++) for (Weather w : { W_CLEAR, W_SNOW, W_WIND, W_STORM }) { goTo(UI_WORLD); setScene(sc); setWeather(w); loops(25); }
      setScene(0); setWeather(W_CLEAR);
      goTo(UI_MENU); loops(12); goTo(UI_STATUS); loops(12); goTo(UI_LOOK); loops(25); goTo(UI_FRIENDS); loops(12); friendNoteSet("Slow down!", 400); loops(20);
      goTo(UI_THREAD); loops(12); goTo(UI_SEND); loops(12); goTo(UI_WORLD); loops(8); enterHouse(millis()); loops(15); goTo(UI_WORLD); loops(8);
    }
    viewZoom = false; buildMap(); loops(5);
    CHECK(wrong == 0 && sim::glassFaults == 0, "through every scene in four kinds of weather, every card, a note on a card, the house, whole and zoomed: after every loop the glass shows exactly the canvas");
    CHECK(sim::narrow == 0 && sim::bands > 1000, "every part picture is a window the full width of the glass (this screen takes its columns in fours)"); }
  // (the watch the soak runs with: it looks after every loop that sent something, and one wrong dot is enough)
  { goTo(UI_WORLD); setWeather(W_CLEAR); loops(10);
    watchGlass = true; watchLooked = watchBadLoops = watchBadDots = 0; watchFirst.clear();
    run(330);
    bool clean = watchLooked >= 8 && watchBadLoops == 0;
    int quiet = -1; { std::vector<uint64_t> before(240); for (int sy = 0; sy < 240; sy++) before[sy] = rowSumOf(sy); run(1); for (int sy = 239; sy >= 0; sy--) if (rowSumOf(sy) == before[sy] && screenRowsOf(sy)) { quiet = sy; break; } }
    int dy = 0; while (dy < 412 && mapXY[dy] != quiet) dy++;
    if (quiet >= 0 && dy < 412) sim::glass[(size_t)dy * 412 + 200] ^= 0x0020;      // one dot of the glass goes wrong in a row that is not being sent
    long looked0 = watchLooked; run(1);
    CHECK(clean && quiet >= 0 && watchLooked == looked0 + 1 && watchBadLoops == 1 && watchBadDots == 1, "(the watch: clean over ten loops, and it reports the one dot of the glass that was spoiled by hand)");
    if (quiet >= 0 && dy < 412) sim::glass[(size_t)dy * 412 + 200] ^= 0x0020;
    watchGlass = false; }
  // a card with nothing moving: nothing is sent at all
  { goTo(UI_THREAD); loops(5); paceClear(); Sent a = sentNow(); loops(30); Sent d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands == 0 && pace[UI_THREAD].unsent == 30 && pace[UI_THREAD].rows == 0 && wrong == 0, "the mail, with nothing changing: thirty loops and not a row sent"); }
  // by hand, with the canvas as it stands: exactly the rows that changed go, in as few windows as they make
  { Sent a = sentNow(); presentFrame(); Sent d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands == 0, "the same canvas again: nothing is sent");
    cbuf[100 * 240 + 7] ^= 0x0100; a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands == 1 && d.rows == screenRowsOf(100) && glassOff() == 0, "one dot changed: its canvas row's screen rows go, in one window, and the glass is right");
    cbuf[30 * 240 + 1] ^= 1; cbuf[31 * 240 + 239] ^= 1; cbuf[32 * 240 + 120] ^= 1; cbuf[150 * 240 + 9] ^= 1; a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.bands == 2 && d.rows == screenRowsOf(30) + screenRowsOf(31) + screenRowsOf(32) + screenRowsOf(150) && glassOff() == 0, "three rows next to each other and one far off: two windows");
    cbuf[0] ^= 1; cbuf[239 * 240 + 239] ^= 1; a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.bands == 2 && d.rows == screenRowsOf(0) + screenRowsOf(239) && glassOff() == 0 && sim::glassFaults == 0, "the top row and the bottom row: two windows, at the very edges of the glass");
    for (int sy = 0; sy < 240; sy += 2) cbuf[sy * 240 + sy] ^= 1;
    a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands == 120 && glassOff() == 0, "every second row: 120 windows");
    for (int sy = 0; sy < 240; sy++) cbuf[sy * 240 + 239 - sy] ^= 1;
    a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.whole == 1 && d.bands == 0 && sim::gwCalls == 103 && glassOff() == 0, "every row changed: one whole picture, in 103 strips, as key 2 would send it"); }
  // a strip is four rows; runs of every length from 1 to 9 screen rows, at every place a strip can begin
  { long off = 0, bad = 0;
    for (int len = 1; len <= 5; len++) for (int at = 60; at < 66; at++) {
      for (int sy = at; sy < at + len; sy++) cbuf[sy * 240 + 50] ^= 0x4000;
      Sent a = sentNow(); presentFrame(); Sent d = sentNow() - a;
      long want = 0; for (int sy = at; sy < at + len; sy++) want += screenRowsOf(sy);
      if (d.bands != 1 || d.rows != want) bad++;
      off += glassOff();
    }
    CHECK(bad == 0 && off == 0 && sim::glassFaults == 0, "runs of one to five canvas rows (one to nine screen rows) wherever they begin: each in one window, all right"); }
  // the old way of sending takes runs of rows too
  { stripsOn = false;
    cbuf[77 * 240 + 3] ^= 1; cbuf[78 * 240 + 3] ^= 1; Sent a = sentNow(); presentFrame(); Sent d = sentNow() - a;
    CHECK(d.bands == 1 && d.rows == screenRowsOf(77) + screenRowsOf(78) && sim::gwCallsNow == 1 && glassOff() == 0, "sent the old way, a run of rows goes in one piece and lands in the same place");
    stripsOn = true; }
  // whatever else sends a picture, or changes how the canvas maps to the glass, makes the next one go whole
  { cbuf[50 * 240 + 5] ^= 1; rowsOn = false; presentFrame();          // (the canvas with one dot changed, sent whole, key 2's way)
    cbuf[50 * 240 + 5] ^= 1; rowsOn = true;                          // (the canvas as the sums remember it)
    Sent a = sentNow(); presentFrame(); Sent d = sentNow() - a;
    CHECK(d.whole == 1 && glassOff() == 0, "a whole picture sent key 2's way in between: the sums are not trusted, and the next picture goes whole");
    viewZoom = true; buildMap(); a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.whole == 1 && glassOff() == 0, "the picture style is switched: the same canvas goes out whole again");
    int hiddenRow = -1; for (int sy = 0; sy < 240; sy++) if (screenRowsOf(sy) == 0) { hiddenRow = sy; break; }
    if (hiddenRow >= 0) { cbuf[hiddenRow * 240 + 10] ^= 1; a = sentNow(); presentFrame(); d = sentNow() - a; CHECK(d.whole == 0 && d.bands == 0 && glassOff() == 0, "zoomed, a change in a canvas row the glass does not show sends nothing"); }
    else CHECK(true, "(zoomed, every canvas row is on the glass)");
    viewZoom = false; buildMap(); a = sentNow(); presentFrame(); d = sentNow() - a;
    CHECK(d.whole == 1 && glassOff() == 0, "(and back)"); }
  sim::glassOn = false;
  // the stopwatch: the comparing is timed once a picture, on a card that covers the glass and in the world alike
  { sim::usPerCall = 100; goTo(UI_THREAD); run(200); paceClear(); pictures(10);
    CHECK(pace[UI_THREAD].part[PP_SAME] == 10 * 100 && pace[UI_THREAD].part[PP_STRETCH] == 0 && pace[UI_THREAD].part[PP_SEND] == 0 && pace[UI_THREAD].unsent == 10, "the mail at rest: the comparing is timed once a picture, and nothing under stretching or sending");
    sim::serialOut.clear(); key('P');
    CHECK(said("the mail: 0 ms on average, 0 at most, over 10 pictures (10 of them not sent again: nothing had changed); 0 of the glass's 412 rows sent per picture"), "P: the pictures not sent, and no rows");
    goTo(UI_WORLD); run(200); paceClear(); pictures(10);
    CHECK(pace[UI_WORLD].part[PP_SAME] == 10 * 100 && pace[UI_WORLD].part[PP_SEND] > 0 && pace[UI_WORLD].part[PP_SEND] == pace[UI_WORLD].part[PP_STRETCH], "the world: comparing once a picture, then stretching and sending strip by strip");
    goTo(UI_LOOK); run(200); paceClear(); pictures(30);
    CHECK(pace[UI_LOOK].n == 30 && pace[UI_LOOK].part[PP_SAME] == 30 * 100 && pace[UI_LOOK].rows > 0 && pace[UI_LOOK].unsent < 30, "Character, whose creature moves: compared once a picture there too (not once for the whole and once row by row)");
    sim::usPerCall = 0; }
  // the other ways, for the bench: key 2, key 1, and back with key 5 or a restart
  { goTo(UI_WORLD); run(200);
    sim::serialOut.clear(); Serial.in.push_back('2'); Sent a = sentNow(); run(1); run(1); run(1); Sent d = sentNow() - a;
    CHECK(!rowsOn && stripsOn && said("The picture is now sent in strips, the whole picture every time (key 5 or a restart goes back)."), "serial key 2: the whole picture every time, as before v0.11.17");
    CHECK(d.whole == 3 && d.bands == 0, "and every picture goes whole");
    sim::serialOut.clear(); key('P');
    CHECK(said("The picture is sent in strips, the whole picture every time (key 2)."), "P says so");
    key('5'); CHECK(rowsOn, "(key 5: back)"); key('1');
    CHECK(!rowsOn && !stripsOn, "serial key 1: the old way, all at once and all of it");
    key('5'); CHECK(rowsOn && stripsOn, "(key 5 from the old way: strips and rows both on)");
    key('2'); rollRows = 0; boot(); run(300);
    CHECK(rowsOn && stripsOn && rollRows == rollRowsAsShipped, "a restart puts it all back as built, whatever the bench keys switched"); }
}

// ---------- v0.11.17: the band that goes with every picture; the first picture after a nap ----------
static void t_v1117_roll() {
  CHECK(rollRowsAsShipped == 2 && ROLL_ROWS == 2 && WORLD % ROLL_ROWS == 0, "as the sketch is built two canvas rows go to the screen with every picture, changed or not (120 pictures take them down the whole picture: four seconds)");
  slideBoot(3); slideOn = false;
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  CHECK(rowsOn && rollRows == 2, "and so it is after a start");
  sim::glassOn = true; sim::glass.assign(412 * 412, 0); sim::glassFaults = 0; sim::glassWhy.clear(); sim::narrow = 0;
  long wrong = 0;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) { run(1); wrong += glassOff(); } };
  key('5'); loops(3);                                    // (a whole picture onto the rig's glass, which starts out black)
  // a card with nothing moving on it: the band and nothing else
  goTo(UI_THREAD); loops(8);
  { paceClear(); int r0 = rollRow; long want = 0; for (int k = 0; k < 30 * 2; k++) want += screenRowsOf((r0 + k) % 240);
    Sent a = sentNow(); loops(30); Sent d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands == 30 && d.rows == want && want >= 30 * 3 && want <= 30 * 4 && wrong == 0, "the mail, with nothing changing: every loop sends one window, the band's two canvas rows (three or four of the glass's), and nothing else");
    CHECK(r0 % 2 == 0 && rollRow == (r0 + 60) % 240, "the band moves down by its own height with every picture");
    CHECK(pace[UI_THREAD].n == 30 && pace[UI_THREAD].unsent == 30 && pace[UI_THREAD].rows == (uint32_t)want, "the stopwatch counts those pictures as unchanged, and their rows");
    sim::serialOut.clear(); key('P');
    char line[200]; snprintf(line, sizeof(line), "the mail: 0 ms on average, 0 at most, over 30 pictures (in 30 of them nothing had changed: only the rows that go every time were sent); %ld of the glass's 412 rows sent per picture", want / 30);
    CHECK(said("The picture is sent in strips, changed rows only.") && said(line), "and P says so"); }
  // the whole glass spoiled while the picture stands still: it is right again, top to bottom, within 120 pictures
  { for (auto& g : sim::glass) g ^= 0x0841;
    long before = glassOff(); int r0 = rollRow;
    for (int i = 0; i < 60; i++) run(1);
    long half = glassOff();
    for (int i = 0; i < 59; i++) run(1);
    long nearly = glassOff();
    run(1); long after = glassOff();
    printf("    the glass spoiled all over under a still picture: %ld dots wrong, %ld after 60 pictures, %ld after 119, %ld after 120\n", before, half, nearly, after);
    CHECK(before == 412L * 412L && half > before * 4 / 10 && half < before * 6 / 10 && nearly > 0 && after == 0 && rollRow == r0, "a glass spoiled all over under a still picture is right again after 120 pictures, not one sooner: four seconds"); }
  // the world: one dot spoiled in a row that is not changing
  { goTo(UI_WORLD); setWeather(W_CLEAR); loops(10);
    int quiet = -1; { std::vector<uint64_t> before(240); for (int sy = 0; sy < 240; sy++) before[sy] = rowSumOf(sy); run(1); for (int sy = 239; sy >= 0; sy--) if (rowSumOf(sy) == before[sy] && screenRowsOf(sy)) { quiet = sy; break; } }
    int dy = 0; while (dy < 412 && mapXY[dy] != quiet) dy++;
    wrong += glassOff();
    if (quiet >= 0 && dy < 412) sim::glass[(size_t)dy * 412 + 200] ^= 0x0020;
    int n = 0; while (glassOff() != 0 && n < 200) { run(1); n++; }
    printf("    the world: a dot spoiled in a row at rest (canvas row %d) was right again after %d pictures\n", quiet, n);
    CHECK(quiet >= 0 && n >= 1 && n <= 120, "in the world a dot the glass got wrong, in a row that is not changing, is right again within four seconds"); }
  // every screen: after every loop the glass shows the canvas, and every window is the full width
  { for (int zoom = 0; zoom < 2; zoom++) {
      viewZoom = zoom; buildMap();
      for (int sc = 0; sc < SC_COUNT; sc++) for (Weather w : { W_CLEAR, W_SNOW, W_STORM }) { goTo(UI_WORLD); setScene(sc); setWeather(w); loops(20); }
      setScene(0); setWeather(W_CLEAR);
      goTo(UI_MENU); loops(12); goTo(UI_STATUS); loops(12); goTo(UI_LOOK); loops(25); goTo(UI_FRIENDS); loops(12); friendNoteSet("Slow down!", 400); loops(20);
      goTo(UI_THREAD); loops(12); goTo(UI_SEND); loops(12); goTo(UI_WORLD); loops(8); enterHouse(millis()); loops(15); goTo(UI_WORLD); loops(8);
    }
    viewZoom = false; buildMap(); loops(5);
    CHECK(wrong == 0 && sim::glassFaults == 0 && sim::narrow == 0, "with the band on, through every scene in three kinds of weather, every card and the house, whole and zoomed: after every loop the glass shows exactly the canvas"); }
  // zoomed, some canvas rows are not on the glass: the band still covers every row of the glass in 120 pictures
  { viewZoom = true; buildMap(); goTo(UI_THREAD); for (int i = 0; i < 6; i++) run(1);
    for (auto& g : sim::glass) g ^= 0x0841;
    for (int i = 0; i < 120; i++) run(1);
    long after = glassOff();
    viewZoom = false; buildMap(); goTo(UI_WORLD); for (int i = 0; i < 6; i++) run(1);
    CHECK(after == 0 && glassOff() == 0, "zoomed, where some canvas rows are off the glass, the same: right again after 120 pictures"); }
  // the screens drawn outside the loop
  { for (auto& g : sim::glass) g ^= 0x0841;
    rowsKnown = false; drawSetupScreen("On your phone, join WiFi:", "Companion-ABCD", "then follow the page");
    bool a = glassOff() == 0;
    Sent s0 = sentNow(); otaScreen("Learning new tricks", 40); Sent d = sentNow() - s0;
    CHECK(a && glassOff() == 0 && d.whole + d.bands >= 1 && sim::glassFaults == 0, "the setup screen and the update screen, drawn outside the loop: the glass is right after each");
    goTo(UI_WORLD); for (int i = 0; i < 6; i++) run(1); }
  sim::glassOn = false;
  // the first picture after a nap goes out whole
  { goTo(UI_WORLD); run(200); noNaps = false;
    for (int i = 0; i < 20 * 60 && !napping; i++) run(1000);                     // left alone: after ten minutes or so it naps
    bool napped = napping; Sent a = sentNow();
    run(5UL * 60000UL);
    Sent asleep = sentNow() - a;
    sim::accelX = 0.25f; a = sentNow(); int n = 0; while (napping && n < 100) { run(1); n++; }
    Sent d0 = sentNow() - a; a = sentNow(); run(1); run(1); Sent d = sentNow() - a;
    CHECK(napped && asleep.whole == 0 && asleep.bands == 0, "(a nap: nothing is sent while it lasts)");
    CHECK(!napping && d0.whole + d.whole == 1 && sim::gwCalls == 103, "woken, its first picture goes out whole, in 103 strips: nothing is taken for granted about a screen that was dark");
    a = sentNow(); for (int i = 0; i < 30; i++) run(1); d = sentNow() - a;
    CHECK(d.whole == 0 && d.bands >= 30, "and after that only the rows that changed again");
    sim::accelX = 0; }
}

// ---------- v0.11.17: a tap that lands a little under a button is that button's ----------
static void t_v1117_low() {
  slideBoot(3); slideOn = false;
  msgAdd("BBBBBB", MK_HEART, MSG_UNREAD, epochNow() - 8000); msgAdd("BBBBBB", MK_WAVE, 0, epochNow() - 4000);
  run(100);
  CHECK(TARGET_LOW == 24 && TARGET_GAP == 4, "a tap up to 24 rows straight under a target is its own (3.7 mm on this glass); beside and above, the margin stays 4");
  // the rule itself, on targets set out by hand: two side by side over one, and one alone
  { targetsClear(); targetAdd(1, 40, 60, 44, 44); targetAdd(2, 100, 60, 44, 44); targetAdd(3, 40, 120, 44, 44); targetAdd(4, 160, 150, 44, 44);
    CHECK(targetAt(60, 80) == 1 && targetAt(120, 103) == 2 && targetAt(60, 140) == 3, "on a target: that target");
    CHECK(targetAt(60, 107) == 1 && targetAt(60, 116) == 3 && targetAt(36, 80) == 1 && targetAt(87, 80) == 1 && targetAt(96, 80) == 2 && targetAt(88, 80) == -1, "within the margin of one: the nearest, as before");
    CHECK(targetAt(120, 108) == 2 && targetAt(120, 127) == 2 && targetAt(120, 128) == -1, "straight under a target with nothing below it: its own for 24 rows, and no further");
    CHECK(targetAt(60, 168) == 3 && targetAt(60, 187) == 3 && targetAt(60, 188) == -1, "(the same under the lower one)");
    CHECK(targetAt(60, 110) == 1 && targetAt(60, 115) == 1 && targetAt(60, 116) == 3, "between a target and one 16 rows under it: the lower one's margin is its own, the rows above that are the upper one's");
    CHECK(targetAt(97, 115) == 2 && targetAt(147, 115) == 2 && targetAt(148, 115) == -1 && targetAt(95, 115) == -1 && targetAt(90, 115) == -1, "straight under means within its width and the margin beside it");
    CHECK(targetAt(86, 118) == 3 && targetAt(86, 114) == 1, "(a tap in the margin of a target is that one's, though it is under another as well; out of the margin, the one above)");
    CHECK(targetAt(120, 50) == -1 && targetAt(120, 30) == -1 && targetAt(20, 80) == -1 && targetAt(220, 170) == -1 && targetAt(150, 172) == -1, "above a target and beside it nothing has changed: past the margin, a miss");
    CHECK(targetAt(180, 210) == 4 && targetAt(180, 217) == 4 && targetAt(180, 218) == -1, "one alone: under it, 24 rows");
    targetsClear(); targetAdd(7, 40, 60, 44, 44); targetAdd(8, 60, 70, 44, 44);
    CHECK(targetAt(70, 125) == 8 && targetAt(50, 125) == 7 && targetAt(70, 137) == 8 && targetAt(70, 138) == -1, "of two above, the nearer above");
    targetsClear(); targetAdd(8, 60, 70, 44, 44); targetAdd(7, 40, 60, 44, 44);
    CHECK(targetAt(70, 125) == 8 && targetAt(50, 125) == 7, "(whichever of the two the screen listed first)");
    targetsClear();
    CHECK(targetAt(120, 120) == -1, "(no targets: nothing)"); }
  auto openMenu = [&]() { goTo(UI_WORLD); run(100); ui = UI_MENU; menuPage = 0; uiUntil = millis() + 600000UL; run(100); };
  // the four taps a board read at the gear (774924, Dec 19): each opens the settings
  { const int pts[4][2] = { { 135, 236 }, { 129, 237 }, { 120, 227 }, { 136, 210 } };
    int opened = 0, byRule = 0;
    for (auto& p : pts) { openMenu(); if (targetAt(p[0], p[1]) == MI_COG) byRule++; tap(p[0], p[1]); if (ui == UI_MENU && menuPage == 1) opened++; }
    CHECK(opened == 4 && byRule == 4, "the four taps one board read at the gear, three of them 23 to 33 rows under its middle: all four are the gear's by the rule for every target"); }
  // the menu's tiles
  { openMenu(); tap(80, 190); bool a = ui == UI_FRIENDS;
    openMenu(); tap(160, 198); bool b = ui == UI_LOOK;
    openMenu(); tap(80, 200); bool c = ui == UI_MENU && menuPage == 1;
    CHECK(a && b && c, "under a tile of the lower pair, away from the gear: the tile's for 24 rows (Friends, Character), and past that the gear's, as the strip has it");
    openMenu(); tap(80, 108); bool d = ui == UI_WORLD;                           // (the snack tile: a snack, or "Not hungry", and the menu closes)
    openMenu(); tap(80, 111); bool e = ui == UI_FRIENDS;
    CHECK(d && e, "between the upper and the lower pair the margin decides, as before"); }
  // the settings page
  { openMenu(); menuPick(MI_COG); run(100);
    bool on1 = ui == UI_MENU && menuPage == 1;
    tap(120, 230); bool back = ui == UI_MENU && menuPage == 0;
    openMenu(); menuPick(MI_COG); run(100); bool snd = soundOn; tap(120, 109); bool tog = soundOn != snd; if (tog) { tap(120, 80); }
    CHECK(on1 && back && tog && soundOn == snd, "the settings: a tap 17 rows under Back goes back; between Sound and Setup the margin decides, as before"); }
  // Friends, the mail, the things to send, Character: the buttons along the bottom
  { friendsLayout(UI_FRIENDS); bool hasMail = friendsTarget(FR_MAIL) != nullptr && friendsTarget(FR_SEND) != nullptr;
    goTo(UI_FRIENDS); run(100); tap(120, 236); bool ok = ui == UI_WORLD;
    goTo(UI_FRIENDS); run(100); tap(50, 186); bool mail = ui == UI_THREAD;
    goTo(UI_FRIENDS); run(100); tap(190, 190); bool send = ui == UI_SEND;
    CHECK(hasMail && ok && mail && send, "Friends: 17 rows under OK closes it; under Mail and under Send, beside OK, opens them");
    goTo(UI_THREAD); run(100); tap(88, 226); bool back = ui == UI_FRIENDS;
    goTo(UI_THREAD); run(100); tap(150, 230); bool snd2 = ui == UI_SEND;
    CHECK(back && snd2, "the mail: 13 rows under Back goes back, 17 under Send opens the things to send");
    goTo(UI_SEND); run(100); tap(145, 215); bool back2 = ui == UI_THREAD;
    CHECK(back2, "the things to send: 18 rows under Back goes back");
    goTo(UI_LOOK); run(100); tap(144, 232); bool ok2 = ui == UI_WORLD;
    goTo(UI_LOOK); run(100); int tab0 = lookTab; tap(88, 228); bool tab = ui == UI_LOOK && lookTab != tab0; lookTab = tab0;
    CHECK(ok2 && tab, "Character: under OK closes it, under the tab button turns the page"); }
  // what a low tap must not do
  { goTo(UI_SEND); run(100); int out0 = outboxN;
    tap(145, 224);                                                               // 27 rows under Back: past the reach
    bool stays = ui == UI_SEND && outboxN == out0;
    tap(30, 120); tap(210, 120); tap(120, 40);                                   // beside and above the things to send
    CHECK(stays && ui == UI_SEND && outboxN == out0, "past 24 rows, and beside and above the things to send, a tap still does nothing: nothing is sent by a miss");
    goTo(UI_WORLD); run(100); }
  { openMenu(); tap(20, 120); bool a = ui == UI_WORLD; openMenu(); tap(120, 18); bool b = ui == UI_WORLD; openMenu(); tap(36, 182); bool c = ui == UI_WORLD;
    CHECK(a && b && c, "beside the menu's tiles, above them and beside the strip a tap still closes the menu"); }
  // and a tap that is on a button is never moved to the one above
  { goTo(UI_FRIENDS); run(100); tap(120, 180); CHECK(ui == UI_WORLD, "a tap on OK is OK's, though Mail and Send end just above it"); }
}

// ---------- v0.11.16: the world's polish, a step at a time ----------
// The state of the world without its picture: what the picture is drawn from, and what the next picture depends on
static uint64_t stateDigest() {
  uint64_t h = 1469598103934665603ULL;
  h = mix(h, bitsOf(pet.x)); h = mix(h, (uint64_t)pet.dir); h = mix(h, (uint64_t)pet.mode); h = mix(h, bitsOf(pet.tx)); h = mix(h, (uint64_t)pet.nextAt);
  h = mix(h, petInside); h = mix(h, bitsOf(doorAnim)); h = mix(h, bitsOf(petLift)); h = mix(h, bitsOf(buddyX)); h = mix(h, (uint64_t)hideState); h = mix(h, gameOn);
  for (auto& c : clouds) h = mix(h, bitsOf(c.x));
  for (int i = 0; i < NPART; i++) { h = mix(h, bitsOf(parts[i].x)); h = mix(h, bitsOf(parts[i].y)); h = mix(h, bitsOf(parts[i].v)); }
  for (auto& f : fx) { h = mix(h, f.on); h = mix(h, bitsOf(f.x)); h = mix(h, bitsOf(f.y)); h = mix(h, bitsOf(f.life)); }
  h = mix(h, ball.on); h = mix(h, bitsOf(ball.x)); h = mix(h, bitsOf(ball.y)); h = mix(h, treat.on); h = mix(h, bitsOf(treat.x)); h = mix(h, bitsOf(treat.y));
  h = mix(h, bitsOf(needFood)); h = mix(h, bitsOf(needFun)); h = mix(h, bitsOf(needLove)); h = mix(h, bitsOf(xpF));
  h = mix(h, (uint64_t)weather); h = mix(h, (uint64_t)scene); h = mix(h, (uint64_t)ui); h = mix(h, (uint64_t)sim::ms); h = mix(h, bitsOf(dayHour));
  h = mix(h, bitsOf(snowAmt)); h = mix(h, bitsOf(wetAmt)); h = mix(h, bitsOf(cloudAmt));
  return h;
}
// Some minutes in the world: touched, fed, played with, through weather, the four scenes, bedtime and the hop game.
// One digest of the state after every loop, and at the end the next number the random generator would give.
static std::vector<uint64_t> worldScenario() {
  std::vector<uint64_t> d;
  auto loops = [&](int n) { for (int i = 0; i < n; i++) { run(1); d.push_back(stateDigest()); } };
  goTo(UI_WORLD); setWeather(W_CLEAR); setHour(12.5f); loops(60);
  tap(pet.x, groundY(pet.x) - 15); loops(40);                                    // a boop
  rub(900); loops(30);                                                           // petting
  holdAt(120, 60, 1100); menuPick(MI_SNACK); loops(150);                         // a snack
  swipe(120, 150, 120, 60, 200); loops(120);                                     // a swipe up
  tap(60, 190); loops(90);                                                       // a tap on the ground
  setWeather(W_CLOUDY); loops(60); setWeather(W_STORM); loops(150); setWeather(W_SNOW); loops(90); setWeather(W_COLD); loops(60);
  setWeather(W_WIND); loops(40); setWeather(W_FOG); loops(40); setWeather(W_CLEAR); loops(40);
  for (int sc = 1; sc < 4; sc++) { setScene(sc); loops(70); }
  setScene(1); setHour(18.4f); loops(70);
  setHour(23.0f); awakeUntil = 0; loops(260);                                    // bedtime: it goes indoors
  setHour(8.0f); loops(120);
  setScene(0); setHour(12.5f); loops(60);
  holdAt(120, 60, 1100); menuPick(MI_PLAY); loops(40); tap(120, 120); loops(25); tap(120, 120); loops(160);   // the hop game
  d.push_back((uint64_t)rand());
  return d;
}
// The scenario twice from the very same start, once as the world was and once at this step of the polish (a copy of
// this process takes one course, the process itself the other): the loop where their states first differ, or -1
static long polishCourses(int step, size_t* loops) {
  std::string path = sim::dir + "/course_plain.bin";
  fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) {
    polish = 0;
    std::vector<uint64_t> d = worldScenario();
    FILE* f = fopen(path.c_str(), "wb");
    if (f) { fwrite(d.data(), 8, d.size(), f); fclose(f); }
    fflush(stdout); _exit(0);
  }
  int st = 0; waitpid(pid, &st, 0);
  polish = (uint8_t)step;
  std::vector<uint64_t> on = worldScenario();
  polish = 0;
  std::vector<uint64_t> off(on.size() + 8);
  FILE* f = fopen(path.c_str(), "rb"); size_t n = f ? fread(off.data(), 8, off.size(), f) : 0; if (f) fclose(f);
  off.resize(n);
  if (loops) *loops = on.size();
  if (off.size() != on.size()) return -2;
  for (size_t i = 0; i < on.size(); i++) if (on[i] != off[i]) return (long)i;
  return -1;
}
// How many canvas dots in a box are exactly this color
static long dotsOf(Col c, int x0, int y0, int x1, int y1) {
  uint16_t k = c565(c), want = (uint16_t)((k >> 8) | (k << 8));
  long n = 0;
  for (int y = y0 < 0 ? 0 : y0; y <= y1 && y < 240; y++) for (int x = x0 < 0 ? 0 : x0; x <= x1 && x < 240; x++) if (cbuf[y * 240 + x] == want) n++;
  return n;
}
static long paintedBy(void (*fn)()) { long p0 = sim::dotsPainted; fn(); return sim::dotsPainted - p0; }

static void t_v1116_polish() {
  CHECK(polishAsShipped == 3, "as the sketch is built the world has all three steps of its polish");
  slideBoot(7); slideOn = false; run(100);
  CHECK(polish == 3, "and so it has after a start");
  // key 6 goes round the steps
  { sim::serialOut.clear(); key('6');
    CHECK(polish == 0 && said("World polish: step 0 of 3 (off: the world as it was). Counting starts over now."), "serial key 6: off, the world as it was");
    key('6'); CHECK(polish == 1 && said("World polish: step 1 of 3 (grounded: shadows, the ground's depth, a glow round sun and moon)."), "again: step 1, grounded");
    key('6'); CHECK(polish == 2 && said("World polish: step 2 of 3 (and depth:"), "again: step 2, depth");
    key('6'); CHECK(polish == 3 && said("World polish: step 3 of 3 (and life:") && said("as built)"), "again: step 3, life, as built"); }
  // at step 0 none of the new pieces paints a dot
  { polish = 0; goTo(UI_WORLD); setHour(12.5f); run(100);
    long a = paintedBy([] { groundShadow(100, 12, 3); }), b = paintedBy(drawSkyLife), c = paintedBy(drawGroundLife), e = paintedBy(drawShootingStar);
    CHECK(a + b + c + e == 0, "at step 0 the shadows and the life in the sky and on the ground paint nothing"); }
  // ----- step 1: grounded -----
  polish = 1; level = 3;                                 // (no buddy yet: its shadow would be counted with the creature's)
  setScene(0); setWeather(W_CLEAR); setHour(12.5f); parkPet(104); run(300);
  { int gy = (int)groundY(104);
    auto underPet = [&]() { return dotsOf(shadowCol(), 80, gy - 10, 128, gy + 12); };
    auto widthUnderPet = [&]() { uint16_t k = c565(shadowCol()), want = (uint16_t)((k >> 8) | (k << 8)); int lo = 999, hi = -1;
      for (int y = gy - 10; y <= gy + 12; y++) for (int x = 80; x <= 128; x++) if (cbuf[y * 240 + x] == want) { if (x < lo) lo = x; if (x > hi) hi = x; }
      return hi < 0 ? 0 : hi - lo + 1; };
    long standing = underPet(); int wide = widthUnderPet();
    CHECK(standing > 60 && wide >= 30, "the creature has a shadow on the ground under it, wider than its feet");
    polish = 0; run(1); long without = underPet(); polish = 1; run(1);
    CHECK(without == 0, "(which is not there at step 0)");
    { long above = 0; uint16_t k = c565(shadowCol()), want = (uint16_t)((k >> 8) | (k << 8));       // the ground slopes here: nothing of the shadow shows above its line
      for (int x = 80; x <= 128; x++) for (int y = gy - 12; y < (int)groundY((float)x); y++) if (cbuf[y * 240 + x] == want) above++;   // (above where band() begins the ground in that column)
      CHECK(above == 0, "it lies on the slope: no dot of it shows above the ground's edge"); }
    // drawn again by hand over fresh ground, to try what the loop would take a while to bring about
    auto redraw = [&]() { drawGround(); drawPet(millis()); return underPet(); };
    long fresh = underPet(), again = redraw();            // (the picture the loop just drew, and the same moment drawn by hand)
    petLift = 24; long hopping = redraw(); int wideHop = widthUnderPet(); petLift = 0;
    CHECK(again == fresh && hopping > 0 && wideHop * 18 <= wide * 10, "a hop off the ground: the shadow stays below, little more than half as wide");
    petInside = true; doorAnim = 1.0f; long indoors = redraw();
    petInside = false; doorAnim = 0;
    CHECK(indoors == 0, "indoors it casts none");
    parkPet(150); run(60);
    CHECK(dotsOf(shadowCol(), 130, (int)groundY(150) - 10, 170, (int)groundY(150) + 12) > 60 && underPet() == 0, "it goes where the creature goes");
    parkPet(104); run(60); }
  level = 7;
  { // how dark, and which way
    setHour(12.5f); run(60); Col g = groundCol, noon = shadowCol(); float leanNoon = shadowLean();
    float dNoon = fabsf(g.r - noon.r) + fabsf(g.g - noon.g) + fabsf(g.b - noon.b);
    setHour(8.0f); run(60); float leanAm = shadowLean();
    setHour(16.0f); run(60); float leanPm = shadowLean();
    setHour(23.5f); run(200); g = groundCol; Col night = shadowCol(); float dNight = fabsf(g.r - night.r) + fabsf(g.g - night.g) + fabsf(g.b - night.b);
    CHECK(dNoon > 25 && dNight > 2 && dNight < dNoon * 0.6f, "shadows are strongest at noon and faint by night");
    CHECK(leanAm > 0.4f && leanPm < -0.4f && fabsf(leanNoon) < 0.2f, "they lean away from the sun: to the right in the morning, to the left in the afternoon, straight under at noon");
    setHour(12.5f); setWeather(W_CLOUDY); run(4000); g = groundCol; Col dull = shadowCol(); float dDull = fabsf(g.r - dull.r) + fabsf(g.g - dull.g) + fabsf(g.b - dull.b);
    CHECK(dDull < dNoon * 0.75f, "and they are softer under cloud");
    setWeather(W_CLEAR); run(4000); }
  { // every scene: its prop and its home stand on a shadow, and so does the buddy
    int props = 0, homes = 0;
    for (int sc = 0; sc < SC_COUNT; sc++) {
      setScene(sc); setWeather(W_CLEAR); setHour(12.5f); parkPet(112); run(200);
      float px = propX() + (sc == SC_BEACH ? 8 : (sc == SC_CITY ? 4 : 0)), gy = sc == SC_CITY ? 180 : groundY(px);
      if (dotsOf(shadowCol(), (int)px - 12, (int)gy - 1, (int)px + 12, (int)gy + 7) > 4) props++; else printf("      no shadow under the prop in scene %d\n", sc);
      float hx = houseX(), hy = sc == SC_CITY ? 180 : groundY(hx);
      if (dotsOf(shadowCol(), (int)hx - 36, (int)hy - 1, (int)hx + 36, (int)hy + 13) > 20) homes++; else printf("      no shadow under the home in scene %d\n", sc);
    }
    CHECK(props == SC_COUNT && homes == SC_COUNT, "in every scene the cactus, tree, palm or lamp and the home each stand on a shadow");
    setScene(0); parkPet(104); run(60);
    { const int bx = 133, by = (int)groundY((float)bx);             // open ground: clear of the creature's shadow, the cactus's and the home's
      auto buddyShadow = [&]() { drawGround(); buddyX = (float)bx; buddyLift = 0; drawBuddy(); return dotsOf(shadowCol(), bx - 9, by - 2, bx + 9, by + 8); };
      long with = buddyShadow(); polish = 0; long without = buddyShadow(); polish = 1; run(1);
      CHECK(level >= LV_BUDDY && with > 8 && without == 0, "and so does its little buddy, on open ground where no other shadow falls"); } }
  { // the ground: a nearer tone and a lit edge; sun and moon: a glow
    setScene(0); setHour(12.5f); run(60);
    uint16_t far1 = cbuf[((int)groundY(120) + 8) * 240 + 120], near1 = cbuf[236 * 240 + 120];
    polish = 0; run(1); uint16_t far0 = cbuf[((int)groundY(120) + 8) * 240 + 120], near0 = cbuf[236 * 240 + 120]; polish = 1; run(1);
    CHECK(far0 == near0 && far1 == far0 && near1 != far1, "the ground toward the bottom of the glass is a shade deeper than the ground behind (it was one flat color)");
    float sunP = (dayHour - 6.0f) / 12.0f, sx = 120 - 105 * cosf(sunP * PI), sy = 158 - 120 * sinf(sunP * PI);
    Col halo = blend(skyAt(sy), { 255, 236, 150 }, 0.32f);
    long ring = dotsOf(halo, (int)sx - 22, (int)sy - 22, (int)sx + 22, (int)sy + 22);
    setWeather(W_HOT); run(4000);
    float hotP = (dayHour - 6.0f) / 12.0f, hx = 120 - 105 * cosf(hotP * PI), hy = 158 - 120 * sinf(hotP * PI);          // (the hot sky is another color: the glow's colors are worked out afresh)
    long hot = dotsOf(blend(skyAt(hy), { 255, 236, 150 }, 0.32f), (int)hx - 34, (int)hy - 34, (int)hx + 34, (int)hy + 34)
             + dotsOf(blend(skyAt(hy), { 255, 240, 170 }, 0.14f), (int)hx - 34, (int)hy - 34, (int)hx + 34, (int)hy + 34);
    long own = dotsOf(blend(skyAt(hy), { 255, 190, 80 }, 0.5f), (int)hx - 34, (int)hy - 34, (int)hx + 34, (int)hy + 34);
    CHECK(ring > 200 && hot == 0 && own > 200, "a glow round the sun (and none added on a hot day, when the sun already has its own)");
    setWeather(W_CLEAR); run(4000); }
  // ----- step 2: depth -----
  polish = 2;
  { int farOk = 0, detailOk = 0, snowOk = 0;
    for (int sc = 0; sc < SC_COUNT; sc++) {
      setScene(sc); setWeather(W_CLEAR); setHour(12.5f); parkPet(112); run(200);
      long p2 = paintedBy(sceneBack); polish = 1; long p1 = paintedBy(sceneBack); polish = 2;
      if (p2 > p1 + 300) farOk++; else printf("      scene %d: the far layer adds %ld dots\n", sc, p2 - p1);
      if (paintedBy(groundDetails) > 20) detailOk++;
      float keep = snowAmt; snowAmt = 0.8f; if (paintedBy(groundDetails) == 0) snowOk++; snowAmt = keep;
    }
    CHECK(farOk == SC_COUNT, "every scene has something farther off behind it: mesas, a second range, deeper water and a sail, more of the town");
    CHECK(detailOk == SC_COUNT && snowOk == SC_COUNT, "and small things on its ground, which a cover of snow hides");
    setScene(0); setWeather(W_CLOUDY); run(5000);
    long c2 = paintedBy([] { drawClouds(0); }); polish = 1; long c1 = paintedBy([] { drawClouds(0); }); polish = 2;
    CHECK(cloudAmt > 0.5f && c2 > c1 + 500, "clouds have an underside");
    setWeather(W_CLEAR); run(5000); }
  // ----- step 3: life, each kind in its own time and place (the routines are asked directly, with the clock set by hand) -----
  polish = 3;
  { goTo(UI_WORLD); setScene(0); setWeather(W_CLEAR); run(100);
    float keepS = nowS, keepDay = dayAmt, keepCloud = cloudAmt, keepSnow = snowAmt; Weather keepW = weather; uint8_t keepScene = (uint8_t)scene;
    auto at = [&](int sc, Weather w, float day, float cloud, float t) { scene = (Scene)sc; weather = w; dayAmt = day; cloudAmt = cloud; nowS = t; };
    // birds
    at(SC_DESERT, W_CLEAR, 1, 0, 46 * 5 + 7); long birds = paintedBy(drawSkyLife);
    at(SC_DESERT, W_CLEAR, 1, 0, 46 * 5 + 30); long none = paintedBy(drawSkyLife);
    at(SC_DESERT, W_RAIN, 1, 1, 46 * 5 + 7); long rain = paintedBy(drawSkyLife);
    at(SC_DESERT, W_CLEAR, 0.2f, 0, 46 * 5 + 7); long dark = paintedBy(drawSkyLife);
    CHECK(birds > 20 && none == 0 && rain == 0 && dark == 0, "birds cross by day in calm air, for part of every 46 seconds; not in rain, not after dark");
    // a shooting star
    at(SC_DESERT, W_CLEAR, 0, 0, 83 * 4 + 0.4f); long star = paintedBy(drawShootingStar);
    at(SC_DESERT, W_CLEAR, 0, 0, 83 * 4 + 5); long later = paintedBy(drawShootingStar);
    at(SC_DESERT, W_CLEAR, 0, 0.6f, 83 * 4 + 0.4f); long clouded = paintedBy(drawShootingStar);
    at(SC_DESERT, W_CLEAR, 0.6f, 0, 83 * 4 + 0.4f); long byDay = paintedBy(drawShootingStar);
    CHECK(star > 10 && later == 0 && clouded == 0 && byDay == 0, "a shooting star on a clear night, for under a second in every 83; not under cloud, not by day");
    // an aeroplane's light over the city
    at(SC_CITY, W_CLEAR, 0.1f, 0, 67 * 3 + 9); long plane = paintedBy(drawSkyLife);
    at(SC_DESERT, W_CLEAR, 0.1f, 0, 67 * 3 + 9); long elsewhere = paintedBy(drawSkyLife);
    at(SC_CITY, W_CLEAR, 0.1f, 0, 67 * 3 + 40); long gone = paintedBy(drawSkyLife);
    CHECK(plane == 4 && elsewhere == 0 && gone == 0, "over the city by night an aeroplane's light crosses (two pixels square), and only there");
    // fireflies and butterflies
    long ffNW = 0, ffCity = 0, ffDay = 0, bfDay = 0, bfCity = 0, bfCold = 0, bfNight = 0;
    for (int i = 0; i < 60; i++) {
      float t = 1000 + i * 0.37f;
      at(SC_NORTHWEST, W_CLEAR, 0.2f, 0, t); ffNW += paintedBy(drawGroundLife);
      at(SC_CITY, W_CLEAR, 0.2f, 0, t); ffCity += paintedBy(drawGroundLife);
      at(SC_NORTHWEST, W_CLEAR, 0.5f, 0, t); ffDay += paintedBy(drawGroundLife);
      at(SC_DESERT, W_CLEAR, 1, 0, t); bfDay += paintedBy(drawGroundLife);
      at(SC_CITY, W_CLEAR, 1, 0, t); bfCity += paintedBy(drawGroundLife);
      at(SC_DESERT, W_COLD, 1, 0, t); bfCold += paintedBy(drawGroundLife);
      at(SC_BEACH, W_CLEAR, 0.2f, 0, t); bfNight += paintedBy(drawGroundLife);
    }
    CHECK(ffNW > 100 && ffCity == 0 && ffDay == 0, "fireflies after sundown in the Northwest (and the desert); none in the city, none while it is light");
    CHECK(bfDay > 500 && bfCity == 0 && bfCold == 0 && bfNight == 0, "butterflies by day; none in the city, none in the cold, none at night (the beach has no fireflies either)");
    // smoke from the cabin
    bool keepIn = petInside; float keepDoor = doorAnim; PetMode keepMode = pet.mode;
    at(SC_NORTHWEST, W_SNOW, 0.5f, 1, 500); petInside = false; long smokeSnow = paintedBy(drawGroundLife);
    at(SC_NORTHWEST, W_CLEAR, 0.5f, 0, 500); long smokeClear = paintedBy(drawGroundLife);
    at(SC_NORTHWEST, W_CLEAR, 0.5f, 0, 500); petInside = true; doorAnim = 1; pet.mode = P_HIDE; long smokeHome = paintedBy(drawGroundLife);
    pet.mode = P_SLEEP; long smokeAsleep = paintedBy(drawGroundLife);
    at(SC_DESERT, W_COLD, 0.5f, 0, 500); petInside = false; long smokeDesert = paintedBy(drawGroundLife);
    petInside = keepIn; doorAnim = keepDoor; pet.mode = keepMode;
    CHECK(smokeSnow > 20 && smokeClear == 0 && smokeHome > 20 && smokeAsleep == 0 && smokeDesert == 0,
          "smoke from the cabin's chimney in snow or cold, or when it is at home and awake; not while it sleeps there (the z's rise from the chimney then), and only the cabin has a chimney");
    scene = (Scene)keepScene; weather = keepW; dayAmt = keepDay; cloudAmt = keepCloud; snowAmt = keepSnow; nowS = keepS; run(100); }
  // ----- the polish changes the picture and nothing else -----
  { size_t n = 0; long diff = polishCourses(3, &n);
    if (diff != -1) printf("      the two courses differ at loop %ld of %zu\n", diff, n);
    CHECK(n > 1800 && diff == -1, "the same minutes in the world (touched, fed, through weather, four scenes, bedtime, the hop game) at step 0 and at step 3: after every loop the world's state is the same, and so is the next random number"); }
  // ----- nothing of it is painted behind a card that covers the glass -----
  { long same = 0, tried = 0;
    for (float hour : { 12.5f, 23.0f }) for (int sc = 0; sc < SC_COUNT; sc++) for (Weather w : { W_CLEAR, W_SNOW, W_CLOUDY }) {
      setHour(hour); setScene(sc); setWeather(w); goTo(UI_THREAD); stillOn = false; run(200);
      // (The hop game the course above ended on may still be going, and its score plate is painted whatever card the rig puts over
      //  it: 2,669 dots a picture that are not the polish's. A game that ended between the two measures made them differ, so end it.)
      if (gameOn) endGame(millis());
      polish = 0; long p0 = sim::dotsPainted; pictures(4); long plain = sim::dotsPainted - p0;
      polish = 3; p0 = sim::dotsPainted; pictures(4); long full = sim::dotsPainted - p0;
      tried++; if (plain == full && plain > 4 * 57600) same++; else printf("      under the mail, scene %d: %ld dots at step 0, %ld at step 3\n", sc, plain, full);
    }
    stillOn = true; goTo(UI_WORLD); setScene(0); setWeather(W_CLEAR); setHour(12.5f); run(200);
    CHECK(tried == 24 && same == 24, "under the mail, by day and by night, in every scene and three kinds of weather: step 3 paints not one dot more than step 0 (the card's own)"); }
  // ----- what it costs: dots painted for a picture of the world, by step -----
  { long worst = 0; int inOrder = 0;
    for (int sc = 0; sc < SC_COUNT; sc++) {
      long dots[4];
      for (int st = 0; st < 4; st++) { polish = (uint8_t)st; setScene(sc); setWeather(W_CLEAR); setHour(12.5f); parkPet(112); run(300); long p0 = sim::dotsPainted; pictures(30); dots[st] = (sim::dotsPainted - p0) / 30; }
      printf("    %-10s dots painted a picture: %ld as it was, %ld grounded, %ld with depth, %ld with life (+%ld%%)\n", SCENE_NAME[sc], dots[0], dots[1], dots[2], dots[3], (dots[3] - dots[0]) * 100 / dots[0]);
      if ((dots[3] - dots[0]) * 100 / dots[0] > worst) worst = (dots[3] - dots[0]) * 100 / dots[0];
      // the order of the steps is tried on one and the same moment, drawn by hand at each step: the measures above are a second or so
      // apart, and the clouds and the creature move in between (a step that adds nothing just then, like birds, would look cheaper by a few dots)
      long one[4]; unsigned long t = millis();
      for (int st = 0; st < 4; st++) { polish = (uint8_t)st; long p0 = sim::dotsPainted;
        drawSky(t); sceneBack(); drawClouds(0); drawSkyLife(); drawGround(); sceneProps(); drawPet(t); drawBuddy(); drawBall(); drawGroundLife();
        one[st] = sim::dotsPainted - p0; }
      if (one[1] > one[0] && one[2] > one[1] && one[3] >= one[2]) inOrder++;
      else printf("      %s, one moment: %ld, %ld, %ld, %ld dots by step\n", SCENE_NAME[sc], one[0], one[1], one[2], one[3]);
    }
    polish = 0;
    CHECK(worst <= 25 && inOrder == SC_COUNT, "each step paints more than the one before (the first two always; the third, life, when something of it is about), and all three together add at most a quarter to the dots painted for a picture of the world"); }
  // the stopwatch: pictures by whether the WiFi radio was on. The radio is on from the loop in which the sketch switches it on for a
  // visit to the internet until the one in which it switches it off: here a visit that finds no network, so the radio stays on, waiting
  { polish = 3; goTo(UI_WORLD); run(200);
    bool hadWifi = haveWifi, inRange = sim::wifiInRange;
    haveWifi = false; bool offBefore = !wifiBusy;           // (no visit of its own while the first six are counted)
    paceClear(); sim::micWaitMs = 20; pictures(6);
    haveWifi = true; sim::wifiSaved = true; sim::wifiInRange = false; fetchNow = true; sim::micWaitMs = 50; pictures(4); sim::micWaitMs = 0;
    bool onDuring = wifiBusy;
    CHECK(offBefore && onDuring && pace[UI_WORLD].n == 10 && pace[UI_WORLD].nOn == 4 && pace[UI_WORLD].sumOn == 200 && pace[UI_WORLD].sum == 320, "the stopwatch files each picture by whether the WiFi radio was on: from the loop that switches it on for a visit to the internet");
    sim::serialOut.clear(); key('P');
    CHECK(said("the world: 32 ms on average, 50 at most, over 10 pictures") && said("      with WiFi on: 50 ms over 4 pictures; with it off: 20 ms over 6"), "serial key P: under each screen, its pictures with WiFi on and with it off");
    sim::serialOut.clear(); bool gaveUp = false;            // no network: after 20 seconds it gives up and switches the radio off
    for (int i = 0; i < 700 && !gaveUp; i++) { run(1); gaveUp = said("WiFi did not connect"); }
    bool offAfter = gaveUp && !wifiBusy;                    // (looked at in that very loop: the next may start a visit for waves)
    haveWifi = false; paceClear(); pictures(5); sim::serialOut.clear(); key('P');
    CHECK(offAfter && said("      WiFi was off for all of them"), "until the loop that switches it off; and when it was one or the other throughout, P says so");
    haveWifi = hadWifi; sim::wifiInRange = inRange; }
  // a restart puts the step back as built
  polish = 0; boot(); run(300);
  CHECK(polish == 3, "a restart puts the polish back as built: a step chosen from the bench never outlasts one");
}


// ---------- v0.11.19: the privacy and security fixes ----------
// Every request over HTTPS with the certificate checked; the place to a tenth of a degree, asked of the relay; a
// password on the setup network; friends by their creatures in what goes to the voice; and an update from
// v0.11.18 that leaves everything a unit has where it was.
static bool allChecked() {
  for (auto& u : sim::urls)
    if (u.rfind("https://", 0) != 0 || std::find(sim::checkedUrls.begin(), sim::checkedUrls.end(), u) == sim::checkedUrls.end()) { printf("      not checked: %s\n", u.c_str()); return false; }
  return true;
}
static bool asked(const char* part) { for (auto& u : sim::urls) if (u.find(part) != std::string::npos) return true; return false; }
static std::string wxUrl() { std::string r; for (auto& u : sim::urls) if (u.find("api.open-meteo.com") != std::string::npos) r = u; return r; }
static std::string sketchText() { std::ifstream f(SKETCH); std::stringstream ss; ss << f.rdbuf(); return ss.str(); }

static void t_v1119_checked() {
  relayOn(); bootLive(12); run(30000);
  CHECK(haveWx && haveLoc && netFails == 0, "(a unit with no city typed in has found its place and its weather)");
  CHECK(sim::urls.size() >= 3 && asked("/where") && asked("api.open-meteo.com") && asked("/sync") && allChecked(),
        "the place, the weather and the relay: every request over HTTPS, with the certificate checked");
  CHECK(!asked("ip-api") && !asked("http://"), "nothing over plain HTTP, and the old lookup service is not asked at all");
  std::string src = sketchText();
  CHECK(src.size() > 100000 && src.find("setInsecure") == std::string::npos && src.find("\"http://") == std::string::npos && src.find("ip-api") == std::string::npos,
        "the sketch has no request that takes a certificate on trust, and no plain-HTTP address, anywhere in it");
}
static void t_v1119_badcert() {
  bootLive(12); run(30000);
  CHECK(haveWx && netFails == 0, "(weather in)");
  sim::certOk = false; size_t n0 = sim::urls.size();
  key('r'); run(30000);
  CHECK(sim::urls.size() > n0 && allChecked() && !asked("http://"), "certificates that do not check out: it asks, is refused, and tries nothing weaker");
  CHECK(netFails >= 1 && !halted, "the visit counts as failed and will be tried again; nothing breaks");
  long f0 = sentAll(); run(1000);
  CHECK(sentAll() > f0 && haveWx, "the picture keeps moving, with the weather it had");
  key('T'); run(20000);
  CHECK(said("SECURE TEST 1 (weather service): FAIL") && said("SECURE TEST 2 (GitHub): FAIL"), "key T says FAIL for a certificate that does not check out (before v0.11.19 it said PASS: it did not look)");
  sim::certOk = true; key('r'); run(30000);
  CHECK(netFails == 0 && haveWx, "and with good certificates again, the next visit is fine");
}
static void t_v1119_badcert_new() {                          // a unit that has never had weather, and certificates that never check out
  sim::certOk = false;
  bootLive(12); run(120000);
  CHECK(!haveWx && !haveLoc && !halted && sim::urls.size() >= 1 && allChecked(), "no place and no weather, rather than either taken on trust");
  long f0 = sentAll(); run(1000);
  CHECK(sentAll() > f0 && ui == UI_WORLD, "the toy itself is as ever: it plays without them");
}
static void t_v1119_where() {
  bootLive(12); run(30000);
  CHECK(asked("companion-relay.crosscutanalytics.com/where") && haveLoc && lat == tenth(40.0f) && lon == tenth(-100.0f) && region == sim::wxRegion.c_str(),
        "no city typed in: the rough place comes from the relay, with the region for the scenery");
  CHECK(wxUrl().find("latitude=40.0&longitude=-100.0&") != std::string::npos, "and the weather is asked for that place, to one decimal");
  CHECK(sim::nvs["lat"] == "40" && sim::nvs["lon"] == "-100" && !sim::nvs.count("place"), "which is all that is kept");
}
static void t_v1119_where_down() {                           // the relay cannot say (not deployed yet, or out of reach)
  sim::whereWorks = false;
  bootLive(12); run(30000);
  CHECK(!haveLoc && !haveWx && !asked("api.open-meteo.com") && !halted, "a new unit with no city and no answer from the relay: no place, so no weather is asked for");
  CHECK(!asked("ip-api") && allChecked(), "and it asks nobody else");
  sim::whereWorks = true; key('r'); run(30000);
  CHECK(haveLoc && haveWx, "once the relay answers, the next visit has both");
}
static void t_v1119_city() {                                 // a city typed in on the setup page
  sim::geoLat = "33.44838"; sim::geoLon = "-112.07404";
  makeSetUp(); sim::nvs["city"] = "Testville"; sim::nvsSave(); setHour(12); boot(); run(30000);
  CHECK(haveLoc && haveWx && lat == tenth(33.4f) && lon == tenth(-112.1f), "the town's place is rounded to a tenth of a degree as it arrives");
  CHECK(strtof(sim::nvs["lat"].c_str(), nullptr) == tenth(33.4f) && strtof(sim::nvs["lon"].c_str(), nullptr) == tenth(-112.1f), "and kept that way");
  CHECK(wxUrl().find("latitude=33.4&longitude=-112.1&") != std::string::npos, "the weather service is told no more than that");
  CHECK(!asked("/where") && !said("33.44") && !said("112.07"), "a typed city does not ask where the connection is, and the finer figures are not even in the log");
}
static void t_v1119_old_place() {                            // a unit that found its place under v0.11.18: four decimals kept
  makeSetUp(); sim::nvs["lat"] = "33.4483986"; sim::nvs["lon"] = "-112.073997"; sim::nvs["haveLoc"] = "1"; sim::nvs["region"] = "Arizona"; sim::nvsSave();
  sim::whereWorks = false;                                   // and the relay cannot say where it is now
  setHour(12); boot();
  CHECK(haveLoc && lat == tenth(33.4f) && lon == tenth(-112.1f), "the place it kept is rounded as it starts");
  CHECK(strtof(sim::nvs["lat"].c_str(), nullptr) == tenth(33.4f) && strtof(sim::nvs["lon"].c_str(), nullptr) == tenth(-112.1f), "where it is kept, too, before it goes online at all");
  run(30000);
  CHECK(haveWx && wxUrl().find("latitude=33.4&longitude=-112.1&") != std::string::npos && region == "Arizona", "with no answer from the relay it keeps the place it had, and has its weather");
}
static void t_v1119_old_place_again() {
  sim::whereWorks = false; setHour(12); boot();
  std::string a = sim::nvs["lat"], b = sim::nvs["lon"];
  CHECK(lat == tenth(33.4f) && lon == tenth(-112.1f), "(the next start finds it rounded)");
  sim::nvs["lat"] = "x"; prefs.putBool("probe", true);
  CHECK(sim::nvs["lat"] == "x", "and writes nothing: the rounding is done once");
  sim::nvs["lat"] = a; sim::nvsSave();
}
static bool passShaped(const std::string& p) {
  if (p.size() != 9 || p[4] != '-') return false;
  for (size_t i = 0; i < 9; i++) if (i != 4 && !strchr("abcdefghjkmnpqrstuvwxyz23456789", p[i])) return false;
  return true;
}
static bool onPortalScreen(const std::string& t) { return std::find(sim::portalScreen.begin(), sim::portalScreen.end(), t) != sim::portalScreen.end(); }
static void t_v1119_pass() {                                 // a new unit: the setup page opens at once
  boot();
  std::string p = sim::portalPass;
  printf("      the setup network: \"%s\", password \"%s\"\n", sim::portalName.c_str(), p.c_str());
  CHECK(passShaped(p), "the setup network has a password: four and four letters and digits, none that look alike");
  CHECK(onPortalScreen(p) && onPortalScreen(sim::portalName) && onPortalScreen("Password:"), "the screen shows the network's name and its password");
  CHECK(!said(p.c_str()), "the password is not in the serial log");
  bool kept = false; for (auto& kv : sim::nvs) if (kv.second.find(p) != std::string::npos) kept = true;
  CHECK(!kept && apPass[0] == 0, "it is kept nowhere, and forgotten when the page closes");
  CHECK(p.find(unitId) == std::string::npos && p.find("C3B2A1") == std::string::npos, "it is not made from anything the network's name gives away");
  std::ofstream(sim::dir + "/pass1.txt") << p;
}
static void t_v1119_pass_again() {                           // the same unit, switched on again: another password
  boot();
  std::string was; std::ifstream(sim::dir + "/pass1.txt") >> was;
  CHECK(passShaped(sim::portalPass) && passShaped(was) && sim::portalPass != was, "every time the setup page opens, a new password");
}
static void t_v1119_pass_later() {                           // a unit in use: holding BOOT opens setup
  bootLive(12); run(3000);
  CHECK(sim::portalsShown == 0 && sim::portalPass.empty(), "(set up and online: no setup network at all)");
  bootPress(6200); run(500);
  std::string p1 = sim::portalPass;
  CHECK(sim::portalsShown == 1 && passShaped(p1) && onPortalScreen(p1), "the setup page opened later has a password too, on the screen");
  bootPress(6200); run(500);
  CHECK(sim::portalsShown == 2 && passShaped(sim::portalPass) && sim::portalPass != p1, "and a different one the next time");
}
static void t_v1119_pass_screen() {                          // the screen itself, with the widest things it can be asked to show
  bootLive(12); run(1000);
  const char* widest[3] = { "wwww-wwww", "mmmm-mmmm", "2222-2222" };
  int faults = 0;
  for (int i = 0; i < 3; i++) {
    strlcpy(apPass, widest[i], sizeof(apPass)); strlcpy(apName, "Companion-Setup-DDDDDD", sizeof(apName));
    targetN = 0; sim::texts.clear(); drawSetupJoin();
    RoundFaults f = roundFaults(true); faults += f.textOut;
  }
  CHECK(faults == 0, "the name and the widest password there can be both sit inside the round screen's text area");
  canvas.setFont(&fonts::Font4);
  CHECK(canvas.fontHeight() >= 26, "the password is in the large font");
  int distinct = 0; { std::set<std::string> seen; for (int i = 0; i < 200; i++) { newApPass(); if (passShaped(apPass)) seen.insert(apPass); } distinct = (int)seen.size(); }
  CHECK(distinct == 200, "two hundred made in a row are all well formed and all different");
  apPass[0] = 0;
}
static void t_v1119_voice() {                                // what goes to the relay for the voice names creatures, not people
  onBattery(); relayOn(); bootLive(12); run(8000);
  CHECK(friendN >= 1 && strcmp(friends[0].name, "Sam") == 0, "(a friend whose owner is Sam, and whose kitten has no name yet)");
  char t[48]; Recent r; memset(&r, 0, sizeof(r)); r.kind = EV_MSG_IN; r.a = MK_HEART; strcpy(r.who, "BBBBBB");
  recentText(r, t, sizeof(t));
  CHECK(strcmp(t, "got a heart from a kitten") == 0, "a message from it is told by the kind of creature it is");
  strlcpy(friends[0].pname, "Biscuit", sizeof(friends[0].pname)); recentText(r, t, sizeof(t));
  CHECK(strcmp(t, "got a heart from Biscuit") == 0, "or by the creature's own name");
  bool clean = true, fits = true;
  strlcpy(friends[0].name, "Bartholomew Jr", sizeof(friends[0].name)); strlcpy(friends[0].pname, "Twelve chars", sizeof(friends[0].pname));
  for (int k = EV_MSG_IN; k <= EV_MSG_OUT; k++) for (int a = 0; a < MK_COUNT; a++) {
    r.kind = (uint8_t)k; r.a = (uint16_t)a;
    if (!recentText(r, t, sizeof(t))) continue;
    if (strstr(t, "Bartholomew")) clean = false;
    if (strlen(t) > 40) { fits = false; printf("      too long: '%s'\n", t); }
  }
  CHECK(clean, "its owner's name is in none of them, whatever was sent");
  CHECK(fits, "and each still fits the 40 letters the relay keeps");
  char shown[24]; friendShort("BBBBBB", shown, sizeof(shown));
  CHECK(strstr(shown, "Bartholomew") != nullptr, "on the toy's own screen a friend is named as ever");
}

// ---------- v0.11.90 (toward v0.12's scrapbook): how it looked, kept beside each dated moment ----------
static int lkWx(const DiaryLook& k) { return k.a & 15; }
static int lkScene(const DiaryLook& k) { return (k.a >> 4) & 3; }
static int lkHat(const DiaryLook& k) { return k.b >> 3; }
static int lkPal(const DiaryLook& k) { return k.b & 7; }
static int lkHour(const DiaryLook& k) { return k.c >> 3; }
static int lkKind(const DiaryLook& k) { return (k.c >> 1) & 3; }
static int looksKnown() { int n = 0; for (int i = 0; i < dLooks.n; i++) if (lookKnown(dLooks.e[i])) n++; return n; }
static void t_v1190_looks() {
  onBattery(); setDate(6, 10); bootLive(14); run(3000); quiet();
  CHECK(sizeof(DiaryLook) == 3 && sizeof(DiaryLooks) == 292 && sizeof(DiaryLog) == 772 && DIARY_VER == 1, "three bytes a moment, 292 in all; the diary's own blocks and their version are what they were");
  CHECK(dLooks.n == dLog.n && looksOn, "(as many looks as dated moments, from the start)");
  setScene(1); setWeather(W_RAIN); hatSel = HAT_CROWN; noHat = false; petPal = 2;
  { int wx = -1; for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == EV_WX && dLog.e[i].a == W_RAIN) wx = i;
    CHECK(wx >= 0 && lookKnown(dLooks.e[wx]) && lkWx(dLooks.e[wx]) == W_RAIN, "its first rain is a dated moment, and that moment's look is of the rain"); }
  int n0 = dLog.n;
  diaryNote(EV_NAMED, 0, 0, simNow(), false);
  DiaryLook k = dLooks.e[dLog.n - 1];
  CHECK(dLog.n == n0 + 1 && dLooks.n == dLog.n && lookKnown(k), "a dated moment gets its look");
  CHECK(lkWx(k) == W_RAIN && lkScene(k) == 1 && lkHat(k) == HAT_CROWN && lkPal(k) == 2 && lkKind(k) == petKind && lkHour(k) == (int)dayHour && !(k.a & 0x40),
        "rain, the forest, the crown, its colors, its kind, the hour, out of doors: as it was");
  weather = W_SNOW; hatSel = HAT_FLOWER; petInside = true;
  key('g'); run(500); gameScore = 23; key('g'); run(500);              // a best score: a dated moment the ordinary way
  petInside = false;
  int best = -1; for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == EV_BEST) best = i;
  CHECK(best >= 0 && lookKnown(dLooks.e[best]) && lkWx(dLooks.e[best]) == W_SNOW && lkHat(dLooks.e[best]) == HAT_FLOWER, "one made by playing gets the look of that moment, not of the one before");
  CHECK(lkWx(dLooks.e[n0]) == W_RAIN, "and the earlier one keeps its own");
  saveCare(); diarySave(true);
  CHECK(prefs.getBytesLength("dlook") == sizeof(DiaryLooks) && prefs.getBytesLength("dlog") == sizeof(DiaryLog) && !dLooksDirty, "it is saved beside the list, in a block of its own");
}
static void t_v1190_looks_again() {                          // a restart, and then more moments than the list holds
  onBattery(); boot(); run(1000);
  int named = -1; for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == EV_NAMED) named = i;
  CHECK(dLooks.n == dLog.n && named >= 0 && lookKnown(dLooks.e[named]) && lkWx(dLooks.e[named]) == W_RAIN && lkHat(dLooks.e[named]) == HAT_CROWN, "after a restart each moment still has its look");
  for (int i = 0; i < DIARY_NOTES + 5; i++) { weather = (Weather)(i % W_COUNT); diaryNote(EV_UPDATE, (uint8_t)(i & 255), (uint16_t)(1000 + i), simNow() + (uint32_t)i * 4000u, false); }
  bool with = dLog.n == DIARY_NOTES && dLooks.n == DIARY_NOTES;
  for (int i = 0; i < dLog.n; i++) { int made = dLog.e[i].b - 1000; if (made < 0 || lkWx(dLooks.e[i]) != made % W_COUNT || !lookKnown(dLooks.e[i])) with = false; }
  CHECK(with && dLog.e[0].b == 1005, "when the list is full and the oldest go, every look stays with its own moment");
  diarySave(true);
  // an older version runs for a while and adds a moment of its own: it rewrites the list and knows nothing of the looks
  DiaryLog theirs = dLog;
  memmove(&theirs.e[0], &theirs.e[1], sizeof(DiaryNote) * (DIARY_NOTES - 1));
  theirs.e[DIARY_NOTES - 1] = { simNow() + 900000u, EV_NAMED, 0, 0 };
  prefs.putBytes("dlog", &theirs, sizeof(theirs));
}
static void t_v1190_looks_older() {                          // back on this version
  onBattery(); boot();
  CHECK(diaryOn && dLog.n == DIARY_NOTES && (dLog.e[DIARY_NOTES - 1].kind & 0x7F) == EV_NAMED && dLog.e[0].b == 1006, "the list is exactly as the older version left it");
  CHECK(dLooks.n == dLog.n && looksKnown() == 0, "its looks no longer fit the list, so every one is 'not known' rather than on the wrong moment");
  weather = W_FOG; diaryNote(EV_UPDATE, 1, 5000, simNow() + 950000u, false);
  CHECK(looksKnown() == 1 && lkWx(dLooks.e[dLog.n - 1]) == W_FOG, "and from here on it keeps them again");
  diarySave(true);
  DiaryLooks newer; memset(&newer, 7, sizeof(newer)); newer.ver = LOOK_VER + 1;      // a later version's record, in a layout this one cannot read
  prefs.putBytes("dlook", &newer, sizeof(newer));
}
static void t_v1190_looks_newer() {
  sim::nvsLoad(); std::string theirs = sim::nvs["dlook"];
  onBattery(); boot();
  CHECK(diaryOn && !looksOn && looksKnown() == 0, "a later version's record of the looks: the diary is read as ever, the looks are 'not known'");
  int n = dLog.n; weather = W_HOT; diaryNote(EV_UPDATE, 2, 6000, simNow() + 990000u, false); diarySave(true);
  CHECK(dLog.n == n && !dLogDirty && sim::nvs["dlook"] == theirs && theirs.size() == 2 * sizeof(DiaryLooks), "moments are still saved, and that record is never written over");
  key('G'); run(500); key('G'); run(3000);                    // the gift-wrap reset
  CHECK(!sim::nvs.count("dlook") && !sim::nvs.count("dlog"), "the gift-wrap reset clears it with the rest of the diary");
}


// ---------- v0.11.90 (toward v0.12): the scrapbook's list of pages ----------
static BookPage g_pg[BOOK_MAX];
static int pagesOf(int ch) { return bookPages(ch, g_pg, BOOK_MAX); }
static int pageOfKind(int n, int type, int kind) { for (int i = 0; i < n; i++) if (g_pg[i].type == type && g_pg[i].kind == kind) return i; return -1; }
static bool inOrder(int n) { for (int i = 2; i < n; i++) if (g_pg[i].when < g_pg[i - 1].when) return false; return true; }   // (after the page that opens the chapter)
static void t_v1190_book() {
  onBattery(); setDate(6, 10); relayOn(); bootLive(10); run(3000); quiet();
  CHECK(pagesOf(CH_FINDS) == 0 && pagesOf(CH_FRIENDS) == 0, "(a new day: no finds, no friends' pages yet)");
  int n = pagesOf(CH_FIRSTS);
  CHECK(n >= 1 && g_pg[0].type == PG_FIRST && g_pg[0].kind == EV_MET, "the book opens on the day they met");
  boopIt(); boopIt(); key('f'); run(9000); key('g'); run(500); gameScore = 23; key('g'); run(500);
  sim::accelG = 3.0f; run(400); sim::accelG = 1.0f; run(200); sim::accelG = 3.0f; run(400); sim::accelG = 1.0f; run(4000);    // shaken dizzy
  n = pagesOf(CH_FIRSTS);
  CHECK(pageOfKind(n, PG_FIRST, EV_SNACK) >= 0 && pageOfKind(n, PG_FIRST, EV_GAME) >= 0 && inOrder(n), "a first snack and a first hop game each have a page, in the order they happened");
  bool never = true; for (int i = 0; i < n; i++) if (g_pg[i].kind == EV_DIZZY || g_pg[i].kind == EV_BOOP || g_pg[i].kind == EV_CHARGE || g_pg[i].kind == EV_UPDATE || g_pg[i].kind == EV_GRUMPY || g_pg[i].kind == EV_WOKE) never = false;
  CHECK(never && dCore.first[EV_DIZZY] != 0, "being dizzy happened and is in the diary, and is not a page; nor are boops, charging or updates");
  int snacksPage = pageOfKind(n, PG_FIRST, EV_SNACK); key('f'); run(9000);
  CHECK(pagesOf(CH_FIRSTS) == n && pageOfKind(n, PG_FIRST, EV_SNACK) == snacksPage, "a second snack is a number, not a page");
  // weather firsts carry their look; a level and the best score go to Special; a friend's first message to Friends
  setScene(2); hatSel = HAT_PARTY; noHat = false; setWeather(W_SNOW);
  happened(EV_LEVEL, 3);
  g_relay.waiting.push_back("w BBBBBB 1 10");
  for (int i = 0; i < 4 * 60 * 10 && !dCore.count[EV_MSG_IN] && !halted; i++) { lastMotionAt = millis(); run(100); }
  run(3000);
  n = pagesOf(CH_FIRSTS);
  int wx = -1; for (int i = 0; i < n; i++) if (g_pg[i].type == PG_WEATHER && g_pg[i].a == W_SNOW) wx = i;
  CHECK(wx >= 0 && g_pg[wx].hasLook && (g_pg[wx].look.a & 15) == W_SNOW && ((g_pg[wx].look.a >> 4) & 3) == 2 && (g_pg[wx].look.b >> 3) == HAT_PARTY, "its first snow has a page, with the look of that moment: snow, the beach, the party hat");
  CHECK(pageOfKind(n, PG_FIRST, EV_MET) == 0 && g_pg[0].hasLook, "the day they met still opens the chapter (on a unit set up under this version it has its look too)");
  diaryNote(EV_BEST, 0, 9, simNow() + 90000u, false);          // the next day's best is a lower score
  n = pagesOf(CH_SPECIAL);
  CHECK(n >= 3 && g_pg[0].type == PG_NUMBERS && inOrder(n), "Special opens with the numbers");
  int l2 = -1, l3 = -1, bestPg = -1; for (int i = 0; i < n; i++) { if (g_pg[i].type == PG_LEVEL && g_pg[i].a == 2) l2 = i; if (g_pg[i].type == PG_LEVEL && g_pg[i].a == 3) l3 = i; if (g_pg[i].type == PG_BEST) bestPg = i; }
  CHECK(l2 >= 0 && l3 >= 0 && g_pg[l3].when == dCore.levelAt[3] && g_pg[l3].hasLook, "each level reached has a page with its date (a level jumped over too)");
  { int bests = 0; for (int i = 0; i < n; i++) if (g_pg[i].type == PG_BEST) bests++;
    CHECK(bestPg >= 0 && g_pg[bestPg].b == 23 && bests == 1, "and the best hop score has one page: the best of all, not each day's"); }
  n = pagesOf(CH_FRIENDS);
  CHECK(n == 1 && g_pg[0].type == PG_FRIEND && (((unsigned long)g_pg[0].a << 16) | g_pg[0].b) == 0xBBBBBBUL, "a friend's first message has a page that knows which friend");
  // asking for the pages changes nothing
  DiaryCore c0 = dCore; DiaryLog l0 = dLog; DiaryLooks k0 = dLooks; bool d0 = dCoreDirty, d1 = dLogDirty, d2 = dLooksDirty; unsigned long soon = diarySoonAt;
  for (int ch = 0; ch < CH_COUNT; ch++) pagesOf(ch);
  CHECK(memcmp(&c0, &dCore, sizeof(c0)) == 0 && memcmp(&l0, &dLog, sizeof(l0)) == 0 && memcmp(&k0, &dLooks, sizeof(k0)) == 0 && d0 == dCoreDirty && d1 == dLogDirty && d2 == dLooksDirty && soon == diarySoonAt,
        "making the list reads the diary and changes none of it");
  BookPage two[2]; CHECK(bookPages(CH_FIRSTS, two, 2) == 2 && bookPages(CH_FIRSTS, nullptr, 5) == 0, "it never writes past the room it is given");
  saveCare(); diarySave(true);
}
static void t_v1190_book_again() {                           // after a restart the book is the same book
  onBattery(); boot(); run(1000);
  int n = pagesOf(CH_FIRSTS); char a[40], b[40];
  CHECK(n >= 4 && g_pg[0].kind == EV_MET && inOrder(n), "the same pages after a restart");
  bool same = true; for (int i = 0; i < n; i++) { bookCaption(g_pg[i], a, sizeof(a)); bookCaption(g_pg[i], b, sizeof(b)); if (strcmp(a, b) != 0 || !a[0]) same = false; }
  CHECK(same, "and a page says the same thing each time it is asked");
}
static void t_v1190_book_captions() {                        // every caption there can be, measured in the page's bold font
  bootLive(12); run(500);
  canvas.setFont(&fonts::FreeSansBold9pt7b);
  int count = 0, wide = 0, odd = 0; int widest = 0; char worst[40] = "", t[40];
  auto look = [&](const BookPage& p) {
    bookCaption(p, t, sizeof(t)); count++;
    int w = canvas.textWidth(t); if (w > widest) { widest = w; strlcpy(worst, t, sizeof(worst)); }
    if (w > BOOK_CAPTION_W || !t[0]) { wide++; printf("      does not fit, or empty: '%s' (%d)\n", t, w); }
    for (const char* q = t; *q; q++) if ((unsigned char)*q < 32 || (unsigned char)*q > 126) odd++;
  };
  BookPage p;
  for (uint32_t day = 0; day < 2; day++) {
    for (uint8_t k : BOOK_FIRSTS) { memset(&p, 0, sizeof(p)); p.type = PG_FIRST; p.kind = k; p.when = day * 86400UL; look(p); }
    memset(&p, 0, sizeof(p)); p.type = PG_FRIEND; p.kind = EV_FRIEND; p.when = day * 86400UL; look(p);
  }
  for (int w = 0; w < W_COUNT + 1; w++) { memset(&p, 0, sizeof(p)); p.type = PG_WEATHER; p.kind = EV_WX; p.a = (uint8_t)w; look(p); }
  memset(&p, 0, sizeof(p)); p.type = PG_NUMBERS; look(p);
  for (int l = 2; l <= 20; l++) { memset(&p, 0, sizeof(p)); p.type = PG_LEVEL; p.kind = EV_LEVEL; p.a = (uint8_t)l; look(p); }
  for (unsigned s : { 0u, 9u, 23u, 999u, 65535u }) { memset(&p, 0, sizeof(p)); p.type = PG_BEST; p.kind = EV_BEST; p.b = (uint16_t)s; look(p); }
  for (int h = HAT_NONE; h < HAT_END; h++) { memset(&p, 0, sizeof(p)); p.type = PG_DAY; p.kind = EV_HOLIDAY; p.a = (uint8_t)h; look(p); }
  for (int k : { EV_BIRTHDAY, EV_GOTCHA }) { memset(&p, 0, sizeof(p)); p.type = PG_DAY; p.kind = (uint8_t)k; look(p); }
  printf("      %d captions; the widest is '%s' at %d of %d\n", count, worst, widest, BOOK_CAPTION_W);
  CHECK(count >= 75 && wide == 0, "every caption fits its line on the page");
  CHECK(odd == 0, "in plain letters, which are all the fonts have");
}

// A unit that has lived under v0.11.18 takes this version. Run by upgrade.sh, which builds the published v0.11.18
// from the repository's history, lives a few days with it, and hands the stored state to these checks (UPGRADE_FROM).
static std::map<std::string, std::string> g_nvs0, g_files0;
static std::vector<std::string> changedKeys() {
  std::vector<std::string> c;
  for (auto& kv : g_nvs0) if (!sim::nvs.count(kv.first)) c.push_back("-" + kv.first); else if (sim::nvs[kv.first] != kv.second) c.push_back(kv.first);
  for (auto& kv : sim::nvs) if (!g_nvs0.count(kv.first)) c.push_back("+" + kv.first);
  return c;
}
static std::string joined(const std::vector<std::string>& v) { std::string s; for (auto& x : v) s += (s.empty() ? "" : " ") + x; return s; }
static void upStart() {
  sim::nvsLoad(); sim::filesLoad(); g_nvs0 = sim::nvs; g_files0 = sim::files;
  onBattery(); relayOn(); boot();
}
static void t_up_1() {
  sim::nvsLoad();
  CHECK(sim::nvs.count("owner") && sim::nvs.count("xp") && sim::nvs.count("fkey") && strtof(sim::nvs["lat"].c_str(), nullptr) != tenth(strtof(sim::nvs["lat"].c_str(), nullptr)),
        "(a unit that has lived under v0.11.18: an owner, progress, its key for the relay, and its place to four decimals)");
  upStart();
  std::vector<std::string> ch = changedKeys();
  printf("      %zu settings and %zu stored files before; changed by the first start on v%s: %s\n", g_nvs0.size(), g_files0.size(), FW_VERSION, joined(ch).c_str());
  printf("      it is %s's %s %s, level %d with %.0f points, %d diary days, %d diary notes, %d messages kept, %d friends\n",
         ownerName.c_str(), PET_NAME[petKind], petName.c_str(), level, (double)xpF, (int)dDays.n, (int)dLog.n, msgLogN, friendN);
  bool onlyPlace = true; for (auto& k : ch) if (k != "lat" && k != "lon") onlyPlace = false;
  CHECK(onlyPlace && ch.size() == 2, "the first start changes two stored settings, the two halves of its place, and nothing else");
  CHECK(sim::files == g_files0 && g_files0.size() >= 1, "every stored file (the diary among them) is byte for byte as it was");
  CHECK(sim::portalsShown == 0 && everSetUp && sim::wifiSaved, "it does not ask to be set up again: its WiFi and its setup are as they were");
  CHECK(ownerName == "Sam" && petName == "Biscuit" && petKind == 3 && city == "Testville" && level >= 2 && xpF > 20, "its owner, its name, its kind, its town and its progress are what they were");
  CHECK(diaryOn && dDays.n >= 3 && dLog.n >= 3 && dCore.first[EV_MET] != 0 && msgLogN >= 2, "its diary has its days, its notes and the day they met; its messages are there");
  CHECK(sim::nvs["fkey"] == g_nvs0["fkey"] && strcmp(friendKey, g_nvs0["fkey"].c_str()) == 0, "its key for the relay is the same, so the relay still knows it");
  // (v0.11.90) the scrapbook, made from a diary that v0.11.18 wrote: its pages are there, and none claims a look
  { int nf = pagesOf(CH_FIRSTS); bool none = true; for (int i = 0; i < nf; i++) if (g_pg[i].hasLook) none = false;
    int firsts = nf, opens = nf ? g_pg[0].kind : -1;
    int ns = pagesOf(CH_SPECIAL); int levels = 0; for (int i = 0; i < ns; i++) { if (g_pg[i].type == PG_LEVEL) levels++; if (g_pg[i].hasLook) none = false; }
    int nfr = pagesOf(CH_FRIENDS); for (int i = 0; i < nfr; i++) if (g_pg[i].hasLook) none = false;
    printf("      its book: %d pages in Firsts, %d in Friends, %d in Special (%d levels)\n", firsts, nfr, ns, levels);
    CHECK(firsts >= 5 && opens == EV_MET && nfr >= 1 && levels == level - 1 && ns >= levels + 1, "the book made from that diary has its firsts, its friend's first message and its levels");
    CHECK(none && looksKnown() == 0, "and every look is 'not known': v0.11.18 kept none, and none is made up"); }
  uint32_t met = dCore.first[EV_MET]; int days = dDays.n, notes = dLog.n; float xp = xpF;
  quiet(); run(60000);
  CHECK(haveWx && wxUrl().find("latitude=33.4&longitude=-112.1&") != std::string::npos && allChecked(), "online it has its weather, for the rounded place, over checked connections only");
  boopIt(); boopIt(); key('f'); run(9000); saveCare(); diarySave(true);
  CHECK(dCore.first[EV_MET] == met && dDays.n >= days && dLog.n >= notes && xpF >= xp && !halted, "and life goes on from where it was: nothing in the diary or the progress went back");
}
static void t_up_2() {                                       // an ordinary restart on the new version
  upStart();
  std::vector<std::string> ch = changedKeys();
  printf("      changed by the next start: %s\n", ch.empty() ? "(nothing)" : joined(ch).c_str());
  CHECK(ch.empty() && sim::files == g_files0, "the next start changes nothing at all");
  CHECK(ownerName == "Sam" && petName == "Biscuit" && dDays.n >= 3 && sim::portalsShown == 0, "and everything is still there");
}



// ---------- v0.12 art gate: first drawings of finds (NOT in the firmware; pictures for the owner to judge) ----------
// The plan says no system is built before its drawings have been seen on a sheet. These are proposals, drawn with
// the sketch's own helpers at the sizes they would have: about 16 canvas dots on the shelf or the ground, and
// larger on their page in the book.
static const char* FIND_NAME[12] = { "shell", "feather", "acorn", "pebble", "button", "bottle cap", "pinecone", "clover", "sea glass", "marble", "old key", "starfish" };
static void drawFind(int k, float x, float y, float s) {
  auto X = [&](float v) { return x + v * s; }; auto Y = [&](float v) { return y + v * s; };
  const Col ink = { 60, 44, 40 };
  switch (k) {
    case 0:                                                   // shell: a fan with ribs
      fCirc(X(0), Y(-1), 7 * s, { 250, 214, 196 }); fRR(X(-8), Y(1), 16 * s, 7 * s, 0, { 246, 238, 220 });
      fTri(X(-7), Y(0), X(7), Y(0), X(0), Y(7), { 250, 214, 196 });
      for (int i = -2; i <= 2; i++) ln(X(0), Y(6), X(i * 3.0f), Y(-7 + fabsf(i) * 1.2f), { 222, 150, 140 });
      fRR(X(-2), Y(5), 4 * s, 2.5f * s, 1, { 222, 150, 140 });
      break;
    case 1:                                                   // feather
      fEll(X(1), Y(-1), 3.2f * s, 7 * s, { 70, 170, 190 }); fEll(X(2), Y(-2), 1.4f * s, 5 * s, { 150, 220, 225 });
      ln(X(-3), Y(8), X(2), Y(-7), { 250, 246, 236 }); ln(X(-2), Y(8), X(-4), Y(8), ink);
      break;
    case 2:                                                   // acorn
      fEll(X(0), Y(2), 5 * s, 6 * s, { 196, 138, 72 }); fEll(X(-1.5f), Y(1), 1.5f * s, 3 * s, { 226, 176, 110 });
      fRR(X(-6), Y(-5), 12 * s, 5 * s, 2.5f * s, { 122, 82, 50 }); fRR(X(-1), Y(-8), 2 * s, 3.5f * s, 1, { 92, 60, 38 });
      break;
    case 3:                                                   // pebble
      fEll(X(0), Y(2), 7.5f * s, 5 * s, { 150, 154, 168 }); fEll(X(-2), Y(0), 3.5f * s, 1.6f * s, { 204, 208, 218 });
      ln(X(-3), Y(4), X(4), Y(3), { 250, 246, 236 });
      break;
    case 4:                                                   // button
      fCirc(X(0), Y(0), 7 * s, { 196, 60, 70 }); fCirc(X(0), Y(0), 5 * s, { 232, 96, 100 });
      fCirc(X(-2), Y(-1.5f), 1.1f * s, ink); fCirc(X(2), Y(-1.5f), 1.1f * s, ink); fCirc(X(-2), Y(2), 1.1f * s, ink); fCirc(X(2), Y(2), 1.1f * s, ink);
      break;
    case 5:                                                   // bottle cap, crimped
      for (int i = 0; i < 10; i++) fCirc(X(cosf(i * 0.628f) * 6.2f), Y(sinf(i * 0.628f) * 6.2f), 1.8f * s, { 190, 140, 40 });
      fCirc(X(0), Y(0), 6 * s, { 255, 194, 77 }); fCirc(X(0), Y(0), 3.5f * s, { 255, 226, 150 });
      fTri(X(-1.5f), Y(-2), X(-1.5f), Y(2), X(2.2f), Y(0), { 190, 140, 40 });
      break;
    case 6:                                                   // pinecone
      fEll(X(0), Y(1), 5 * s, 7 * s, { 110, 72, 44 });
      for (int r = 0; r < 4; r++) for (int c = -1; c <= 1; c++) { float w = (r == 0 || r == 3) ? 0.6f : 1.0f; fEll(X(c * 3.0f * w + ((r & 1) ? 1.5f : 0)), Y(-4 + r * 3.2f), 1.6f * s, 1.3f * s, { 176, 124, 76 }); }
      fRR(X(-1), Y(-9), 2 * s, 3 * s, 1, { 80, 120, 60 });
      break;
    case 7:                                                   // four-leaf clover
      ln(X(0), Y(1), X(2), Y(8), { 60, 130, 70 }); ln(X(1), Y(1), X(3), Y(8), { 60, 130, 70 });
      fCirc(X(-3), Y(-3), 3.4f * s, { 80, 176, 96 }); fCirc(X(3), Y(-3), 3.4f * s, { 80, 176, 96 }); fCirc(X(-3), Y(2.5f), 3.4f * s, { 80, 176, 96 }); fCirc(X(3), Y(2.5f), 3.4f * s, { 80, 176, 96 });
      fCirc(X(-3.5f), Y(-3.8f), 1.2f * s, { 150, 220, 150 }); fCirc(X(2.5f), Y(-3.8f), 1.2f * s, { 150, 220, 150 });
      break;
    case 8:                                                   // sea glass
      fTri(X(-7), Y(4), X(6), Y(6), X(1), Y(-7), { 96, 200, 190 }); fRR(X(-6), Y(1), 11 * s, 5 * s, 2.5f * s, { 96, 200, 190 });
      fTri(X(-3), Y(2), X(2), Y(3), X(0.5f), Y(-3.5f), { 170, 232, 222 }); ln(X(-5), Y(5), X(4), Y(6), { 60, 150, 150 });
      break;
    case 9:                                                   // marble
      fCirc(X(0), Y(0), 6.5f * s, { 64, 110, 210 }); fEll(X(1), Y(1), 4.5f * s, 2 * s, { 250, 246, 236 }); fEll(X(1), Y(2), 3.5f * s, 1.2f * s, { 236, 96, 120 });
      fCirc(X(-2.5f), Y(-3), 1.6f * s, { 200, 224, 255 });
      break;
    case 10:                                                  // old key
      fCirc(X(-4.5f), Y(0), 3.8f * s, { 214, 160, 60 }); fCirc(X(-4.5f), Y(0), 1.7f * s, { 246, 238, 220 });
      fRR(X(-1.5f), Y(-1.2f), 10 * s, 2.4f * s, 1, { 214, 160, 60 }); fRR(X(4.5f), Y(1), 1.8f * s, 3.4f * s, 0, { 214, 160, 60 }); fRR(X(7), Y(1), 1.6f * s, 2.4f * s, 0, { 214, 160, 60 });
      break;
    default:                                                  // starfish
      for (int i = 0; i < 5; i++) { float a = -1.5708f + i * 1.2566f; fTri(X(cosf(a) * 8), Y(sinf(a) * 8), X(cosf(a + 1.9f) * 3.2f), Y(sinf(a + 1.9f) * 3.2f), X(cosf(a - 1.9f) * 3.2f), Y(sinf(a - 1.9f) * 3.2f), { 244, 140, 70 }); }
      fCirc(X(0), Y(0), 3.6f * s, { 244, 140, 70 }); fCirc(X(0), Y(0), 1.4f * s, { 255, 200, 140 });
      break;
  }
}
static void t_pictures_finds() {
  bootLive(12); run(3000); setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(120); run(500);
  // 1. at the size they would have in the world and on the shelf (16 dots), on the real world's picture
  for (int i = 0; i < 12; i++) drawFind(i, 55 + (i % 6) * 26, i < 6 ? 196 : 214, 1.0f);
  dumpFrame("finds_world");
  // 2. twice that, on the book's paper, as on their own pages
  canvas.fillScreen(canvas.color565(246, 238, 220));
  for (int i = 0; i < 12; i++) drawFind(i, 63 + (i % 4) * 38, 78 + (i / 4) * 42, 2.0f);
  dumpFrame("finds_page");
  // 3. at 16 dots on paper, to judge whether each still reads at that size
  canvas.fillScreen(canvas.color565(246, 238, 220));
  for (int i = 0; i < 12; i++) drawFind(i, 63 + (i % 4) * 38, 78 + (i / 4) * 42, 1.0f);
  dumpFrame("finds_small");
  for (int i = 0; i < 12; i++) printf("      %d %s\n", i + 1, FIND_NAME[i]);
}


// ---------- v0.11.90 (toward v0.12): a scrapbook page, drawn ----------
static void t_v1190_page() {
  onBattery(); setDate(6, 10); bootLive(15); run(3000); quiet(); parkPet(120);
  setScene(1); weather = W_RAIN; hatSel = HAT_CROWN; noHat = false; petPal = 2;
  diaryNote(EV_NAMED, 0, 0, simNow(), false);
  int n = pagesOf(CH_FIRSTS); int pg = pageOfKind(n, PG_FIRST, EV_MET);
  BookPage rainy; memset(&rainy, 0, sizeof(rainy)); rainy.type = PG_WEATHER; rainy.kind = EV_WX; rainy.a = W_RAIN; rainy.when = simNow(); rainy.hasLook = true; rainy.look = lookNow();
  // the live world: a sunny desert, no hat, other colors
  setScene(0); weather = W_CLEAR; hatSel = HAT_NONE; petPal = 0; run(500);
  PhotoLook k = photoLookFor(rainy);
  CHECK(k.scene == 1 && k.wx == W_RAIN && k.hat == HAT_CROWN && k.pal == 2 && k.kind == petKind && (int)k.hour == 15, "a page's photo is staged from the look kept with its moment, not from today");
  BookPage old; memset(&old, 0, sizeof(old)); old.type = PG_FIRST; old.kind = EV_PET; old.when = simNow() - 5 * 3600;
  PhotoLook o = photoLookFor(old);
  CHECK(o.scene == scene && o.pal == petPal && o.wx == W_CLEAR && o.hat == HAT_NONE && (int)o.hour == 10, "a moment from before looks were kept: the right hour, today's scene and colors, clear sky, no hat made up");
  old.type = PG_DAY; old.kind = EV_HOLIDAY; old.a = HAT_SANTA; CHECK(photoLookFor(old).hat == HAT_SANTA, "a holiday's page wears that holiday's hat");
  // drawing a page borrows the world and gives it all back
  struct World { int scene, kind, slide; float hour, day, snow, wet; int wx; int pal; bool in; float px; int mode; unsigned long nextAt; bool off; Col top, bot, tint, snowc; float tintAmt, cloud; };
  auto world = [&]() { World w; memset(&w, 0, sizeof(w)); w.scene = scene; w.kind = petKind; w.slide = slideY; w.hour = dayHour; w.day = dayAmt; w.snow = snowAmt; w.wet = wetAmt; w.wx = (int)weather; w.pal = (int)petPal;
                       w.in = petInside; w.px = pet.x; w.mode = (int)pet.mode; w.nextAt = pet.nextAt; w.off = drawOff; w.top = skyTop; w.bot = skyBot; w.tint = tintCol; w.snowc = snowCol; w.tintAmt = tintAmt; w.cloud = cloudAmt; return w; };
  World w0 = world(); DiaryLog l0 = dLog; DiaryCore c0 = dCore;
  srand(4242); int want = rand(); srand(4242);
  drawBookPage(rainy); drawBookPage(old); if (pg >= 0) drawBookPage(g_pg[pg]);
  int got = rand(); World w1 = world();
  CHECK(memcmp(&w0, &w1, sizeof(w0)) == 0, "after drawing pages the world's scene, hour, light, sky, weather, colors, kind and the creature are exactly as before");
  CHECK(got == want, "and not one random number was drawn");
  CHECK(memcmp(&l0, &dLog, sizeof(l0)) == 0 && memcmp(&c0, &dCore, sizeof(c0)) == 0, "nor is the diary touched");
  // the picture itself: paper outside the window, the rainy forest inside, words inside the round screen's text area
  targetN = 0; sim::texts.clear(); drawBookPage(rainy);
  uint16_t paper = cbuf[5 * 240 + 120]; int paperDots = 0, windowPaper = 0, outside = 0;      // (the paper's color as the sketch's own c565 makes it)
  { uint16_t cream = c565(C_CREAM), swapped = (uint16_t)((cream << 8) | (cream >> 8));
    CHECK(paper == cream || paper == swapped, "(the page is cream paper)"); }
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
    int dx = x - PAGE_PHOTO_X, dy = y - PAGE_PHOTO_Y; bool in = dx * dx + dy * dy < (PAGE_PHOTO_R - 2) * (PAGE_PHOTO_R - 2), out = dx * dx + dy * dy > (PAGE_PHOTO_R + 3) * (PAGE_PHOTO_R + 3);
    if (out && y < 150) { outside++; if (cbuf[y * 240 + x] == paper) paperDots++; }
    if (in && cbuf[y * 240 + x] == paper) windowPaper++;
  }
  CHECK(outside > 10000 && paperDots == outside, "outside the window, above the words, every dot is paper");
  CHECK(windowPaper < 200, "and the window is full of the photo");
  RoundFaults f = roundFaults(true);
  CHECK(f.textOut == 0 && sim::texts.size() == 2 && sim::texts[0].t == "Our first rainy day", "the caption and the date sit inside the round screen's text area");
  Shot a = shot(); drawBookPage(rainy); Shot b = shot();
  CHECK(a == b, "the same page drawn twice is the same picture, dot for dot: a photo stays still");
  run(1000);
  CHECK(!halted && ui == UI_WORLD, "and the world carries on");
}
static void t_pictures_pages() {                             // pictures for the owner (not checks)
  onBattery(); setDate(6, 10); bootLive(15); run(3000); quiet(); parkPet(120); setPet(3);
  BookPage p; char name[32];
  struct { int sc, wx, hat, pal, hour; int type, kind, a; const char* file; } S[6] = {
    { 0, W_CLEAR, HAT_NONE, 0, 9, PG_FIRST, EV_MET, 0, "page_met" }, { 1, W_RAIN, HAT_NONE, 0, 15, PG_WEATHER, EV_WX, W_RAIN, "page_rain" },
    { 2, W_CLEAR, HAT_PARTY, 1, 19, PG_LEVEL, EV_LEVEL, 3, "page_level" }, { 3, W_SNOW, HAT_SANTA, 0, 8, PG_DAY, EV_HOLIDAY, HAT_SANTA, "page_christmas" },
    { 0, W_CLEAR, HAT_CROWN, 2, 21, PG_FIRST, EV_BED, 0, "page_night" }, { 1, W_FOG, HAT_NONE, 3, 7, PG_FRIEND, EV_FRIEND, 0, "page_friend" } };
  for (auto& q : S) {
    memset(&p, 0, sizeof(p)); p.type = (uint8_t)q.type; p.kind = (uint8_t)q.kind; p.a = (uint8_t)q.a; p.when = simNow() - 86400u * 3; p.hasLook = true;
    p.look.a = (uint8_t)(0x80 | (q.sc << 4) | q.wx); p.look.b = (uint8_t)((q.hat << 3) | q.pal); p.look.c = (uint8_t)((q.hour << 3) | (petKind << 1));
    drawBookPage(p); snprintf(name, sizeof(name), "%s", q.file); dumpFrame(name);
  }
}

static std::vector<Test> tests = {
  { "pictures: scrapbook pages (first cut)", { t_pictures_pages } },
  { "pictures: finds (art gate)", { t_pictures_finds } },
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
  { "PWR button: tap = menu (it was a trick until v0.11.5)", { t_pwr_tap } },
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
  // v0.11.1 (added at the end, so that the checks above keep the dice they have always had)
  { "v0.11.1: back in reach of its WiFi", { t_v111_reach } },
  { "v0.11.1: back in reach, set down", { t_v111_reach_setdown } },
  { "v0.11.1: back in reach, the charger, and at home", { t_v111_reach_home } },
  { "v0.11.1: back in reach, after a nap", { t_v111_reach_nap } },
  { "v0.11.1: back in reach, sending", { t_v111_reach_send } },
  { "v0.11.1: back in reach, a day in a pocket", { t_v111_reach_budget } },
  { "v0.11.1: what just happened, for its voice", { t_v111_events } },
  { "v0.11.1: diary, from the day it is set up", { t_v111_diary_setup, t_v111_diary_sameday, t_v111_diary_nextday, t_v111_diary_damaged } },
  { "v0.11.1: diary with the clock unknown", { t_v111_diary_noclock, t_v111_diary_noclock2, t_v111_diary_noclock3 } },
  { "v0.11.1: diary limits", { t_v111_diary_limits, t_v111_diary_limits2 } },
  { "v0.11.1: diary, special days and firsts", { t_v111_diary_days } },
  { "v0.11.1: diary, switched on on Christmas morning", { t_v111_diary_xmas_eve, t_v111_diary_xmas_morning } },
  { "v0.11.1: diary through updates", { t_v111_diary_update, t_v111_diary_newer, t_v111_diary_newer2, t_v111_diary_newer3 } },
  { "v0.11.1: diary and the gift-wrap reset", { t_v111_diary_wrap, t_v111_diary_wrap2, t_v111_diary_wrap3, t_v111_diary_wrap4 } },
  { "v0.11.1: its own lines, the lines themselves", { t_v111_own_table } },
  { "v0.11.1: its own lines fit the moment", { t_v111_own_fit } },
  { "v0.11.1: its own lines, no repeats", { t_v111_own_days } },
  { "v0.11.1: its own lines, said", { t_v111_own_talk, t_v111_own_talk2 } },
  { "v0.11.1: its own lines and the relay's", { t_v111_own_relay } },
  { "v0.11.1: its own lines, talking off", { t_v111_own_off } },
  { "v0.11.1: hints", { t_v111_hints, t_v111_hints2 } },
  { "v0.11.1: the menu nub", { t_v111_nub, t_v111_nub2 } },
  { "v0.11.1: travel naps", { t_v111_travel, t_v111_travel2 } },
  { "pictures: v0.11.1", { t_pictures_v111 } },
  { "v0.11.2: a unit that wiggles naps", { t_v112_wiggle } },
  { "v0.11.2: every habit naps, music keeps them up", { t_v112_habit0, t_v112_habit1, t_v112_habit2, t_v112_habit3, t_v112_habit4 } },
  { "v0.11.3: a setup network named for each unit", { t_v113_ssid_a, t_v113_ssid_b, t_v113_ssid_c } },
  { "rig: real fonts", { t_rig_fonts } },
  { "v0.11.5: round-screen rules, the sums", { t_v115_round_math } },
  { "v0.11.5: round-screen rules, the checker", { t_v115_round_checker } },
  { "v0.11.5: round-screen rules, where today's screens stand", { t_v115_round_audit } },
  { "v0.11.5: the speech bubble shrinks", { t_v115_bubble } },
  { "v0.11.5: tricks of its own", { t_v115_own_tricks } },
  { "v0.11.5: no tricks of its own before setup", { t_v115_own_tricks_demo } },
  { "v0.11.6: its kind settles after a week (and then is not shown)", { t_v116_kind_week } },
  { "v0.11.6: Setup can still change its kind; a new owner gets a week", { t_v116_kind_setup, t_v116_kind_setup_b } },
  { "v0.11.6: its kind, on a unit updated from v0.11.4", { t_v116_kind_update } },
  { "v0.11.6: its kind before setup", { t_v116_kind_demo } },
  { "v0.11.8: the menu, laid out", { t_v118_menu_layout } },
  { "v0.11.8: the menu, what each thing does", { t_v118_menu_does } },
  { "v0.11.9: the status card, a profile", { t_v119_profile } },
  { "v0.11.9: the status card, taps", { t_v119_taps } },
  { "v0.11.10: the Character screen, swatches and wardrobe", { t_v1110_look } },
  { "v0.11.10: the Character screen once its kind is settled", { t_v1110_look_settled } },
  { "v0.11.90: the ground and far ranges are painted by rows, and the picture is the same", { t_v1190_band_rows, t_v1190_band_rows_restart } },
  { "v0.11.90: a scrapbook page, drawn", { t_v1190_page } },
  { "v0.11.90: the scrapbook's pages", { t_v1190_book, t_v1190_book_again, t_v1190_book_captions } },
  { "v0.11.90: how it looked is kept beside each dated moment", { t_v1190_looks, t_v1190_looks_again, t_v1190_looks_older, t_v1190_looks_newer } },
  { "friends: more than six messages waiting at the relay", { t_more_than_six_waiting } },
  { "v0.11.11: Friends, a friend's page", { t_v1111_page } },
  { "v0.11.11: Friends, the mail", { t_v1111_mail } },
  { "v0.11.11: Friends, the things to send", { t_v1111_send } },
  { "v0.11.12: cards rise", { t_v1112_rise } },
  { "v0.11.12: cards leave, and lie on each other", { t_v1112_stack } },
  { "v0.11.13: cards appear at once", { t_v1113_instant } },
  { "v0.11.13: the dimming, from tables", { t_v1113_dim } },
  { "v0.11.13: the stopwatch says where the time goes", { t_v1113_stopwatch } },
  { "v0.11.13: the picture sent in strips", { t_v1113_strips } },
  { "v0.11.13: the touch tally and log", { t_v1113_touchlog } },
  { "v0.11.14: behind a card that covers the glass the world is not painted", { t_v1114_hidden, t_v1114_hidden_slides } },
  { "v0.11.14: a picture that has not changed is not sent again", { t_v1114_still } },
  { "pictures: world", { t_pictures_world } },
  { "v0.11.15: the picture goes in strips from the start", { t_v1115_strips } },
  { "v0.11.15: a finger is taken as gone after 90 ms without word", { t_v1115_touch } },
  { "v0.11.15: under the menu's tiles every tap is the gear's", { t_v1115_gear } },
  { "v0.11.16: the world's polish, a step at a time", { t_v1116_polish } },
  { "v0.11.17: only the rows that changed are sent", { t_v1117_rows } },
  { "v0.11.17: a band of two rows goes with every picture", { t_v1117_roll } },
  { "v0.11.17: a tap just under a button is the button's", { t_v1117_low } },
  { "v0.11.18: a first evening is one day in the diary", { t_v1118_evening, t_v1118_evening_again, t_v1118_wrap, t_v1118_new_owner } },
  { "v0.11.18: between the clock and the weather report", { t_v1118_gap } },
  { "v0.11.18: the weather report is in and the visit goes on", { t_v1118_gap2 } },
  { "v0.11.18: a guessed day is left alone", { t_v1118_guess, t_v1118_guess_again } },
  { "v0.11.18: a morning, a trip, and a day list out of order", { t_v1118_morning, t_v1118_trip, t_v1118_repair, t_v1118_repaired, t_v1118_repaired_again } },
  { "v0.11.18: east of Greenwich", { t_v1118_east } },
  { "v0.11.19: every request checks the certificate", { t_v1119_checked } },
  { "v0.11.19: certificates that do not check out", { t_v1119_badcert } },
  { "v0.11.19: a new unit, and certificates that never check out", { t_v1119_badcert_new } },
  { "v0.11.19: the place comes from the relay, to a tenth of a degree", { t_v1119_where } },
  { "v0.11.19: a new unit, and no answer from the relay about the place", { t_v1119_where_down } },
  { "v0.11.19: a typed city, and a place kept from before", { t_v1119_city, t_v1119_old_place, t_v1119_old_place_again } },
  { "v0.11.19: the setup network has a password", { t_v1119_pass, t_v1119_pass_again, t_v1119_pass_later, t_v1119_pass_screen } },
  { "v0.11.19: the voice names creatures, not people", { t_v1119_voice } },
  { "upgrade: a unit on v0.11.18 takes this version", { t_up_1, t_up_2 } },
};

int main(int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : nullptr;
  const char* modEnv = getenv("GROUP_MOD"); const char* remEnv = getenv("GROUP_REM");   // GROUP_MOD=2 GROUP_REM=0 (and 1): every second group,
  int mod = modEnv ? atoi(modEnv) : 0, rem = remEnv ? atoi(remEnv) : 0;                   // so a full run can be split over two cores
  int totalChecks = 0, totalFails = 0, crashed = 0;
  for (size_t ti = 0; ti < tests.size(); ti++) {
    Test& t = tests[ti];
    bool isSoak = strcmp(t.name, "soak") == 0;
    if (only ? strstr(t.name, only) == nullptr : (isSoak || strncmp(t.name, "pictures", 8) == 0)) continue;
    bool isUpgrade = strncmp(t.name, "upgrade:", 8) == 0;      // needs a stored state made by v0.11.18: see upgrade.sh
    const char* from = getenv("UPGRADE_FROM");
    if (isUpgrade && !from) { if (only) printf("%s\n    (skipped: run ./upgrade.sh, which makes the v0.11.18 state these checks start from)\n", t.name); continue; }
    if (mod > 1 && (int)(ti % (size_t)mod) != rem) continue;
    char dir[64]; snprintf(dir, sizeof(dir), "/tmp/simstate_%d_%zu", (int)getpid(), ti);
    std::string cmd = std::string("rm -rf ") + dir + " && mkdir -p " + dir; if (system(cmd.c_str()) != 0) return 2;
    if (isUpgrade) { cmd = std::string("cp -r ") + from + "/. " + dir + "/"; if (system(cmd.c_str()) != 0) return 2; }
    printf("%s\n", t.name); fflush(stdout);
    for (size_t bi = 0; bi < t.boots.size(); bi++) {
      int fd[2]; if (pipe(fd) != 0) return 2;
      pid_t pid = fork();
      if (pid == 0) {
        close(fd[0]);
        sim::dir = dir; srand(1000 + (unsigned)ti * 17 + (unsigned)bi + (getenv("SEED_ADD") ? (unsigned)atoi(getenv("SEED_ADD")) : 0u));   // SEED_ADD=n: the same checks with other random numbers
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
