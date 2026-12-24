// Checks for tic-tac-toe, part B: the board on the glass, the way in from a friend's page and from the world, the way out (v0.11.22).
// Included by tests.cpp just above its list of groups, so everything tests.cpp and the earlier files define can be used here.
//
// A friend who can play is made here by setting the fields of friends[] directly (card and games; the relay's "c"
// line is part A's), and, as in the visits' checks, the WiFi is cut once the list is in, so that no refresh of the
// list takes them away again. A position is put on the board by writing ttt[] directly; a move of the friend's
// comes in the way part A takes one in (tttArrive), and this toy's own moves are made with a finger.

// ---------- part A, or until the merge its stand-in ----------
// While the two parts of tic-tac-toe are built side by side, part A's functions in the sketch are placeholders that
// do nothing. The sketch's part B then defines TTT_STAND_IN and calls the functions below in their place (see the
// top of its block). They follow docs/tictactoe.md as far as a screen can tell: whose turn, three in a row, a move,
// a new game. Nothing is sent and nothing is saved. AT THE MERGE the lead takes the #ifndef TTT_PART_A_MERGED lines
// out of the sketch's part B; TTT_STAND_IN is then never defined, everything between this #ifdef and its #else is
// dead and can be deleted, and the checks below run against the real part A through the names after the #else.
#ifdef TTT_STAND_IN
static int standPlays = 0, standNews = 0, standLastSq = -1;      // how often the board asked for a move or a new game, and the last square it asked for
static bool standRefuse = false;                                 // "it could not be sent": the next moves and new games are refused
static uint32_t standStamp = 0;
static const int STAND_LINES[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
TttGame* tttStandFor(const char* id, bool make) {
  if (!id || !id[0]) return nullptr;
  int n = tttN < 0 ? 0 : (tttN > TTT_MAX ? TTT_MAX : tttN);
  for (int i = 0; i < n; i++) if (strncmp(ttt[i].id, id, sizeof(ttt[i].id)) == 0) return &ttt[i];
  if (!make) return nullptr;
  int at = n;
  if (n < TTT_MAX) tttN = n + 1;
  else { at = 0; for (int i = 1; i < TTT_MAX; i++) if (ttt[i].stamp < ttt[at].stamp) at = i; }   // the one least lately played in makes room
  memset(&ttt[at], 0, sizeof(TttGame));
  strlcpy(ttt[at].id, id, sizeof(ttt[at].id));
  return &ttt[at];
}
int tttStandLine(const TttGame& g, int out[3]) {
  for (auto& l : STAND_LINES)
    if ((g.sq[l[0]] == TTT_MINE || g.sq[l[0]] == TTT_THEIRS) && g.sq[l[1]] == g.sq[l[0]] && g.sq[l[2]] == g.sq[l[0]]) { for (int i = 0; i < 3; i++) out[i] = l[i]; return g.sq[l[0]]; }
  return 0;
}
int tttStandTurn(const TttGame& g) {
  if (g.over != TTT_PLAYING || (g.first != TTT_MINE && g.first != TTT_THEIRS)) return TTT_NONE;
  int mine = 0, theirs = 0;
  for (int q = 0; q < 9; q++) { if (g.sq[q] == TTT_MINE) mine++; else if (g.sq[q] == TTT_THEIRS) theirs++; }
  if (mine == theirs) return g.first;
  return g.first == TTT_MINE ? TTT_THEIRS : TTT_MINE;
}
bool tttStandOffered(int friendIdx) { return TTT_ON && relayUrl[0] && friendIdx >= 0 && friendIdx < friendN && friends[friendIdx].card && friends[friendIdx].games >= 1; }
static void standSettle(TttGame& g) {                            // after a move: is it over?
  int l[3], who = tttStandLine(g, l), taken = 0;
  for (int q = 0; q < 9; q++) if (g.sq[q] == TTT_MINE || g.sq[q] == TTT_THEIRS) taken++;
  g.over = who == TTT_MINE ? TTT_WON : who == TTT_THEIRS ? TTT_LOST : taken == 9 ? TTT_DRAW : TTT_PLAYING;
  g.stamp = ++standStamp;
}
bool tttStandPlay(int square, unsigned long now) {
  (void)now; standPlays++; standLastSq = square;
  if (standRefuse || !friendN || !tttStandOffered(friendSel)) return false;
  TttGame* g = tttStandFor(friends[friendSel].id, false);
  if (!g || square < 0 || square > 8 || tttStandTurn(*g) != TTT_MINE || g->sq[square] != TTT_NONE) return false;
  g->sq[square] = TTT_MINE; standSettle(*g);
  return true;
}
bool tttStandNew(unsigned long now) {
  (void)now; standNews++;
  if (standRefuse || !friendN || !tttStandOffered(friendSel)) return false;
  TttGame* g = tttStandFor(friends[friendSel].id, true);
  memset(g->sq, 0, sizeof(g->sq)); g->first = TTT_MINE; g->over = TTT_PLAYING; g->fresh = 0; g->stamp = ++standStamp;
  return true;
}
int tttStandWaiting() {
  int n = 0;
  for (int i = 0; i < tttN && i < TTT_MAX; i++) if (ttt[i].fresh && tttStandTurn(ttt[i]) == TTT_MINE) n++;
  return n;
}
static TttGame* tscrFor(const char* id, bool make) { return tttStandFor(id, make); }
static int tscrTurn(const TttGame& g) { return tttStandTurn(g); }
static int tscrLine(const TttGame& g, int out[3]) { return tttStandLine(g, out); }
static int tscrWaiting() { return tttStandWaiting(); }
// A move of the friend's comes in, and a new game from the friend, as part A would take them in
static void tscrTheirMove(const char* id, int q) {
  TttGame* g = tttStandFor(id, false);
  if (!g || tttStandTurn(*g) != TTT_THEIRS || g->sq[q] != TTT_NONE) return;
  g->sq[q] = TTT_THEIRS; standSettle(*g); g->fresh = 1;
}
static void tscrTheirNew(const char* id) {
  TttGame* g = tttStandFor(id, true);
  memset(g->sq, 0, sizeof(g->sq)); g->first = TTT_THEIRS; g->over = TTT_PLAYING; g->fresh = 1; g->stamp = ++standStamp;
}
static void tscrRefuse(bool on) { standRefuse = on; }             // from now on a move or a new game "cannot be sent"
static void tscrCallsReset() { standPlays = standNews = 0; standLastSq = -1; }
static bool tscrCalls(int plays, int news) { return standPlays == plays && standNews == news; }   // what the board asked part A for since the last reset
static bool tscrCanCount() { return true; }
#else
static TttGame* tscrFor(const char* id, bool make) { return tttFor(id, make); }
static int tscrTurn(const TttGame& g) { return tttTurn(g); }
static int tscrLine(const TttGame& g, int out[3]) { return tttLine(g, out); }
static int tscrWaiting() { return tttWaiting(); }
static void tscrTheirMove(const char* id, int q) {
  TttGame* g = tttFor(id, false);
  int taken = 0;
  if (g) for (int i = 0; i < 9; i++) if (g->sq[i] != TTT_NONE) taken++;
  tttArrive(id, tttMoveKind(taken, q), millis());
}
static void tscrTheirNew(const char* id) {
  TttGame* g = tttFor(id, false);
  tttArrive(id, g && tttTurn(*g) != TTT_NONE ? MK_TTT_AGAIN : MK_TTT_NEW, millis());
}
// The real part A refuses a move when the message cannot be queued (docs/tictactoe.md, "Limits"): a full outbox does it
static void tscrRefuse(bool on) { outboxN = on ? MAX_OUTBOX : 0; }
static void tscrCallsReset() {}
static bool tscrCalls(int, int) { return true; }                  // (the real functions keep no count: the checks go by the board itself)
static bool tscrCanCount() { return false; }
#endif

// ---------- helpers ----------
static const char* const TSCR_A = "BBBBBB";                       // the fake relay's two friends
static const char* const TSCR_B = "CCCCCC";
static void tscrDrain() { outboxN = 0; }                          // (the WiFi is cut: what the real part A queues would fill the five places in the outbox)
static void tscrCanPlay(int i, bool on = true) { friends[i].card = on ? 1 : friends[i].card; friends[i].games = on ? 1 : 0; }
static void tscrForget() { tttN = 0; memset(ttt, 0, sizeof(ttt)); }
// Menu > Friends with the fake relay's two friends, the first of them able to play; then the WiFi goes away
static void tscrBoot(float hour = 12) {
  vscrBoot(3, hour);
  tscrForget();
  friends[0].games = 0; friends[1].games = 0;
  tscrCanPlay(0);
  setPet(PK_KITTEN); petPal = 0; friends[0].pet = PK_DINO; friends[0].pal = 1;
  soundOn = true;
  vscrPage(0);
}
// A position, written straight into the game with that friend: nine letters, M for this toy's squares, T for the
// friend's, anything else empty. first: who moved first. Whether it is over is worked out from the squares.
static TttGame* tscrSet(const char* id, const char* squares, int first, bool fresh = false) {
  TttGame* g = tscrFor(id, true);
  if (!g) return nullptr;
  int taken = 0;
  for (int q = 0; q < 9; q++) { g->sq[q] = squares[q] == 'M' ? TTT_MINE : squares[q] == 'T' ? TTT_THEIRS : TTT_NONE; if (g->sq[q] != TTT_NONE) taken++; }
  g->first = (uint8_t)first;
  int l[3], who = tscrLine(*g, l);
  g->over = who == TTT_MINE ? TTT_WON : who == TTT_THEIRS ? TTT_LOST : taken == 9 ? TTT_DRAW : TTT_PLAYING;
  g->fresh = fresh ? 1 : 0;
  return g;
}
static std::string tscrBoard(const char* id) {                    // and read back the same way
  TttGame* g = tscrFor(id, false);
  std::string s = ".........";
  if (g) for (int q = 0; q < 9; q++) s[q] = g->sq[q] == TTT_MINE ? 'M' : g->sq[q] == TTT_THEIRS ? 'T' : '.';
  return s;
}
static bool tscrHas(int id) { for (int i = 0; i < targetN; i++) if (targets[i].id == id) return true; return false; }   // in the list the last picture left
static bool tscrOpen(int sel = 0) { vscrPage(sel); if (!friendsPick(FR_TTT)) return false; return ui == UI_TTT; }        // by the button on the friend's page
static bool tscrPick(int id) {                                    // taps the middle of something on the board's screen
  tttLayout();
  for (int i = 0; i < targetN; i++) if (targets[i].id == id) { tap(targets[i].x + targets[i].w / 2.0f, targets[i].y + targets[i].h / 2.0f); return true; }
  return false;
}
static void tscrSquare(int q) { tscrPick(TT_SQ + q); tscrDrain(); }

static void tscrStay(unsigned long ms) {                          // this long on the board, as if a finger kept coming back to it
  unsigned long end = sim::ms + ms;
  while (sim::ms < end && !halted) { run(100); if (ui == UI_TTT) uiUntil = millis() + TTT_IDLE_MS; }
}
// With TTT_ON 0 there is no board to check: every group but the one about TTT_ON says so and stops
static bool tscrOff() { if (TTT_ON) return false; CHECK(true, "(built with TTT_ON 0: nothing to look at here; the group about TTT_ON does the looking)"); return true; }
static int tscrCellX(int q) { return TTT_X + (q % 3) * TTT_CELL; }
static int tscrCellY(int q) { return TTT_Y + (q / 3) * TTT_CELL; }
static int tscrIn(Col c, int q) { return pixelsOf(c, tscrCellX(q), tscrCellY(q), tscrCellX(q) + TTT_CELL - 1, tscrCellY(q) + TTT_CELL - 1); }   // dots of a color in a square
static bool tscrRimIs(Col c, int q) {                              // the tile's rim, above the face and below it
  return pxAt(tscrCellX(q) + 22, tscrCellY(q) + 3) == px565(c) && pxAt(tscrCellX(q) + 22, tscrCellY(q) + 40) == px565(c) && pxAt(tscrCellX(q) + 3, tscrCellY(q) + 22) == px565(c);
}
static void tscrNoFx() { for (auto& f : fx) f.on = false; }
static int tscrFx(int kind) { int n = 0; for (auto& f : fx) if (f.on && f.kind == kind) n++; return n; }
// Dots that are not the background's and lie outside 90% of the radius (the rig's own rules look at targets and text only)
static int tscrOutside() {
  int n = 0;
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++)
    if (pxAt(x, y) != px565(TTT_BG) && hypotf(x - ROUND_MID, y - ROUND_MID) > ROUND_R * SAFE_CONTENT) n++;
  return n;
}
static uint32_t tscrBoxSum(int x0, int y0, int w, int h) { uint32_t s = 0; for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) s = s * 31 + cbuf[y * 240 + x]; return s; }
static int tscrTop(Col c, int x0, int x1, int y0 = 0, int y1 = 239) {   // the highest row with a dot of this color in a box (-1: none)
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (pxAt(x, y) == px565(c)) return y;
  return -1;
}

