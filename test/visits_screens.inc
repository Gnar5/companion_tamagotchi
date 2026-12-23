// Checks for visits, part B (screens): the house button, a friend's room, leaving a thing, coming home.
// Included by tests.cpp just above its list of groups, so everything tests.cpp defines can be used here.
//
// A card is put on a friend here by setting the fields of friends[] directly (the relay's "c" line is part A's).
// So that a refresh of the list does not take the cards away again, these checks cut the WiFi once the list is
// in: every visit below happens with no WiFi at all, which is one of the things asked of it.
// What cannot be seen from here is queueVisit() itself (part A's): the sketch counts its own calls to it in
// visitQueued and keeps what the last one left in visitQueuedGift, and the checks read those.

// ---------- the owner's own room, as it was drawn before v0.11.20 ----------
// drawRoom() exactly as it stood before it was split into the room's shell and the creature (taken from the
// commit before the split, only its name changed). The check below draws every room both ways and compares the
// canvases dot for dot.
static void drawRoomAsItWas(unsigned long now) {
  bool asleep = petAsleep();
  bool lampOn = level >= LV_LAMP && !asleep && dayAmt < 0.5f;
  float k = asleep ? 0.38f : fmaxf(fmaxf(dayAmt, 0.55f), lampOn ? 0.8f : 0.0f);   // how lit the room is
  Col wall, wall2, floor, trim;
  switch (scene) {
    case SC_NORTHWEST: wall = { 172, 118, 76 };  wall2 = { 140, 92, 58 };   floor = { 118, 84, 58 };  trim = { 96, 62, 40 };   break;
    case SC_BEACH:     wall = { 230, 242, 246 }; wall2 = { 150, 206, 232 }; floor = { 222, 198, 152 }; trim = { 84, 140, 184 };  break;
    case SC_CITY:      wall = { 214, 196, 170 }; wall2 = { 190, 168, 142 }; floor = { 140, 96, 70 };  trim = { 112, 58, 52 };   break;
    default:           wall = { 232, 196, 150 }; wall2 = { 214, 172, 126 }; floor = { 176, 120, 80 }; trim = { 64, 170, 168 };  break;
  }
  fRect(0, 0, 240, 172, lit(wall, k));
  if (scene == SC_NORTHWEST) for (int y = 14; y < 168; y += 12) fRect(0, y, 240, 2, lit(wall2, k));       // log walls
  else if (scene == SC_BEACH) for (int x = 6; x < 240; x += 20) fRect(x, 0, 8, 168, lit(wall2, k));       // stripes
  else if (scene == SC_CITY) for (int x = 10; x < 240; x += 16) fRect(x, 0, 2, 168, lit(wall2, k));        // wallpaper
  else fRect(0, 140, 240, 28, lit(wall2, k));                                                             // adobe wainscot
  fRect(0, 168, 240, 4, lit(trim, k));
  fRect(0, 172, 240, 68, lit(floor, k));
  for (int x = 0; x < 240; x += 26) fRect(x, 172, 1, 68, lit(blend(floor, C_BLACK, 0.2f), k));

  // The window shows the real sky and weather
  fRect(38, 62, 56, 50, lit(trim, k));
  for (int y = 0; y < 44; y += 4) fRect(41, 65 + y, 50, 4, blend(skyTop, skyBot, y / 44.0f));
  if (dayAmt < 0.4f && cloudAmt < 0.5f) { dot(50, 72, { 255, 255, 230 }); dot(76, 70, { 255, 255, 230 }); dot(84, 84, { 255, 255, 230 }); }
  if (cloudAmt > 0.3f) { Col c = lit((weather == W_RAIN || weather == W_STORM) ? Col{ 110, 116, 132 } : Col{ 236, 238, 244 }, fmaxf(dayAmt, 0.3f));
                         fEll(58 + fmodf(nowS * 3, 40), 74, 10, 4, c); }
  if (weather == W_RAIN || weather == W_STORM) for (int i = 0; i < 9; i++) { float x = 42 + fmodf(i * 13.7f, 48), y = 65 + fmodf(nowS * 70 + i * 17, 42); ln(x, y, x - 1, y + 3, { 170, 200, 255 }); }
  if (weather == W_SNOW) for (int i = 0; i < 9; i++) { float x = 42 + fmodf(i * 13.7f + sinf(nowS + i) * 2, 48), y = 65 + fmodf(nowS * 14 + i * 17, 42); dot(x, y, C_WHITE); }
  if (weather == W_STORM && (int)(nowS * 2) % 7 == 0) fRect(41, 65, 50, 44, { 230, 230, 250 });
  fRect(64, 65, 3, 44, lit(trim, k)); fRect(41, 85, 50, 3, lit(trim, k));
  fRect(34, 111, 64, 4, lit(blend(trim, C_WHITE, 0.2f), k));                     // sill

  // The door, out
  fRR(182, 104, 26, 68, 4, lit({ 120, 78, 50 }, k));
  fRR(186, 110, 18, 24, 3, lit({ 140, 92, 60 }, k));
  fCirc(203, 142, 1.8f, lit({ 230, 190, 110 }, k));

  if (level >= LV_ART) {                                 // wall art: a little landscape
    fRect(104, 46, 42, 30, lit({ 92, 62, 40 }, k));
    fRect(107, 49, 36, 24, lit({ 150, 200, 240 }, k));
    fTri(107, 73, 122, 56, 137, 73, lit({ 90, 150, 110 }, k));
    fTri(124, 73, 134, 62, 143, 73, lit({ 70, 120, 92 }, k));
    fCirc(136, 55, 3, lit({ 255, 214, 96 }, k));
  }
  if (level >= LV_SHELF) {                               // trophy shelf with the best hop score
    fRect(150, 92, 30, 3, lit({ 112, 72, 46 }, k));
    Col gold = lit({ 255, 204, 64 }, k);
    fRR(156, 80, 9, 8, 3, gold); fRect(159, 88, 3, 3, gold); fRect(156, 90, 9, 2, gold);
    char num[8]; snprintf(num, sizeof(num), "%d", bestScore);
    canvas.setFont(&fonts::Font0); canvas.setTextDatum(middle_center);
    canvas.setTextColor(c565(lit({ 60, 40, 30 }, k))); canvas.drawString(num, 172, 86);
  }
  if (level >= LV_LAMP) {                                // floor lamp
    if (lampOn) fCirc(32, 118, 22, blend(lit(wall, k), { 255, 220, 140 }, 0.35f));
    fRect(31, 124, 2, 46, lit({ 70, 66, 72 }, k));
    fEll(32, 171, 6, 2, lit({ 70, 66, 72 }, k));
    fTri(23, 126, 41, 126, 32, 112, lampOn ? Col{ 255, 226, 150 } : lit({ 236, 220, 190 }, k));
  }
  if (level >= LV_PLANT) {                               // plant in a pot
    Col leaf = lit({ 70, 150, 84 }, k);
    fEll(190, 178, 5, 10, leaf); fEll(200, 174, 5, 11, leaf); fEll(196, 182, 8, 6, leaf);
    fRR(188, 186, 16, 14, 3, lit({ 196, 104, 64 }, k));
  }
  // Bed, always
  Col wood = lit({ 130, 86, 56 }, k);
  fRect(114, 150, 4, 24, wood); fRect(170, 156, 4, 18, wood);
  fRR(116, 156, 56, 12, 3, lit({ 246, 244, 236 }, k));
  fRR(116, 154, 14, 8, 3, lit(C_WHITE, k));
  fRR(126, 158, 46, 12, 3, lit({ 110, 140, 220 }, k));
  if (level >= LV_RUG) { fEll(104, 206, 46, 10, lit({ 196, 72, 88 }, k)); fEll(104, 206, 36, 7, lit({ 232, 186, 110 }, k)); }
  // The bowl (tap it for a snack)
  fEll(ROOM_BOWL_X, ROOM_BOWL_Y + 7, 15, 3, lit({ 40, 40, 52 }, k));               // shadow
  fRR(ROOM_BOWL_X - 13, ROOM_BOWL_Y - 2, 26, 9, 4, lit({ 214, 70, 70 }, k));        // a red bowl
  fEll(ROOM_BOWL_X, ROOM_BOWL_Y - 2, 13, 3, lit({ 170, 44, 50 }, k));              // its rim
  for (int i = 0; i < 8; i++) fCirc(ROOM_BOWL_X - 8 + i * 2.3f, ROOM_BOWL_Y - 4 - (i % 2), 1.6f, lit({ 176, 120, 64 }, k));   // kibble
  if (roomWantsBowl) drawCookie(ROOM_BOWL_X, ROOM_BOWL_Y - 1, 3);
  if (level >= LV_BUDDY) drawBuddySprite(70, 208, 1, asleep);

  // The creature
  Pose P;
  P.d = roomDir; P.t = nowS; P.sy = 1; P.dance = !asleep && now < danceUntil;
  P.walking = !asleep && fabsf(roomTx - roomX) > 1.5f && now >= roomEatUntil;
  P.ph = nowS * (petKind == PK_SQUATCH ? 7.0f : 10.0f);
  P.sleep = asleep; P.blink = asleep || now < blinkUntil;
  bool eating = now < roomEatUntil;
  P.bob = P.dance ? fabsf(sinf(nowS * 8)) * 5 : eating ? fabsf(sinf(nowS * 11)) * 2.5f : P.walking ? fabsf(sinf(P.ph)) * 3 : sinf(nowS * 2) * 1.2f;
  P.f1 = P.walking ? fmaxf(0.0f, sinf(P.ph)) * 3 : 0;
  P.f2 = P.walking ? fmaxf(0.0f, sinf(P.ph + PI)) * 3 : 0;
  float keepDay = dayAmt; dayAmt = k;                    // light it like the room
  if (asleep) { P.cx = 142; P.gy = 162; P.d = -1; scaleOn(P.cx, P.gy, 1.35f); }
  else { P.cx = roomX; P.gy = ROOM_FLOOR - petLift; if ((now / 250) % 40 == 0 && !P.walking) P.d = -P.d; scaleOn(P.cx, P.gy, 1.7f); }
  Anchor A = drawCreature(P);
  drawHat(A, P.d, hatNow());
  scaleOff();
  dayAmt = keepDay;
  if (asleep) {
    fRR(118, 158, 54, 12, 4, lit({ 110, 140, 220 }, k));          // tucked in
    fRect(118, 158, 54, 2, lit({ 150, 176, 236 }, k));
    canvas.setFont(&fonts::Font2); canvas.setTextDatum(middle_center);
    for (int i = 0; i < 3; i++) {
      float p = fmodf(nowS * 0.3f + i / 3.0f, 1.0f);
      uint8_t c = (uint8_t)(220 * sinf(p * PI));
      canvas.setTextColor(canvas.color565(c, c, 255));
      canvas.drawString("z", ri(150 + p * 12), ri(132 - p * 34));
    }
  }
  if (eating && random(100) < 20) spawnFx(FX_CRUMB, roomX - 14, ROOM_FLOOR - 14, -random(5, 30), -random(10, 50), 0.5f, { 196, 138, 78 });
}

