// The toy's art, saved as pictures for the iOS app. Run ./assets.sh (it builds this, runs it, and then
// integration/tools/make_assets.py turns what comes out into PNG files under integration/assets/).
//
// Nothing here draws anything of its own: every picture is made by the sketch's own drawing code, the same code
// that runs on the toy, compiled for the desktop exactly as the checks are (tests.cpp). So when the art in the
// sketch changes, running this again brings the pictures up to date, and there is no second copy of the art to
// keep in step.
//
// How a see-through picture is made: the thing is drawn twice on the 240x240 canvas, once on black and once on
// white. Where the two agree the dot is solid; where they differ the dot is see-through by that much (shadows are
// the only part-see-through paint the sketch uses). The Python step works that out and cuts the picture to size.
//
// This file is not part of the checks and is not built by run.sh or by the firmware workflow.
#define main rig_main
#include "tests.cpp"
#undef main
#include <functional>
#include <filesystem>

static std::string A_DIR;
static FILE* A_LIST = nullptr;
struct APt { std::string name; float x, y; };
static std::vector<APt> A_PTS;                      // named points on the sprite being drawn, in canvas pixels
static std::vector<std::pair<std::string, float>> A_NUM;   // and plain numbers that go with it

static void writeRaw(const std::string& file) {     // the whole square canvas, corners and all
  std::string path = A_DIR + "/" + file + ".ppm";
  std::filesystem::create_directories(std::filesystem::path(path).parent_path());
  FILE* f = fopen(path.c_str(), "wb");
  if (!f) { printf("cannot write %s\n", path.c_str()); exit(2); }
  fprintf(f, "P6\n240 240\n255\n");
  for (int i = 0; i < 240 * 240; i++) {
    uint16_t v = cbuf[i]; v = (uint16_t)((v >> 8) | (v << 8));
    int r = v >> 11, g = (v >> 5) & 63, b = v & 31;
    uint8_t rgb[3] = { (uint8_t)((r << 3) | (r >> 2)), (uint8_t)((g << 2) | (g >> 4)), (uint8_t)((b << 3) | (b >> 2)) };   // 5 and 6 bits to 8, so white is 255
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}
static void blank(bool white) { xfOn = false; slideY = 0; drawOff = false; canvas.fillScreen(white ? 0xFFFF : 0x0000); }
static void listLine(const char* kind, const std::string& name) {
  fprintf(A_LIST, "%s\t%s", kind, name.c_str());
  for (auto& p : A_PTS) fprintf(A_LIST, "\t%s=%.2f,%.2f", p.name.c_str(), p.x, p.y);
  for (auto& n : A_NUM) fprintf(A_LIST, "\t%s=%.3f", n.first.c_str(), n.second);
  fprintf(A_LIST, "\n");
}
// One see-through picture: draw() is run twice, on black and on white, from the same random numbers
static void sprite(const std::string& name, const std::function<void()>& draw) {
  for (int pass = 0; pass < 2; pass++) {
    srand(4242); A_PTS.clear(); A_NUM.clear();
    blank(pass == 1);
    draw();
    xfOn = false;
    writeRaw(name + (pass ? ".w" : ".k"));
  }
  listLine("sprite", name);
}
// One whole picture with nothing see-through: the canvas as it stands
static void frame(const std::string& name) { A_PTS.clear(); A_NUM.clear(); writeRaw(name); listLine("frame", name); }
static std::string low(std::string s) { for (auto& c : s) { c = (char)tolower((unsigned char)c); if (c == ' ') c = '_'; } return s; }

// ---------- creatures ----------
static const char* const POSES[] = { "idle", "blink", "walk_1", "walk_2", "dance_1", "dance_2", "eat", "glum", "sleep" };
static Pose poseOf(const std::string& w) {
  Pose P; P.cx = 120; P.gy = 0; P.d = 1; P.sy = 1; P.t = 0; P.ph = 0; P.bob = 0; P.f1 = P.f2 = 0;
  P.walking = P.sleep = P.dance = P.blink = false;
  if (w == "blink") P.blink = true;
  else if (w == "walk_1") { P.walking = true; P.ph = PI / 2; P.bob = 3; P.f1 = 3; }                  // one foot up, at the top of the step
  else if (w == "walk_2") { P.walking = true; P.ph = 3 * PI / 2; P.bob = 3; P.f2 = 3; }              // the other foot
  else if (w == "dance_1") { P.dance = true; P.t = 0.196f; P.ph = PI / 2; P.bob = 5; P.f1 = 3; }
  else if (w == "dance_2") { P.dance = true; P.t = 0.589f; P.ph = 3 * PI / 2; P.bob = 5; P.f2 = 3; }
  else if (w == "eat") P.bob = 2.5f;                                                                 // the top of a nibble
  else if (w == "glum") P.sy = 0.92f;                                                                // it droops a little
  else if (w == "sleep") { P.sleep = true; P.blink = true; }
  return P;
}
static void plain() {                               // plain daylight and fair weather, as the portrait on the menu has it
  dayAmt = 1; weather = W_CLEAR; snowAmt = 0; wetAmt = 0; cloudAmt = 0;
}
static void creature(int kind, int pal, Pose P, float s, float gy, int hat, bool shades) {
  petKind = kind; petPal = (uint8_t)pal; plain();
  P.gy = gy;
  scaleOn(P.cx, P.gy, s);
  Anchor A = drawCreature(P);
  if (hat) drawHat(A, P.d, hat);
  if (shades) drawSunglasses(A, P.d);
  scaleOff();
  auto X = [&](float v) { return P.cx + (v - P.cx) * s; };
  auto Y = [&](float v) { return gy + (v - gy) * s; };
  A_PTS = { { "feet", P.cx, gy }, { "hat", X(A.hx), Y(A.top) }, { "neck", P.cx, Y(A.neck) },
            { "mouth", X(A.front), Y(A.fy) }, { "eyes", X(A.ex), Y(A.ey) } };
  A_NUM = { { "scale", s }, { "facing", (float)P.d }, { "neck_half_width", A.w * s }, { "eye_half_gap", A.es * s } };
}

// The creature as the world draws it (drawPet), for what only that draws: the umbrella, the scarf, the thought
// bubbles, the little storm cloud. No hat, no shadow, standing at the middle of the desert.
static void worldPet(int kind, const std::function<void(unsigned long)>& how) {
  petKind = kind; petPal = 0; plain(); cloudAmt = 1;                 // (cloudAmt 1: no sunglasses unless asked)
  scene = SC_DESERT; ui = UI_WORLD; hideState = 0; petInside = false; doorAnim = 0; gameOn = false;
  pet.x = 120; pet.dir = 1; pet.mode = P_IDLE; petLift = 0; mood = M_HAPPY;
  blinkUntil = 0; grumpyUntil = 0; quirkUntil = 0; spinUntil = 0; bubbleUntil = 0; sayUntil = 0; flowersUntil = 0;
  noHat = true; hatPreview = 0; nowS = 0.4f;
  unsigned long now = millis();
  how(now);
  uint8_t keep = polish; polish = 0;                                 // (no shadow under it: the shadow is paint on the ground)
  drawPet(now);
  polish = keep;
  A_PTS = { { "feet", 120, groundY(120) } };
  A_NUM = { { "scale", PET_SCALE } };
}

static void exportCreatures() {
  for (int k = 0; k < PK_COUNT; k++) for (int p = 0; p < PAL_COUNT; p++) {
    std::string base = std::string("creatures/") + PET_NAME[k] + "/" + low(PALS[k][p].name) + "/";
    for (const char* w : POSES) sprite(base + w, [&] { creature(k, p, poseOf(w), PET_SCALE, 190, 0, false); });
    sprite(base + "idle_left", [&] { Pose P = poseOf("idle"); P.d = -1; creature(k, p, P, PET_SCALE, 190, 0, false); });
    // the same drawing three times the size (the toy's own enlarging, not a stretched picture)
    for (const char* w : { "idle", "blink", "walk_1", "walk_2", "glum", "sleep" })
      sprite(std::string("creatures_3x/") + PET_NAME[k] + "/" + low(PALS[k][p].name) + "/" + w, [&] { creature(k, p, poseOf(w), PET_SCALE * 3, 232, 0, false); });
  }
  for (int k = 0; k < PK_COUNT; k++) {
    std::string base = std::string("creatures/") + PET_NAME[k] + "/";
    for (int h = HAT_FLOWER; h < HAT_END; h++) if (h != HAT_COUNT || HAT_COUNT == HAT_SANTA)
      sprite(base + "hats/" + low(HAT_NAME[h]), [&] { creature(k, 0, poseOf("idle"), PET_SCALE, 190, h, false); });
    sprite(base + "moods/sunglasses", [&] { creature(k, 0, poseOf("idle"), PET_SCALE, 190, 0, true); });
    struct M { const char* name; std::function<void(unsigned long)> how; };
    const M moods[] = {
      { "rain_umbrella", [](unsigned long) { weather = W_RAIN; } },
      { "snow_scarf",    [](unsigned long) { weather = W_SNOW; } },
      { "cold",          [](unsigned long) { weather = W_COLD; } },
      { "hot",           [](unsigned long) { weather = W_HOT; cloudAmt = 1; } },
      { "grumpy",        [](unsigned long now) { grumpyUntil = now + 5000; } },
      { "dizzy",         [](unsigned long) { pet.mode = P_DIZZY; nowS = 0.0f; } },
      { "flowers",       [](unsigned long now) { flowersUntil = now + 5000; } },
      { "wants_food",    [](unsigned long now) { bubbleIcon = IC_FOOD; bubbleUntil = now + 5000; } },
      { "wants_play",    [](unsigned long now) { bubbleIcon = IC_FUN; bubbleUntil = now + 5000; } },
      { "wants_love",    [](unsigned long now) { bubbleIcon = IC_LOVE; bubbleUntil = now + 5000; } },
      { "sigh",          [](unsigned long now) { bubbleIcon = IC_SIGH; bubbleUntil = now + 5000; mood = M_GLUM; } },
      { "low_battery",   [](unsigned long now) { bubbleIcon = IC_BATTERY; bubbleUntil = now + 5000; } },
    };
    for (auto& m : moods) sprite(base + "moods/" + m.name, [&] { worldPet(k, m.how); });
  }
  noHat = false; pet.mode = P_IDLE; grumpyUntil = 0; bubbleUntil = 0; flowersUntil = 0; mood = M_HAPPY;
}

// ---------- small things ----------
static void at(float s, const std::function<void()>& d) { plain(); if (s != 1) scaleOn(120, 120, s); d(); scaleOff(); A_PTS = { { "origin", 120, 120 } }; A_NUM = { { "scale", s } }; }
static void exportThings() {
  static const char* const MK[] = { "wave", "heart", "fart", "flowers", "ball", "snack", "song" };
  static const char* const IC[] = { "", "food", "play", "love", "sigh", "battery" };
  for (float s : { 1.0f, 2.0f, 6.0f }) {
    std::string sz = s == 1 ? "1x" : (s == 2 ? "2x" : "6x");
    for (int i = 0; i < MK_COUNT; i++) sprite("gifts/" + sz + "/" + MK[i], [&] { at(s, [&] { drawMsgIcon(i, 120, 120); }); });
    for (int i = IC_FOOD; i <= IC_BATTERY; i++) sprite("icons/needs/" + sz + "/" + IC[i], [&] { at(s, [&] { drawIcon((Icon)i, 120, 120); }); });
    sprite("items/" + sz + "/bouquet", [&] { at(s, [] { drawBouquet(120, 120); }); });
    sprite("items/" + sz + "/paper_plane", [&] { at(s, [] { drawPaperPlane(120, 120); }); });
    sprite("items/" + sz + "/cookie", [&] { at(s, [] { drawCookie(120, 120, 4); }); });
    sprite("items/" + sz + "/heart", [&] { at(s, [] { drawHeart(120, 120, 4, { 236, 64, 100 }); }); });
    sprite("items/" + sz + "/star", [&] { at(s, [] { drawStar(120, 120, 4, { 255, 214, 96 }); }); });
    sprite("items/" + sz + "/note", [&] { at(s, [] { drawNote(120, 120, { 96, 140, 240 }); }); });
    sprite("items/" + sz + "/lightning_snack", [&] { at(s, [] { treat = { true, true, true, 120, 120, 0, 0 }; drawTreat(); treat.on = false; }); });
    sprite("items/" + sz + "/ball", [&] { at(s, [] { fCirc(120, 120, 4, gear({ 240, 70, 70 })); ln(116, 120, 124, 120, gear(C_WHITE)); }); });   // drawBall's two lines, without its shadow on the ground
    for (int h = HAT_FLOWER; h < HAT_END; h++)
      sprite("hats/" + sz + "/" + low(HAT_NAME[h]), [&] { plain(); drawHatAlone(120, 150, h, s == 1 ? PET_SCALE : (s == 2 ? PET_SCALE * 2 : PET_SCALE * 3)); A_PTS = { { "hat", 120, 150 } };
                                                           A_NUM = { { "scale", s == 1 ? PET_SCALE : (s == 2 ? PET_SCALE * 2 : PET_SCALE * 3) } }; });
    for (int sc = 0; sc < SC_COUNT; sc++) {
      static const char* const BUD[] = { "beetle", "snail", "crab", "pigeon" };
      scene = sc;
      sprite("buddies/" + sz + "/" + BUD[sc], [&] { plain(); if (s != 1) scaleOn(120, 160, s); drawBuddySprite(120, 160, 1, false); scaleOff(); A_PTS = { { "feet", 120, 160 } }; A_NUM = { { "scale", s } }; });
      sprite("buddies/" + sz + "/" + BUD[sc] + "_asleep", [&] { plain(); if (s != 1) scaleOn(120, 160, s); drawBuddySprite(120, 160, 1, true); scaleOff(); A_PTS = { { "feet", 120, 160 } }; A_NUM = { { "scale", s } }; });
    }
  }
  scene = SC_DESERT;
}

// ---------- the interface ----------
static void exportInterfaceParts() {
  plain(); setPet(3); petPal = 0; noHat = true; labelUntil = 0;
  static const char* const TILE[] = { "snack", "play", "friends", "style" };
  for (int i = 0; i < 4; i++) sprite(std::string("interface/parts/tile_") + TILE[i], [&] { plain(); Target t = { 84, 86, TILE_W, TILE_H, (uint8_t)(MI_SNACK + i) }; drawTile(t); });
  noHat = false;
  sprite("interface/parts/cog", [] { drawCog(120, 120, 10, C_CREAM, { 40, 44, 76 }); });
  sprite("interface/parts/back", [] { Target t = { 98, 98, 44, 44, 0 }; drawBackPill(t); });
  sprite("interface/parts/bar_food", [] { drawBar(120, IC_FOOD, 70, C_HONEY); });
  sprite("interface/parts/bar_play", [] { drawBar(120, IC_FUN, 45, C_MINT); });
  sprite("interface/parts/bar_love", [] { drawBar(120, IC_LOVE, 100, C_BERRY); });
  { uint8_t keep = menuHolds; menuHolds = 0; ui = UI_WORLD; hideState = 0; gameOn = false;
    sprite("interface/parts/nub", [] { drawNub(); });
    menuHolds = keep; }
}

// ---------- scenes ----------
static void settle(int sc, float hour, Weather w, unsigned long ms) {
  setHour(hour); setScene(sc); setPet(sc); petPal = 0; autoWeather = false; setWeather(w);
  awakeUntil = millis() + 3600000UL; noNaps = true; ui = UI_WORLD;
  noHat = true;                                                      // (no holiday hat: these are pictures for all year)
  run(ms);
  if (!petInside) { pet.x = 112; pet.dir = 1; pet.mode = P_IDLE; pet.nextAt = millis() + 600000; }
  labelUntil = 0; sayUntil = 0; bubbleUntil = 0; ball.on = false; treat.on = false;
  run(900); labelUntil = 0; run(40);
}
static void exportScenes() {
  const float hours[3] = { 12.5f, 18.4f, 23.0f }; const char* hn[3] = { "noon", "dusk", "night" };
  for (int sc = 0; sc < SC_COUNT; sc++) for (int h = 0; h < 3; h++) {
    settle(sc, hours[h], W_CLEAR, 4000);
    std::string base = std::string("scenes/") + SCENE_NAME[sc] + "/" + hn[h] + "/";
    frame(base + "as_on_the_toy");                                   // what the toy shows: creature, buddy and all
    unsigned long now = millis();
    HomeSpot hs = homeSpot();
    blank(false); drawSky(now); frame(base + "1_sky");
    sprite(base + "2_far", [] { sceneBack(); });
    sprite(base + "3_ground", [] { drawGround(); });
    sprite(base + "4_things", [&] { sceneProps();
      A_PTS = { { "home_doorstep", hs.ax, hs.ay }, { "home_door", hs.ax + (hs.doorX - hs.ax) * hs.s, hs.ay + (hs.doorY - hs.ay) * hs.s },
                { "home_roof", hs.ax + (hs.topX - hs.ax) * hs.s, hs.ay + (hs.topY - hs.ay) * hs.s } };
      A_NUM = { { "home_scale", hs.s }, { "door_w", hs.doorW * hs.s }, { "door_h", hs.doorH * hs.s } }; });
    sprite(base + "5_front", [] { sceneFront(); });
    blank(false); drawSky(now); sceneBack(); drawGround(); sceneProps(); sceneFront();
    A_PTS.clear(); frame(base + "backdrop");                         // the five layers together: the place with nobody in it
    fprintf(A_LIST, "ground\t%s", (std::string(SCENE_NAME[sc])).c_str());   // where the ground is under each column, for standing things on it
    if (h == 0) { for (int x = 0; x < 240; x += 8) fprintf(A_LIST, "\t%.1f", groundY((float)x)); }
    fprintf(A_LIST, "\n");
  }
  struct W { int sc; Weather w; unsigned long ms; };
  const W wx[] = { { 0, W_CLOUDY, 6000 }, { 0, W_DUST, 8000 }, { 0, W_HOT, 8000 }, { 1, W_SNOW, 20000 }, { 1, W_COLD, 8000 }, { 1, W_FOG, 6000 },
                   { 2, W_RAIN, 9000 }, { 2, W_WIND, 8000 }, { 3, W_FOG, 6000 }, { 3, W_STORM, 9000 }, { 3, W_SNOW, 20000 } };
  for (auto& x : wx) { settle(x.sc, 12.5f, x.w, x.ms); frame(std::string("scenes/") + SCENE_NAME[x.sc] + "/weather/" + WX_NAME[x.w]); }
  setWeather(W_CLEAR);
}

// ---------- its room ----------
static void exportRooms() {
  for (int sc = 0; sc < SC_COUNT; sc++) {
    std::string base = std::string("rooms/") + SCENE_NAME[sc] + "/";
    for (int ev = 0; ev < 2; ev++) {
      settle(sc, ev ? 19.6f : 12.5f, W_CLEAR, 4000);
      level = 8;
      houseTapAt(); run(1500); labelUntil = 0; run(40);
      if (ui != UI_HOUSE || petAsleep()) { printf("room %s %s: not indoors and awake (ui %d)\n", SCENE_NAME[sc], ev ? "evening" : "day", (int)ui); exit(2); }
      const char* when = ev ? "evening" : "day";
      roomX = roomTx = 120; roomDir = 1; roomNextAt = millis() + 600000; run(40);
      frame(base + when + "_as_on_the_toy");
      float keepX = roomX;
      for (int bare = 0; bare < 2; bare++) {                        // the room with nobody in it: the creature is stood off the edge of the canvas
        level = bare ? 1 : 8; roomX = roomTx = 420;
        blank(false); drawRoom(millis());
        frame(base + when + (bare ? "_bare" : "_furnished"));
      }
      level = 8; roomX = roomTx = keepX;
      tap(195, 140); run(2500);                                      // out by the door
      if (ui == UI_HOUSE) { ui = UI_WORLD; }
    }
  }
  // and asleep in bed, at night
  settle(3, 12.5f, W_CLEAR, 3000); level = 8;
  setHour(23.5f); awakeUntil = 0; noNaps = true; run(90000); houseTapAt(); run(1000); labelUntil = 0; run(40);
  if (ui == UI_HOUSE) frame("rooms/city/night_asleep_as_on_the_toy"); else printf("(no picture of it asleep in bed: ui %d)\n", (int)ui);
  ui = UI_WORLD;
}

// ---------- whole screens of the interface, as the toy shows them ----------
static void exportScreens() {
  settle(0, 12.5f, W_CLEAR, 3000); setPet(3); level = 8; noHat = false; hatSel = HAT_CROWN; fullNeeds();
  parkPet(120); run(200); labelUntil = 0;
  holdAt(120, 60, 1100); drawNow(); if (ui == UI_MENU) frame("interface/screens/menu");
  if (menuPick(MI_COG)) { drawNow(); frame("interface/screens/settings"); }
  ui = UI_WORLD; run(100);
  lookOpen(); frame("interface/screens/character_colors");
  lookTab = 1; drawNow(); frame("interface/screens/character_hats");
  ui = UI_WORLD; run(100);
  cardOpen(0); frame("interface/screens/status_1");
  cardOpen(1); frame("interface/screens/status_2");
  ui = UI_WORLD; run(100);
  parkPet(110); say("I had a plan. It got away.", 0); run(100); frame("interface/screens/speech");
  unsay(); parkPet(110); showLabelFor("Flower hat + rug", 5000); run(100); frame("interface/screens/label");
  labelUntil = 0;
  if (friendN > 0) {
    mailArrives({ "w BBBBBB 1 40", "w BBBBBB 3 35" });
    parkPet(110); run(200); labelUntil = 0; drawNow(); frame("interface/screens/world_with_mail");
    holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); friendNoteUntil = 0;
    friendsShow(UI_FRIENDS); frame("interface/screens/friend");
    friendsShow(UI_THREAD); frame("interface/screens/mail");
    friendsShow(UI_SEND); frame("interface/screens/send");
    ui = UI_WORLD; run(100);
  } else printf("(no friends screens: the pretend relay gave no friends)\n");
  hatSel = HAT_NONE;
}