// ---------- the third picture button on a friend's page ----------
static void t_tscr_button() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(ui == UI_FRIENDS && friendN == 2, "a friend's page, two friends");
  drawNow();
  CHECK(tscrHas(FR_TTT), "a friend who can play: the little board is on its page");
  CHECK(targetN == 6 + (VISITS_ON ? 1 : 0) + (MEET_ON ? 1 : 0), "beside the two arrows, Mail, Send, OK, and yesterday's two picture buttons");
  CHECK(roundFaults(true).total() == 0, "by the round-screen rules: everything tapped at least 44 pixels, inside 90%, nothing overlapping, text inside 83%");
  CHECK(drew("Mail") && drew("Send") && drew("OK") && drew("Sam"), "Mail, Send, OK and the name stay");
  { const Target* m = friendsTargetT(FR_MAIL); const Target* sd = friendsTargetT(FR_SEND); const Target* a = friendsTargetT(FR_PREV); const Target* b = friendsTargetT(FR_NEXT);
    const Target* h = friendsTargetT(FR_HOUSE); const Target* mt = friendsTargetT(FR_MEET);
    CHECK(m && sd && a && b && m->x == 28 && m->y == 128 && m->w == 88 && sd->x == 124 && sd->y == 128 && a->x == 20 && a->y == 80 && b->x == 176, "Mail, Send and the arrows have not moved");
    if (VISITS_ON) CHECK(h && h->x == 52 && h->y == 36, "nor the house, top left");
    if (MEET_ON) CHECK(mt && mt->x == 144 && mt->y == 36, "nor the meeting place, top right");
    const Target* t = friendsTargetT(FR_TTT); const Target* ok = friendsTargetT(FR_OK);
    CHECK(t && ok && t->w == TARGET_MIN && t->h == TARGET_MIN && ok->w >= TARGET_MIN && ok->h >= TARGET_MIN, "the board button and OK: a fingertip's square each");
    CHECK(t && ok && m && t->y == ok->y && t->x + t->w <= ok->x && t->y >= m->y + m->h, "side by side in the bottom row, the board on the left, under Mail and Send");
    CHECK(t && pixelsOf(C_CREAM, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) > 500 && pixelsOf(C_HONEY, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) >= 120
            && pixelsOf(TTT_BLUE, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) >= 120, "a picture: a cream tile with nine little squares, some honey, some blue");
    int words = 0;
    for (auto& d : sim::texts) if (t && d.ix1 >= d.ix0 && d.ix1 >= t->x && d.ix0 < t->x + t->w && d.iy1 >= t->y && d.iy0 < t->y + t->h) words++;
    CHECK(words == 0, "and no word on it");
    CHECK(t && pixelsOf(C_ALERT, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) == 0, "no game yet: no dot on it");
    // the game with this friend is waiting for this toy's move: a dot, and the little board bobs
    tscrSet(TSCR_A, "M...T....", TTT_MINE); drawNow();
    CHECK(t && pixelsOf(C_ALERT, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) > 20 && roundFaults(true).total() == 0, "the game is waiting for this toy's move: a red dot on its corner");
    { std::set<int> tops; for (int i = 0; i < 20; i++) { run(40); tops.insert(tscrTop(C_HONEY, t->x, t->x + t->w - 1, t->y, t->y + t->h - 1)); }
      CHECK(tops.size() >= 2, "and the little board bobs"); }
    tscrSet(TSCR_A, "M...T...M", TTT_MINE); drawNow();
    CHECK(t && pixelsOf(C_ALERT, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) == 0, "the friend's move: no dot");
    { std::set<int> tops; for (int i = 0; i < 20; i++) { run(40); tops.insert(tscrTop(C_HONEY, t->x, t->x + t->w - 1, t->y, t->y + t->h - 1)); }
      CHECK(tops.size() == 1, "and it is still"); }
    tscrSet(TSCR_A, "MMMTT....", TTT_MINE); drawNow();
    CHECK(t && pixelsOf(C_ALERT, t->x, t->y, t->x + t->w - 1, t->y + t->h - 1) == 0, "the game is over: no dot");
    tscrForget(); }
  CHECK(pixelsOf(MAIL_BG, 100, 30, 140, 72) < 41 * 43 - 300, "their creature still stands at the top");
  // the other friend cannot play: its page is as it was
  vscrPage(1);
  CHECK(!tscrHas(FR_TTT), "a friend who cannot play: no board button on its page");
  { const Target* ok = friendsTargetT(FR_OK); CHECK(ok && ok->x == 90 && ok->y == 176 && ok->w == 60, "and OK is where it always was, as wide as it always was"); }
  CHECK(pixelsOf(C_HONEY, 74, 174, 117, 217) == 0 && pixelsOf(TTT_BLUE, 74, 174, 117, 217) == 0 && roundFaults(true).total() == 0, "nothing is drawn where the button would be");
  { unsigned long u = uiUntil; enterTtt(millis()); CHECK(ui == UI_FRIENDS && !tttOpen && uiUntil == u, "and its board cannot be gone to, whoever asks"); }
  // what "can play" needs: a card, and the card saying so
  friends[0].games = 0; vscrPage(0); CHECK(!tscrHas(FR_TTT), "a card that does not say it plays: no button");
  friends[0].games = 1; friends[0].card = 0; vscrPage(0); CHECK(!tscrHas(FR_TTT), "no card at all: no button");
  friends[0].card = 1; vscrPage(0); CHECK(tscrHas(FR_TTT), "(with both it is back)");
  { const char* url0 = relayUrl; relayUrl = ""; vscrPage(0);
    CHECK(targetN == 1 && !tscrHas(FR_TTT) && roundFaults(true).total() == 0, "no relay: only OK");
    enterTtt(millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "and no board");
    relayUrl = url0; }
  { int n0 = friendN; friendN = 0; friendsShow(UI_FRIENDS);
    CHECK(targetN == 1 && !tscrHas(FR_TTT) && roundFaults(true).total() == 0, "nobody in the list yet: only OK");
    enterTtt(millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "and no board");
    friendN = n0; }
  // names of every length, one friend or several, every button there or not: the page keeps to the rules
  { Friend keep0 = friends[0], keep1 = friends[1]; int bad = 0, frames = 0;
    struct N { const char* name; const char* pname; };
    for (N n : { N{ "Sam", "" }, N{ "Juniper", "Biscuit" }, N{ "Christopher Robi", "Biscuit Three" }, N{ "", "" }, N{ "WWWWWWWWWWWWWWWW", "WWWWWWWWWWWW" } })
      for (int many = 0; many < 2; many++) for (int card = 0; card < 2; card++) for (int games = 0; games < 2; games++) for (int meet = 0; meet < 2; meet++) for (int pet = 0; pet < PK_COUNT; pet++) {
        strlcpy(friends[0].name, n.name, sizeof(friends[0].name)); strlcpy(friends[0].pname, n.pname, sizeof(friends[0].pname));
        friends[0].pet = (uint8_t)pet; friends[0].card = (uint8_t)card; friends[0].games = (uint8_t)games; friends[1].card = 0; netMeetHere = meet;
        if ((frames / 3) % 2) tscrSet(TSCR_A, "M...T....", TTT_MINE); else tscrForget();      // (with the dot, and without)
        int n0 = friendN; if (!many) friendN = 1;
        vscrPage(0); frames++;
        if (roundFaults(true).total() || tscrHas(FR_TTT) != (card && games) || tscrHas(FR_HOUSE) != (card && VISITS_ON) || tscrHas(FR_MEET) != ((card || meet) && MEET_ON)) { bad++; printf("        (\"%s\", %d friends, card %d, games %d, meet %d)\n", n.name, many + 1, card, games, meet); }
        friendN = n0;
      }
    CHECK(bad == 0 && frames == 320, "320 pages (names of every length, one friend or several, every kind of creature, each button there or not): each button only when it should be, every page inside the rules");
    friends[0] = keep0; friends[1] = keep1; netMeetHere = 0; tscrForget(); }
  // what it does
  vscrPage(0);
  { int notes0 = sim::notes;
    friendsPick(FR_TTT);
    CHECK(ui == UI_TTT && tttOpen && strcmp(tttWith, TSCR_A) == 0 && friendSel == 0, "the board button: the board, with that friend, and part A is told it is open");
    CHECK(sim::notes == notes0 + 2, "with two notes"); }
  tscrPick(TT_BACK);
  CHECK(ui == UI_FRIENDS && !tttOpen && friendSel == 0, "the arrow there: back on that friend's page");
  tscrCanPlay(1); vscrPage(1);
  friendsPick(FR_TTT);
  CHECK(ui == UI_TTT && strcmp(tttWith, TSCR_B) == 0 && friendSel == 1, "from the other friend's page: the board with the other friend");
  tscrPick(TT_BACK);
  CHECK(ui == UI_FRIENDS && friendSel == 1, "and back to that one's page");
  key('g'); { bool wasGame = gameOn; ui = UI_FRIENDS; enterTtt(millis()); CHECK(wasGame && ui == UI_FRIENDS && !tttOpen, "not from the middle of the hop game"); } key('g');
  ui = UI_WORLD;
}