// ---------- helpers ----------
static void vscrCard(int i, int sc, int lv, int hat, int best) {
  friends[i].card = 1; friends[i].scene = (uint8_t)sc; friends[i].lv = (uint8_t)lv; friends[i].hat = (uint8_t)hat; friends[i].best = (uint16_t)best;
}
static void vscrNoCards() { for (int i = 0; i < MAX_FRIENDS; i++) friends[i].card = 0; netMeetHere = 0; }
static void vscrForget() { memset(visitSeen, 0, sizeof(visitSeen)); }        // as if no house had been visited yet
// Menu > Friends with two friends from the fake relay (BBBBBB: Sam's kitten; CCCCCC: an axolotl with no name), the
// first of them with a card; then the WiFi goes away
static void vscrBoot(int lv, float hour = 12) {
  relayOn();
  bootLive(hour); run(2500);
  setScene(0); setPet(3); setWeather(W_CLEAR); labelUntil = 0; parkPet(80);
  level = (uint8_t)lv; friendNoteUntil = 0;
  for (int i = 0; i < 400 && friendN < 2; i++) run(100);
  sim::wifiInRange = false; WiFi.mode(WIFI_OFF);
  quiet(); fullNeeds();
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); friendNoteUntil = 0;
  vscrNoCards(); vscrCard(0, SC_BEACH, 4, HAT_CROWN, 17);
  friendSel = 0; friendsShow(UI_FRIENDS);
}
static void vscrPage(int sel = 0) { friendSel = sel; friendNoteUntil = 0; friendsShow(UI_FRIENDS); }
static bool vscrGo(int sel = 0) { vscrPage(sel); if (!friendsPick(FR_HOUSE)) return false; uiUntil = millis() + VISIT_IDLE_MS; return ui == UI_VISIT; }   // by the house button
static bool vscrArrive(int sel = 0) { if (!vscrGo(sel)) return false; run(2200); return ui == UI_VISIT; }                    // and wait until it has walked in
static bool vscrPick(int id) {                              // taps the middle of something in the friend's room
  visitLayout();
  for (int i = 0; i < targetN; i++) if (targets[i].id == id) { tap(targets[i].x + targets[i].w / 2.0f, targets[i].y + targets[i].h / 2.0f); return true; }
  return false;
}
static bool vscrHas(int id) { for (int i = 0; i < targetN; i++) if (targets[i].id == id) return true; return false; }   // in the list the last picture left
static int vscrFaults() { drawNow(); return roundFaults(true).total(); }
static bool vscrSame(Col a, Col b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
// Everything of the live world that a picture of a visit borrows, and a good deal that it must not touch
struct VscrWorld {
  int scene, level, petKind, hatPreview, roomDir, friendSel; uint16_t best; uint8_t pal, hatSel; bool noHat, bowl, xf, off;
  float day, cloud, tint, snow, wet, roomX, roomTx, lift, hop, petX, food, fun, love, xp; Weather wx; Col top, bot; int mode, slide; unsigned long blink;
  bool operator==(const VscrWorld& o) const {
    return scene == o.scene && level == o.level && petKind == o.petKind && hatPreview == o.hatPreview && roomDir == o.roomDir && friendSel == o.friendSel && best == o.best
        && pal == o.pal && hatSel == o.hatSel && noHat == o.noHat && bowl == o.bowl && xf == o.xf && off == o.off && day == o.day && cloud == o.cloud && tint == o.tint
        && snow == o.snow && wet == o.wet && roomX == o.roomX && roomTx == o.roomTx && lift == o.lift && hop == o.hop && petX == o.petX && food == o.food && fun == o.fun
        && love == o.love && xp == o.xp && wx == o.wx && vscrSame(top, o.top) && vscrSame(bot, o.bot) && mode == o.mode && slide == o.slide && blink == o.blink;
  }
};
static VscrWorld vscrWorld() {
  return { scene, level, petKind, hatPreview, roomDir, friendSel, bestScore, petPal, hatSel, noHat, roomWantsBowl, xfOn, drawOff,
           dayAmt, cloudAmt, tintAmt, snowAmt, wetAmt, roomX, roomTx, petLift, hopT, pet.x, needFood, needFun, needLove, xpF, weather, skyTop, skyBot, (int)pet.mode, slideY, blinkUntil };
}

// ---------- the two buttons on a friend's page ----------
static void t_vscr_buttons() {
  vscrBoot(1);
  CHECK(ui == UI_FRIENDS && friendN == 2, "a friend's page, two friends");
  // nobody has a card: the page is as it was
  vscrNoCards(); vscrPage(0);
  CHECK(targetN == 5 && !vscrHas(FR_HOUSE) && !vscrHas(FR_MEET), "no friend has a card: no house button, no meeting place, the page as it was");
  CHECK(pixelsOf(C_CREAM, 52, 36, 95, 79) == 0 && pixelsOf(C_MINT, 144, 36, 187, 79) == 0 && pixelsOf(C_STAGE, 80, 70, 96, 80) > 20, "and nothing is drawn where they would be: the creature has its wide stage");
  // this friend has a card
  vscrCard(0, SC_BEACH, 4, HAT_CROWN, 17); vscrPage(0);
  CHECK(vscrHas(FR_HOUSE) == (VISITS_ON != 0), "a friend with a card: the house button is there (unless VISITS_ON is 0)");
  CHECK(vscrHas(FR_MEET) == (MEET_ON != 0), "and the meeting place (unless MEET_ON is 0)");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: everything tapped at least 44 pixels, inside 90%, nothing overlapping, text inside 83%");
  CHECK(drew("Mail") && drew("Send") && drew("OK") && drew("Sam's kitten"), "Mail, Send, OK and the name stay");
  { const Target* m = friendsTargetT(FR_MAIL); const Target* sd = friendsTargetT(FR_SEND); const Target* ok = friendsTargetT(FR_OK); const Target* a = friendsTargetT(FR_PREV);
    CHECK(m && sd && ok && a && m->x == 28 && m->y == 128 && m->w == 88 && sd->x == 124 && ok->x == 90 && ok->y == 176 && a->x == 20 && a->y == 80, "none of them has moved"); }
  if (VISITS_ON) {
    const Target* h = friendsTargetT(FR_HOUSE);
    CHECK(h && h->w == TARGET_MIN && h->h == TARGET_MIN && h->x + h->w <= 100, "the house button: a fingertip's square, left of the creature");
    CHECK(h && pixelsOf(C_CREAM, h->x, h->y, h->x + h->w - 1, h->y + h->h - 1) > 500 && pixelsOf(C_BERRY, h->x, h->y, h->x + h->w - 1, h->y + h->h - 1) > 100
            && pixelsOf(C_HONEY, h->x, h->y, h->x + h->w - 1, h->y + h->h - 1) > 150, "a picture: a house with a roof, on a cream tile");
    int words = 0;
    for (auto& d : sim::texts) if (h && d.ix1 >= d.ix0 && d.ix1 >= h->x && d.ix0 < h->x + h->w && d.iy1 >= h->y && d.iy0 < h->y + h->h) words++;
    CHECK(words == 0, "and no word on it");
  }
  if (MEET_ON) {
    const Target* m = friendsTargetT(FR_MEET);
    CHECK(m && m->w == TARGET_MIN && m->h == TARGET_MIN && m->x >= 140, "the meeting place: a fingertip's square, right of the creature");
    CHECK(m && pixelsOf(C_MINT, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) > 400 && pixelsOf(C_INK, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) >= 8
            && pixelsOf(Col{ 236, 64, 100 }, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) > 100 && pixelsOf(Col{ 70, 110, 220 }, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) > 100, "a picture: two little creatures with eyes, on a mint tile");
    CHECK(m && pixelsOf(C_ALERT, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) == 0, "no dot on it while nobody is there");
    netMeetHere = 2; drawNow();
    CHECK(m && pixelsOf(C_ALERT, m->x, m->y, m->x + m->w - 1, m->y + m->h - 1) > 20 && roundFaults(true).total() == 0, "somebody is in the meeting place: a dot on its corner");
    netMeetHere = 0;
  }
  CHECK(pixelsOf(MAIL_BG, 100, 30, 140, 72) < 41 * 43 - 300, "their creature still stands between the two");
  // the other friend has no card: no house button on its page, but the meeting place is for everyone
  vscrPage(1);
  CHECK(!vscrHas(FR_HOUSE), "a friend without a card: no house button on its page");
  CHECK(vscrHas(FR_MEET) == (MEET_ON != 0) && roundFaults(true).total() == 0, "the meeting place is still there (somebody in the group has a card)");
  { unsigned long u = uiUntil; enterVisit(millis()); CHECK(ui == UI_FRIENDS && !visitOn && uiUntil == u, "and its house cannot be gone to, whoever asks"); }
  // the relay says somebody is there, though no card has come yet
  vscrNoCards(); netMeetHere = 1; vscrPage(0);
  CHECK(vscrHas(FR_MEET) == (MEET_ON != 0) && !vscrHas(FR_HOUSE), "nobody has a card but the relay says somebody is in the meeting place: its button is there");
  vscrNoCards(); vscrCard(0, SC_BEACH, 4, HAT_CROWN, 17);
  // no relay, nobody in the list: neither
  { const char* url0 = relayUrl; relayUrl = ""; vscrPage(0);
    CHECK(targetN == 1 && !vscrHas(FR_HOUSE) && !vscrHas(FR_MEET) && roundFaults(true).total() == 0, "no relay: neither button, only OK");
    enterVisit(millis()); CHECK(ui == UI_FRIENDS && !visitOn, "and no visit");
    relayUrl = url0; }
  { int n0 = friendN; friendN = 0; friendsShow(UI_FRIENDS);
    CHECK(targetN == 1 && !vscrHas(FR_HOUSE) && !vscrHas(FR_MEET) && roundFaults(true).total() == 0, "nobody in the list yet: neither button");
    enterVisit(millis()); CHECK(ui == UI_FRIENDS && !visitOn, "and no visit");
    friendN = n0; }
  // names of every length, one friend or several, either button or both: the page keeps to the rules
  { Friend keep0 = friends[0], keep1 = friends[1]; int bad = 0, frames = 0;
    struct N { const char* name; const char* pname; };
    for (N n : { N{ "Sam", "" }, N{ "Juniper", "Biscuit" }, N{ "Christopher Robi", "Biscuit Three" }, N{ "", "" }, N{ "WWWWWWWWWWWWWWWW", "WWWWWWWWWWWW" } })
      for (int many = 0; many < 2; many++) for (int house = 0; house < 2; house++) for (int meet = 0; meet < 2; meet++) for (int pet = 0; pet < PK_COUNT; pet++) {
        strlcpy(friends[0].name, n.name, sizeof(friends[0].name)); strlcpy(friends[0].pname, n.pname, sizeof(friends[0].pname));
        friends[0].pet = (uint8_t)pet; friends[0].card = house; friends[1].card = 0; netMeetHere = meet;
        int n0 = friendN; if (!many) friendN = 1;
        vscrPage(0); frames++;
        if (roundFaults(true).total() || vscrHas(FR_HOUSE) != (house && VISITS_ON) || vscrHas(FR_MEET) != ((house || meet) && MEET_ON)) { bad++; printf("        (\"%s\", %d friends, house %d, meet %d)\n", n.name, many + 1, house, meet); }
        friendN = n0;
      }
    CHECK(bad == 0 && frames == 160, "160 pages (names of every length, one friend or several, every kind of creature, each button there or not): each button only when it should be, every page inside the rules");
    friends[0] = keep0; friends[1] = keep1; netMeetHere = 0; }
  // what they do
  vscrPage(0);
  if (VISITS_ON) {
    friendsPick(FR_HOUSE);
    CHECK(ui == UI_VISIT && visitOn && strcmp(visitWho, "BBBBBB") == 0, "the house button: at that friend's house");
    leaveVisit(millis()); vscrForget();
  } else {
    { const Target* h = friendsTargetT(FR_HOUSE); CHECK(!h, "VISITS_ON 0: the list has no house button"); }
    friendsTap(73, 58, millis()); CHECK(ui == UI_FRIENDS && !visitOn, "VISITS_ON 0: a tap where it would be does nothing");
    enterVisit(millis()); CHECK(ui == UI_FRIENDS && !visitOn, "VISITS_ON 0: nor does asking for a visit outright");
    CHECK(pixelsOf(C_CREAM, 52, 36, 95, 79) == 0 && pixelsOf(C_HONEY, 52, 36, 95, 79) == 0, "VISITS_ON 0: and no house is drawn there");
  }
  vscrPage(0);
  if (MEET_ON) {
    int sel = friendSel;
    friendsPick(FR_MEET);
    CHECK((ui == UI_MEET || ui == UI_FRIENDS) && friendSel == sel && !visitOn, "the meeting place button asks for the meeting place and nothing else (part C's enterMeet does the rest)");
    if (ui == UI_MEET) leaveMeet(millis());
  } else {
    friendsTap(167, 58, millis()); CHECK(ui == UI_FRIENDS, "MEET_ON 0: a tap where it would be does nothing");
    CHECK(!meetOffered(), "MEET_ON 0: it is never offered");
  }
  ui = UI_WORLD;
}

// ---------- the owner's own room is drawn as it always was ----------
static void t_vscr_own_room() {
  bootLive(12); run(1500);
  long rooms = 0, differ = 0, textsDiffer = 0, rngDiffer = 0; int firstBad = -1;
  const float days[3] = { 1.0f, 0.45f, 0.08f };
  const Weather wxs[4] = { W_CLEAR, W_RAIN, W_SNOW, W_STORM };
  const int bests[4] = { 0, 7, 123, 9999 };
  int n = 0;
  for (int sc = 0; sc < SC_COUNT; sc++) for (int lv = 1; lv <= 9; lv++) for (int asleep = 0; asleep < 2; asleep++) for (int d = 0; d < 3; d++) for (int w = 0; w < 4; w++) {
    n++;
    scene = sc; level = lv; pet.mode = asleep ? P_SLEEP : P_IDLE; dayAmt = days[d]; weather = wxs[w]; cloudAmt = w ? 0.8f : (n % 3) * 0.2f;
    petKind = n % PK_COUNT; petPal = (uint8_t)(n % PAL_COUNT); hatSel = (uint8_t)(n % HAT_COUNT); noHat = false; hatPreview = (n % 7 == 0) ? HAT_SANTA + n % 8 : 0;
    bestScore = (uint16_t)bests[n % 4];
    unsigned long now = 100000UL + (unsigned long)n * 1237UL;      // (so the lightning in the window, the turn of its head and the snow all take their turns)
    nowS = now / 1000.0f;
    roomX = 94 + (n * 7) % 66; roomTx = (n % 5 == 0) ? roomX : 94 + (n * 13) % 66; roomDir = n % 2 ? 1 : -1;
    roomWantsBowl = n % 6 == 1; roomEatUntil = (n % 4 == 2) ? now + 1000 : 0; danceUntil = (n % 9 == 3) ? now + 1000 : 0;
    blinkUntil = (n % 5 == 4) ? now + 100 : 0; petLift = (n % 8 == 5) ? 6.0f : 0;
    skyTop = { (float)(20 + n % 200), 140, 235 }; skyBot = { 170, (float)(100 + n % 150), 250 };
    srand(4000 + n); canvas.fillScreen(0x1234); sim::texts.clear();
    drawRoomAsItWas(now);
    std::vector<uint16_t> was = shot(); int rngWas = rand(); size_t textsWas = sim::texts.size(); std::string lastWas = textsWas ? sim::texts.back().t : std::string();
    for (auto& f : fx) f.on = false;
    srand(4000 + n); canvas.fillScreen(0x1234); sim::texts.clear();
    drawRoom(now);
    std::vector<uint16_t> is = shot(); int rngIs = rand();
    for (auto& f : fx) f.on = false;
    rooms++;
    if (was != is) { differ++; if (firstBad < 0) firstBad = n; }
    if (sim::texts.size() != textsWas || (textsWas && sim::texts.back().t != lastWas)) textsDiffer++;
    if (rngWas != rngIs) rngDiffer++;
  }
  if (firstBad >= 0) printf("        (the first room that differs is number %d)\n", firstBad);
  CHECK(rooms == 4 * 9 * 2 * 3 * 4, "864 rooms drawn both ways: every scene, levels 1 to 9, awake and asleep, by day, at dusk and at night, in four kinds of weather");
  CHECK(differ == 0, "its own room is the same as before the change, dot for dot, in every one of them");
  CHECK(textsDiffer == 0, "with the same writing (the trophy's number, the Zs)");
  CHECK(rngDiffer == 0, "and the same use of random numbers (the crumbs when it eats)");
  // the old drawing really is a different piece of code: spoil a room and the comparison sees it
  { scene = SC_CITY; level = 6; pet.mode = P_IDLE; dayAmt = 1; weather = W_CLEAR; unsigned long now = 5000; nowS = 5;
    canvas.fillScreen(0); drawRoomAsItWas(now); std::vector<uint16_t> was = shot();
    level = 5; canvas.fillScreen(0); drawRoom(now);
    CHECK(was != shot(), "(a room one level lower is not the same picture: the comparison can tell)"); }
}

// ---------- a picture of a visit borrows from the live world and puts all of it back ----------
static void t_vscr_borrow() {
  vscrBoot(3);
  int bad = 0, rng = 0, wrongRoom = 0, pictures = 0;
  const Col walls[4] = { { 232, 196, 150 }, { 172, 118, 76 }, { 230, 242, 246 }, { 214, 196, 170 } };   // desert, northwest, beach, city, in full light
  for (int own = 0; own < SC_COUNT; own++) for (int theirs = 0; theirs < SC_COUNT; theirs++) for (int k = 0; k < 3; k++) {
    // its own world, as different from the friend's as can be
    scene = own; level = 1 + (own * 3 + k) % 9; bestScore = (uint16_t)(100 + own); petKind = (own + k) % PK_COUNT; petPal = (uint8_t)((own + 2 * k) % PAL_COUNT);
    hatSel = (uint8_t)((own + k) % HAT_COUNT); weather = k == 0 ? W_STORM : (k == 1 ? W_SNOW : W_HOT); dayAmt = k == 0 ? 0.05f : 0.6f; cloudAmt = 0.9f;
    skyTop = { 10, 12, 40 }; skyBot = { 30, 30, 70 }; roomWantsBowl = k == 1; petLift = k * 2.0f;
    friends[0].pet = (uint8_t)((own + k + 1) % PK_COUNT); friends[0].pal = (uint8_t)((theirs + k) % PAL_COUNT);
    vscrCard(0, theirs, 2 + 3 * k, (theirs + k) % HAT_END, 40 + theirs);
    friendSel = 0; visitOn = false; ui = UI_FRIENDS; enterVisit(millis());
    visitX = k ? VISIT_SPOT_X : VISIT_DOOR_X; visitThing = k == 2 ? MK_FLOWERS : -1; visitHop[0] = k == 1 ? 0.4f : -1;
    VscrWorld before = vscrWorld();
    srand(900 + own * 16 + theirs * 4 + k); canvas.fillScreen(0); sim::texts.clear();
    drawVisit(millis());
    int next = rand();
    pictures++;
    if (!(vscrWorld() == before)) bad++;
    srand(900 + own * 16 + theirs * 4 + k); if (rand() != next) rng++;
    if (pxAt(120, 20) != px565(walls[theirs])) wrongRoom++;
    visitOn = false; ui = UI_FRIENDS;
  }
  CHECK(pictures == 48, "48 pictures of a visit: from each scene to each scene, in storm, snow and heat, by night and by day");
  CHECK(bad == 0, "after each, the scene, level, best score, kind, colors, hat, light, sky, weather and the rest of its own world are exactly what they were");
  CHECK(rng == 0, "and the next random number is the one it would have been");
  CHECK(wrongRoom == 0, "the wall is the friend's scene's, in full light, whatever its own scene and hour");
  // and through the real loop: a minute at a friend's house leaves its own world's settings alone
  setScene(1); setPet(0); level = 3; bestScore = 55; hatSel = HAT_FLOWER; friends[0].pet = 2; friends[0].pal = 3; vscrCard(0, SC_CITY, 8, HAT_SANTA, 321);
  CHECK(vscrArrive(0), "(at the friend's house)");
  { int sc0 = scene, lv0 = level, kind0 = petKind; uint16_t best0 = bestScore; uint8_t pal0 = petPal, hat0 = hatSel; Weather wx0 = weather;
    int wrong = 0;
    for (int i = 0; i < 300; i++) { run(100); uiUntil = millis() + 60000; if (scene != sc0 || level != lv0 || petKind != kind0 || bestScore != best0 || petPal != pal0 || hatSel != hat0 || weather != wx0) wrong++; }
    CHECK(wrong == 0 && ui == UI_VISIT, "between pictures too: 300 looks over half a minute, never a borrowed value in sight"); }
  leaveVisit(millis());
}

// ---------- any card at all can be drawn ----------
static void t_vscr_any_card() {
  vscrBoot(5);
  CHECK(vscrArrive(0), "at the friend's house");
  VscrWorld before = vscrWorld();
  long pictures = 0; int faults = 0, longNumber = 0;
  auto picture = [&]() {
    canvas.fillScreen(0); sim::texts.clear(); drawVisit(millis()); pictures++;
    if (roundFaults().total()) faults++;
    for (auto& d : sim::texts) if (d.t.size() > 4) longNumber++;
    canvas.fillScreen(0); sim::texts.clear(); targetsClear(); drawFriends(millis());      // and its page, which draws the same creature
  };
  Friend keep = friends[0];
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].scene = (uint8_t)v; picture(); }
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].lv = (uint8_t)v; picture(); }
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].hat = (uint8_t)v; picture(); }
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].pet = (uint8_t)v; picture(); }
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].pal = (uint8_t)v; picture(); }
  for (int v : { 0, 1, 9, 10, 99, 100, 999, 1000, 9999, 10000, 32767, 32768, 65535 }) { friends[0] = keep; friends[0].lv = 8; friends[0].best = (uint16_t)v; picture(); }
  for (int v = 0; v < 256; v++) { friends[0] = keep; friends[0].card = (uint8_t)(v ? v : 1); picture(); }
  srand(31);
  for (int i = 0; i < 3000; i++) {                           // and every field at once, with whatever comes
    friends[0].scene = (uint8_t)rand(); friends[0].lv = (uint8_t)rand(); friends[0].hat = (uint8_t)rand(); friends[0].pet = (uint8_t)rand();
    friends[0].pal = (uint8_t)rand(); friends[0].best = (uint16_t)rand(); friends[0].card = (uint8_t)(1 + rand() % 255);
    visitThing = (i % 9) - 1; if (visitThing >= MK_COUNT) visitThing = -1;
    visitX = VISIT_SPOT_X + (i % 40); visitHop[0] = (i % 5) ? -1 : 0.5f;
    picture();
  }
  // (the rig is built with the address and undefined-behaviour checkers on: an index past the end of a table stops the run here)
  CHECK(pictures == 256 * 6 + 13 + 3000, "4549 pictures of a visit, with every value from 0 to 255 in each field of the card by turns, the best score up to 65535, and 3000 cards of random bytes");
  CHECK(faults == 0, "every one of them inside the round-screen rules");
  CHECK(longNumber == 0, "and the number on the trophy shelf never longer than four figures");
  friends[0] = keep; visitThing = -1; visitX = VISIT_SPOT_X; visitHop[0] = -1;
  CHECK(vscrWorld() == before, "its own world as it was after all of them");
  { friends[0].scene = 200; friends[0].lv = 0; friends[0].hat = 200; canvas.fillScreen(0); drawVisit(millis());
    CHECK(pxAt(120, 20) == px565(Col{ 232, 196, 150 }) && pxAt(32, 150) != px565(Col{ 70, 66, 72 }), "a scene it does not know is drawn as the first, a level of 0 as level 1 (no lamp)");
    friends[0] = keep; }
  leaveVisit(millis());
}

