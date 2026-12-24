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
static int tscrFaults() { drawNow(); return roundFaults(true).total(); }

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
  { "pictures: ttt", { t_pictures_ttt } },