// ---------- the board: nine squares, and whose face is on each ----------
static void t_tscr_board() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board)");
  drawNow();
  CHECK(targetN == 11, "what can be tapped: nine squares, the way back, start over");
  { int squares = 0;
    for (int q = 0; q < 9; q++) for (int i = 0; i < targetN; i++) if (targets[i].id == TT_SQ + q && targets[i].w >= TARGET_MIN && targets[i].h >= TARGET_MIN
        && targets[i].x == tscrCellX(q) && targets[i].y == tscrCellY(q) && roundHolds(targets[i].x, targets[i].y, targets[i].w, targets[i].h, SAFE_CONTENT)) squares++;
    CHECK(squares == 9, "nine squares, three by three, each at least 44 pixels and inside 90% of the radius"); }
  CHECK(roundFaults(true).total() == 0 && tscrHas(TT_BACK) && tscrHas(TT_AGAIN), "the whole screen by the round-screen rules: nothing overlaps, the two buttons a fingertip each");
  CHECK(sim::texts.empty(), "and not a word on it");
  { int plain = 0; for (int q = 0; q < 9; q++) if (tscrIn(C_HONEY, q) == 0 && tscrIn(TTT_BLUE, q) == 0 && pxAt(tscrCellX(q) + 22, tscrCellY(q) + 22) != px565(TTT_BG)) plain++;
    CHECK(plain == 9, "no game yet: nine empty tiles"); }
  CHECK(tscrOutside() == 0, "nothing drawn outside 90% of the radius");
  // a position: its own squares show its own creature, the friend's show the friend's
  const Pal& mine = PALS[PK_KITTEN][0]; const Pal& theirs = PALS[PK_DINO][1];
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); tscrStay(400); drawNow();
  { int ok = 0;
    for (int q : { 0, 4 }) if (tscrRimIs(C_HONEY, q) && tscrIn(mine.a, q) > 60 && tscrIn(C_CREAM, q) > 30 && tscrIn(TTT_BLUE, q) == 0 && tscrIn(TTT_SKY, q) == 0) ok++;
    CHECK(ok == 2, "a square this toy took: its own creature's face, on a cream tile with a honey rim all round (the rim is over the creature, not under it)");
    ok = 0;
    for (int q : { 1, 8 }) if (tscrRimIs(TTT_BLUE, q) && tscrIn(theirs.a, q) > 60 && tscrIn(TTT_SKY, q) > 30 && tscrIn(C_HONEY, q) == 0 && tscrIn(mine.a, q) == 0) ok++;
    CHECK(ok == 2, "a square the friend took: the friend's creature's face (its kind, its colors), on a pale blue tile with a blue rim");
    ok = 0;
    for (int q : { 2, 3, 5, 6, 7 }) if (tscrIn(C_HONEY, q) == 0 && tscrIn(TTT_BLUE, q) == 0 && tscrIn(mine.a, q) == 0 && tscrIn(theirs.a, q) == 0) ok++;
    CHECK(ok == 5, "nothing of either creature hangs into the empty squares"); }
  CHECK(sim::texts.empty() && roundFaults(true).total() == 0 && tscrOutside() == 0, "still no word, still inside the rules, nothing outside 90%");
  CHECK(pixelsOf(mine.a, 0, 130, 53, 239) == 0 && pixelsOf(mine.a, 54, 166, 239, 239) == 0 && pixelsOf(theirs.a, 54, 166, 239, 239) == 0 && pixelsOf(theirs.a, 186, 130, 239, 239) == 0,
        "and nothing of them hangs out of the board or the two pieces beside it");
  // the friend's kind and colors come from the list, as it is now
  friends[0].pet = PK_SQUATCH; friends[0].pal = 2; drawNow();
  CHECK(tscrIn(PALS[PK_SQUATCH][2].a, 1) > 60 && tscrIn(theirs.a, 1) == 0, "the friend changes its kind and colors: so do its faces");
  setPet(PK_AXOLOTL); petPal = 1; drawNow();
  CHECK(tscrIn(PALS[PK_AXOLOTL][1].a, 0) > 60 && tscrIn(mine.a, 0) == 0, "and its own are its own, as they are now");
  // every kind against every kind: each face in its own window
  { int bad = 0, n = 0;
    for (int a = 0; a < PK_COUNT; a++) for (int b = 0; b < PK_COUNT; b++) for (int pal = 0; pal < PAL_COUNT; pal++) {
      setPet(a); petPal = (uint8_t)pal; friends[0].pet = (uint8_t)b; friends[0].pal = (uint8_t)((pal + 2) % PAL_COUNT);
      tscrSet(TSCR_A, n % 2 ? "MTMTMT.MT" : "T.M.TM.MT", TTT_MINE); tscrNoFx(); drawNow(); n++;
      const Pal& pm = PALS[a][pal]; const Pal& pt = PALS[b][(pal + 2) % PAL_COUNT];
      for (int q = 0; q < 9; q++) {
        int who = tscrFor(TSCR_A, false)->sq[q];
        if (who == TTT_MINE && (!tscrRimIs(C_HONEY, q) || tscrIn(pm.a, q) < 40)) bad++;
        if (who == TTT_THEIRS && (!tscrRimIs(TTT_BLUE, q) || tscrIn(pt.a, q) < 40)) bad++;
        if (who == TTT_NONE && (tscrIn(C_HONEY, q) || tscrIn(TTT_BLUE, q))) bad++;
      }
      if (tscrOutside() || roundFaults().total() || !sim::texts.empty()) bad++;
    }
    CHECK(bad == 0 && n == 80, "80 boards (every kind against every kind, in every color): each face in its own window with its rim whole, nothing outside 90%"); }
  // the same kind and colors on both sides: still told apart
  setPet(PK_KITTEN); petPal = 0; friends[0].pet = PK_KITTEN; friends[0].pal = 0;
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); drawNow();
  CHECK(tscrRimIs(C_HONEY, 0) && tscrRimIs(TTT_BLUE, 1) && tscrIn(C_CREAM, 0) > 30 && tscrIn(TTT_SKY, 0) == 0 && tscrIn(TTT_SKY, 1) > 30 && tscrIn(TTT_BLUE, 0) == 0 && tscrIn(C_HONEY, 1) == 0,
        "both creatures of one kind and color: its own on honey and cream, the friend's on blue and pale blue");
  CHECK(abs(tscrIn(mine.a, 0) - tscrIn(mine.a, 1)) < 60 && tscrIn(mine.a, 1) > 60, "(and it is the same face on both)");
  friends[0].pet = PK_DINO; friends[0].pal = 1;
  // whose move, without a word
  auto honeyLeft = [&]() { return pixelsOf(C_HONEY, 0, 60, 51, 160); };
  auto blueRight = [&]() { return pixelsOf(TTT_BLUE, 188, 60, 239, 160); };
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); tscrStay(300); drawNow();
  { int big = honeyLeft(), small = blueRight();
    CHECK(big > small + 80 && small > 60, "this toy's move: its own piece waits large on the left of the board, the friend's small on the right");
    std::set<int> mineTops, theirTops; int dots = 0;
    for (int i = 0; i < 30; i++) { run(40); mineTops.insert(tscrTop(C_HONEY, 0, 51)); theirTops.insert(tscrTop(TTT_BLUE, 188, 239)); dots += pixelsOf(C_CREAM, 190, 70, 225, 96); }
    CHECK(mineTops.size() >= 3 && theirTops.size() == 1, "its own bounces, the friend's is still");
    CHECK(dots == 0, "and nobody is thinking"); }
  tscrSet(TSCR_A, "MT..M.M.T", TTT_MINE); tscrStay(300); drawNow();
  { int small = honeyLeft(), big = blueRight();
    CHECK(big > small + 80 && small > 60, "the friend's move: the friend's piece is the large one, its own small");
    std::set<int> mineTops, theirTops, dots;
    for (int i = 0; i < 50; i++) { run(40); mineTops.insert(tscrTop(C_HONEY, 0, 51)); theirTops.insert(tscrTop(TTT_BLUE, 188, 239)); dots.insert(pixelsOf(C_CREAM, 190, 70, 225, 96)); }
    CHECK(mineTops.size() == 1 && theirTops.size() == 1, "both wait still");
    CHECK(dots.size() >= 3, "and over the friend's piece three dots light one after another: it is thinking");
    CHECK(tscrOutside() == 0 && roundFaults().total() == 0, "(inside 90% with the dots too)"); }
  tscrForget(); tscrStay(300); drawNow();
  { std::set<int> mineTops; for (int i = 0; i < 30; i++) { run(40); mineTops.insert(tscrTop(C_HONEY, 0, 51)); }
    CHECK(honeyLeft() > blueRight() + 80 && mineTops.size() >= 3, "no game: its own piece bounces (a tap starts one)");
    std::set<uint32_t> glints; for (int i = 0; i < 40; i++) { run(60); glints.insert(tscrBoxSum(TTT_X, TTT_Y, 3 * TTT_CELL, 3 * TTT_CELL)); }
    CHECK(glints.size() >= 5, "and a glint runs over the empty squares: the board asks to be tapped"); }
  leaveTtt(millis());
}