// ---------- a visit: going in, the host, leaving a thing, coming home ----------
static void t_vscr_visit() {
  vscrBoot(4);
  setScene(SC_DESERT); setPet(PK_KITTEN); hatSel = HAT_FLOWER; bestScore = 3;
  friends[0].pet = PK_DINO; friends[0].pal = 2; vscrCard(0, SC_BEACH, 6, HAT_CROWN, 17);
  uint16_t q0 = visitQueued; int out0 = outboxN, log0 = msgLogN;
  CHECK(vscrGo(0), "the house button: at the friend's house");
  CHECK(visitX > 180 && !visitGreeted, "it comes in by the door");
  int faults = vscrFaults();
  { float x0 = visitX; run(500); CHECK(visitX < x0 - 8 && visitX > VISIT_SPOT_X, "and walks in"); faults += vscrFaults(); }
  run(1800);
  CHECK(fabsf(visitX - VISIT_SPOT_X) <= 1.0f && visitGreeted, "stops by its host, which says hello");
  drawNow();
  CHECK(targetN == 3 && vscrHas(VT_HOST) && vscrHas(VT_GIFT) && vscrHas(VT_DOOR), "what can be tapped: the host, the present, the door");
  faults += roundFaults(true).total();
  // whose room it is
  CHECK(pxAt(120, 20) == px565(Col{ 230, 242, 246 }) && pxAt(10, 20) == px565(Col{ 150, 206, 232 }), "the walls are the friend's (a beach house's stripes), not its own desert's");
  CHECK(pxAt(32, 150) == px565(Col{ 70, 66, 72 }) && pxAt(108, 48) == px565(Col{ 92, 62, 40 }) && pxAt(196, 193) == px565(Col{ 196, 104, 64 }) && pxAt(160, 84) == px565(Col{ 255, 204, 64 }),
        "the friend is level 6: lamp, picture, plant and trophy shelf are there (its own level is 4)");
  CHECK(drew("17") && !drew("3"), "the number on the shelf is the friend's best score");
  CHECK(level == 4 && scene == SC_DESERT && bestScore == 3 && petKind == PK_KITTEN, "(its own are untouched)");
  { friends[0].lv = 1; drawNow();
    CHECK(pxAt(32, 150) != px565(Col{ 70, 66, 72 }) && pxAt(108, 48) != px565(Col{ 92, 62, 40 }) && pxAt(196, 193) != px565(Col{ 196, 104, 64 }) && !drew("17"), "a level 1 friend's room has none of them");
    friends[0].lv = 6; drawNow(); }
  // both creatures: the host in its own kind and colors with its hat, the visitor its own
  { const Pal& host = PALS[PK_DINO][2]; const Pal& mine = PALS[PK_KITTEN][petPal];
    CHECK(pixelsOf(host.a, 50, 130, 118, 200) > 300, "the host is the friend's creature, in the friend's colors");
    CHECK(pixelsOf(mine.a, 130, 130, 186, 200) > 300, "the visitor is its own creature, in its own colors");
    CHECK(pixelsOf(Col{ 255, 204, 64 }, 80, 110, 125, 165) > 20, "the host has the friend's hat on (a crown)");
    friends[0].hat = HAT_NONE; drawNow();
    CHECK(pixelsOf(Col{ 255, 204, 64 }, 80, 110, 125, 165) == 0, "(and none when the card says none)");
    friends[0].hat = HAT_CROWN;
    CHECK(pixelsOf(Col{ 255, 150, 190 }, 120, 120, 190, 175) > 10, "the visitor has its own hat on (a flower)"); }
  dumpFrame("vscr_visit");
  // the host: a tap, and strokes
  needFun = 50; needLove = 50; float fun0 = needFun, love0 = needLove; float xp0 = xpF;
  vscrPick(VT_HOST);
  CHECK(ui == UI_VISIT && needFun >= fun0 + 1.4f && needLove >= love0 + 0.9f && xpF >= xp0, "a tap on the host: the fun and love of a boop in its own room");
  { bool hopped = false, heart = false;
    run(700); vscrPick(VT_HOST);
    for (int i = 0; i < 12; i++) { run(33); if (visitLift(0) > 3) hopped = true; for (auto& f : fx) if (f.on && f.kind == FX_HEART) heart = true; }
    CHECK(hopped && heart, "it hops, with a heart"); }
  faults += vscrFaults();
  run(600);
  { float f1 = needFun; uint8_t menuWas = ui;
    for (int i = 0; i < 45; i++) { touchAt(VISIT_HOST_X + ((i / 3) % 2 ? 10 : -10), VISIT_FLOOR - 26); run(33); }
    lift(); run(130);
    CHECK(ui == UI_VISIT && menuWas == UI_VISIT && needFun > f1 + 2.5f, "stroking it: more of the same, and no menu however long the finger stays"); }
  CHECK(petLift == 0 && hopT < 0, "its own hop at home is not used for any of it");
  { float f1 = needFun; tap(visitX, VISIT_FLOOR - 26); CHECK(ui == UI_VISIT && needFun == f1 && visitHop[1] >= 0, "a tap on its own creature: a little hop, nothing more"); }
  { tap(30, 120); tap(120, 30); CHECK(ui == UI_VISIT, "a tap on the wall does nothing"); }
  CHECK(visitQueued == q0 && outboxN == out0 && msgLogN == log0, "nothing has been sent so far");
  // leaving a thing
  CHECK(vscrPick(VT_GIFT) && ui == UI_SEND && visitLeaving(), "the present: the things to send open, to leave one");
  drawNow();
  CHECK(roundFaults(true).total() == 0 && targetN == MK_COUNT + 1, "the same grid: seven things and the way back, inside the rules");
  { const sim::Drawn* t = topText(); CHECK(t && t->t == "Leave for Sam", "its top line says what it is for"); }
  dumpFrame("vscr_leaving");
  CHECK(level < MSG_LEVEL[MK_SONG] && level >= MSG_LEVEL[MK_SNACK], "(at level 4 the song is locked, the snack is not)");
  friendsPick(FR_KIND + (int)MK_SONG);
  CHECK(ui == UI_SEND && visitThing < 0 && strstr(friendNote, "Needs level 5"), "the same locks as sending: a thing not earned yet cannot be left");
  friendsPick(FR_BACK);
  CHECK(ui == UI_VISIT && visitThing < 0 && !visitLeaving(), "the way back: in the room again, nothing left");
  drawNow(); CHECK(vscrHas(VT_GIFT), "and the present is still there to tap");
  vscrPick(VT_GIFT); friendNoteUntil = 0;
  friendsPick(FR_KIND + (int)MK_HEART);
  CHECK(ui == UI_VISIT && visitThing == MK_HEART, "a heart is picked: back in the room, and it is left");
  CHECK(visitQueued == q0 && outboxN == out0 && msgLogN == log0, "nothing is sent yet (and nothing went the way a plain Send goes)");
  drawNow();
  CHECK(targetN == 2 && !vscrHas(VT_GIFT) && roundFaults(true).total() == 0, "one thing a visit: the present is gone from what can be tapped");
  run(900); drawNow();
  CHECK(pxAt(VISIT_GIFT_X - 6, VISIT_GIFT_Y - 4) == px565(Col{ 236, 64, 100 }) && pixelsOf(C_CREAM, 100, 185, 140, 222) == 0, "the heart sits on the floor where the present was");
  dumpFrame("vscr_left");
  tap(VISIT_GIFT_X, VISIT_GIFT_Y + 6);
  CHECK(ui == UI_VISIT && visitThing == MK_HEART, "a tap on it opens nothing more");
  visitLeave(MK_BALL, millis()); CHECK(visitThing == MK_HEART, "and a second thing cannot be left, whoever asks");
  faults += vscrFaults();
  CHECK(faults == 0, "every picture of the visit along the way kept to the round-screen rules");
  // home by the door
  friendSel = 1;                                             // (should anything have moved the selection meanwhile)
  vscrPick(VT_DOOR);
  CHECK(ui == UI_WORLD && !visitOn, "the door: home");
  CHECK(visitQueued == q0 + 1 && visitQueuedGift == MK_HEART, "one visit handed over, with the heart");
  CHECK(friendSel == 0, "to the friend whose house it was");
  run(3000);
  CHECK(visitQueued == q0 + 1 && ui == UI_WORLD, "and only one");
  leaveVisit(millis()); visitEnd(millis()); visitWatch(millis());
  CHECK(visitQueued == q0 + 1, "leaving again when it has left sends nothing");
}