// ---------- the numbers and names that go with the pictures ----------
static void js(FILE* f, Col c) { fprintf(f, "[%d, %d, %d]", (int)lroundf(c.r), (int)lroundf(c.g), (int)lroundf(c.b)); }   // (a Col holds decimals)
static void exportFacts() {
  FILE* f = fopen((A_DIR + "/facts.json").c_str(), "w");
  static const char* const ROLE[4][4] = { { "body", "dark", "belly", "spikes" }, { "fur", "dark_fur", "face", "" },
                                         { "body", "gills", "tail_fin", "cheeks" }, { "fur", "shading", "ears_and_nose", "bow" } };
  fprintf(f, "{\n  \"firmware\": \"%s\",\n  \"canvas\": 240,\n  \"glass\": %d,\n  \"creature_scale\": %.2f,\n  \"home_scale\": %.2f,\n", FW_VERSION, OUT_PX, PET_SCALE, HOME_SCALE);
  fprintf(f, "  \"creatures\": [\n");
  for (int k = 0; k < PK_COUNT; k++) {
    fprintf(f, "    { \"kind\": %d, \"name\": \"%s\", \"colors\": [\n", k, PET_NAME[k]);
    for (int p = 0; p < PAL_COUNT; p++) {
      const Pal& L = PALS[k][p]; const Col cs[4] = { L.a, L.b, L.c, L.d };
      fprintf(f, "      { \"index\": %d, \"name\": \"%s\", \"folder\": \"%s\"%s", p, L.name, low(L.name).c_str(), p == PAL_FREE ? ", \"unlocks_at_level\": 8" : "");
      for (int i = 0; i < 4; i++) if (ROLE[k][i][0]) { fprintf(f, ", \"%s\": ", ROLE[k][i]); js(f, cs[i]); }
      fprintf(f, ", \"eye\": "); js(f, L.eye); fprintf(f, " }%s\n", p + 1 < PAL_COUNT ? "," : "");
    }
    fprintf(f, "    ] }%s\n", k + 1 < PK_COUNT ? "," : "");
  }
  fprintf(f, "  ],\n  \"interface_colors\": {");
  const std::pair<const char*, Col> ui[] = { { "midnight", { 30, 34, 60 } }, { "cream", C_CREAM }, { "ink", C_INK }, { "mint", C_MINT }, { "honey", C_HONEY },
                                             { "berry", C_BERRY }, { "slate", C_SLATE }, { "dusk", C_DUSK }, { "alert", C_ALERT }, { "stage", C_STAGE } };
  for (size_t i = 0; i < sizeof(ui) / sizeof(ui[0]); i++) { fprintf(f, "%s \"%s\": ", i ? "," : "", ui[i].first); js(f, ui[i].second); }
  fprintf(f, " },\n  \"scenes\": [");
  for (int i = 0; i < SC_COUNT; i++) fprintf(f, "%s\"%s\"", i ? ", " : "", SCENE_NAME[i]);
  fprintf(f, "],\n  \"weather\": [");
  for (int i = 0; i < W_COUNT; i++) fprintf(f, "%s\"%s\"", i ? ", " : "", WX_NAME[i]);
  fprintf(f, "],\n  \"hats\": [");
  for (int h = HAT_FLOWER; h < HAT_END; h++) fprintf(f, "%s{ \"id\": %d, \"name\": \"%s\", \"file\": \"%s\", \"how\": \"%s\" }", h > HAT_FLOWER ? ", " : "", h, HAT_NAME[h], low(HAT_NAME[h]).c_str(),
                                                    h < HAT_COUNT ? "earned by level" : "worn by the calendar");
  fprintf(f, "],\n  \"gifts\": [");
  static const char* const MK[] = { "wave", "heart", "fart", "flowers", "ball", "snack", "song" };
  for (int i = 0; i < MK_COUNT; i++) fprintf(f, "%s{ \"kind\": %d, \"file\": \"%s\", \"send_from_level\": %d }", i ? ", " : "", i, MK[i], MSG_LEVEL[i]);
  fprintf(f, "],\n  \"level_rewards\": {");
  bool first = true;
  for (int i = 2; i <= 20; i++) if (REWARD[i][0]) { fprintf(f, "%s \"%d\": \"%s\"", first ? "" : ",", i, REWARD[i]); first = false; }
  fprintf(f, " }\n}\n");
  fclose(f);
}

int main(int argc, char** argv) {
  A_DIR = argc > 1 ? argv[1] : "out/assets_raw";
  std::filesystem::create_directories(A_DIR);
  A_LIST = fopen((A_DIR + "/list.tsv").c_str(), "w");
  char dir[64]; snprintf(dir, sizeof(dir), "/tmp/simassets_%d", (int)getpid());
  std::string cmd = std::string("rm -rf ") + dir + " && mkdir -p " + dir; if (system(cmd.c_str()) != 0) return 2;
  sim::dir = dir; srand(4242);
  loadSimState();
  relayOn();
  bootLive(12); run(4000);
  addXp(600);
  if (halted) { printf("the sketch stopped: %s\n", haltWhy.c_str()); return 2; }
  exportFacts();
  exportScreens();                                    // (first, while the toy is as it starts)
  exportScenes();
  exportRooms();
  exportInterfaceParts();
  exportThings();
  exportCreatures();
  fclose(A_LIST);
  cmd = std::string("rm -rf ") + dir; if (system(cmd.c_str()) != 0) return 2;
  if (halted) { printf("the sketch stopped: %s\n", haltWhy.c_str()); return 2; }
  printf("pictures drawn to %s\n", A_DIR.c_str());
  return 0;
}