// ---------- what each tap does ----------
static void t_tscr_taps() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board, no game yet)");
  // no game yet: the first tap on a square starts one and plays there
  tscrCallsReset(); int notes0 = sim::notes;
  tscrSquare(4);
  CHECK(tscrBoard(TSCR_A) == "....M....", "no game yet, a tap on the middle square: a new game, and that square is its own");
  CHECK(tscrCalls(1, 1), "(one new game asked for, then one move)");
  { TttGame* g = tscrFor(TSCR_A, false); CHECK(g && g->first == TTT_MINE && g->over == TTT_PLAYING && tscrTurn(*g) == TTT_THEIRS, "this toy went first, and now it is the friend's move"); }
  CHECK(tttPopAt != 0 && tttPopSq == 4 && sim::notes == notes0 + 2, "the face pops in, with a small sound");
  run(500); CHECK(tttPopAt == 0, "(and the pop is over in a third of a second)");
  // not this toy's move: "not yet", and no more
  tscrCallsReset(); notes0 = sim::notes;
  { std::string was = tscrBoard(TSCR_A);
    touchAt(tscrCellX(0) + 22, tscrCellY(0) + 22); run(70); lift(); run(40);
    CHECK(tttNoAt != 0, "the friend's move, a tap on an empty square: the board shakes its head");
    std::set<int> lefts;
    for (int i = 0; i < 12; i++) { run(33); int x = 60; while (x < 160 && pxAt(x, tscrCellY(4) + 22) != px565(C_HONEY)) x++; lefts.insert(x); }
    CHECK(lefts.size() >= 2, "(seen: the tiles move a little from side to side)");
    run(400); drawNow();
    { int x = 60; while (x < 160 && pxAt(x, tscrCellY(4) + 22) != px565(C_HONEY)) x++; CHECK(x == tscrCellX(4) + 2 && tttNoAt == 0, "and are back where they were"); }
    CHECK(tscrBoard(TSCR_A) == was && tscrCalls(0, 0) && sim::notes == notes0 && ui == UI_TTT, "and no more: no move, nothing asked of part A, no sound");
    tscrSquare(4);
    CHECK(tscrBoard(TSCR_A) == was && tscrCalls(0, 0) && tttNoAt != 0, "a tap on a taken square then: the same");
    run(500); }
  // the friend's move comes in while the board is open
  notes0 = sim::notes;
  tscrTheirMove(TSCR_A, 0); run(100);
  CHECK(tscrBoard(TSCR_A) == "T...M....", "(the friend takes the top left square)");
  CHECK(tttPopAt != 0 && tttPopSq == 0 && sim::notes == notes0 + 2, "its face pops in there, with a small sound of its own");
  { TttGame* g = tscrFor(TSCR_A, false); CHECK(g && g->fresh == 0, "and the game counts as looked at"); }
  run(500);
  // this toy's move
  tscrCallsReset(); notes0 = sim::notes;
  tscrSquare(0);
  CHECK(tscrBoard(TSCR_A) == "T...M...." && tscrCalls(0, 0) && sim::notes == notes0 && tttNoAt == 0 && tttPopAt == 0, "its move, a tap on a taken square: nothing at all");
  { touchAt(tscrCellX(8) + 22, tscrCellY(8) + 22); run(70); lift(); run(40); tscrDrain();
    CHECK(tscrBoard(TSCR_A) == "T...M...M" && tscrCalls(1, 0), "its move, a tap on an empty square: one move asked for, and made");
    CHECK(tttPopAt != 0 && tttPopSq == 8 && sim::notes == notes0 + 2, "the face pops in, with the small sound");
    drawNow(); int small = tscrIn(PALS[PK_KITTEN][0].a, 8);
    run(500); drawNow(); int full = tscrIn(PALS[PK_KITTEN][0].a, 8);
    CHECK(small > 0 && small < full - 20, "(seen: it starts small and grows)"); }
  // part A says no (the message could not be queued): nothing changes
  tscrTheirMove(TSCR_A, 2); run(600);
  CHECK(tscrBoard(TSCR_A) == "T.T.M...M", "(the friend moves again)");
  tscrCallsReset(); notes0 = sim::notes;
  tscrRefuse(true);
  tscrPick(TT_SQ + 1);
  if (tscrBoard(TSCR_A) == "T.T.M...M") {
    CHECK(tscrCalls(1, 0) && tttPopAt == 0 && tttPopSq == -1 && sim::notes == notes0 && ui == UI_TTT, "a move that part A refuses: asked for once, and nothing changes: no face, no pop, no sound");
  } else {
    CHECK(!tscrCanCount(), "(this part A could not be made to refuse a move here: the check of a refused move was not made)");
    printf("        (note: a refused move could not be staged; see tscrRefuse)\n");
  }
  tscrRefuse(false); tscrDrain();
  // beside everything, and across everything
  { std::string was = tscrBoard(TSCR_A); tscrCallsReset();
    tap(33, 112); tap(206, 112); tap(120, 20); tap(20, 60); tap(225, 150);
    CHECK(tscrBoard(TSCR_A) == was && tscrCalls(0, 0) && ui == UI_TTT, "taps on the pieces beside the board and on the dark round it: nothing");
    swipe(tscrCellX(3) + 10, tscrCellY(3) + 22, tscrCellX(5) + 30, tscrCellY(5) + 22, 200);
    CHECK(tscrBoard(TSCR_A) == was && tscrCalls(0, 0) && ui == UI_TTT && !ball.on, "a finger that slides across the squares has made no move (and thrown no ball at home)");
    swipe(120, 150, 120, 60, 200);
    CHECK(tscrBoard(TSCR_A) == was && ui == UI_TTT, "a swipe up: nothing (no status card over the board)"); }
  // a tap in the gap between the board and the buttons goes to the nearer
  { tscrCallsReset(); tap(tscrCellX(7) + 22, TTT_Y + 3 * TTT_CELL + 1);
    CHECK(tscrBoard(TSCR_A) == "T.T.M..MM" && ui == UI_TTT, "a tap just under the bottom row is that row's square"); tscrDrain(); }
  // the last game is over: the first tap on a square starts a new one and plays there
  tscrPick(TT_BACK); tscrSet(TSCR_A, "MMMTT....", TTT_MINE); friendsPick(FR_TTT); tscrStay(300);
  CHECK(ui == UI_TTT && tttEndAt == 0, "(the board, opened on a finished game that was seen before)");
  tscrCallsReset();
  tscrSquare(5);
  CHECK(tscrBoard(TSCR_A) == ".....M..." && tscrCalls(1, 1), "a finished game, a tap on a square: a new game, and that square is its first move");
  // no game, and part A cannot send a new one
  tscrForget(); tscrStay(300);
  tscrCallsReset(); tscrRefuse(true);
  tscrPick(TT_SQ + 3);
  if (tscrBoard(TSCR_A) == ".........") CHECK(tscrCalls(0, 1) && tttNoAt != 0 && tttPopAt == 0, "a new game that part A refuses: no move is asked for after it, and the board shakes its head");
  else CHECK(!tscrCanCount(), "(this part A could not be made to refuse a new game here)");
  tscrRefuse(false); tscrDrain();
  leaveTtt(millis());
}

// ---------- start over ----------
static void t_tscr_again() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board, no game yet)");
  drawNow();
  const int ax = 130, ay = 170;                              // the button's box
  auto red = [&]() { drawNow(); return pixelsOf(C_ALERT, ax, ay, ax + 43, ay + 43); };
  CHECK(red() == 0 && pixelsOf(C_CREAM, ax, ay, ax + 43, ay + 43) > 500 && pixelsOf(C_INK, ax, ay, ax + 43, ay + 43) > 80, "start over: a cream button with a dark arrow going round");
  // no game: one tap is enough
  tscrCallsReset();
  tscrPick(TT_AGAIN); tscrDrain();
  { TttGame* g = tscrFor(TSCR_A, false);
    CHECK(tscrCalls(0, 1) && g && g->first == TTT_MINE && tscrBoard(TSCR_A) == "........." && tscrTurn(*g) == TTT_MINE, "no game yet: one tap, one new game, and it is this toy's move");
    CHECK(tttArmAt == 0 && red() == 0, "(nothing was asked first)"); }
  // a game is going: the first tap only asks
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); tscrStay(300);
  tscrCallsReset(); int notes0 = sim::notes;
  tscrPick(TT_AGAIN);
  CHECK(tscrCalls(0, 0) && tscrBoard(TSCR_A) == "MT..M...T" && tttArmAt != 0, "a game is going: the first tap starts nothing over");
  CHECK(red() > 400 && roundFaults(true).total() == 0 && tscrOutside() == 0, "the button turns red (and stays inside the rules)");
  CHECK(sim::notes == notes0 + 1, "with one low note");
  { int whiteA = pixelsOf(C_WHITE, ax, ay, ax + 43, ay + 43); run(1500); drawNow(); int whiteB = pixelsOf(C_WHITE, ax, ay, ax + 43, ay + 43);
    CHECK(whiteB < whiteA - 40, "and its ring runs out"); }
  tscrPick(TT_AGAIN); tscrDrain();
  CHECK(tscrCalls(0, 1) && tscrBoard(TSCR_A) == "........." && tttArmAt == 0, "the second tap within three seconds: the game starts over");
  CHECK(red() == 0, "and the button is its plain self again");
  // the second tap comes too late
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); tscrStay(300);
  tscrCallsReset();
  tscrPick(TT_AGAIN); run(2400);
  CHECK(tttArmAt != 0 && red() > 400, "(asked again; after two and a half seconds it is still waiting)");
  run(700);
  CHECK(tttArmAt == 0 && red() == 0, "three seconds without the second tap: it stops waiting");
  tscrPick(TT_AGAIN);
  CHECK(tscrCalls(0, 0) && tscrBoard(TSCR_A) == "MT..M...T" && tttArmAt != 0, "a tap after that only asks again: the game is not wiped");
  // a tap anywhere else puts the question away
  tap(120, 20);
  CHECK(tttArmAt == 0 && tscrCalls(0, 0), "a tap beside everything: it stops waiting");
  tscrPick(TT_AGAIN); tscrSquare(2);
  CHECK(tttArmAt == 0 && tscrCalls(1, 0) && tscrBoard(TSCR_A) == "MTM.M...T", "a tap on a square while it waits: the move is made, and it stops waiting");
  tscrPick(TT_AGAIN);
  CHECK(tscrCalls(1, 0) && tttArmAt != 0, "so the next tap on it asks afresh");
  run(3200);
  // the friend's move: still a game going
  CHECK(tscrTurn(*tscrFor(TSCR_A, false)) == TTT_THEIRS, "(the friend's move now)");
  tscrCallsReset();
  tscrPick(TT_AGAIN);
  CHECK(tscrCalls(0, 0) && tttArmAt != 0, "while the friend is thinking it asks first too");
  run(3200);
  // the game is over: one tap
  tscrSet(TSCR_A, "MMMTT....", TTT_MINE); tscrStay(300);
  tscrCallsReset();
  tscrPick(TT_AGAIN); tscrDrain();
  CHECK(tscrCalls(0, 1) && tscrBoard(TSCR_A) == "........." && tttArmAt == 0, "a finished game: one tap starts the next");
  // part A cannot send it
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); tscrStay(300);
  tscrCallsReset(); tscrPick(TT_AGAIN);
  tscrRefuse(true); tscrPick(TT_AGAIN);
  if (tscrBoard(TSCR_A) == "MT..M...T") CHECK(tscrCalls(0, 1) && tttNoAt != 0 && tttArmAt == 0, "a new game that part A refuses: the board stays as it is and shakes its head");
  else CHECK(!tscrCanCount(), "(this part A could not be made to refuse a new game here)");
  tscrRefuse(false); tscrDrain();
  // left while it waits: not waiting when it comes back
  run(600); tscrPick(TT_AGAIN); CHECK(tttArmAt != 0, "(asked)");
  tscrPick(TT_BACK); CHECK(ui == UI_FRIENDS && tttArmAt == 0, "leaving while it waits: the question is gone");
  friendsPick(FR_TTT); tscrCallsReset(); tscrPick(TT_AGAIN);
  CHECK(tscrCalls(0, 0) && tttArmAt != 0 && tscrBoard(TSCR_A) == "MT..M...T", "back on the board, a tap on it asks first, as ever");
  leaveTtt(millis());
}