// ---------- every way home sends the visit once ----------
static void t_vscr_ways_home() {
  vscrBoot(2);
  uint16_t q = visitQueued;
  auto sentOne = [&](int gift) { bool ok = visitQueued == q + 1 && visitQueuedGift == gift && !visitOn; q = visitQueued; vscrForget(); return ok; };
  // a swipe down; other swipes do nothing
  CHECK(vscrArrive(0), "at the friend's house");
  swipe(60, 120, 180, 120, 200);
  CHECK(ui == UI_VISIT && !ball.on && visitQueued == q, "a sideways swipe: still there, and no ball is thrown at home");
  swipe(120, 170, 120, 80, 200);
  CHECK(ui == UI_VISIT && visitQueued == q, "a swipe up: still there (no status card over a friend's house)");
  swipe(120, 80, 120, 170, 200);
  CHECK(ui == UI_WORLD && sentOne(-1), "a swipe down: home, one visit sent, nothing left");
  // the PWR button
  CHECK(vscrArrive(0), "there again");
  pwrPress(150);
  CHECK(ui == UI_WORLD && sentOne(-1), "the PWR button: home, one visit sent");
  // a minute left alone, counted from the last touch
  CHECK(vscrGo(0), "there again");
  run(50000); CHECK(ui == UI_VISIT && visitQueued == q, "50 seconds alone: still there");
  vscrPick(VT_HOST);
  run(50000); CHECK(ui == UI_VISIT && visitQueued == q, "a touch starts the minute again: 50 seconds later still there");
  swipe(60, 120, 180, 120, 200);
  run(55000); CHECK(ui == UI_VISIT && visitQueued == q, "so does a swipe that does nothing else");
  run(6000);
  CHECK(ui == UI_WORLD && sentOne(-1), "60 seconds without a touch: home by itself, one visit sent");
  // the hold opens the menu, as everywhere
  CHECK(vscrArrive(0), "there again");
  holdAt(30, 120, 1100);
  CHECK(ui == UI_MENU && sentOne(-1), "a long hold: the menu, and the visit is over and sent");
  ui = UI_WORLD;
  // from the things to leave: Back is not a way home, but PWR and being left alone are
  CHECK(vscrArrive(0), "there again");
  vscrPick(VT_GIFT); CHECK(ui == UI_SEND, "(the things to leave)");
  pwrPress(150);
  CHECK(ui == UI_WORLD && sentOne(-1), "PWR from the things to leave: home, one visit sent, nothing left");
  CHECK(vscrArrive(0), "there again");
  vscrPick(VT_GIFT);
  run(59000); CHECK(ui == UI_SEND && visitQueued == q, "the things to leave, 59 seconds alone: still open");
  run(2500);
  CHECK(ui == UI_WORLD && sentOne(-1), "they close by themselves after a minute: home, one visit sent, nothing left");
  CHECK(!visitLeaving(), "and the grid is its plain self again");
  // (after that the things to send must be back to sending)
  outboxN = 0;                                           // (merged build: the visits above are really waiting to go out now, and five waiting is the most there can be)
  vscrPage(0); friendsPick(FR_SEND);
  drawNow(); { const sim::Drawn* t = topText(); CHECK(ui == UI_SEND && t && t->t == "Send to Sam", "Send from the friend's page is still Send"); }
  { int log0 = msgLogN; friendsPick(FR_KIND + (int)MK_WAVE); CHECK(msgLogN == log0 + 1 && visitQueued == q && ui == UI_THREAD, "and sends a wave as it always did"); }
  // with a thing left, by each way
  ui = UI_WORLD; vscrForget();
  for (int way = 0; way < 4; way++) {
    vscrArrive(0); vscrPick(VT_GIFT); friendNoteUntil = 0; friendsPick(FR_KIND + (int)MK_FART);
    if (way == 0) vscrPick(VT_DOOR); else if (way == 1) swipe(120, 80, 120, 170, 200); else if (way == 2) pwrPress(150); else run(61000);
    bool home = ui == UI_WORLD;
    CHECK(home && sentOne(MK_FART), way == 0 ? "with a thing left, by the door: one visit, with the thing" : way == 1 ? "by a swipe down: the same" : way == 2 ? "by PWR: the same" : "left alone a minute: the same");
  }
  // a serial key that changes the screen under it: wound up all the same
  CHECK(vscrArrive(0), "there again");
  key('i');
  CHECK(ui == UI_STATUS && sentOne(-1), "another screen put over the visit by a key: the visit is over and sent, once");
  ui = UI_WORLD;
}

// ---------- back at the same house within ten minutes ----------
static void t_vscr_again() {
  vscrBoot(2);
  friends[1].pet = PK_SQUATCH; vscrCard(1, SC_NORTHWEST, 2, HAT_PARTY, 0);
  uint16_t q = visitQueued;
  CHECK(vscrArrive(0), "at the first friend's house");
  vscrPick(VT_DOOR);
  CHECK(visitQueued == q + 1 && ui == UI_WORLD, "home: one visit sent");
  unsigned long sentAt = millis();
  run(60000);
  CHECK(vscrArrive(0), "a minute later, there again");
  drawNow();
  CHECK(visitRepeat && pxAt(120, 20) == px565(Col{ 230, 242, 246 }), "the room is shown as before");
  CHECK(targetN == 2 && !vscrHas(VT_GIFT) && roundFaults(true).total() == 0 && pixelsOf(C_CREAM, 100, 185, 140, 222) == 0, "but there is no present to tap: nothing would be sent, so nothing can be left");
  dumpFrame("vscr_again");
  { float f0 = (needFun = 50); vscrPick(VT_HOST); CHECK(needFun > f0, "the host can still be stroked"); }
  tap(VISIT_GIFT_X, VISIT_GIFT_Y); CHECK(ui == UI_VISIT && visitThing < 0, "a tap where the present would be does nothing");
  vscrPick(VT_DOOR);
  CHECK(ui == UI_WORLD && visitQueued == q + 1, "home: no second message");
  CHECK(vscrArrive(0), "and once more"); run(61000);
  CHECK(ui == UI_WORLD && visitQueued == q + 1, "left alone there: home, and still no second message");
  // another friend's house is another matter
  CHECK(vscrArrive(1), "at the other friend's house");
  drawNow(); CHECK(!visitRepeat && vscrHas(VT_GIFT), "a first visit there: the present is there");
  vscrPick(VT_DOOR);
  CHECK(visitQueued == q + 2 && friendSel == 1, "home: a visit sent to that friend");
  // ten minutes after the first visit was sent
  run(sentAt + 590000UL - millis()); vscrPage(0); run(sentAt + 598000UL - millis());
  CHECK(vscrArrive(0), "two seconds short of ten minutes after the first visit was sent: there again"); CHECK(visitRepeat, "still too soon");
  vscrPick(VT_DOOR); CHECK(visitQueued == q + 2, "nothing sent");
  run(sentAt + 600500UL - millis());
  CHECK(vscrArrive(0), "just past ten minutes"); drawNow();
  CHECK(!visitRepeat && vscrHas(VT_GIFT), "a visit like the first again: the present is back");
  vscrPick(VT_DOOR);
  CHECK(visitQueued == q + 3 && visitQueuedGift == -1, "and it is sent");
  // the ten minutes count from a visit that was sent, for more houses than the list can hold
  vscrForget();
  for (int i = 0; i < MAX_FRIENDS + 3; i++) { char id[8]; snprintf(id, sizeof(id), "H%05d", i % 100000); visitNote(id, millis() + i); }
  CHECK(visitedLately("H00014", millis() + 20) && visitedLately("H00003", millis() + 20) && !visitedLately("H00000", millis() + 20) && !visitedLately("BBBBBB", millis() + 20),
        "the memory of visits holds the newest dozen houses and forgets the oldest");
}