// ---------- the end of a game ----------
static void t_tscr_end() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board)");
  const Col skin = { 255, 206, 150 };
  auto boxes = [&](int q, int frames) { std::set<uint32_t> s; for (int i = 0; i < frames; i++) { run(40); s.insert(tscrBoxSum(tscrCellX(q), tscrCellY(q) - 6, TTT_CELL, TTT_CELL)); } return (int)s.size(); };
  // a win
  tscrSet(TSCR_A, "MT.TM....", TTT_MINE); tscrStay(300);
  int notes0 = sim::notes;
  tscrSquare(8); run(60);
  { TttGame* g = tscrFor(TSCR_A, false); CHECK(g && g->over == TTT_WON && tscrBoard(TSCR_A) == "MT.TM...M", "three of its own in a row: won"); }
  CHECK(tttEndAt != 0 && sim::notes == notes0 + 2 + 4, "the happy tune, after the move's own sound");
  CHECK(tscrFx(FX_CONFETTI) >= 10 && tscrFx(FX_HEART) >= 3, "confetti and hearts");
  tscrNoFx();                                                // (so that what moves in a square from here on is its face)
  { int a = boxes(0, 10), b = boxes(4, 10), c = boxes(8, 10), other = boxes(1, 10);
    CHECK(a >= 5 && b >= 5 && c >= 5, "the three faces hop");
    CHECK(other <= a - 3, "(the others do not)"); }
  run(2600); tscrNoFx(); drawNow();
  CHECK(pixelsOf(C_BERRY, tscrCellX(4) - 8, tscrCellY(4) - 8, tscrCellX(4) + 7, tscrCellY(4) + 7) > 20 && pixelsOf(C_BERRY, tscrCellX(8) - 8, tscrCellY(8) - 8, tscrCellX(8) + 7, tscrCellY(8) + 7) > 20,
        "a line runs through the three, from window to window");
  CHECK(pixelsOf(C_BERRY, tscrCellX(2), tscrCellY(2), tscrCellX(2) + 43, tscrCellY(2) + 43) == 0 && pixelsOf(C_BERRY, tscrCellX(6), tscrCellY(6), tscrCellX(6) + 43, tscrCellY(6) + 43) == 0, "and through nothing else");
  CHECK(tscrRimIs(C_HONEY, 0) && tscrRimIs(C_HONEY, 4) && tscrRimIs(C_HONEY, 8) && tscrIn(PALS[PK_KITTEN][0].a, 4) > 60, "behind the faces, not across them");
  CHECK(pixelsOf(C_HONEY, 20, 78, 46, 94) > 30, "the one who won wears a little crown");
  CHECK(roundFaults(true).total() == 0 && tscrOutside() == 0 && sim::texts.empty(), "inside the rules, nothing outside 90%, no word");
  { int a = boxes(0, 10), c = boxes(8, 10); CHECK(a <= 3 && c <= 3, "after a few seconds the hopping stops: the finished board rests"); }
  // it stays until somebody starts a new game
  { std::string was = tscrBoard(TSCR_A); tscrStay(20000);
    CHECK(ui == UI_TTT && tscrBoard(TSCR_A) == was && tscrFor(TSCR_A, false)->over == TTT_WON, "twenty seconds on: the finished board is still there"); }
  // a tap straight after the end starts nothing
  tscrSet(TSCR_A, "MT.TM....", TTT_MINE); tscrStay(300);
  tscrSquare(8); tscrCallsReset();
  tscrSquare(2); tscrSquare(8);
  CHECK(tscrCalls(0, 0) && tscrBoard(TSCR_A) == "MT.TM...M", "taps on squares in the first second and a half after the end: nothing (the board is not wiped before it was seen)");
  run(1300);
  tscrSquare(2);
  CHECK(tscrCalls(1, 1) && tscrBoard(TSCR_A) == "..M......" && tttEndAt == 0, "after that a tap on a square starts the next game and plays there");
  // a loss
  tscrSet(TSCR_A, "TT.MM.M..", TTT_MINE); tscrStay(300); tscrNoFx();
  notes0 = sim::notes;
  tscrTheirMove(TSCR_A, 2); run(100);
  { TttGame* g = tscrFor(TSCR_A, false); CHECK(g && g->over == TTT_LOST, "three of the friend's in a row: lost"); }
  CHECK(tttEndAt != 0 && sim::notes == notes0 + 2 + 2, "a small sigh, two soft notes, after the sound of the friend's move");
  CHECK(tscrFx(FX_HEART) >= 1 && tscrFx(FX_CONFETTI) == 0, "a heart for the one who lost, and no confetti for anybody");
  run(300); drawNow();
  CHECK(pixelsOf(skin, 10, 64, 60, 104) > 20, "a pat on the back: a hand over its own piece");
  CHECK(pixelsOf(C_ALERT, 0, 0, 239, 239) == 0, "nothing red, nothing crossed out");
  tscrNoFx();
  { int a = boxes(0, 10), b = boxes(1, 10), c = boxes(2, 10); CHECK(a >= 5 && b >= 5 && c >= 5, "the friend's three hop"); }
  run(2600); tscrNoFx(); drawNow();
  CHECK(pixelsOf(skin, 10, 64, 60, 104) == 0, "(the hand is gone after two pats)");
  CHECK(pixelsOf(C_BERRY, tscrCellX(1) - 8, tscrCellY(1) + 14, tscrCellX(1) + 7, tscrCellY(1) + 29) > 20 && pixelsOf(C_BERRY, tscrCellX(3), tscrCellY(3), 185, 165) == 0, "the line runs through the friend's three, and only there");
  CHECK(roundFaults(true).total() == 0 && tscrOutside() == 0 && sim::texts.empty(), "inside the rules, nothing outside 90%, no word");
  // a draw
  tscrSet(TSCR_A, "MTMMTTTM.", TTT_MINE); tscrStay(300); tscrNoFx();
  notes0 = sim::notes;
  tscrSquare(8); run(60);
  { TttGame* g = tscrFor(TSCR_A, false); CHECK(g && g->over == TTT_DRAW, "nine squares and no three in a row: a draw"); }
  CHECK(tttEndAt != 0 && sim::notes == notes0 + 2 + 3 && tscrFx(FX_STAR) >= 4 && tscrFx(FX_CONFETTI) == 0, "a shrug: three notes, and a few stars for both");
  { std::set<int> mineTops, theirTops; for (int i = 0; i < 30; i++) { run(40); mineTops.insert(tscrTop(C_HONEY, 0, 51)); theirTops.insert(tscrTop(TTT_BLUE, 188, 239)); }
    CHECK(mineTops.size() >= 2 && theirTops.size() >= 2, "the two pieces beside the board go up and down against each other"); }
  run(2600); tscrNoFx(); drawNow();
  CHECK(pixelsOf(C_BERRY, TTT_X - 4, TTT_Y - 4, 189, 169) == 0, "no line");
  CHECK(roundFaults(true).total() == 0 && tscrOutside() == 0, "inside the rules, nothing outside 90%");
  // opened on a game that ended while nobody was looking: the show is given then; one that was seen is only shown
  tscrPick(TT_BACK);
  tscrSet(TSCR_A, "TTTMM.M..", TTT_MINE, true);
  notes0 = sim::notes;
  friendsPick(FR_TTT); run(100);
  CHECK(ui == UI_TTT && tttEndAt != 0 && sim::notes == notes0 + 2 + 2 && tscrFor(TSCR_A, false)->fresh == 0, "opened on a game the friend won meanwhile: the sigh and the pat are given now");
  tscrPick(TT_BACK); notes0 = sim::notes;
  friendsPick(FR_TTT); run(100); tscrNoFx(); drawNow();
  CHECK(ui == UI_TTT && tttEndAt == 0 && sim::notes == notes0 + 2, "opened on it again: the board as it ended, and no second show");
  CHECK(pixelsOf(C_BERRY, tscrCellX(1) - 8, tscrCellY(1) + 14, tscrCellX(1) + 7, tscrCellY(1) + 29) > 20, "(with its line)");
  // the friend starts the next game while the finished one is showing
  tscrTheirNew(TSCR_A); run(200); drawNow();
  CHECK(tscrBoard(TSCR_A) == "........." && tttEndAt == 0 && pixelsOf(C_BERRY, TTT_X - 4, TTT_Y - 4, 189, 169) == 0, "the friend starts a new game: the board is empty again");
  CHECK(tscrTurn(*tscrFor(TSCR_A, false)) == TTT_THEIRS && pixelsOf(TTT_BLUE, 188, 60, 239, 160) > pixelsOf(C_HONEY, 0, 60, 51, 160) + 80, "and it is the friend who is thinking");
  leaveTtt(millis());
}

// ---------- every way out ----------
static void t_tscr_ways_out() {
  tscrBoot();
  if (tscrOff()) return;
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE);
  auto kept = [&]() { return tscrBoard(TSCR_A) == "MT..M...T"; };
  // from the friend's page
  CHECK(tscrOpen(0) && tttOpen, "(the board, from the friend's page)");
  tscrPick(TT_BACK);
  CHECK(ui == UI_FRIENDS && !tttOpen && friendSel == 0, "the arrow: back on the friend's page, and part A is told the board is shut");
  friendsPick(FR_TTT);
  swipe(60, 120, 180, 120, 200); CHECK(ui == UI_TTT && tttOpen && !ball.on, "a sideways swipe: still there");
  swipe(120, 80, 120, 170, 200);
  CHECK(ui == UI_FRIENDS && !tttOpen, "a swipe down: back on the friend's page");
  friendsPick(FR_TTT); CHECK(ui == UI_TTT && tttOpen, "(there again)");
  pwrPress(150);
  CHECK(ui == UI_FRIENDS && !tttOpen, "the PWR button: back on the friend's page");
  friendsPick(FR_TTT);
  holdAt(30, 120, 1100);
  CHECK(ui == UI_MENU && !tttOpen, "a long hold: the menu, and the board is shut");
  // each way out asked outright, and looked at before another picture is drawn (a picture of the world would shut
  // a board left open, and hide a way out that forgot to)
  vscrPage(0); friendsPick(FR_TTT); CHECK(ui == UI_TTT && tttOpen, "(there again)");
  leaveTtt(millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "leaveTtt itself shuts the board, there and then");
  friendsPick(FR_TTT); tttTap(88, 192, millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "so does the arrow,");
  friendsPick(FR_TTT); pwrTap(millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "the PWR button,");
  friendsPick(FR_TTT); onSwipe(0, 80, 200, millis()); CHECK(ui == UI_FRIENDS && !tttOpen, "a swipe down,");
  friendsPick(FR_TTT); onLongPress(millis()); CHECK(ui == UI_MENU && !tttOpen, "and a long hold");
  vscrPage(0); friendsPick(FR_TTT); CHECK(ui == UI_TTT && tttOpen, "(there again)");
  uiUntil = millis() - 1; leaveTtt(millis()); CHECK(ui == UI_WORLD && !tttOpen, "and its time being up");
  ui = UI_WORLD; run(200);
  // from the world's picture
  { TttGame* g = tscrFor(TSCR_A, false); g->fresh = 1; }
  parkPet(100); run(600);
  CHECK(tttSignShown(), "(the game is waiting: the picture is in the world)");
  tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui == UI_TTT && tttOpen && !tttFromPage, "(the board, from the world)");
  tscrPick(TT_BACK);
  CHECK(ui == UI_WORLD && !tttOpen, "the arrow: home to the world");
  for (int way = 0; way < 2; way++) {
    friendSel = 0; ui = UI_WORLD; enterTtt(millis()); run(200);
    CHECK(ui == UI_TTT && tttOpen, "(there again, from the world)");
    if (way == 0) swipe(120, 80, 120, 170, 200); else pwrPress(150);
    CHECK(ui == UI_WORLD && !tttOpen, way == 0 ? "a swipe down: home" : "the PWR button: home (and not the menu)");
  }
  // another screen put over it by a serial key: the board is shut all the same
  friendSel = 0; ui = UI_WORLD; enterTtt(millis()); run(200);
  key('i'); run(100);
  CHECK(ui == UI_STATUS && !tttOpen, "another screen put over the board by a key: part A is told it is shut");
  ui = UI_WORLD; run(100);
  leaveTtt(millis()); CHECK(ui == UI_WORLD && !tttOpen, "leaving when it has left changes nothing");
  CHECK(kept(), "the game is as it was after all of that");
  // the friend goes from the list
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  tscrCanPlay(1);
  CHECK(tscrOpen(0), "(there again)");
  { int notes0 = sim::notes;
    Friend gone = friends[0]; friends[0] = friends[1]; friendN = 1; friendSel = 0; run(100);
    CHECK(ui == UI_WORLD && !tttOpen && sim::notes == notes0, "the friend leaves the list: home, quietly");
    CHECK(tscrFor(TSCR_B, false) == nullptr && kept(), "and nothing was played with the friend now selected");
    friends[1] = friends[0]; friends[0] = gone; friendN = 2; }
  // still in the list, at another place in it
  CHECK(tscrOpen(0), "(there again)");
  { Friend a = friends[0]; friends[0] = friends[1]; friends[1] = a; friendSel = 0; run(300);
    CHECK(ui == UI_TTT && tttOpen && friendSel == 1 && strcmp(friends[friendSel].id, TSCR_A) == 0, "the list comes back in another order: still the same friend's board, and the selection follows it");
    tscrSquare(2);
    CHECK(tscrBoard(TSCR_A) == "MTM.M...T" && tscrFor(TSCR_B, false) == nullptr, "a move then goes into that friend's game, not the other's");
    tscrPick(TT_BACK);
    CHECK(ui == UI_FRIENDS && friendSel == 1, "and the way back leads to that friend's page");
    a = friends[0]; friends[0] = friends[1]; friends[1] = a; friendSel = 0; }
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE);
  // the friend can no longer play
  CHECK(tscrOpen(0), "(there again)");
  friends[0].games = 0; run(100);
  CHECK(ui == UI_WORLD && !tttOpen, "the friend's card no longer says it plays: home");
  friends[0].games = 1;
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  { int n0 = friendN; friendN = 0; run(100);
    CHECK(ui == UI_WORLD && !tttOpen, "the list is emptied: home");
    friendN = n0; }
  // a picture asked for with nobody to play with: blank, and nothing is read past the list
  { ui = UI_TTT; tttWith[0] = 0; canvas.fillScreen(0x1234); drawTtt(millis());
    CHECK(pixelsOf(TTT_BG, 0, 0, 239, 239) == 240 * 240, "a picture of the board with no friend: only the dark");
    ui = UI_WORLD; tttOpen = false; }
  // and for real: the WiFi comes back, the list is fetched again, and (as the fake relay sends no cards) the friend can no longer play
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  sim::wifiInRange = true; friendNextAt = millis(); friendFails = 0;
  { bool home = false; for (int i = 0; i < 900 && !home; i++) { run(100); if (ui == UI_TTT) uiUntil = millis() + TTT_IDLE_MS; else home = true; }
    CHECK(home && ui == UI_WORLD && !tttOpen && !friends[0].card, "the list is refreshed from a relay that sends no card for the friend: home, and the board is shut"); }
  CHECK(kept(), "the game is still kept");
}