// ---------- the friend's card goes while it is there ----------
static void t_vscr_card_gone() {
  vscrBoot(2);
  vscrCard(1, SC_CITY, 3, HAT_NONE, 5);
  uint16_t q = visitQueued;
  CHECK(vscrArrive(0), "at the first friend's house");
  friends[0].card = 0; run(100);
  CHECK(ui == UI_WORLD && !visitOn && visitQueued == q, "its card goes: home, quietly, nothing sent");
  friends[0].card = 1;
  // the friend is no longer in the list, and the selection now points at somebody else
  CHECK(vscrArrive(0), "there again");
  { Friend gone = friends[0]; friends[0] = friends[1]; friendN = 1; friendSel = 0; run(100);
    CHECK(ui == UI_WORLD && !visitOn && visitQueued == q, "the friend leaves the list: home, and the friend now selected is not sent a visit meant for another");
    friends[1] = friends[0]; friends[0] = gone; friendN = 2; }
  // still in the list, but at another place in it: the visit goes on, and goes to the right friend
  CHECK(vscrArrive(0), "there again");
  { Friend a = friends[0]; friends[0] = friends[1]; friends[1] = a; friendSel = 0; run(300);
    CHECK(ui == UI_VISIT && visitFriend() == 1, "the list comes back in another order: still at the same friend's house");
    drawNow(); CHECK(pxAt(120, 20) == px565(Col{ 230, 242, 246 }), "(the same room)");
    vscrPick(VT_DOOR);
    CHECK(ui == UI_WORLD && visitQueued == q + 1 && friendSel == 1 && strcmp(friends[friendSel].id, "BBBBBB") == 0, "home: the visit goes to the friend whose house it was");
    a = friends[0]; friends[0] = friends[1]; friends[1] = a; q = visitQueued; vscrForget(); }
  // while the things to leave are open
  CHECK(vscrArrive(0), "there again");
  vscrPick(VT_GIFT); CHECK(ui == UI_SEND, "(the things to leave)");
  friends[0].card = 0; run(100);
  CHECK(ui == UI_WORLD && !visitOn && !visitLeaving() && visitQueued == q, "its card goes while they are open: home, nothing sent");
  friends[0].card = 1;
  // nobody left in the list at all
  CHECK(vscrArrive(0), "there again");
  { int n0 = friendN; friendN = 0; run(100);
    CHECK(ui == UI_WORLD && !visitOn && visitQueued == q, "the list is emptied: home, nothing sent");
    friendN = n0; }
  // a picture asked for with no visit, or of a friend that has gone: nothing is read past the list
  { visitOn = false; canvas.fillScreen(0); drawVisit(millis()); int lit = 0; for (int i = 0; i < 240 * 240; i++) if (cbuf[i]) lit++;
    CHECK(lit == 0, "a picture of no visit is blank"); }
  // and for real: the WiFi comes back, the list is fetched again, and (as the fake relay sends no cards) the card goes
  CHECK(vscrArrive(0), "there again");
  sim::wifiInRange = true; friendNextAt = millis(); friendFails = 0;
  { bool home = false; for (int i = 0; i < 900 && !home; i++) { run(100); uiUntil = millis() + 60000; if (ui != UI_VISIT) home = true; }
    CHECK(home && ui == UI_WORLD && !friends[0].card && visitQueued == q, "the list is refreshed from a relay that sends no card for it: home, quietly, nothing sent"); }
}