// ---------- left alone ----------
static void t_tscr_alone() {
  tscrBoot();
  if (tscrOff()) return;
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE);
  CHECK(tscrOpen(0), "(the board, from the friend's page)");
  run(170000UL);
  CHECK(ui == UI_TTT && tttOpen, "two minutes fifty alone: still there");
  run(11000UL);
  CHECK(ui == UI_WORLD && !tttOpen, "three minutes without a touch: it goes home by itself, all the way to the world, and the board is shut");
  CHECK(tscrBoard(TSCR_A) == "MT..M...T", "the game is kept");
  // a touch starts the three minutes again
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  run(170000UL); tap(120, 20);
  run(170000UL); CHECK(ui == UI_TTT, "a tap that does nothing else starts the three minutes again");
  swipe(60, 120, 180, 120, 200);
  run(170000UL); CHECK(ui == UI_TTT, "so does a swipe that does nothing else");
  tscrSquare(2);
  run(170000UL); CHECK(ui == UI_TTT, "and a move");
  run(11000UL); CHECK(ui == UI_WORLD && !tttOpen, "then three minutes alone: home");
  // twenty minutes whatever happens
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  { unsigned long t0 = millis();
    tscrStay(19UL * 60000UL + 30000UL);
    CHECK(ui == UI_TTT && tttOpen, "nineteen and a half minutes with the three-minute clock held back all the while: still there");
    tscrStay(40000UL);
    CHECK(ui == UI_WORLD && !tttOpen && millis() - t0 < 21UL * 60000UL, "twenty minutes: home whatever happens"); }
  // nothing at home happens meanwhile: no nap, no hide and seek, no bed
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  noNaps = false; hideState = 1; hideUntil = millis() + 90000UL; hideX = 100; hideY = 150;
  { long sent0 = sentAll(); int dim = 0; float x0 = pet.x;
    for (int i = 0; i < 300; i++) { run(100); if (i > 50 && sim::backlight < 500) dim++; }
    CHECK(ui == UI_TTT && dim == 0 && sentAll() - sent0 > 200, "half a minute on the board without a touch: the screen has not dimmed, and pictures go on at the full rate");
    CHECK(!hideState, "hide and seek at home is called off");
    CHECK(!napWanted(millis() + 3600000UL) && !napping, "no nap is wanted there, however long it has been");
    CHECK(pet.x == x0 && pet.mode == P_IDLE, "at home nothing moves meanwhile");
    CHECK(!onCreature(pet.x, petMidY(), 40), "and there is no creature on this screen for the petting code to find"); }
  noNaps = true;
  // a wave that comes in while the board is open waits until it is home
  { WaveMsg& w = inbox[inboxN++]; memset(&w, 0, sizeof(w)); strlcpy(w.who, TSCR_A, sizeof(w.who)); w.kind = MK_WAVE; nextWaveShowAt = millis(); }
  showLabelFor("Hello there", 4000);
  tscrStay(3000); drawNow();
  CHECK(ui == UI_TTT && inboxN == 1 && waveT < 0, "a wave that came in waits");
  CHECK(sim::texts.empty(), "and no label is drawn over the board");
  leaveTtt(millis());
}

// ---------- bedtime, the battery, an update ----------
static void t_tscr_must() {
  sim::usbPower = false; sim::batV = 3.9f;
  tscrBoot(22.5f);
  if (tscrOff()) return;
  run(20000);
  CHECK(isBedtime() && batSeenOk && !charging, "(past bedtime, on a healthy battery)");
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "the board, late at night");
  { int asleepSeen = 0, dim = 0, left = 0;
    for (int i = 0; i < 200; i++) { awakeUntil = millis() + 600000UL; run(100); uiUntil = millis() + TTT_IDLE_MS; if (ui != UI_TTT) left++; if (petAsleep()) asleepSeen++; if (i > 50 && sim::backlight < 500) dim++; }
    CHECK(asleepSeen == 0 && dim == 0 && left == 0, "kept up by a touch, 20 seconds: still there, it has not gone to bed and the screen has not dimmed"); }
  awakeUntil = 0; uiUntil = millis() + TTT_IDLE_MS - 30000UL; run(600);
  CHECK(ui == UI_WORLD && !tttOpen, "past bedtime and not touched for half a minute: it goes home (and to bed there)");
  // an update that has been told to go in now
  setHour(12); run(3000); awakeUntil = 0;
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(the board, by day)");
  { uint8_t s0 = otaState; bool n0 = otaInstallNow; otaState = 1; otaInstallNow = true;
    updateTtt(0.033f, millis());
    CHECK(ui == UI_WORLD && !tttOpen, "an update that has been told to go in now: it goes home first");
    otaState = s0; otaInstallNow = n0; }
  // the battery
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  CHECK(tscrOpen(0), "(there again)");
  sim::batV = 3.26f; tscrStay(8000);
  CHECK(lowBatSince != 0 && ui == UI_WORLD && !tttOpen && !halted, "the battery sinks to where the toy starts counting down to switching off: it goes home");
  holdAt(120, 60, 1100); if (ui == UI_MENU) { menuPick(MI_FRIENDS); run(300); }
  friendSel = 0; ui = UI_FRIENDS; enterTtt(millis());
  CHECK(ui == UI_FRIENDS && !tttOpen, "and will not go to the board while it is that low");
  ui = UI_WORLD;
}