// ---------- it does not nap, dim or go to bed under a visit; the world waits ----------
static void t_vscr_awake() {
  vscrBoot(2, 22.5f);
  CHECK(isBedtime(), "(it is past bedtime)");
  CHECK(vscrArrive(0), "at the friend's house, late at night");
  awakeUntil = 0;                                            // nobody has touched it for long enough that at home it would go to bed
  hideState = 1; hideUntil = millis() + 90000UL; hideX = 100; hideY = 150;   // and it was in the middle of hide and seek
  long sent0 = sentAll(); int asleepSeen = 0, dim = 0;
  for (int i = 0; i < 300; i++) { run(100); if (petAsleep()) asleepSeen++; if (i > 50 && sim::backlight < 500) dim++; }
  CHECK(ui == UI_VISIT && asleepSeen == 0, "half a minute without a touch: it has not gone to bed at home (the picture shows it awake at its friend's)");
  CHECK(dim == 0, "the screen has not dimmed");
  CHECK(sentAll() - sent0 > 200, "and pictures go on at the full rate");
  CHECK(!hideState, "hide and seek at home is called off");
  CHECK(!napWanted(millis() + 3600000UL) && !napping, "no nap is wanted there, however long it has been");
  { float x0 = pet.x; run(5000); CHECK(pet.x == x0 && pet.mode == P_IDLE, "at home nothing moves meanwhile"); }
  CHECK(labelUntil < millis() || !strstr(labelBuf, "Peekaboo"), "(no Peekaboo over the friend's room)");
  run(40000);
  CHECK(ui == UI_WORLD, "after its minute alone it comes home");
  run(90000);
  CHECK(petAsleep() && petInside, "and goes to bed, as it would have");
  // by day: a wave that comes in while it is out waits until it is home
  setHour(12); run(3000); awakeUntil = 0; parkPet(80);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  vscrForget(); CHECK(vscrArrive(0), "at the friend's house by day");
  { WaveMsg& w = inbox[inboxN++]; memset(&w, 0, sizeof(w)); strlcpy(w.who, "BBBBBB", sizeof(w.who)); w.kind = MK_WAVE; nextWaveShowAt = millis(); }
  run(5000);
  CHECK(ui == UI_VISIT && inboxN == 1 && waveT < 0, "a wave that came in waits");
  vscrPick(VT_DOOR); run(4000);
  CHECK(inboxN == 0, "and plays once it is home");
}