// ---------- in the world: a game is waiting ----------
// Is anything of the little board in its box of the sky? (Its cream, its blue squares, its red dot: no sky, sun or bird has those.)
static bool tscrSignSeen() {
  int x0 = TTT_SIGN_X, y0 = TTT_SIGN_Y - 2, x1 = TTT_SIGN_X + TARGET_MIN - 1, y1 = TTT_SIGN_Y + TARGET_MIN - 1;
  return pixelsOf(C_CREAM, x0, y0, x1, y1) + pixelsOf(TTT_BLUE, x0, y0, x1, y1) + pixelsOf(C_ALERT, x0, y0, x1, y1) > 0;
}
static void t_tscr_sign() {
  tscrBoot(13);
  if (tscrOff()) return;
  ui = UI_WORLD; setScene(0); setWeather(W_CLEAR); parkPet(120); nowS = 0;
  auto shown = [&]() { labelUntil = 0; run(60); return tttSignShown(); };
  CHECK(!shown() && tscrWaiting() == 0, "no game waiting: no picture in the world");
  // the friend starts a game and moves: now it waits for this toy
  tscrTheirNew(TSCR_A);
  CHECK(!shown(), "the friend has started a game but not moved yet: nothing waits for this toy");
  CHECK(!tscrSignSeen(), "(and the sky is plain)");
  int notes0 = sim::notes;
  tscrTheirMove(TSCR_A, 4);
  CHECK(tscrWaiting() == 1 && shown() && tscrSignSeen(), "the friend's move has come in: a little board at the top of the sky");
  CHECK(targetN == 1 && targets[0].x == TTT_SIGN_X && targets[0].y == TTT_SIGN_Y && targets[0].w >= TARGET_MIN && targets[0].h >= TARGET_MIN && roundFaults(true).total() == 0, "by the round-screen rules: 44 pixels each way, inside 90% of the radius");
  CHECK(pixelsOf(C_CREAM, TTT_SIGN_X, TTT_SIGN_Y, TTT_SIGN_X + 43, TTT_SIGN_Y + 43) > 200 && pixelsOf(C_HONEY, TTT_SIGN_X, TTT_SIGN_Y, TTT_SIGN_X + 43, TTT_SIGN_Y + 43) > 60
        && pixelsOf(TTT_BLUE, TTT_SIGN_X, TTT_SIGN_Y, TTT_SIGN_X + 43, TTT_SIGN_Y + 43) > 60 && pixelsOf(C_ALERT, TTT_SIGN_X, TTT_SIGN_Y, TTT_SIGN_X + 43, TTT_SIGN_Y + 43) > 20, "a picture: nine little squares on cream, with a red dot");
  run(3000);
  CHECK(sim::notes == notes0, "it makes no sound");
  // beside the meeting place's balloon
  netMeetHere = 2; friendFails = 0;
  CHECK(shown() && meetSignShown() && targetN == 2 && roundFaults(true).total() == 0, "with the balloon in the sky too: both are listed, neither on the other, both inside the rules");
  netMeetHere = 0; run(100);
  // Clear of the creature, its house, the envelope, the menu nub and the balloon, in every scene, wherever the creature stands
  { int on = 0;
    for (int sc = 0; sc < SC_COUNT; sc++) for (int k = 0; k < PK_COUNT; k++) {
      setScene(sc); setPet(k);
      for (float px = 38; px <= 202; px += 4) { pet.x = px; if (petTopY() - 22 < TTT_SIGN_Y + TARGET_MIN) on++; }   // (22: the tallest hat)
      for (int y = TTT_SIGN_Y; y < TTT_SIGN_Y + TARGET_MIN; y += 3) for (int x = TTT_SIGN_X; x < TTT_SIGN_X + TARGET_MIN; x += 3) {
        if (overHouse(x, y)) on++;
        if (hypotf(x - BADGE_X, y - BADGE_Y) <= 16 + TARGET_GAP) on++;
        if (y > 204 && fabsf(x - 120) < 30) on++;
        if (x >= MEET_SIGN_X - TARGET_GAP && x < MEET_SIGN_X + TARGET_MIN + TARGET_GAP && y >= MEET_SIGN_Y - TARGET_GAP && y < MEET_SIGN_Y + TARGET_MIN + TARGET_GAP) on++;
      }
    }
    CHECK(on == 0, "its box touches none of them");
    setScene(0); setPet(PK_KITTEN); parkPet(120); }
  // only when it should be there
  key('g'); CHECK(gameOn && !shown(), "not during the hop game"); key('g'); run(300);
  CHECK(shown(), "(back after it)");
  holdAt(120, 60, 1100); CHECK(ui == UI_MENU && !shown(), "not under the menu"); ui = UI_WORLD; run(100);
  houseTapAt(); run(500); CHECK(ui == UI_HOUSE && !shown(), "not indoors"); ui = UI_WORLD; run(2500);
  parkPet(120);
  hideState = 1; CHECK(!tttSignShown(), "not during hide and seek"); hideState = 0;
  { bool in0 = petInside; petInside = true; CHECK(!tttSignShown(), "not while the creature is in its house"); petInside = in0; }
  { auto m0 = pet.mode; pet.mode = P_SLEEP; CHECK(petAsleep() && !petInside && !tttSignShown(), "not while it is asleep, wherever it has dropped off"); pet.mode = m0; }
  { const char* url0 = relayUrl; relayUrl = ""; CHECK(!tttSignShown(), "not without a relay"); relayUrl = url0; }
  friends[0].games = 0; CHECK(!shown() && !tscrSignSeen(), "not when that friend can no longer play: the sky is as it was"); friends[0].games = 1;
  { int n0 = friendN; friendN = 0; CHECK(!tttSignShown(), "not when the friend is no longer in the list"); friendN = n0; }
  CHECK(shown(), "(there again)");
  // a tap beside it is a tap on the sky; a tap on it goes to that game
  tap(150, 84); run(200);
  CHECK(ui == UI_WORLD && !tttOpen, "a tap elsewhere in the sky does what it always did");
  labelUntil = 0; ui = UI_WORLD; friendSel = 1;
  tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui == UI_TTT && tttOpen && friendSel == 0 && strcmp(tttWith, TSCR_A) == 0, "a tap on the little board: the board, at the game that is waiting");
  CHECK(tscrBoard(TSCR_A) == "....T....", "(as the friend left it)");
  run(200);
  CHECK(tscrFor(TSCR_A, false)->fresh == 0 && tscrWaiting() == 0, "looking at it clears its mark");
  tscrPick(TT_BACK); run(300);
  CHECK(ui == UI_WORLD && !shown() && !tscrSignSeen(), "back home: it has been seen, so the picture is gone, though it is still this toy's move");
  // this toy moves, the friend answers: waiting again
  friendSel = 0; ui = UI_WORLD; enterTtt(millis()); run(200); tscrSquare(0); tscrPick(TT_BACK); run(300);
  CHECK(ui == UI_WORLD && !shown(), "after this toy's own move: nothing waits");
  tscrTheirMove(TSCR_A, 8);
  CHECK(shown(), "the friend answers: the picture is back");
  // it has to have been there to be seen for a moment
  tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui == UI_WORLD && !tttOpen, "a tap that lands there in the first moments after it appears is not taken for it");
  labelUntil = 0; run(600);
  // two games waiting: the tap opens the one most lately played in
  tscrCanPlay(1);
  tscrTheirNew(TSCR_B); tscrTheirMove(TSCR_B, 1);
  CHECK(tscrWaiting() == 2 && shown() && targetN == 1, "two games waiting: still one picture");
  run(500); tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui == UI_TTT && friendSel == 1 && strcmp(tttWith, TSCR_B) == 0, "a tap opens the one the last move came in for");
  tscrPick(TT_BACK); run(300);
  CHECK(ui == UI_WORLD && shown(), "home: the other one still waits, so the picture stays");
  run(500); tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui == UI_TTT && friendSel == 0 && strcmp(tttWith, TSCR_A) == 0, "and the next tap opens that one");
  tscrPick(TT_BACK); run(300);
  CHECK(!shown(), "(then nothing waits)");
  // a game that is over, or the friend's move, never shows it, fresh or not
  tscrSet(TSCR_A, "TTTMM.M..", TTT_MINE, true); CHECK(!shown(), "a game that is over does not wait for a move");
  tscrSet(TSCR_A, "MT..M.M.T", TTT_MINE, true); CHECK(!shown(), "nor one in which it is the friend's move");
  tscrForget();
  // asleep
  tscrTheirNew(TSCR_A); tscrTheirMove(TSCR_A, 4);
  CHECK(shown(), "(waiting again)");
  setHour(23); awakeUntil = 0; run(40000);
  CHECK(petAsleep() && !shown(), "not while it is asleep");
  tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK(ui != UI_TTT && !tttOpen, "and the tap that wakes it, though it lands where the little board would be, only wakes it");
  ui = UI_WORLD;
}

// ---------- a picture borrows the world's creature and puts all of it back ----------
static void t_tscr_borrow() {
  tscrBoot();
  if (tscrOff()) return;
  tscrCanPlay(1);
  CHECK(tscrOpen(0), "(the board)");
  int bad = 0, rng = 0, dull = 0, pictures = 0;
  const char* const boards[4] = { ".........", "MT..M...T", "MT..M.M.T", "MMMTT...." };
  for (int own = 0; own < PK_COUNT; own++) for (int pal = 0; pal < PAL_COUNT; pal++) for (int theirs = 0; theirs < PK_COUNT; theirs++) for (int k = 0; k < 4; k++) {
    // its own world, as unlike a plain bright day as can be
    petKind = own; petPal = (uint8_t)pal; hatSel = (uint8_t)((own + k) % HAT_COUNT);
    weather = k == 0 ? W_STORM : (k == 1 ? W_SNOW : (k == 2 ? W_HOT : W_COLD)); dayAmt = k % 2 ? 0.05f : 0.6f; cloudAmt = 0.9f;
    friends[0].pet = (uint8_t)theirs; friends[0].pal = (uint8_t)((pal + k + 1) % PAL_COUNT);
    tscrSet(TSCR_A, boards[k], TTT_MINE, k == 1);
    tttPopSq = (int8_t)(k == 2 ? 4 : -1); tttPopAt = k == 2 ? millis() - 100 : 0; tttEndAt = k == 3 ? millis() - 400 : 0; tttNoAt = k == 1 ? millis() - 100 : 0;
    for (int screen = 0; screen < 3; screen++) {
      ui = screen == 0 ? UI_TTT : screen == 1 ? UI_FRIENDS : UI_WORLD;
      VscrWorld before = vscrWorld();
      srand(700 + pictures); canvas.fillScreen(0); sim::texts.clear(); targetsClear();
      if (screen == 0) drawTtt(millis()); else if (screen == 1) drawFriends(millis()); else drawTttSign(millis());
      int next = rand();
      pictures++;
      if (!(vscrWorld() == before)) bad++;
      srand(700 + pictures - 1); if (rand() != next) rng++;
      // in full light and without the weather's tint, whatever the hour and the weather at home
      if (screen == 0 && k == 1 && (tscrIn(PALS[own][pal].a, 0) < 40 || tscrIn(PALS[theirs][(pal + k + 1) % PAL_COUNT].a, 1) < 40)) dull++;
    }
    ui = UI_TTT; tttOpen = true;
  }
  CHECK(pictures == 4 * 5 * 4 * 4 * 3, "960 pictures: the board, the friend's page with its button and the world's little board, for every kind and color against every kind, in storm, snow, heat and cold, by night and by day");
  CHECK(bad == 0, "after each, its own kind, colors, hat, light, sky, weather and the rest of its own world are exactly what they were");
  CHECK(rng == 0, "and the next random number is the one it would have been");
  CHECK(dull == 0, "the faces are in their own colors, in full light, whatever the hour and the weather at home");
  // and through the real loop: half a minute on the board leaves its own world's settings alone
  setPet(PK_SQUATCH); petPal = 3; weather = W_SNOW; friends[0].pet = PK_AXOLOTL; friends[0].pal = 1;
  tscrSet(TSCR_A, "MT..M.M.T", TTT_MINE); tttPopAt = tttEndAt = tttNoAt = 0; tttPopSq = -1;
  { int kind0 = petKind; uint8_t pal0 = petPal; Weather wx0 = weather; int wrong = 0;
    for (int i = 0; i < 300; i++) { run(100); uiUntil = millis() + TTT_IDLE_MS; if (petKind != kind0 || petPal != pal0 || weather != wx0) wrong++; }
    CHECK(wrong == 0 && ui == UI_TTT, "between pictures too: 300 looks over half a minute, never a borrowed value in sight"); }
  leaveTtt(millis());
}

// ---------- any game at all can be drawn ----------
static void t_tscr_any_game() {
  tscrBoot();
  if (tscrOff()) return;
  tscrCanPlay(1);
  TttGame* g = tscrSet(TSCR_A, "MT..M...T", TTT_MINE);
  CHECK(g && tscrOpen(0), "(the board, a game under way)");
  VscrWorld before = vscrWorld();
  long pictures = 0; int faults = 0, rng = 0, words = 0;
  auto picture = [&]() {
    unsigned long now = millis();
    for (int screen = 0; screen < 3; screen++) {
      ui = screen == 0 ? UI_TTT : screen == 1 ? UI_FRIENDS : UI_WORLD;
      srand(90 + (unsigned)pictures); canvas.fillScreen(0); sim::texts.clear(); targetsClear();
      if (screen == 0) drawTtt(now); else if (screen == 1) drawFriends(now); else drawTttSign(now);
      int next = rand(); srand(90 + (unsigned)pictures); if (rand() != next) rng++;
      if (roundFaults().total()) faults++;
      if (screen == 0 && !sim::texts.empty()) words++;
      pictures++;
    }
    ui = UI_TTT; tttOpen = true;
  };
  // every value from 0 to 255 in every byte of the game, one byte at a time
  for (size_t b = 0; b < sizeof(TttGame); b++) for (int v = 0; v < 256; v++) {
    TttGame keep = *g; ((uint8_t*)g)[b] = (uint8_t)v;
    tttEndAt = (v % 3 == 0) ? millis() - 500 : 0;
    picture();
    *g = keep;
  }
  // the friend's kind and colors, whatever the list says
  for (int v = 0; v < 256; v++) { Friend keep = friends[0]; friends[0].pet = (uint8_t)v; picture(); friends[0].pal = (uint8_t)v; picture(); friends[0].pet = keep.pet; picture(); friends[0] = keep; }
  long byBytes = pictures;
  // and every game the toy keeps at once, with whatever comes
  TttGame keepAll[TTT_MAX]; memcpy(keepAll, ttt, sizeof(ttt)); int keepN = tttN;
  srand(77);
  for (int i = 0; i < 3000; i++) {
    for (size_t b = 0; b < sizeof(ttt); b++) ((uint8_t*)ttt)[b] = (uint8_t)rand();
    tttN = rand() % (TTT_MAX + 1);
    if (i % 2) memcpy(ttt[0].id, TSCR_A, 7);                 // (half of them really are the game on the board)
    if (i % 5 == 0) for (int q = 0; q < 9; q++) ttt[0].sq[q] = (uint8_t)(rand() % 3);
    if (i % 7 == 0) memcpy(ttt[1].id, TSCR_B, 7);
    tttPopSq = (int8_t)(rand() % 256 - 128); tttPopAt = (i % 3) ? millis() - 100 : 0; tttEndAt = (i % 4) ? millis() - (unsigned long)(rand() % 4000) : 0; tttNoAt = (i % 6 == 0) ? millis() - 100 : 0;
    tttArmAt = (i % 9 == 0) ? millis() - 1000 : 0;
    picture();
    if (i % 10 == 0) {                                       // and now and then the loop itself, with a tap, on such a game
      updateTtt(0.033f, millis());
      if (ui == UI_TTT) tttTap(tscrCellX(i % 9) + 22, tscrCellY(i % 9) + 22, millis());
      if (ui == UI_TTT && i % 20 == 0) tttTap(152, 192, millis());
      tscrDrain(); tscrNoFx();
      if (ui != UI_TTT) { ui = UI_TTT; tttOpen = true; strlcpy(tttWith, TSCR_A, sizeof(tttWith)); friendSel = 0; uiUntil = millis() + TTT_IDLE_MS; }
    }
  }
  memcpy(ttt, keepAll, sizeof(ttt)); tttN = keepN; tttPopSq = -1; tttPopAt = tttEndAt = tttNoAt = tttArmAt = 0;
  // (the rig is built with the address and undefined-behaviour checkers on: an index past the end of a table stops the run here)
  CHECK(byBytes == (long)(sizeof(TttGame) * 256 + 256 * 3) * 3 && pictures == byBytes + 9000, "the board, the friend's page and the world's little board drawn with every value from 0 to 255 in each byte of a game by turns, with any kind and colors for the friend, and for 3000 sets of games made of random bytes");
  CHECK(faults == 0, "every one of them inside the round-screen rules");
  CHECK(words == 0, "never a word on the board");
  CHECK(rng == 0, "and never a random number used by a picture");
  friendSel = 0; strlcpy(tttWith, TSCR_A, sizeof(tttWith));
  CHECK(vscrWorld() == before, "its own world as it was after all of them");
  { g = tscrSet(TSCR_A, "MT..M...T", TTT_MINE); g->sq[2] = 200; g->sq[5] = 3; tscrNoFx(); ui = UI_TTT; canvas.fillScreen(0); drawTtt(millis());
    CHECK(tscrIn(C_HONEY, 2) == 0 && tscrIn(TTT_BLUE, 2) == 0 && tscrIn(C_HONEY, 5) == 0 && tscrIn(TTT_BLUE, 5) == 0, "a square that holds a value there is no meaning for is drawn empty"); }
  leaveTtt(millis());
}

// ---------- TTT_ON 0 takes every way in away ----------
// (Built as it is, TTT_ON is 1 and this group checks that each way in is there. Built from a copy of the sketch
// with TTT_ON 0, it checks that each is gone: SKETCH=/path/to/copy.ino ./run.sh "ttt: screens: TTT_ON")
static void t_tscr_switch() {
  tscrBoot(13);
  const bool on = TTT_ON != 0;
  tscrCanPlay(1);
  drawNow();
  CHECK(tscrHas(FR_TTT) == on, on ? "TTT_ON 1: the board button is on the page of a friend who can play" : "TTT_ON 0: no board button, though the friend can play");
  if (!on) {
    const Target* ok = friendsTargetT(FR_OK);
    CHECK(ok && ok->x == 90 && ok->y == 176 && ok->w == 60 && targetN == 5 + (VISITS_ON ? 1 : 0) + (MEET_ON ? 1 : 0), "TTT_ON 0: the page is laid out as it was before there was a board");
    CHECK(pixelsOf(C_HONEY, 74, 174, 117, 217) == 0 && pixelsOf(TTT_BLUE, 74, 174, 117, 217) == 0, "TTT_ON 0: and nothing is drawn where the button would be");
    friendsTap(96, 196, millis()); CHECK(ui == UI_FRIENDS || ui == UI_WORLD, "TTT_ON 0: a tap where it would be opens no board");
    vscrPage(0);
  }
  enterTtt(millis());
  CHECK((ui == UI_TTT) == on && tttOpen == on, on ? "TTT_ON 1: asking for the board gives the board" : "TTT_ON 0: asking for the board outright gives nothing");
  if (on) leaveTtt(millis());
  // the world's picture
  ui = UI_WORLD; setScene(0); setWeather(W_CLEAR); parkPet(120);
  labelUntil = 0; run(100);
  tscrTheirNew(TSCR_A); tscrTheirMove(TSCR_A, 4);
  { TttGame* g = tscrFor(TSCR_A, false); if (g) { g->first = TTT_THEIRS; g->sq[4] = TTT_THEIRS; g->over = TTT_PLAYING; g->fresh = 1; } }   // (whatever a build without the game made of those two)
  labelUntil = 0; run(600);
  CHECK(tttSignShown() == on && tscrSignSeen() == on, on ? "TTT_ON 1: a game waiting for its move puts the little board in the sky" : "TTT_ON 0: no little board in the sky, whatever is waiting");
  tap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22);
  CHECK((ui == UI_TTT) == on, on ? "TTT_ON 1: and a tap on it opens the board" : "TTT_ON 0: and a tap where it would be is a tap on the sky");
  if (!on) {
    CHECK(!tttSignTap(TTT_SIGN_X + 22, TTT_SIGN_Y + 22, millis() + 1000) && ui != UI_TTT && !tttOpen, "TTT_ON 0: nor does asking the picture's own tap");
    ui = UI_TTT; tttOpen = false; uiUntil = millis() + 60000; run(300);
    CHECK(ui == UI_WORLD && !tttOpen, "TTT_ON 0: and a screen set to the board without asking goes straight home");
  }
  if (ui == UI_TTT) leaveTtt(millis());
  ui = UI_WORLD;
}

// ---------- pictures for the owner's eye (not checks) ----------
// ./run.sh "pictures: ttt" dumps them to out/; then, for one labelled sheet:
//   python3 sheet.py out/ttt_sheet.png --title "Tic-tac-toe" --cols 4 --zones "ttt_page=Friend's page" ttt_world ...
static void t_pictures_ttt() {
  tscrBoot();
  if (!TTT_ON) return;
  strlcpy(friends[0].name, "Juniper", sizeof(friends[0].name)); strlcpy(friends[0].pname, "Biscuit", sizeof(friends[0].pname));
  // the friend's page with three picture buttons; the same when the game is waiting for this toy's move
  vscrPage(0); dumpFrame("ttt_page");
  tscrSet(TSCR_A, "M...T....", TTT_MINE);
  vscrPage(0); dumpFrame("ttt_page_your_move");
  { int n0 = friendN; friendN = 1; vscrPage(0); dumpFrame("ttt_page_one_friend"); friendN = n0; }
  // the world with the "your move" picture, alone and beside the meeting place's balloon and the envelope
  tscrSet(TSCR_A, "M...T....", TTT_MINE, true);
  ui = UI_WORLD; parkPet(100); labelUntil = 0; run(800); labelUntil = 0; drawNow(); dumpFrame("ttt_world");
  netMeetHere = 2; friendFails = 0; run(300); labelUntil = 0; drawNow(); dumpFrame("ttt_world_with_balloon"); netMeetHere = 0;
  // an empty board
  tscrForget();
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300);
  tscrOpen(0); run(500); dumpFrame("ttt_empty");
  // mid-game: this toy to move, the friend to move
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); run(400); dumpFrame("ttt_my_move");
  tscrSet(TSCR_A, "MT..M.M.T", TTT_MINE); run(900); dumpFrame("ttt_their_move");
  tscrSquare(2); run(60); dumpFrame("ttt_not_yet");
  // each kind of creature on both sides
  for (int k = 0; k < PK_COUNT; k++) {
    setPet(k); petPal = (uint8_t)k; friends[0].pet = (uint8_t)((k + 1) % PK_COUNT); friends[0].pal = (uint8_t)((k + 2) % PAL_COUNT);
    tscrSet(TSCR_A, "MTM.TM.MT", TTT_MINE); run(300);
    char name[40]; snprintf(name, sizeof(name), "ttt_kinds_%d", k); dumpFrame(name);
  }
  // the same kind and colors on both sides
  setPet(PK_KITTEN); petPal = 0; friends[0].pet = PK_KITTEN; friends[0].pal = 0;
  tscrSet(TSCR_A, "MT.TM.M.T", TTT_THEIRS); run(300); dumpFrame("ttt_same_kind_and_colors");
  friends[0].pet = PK_DINO; friends[0].pal = 1;
  // the start-over button, waiting for its second tap
  tscrSet(TSCR_A, "MT..M...T", TTT_MINE); run(300);
  tscrPick(TT_AGAIN); run(700); dumpFrame("ttt_start_over_armed");
  run(3200);
  // a win, a loss, a draw: each just after it happened, and once the show is over
  tscrSet(TSCR_A, "MT.TM....", TTT_MINE); run(300);
  tscrSquare(8); run(500); dumpFrame("ttt_win");
  run(4000); dumpFrame("ttt_win_later");
  tscrSet(TSCR_A, "TT.MM.M..", TTT_MINE); run(300);
  tscrTheirMove(TSCR_A, 2); run(700); dumpFrame("ttt_loss");
  run(4000); dumpFrame("ttt_loss_later");
  tscrSet(TSCR_A, "MTMMTTTM.", TTT_MINE); run(300);
  tscrSquare(8); run(600); dumpFrame("ttt_draw");
  run(4000); dumpFrame("ttt_draw_later");
  // three in a row each way
  tscrSet(TSCR_A, "TMTMMM.T.", TTT_MINE); run(300); dumpFrame("ttt_line_across");
  tscrSet(TSCR_A, "TMTMT.TM.", TTT_MINE); run(300); dumpFrame("ttt_line_slanted");
  tscrSet(TSCR_A, ".MT.MTTM.", TTT_MINE); run(300); dumpFrame("ttt_line_down");
  leaveTtt(millis());
}

#define TTT_SCREENS_TESTS \
  { "ttt: screens: the board button on a friend's page", { t_tscr_button } }, \
  { "ttt: screens: the board, and whose face is on each square", { t_tscr_board } }, \
  { "ttt: screens: what each tap does", { t_tscr_taps } }, \
  { "ttt: screens: start over asks first", { t_tscr_again } }, \
  { "ttt: screens: a win, a loss, a draw", { t_tscr_end } }, \
  { "ttt: screens: every way out shuts the board", { t_tscr_ways_out } }, \
  { "ttt: screens: left alone it goes home", { t_tscr_alone } }, \
  { "ttt: screens: bedtime, an update, a low battery", { t_tscr_must } }, \
  { "ttt: screens: the little board in the world", { t_tscr_sign } }, \
  { "ttt: screens: a picture puts back what it borrowed", { t_tscr_borrow } }, \
  { "ttt: screens: any game at all can be drawn", { t_tscr_any_game } }, \
  { "ttt: screens: TTT_ON 0 takes every way in away", { t_tscr_switch } }, \
  { "pictures: ttt", { t_pictures_ttt } },