// ---------- the meeting place is treated like a visit wherever the house screen is treated specially ----------
// (Part C fills in the place itself. What is checked here holds with its placeholder and should hold with the real thing.)
static void vscrMeet() { ui = UI_WORLD; enterMeet(millis()); if (ui != UI_MEET) { ui = UI_MEET; uiUntil = millis() + 60000; } run(200); }
static void t_vscr_meet() {
  vscrBoot(2, 22.5f);
  ui = UI_WORLD; run(200);
  vscrMeet(); CHECK(ui == UI_MEET, "(in the meeting place)");
  swipe(60, 120, 180, 120, 200);
  CHECK(ui == UI_MEET && !ball.on, "a sideways swipe: still there, no ball thrown at home");
  swipe(120, 170, 120, 80, 200);
  CHECK(ui == UI_MEET, "a swipe up: still there");
  swipe(120, 80, 120, 170, 200);
  CHECK(ui == UI_WORLD, "a swipe down: home");
  vscrMeet(); pwrPress(150);
  CHECK(ui == UI_WORLD, "the PWR button: home");
  vscrMeet(); uiUntil = millis() + 3000; run(4000);
  CHECK(ui == UI_WORLD, "past its time alone: home");
  vscrMeet(); holdAt(30, 120, 1100);
  CHECK(ui == UI_MENU, "a long hold: the menu");
  ui = UI_WORLD;
  // (merged build) The place has its own rule for bedtime: a touch keeps it up ten minutes, as everywhere, and while it is
  // kept up it neither goes to bed nor dims; left alone past bedtime it goes home, where it goes to bed as it always has.
  vscrMeet(); hideState = 1; hideUntil = millis() + 90000UL;
  { int asleepSeen = 0, dim = 0, left = 0; for (int i = 0; i < 200; i++) { awakeUntil = millis() + 600000UL; run(100); uiUntil = millis() + 60000; if (ui != UI_MEET) left++; if (petAsleep()) asleepSeen++; if (i > 50 && sim::backlight < 500) dim++; }
    CHECK(asleepSeen == 0 && dim == 0 && left == 0, "late at night, kept up by a touch, 20 seconds: still there, it has not gone to bed and the screen has not dimmed");
    CHECK(!hideState && !napWanted(millis() + 3600000UL), "hide and seek is called off, and no nap is wanted"); }
  { CHECK(!onCreature(pet.x, petMidY(), 40), "there is no creature of this screen's for the petting code to find"); }
  vscrMeet(); awakeUntil = 0; uiUntil = millis() + MEET_IDLE_MS - 30000UL; run(600);
  CHECK(ui == UI_WORLD, "late at night, not touched for half a minute: it goes home (and to bed there)");
  ui = UI_WORLD;
}

// ---------- pictures for the owner's eye (not checks) ----------
// ./run.sh "pictures: visits" dumps them to out/; then, for one labelled sheet (the names are the dumpFrame names below):
//   python3 sheet.py out/visits_sheet.png --title "Visits" --cols 4 --zones "visits_page_both=Friend's page" visits_room_desert_lv1 ...
static void t_pictures_visits() {
  vscrBoot(8);
  setScene(SC_DESERT); setPet(PK_KITTEN); hatSel = HAT_FLOWER;
  strlcpy(friends[0].name, "Juniper", sizeof(friends[0].name)); strlcpy(friends[0].pname, "Biscuit", sizeof(friends[0].pname));
  // a friend's page: both buttons, with somebody in the meeting place, without a card, one friend only
  friends[0].pet = PK_DINO; friends[0].pal = 0; vscrCard(0, SC_BEACH, 4, HAT_CROWN, 17);
  vscrPage(0); dumpFrame("visits_page_both");
  netMeetHere = 2; vscrPage(0); dumpFrame("visits_page_someone_there"); netMeetHere = 0;
  vscrPage(1); dumpFrame("visits_page_no_card");
  { int n0 = friendN; friendN = 1; friends[0].pet = PK_SQUATCH; vscrPage(0); dumpFrame("visits_page_one_friend"); friendN = n0; }
  vscrNoCards(); friends[0].pet = PK_AXOLOTL; vscrPage(0); dumpFrame("visits_page_as_before");
  // a visit in each scene at levels 1, 4 and 8, with different creatures and hats on both sides
  const int lvs[3] = { 1, 4, 8 };
  int n = 0;
  for (int sc = 0; sc < SC_COUNT; sc++) for (int l = 0; l < 3; l++, n++) {
    setPet((sc + l + 1) % PK_COUNT); petPal = (uint8_t)((n * 2) % PAL_COUNT); hatSel = (uint8_t)((n + 1) % HAT_COUNT);
    friends[0].pet = (uint8_t)((sc + 2 * l) % PK_COUNT); friends[0].pal = (uint8_t)((n + 1) % PAL_COUNT);
    vscrCard(0, sc, lvs[l], n == 5 ? HAT_SANTA : n == 9 ? HAT_WITCH : (n * 3 + 2) % HAT_COUNT, n * 37 + (l == 2 ? 104 : 3));
    vscrForget(); vscrArrive(0); run(600); labelUntil = 0; drawNow();
    char name[48]; snprintf(name, sizeof(name), "visits_room_%s_lv%d", SCENE_NAME[sc], lvs[l]); dumpFrame(name);
    leaveVisit(millis());
  }
  // coming in by the door; the host stroked; the things to leave; a thing left; back within ten minutes
  setPet(PK_KITTEN); petPal = 0; hatSel = HAT_FLOWER; friends[0].pet = PK_DINO; friends[0].pal = 0; vscrCard(0, SC_BEACH, 6, HAT_CROWN, 17);
  vscrForget(); vscrGo(0); run(350); dumpFrame("visits_coming_in");
  run(2200); vscrPick(VT_HOST); run(120); dumpFrame("visits_host_stroked");
  run(800); vscrPick(VT_GIFT); friendNoteUntil = 0; level = 4; drawNow(); dumpFrame("visits_leaving_grid");
  const int kinds[4] = { MK_HEART, MK_FLOWERS, MK_BALL, MK_SNACK };
  level = 8; friendsPick(FR_KIND + (int)MK_HEART); run(1500); drawNow(); dumpFrame("visits_left_heart");
  for (int k = 1; k < 4; k++) { visitThing = kinds[k]; drawNow(); char name[48]; snprintf(name, sizeof(name), "visits_left_%s", MSG_NAME[kinds[k]]); dumpFrame(name); }
  for (int k : { MK_WAVE, MK_FART, MK_SONG }) { visitThing = k; drawNow(); char name[48]; snprintf(name, sizeof(name), "visits_left_%s", MSG_NAME[k]); dumpFrame(name); }
  visitThing = MK_HEART; vscrPick(VT_DOOR); run(500);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  vscrArrive(0); drawNow(); dumpFrame("visits_again_within_ten_minutes");
  leaveVisit(millis());
}

#define VISITS_SCREENS_TESTS \
  { "visits: screens: the two buttons on a friend's page", { t_vscr_buttons } }, \
  { "visits: screens: its own room is drawn as before", { t_vscr_own_room } }, \
  { "visits: screens: a picture of a visit puts back what it borrowed", { t_vscr_borrow } }, \
  { "visits: screens: any card at all can be drawn", { t_vscr_any_card } }, \
  { "visits: screens: a visit, the host, leaving a thing, home by the door", { t_vscr_visit } }, \
  { "visits: screens: every way home sends the visit once", { t_vscr_ways_home } }, \
  { "visits: screens: the same house again within ten minutes", { t_vscr_again } }, \
  { "visits: screens: the friend's card goes while it is there", { t_vscr_card_gone } }, \
  { "visits: screens: no bed, no dimming, no nap under a visit", { t_vscr_awake } }, \
  { "visits: screens: the meeting place is treated the same", { t_vscr_meet } }, \
  { "pictures: visits", { t_pictures_visits } },
