// Checks for tic-tac-toe, part A: the rules, the messages, what is kept, asking the relay while the board is open (v0.11.22).
// Included by tests.cpp just above its list of groups, so everything tests.cpp and the earlier files define can be used here.
// (Everything here is named td... or t_td_..., so that it cannot collide with the other files of checks.)

// ---------- the rules, without a toy ----------
static int tdMoveKind(int taken, int q) { return 20 + 9 * (taken % 4) + q; }      // (written out again here, on purpose: the wire's own numbers)
static TttGame tdBlank() { TttGame g; memset(&g, 0, sizeof(g)); return g; }
static uint8_t tdFlip(uint8_t s) { return s == TTT_MINE ? TTT_THEIRS : (s == TTT_THEIRS ? TTT_MINE : TTT_NONE); }
static uint8_t tdFlipOver(uint8_t o) { return o == TTT_WON ? (uint8_t)TTT_LOST : (o == TTT_LOST ? (uint8_t)TTT_WON : o); }
// Are two toys' games the same game seen from either side? My "mine" is your "theirs", the same one moved first, both
// say the same of how it stands and of whose move it is. Two toys with no game at all are that as well.
static bool tdMirror(const TttGame& a, const TttGame& b) {
  for (int i = 0; i < 9; i++) if (a.sq[i] != tdFlip(b.sq[i])) return false;
  return a.first == tdFlip(b.first) && a.over == tdFlipOver(b.over) && tttTurn(a) == tdFlip((uint8_t)tttTurn(b));
}
static bool tdVoid(const TttGame& g) { return g.first == TTT_NONE && tttCount(g, TTT_NONE) == 0 && g.over == TTT_PLAYING; }
static std::string tdShow(const TttGame& g) {
  std::string s;
  for (int i = 0; i < 9; i++) s += g.sq[i] == TTT_MINE ? 'M' : (g.sq[i] == TTT_THEIRS ? 'T' : '.');
  const char* ov[4] = { "going", "won", "lost", "drawn" };
  s += g.first == TTT_MINE ? " I first, " : (g.first == TTT_THEIRS ? " they first, " : " no game");
  if (g.first != TTT_NONE) s += ov[g.over & 3];
  return s;
}
// The winner of a board of 'X', 'O' and '.', worked out here in the plainest way, to hold the firmware's answer against
static char tdWinner(const char* b) {
  static const int L[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
  for (auto& l : L) if (b[l[0]] != '.' && b[l[0]] == b[l[1]] && b[l[1]] == b[l[2]]) return b[l[0]];
  return 0;
}

static void t_td_rules_lines() {
  CHECK(tttMoveKind(0, 0) == 20 && tttMoveKind(1, 4) == 33 && tttMoveKind(3, 8) == 55 && tttMoveKind(4, 0) == 20 && tttMoveKind(8, 8) == 28 && tttMoveKind(5, 2) == 31,
        "a move's kind is 20 + 9 x (squares taken, modulo 4) + the square: 20 to 55");
  CHECK(isTtt(15) && isTtt(63) && !isTtt(14) && !isTtt(64) && tttKnown(15) && tttKnown(16) && tttKnown(17) && tttKnown(20) && tttKnown(55) && !tttKnown(18) && !tttKnown(19) && !tttKnown(56) && !tttKnown(63) && !tttKnown(14),
        "15 to 63 are game kinds; this version knows 15, 16, 17 and 20 to 55");
  // every line of three, for either side, with the other side's two squares elsewhere
  static const int L[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
  int right = 0;
  for (int l = 0; l < 8; l++) for (int who = TTT_MINE; who <= TTT_THEIRS; who++) {
    TttGame g = tdBlank(); g.first = (uint8_t)who;
    for (int i = 0; i < 3; i++) g.sq[L[l][i]] = (uint8_t)who;
    int put = 0;
    for (int i = 0; i < 9 && put < 2; i++) if (g.sq[i] == TTT_NONE && (i % 3 != L[l][0] % 3 || put == 0)) { g.sq[i] = tdFlip((uint8_t)who); put++; }
    int out[3] = { -1, -1, -1 };
    bool ok = tttLine(g, out) == who && out[0] == L[l][0] && out[1] == L[l][1] && out[2] == L[l][2] && tttLine(g, nullptr) == who &&
              tttJudge(g) == (who == TTT_MINE ? TTT_WON : TTT_LOST);
    g.over = tttJudge(g);
    ok = ok && tttTurn(g) == TTT_NONE && tttSound(g);
    if (ok) right++; else printf("      line %d for %d: %s\n", l, who, tdShow(g).c_str());
  }
  CHECK(right == 16, "each of the eight lines of three, for either side: who has it, which squares, won or lost, and nobody's turn after");
  { TttGame g = tdBlank(); g.first = TTT_MINE; int out[3] = { 7, 7, 7 };
    CHECK(tttLine(g, out) == 0 && out[0] == 7 && tttJudge(g) == TTT_PLAYING, "an empty board has no line, and the squares handed in are left alone");
    const char* two = "MM.TT....";
    for (int i = 0; i < 9; i++) g.sq[i] = two[i] == 'M' ? TTT_MINE : (two[i] == 'T' ? TTT_THEIRS : TTT_NONE);
    CHECK(tttLine(g, nullptr) == 0 && tttJudge(g) == TTT_PLAYING, "two in a row is not three"); }
  // a full board with no line is a draw, whoever moved first
  { const char* full = "MTMMTTTMM"; TttGame g = tdBlank(); g.first = TTT_MINE;
    for (int i = 0; i < 9; i++) g.sq[i] = full[i] == 'M' ? TTT_MINE : TTT_THEIRS;
    CHECK(tttLine(g, nullptr) == 0 && tttJudge(g) == TTT_DRAW, "nine squares taken and no line: a draw");
    g.over = TTT_DRAW; CHECK(tttTurn(g) == TTT_NONE && !tttGoing(g) && tttSound(g), "and then it is nobody's turn"); }
  // whose turn at every count
  right = 0;
  for (int first = TTT_MINE; first <= TTT_THEIRS; first++) {
    const int order[9] = { 0, 1, 2, 4, 3, 5, 7, 6, 8 };                       // a game that fills the board with no line: X O X / X O O / O X X
    TttGame g = tdBlank(); g.first = (uint8_t)first;
    for (int n = 0; n <= 9; n++) {
      int want = n == 9 ? TTT_NONE : ((n % 2 == 0) ? first : (int)tdFlip((uint8_t)first));
      if (tttTurn(g) == want && tttCount(g, TTT_NONE) == n && tttCount(g, TTT_MINE) + tttCount(g, TTT_THEIRS) == n) right++;
      else printf("      first %d, %d taken: turn %d, wanted %d\n", first, n, tttTurn(g), want);
      if (n < 9) { g.sq[order[n]] = (uint8_t)((n % 2 == 0) ? first : (int)tdFlip((uint8_t)first)); g.over = tttJudge(g); }
    }
  }
  CHECK(right == 20, "whose turn with 0 to 9 squares taken, whoever moved first: the first mover on even counts, the other on odd, nobody at nine");
  { TttGame g = tdBlank(); CHECK(tttTurn(g) == TTT_NONE && !tttGoing(g) && tdVoid(g), "a record nobody has started is no game: nobody's turn"); }
}

// Every game of tic-tac-toe there is (255,168 of them), played on two toys' boards at once through the rule
// functions: the mover's toy with tttCoreMove, the other with tttCoreGot on the kind that came out.
struct TdTree { long games = 0, wins = 0, losses = 0, draws = 0, steps = 0, bad = 0, positions = 0, repeats = 0, late = 0; };
// k1, k2, k3: the kinds of the last three moves made (0: there was none), the newest first. k1 was made by the
// toy that is not to move now, k2 by the one that is, k3 by the one that is not.
static void tdTree(TttGame& a, TttGame& b, char* plain, int taken, bool aToMove, TdTree& t, int k1 = 0, int k2 = 0, int k3 = 0) {
  t.positions++;
  { // A move that arrives a second time is ignored: straight away (k1, at the toy that has not answered it yet)
    // and after the answer (k2, at the toy that has answered it). One that arrives later still (k3) is no
    // repeat, does not fit, and calls the game off.
    TttGame& toMove = aToMove ? a : b; TttGame& waiting = aToMove ? b : a;
    if (k1) { TttGame x = toMove; if (tttCoreGot(x, k1, aToMove) != 0 || memcmp(&x, &toMove, sizeof(x))) t.bad++; else t.repeats++; }
    if (k2) { TttGame x = waiting; if (tttCoreGot(x, k2, !aToMove) != 0 || memcmp(&x, &waiting, sizeof(x))) t.bad++; else t.repeats++; }
    if (k3) { TttGame x = toMove; if (tttCoreGot(x, k3, aToMove) != MK_TTT_VOID || !tdVoid(x)) t.bad++; else t.late++; }
  }
  char w = tdWinner(plain);
  bool over = w || taken == 9;
  uint8_t want = !over ? TTT_PLAYING : (w == 'A' ? TTT_WON : (w == 'B' ? TTT_LOST : TTT_DRAW));
  if (a.over != want || !tdMirror(a, b) || !tttSound(a) || !tttSound(b) || tttTurn(a) != (over ? TTT_NONE : (aToMove ? TTT_MINE : TTT_THEIRS))) { if (!t.bad++) printf("      %s | %s (plain %.9s)\n", tdShow(a).c_str(), tdShow(b).c_str(), plain); }
  if (over) {
    t.games++; if (want == TTT_WON) t.wins++; else if (want == TTT_LOST) t.losses++; else t.draws++;
    for (int q = 0; q < 9; q++) {                                           // nothing more can be played or taken in
      TttGame a2 = a, b2 = b;
      if (tttCoreMove(a2, q) || tttCoreMove(b2, q) || memcmp(&a2, &a, sizeof(a)) || memcmp(&b2, &b, sizeof(b))) t.bad++;
    }
    return;
  }
  TttGame& mover = aToMove ? a : b; TttGame& other = aToMove ? b : a;
  for (int q = 0; q < 9; q++) {
    TttGame m0 = mover, o0 = other;
    if (plain[q] != '.') {                                                  // a taken square is refused, and nothing changes
      if (tttCoreMove(mover, q) != 0 || memcmp(&mover, &m0, sizeof(m0))) t.bad++;
      continue;
    }
    { TttGame o = other; if (tttCoreMove(o, q) != 0 || memcmp(&o, &o0, sizeof(o0))) t.bad++; }   // the one whose turn it is not is refused
    int kind = tttCoreMove(mover, q);
    if (kind != tdMoveKind(taken, q)) t.bad++;
    // every other number of squares the move could claim does not fit (tried on a copy); the true one does
    for (int s = 0; s < 4; s++) if (s != taken % 4) { TttGame o = other; if (tttCoreGot(o, 20 + 9 * s + q, false) != MK_TTT_VOID || !tdVoid(o)) t.bad++; }
    if (tttCoreGot(other, kind, aToMove ? false : true) != 0) t.bad++;
    t.steps++;
    plain[q] = aToMove ? 'A' : 'B';
    tdTree(a, b, plain, taken + 1, !aToMove, t, kind, k1, k2);
    plain[q] = '.';
    mover = m0; other = o0;
  }
}
static void t_td_rules_tree() {
  TdTree t;
  TttGame a = tdBlank(), b = tdBlank();
  int k = tttCoreStart(a);
  CHECK(k == MK_TTT_NEW && a.first == TTT_MINE && tttTurn(a) == TTT_MINE, "a start with no game under way is NEW, and the starter moves first");
  CHECK(tttCoreGot(b, k, false) == 0 && b.first == TTT_THEIRS && tdMirror(a, b), "the other toy takes it up: an empty board, they move first");
  char plain[10] = ".........";
  tdTree(a, b, plain, 0, true, t);
  printf("    (every game there is: %ld games, %ld positions, %ld moves; the starter wins %ld, loses %ld, draws %ld)\n", t.games, t.positions, t.steps, t.wins, t.losses, t.draws);
  CHECK(t.games == 255168 && t.wins == 131184 && t.losses == 77904 && t.draws == 46080, "all 255,168 games: 131,184 won by the one who started, 77,904 lost, 46,080 drawn");
  CHECK(t.bad == 0, "in every one, at every move: the two boards are mirror images, both say the same of whose turn it is and how it ended, a taken square and a move out of turn or after the end are refused and change nothing, and a move claiming any other count of squares does not fit");
  if (t.repeats != 549945 + 549936 || t.late != 549864) printf("      repeats %ld, late %ld\n", t.repeats, t.late);
  CHECK(t.repeats == 549945 + 549936 && t.late == 549864, "and at every position, the last move arriving a second time is ignored, before the answer to it and after (also when it ended the game); the move before those arriving again is no repeat, and calls the game off");
  // the same with the other toy starting (the lower and the higher unit do nothing differently in a plain game)
  TdTree u; a = tdBlank(); b = tdBlank();
  tttCoreStart(b); tttCoreGot(a, MK_TTT_NEW, true);
  tdTree(a, b, plain, 0, false, u);
  CHECK(u.games == 255168 && u.bad == 0 && u.losses == 131184, "and the same with the other toy starting");
}

static void t_td_rules_refuse() {
  TttGame g = tdBlank();
  CHECK(tttCoreMove(g, 4) == 0 && tdVoid(g), "no game: a move is refused");
  tttCoreStart(g);
  CHECK(tttCoreMove(g, -1) == 0 && tttCoreMove(g, 9) == 0 && tttCoreMove(g, 1000) == 0 && tttCount(g, TTT_NONE) == 0, "a square that is not on the board is refused");
  CHECK(tttCoreMove(g, 4) == 24 && g.sq[4] == TTT_MINE, "(the first move: kind 20 + 4)");
  CHECK(tttCoreMove(g, 4) == 0 && tttCoreMove(g, 5) == 0 && tttCount(g, TTT_NONE) == 1, "a second move running is refused, on a taken square and on a free one");
  // moves that come in and do not fit: each clears the game and calls for VOID
  auto fresh = [&]() { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 4); return x; };   // I started, I took the middle, their turn
  { TttGame x = fresh(); CHECK(tttCoreGot(x, tdMoveKind(1, 0), false) == 0 && x.sq[0] == TTT_THEIRS && tttTurn(x) == TTT_MINE, "(a move that fits is taken, and says nothing back)"); }
  { TttGame x = fresh(); CHECK(tttCoreGot(x, tdMoveKind(1, 4), false) == MK_TTT_VOID && tdVoid(x), "a move onto a taken square does not fit: the game is cleared and VOID goes back"); }
  { TttGame x = fresh(); CHECK(tttCoreGot(x, tdMoveKind(0, 0), false) == MK_TTT_VOID && tdVoid(x), "nor does one that counts the wrong number of squares taken"); }
  { TttGame x = fresh(); tttCoreGot(x, tdMoveKind(1, 0), false);
    CHECK(tttCoreGot(x, tdMoveKind(2, 1), false) == MK_TTT_VOID && tdVoid(x), "nor one that comes when it is not their turn"); }
  { TttGame x = tdBlank(); CHECK(tttCoreGot(x, tdMoveKind(0, 0), false) == MK_TTT_VOID && tdVoid(x), "nor one for a game this toy does not have"); }
  { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 0); tttCoreGot(x, tdMoveKind(1, 3), true); tttCoreMove(x, 1); tttCoreGot(x, tdMoveKind(3, 4), true); tttCoreMove(x, 2);
    CHECK(x.over == TTT_WON && tttCoreGot(x, tdMoveKind(1, 5), true) == MK_TTT_VOID && tdVoid(x), "nor one after the end"); }
  // a move that comes a second time is ignored: nothing changes, nothing goes back
  { TttGame x = fresh(); tttCoreGot(x, tdMoveKind(1, 0), false); TttGame was = x;
    CHECK(tttCoreGot(x, tdMoveKind(1, 0), false) == 0 && memcmp(&x, &was, sizeof(x)) == 0, "their move again, before this toy has answered it: ignored");
    CHECK(tttCoreGot(x, tdMoveKind(2, 0), false) == MK_TTT_VOID && tdVoid(x), "the same square with another count is not that move again: it does not fit");
    x = was; CHECK(tttCoreGot(x, tdMoveKind(0, 0), false) == MK_TTT_VOID && tdVoid(x), "nor with the count two less, when this toy has not answered");
    x = was; tttCoreMove(x, 8); was = x;
    CHECK(tttCoreGot(x, tdMoveKind(1, 0), false) == 0 && memcmp(&x, &was, sizeof(x)) == 0, "their move again, after this toy has answered it: ignored");
    CHECK(tttCoreGot(x, tdMoveKind(2, 0), false) == MK_TTT_VOID && tdVoid(x), "but not the same square with the count only one less, once this toy has answered");
    x = was; CHECK(tttCoreGot(x, tdMoveKind(1, 4), false) == MK_TTT_VOID && tdVoid(x), "a move onto this toy's own square is never a repeat"); }
  // kinds this version does not know change nothing and say nothing
  { TttGame x = fresh(), was = x; int said = 0;
    for (int k : { 18, 19, 56, 57, 58, 59, 60, 61, 62, 63, 0, 7, 14, 64, 255, -1, 1000 }) said += tttCoreGot(x, k, false);
    CHECK(said == 0 && memcmp(&x, &was, sizeof(x)) == 0, "a kind this version does not know (18, 19, 56 to 63) is dropped: nothing changes and nothing goes back"); }
  // the rules never touch whose game it is, the not-looked-at mark, or its place in the queue for room
  { TttGame x = tdBlank(); strcpy(x.id, "A1B2C3"); x.fresh = 1; x.stamp = 77;
    tttCoreStart(x); tttCoreMove(x, 3); tttCoreGot(x, tdMoveKind(1, 4), false); tttCoreGot(x, MK_TTT_AGAIN, false); tttCoreGot(x, MK_TTT_VOID, false);
    CHECK(strcmp(x.id, "A1B2C3") == 0 && x.fresh == 1 && x.stamp == 77, "the rules leave alone whose game it is, its mark and its stamp"); }
}

static void t_td_rules_start() {
  // starting: NEW with nothing under way, AGAIN with a game going
  TttGame g = tdBlank();
  CHECK(tttCoreStart(g) == MK_TTT_NEW && g.first == TTT_MINE && tttGoing(g), "no game: a start is NEW");
  CHECK(tttCoreStart(g) == MK_TTT_AGAIN && tttCount(g, TTT_NONE) == 0, "a game going, even with no square taken: a start is AGAIN");
  tttCoreMove(g, 0);
  CHECK(tttCoreStart(g) == MK_TTT_AGAIN && tttCount(g, TTT_NONE) == 0 && g.first == TTT_MINE, "mid-game: AGAIN, the board is cleared and the starter moves first");
  { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 0); tttCoreGot(x, tdMoveKind(1, 3), true); tttCoreMove(x, 1); tttCoreGot(x, tdMoveKind(3, 4), true); tttCoreMove(x, 2);
    CHECK(x.over == TTT_WON && tttCoreStart(x) == MK_TTT_NEW && tttGoing(x), "after a game has ended a start is NEW again"); }
  // receiving NEW
  for (int lower = 0; lower <= 1; lower++) {
    const char* who = lower ? "the lower unit" : "the higher unit"; char m[200];
    { TttGame x = tdBlank(); int r = tttCoreGot(x, MK_TTT_NEW, lower);
      snprintf(m, sizeof(m), "NEW with no game here (%s): they move first", who); CHECK(r == 0 && x.first == TTT_THEIRS && tttGoing(x), m); }
    { TttGame x = tdBlank(); tttCoreStart(x); int r = tttCoreGot(x, MK_TTT_NEW, lower);                   // we both started at once
      snprintf(m, sizeof(m), "NEW when I have just started too (%s): the lower unit's start stands", who);
      CHECK(r == 0 && x.first == (lower ? TTT_MINE : TTT_THEIRS) && tttCount(x, TTT_NONE) == 0 && tttGoing(x), m); }
    { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 4); int r = tttCoreGot(x, MK_TTT_NEW, lower);   // I started and have moved; they have taken nothing
      snprintf(m, sizeof(m), "NEW when I started and have already moved (%s): still both at once; the lower unit keeps its move", who);
      CHECK(r == 0 && (lower ? (x.first == TTT_MINE && x.sq[4] == TTT_MINE) : (x.first == TTT_THEIRS && tttCount(x, TTT_NONE) == 0)), m); }
    { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 4); tttCoreGot(x, tdMoveKind(1, 0), lower); int r = tttCoreGot(x, MK_TTT_NEW, lower);
      snprintf(m, sizeof(m), "NEW when they have taken a square in my game (%s): not at once; theirs is taken up", who);
      CHECK(r == 0 && x.first == TTT_THEIRS && tttCount(x, TTT_NONE) == 0, m); }
    { TttGame x = tdBlank(); tttCoreGot(x, MK_TTT_NEW, lower); int r = tttCoreGot(x, MK_TTT_NEW, lower);
      snprintf(m, sizeof(m), "NEW when they were already the one moving first (%s): theirs is taken up", who);
      CHECK(r == 0 && x.first == TTT_THEIRS, m); }
    // receiving AGAIN
    { TttGame x = tdBlank(); tttCoreStart(x); int r = tttCoreGot(x, MK_TTT_AGAIN, lower);
      snprintf(m, sizeof(m), "AGAIN when I move first and my board is empty (%s): both at once; the lower unit's stands", who);
      CHECK(r == 0 && x.first == (lower ? TTT_MINE : TTT_THEIRS), m); }
    { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 4); int r = tttCoreGot(x, MK_TTT_AGAIN, lower);
      snprintf(m, sizeof(m), "AGAIN when my board is not empty (%s): theirs is taken up", who);
      CHECK(r == 0 && x.first == TTT_THEIRS && tttCount(x, TTT_NONE) == 0, m); }
    { TttGame x = tdBlank(); int r = tttCoreGot(x, MK_TTT_AGAIN, lower);
      snprintf(m, sizeof(m), "AGAIN with no game here (%s): theirs is taken up", who);
      CHECK(r == 0 && x.first == TTT_THEIRS && tttGoing(x), m); }
    // receiving VOID
    { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 4); int r = tttCoreGot(x, MK_TTT_VOID, lower);
      snprintf(m, sizeof(m), "VOID with a game going (%s): cleared, and VOID is said back once", who);
      CHECK(r == MK_TTT_VOID && tdVoid(x), m);
      CHECK(tttCoreGot(x, MK_TTT_VOID, lower) == 0 && tdVoid(x), "and VOID with no game going says nothing back, so two toys cannot go on at it");
      CHECK(tttCoreStart(x) == MK_TTT_NEW, "after VOID either may start, and it is NEW"); }
    { TttGame x = tdBlank(); tttCoreStart(x); tttCoreMove(x, 0); tttCoreGot(x, tdMoveKind(1, 3), true); tttCoreMove(x, 1); tttCoreGot(x, tdMoveKind(3, 4), true); tttCoreMove(x, 2);
      CHECK(tttCoreGot(x, MK_TTT_VOID, lower) == 0 && tdVoid(x), "VOID for a game that had ended: cleared, nothing said back"); }
  }
}

// ---------- two toys against each other ----------
// Two boards and nothing of a toy: only the rule functions. Toy 0 is the lower unit. A message in q[x] is on its
// way to toy x; a queue keeps its order, as the relay does, and how long a message waits is up to the dice. A
// message carries the board its sender had before it, so the checks can tell whether a move was taken into a
// board it did not belong to.
// Two ways for a message to travel. Plain: it is on its way the moment it is made, and arrives one message at a
// time (every order the relay could possibly give, and more). Through the relay: it waits in its toy's outbox
// for that toy's next check-in, where the relay stores up to five of them and hands over up to six of what was
// waiting, all taken in at once, as on the toy; and a check-in can go wrong in the two ways a real one does.
static uint32_t tdSeed = 1;
static uint32_t tdRnd() { tdSeed ^= tdSeed << 13; tdSeed ^= tdSeed >> 17; tdSeed ^= tdSeed << 5; return tdSeed; }
static uint32_t tdRn(uint32_t n) { return tdRnd() % n; }
struct TdMsg { int kind; TttGame from; bool copy = false; };
enum { TD_FINE, TD_ANSWER_LOST, TD_TIMED_OUT };
struct TdWorld {
  TttGame g[2]; std::deque<TdMsg> q[2], out[2];
  bool viaRelay = false;
  bool answerVoid = true;                               // false: the contract's rule alone (a toy told VOID only clears), to show what that leads to
  bool looseRepeat = false;                             // true: a repeat told by the contract's words alone ("one or two less"), to show what that leads to
  bool notes = true;                                    // false: nothing is remembered beside the game (no move dropped after an ignored start, no late copy known), as before v0.11.22's two additions
  bool lateKnown = true;                                // false: a late copy of the move last taken is not known for one (to show what sending again would do without that)
  bool crossAgain = false;                              // true: a first move is expected after an ignored AGAIN too, not only after an ignored NEW (to show what that leads to)
  TttNote note[2];
  // Sending the last move again while waiting: rk the move's kind (0: none to send again), rn how often it has
  // been, rgone whether the relay has taken the move itself (only then is it sent again), rfrom the board it was made on
  int rk[2] = { 0, 0 }, rn[2] = { 0, 0 }; bool rgone[2] = { false, false }; TttGame rfrom[2];
  int againMost = 3;
  long voids = 0, misfits = 0, strangers = 0, repeats = 0;   // VOIDs sent; moves that did not fit; moves taken into a board they were not made on; moves ignored as repeats
  long crossedDrops = 0, lateDrops = 0, agains = 0;     // first moves of a start that lost, dropped; late copies dropped; moves sent again
  long againTaken = 0, againStrangers = 0;              // moves sent again that were taken (the first had been lost); of those, into a board they were not made on
  long lost = 0, resent = 0;                            // messages gone with a lost answer; messages a toy sent a second time
  TdWorld() { memset(g, 0, sizeof(g)); memset(note, 0, sizeof(note)); memset(rfrom, 0, sizeof(rfrom)); }
  bool quiet() const { return q[0].empty() && q[1].empty() && out[0].empty() && out[1].empty(); }
  long flying() const { return (long)(q[0].size() + q[1].size() + out[0].size() + out[1].size()); }
  void send(int from, int kind, const TttGame& before) { TdMsg m; m.kind = kind; m.from = before; (viaRelay ? out[from] : q[1 - from]).push_back(m); }
  bool room(int x) const { return !viaRelay || out[x].size() < 5; }      // (on the toy a move for which the outbox has no room is not made)
  bool start(int x) { if (!room(x)) return false; TttGame was = g[x]; send(x, tttCoreStart(g[x], note[x]), was); rk[x] = 0; return true; }
  bool move(int x, int square) {
    if (!room(x)) return false;
    TttGame was = g[x]; int k = tttCoreMove(g[x], square); if (!k) return false;
    send(x, k, was);
    rk[x] = k; rn[x] = 0; rgone[x] = !viaRelay; rfrom[x] = was;
    return true;
  }
  bool canAgain(int x) const { return rk[x] && rgone[x] && rn[x] < againMost; }
  // Toy x sends its last move again (it has heard nothing since). False: there is none to send, or no room.
  bool again(int x) {
    if (!canAgain(x) || !room(x)) return false;
    for (auto& m : out[x]) if (m.kind == rk[x]) return false;           // (one is still waiting to go)
    send(x, rk[x], rfrom[x]); (viaRelay ? out[x] : q[1 - x]).back().copy = true; rn[x]++; agains++;
    return true;
  }
  void take(int x, const TdMsg& m) {
    TttGame was = g[x];
    bool isMove = m.kind >= 20 && m.kind <= 55;
    int back = 0;
    bool loose = looseRepeat && isMove && was.sq[(m.kind - 20) % 9] == TTT_THEIRS && (((tttCount(was, TTT_NONE) - (m.kind - 20) / 9) & 3) == 1 || ((tttCount(was, TTT_NONE) - (m.kind - 20) / 9) & 3) == 2);
    if (!notes) memset(&note[x], 0, sizeof(note[x]));
    if (!lateKnown) note[x].had = 0;
    TttNote before = note[x];
    if (!loose) back = tttCoreGot(g[x], note[x], m.kind, x == 0);
    if (m.kind == MK_TTT_VOID && !answerVoid) back = 0;
    bool changed = memcmp(was.sq, g[x].sq, sizeof(was.sq)) != 0 || was.first != g[x].first || was.over != g[x].over;
    if (isMove) {
      if (back) misfits++;
      else if (!changed) {                              // ignored: a repeat on its own board, a late copy, or the first move of a start that lost
        int q = (m.kind - 20) % 9, n = tttCount(was, TTT_NONE);
        bool theyLast = (n & 1) ? was.first == TTT_THEIRS : was.first == TTT_MINE;
        if (loose || (was.sq[q] == TTT_THEIRS && ((n - (m.kind - 20) / 9) & 3) == (theyLast ? 1 : 2))) repeats++;
        else if (before.had == m.kind) lateDrops++;
        else crossedDrops++;
      }
      else { if (!tdMirror(m.from, was)) strangers++; if (m.copy) { againTaken++; if (!tdMirror(m.from, was)) againStrangers++; } }
    }
    if (crossAgain && notes && m.kind == MK_TTT_AGAIN && !changed && was.first == TTT_MINE && tttGoing(was) && tttCount(was, TTT_NONE) == 0 && x == 0) note[x].crossed = 1;
    if (changed) rk[x] = 0;                             // something has come of the friend: the last move is not sent again
    if (back) { voids++; send(x, back, was); }
  }
  // Plain: hands toy x the message at the head of its queue. False: none was waiting.
  bool deliver(int x) {
    if (q[x].empty()) return false;
    TdMsg m = q[x].front(); q[x].pop_front();
    take(x, m);
    return true;
  }
  // Through the relay: one check-in by toy x. The relay stores what x sends (five at most), then hands over up to
  // six of what waits for x and deletes them, in that one request. TD_FINE: the answer arrives; x's outbox is
  // cleared of what was taken and x takes in what was handed over, in order. TD_ANSWER_LOST: the relay did all
  // that, but the answer never reached x: the messages handed over are gone for good, and x, having heard nothing,
  // keeps its outbox and sends it all again next time. TD_TIMED_OUT: x gave up after the relay had stored what it
  // sent and before anything was handed over: nothing is lost, and x sends it all again next time.
  void checkIn(int x, int how) {
    size_t n = out[x].size() < 5 ? out[x].size() : 5;
    for (size_t i = 0; i < n; i++) q[1 - x].push_back(out[x][i]);
    if (how == TD_TIMED_OUT) { resent += (long)n; return; }
    std::vector<TdMsg> got;
    while (!q[x].empty() && got.size() < 6) { got.push_back(q[x].front()); q[x].pop_front(); }
    if (how == TD_ANSWER_LOST) { lost += (long)got.size(); resent += (long)n; return; }
    for (size_t i = 0; i < n; i++) if (rk[x] && out[x][i].kind == rk[x]) rgone[x] = true;
    out[x].erase(out[x].begin(), out[x].begin() + (long)n);
    for (auto& m : got) take(x, m);
  }
  // Everything on its way arrives, and whatever that calls for too
  void drain() {
    for (int n = 0; n < 2000 && !quiet(); n++) {
      if (viaRelay) { checkIn(n & 1, TD_FINE); }
      else if (!deliver(n & 1)) deliver(1 - (n & 1));
    }
  }
  int freeSquare(int x) const { int f[9], n = 0; for (int i = 0; i < 9; i++) if (g[x].sq[i] == TTT_NONE) f[n++] = i; return n ? f[tdRn((uint32_t)n)] : -1; }
  // Stuck: a game is going on at least one toy, and neither toy believes it is its own move. Nothing more will be
  // sent unless a child starts over.
  bool stuck() const { return (tttGoing(g[0]) || tttGoing(g[1])) && tttTurn(g[0]) != TTT_MINE && tttTurn(g[1]) != TTT_MINE; }
  // A child's way out, from wherever the two toys stand: start a game and take a square (the toy sends that
  // move again by itself while it hears nothing), and if that did not give the two the same game, start once
  // more. Everything arrives. True: after that both have the same game going.
  bool wayOut(int x, bool sendsAgain = true) {
    TdWorld w = *this; w.drain();
    w.start(x); w.drain();
    int q0 = w.freeSquare(x); if (tttTurn(w.g[x]) == TTT_MINE && q0 >= 0) w.move(x, q0);
    w.drain();
    for (int i = 0; sendsAgain && i < 3 && !(tdMirror(w.g[0], w.g[1]) && tttGoing(w.g[x])); i++) { w.again(x); w.drain(); }
    if (!(tdMirror(w.g[0], w.g[1]) && tttGoing(w.g[x]))) { w.start(x); w.drain(); }
    return tdMirror(w.g[0], w.g[1]) && tttGoing(w.g[0]) && tttGoing(w.g[1]) && w.quiet();
  }
};
struct TdTally {
  long steps = 0, starts = 0, bothStart = 0, moves = 0, arrived = 0, checkIns = 0, quietTimes = 0, finished = 0, wins[2] = { 0, 0 }, draws = 0;
  long apart = 0, apartOwnTurn = 0, stuck = 0, stuckBoth = 0, stuckForGood = 0, unsound = 0, settled = 0, settleTried = 0, wayOutTried = 0, wayOutFailed = 0, wayOutBare = 0, longest = 0;
  std::string firstApart, firstStuck;
};
// What the dice may do. lost, timedOut: chances in a thousand, for each check-in, that its answer is lost on the
// way back, or that it times out after the relay stored what it sent (through the relay only). movesOnly: only a
// check-in that carries moves and nothing else may time out. inTurn: children who never start while anything is
// going or on its way (so that no two starts ever cross).
// again: a toy that waits sends its last move again, up to three times, at moments of the dice's choosing. taps:
// children who never start over in the middle of a game, and whose start and first move are one tap (as on the
// board), often both at the same moment.
struct TdDice { int lost = 0, timedOut = 0; bool movesOnly = false, inTurn = false, again = false, taps = false; };
// Random play until this many games have been played to their end on both toys.
static void tdPlay(TdWorld& w, TdTally& t, long games, const TdDice& d, long maxSteps) {
  bool wasOver = false;
  int mood = 0; long moodLeft = 0, cap = 3;
  while (t.finished < games && t.steps < maxSteps) {
    t.steps++;
    // The weather the messages travel in changes every so often: 0 brisk, 1 slow in one direction, 2 slow in both
    // (many on their way at once, so that starts and moves cross), 3 restless (much starting over). cap: how many
    // may be on their way before the children wait for one to arrive.
    if (moodLeft-- <= 0) { mood = (int)tdRn(4); moodLeft = 20 + tdRn(300); cap = mood == 2 ? 5 + (long)tdRn(6) : 1 + (long)tdRn(4); }
    int x = (int)tdRn(2);
    int r = (int)tdRn(100);
    if (w.flying() >= cap) r = 0;
    if (r < (mood == 2 ? 12 : 40)) {                     // a message arrives, or a toy checks in
      int to = (mood == 1) ? (tdRn(8) ? 0 : 1) : (int)tdRn(2);
      if (w.viaRelay) {
        if (w.out[to].empty() && w.q[to].empty()) to = 1 - to;
        int how = TD_FINE;
        bool onlyMoves = !w.out[to].empty();
        for (auto& m : w.out[to]) if (m.kind < 20 || m.kind > 55) onlyMoves = false;
        if (d.lost && (int)tdRn(1000) < d.lost) how = TD_ANSWER_LOST;
        else if (d.timedOut && (int)tdRn(1000) < d.timedOut && (!d.movesOnly || onlyMoves)) how = TD_TIMED_OUT;
        w.checkIn(to, how); t.checkIns++;
      } else {
        if (w.q[to].empty()) to = 1 - to;
        if (w.deliver(to)) t.arrived++;
      }
    } else if (r < 86) {                                 // a move, now and then one that is not allowed
      if (tdRn(12) == 0) { TttGame was = w.g[x]; int q = (int)tdRn(9); if (!(tttTurn(was) == TTT_MINE && was.sq[q] == TTT_NONE)) { long n = w.flying(); if (w.move(x, q) || memcmp(&was, &w.g[x], sizeof(was)) || w.flying() != n) t.unsound++; } }
      else if (tttTurn(w.g[x]) == TTT_MINE && w.room(x)) { if (w.move(x, w.freeSquare(x))) t.moves++; else t.unsound++; }
    } else if (r >= 94 && d.again) { w.again(x);         // its last move again, if it is still waiting
    } else if (r < 94) {                                 // a start: when nothing is going, and now and then in the middle of a game
      if (d.taps) {
        if (!tttGoing(w.g[x]) && w.start(x)) {
          t.starts++; if (w.move(x, w.freeSquare(x))) t.moves++;
          if (tdRn(2) == 0 && !tttGoing(w.g[1 - x]) && w.start(1 - x)) { t.starts++; t.bothStart++; if (w.move(1 - x, w.freeSquare(1 - x))) t.moves++; }
        }
      }
      else if (d.inTurn) { if (w.quiet() && !tttGoing(w.g[0]) && !tttGoing(w.g[1]) && w.start(x)) { t.starts++; if (tdRn(2) == 0 && w.move(x, w.freeSquare(x))) t.moves++; } }
      else if ((!tttGoing(w.g[x]) || tdRn(mood == 3 ? 3 : 14) == 0) && w.start(x)) {
        t.starts++;
        if (tdRn(3) == 0 && (!tttGoing(w.g[1 - x]) || tdRn(3) == 0) && w.start(1 - x)) { t.starts++; t.bothStart++; }   // and the other at the same moment
        if (tdRn(2) == 0 && w.move(x, w.freeSquare(x))) t.moves++;                                                     // its first move straight after
      }
    }
    if (!tttSound(w.g[0]) || !tttSound(w.g[1])) t.unsound++;
    if (w.flying() > t.longest) t.longest = w.flying();
    if (!w.quiet()) continue;
    t.quietTimes++;
    bool same = tdMirror(w.g[0], w.g[1]);
    bool over = same && w.g[0].first != TTT_NONE && w.g[0].over != TTT_PLAYING;
    if (over && !wasOver) { t.finished++; if (w.g[0].over == TTT_WON) t.wins[0]++; else if (w.g[0].over == TTT_LOST) t.wins[1]++; else t.draws++; }
    wasOver = over;
    if (w.stuck()) {
      if (!t.stuck++) t.firstStuck = tdShow(w.g[0]) + " | " + tdShow(w.g[1]);
      if (tttGoing(w.g[0]) && tttGoing(w.g[1])) t.stuckBoth++;
      if (!(d.again && (w.canAgain(0) || w.canAgain(1)))) t.stuckForGood++;   // (no move is left to be sent again either)
    }
    if (!same) {
      t.apart++;
      if (t.firstApart.empty()) t.firstApart = tdShow(w.g[0]) + " | " + tdShow(w.g[1]);
      if (tttTurn(w.g[0]) == TTT_MINE || tttTurn(w.g[1]) == TTT_MINE) t.apartOwnTurn++;
      // Whichever of them moves next, and wherever: once that has arrived, either the game is off on both
      // toys, or both have the same game
      for (int y = 0; y < 2; y++) if (tttTurn(w.g[y]) == TTT_MINE) for (int q = 0; q < 9; q++) if (w.g[y].sq[q] == TTT_NONE) {
        TdWorld c = w; c.move(y, q); c.drain(); t.settleTried++;
        if ((tdVoid(c.g[0]) && tdVoid(c.g[1])) || tdMirror(c.g[0], c.g[1])) t.settled++;
      }
    }
    if (tdRn(40) == 0) for (int y = 0; y < 2; y++) { t.wayOutTried++; if (!w.wayOut(y)) t.wayOutFailed++; if (!w.wayOut(y, false)) t.wayOutBare++; }
  }
}
static bool tdSafe(const TdWorld& w, const TdTally& t, long games, const char* what) {
  bool ok = t.finished >= games && t.unsound == 0 && t.stuck == 0 && t.apartOwnTurn == t.apart && t.settled == t.settleTried && t.wayOutFailed == 0 && t.wayOutTried > 100;
  if (!ok) printf("      %s: finished %ld, unsound %ld, stuck %ld (%s), apart %ld of them with a move to make %ld, settled %ld of %ld, way out failed %ld of %ld, VOIDs %ld\n",
                  what, t.finished, t.unsound, t.stuck, t.firstStuck.c_str(), t.apart, t.apartOwnTurn, t.settled, t.settleTried, t.wayOutFailed, t.wayOutTried, w.voids);
  return ok;
}

static void t_td_two_toys() {
  tdSeed = 20261224u;
  TdWorld w; TdTally t; TdDice none;
  tdPlay(w, t, 24000, none, 40000000L);
  printf("    (two toys, nothing lost: %ld games played to the end (the lower unit won %ld, the higher %ld, %ld drawn), %ld starts (%ld of them both at once), %ld moves, "
         "%ld messages, at most %ld on their way at once; %ld quiet moments, at %ld of them the boards differed; %ld moves did not fit, %ld VOIDs; "
         "%ld moves landed in a newer game than the one they were made in)\n",
         t.finished, t.wins[0], t.wins[1], t.draws, t.starts, t.bothStart, t.moves, t.arrived, t.longest, t.quietTimes, t.apart, w.misfits, w.voids, w.strangers);
  CHECK(t.finished >= 20000, "at least 20,000 games were played to their end, with random play, starts at the same moment, starting over mid-game and messages held up at random");
  CHECK(t.unsound == 0, "no board was ever one that the rules cannot make, and a move not allowed never changed or sent anything");
  CHECK(t.stuck == 0, "never, with nothing on its way, was a game going that neither toy believed was its own move");
  if (t.stuck) printf("      stuck: %s\n", t.firstStuck.c_str());
  // What the contract's rules leave open, with nothing lost: a start can cross a start, or a move, in an order
  // that leaves the two boards different for a while (docs/tictactoe.md says as much: "in an unlucky order"), and
  // a move made in the old game can land in the new one when the count of squares happens to agree. It is never
  // a dead end: one of the two believes it is its move, and whatever that move is, the two are in step after it.
  CHECK(t.apart > 0 && t.apart * 10 < t.quietTimes && w.strangers > 0, "(the boards do differ now and then when starts cross: at fewer than one quiet moment in ten, with children who start over far more than children do)");
  CHECK(t.apartOwnTurn == t.apart, "whenever the two boards differ with nothing on its way, at least one toy believes it is its own move");
  CHECK(t.settleTried > 0 && t.settled == t.settleTried, "and whichever square it then takes, the game ends in VOID on both sides or the two have the same game again: every such move was tried");
  if (t.apart) printf("      (the first time they differed: %s)\n", t.firstApart.c_str());
  CHECK(t.wayOutTried > 1000 && t.wayOutFailed == 0, "and from anywhere, a child who starts a game and takes a square (and starts once more if that came to nothing) has a game both toys agree on");
  // other dice
  for (uint32_t seed : { 7u, 99991u, 4242u }) {
    tdSeed = seed; TdWorld w2; TdTally t2;
    tdPlay(w2, t2, 4000, none, 10000000L);
    CHECK(tdSafe(w2, t2, 4000, "other dice"), "the same with other dice (4,000 more games)");
  }
  // and the same through the relay: outboxes, check-ins, up to six taken in at a time
  { tdSeed = 5150u; TdWorld w3; w3.viaRelay = true; TdTally t3;
    tdPlay(w3, t3, 20000, none, 40000000L);
    printf("    (the same through the relay's check-ins: %ld games, %ld starts, %ld moves, %ld check-ins; boards differing at %ld of %ld quiet moments; %ld moves did not fit, %ld VOIDs)\n",
           t3.finished, t3.starts, t3.moves, t3.checkIns, t3.apart, t3.quietTimes, w3.misfits, w3.voids);
    CHECK(tdSafe(w3, t3, 20000, "through the relay"), "20,000 more games with every message waiting in an outbox for its toy's check-in, and taken in six at a time: the same holds"); }
}

// A message that arrives twice: a check-in that timed out after the relay had stored what it carried, so the toy
// sends its whole outbox again. Nothing is lost in these runs.
static void t_td_two_toys_twice() {
  // moves alone, between children who never start while anything is going: a repeat is never anything but a repeat
  { tdSeed = 8086u; TdWorld w; w.viaRelay = true; TdTally t; TdDice d; d.timedOut = 250; d.movesOnly = true; d.inTurn = true;
    tdPlay(w, t, 20000, d, 60000000L);
    printf("    (moves alone sent twice: %ld games, %ld moves, %ld check-ins, %ld messages sent a second time, %ld moves ignored as repeats; %ld VOIDs, %ld moves that did not fit, boards differing at %ld of %ld quiet moments)\n",
           t.finished, t.moves, t.checkIns, w.resent, w.repeats, w.voids, w.misfits, t.apart, t.quietTimes);
    CHECK(t.finished >= 20000 && w.resent > 20000 && w.repeats > 20000, "20,000 games in which one check-in in four that carries moves is sent a second time");
    CHECK(w.voids == 0 && w.misfits == 0, "a move that arrives twice never produces a VOID: it is ignored, before the answer to it or after");
    CHECK(t.apart == 0 && t.stuck == 0 && t.unsound == 0 && w.strangers == 0, "and at every quiet moment the two boards are mirror images"); }
  // anything sent twice, starts too, among children who start whenever they like
  { tdSeed = 6502u; TdWorld w; w.viaRelay = true; TdTally t; TdDice d; d.timedOut = 150;
    tdPlay(w, t, 20000, d, 60000000L);
    printf("    (anything sent twice: %ld games, %ld starts, %ld moves, %ld check-ins, %ld messages sent a second time, %ld moves ignored as repeats; %ld moves did not fit, %ld VOIDs; boards differing at %ld of %ld quiet moments, stuck at %ld)\n",
           t.finished, t.starts, t.moves, t.checkIns, w.resent, w.repeats, w.misfits, w.voids, t.apart, t.quietTimes, t.stuck);
    CHECK(w.resent > 20000, "20,000 games in which one check-in in seven, whatever it carries, is sent a second time");
    CHECK(tdSafe(w, t, 20000, "anything twice"), "a start that arrives twice can cost the game (VOID on both sides), but never leaves the two toys stuck, and never apart without one of them having a move that puts them in step"); }
  // by hand
  { TdWorld c; c.start(0); c.move(0, 4); c.drain(); c.move(1, 0);
    TdMsg m = c.q[0].front(); c.deliver(0); c.take(0, m);
    CHECK(c.repeats == 1 && c.voids == 0 && tdMirror(c.g[0], c.g[1]) && c.g[0].sq[0] == TTT_THEIRS, "a move delivered twice running: the second is ignored");
    c.move(0, 8); c.take(0, m); c.drain();
    CHECK(c.repeats == 2 && c.voids == 0 && tdMirror(c.g[0], c.g[1]) && tttTurn(c.g[1]) == TTT_MINE, "and so is one that comes again after this toy has answered it");
    c.move(1, 1); c.drain(); c.move(0, 2); c.drain(); c.take(0, m); c.drain();
    CHECK(c.voids > 0 && tdVoid(c.g[0]) && tdVoid(c.g[1]), "one that comes again later than that is no repeat the rules know: it does not fit, and the game is off on both sides"); }
  { TdWorld c; c.start(0); TdMsg m = c.q[1].front(); c.deliver(1); c.take(1, m); c.move(0, 4); c.drain();
    CHECK(tdMirror(c.g[0], c.g[1]) && c.g[1].sq[4] == TTT_THEIRS && c.voids == 0, "a start delivered twice running is the same start"); }
  { TdWorld c; c.viaRelay = true; c.start(0); c.move(0, 4); c.checkIn(0, TD_TIMED_OUT); c.checkIn(1, TD_FINE); c.move(1, 0); c.checkIn(1, TD_FINE);
    c.checkIn(0, TD_FINE);                              // A sends NEW and its move again, and gets B's answer
    c.checkIn(1, TD_FINE);                              // B gets the start again: its board is cleared, its own answer with it
    CHECK(!tdMirror(c.g[0], c.g[1]) && tttTurn(c.g[0]) == TTT_MINE && tttTurn(c.g[1]) == TTT_MINE && c.quiet(), "(a start and its move sent twice, the friend having answered in between: the friend's board is back at the first move, and each believes it is its move)");
    TdWorld a = c; a.move(0, 8); a.drain();
    TdWorld b = c; b.move(1, 0); b.drain();
    TdWorld b2 = c; b2.move(1, 5); b2.drain();
    CHECK(tdVoid(a.g[0]) && tdVoid(a.g[1]) && tdMirror(b.g[0], b.g[1]) && tttGoing(b.g[0]) && tdVoid(b2.g[0]) && tdVoid(b2.g[1]),
          "whoever moves next: the game is off on both sides, or (the friend takes the same square again) they are in step"); }
}

static void t_td_two_toys_lossy() {
  tdSeed = 31337u;
  TdWorld w; w.viaRelay = true; TdTally t; TdDice d; d.lost = 40;
  tdPlay(w, t, 20000, d, 80000000L);                   // one answer in twenty-five lost: what was in it is gone, and what the toy sent goes again
  printf("    (two toys, answers lost: %ld games played to the end, %ld starts, %ld moves, %ld check-ins, %ld messages lost for good, %ld sent a second time, %ld moves ignored as repeats; "
         "%ld quiet moments, boards differing at %ld, stuck at %ld (both believing a game is going: %ld); %ld moves did not fit, %ld VOIDs; %ld moves were taken into a board they were not made on)\n",
         t.finished, t.starts, t.moves, t.checkIns, w.lost, w.resent, w.repeats, t.quietTimes, t.apart, t.stuck, t.stuckBoth, w.misfits, w.voids, w.strangers);
  CHECK(t.finished >= 20000 && w.lost > 3000 && w.resent > 3000, "20,000 games played to the end with thousands of messages lost for good in lost answers, and thousands sent twice");
  CHECK(t.unsound == 0, "whatever is lost or doubled, no board is ever one that the rules cannot make");
  CHECK(w.voids <= w.misfits + 2 * t.starts, "VOID never feeds on itself: there are no more of them than moves that did not fit plus games started");
  CHECK(t.wayOutTried > 1000 && t.wayOutFailed == 0, "and from wherever losses left the two toys, a child who starts a game and takes a square (and starts once more if that came to nothing) has a game both toys agree on");
  // What a lost message can still do, and no rule can see (reported, not hidden): a lost move leaves both waiting
  // until someone starts over, and a lost start can let a move into the old board when the count of squares
  // happens to agree modulo 4.
  CHECK(t.stuck > 0, "(a lost move does leave both toys waiting for each other, until a child starts over: that is in the nature of a lost message)");
  // A move that reaches a board it does not fit is always answered, and when the answers get through both are clear
  { TdWorld c; c.start(0); c.move(0, 4); c.drain(); c.move(1, 0); c.q[0].clear();                      // B's reply is lost
    c.start(1); c.q[0].clear();                                                                        // and so is B's "start over"
    c.move(1, 8); c.drain();                                                                           // B's first move in the new game reaches A's old board
    CHECK(tdVoid(c.g[0]) && tdVoid(c.g[1]) && c.misfits == 1, "a move that reaches a board it does not fit ends the game on both sides"); }
  // the lost answer itself, through the relay: what the toy was sending arrives twice, what it was to get never does
  { TdWorld c; c.viaRelay = true; c.start(0); c.move(0, 4); c.checkIn(0, TD_FINE); c.checkIn(1, TD_FINE); c.move(1, 0); c.checkIn(1, TD_FINE);
    c.move(1, 0);                                       // (not allowed: nothing happens)
    c.checkIn(0, TD_ANSWER_LOST);                       // B's move was handed to A, and never arrived
    CHECK(c.lost == 1 && c.quiet() && c.stuck() && tttTurn(c.g[0]) == TTT_THEIRS && tttTurn(c.g[1]) == TTT_THEIRS, "(an answer lost with a move in it: each toy now waits for the other, and no message is on its way to say so)");
    CHECK(c.wayOut(0) && c.wayOut(1), "(either child starting over puts it right)"); }
}

// The shortest way to two toys stuck for good under the contract's rules alone, found by searching every order of
// events (it is in the firmware's comment on tttCoreGot), and the same events with the firmware's one addition.
static void tdShortest(TdWorld& w) {
  w.start(0); w.move(0, 0); w.start(0);                 // A starts, takes a square, starts over
  w.deliver(1);                                         // B gets NEW
  w.start(1);                                           // B starts over too
  w.deliver(0);                                         // A gets B's AGAIN: A moves first and its board is empty, so A (lower) keeps its own
  w.deliver(1);                                         // B gets A's first move, which no longer fits: B clears and says VOID
  w.deliver(0);                                         // A gets VOID and clears
  w.deliver(1);                                         // B gets A's AGAIN and takes it up
}
// The shortest way to two toys stuck for good when a repeat is told by the contract's words alone (a square that
// is already theirs, and a count one OR two less than the squares now taken), with nothing lost and nothing sent
// twice: fourteen events in which each toy starts over across the other, and each then takes the square it took
// before. The firmware asks which of the two it must be (one less if they moved last, two if this toy has
// answered since), and so does not take these two moves for repeats.
static void tdFourteen(TdWorld& w) {
  w.start(0); w.start(0); w.move(0, 0);                 // A starts, starts over, takes square 0
  w.deliver(1);                                         // B gets NEW
  w.start(1);                                           // B starts over
  w.deliver(0);                                         // A gets B's AGAIN; its board is not empty, so it takes B's up
  w.move(1, 1);                                         // B takes square 1
  w.deliver(0);                                         // A gets it: B's first move
  w.move(0, 0);                                         // A takes square 0 again, as the second to move
  w.deliver(1);                                         // B gets A's AGAIN; its board is not empty, so it takes A's up
  w.deliver(1);                                         // B gets A's first move of long ago (square 0, none taken): it fits
  w.move(1, 1);                                         // B takes square 1 again, as the second to move
  w.deliver(0);                                         // A gets "square 1, one taken": square 1 is already theirs, two are taken
  w.deliver(1);                                         // B gets "square 0, one taken": square 0 is already theirs, two are taken
}
// Every state two toys can reach with at most `flying` messages on their way in each direction, each move being
// onto one of the `squares` lowest free squares, and each move sent again up to `again` times. Counts the quiet
// states, those among them that are stuck, those where the boards differ, and those of the last where some move
// by a toy whose turn it is leaves them neither in step nor both with no game ("unsettled").
struct TdSearch { bool answerVoid = true, looseRepeat = false, notes = true; int flying = 3, squares = 1, again = 0; long states = 0, quietStates = 0, stuck = 0, apart = 0, unsettled = 0; };
static void tdEveryOrder(TdSearch& f) {
  auto key = [](const TdWorld& w) {
    std::string k;
    for (int x = 0; x < 2; x++) {
      k.append((const char*)w.g[x].sq, 9); k += (char)w.g[x].first; k += (char)w.g[x].over; k += (char)w.note[x].crossed; k += (char)w.note[x].had; k += (char)w.rk[x]; k += (char)w.rn[x];
      k += '|'; for (auto& m : w.q[x]) k += (char)m.kind; k += '|';
    }
    return k;
  };
  std::set<std::string> seen; std::deque<TdWorld> todo;
  TdWorld w0; w0.answerVoid = f.answerVoid; w0.looseRepeat = f.looseRepeat; w0.notes = f.notes; w0.againMost = f.again;
  seen.insert(key(w0)); todo.push_back(w0);
  f.states = f.quietStates = f.stuck = f.apart = f.unsettled = 0;
  auto add = [&](const TdWorld& n) { if (seen.insert(key(n)).second) todo.push_back(n); };
  while (!todo.empty() && seen.size() < 3000000) {
    TdWorld w = todo.front(); todo.pop_front(); f.states++;
    if (w.quiet()) {
      f.quietStates++; if (w.stuck()) f.stuck++;
      if (!tdMirror(w.g[0], w.g[1])) {
        f.apart++;
        bool all = true;
        for (int y = 0; y < 2; y++) if (tttTurn(w.g[y]) == TTT_MINE) for (int q = 0; q < 9; q++) if (w.g[y].sq[q] == TTT_NONE) {
          TdWorld c = w; c.move(y, q); c.drain();
          if (!((tdVoid(c.g[0]) && tdVoid(c.g[1])) || tdMirror(c.g[0], c.g[1]))) all = false;
        }
        if (!all) f.unsettled++;
      }
    }
    for (int x = 0; x < 2; x++) {
      if ((int)w.q[1 - x].size() < f.flying) {
        { TdWorld n = w; n.start(x); add(n); }
        if (tttTurn(w.g[x]) == TTT_MINE) for (int q = 0, tried = 0; q < 9 && tried < f.squares; q++) if (w.g[x].sq[q] == TTT_NONE) { TdWorld n = w; n.move(x, q); add(n); tried++; }
        if (w.canAgain(x)) { TdWorld n = w; n.again(x); add(n); }
      }
      if (!w.q[x].empty()) { TdWorld n = w; n.deliver(x); if ((int)n.q[1 - x].size() <= f.flying + 1) add(n); }
    }
  }
}
static void t_td_two_toys_stuck() {
  { TdWorld w; w.answerVoid = false; tdShortest(w);
    CHECK(w.quiet() && tdVoid(w.g[0]) && tttGoing(w.g[1]) && w.g[1].first == TTT_THEIRS && w.stuck(),
          "(by the contract's rules alone, nine events with nothing lost leave B waiting for A's first move in a game A no longer has)");
    TdWorld v; v.answerVoid = false;
    v.start(0); v.move(0, 0); v.start(0); v.deliver(1); v.start(1); v.deliver(0); v.deliver(1); v.deliver(0); v.start(1); v.deliver(0); v.deliver(1);
    CHECK(v.quiet() && tttGoing(v.g[0]) && tttGoing(v.g[1]) && v.g[0].first == TTT_THEIRS && v.g[1].first == TTT_THEIRS && v.stuck(),
          "(and with one more start, each toy waits for the other's first move: both believe a game is going, and neither will ever move)"); }
  { TdWorld w; tdShortest(w); w.drain();
    CHECK(w.quiet() && tdVoid(w.g[0]) && tdVoid(w.g[1]) && !w.stuck(), "the same nine events on the firmware: the VOID is answered, and both toys are clear");
    TdWorld v;
    v.start(0); v.move(0, 0); v.start(0); v.deliver(1); v.start(1); v.deliver(0); v.deliver(1); v.deliver(0); v.start(1); v.deliver(0); v.deliver(1); v.drain();
    CHECK(v.quiet() && tdVoid(v.g[0]) && tdVoid(v.g[1]), "and the eleven: both clear, and either can start a new game");
    CHECK(v.start(1) && (v.drain(), tdMirror(v.g[0], v.g[1])) && tttGoing(v.g[0]), "(which then is one game on both)"); }
  // the repeat, told loosely and told as the firmware tells it
  { TdWorld w; w.looseRepeat = true; tdFourteen(w);
    CHECK(w.quiet() && w.stuck() && tttGoing(w.g[0]) && tttGoing(w.g[1]) && w.repeats == 2 && w.voids == 0 && tttTurn(w.g[0]) == TTT_THEIRS && tttTurn(w.g[1]) == TTT_THEIRS,
          "(a repeat told by \"one or two less\" alone: fourteen events, nothing lost and nothing sent twice, and two moves that are no repeats are ignored as repeats; each toy waits for the other)");
    TdWorld v; tdFourteen(v); v.drain();
    CHECK(v.quiet() && !v.stuck() && v.repeats == 0 && tdVoid(v.g[0]) && tdVoid(v.g[1]), "the same fourteen events on the firmware: neither move is taken for a repeat, they do not fit, and the game is off on both sides"); }
  { TdSearch f; f.answerVoid = false; f.notes = false; tdEveryOrder(f);
    printf("    (every order of events, up to three messages on their way in each direction: by the contract alone %ld states, %ld quiet, %ld of them stuck", f.states, f.quietStates, f.stuck);
    CHECK(f.states > 50000 && f.stuck > 0, "searching every order of events, the contract's rules alone do reach toys stuck for good"); }
  { TdSearch f; tdEveryOrder(f);
    printf("; on the firmware %ld states, %ld quiet, %ld stuck, %ld with boards that differ, %ld of those unsettled)\n", f.states, f.quietStates, f.stuck, f.apart, f.unsettled);
    CHECK(f.states > 50000 && f.quietStates >= 20 && f.stuck == 0, "and on the firmware (a VOID answered, a move expected after an ignored NEW, a late copy known), no order of events at all leaves them stuck");
    CHECK(f.unsettled == 0, "nor apart in a way that a move by the toy whose turn it is does not settle (VOID on both, or one game on both)"); }
  { TdSearch f; f.flying = 2; f.squares = 2; tdEveryOrder(f);
    printf("    (the same with two squares to choose from and up to two on their way: %ld states, %ld quiet, %ld stuck, %ld differ, %ld unsettled", f.states, f.quietStates, f.stuck, f.apart, f.unsettled);
    CHECK(f.states > 100000 && f.stuck == 0 && f.unsettled == 0, "nor with a choice of squares, so that a toy can take the square it took before");
    TdSearch g; g.flying = 2; g.squares = 2; g.looseRepeat = true; tdEveryOrder(g);
    printf("; with repeats told loosely %ld states, %ld quiet, %ld stuck)\n", g.states, g.quietStates, g.stuck);
    CHECK(g.stuck > 0, "(where telling a repeat loosely does leave them stuck)"); }
  // and with each move sent again while its toy waits
  { TdSearch f; f.flying = 2; f.squares = 1; f.again = 3; tdEveryOrder(f);
    printf("    (with every move sent again up to three times, two on their way: %ld states, %ld quiet, %ld stuck, %ld differ, %ld unsettled", f.states, f.quietStates, f.stuck, f.apart, f.unsettled);
    CHECK(f.states > 100000 && f.stuck == 0 && f.unsettled == 0, "every order of events with each move sent again up to three times: never stuck, never apart beyond the next move");
    TdSearch g; g.flying = 2; g.squares = 2; g.again = 1; tdEveryOrder(g);
    printf("; two squares and one sending again: %ld states, %ld quiet, %ld stuck, %ld differ, %ld unsettled)\n", g.states, g.quietStates, g.stuck, g.apart, g.unsettled);
    CHECK(g.states > 100000 && g.stuck == 0 && g.unsettled == 0, "the same with a choice of squares"); }
}

// ---------- both tap at once (v0.11.22, from review) ----------
// With no game, a child's first tap sends the start and the first move together. Two children side by side tap
// within the seconds a message takes: four messages cross. In whatever order they arrive, the result is one game
// on both toys, the lower unit's, with its first move in it, the higher to move, and no VOID from anyone.
static bool tdBothTap(int sqA, int sqB, bool afterAGame, int order, std::string& why) {
  TdWorld w;
  if (afterAGame) {                                     // a game played to its end first: A wins with the top row
    w.start(0); w.move(0, 0); w.drain(); w.move(1, 3); w.drain(); w.move(0, 1); w.drain(); w.move(1, 4); w.drain(); w.move(0, 2); w.drain();
    if (w.g[0].over != TTT_WON || !tdMirror(w.g[0], w.g[1])) { why = "the game before did not end"; return false; }
  }
  long voids0 = w.voids;
  w.start(0); w.move(0, sqA); w.start(1); w.move(1, sqB);
  if (w.q[0].size() != 2 || w.q[1].size() != 2 || w.q[0][0].kind != MK_TTT_NEW || w.q[1][0].kind != MK_TTT_NEW) { why = "not two NEWs and two moves"; return false; }
  // the six orders in which two messages for A and two for B can arrive
  static const char* const ORDERS[6] = { "AABB", "ABAB", "ABBA", "BAAB", "BABA", "BBAA" };
  for (const char* p = ORDERS[order]; *p; p++) w.deliver(*p == 'A' ? 0 : 1);
  bool ok = w.quiet() && w.voids == voids0 && w.misfits == 0 && tdMirror(w.g[0], w.g[1]) && w.g[0].first == TTT_MINE && tttGoing(w.g[0]) &&
            tttCount(w.g[0], TTT_NONE) == 1 && w.g[0].sq[sqA] == TTT_MINE && tttTurn(w.g[1]) == TTT_MINE && w.crossedDrops == 1;
  if (!ok) why = std::string(ORDERS[order]) + ": " + tdShow(w.g[0]) + " | " + tdShow(w.g[1]) + (w.quiet() ? "" : " (not quiet)") + ", VOIDs " + std::to_string(w.voids - voids0);
  return ok;
}
static void t_td_two_toys_taps() {
  // by the rules alone, as they were before: the lower unit says VOID, and both boards are wiped
  { TdWorld w; w.notes = false; w.start(0); w.move(0, 4); w.start(1); w.move(1, 0); w.drain();
    CHECK(tdVoid(w.g[0]) && tdVoid(w.g[1]) && w.voids == 2, "(without the new rule: both tap at once, the higher unit's first move does not fit, VOID and its answer, and both boards are wiped)");
    w.start(0); w.move(0, 4); w.start(1); w.move(1, 0); w.drain();
    CHECK(tdVoid(w.g[0]) && tdVoid(w.g[1]), "(and the same again when both tap again)"); }
  int right = 0, tried = 0; std::string first;
  for (int after = 0; after < 2; after++) for (int a = 0; a < 9; a++) for (int b = 0; b < 9; b++) for (int o = 0; o < 6; o++) {
    std::string why; tried++;
    if (tdBothTap(a, b, after == 1, o, why)) right++; else if (first.empty()) first = "squares " + std::to_string(a) + " and " + std::to_string(b) + (after ? ", after a game" : "") + ", " + why;
  }
  if (!first.empty()) printf("      %s\n", first.c_str());
  CHECK(tried == 972 && right == tried, "both tap at once, on any two squares (the same one too), with no game or after a finished one, the four messages arriving in each of their six orders: one game on both toys, the lower unit's, with its first move in it, the higher to move, and no VOID from anyone");
  // the pieces of the rule
  { TttGame g = tdBlank(); TttNote n = { 0, 0 };
    tttCoreStart(g, n); tttCoreMove(g, 4);
    CHECK(tttCoreGot(g, n, MK_TTT_NEW, true) == 0 && n.crossed == 1 && g.sq[4] == TTT_MINE, "(the lower unit ignores a NEW that crossed its own, and now expects that start's first move)");
    TttGame was = g;
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 0), true) == 0 && memcmp(&g, &was, sizeof(g)) == 0 && n.crossed == 0, "that move, which does not fit and says no square was taken, is dropped: nothing changes, no VOID");
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 0), true) == MK_TTT_VOID && tdVoid(g), "once only: the same move again, or another, does not fit, and the game is off"); }
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreStart(g, n); tttCoreMove(g, 4); tttCoreGot(g, n, MK_TTT_NEW, true);
    CHECK(tttCoreGot(g, n, tdMoveKind(2, 0), true) == MK_TTT_VOID && tdVoid(g) && n.crossed == 0, "a move that does not fit and says squares were taken is not that first move: VOID, as ever"); }
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreStart(g, n); tttCoreMove(g, 4); tttCoreGot(g, n, MK_TTT_NEW, true);
    CHECK(tttCoreGot(g, n, tdMoveKind(1, 0), true) == 0 && g.sq[0] == TTT_THEIRS && n.crossed == 0, "a move from them that fits ends the expecting");
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 1), true) == MK_TTT_VOID, "(after which a first move from nowhere does not fit)"); }
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreStart(g, n); tttCoreGot(g, n, MK_TTT_NEW, true);
    CHECK(n.crossed == 1 && tttCoreStart(g, n) == MK_TTT_AGAIN && n.crossed == 0, "so does this toy starting again");
    tttCoreGot(g, n, MK_TTT_NEW, true); CHECK(n.crossed == 1, "(expecting again)");
    tttCoreGot(g, n, MK_TTT_VOID, true); CHECK(n.crossed == 0, "and a VOID from them");
    tttCoreStart(g, n); tttCoreGot(g, n, MK_TTT_NEW, true); tttCoreMove(g, 0); tttCoreGot(g, n, MK_TTT_AGAIN, true);
    CHECK(n.crossed == 0 && g.first == TTT_THEIRS, "and a start of theirs that is taken up"); }
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreStart(g, n);
    CHECK(tttCoreGot(g, n, MK_TTT_NEW, false) == 0 && n.crossed == 0 && g.first == TTT_THEIRS, "the higher unit expects nothing: it takes the lower's start, and then its first move, which fits");
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 4), false) == 0 && g.sq[4] == TTT_THEIRS, "(it fits)"); }
  // an ignored AGAIN expects nothing (see the firmware's comment): the friend may have started over on purpose
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreStart(g, n);
    CHECK(tttCoreGot(g, n, MK_TTT_AGAIN, true) == 0 && n.crossed == 0 && g.first == TTT_MINE, "after an ignored AGAIN no first move is expected");
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 0), true) == MK_TTT_VOID && tdVoid(g), "and one that comes does not fit"); }
  // children who play game after game, each start a tap that is a start and a first move, half the time both at once
  { TdDice d; d.taps = true;
    tdSeed = 1701u; TdWorld w0; w0.notes = false; TdTally t0; tdPlay(w0, t0, 20000, d, 60000000L);
    tdSeed = 1701u; TdWorld w1; TdTally t1; tdPlay(w1, t1, 20000, d, 60000000L);
    printf("    (game after game, each start one tap, half of them both at once: before, %ld games took %ld starts and %ld VOIDs, boards differing at %ld of %ld quiet moments; "
           "now %ld starts (%ld both at once) and %ld VOIDs, differing at %ld of %ld; %ld first moves of a start that lost were dropped)\n",
           t0.finished, t0.starts, w0.voids, t0.apart, t0.quietTimes, t1.starts, t1.bothStart, w1.voids, t1.apart, t1.quietTimes, w1.crossedDrops);
    CHECK(tdSafe(w1, t1, 20000, "taps") && t1.wayOutBare == 0, "20,000 games begun by taps: never stuck, never apart beyond the next move, and a child's way out always works");
    CHECK(w1.voids == 0 && w1.misfits == 0 && t1.apart == 0 && w1.crossedDrops > 3000, "and with children who only ever tap squares, not one VOID and not one moment with boards that differ: every both-at-once start comes out as one game");
    CHECK(w0.voids > 6000 && t0.starts > t1.starts + 6000, "(where before, each of those cost a VOID and its answer, and two more taps)"); }
  // the same dice as the big run, with and without what is remembered beside the game
  { TdDice none;
    tdSeed = 20261224u; TdWorld w0; w0.notes = false; TdTally t0; tdPlay(w0, t0, 24000, none, 40000000L);
    tdSeed = 20261224u; TdWorld w1; TdTally t1; tdPlay(w1, t1, 24000, none, 40000000L);
    printf("    (the big run's children, who also start over mid-game: before %ld VOIDs and boards differing at %ld of %ld quiet moments; now %ld VOIDs and %ld of %ld)\n",
           w0.voids, t0.apart, t0.quietTimes, w1.voids, t1.apart, t1.quietTimes);
    CHECK(w1.voids < w0.voids && t0.wayOutBare == 0 && t1.wayOutBare == 0, "with restless children too there are fewer VOIDs than before, and a child's way out works without waiting for anything to be sent again"); }
  // why not after an ignored AGAIN as well: the higher unit can then tap for ever
  { TdWorld w; w.crossAgain = true;
    w.start(0); w.start(0); w.drain();                  // A, the lower unit, starts over and has not moved; B has taken that up
    CHECK(tdMirror(w.g[0], w.g[1]) && w.g[0].first == TTT_MINE && tttCount(w.g[0], TTT_NONE) == 0, "(A has started over and not yet moved; B has that game)");
    w.start(1); w.move(1, 4); w.drain();                // B starts over on purpose, to move first, and takes the middle
    CHECK(w.g[0].first == TTT_MINE && tttCount(w.g[0], TTT_NONE) == 0 && w.g[1].first == TTT_MINE && w.g[1].sq[4] == TTT_MINE && w.voids == 0 && w.crossedDrops == 1,
          "(were a first move expected after an ignored AGAIN as well: B starts over on purpose and takes a square; A drops it without a word, and B waits on a move A never took)");
    w.start(1); w.move(1, 4); w.drain(); w.start(1); w.drain();
    CHECK(!tdMirror(w.g[0], w.g[1]) && w.voids == 0, "(and whatever B taps after that changes nothing, until A's child moves)");
    TdWorld v;                                          // the firmware: the move does not fit, both are clear, and B's next tap is a new game
    v.start(0); v.start(0); v.drain(); v.start(1); v.move(1, 4); v.drain();
    CHECK(tdVoid(v.g[0]) && tdVoid(v.g[1]), "on the firmware that move does not fit: the game is off on both");
    v.start(1); v.move(1, 4); v.drain();
    CHECK(tdMirror(v.g[0], v.g[1]) && v.g[1].first == TTT_MINE && v.g[0].sq[4] == TTT_THEIRS, "and B's next tap starts a game both have, B moving first"); }
}

// ---------- the last move sent again while waiting (v0.11.22) ----------
static void t_td_two_toys_again() {
  // nothing lost: sending again changes nothing but the traffic
  { tdSeed = 2718u; TdWorld w; w.viaRelay = true; TdTally t; TdDice d; d.again = true;
    tdPlay(w, t, 20000, d, 60000000L);
    printf("    (moves sent again, nothing lost: %ld games, %ld starts, %ld moves, %ld of them sent again, %ld ignored as repeats, %ld dropped as late copies, %ld taken (into a board they were not made on: %ld); "
           "%ld VOIDs; boards differing at %ld of %ld quiet moments, stuck at %ld)\n",
           t.finished, t.starts, t.moves, w.agains, w.repeats, w.lateDrops, w.againTaken, w.againStrangers, w.voids, t.apart, t.quietTimes, t.stuck);
    CHECK(w.agains > 20000 && tdSafe(w, t, 20000, "again"), "20,000 games with moves sent again at every chance and nothing lost: never stuck, never apart beyond the next move");
    tdSeed = 2718u; TdWorld v; v.viaRelay = true; v.lateKnown = false; TdTally u; tdPlay(v, u, 20000, d, 60000000L);
    printf("    (the same without knowing a late copy: %ld VOIDs, %ld copies taken into a board they were not made on)\n", v.voids, v.againStrangers);
    CHECK(w.lateDrops > 100 && v.voids > w.voids, "a copy that reaches a friend who has since started a new game is known for a late copy and dropped, where it would otherwise call the new game off"); }
  // game after game by taps (the commonest thing children do), with the last move of each game sent again too
  { TdDice d; d.taps = true; d.again = true;
    tdSeed = 314159u; TdWorld w; w.viaRelay = true; TdTally t; tdPlay(w, t, 20000, d, 60000000L);
    tdSeed = 314159u; TdWorld v; v.viaRelay = true; v.lateKnown = false; TdTally u; tdPlay(v, u, 20000, d, 60000000L);
    printf("    (game after game by taps, moves sent again: %ld sent again, %ld late copies dropped, %ld taken into a newer game, %ld VOIDs, boards differing at %ld of %ld quiet moments; without knowing a late copy: %ld VOIDs, differing at %ld of %ld)\n",
           w.agains, w.lateDrops, w.againStrangers, w.voids, t.apart, t.quietTimes, v.voids, u.apart, u.quietTimes);
    CHECK(tdSafe(w, t, 20000, "taps, again"), "20,000 games begun by taps with every last move sent again: never stuck, never apart beyond the next move");
    CHECK(v.voids > 3 * (w.voids + 1), "(without knowing a late copy, the winning move sent again would call off the next game time after time)"); }
  // answers lost: how much sending again mends
  { TdDice d; d.lost = 40;
    tdSeed = 31337u; TdWorld w0; w0.viaRelay = true; TdTally t0; tdPlay(w0, t0, 20000, d, 80000000L);
    d.again = true;
    tdSeed = 31337u; TdWorld w1; w1.viaRelay = true; TdTally t1; tdPlay(w1, t1, 20000, d, 80000000L);
    printf("    (answers lost, one in twenty-five. Without sending again: %ld messages lost, stuck at %ld of %ld quiet moments (%.1f%%), boards differing at %ld. "
           "With the last move sent again: %ld lost, %ld sent again, %ld of those taken (%ld into a board they were not made on), stuck at %ld of %ld quiet moments (%.1f%%), with no move left to send again at %ld (%.1f%%), boards differing at %ld; VOIDs %ld then, %ld now)\n",
           w0.lost, t0.stuck, t0.quietTimes, 100.0 * (double)t0.stuck / (double)t0.quietTimes, t0.apart,
           w1.lost, w1.agains, w1.againTaken, w1.againStrangers, t1.stuck, t1.quietTimes, 100.0 * (double)t1.stuck / (double)t1.quietTimes, t1.stuckForGood, 100.0 * (double)t1.stuckForGood / (double)t1.quietTimes, t1.apart, w0.voids, w1.voids);
    CHECK(t0.finished >= 20000 && t1.finished >= 20000 && t1.unsound == 0 && t1.wayOutFailed == 0, "20,000 games with answers lost, with and without the last move sent again: boards always sound, and a child's way out always works");
    CHECK(w1.againTaken > 1000 && (double)t1.stuckForGood / (double)t1.quietTimes < 0.25 * (double)t0.stuck / (double)t0.quietTimes, "sending the last move again mends most of what a lost answer does: the share of quiet moments at which both wait for good falls to under a quarter of what it was"); }
  // by hand
  { TdWorld c; c.viaRelay = true; c.start(0); c.move(0, 4); c.checkIn(0, TD_FINE); c.checkIn(1, TD_FINE); c.move(1, 0); c.checkIn(1, TD_FINE);
    c.checkIn(0, TD_ANSWER_LOST);                       // B's move was handed to A, and never arrived
    CHECK(c.stuck() && c.quiet(), "(a move lost with an answer: each waits for the other)");
    CHECK(c.again(0) && c.again(1), "(each has heard nothing since its own last move, so each sends that again)");
    c.drain();
    CHECK(tdMirror(c.g[0], c.g[1]) && c.g[0].sq[0] == TTT_THEIRS && tttTurn(c.g[0]) == TTT_MINE && c.voids == 0 && c.againTaken == 1 && c.repeats == 1,
          "B's, which A never had, is taken (it fits, because nothing else changed on that board); A's, which B has, is ignored; the game goes on");
    CHECK(!c.again(0), "(B's move has come: A sends nothing again)"); }
  { TdWorld c; c.start(0); c.move(0, 4); c.drain(); c.move(1, 0); c.drain();
    CHECK(c.again(1) && (c.drain(), c.repeats == 1) && c.voids == 0 && tdMirror(c.g[0], c.g[1]), "sent again to a friend who has it: ignored as a repeat");
    c.move(0, 8); c.q[1].clear();                       // A's answer is lost
    CHECK(c.again(1) && (c.drain(), c.repeats == 2) && c.voids == 0, "and again after the friend has answered (the answer was lost): ignored");
    CHECK(c.again(0) && (c.drain(), tdMirror(c.g[0], c.g[1])) && c.againTaken == 1, "while the friend's own sending again brings the lost answer");
    CHECK(!c.again(1), "(and that arrival ends B's sending again)"); }
  { TdWorld c; c.againMost = 3; c.start(0); c.move(0, 4); c.q[1].clear();   // the start and the move are lost
    int n = 0; while (c.again(0)) n++;
    CHECK(n == 3 && !c.again(0), "a move is sent again three times and no fourth");
    c.drain();
    CHECK(tdVoid(c.g[0]) && tdVoid(c.g[1]) && c.voids >= 1, "a move sent again to a friend who never had its game does not fit there: VOID, and both are clear (never two boards that differ)"); }
  // a late copy: the friend has the move, and has started a new game since
  { TdWorld c; c.start(0); c.move(0, 0); c.drain(); c.move(1, 3); c.drain(); c.move(0, 1); c.drain(); c.move(1, 4); c.drain(); c.move(0, 2); c.drain();
    CHECK(c.g[1].over == TTT_LOST && c.again(0), "(A has won; hearing nothing, it sends its winning move again)");
    c.start(1); c.move(1, 8);                           // meanwhile B taps for a new game
    c.deliver(1);                                       // the copy reaches B's new board
    CHECK(c.lateDrops == 1 && c.voids == 0 && c.g[1].first == TTT_MINE && c.g[1].sq[8] == TTT_MINE, "a copy of the winning move that reaches the loser after it has tapped for a new game is known for what it is and dropped: the new game stands");
    c.drain();
    CHECK(tdMirror(c.g[0], c.g[1]) && tttGoing(c.g[0]) && c.voids == 0 && !c.again(0), "and is one game on both");
    TdWorld v; v.lateKnown = false; v.start(0); v.move(0, 0); v.drain(); v.move(1, 3); v.drain(); v.move(0, 1); v.drain(); v.move(1, 4); v.drain(); v.move(0, 2); v.drain();
    v.again(0); v.start(1); v.move(1, 8); v.drain();
    CHECK(tdVoid(v.g[0]) && tdVoid(v.g[1]) && v.voids > 0, "(not known for a copy, it would not fit, and the new game would be off on both)"); }
  { TttGame g = tdBlank(); TttNote n = { 0, 0 }; tttCoreGot(g, n, MK_TTT_NEW, false); tttCoreGot(g, n, tdMoveKind(0, 4), false);
    CHECK(n.had == tdMoveKind(0, 4), "(the note keeps the last move taken from the friend)");
    tttCoreStart(g, n);
    CHECK(n.had == tdMoveKind(0, 4) && tttCoreGot(g, n, tdMoveKind(0, 4), false) == 0 && g.first == TTT_MINE && tttCount(g, TTT_NONE) == 0, "after this toy's own start a copy of it is dropped, as often as it comes");
    CHECK(tttCoreGot(g, n, tdMoveKind(0, 4), false) == 0 && tttCoreGot(g, n, tdMoveKind(0, 5), false) == MK_TTT_VOID, "but no other move that does not fit");
    g = tdBlank(); n = { 0, 0 }; tttCoreGot(g, n, MK_TTT_NEW, false); tttCoreGot(g, n, tdMoveKind(0, 4), false); tttCoreGot(g, n, MK_TTT_AGAIN, false);
    CHECK(n.had == 0, "a start of theirs ends it (nothing they sent before it can still come)");
    tttCoreGot(g, n, tdMoveKind(0, 4), false); tttCoreGot(g, n, MK_TTT_VOID, false);
    CHECK(n.had == 0, "and so does a VOID"); }
}

// ---------- through the real toy ----------
// A group of four: Sam's kitten and Kit's axolotl play (their cards say so), Ana's dino has a card that does not,
// and Bo's has no card at all.
static void tdRoster() {
  g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 2 7 3 412 1", "f CCCCCC 2 0 Kit", "c CCCCCC 1 3 0 20 1", "f DDDDDD 0 2 Ana", "c DDDDDD 0 1 0 0", "f EEEEEE 1 1 Bo" };
}
static void tdBoot() { relayOn(); tdRoster(); onBattery(); bootLive(12); quiet(); run(2000); }
static bool tdSync() { size_t p = sim::relayPosts.size(); friendNextAt = millis(); run(4000); return sim::relayPosts.size() > p; }
static std::string tdOut(const std::string& body) { return vdField(body, "&out="); }
static std::string tdW(const char* from, int kind) { return std::string("w ") + from + " " + std::to_string(kind) + " 3"; }
static const TttGame* tdGame(const char* id) { return tttFor(id, false); }
static std::string tdBoard(const char* id) { const TttGame* g = tdGame(id); return g ? tdShow(*g) : std::string("(no record)"); }
static bool tdIs(const char* id, const char* squares, int first, int over) {
  const TttGame* g = tdGame(id);
  bool ok = g != nullptr && g->first == first && g->over == over;
  for (int i = 0; ok && i < 9; i++) ok = g->sq[i] == (squares[i] == 'M' ? TTT_MINE : (squares[i] == 'T' ? TTT_THEIRS : TTT_NONE));
  if (!ok) printf("      %s: %s (wanted %s, first %d, over %d)\n", id, tdBoard(id).c_str(), squares, first, over);
  return ok;
}
// The board on the glass. Part B's own way in and out is used where it does the job; where it does not (yet), the
// screen and the flag are set as part B will set them.
static void tdOpen(int sel = 0) {
  friendSel = sel;
  enterTtt(millis());
  ui = UI_TTT; tttOpen = true; uiUntil = millis() + 3600000UL; lastTouchAt = millis();
}
static void tdShut() { leaveTtt(millis()); tttOpen = false; if (ui == UI_TTT) ui = UI_WORLD; }
// (Joined with part B.) A finger on the glass now and then. The board's own screen sends it home after twenty minutes
// whatever happens; these checks are about what the radio does when a board claims to stay open, so here that clock
// is held back as well, and the radio's own limit is what they see.
static void tdKeepOpen() { uiUntil = millis() + 3600000UL; lastTouchAt = millis(); tttSince = millis(); }
// For the checks that count what goes out and are not about a move being sent again: none will be
static void tdNoAgain() { for (auto& sd : tttSide) sd.again = 0; }
static bool tdRadioOff() { return !wifiBusy && !WiFi.on && netJob == 0 && !meetHeld && !netMeetJob; }
// The mail, the queue of planes, XP, the diary's messages and the note on the Friends screens, to hold before against after
struct TdSide { int mail, unread, inbox, msgIn, msgOut, visitIn, dayMsgs; float xp; std::string note; float wave; unsigned long visitor; };
static TdSide tdSide() {
  TdSide s; s.mail = msgLogN; s.unread = unreadCount(nullptr); s.inbox = inboxN; s.msgIn = dCore.count[EV_MSG_IN]; s.msgOut = dCore.count[EV_MSG_OUT]; s.visitIn = dCore.count[EV_VISIT_IN];
  s.dayMsgs = vdDayMsgs(); s.xp = xpF; s.note = friendNote; s.wave = waveT; s.visitor = visitorUntil; return s;
}
static bool tdSideSame(const TdSide& a, const TdSide& b) {
  bool ok = a.mail == b.mail && a.unread == b.unread && a.inbox == b.inbox && a.msgIn == b.msgIn && a.msgOut == b.msgOut && a.visitIn == b.visitIn && a.dayMsgs == b.dayMsgs &&
            fabsf(a.xp - b.xp) < 0.0001f && a.note == b.note && a.wave == b.wave && a.visitor == b.visitor;
  if (!ok) printf("      mail %d>%d unread %d>%d inbox %d>%d in %d>%d out %d>%d visits %d>%d day %d>%d xp %.3f>%.3f note '%s'>'%s' plane %.2f>%.2f\n", a.mail, b.mail, a.unread, b.unread,
                  a.inbox, b.inbox, a.msgIn, b.msgIn, a.msgOut, b.msgOut, a.visitIn, b.visitIn, a.dayMsgs, b.dayMsgs, a.xp, b.xp, a.note.c_str(), b.note.c_str(), a.wave, b.wave);
  return ok;
}

static void t_td_card() {
  tdBoot();
  CHECK(!sim::relayPosts.empty() && sim::relayPosts[0].find("&gm=1") != std::string::npos, "its very first check-in says it can play: gm=1");
  tdSync(); tdSync();
  { bool all = true; for (auto& b : sim::relayPosts) if (vdField(b, "&gm=") != "1") all = false;
    CHECK(all && vdField(sim::relayPosts.back(), "&sc=") != "?" && sim::relayPosts.back().find(std::string("unit=") + unitId) == 0, "every check-in says so, beside everything it said before"); }
  CHECK(friendN == 4 && vdFriend("BBBBBB")->games == 1 && vdFriend("CCCCCC")->games == 1 && vdFriend("DDDDDD")->games == 0 && vdFriend("EEEEEE")->games == 0,
        "the sixth number on a c line says whether that friend plays; five numbers, as today's relay sends, or no card: it does not");
  CHECK(vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412) && vdCard("CCCCCC", SC_NORTHWEST, 3, HAT_NONE, 20) && vdCard("DDDDDD", SC_DESERT, 1, HAT_NONE, 0) && vdNoCard("EEEEEE"),
        "and the rest of each card is read exactly as before");
  friendSel = 0;
  int iB = -1, iC = -1, iD = -1, iE = -1;
  for (int i = 0; i < friendN; i++) { if (!strcmp(friends[i].id, "BBBBBB")) iB = i; if (!strcmp(friends[i].id, "CCCCCC")) iC = i; if (!strcmp(friends[i].id, "DDDDDD")) iD = i; if (!strcmp(friends[i].id, "EEEEEE")) iE = i; }
  CHECK(tttOffered(iB) && tttOffered(iC) && !tttOffered(iD) && !tttOffered(iE) && !tttOffered(-1) && !tttOffered(friendN) && !tttOffered(99), "the board is offered for a friend with a card that says it plays, and for nobody else");
  auto games = [&](const char* line) { g_relay.roster = { "f BBBBBB 3 1 Sam", line }; tdSync(); const Friend* f = vdFriend("BBBBBB"); return f ? (int)f->games : -9; };
  CHECK(games("c BBBBBB 2 7 3 412 0") == 0 && games("c BBBBBB 2 7 3 412 1") == 1 && games("c BBBBBB 2 7 3 412 15") == 15, "0, 1 and 15 are taken as they are");
  CHECK(games("c BBBBBB 2 7 3 412 16") == 15 && games("c BBBBBB 2 7 3 412 99999999999999999999999") == 15 && games("c BBBBBB 2 7 3 412 -1") == 0 && games("c BBBBBB 2 7 3 412 -99999999999999999999999") == 0,
        "more than 15 is 15, and below zero is 0");
  CHECK(games("c BBBBBB 2 7 3 412 1 9 9") == 1 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412), "more numbers after it, from a newer relay, are let be");
  CHECK(games("c BBBBBB 2 7 3 412 x") == 0 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412) && games("c BBBBBB 2 7 3 412 1x") == 0 && vdCard("BBBBBB", SC_BEACH, 7, HAT_CROWN, 412) && games("c BBBBBB 2 7 3 412 ") == 0 && games("c BBBBBB 2 7 3 412 1.5") == 0,
        "something there that is not a whole number: it does not play, and the card is still a card");
  CHECK(games("c BBBBBB 2 7 3 412 1") == 1 && games("c BBBBBB 2 7 3 412") == 0, "a later answer without the number: it no longer plays (nothing is kept from the answer before)");
  CHECK(games("c BBBBBB 2 7 3 412 1") == 1 && games("f CCCCCC 2 0 Kit") == 0 && vdNoCard("BBBBBB"), "nor from a card that is gone");
  games("c BBBBBB 2 7 3 412 1");
  g_relay.status = 500; g_relay.why = "down"; tdSync();
  CHECK(vdFriend("BBBBBB")->games == 1, "a check-in that fails leaves it as it was");
}

static void t_td_send() {
  tdBoot();
  friendSel = 0;
  CHECK(friendN == 4 && strcmp(friends[0].id, "BBBBBB") == 0 && tttN == 0, "(Sam's kitten first in the list; no games yet)");
  CHECK(sim::nvs.count("ttt") == 0, "nothing is saved for tic-tac-toe before a game is played");
  TdSide s0 = tdSide(); size_t got0 = g_relay.received.size();
  CHECK(!tttPlay(4, millis()) && tttN == 0 && outboxN == 0, "with no game, a move is refused, and nothing is queued");
  CHECK(tttNew(millis()) && outboxN == 1 && strcmp(outbox[0].who, "BBBBBB") == 0 && outbox[0].kind == MK_TTT_NEW && tdIs("BBBBBB", ".........", TTT_MINE, TTT_PLAYING),
        "a new game: NEW goes in the outbox for that friend, and this toy moves first");
  CHECK(tdSideSame(s0, tdSide()), "with no row in the mail, no XP, nothing in the diary's messages, and no note on the screen");
  run(4000);
  CHECK(g_relay.received.size() == got0 + 1 && g_relay.received.back() == "BBBBBB:15" && outboxN == 0 && tttOwedN == 0, "it goes out in out= like any message: BBBBBB:15");
  CHECK(tttPlay(4, millis()) && tdIs("BBBBBB", "....M....", TTT_MINE, TTT_PLAYING) && outboxN == 1 && outbox[0].kind == 24, "a move: the square is taken and kind 20 + 4 is queued");
  CHECK(!tttPlay(5, millis()) && !tttPlay(4, millis()) && outboxN == 1 && tdIs("BBBBBB", "....M....", TTT_MINE, TTT_PLAYING), "a second move before theirs is refused, and nothing more is queued");
  run(4000);
  CHECK(g_relay.received.back() == "BBBBBB:24" && g_relay.received.size() == got0 + 2, "the move goes out: BBBBBB:24");
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 0))); tdSync();
  CHECK(tdIs("BBBBBB", "T...M....", TTT_MINE, TTT_PLAYING), "(their answer comes in)");
  CHECK(!tttPlay(0, millis()) && !tttPlay(4, millis()) && !tttPlay(9, millis()) && !tttPlay(-1, millis()) && outboxN == 0, "a taken square, theirs or its own, and a square that is not there are refused");
  CHECK(tttPlay(8, millis()) && outbox[0].kind == 20 + 9 * 2 + 8, "its next move says two squares were taken before it: kind 46");
  run(4000);
  CHECK(g_relay.received.back() == "BBBBBB:46", "and goes out");
  CHECK(tdSideSame(s0, tdSide()) && strcmp(friendNote, "Sent!") != 0, "after all of that: still nothing in the mail, no XP, no message counted, and it never said Sent!");
  // a second start while the game is going is AGAIN
  CHECK(tttNew(millis()) && outbox[0].kind == MK_TTT_AGAIN && tdIs("BBBBBB", ".........", TTT_MINE, TTT_PLAYING), "starting over mid-game sends AGAIN and clears the board");
  run(4000);
  // who may be played with
  for (int i = 0; i < friendN; i++) if (!strcmp(friends[i].id, "DDDDDD") || !strcmp(friends[i].id, "EEEEEE")) {
    friendSel = i; size_t n = g_relay.received.size(); int t0 = tttN;
    bool no = !tttNew(millis()) && !tttPlay(0, millis()) && outboxN == 0 && tttN == t0;
    run(2000);
    CHECK(no && g_relay.received.size() == n, "nothing is ever sent to a friend whose card does not say it plays, or who has no card");
  }
  friendN = 0; friendSel = 0;
  CHECK(!tttNew(millis()) && !tttPlay(0, millis()), "and with nobody in the list there is nobody to play");
  CHECK(sim::nvs.count("ttt") == 1, "(the games are saved once one has been played)");
}

static void t_td_receive() {
  tdBoot();
  friendSel = 0;
  vdCalm();
  TdSide s0 = tdSide();
  g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_NEW)); g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 4)));
  bool plane = false;
  { size_t p = sim::relayPosts.size(); friendNextAt = millis(); for (int i = 0; i < 80; i++) { run(100); if (waveT >= 0 || inboxN) plane = true; } CHECK(sim::relayPosts.size() > p, "(a check-in)"); }
  CHECK(tdIs("BBBBBB", "....T....", TTT_THEIRS, TTT_PLAYING), "NEW and a first move come in, in that order: their square is on the board and they moved first");
  CHECK(!plane && tdSideSame(s0, tdSide()), "and nothing else happened: no row in the mail, nothing unread, no paper plane, no XP, no message counted, no note");
  CHECK(tdGame("BBBBBB")->fresh == 1 && tttWaiting() == 1, "the game is marked as not looked at, and it is this toy's move: one game is waiting");
  tttFor("BBBBBB", false)->fresh = 0;
  CHECK(tttWaiting() == 0, "(looked at: none is waiting)");
  // kinds this version does not know, numbers that are no kind, and units that are not friends
  { TttGame was = *tdGame("BBBBBB"); int n0 = tttN; size_t got0 = g_relay.received.size();
    for (int k : { 18, 19, 56, 57, 58, 59, 60, 61, 62, 63 }) g_relay.waiting.push_back(tdW("BBBBBB", k));
    for (int i = 0; i < 3; i++) tdSync();
    CHECK(g_relay.waiting.empty() && memcmp(&was, tdGame("BBBBBB"), sizeof(was)) == 0 && tdSideSame(s0, tdSide()), "game kinds this version does not know (18, 19, 56 to 63) are dropped quietly: the board is as it was, and none is shown as a wave");
    g_relay.waiting = { tdW("ZZZZZZ", MK_TTT_NEW), tdW("ZZZZZZ", tdMoveKind(0, 0)), tdW("FFFFFF", MK_TTT_VOID), "w BBBBBB 271 3", "w BBBBBB 276 3", "w BBBBBB -241 3" };
    tdSync(); tdSync();
    CHECK(tttN == n0 && memcmp(&was, tdGame("BBBBBB"), sizeof(was)) == 0 && tdGame("ZZZZZZ") == nullptr && tdSideSame(s0, tdSide()) && g_relay.received.size() == got0 && tttOwedN == 0,
          "a game message from a unit that is not in the friends list is dropped (no game, no answer), and so is a number that only looks like a game kind once cut to a byte"); }
  // the same move a second time (the friend's check-in timed out, and it sent its outbox again): ignored
  { TttGame was = *tdGame("BBBBBB"); size_t got0 = g_relay.received.size();
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 4))); tdSync(); run(3000);
    CHECK(memcmp(&was, tdGame("BBBBBB"), sizeof(was)) == 0 && g_relay.received.size() == got0 && tttOwedN == 0 && tdSideSame(s0, tdSide()), "their move arriving a second time changes nothing and calls for no VOID");
    friendSel = 0; CHECK(tttPlay(0, millis()), "(this toy answers it)"); run(4000);
    was = *tdGame("BBBBBB"); got0 = g_relay.received.size();
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 4))); tdSync(); run(3000);
    CHECK(memcmp(&was, tdGame("BBBBBB"), sizeof(was)) == 0 && g_relay.received.size() == got0 && tttOwedN == 0, "nor when it arrives again after this toy has answered it"); }
  // a move that does not fit: VOID goes back, the game is off
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(3, 0))); tdSync(); run(3000);
  CHECK(tdIs("BBBBBB", ".........", TTT_NONE, TTT_PLAYING) && g_relay.received.back() == "BBBBBB:17" && tdGame("BBBBBB")->fresh == 1 && tttWaiting() == 0, "a move that does not fit: the game is cleared and VOID (17) goes back to them");
  // a move for a game this toy has no record of
  { size_t n = g_relay.received.size(); int t0 = tttN;
    g_relay.waiting.push_back(tdW("CCCCCC", tdMoveKind(1, 3))); tdSync(); run(3000);
    CHECK(g_relay.received.size() == n + 1 && g_relay.received.back() == "CCCCCC:17" && tttN == t0 && tdGame("CCCCCC") == nullptr, "a move from a friend this toy has no game with: VOID goes back, and no record is made for it"); }
  // VOID coming in: with a game going it is said back once; with none it is not
  { g_relay.waiting = { tdW("CCCCCC", MK_TTT_AGAIN), tdW("CCCCCC", tdMoveKind(0, 2)) }; tdSync();
    CHECK(tdIs("CCCCCC", "..T......", TTT_THEIRS, TTT_PLAYING), "(a game with Kit, begun by an AGAIN)");
    size_t n = g_relay.received.size();
    g_relay.waiting.push_back(tdW("CCCCCC", MK_TTT_VOID)); tdSync(); run(3000);
    CHECK(tdIs("CCCCCC", ".........", TTT_NONE, TTT_PLAYING) && g_relay.received.size() == n + 1 && g_relay.received.back() == "CCCCCC:17", "VOID for a game that is going: cleared, and VOID said back");
    g_relay.waiting.push_back(tdW("CCCCCC", MK_TTT_VOID)); g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_VOID)); tdSync(); run(3000);
    CHECK(g_relay.received.size() == n + 1, "VOID with no game going: nothing is said back"); }
  CHECK(tdSideSame(s0, tdSide()), "and through all of it the mail, the planes, XP and the diary's messages saw nothing");
  // both start at once, through the toy: the lower unit number's start stands
  { bool low = tttLower("BBBBBB");
    CHECK(tttLower("zzzzzz") && !tttLower("000000") && !tttLower(unitId) && (strcmp(unitId, "BBBBBB") < 0) == low, "(which of two units is the lower is asked of their names, whatever the case of the letters)");
    char up[8], dn[8]; strlcpy(up, unitId, sizeof(up)); strlcpy(dn, unitId, sizeof(dn));
    for (char* p = dn; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    CHECK(!tttLower(up) && !tttLower(dn), "(its own name in small letters is still its own)");
    friendSel = 0; tttNew(millis());
    g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_NEW)); tdSync();
    CHECK(tdGame("BBBBBB")->first == (low ? TTT_MINE : TTT_THEIRS), "both start at once: the lower unit's start stands, on this toy as in the rules"); }
}

static void t_td_alongside() {
  tdBoot();
  friendSel = 0;
  vdCalm();
  // six "w" lines in one answer: three waves and a visit among two game messages
  g_relay.waiting = { "w BBBBBB 1 30", tdW("BBBBBB", MK_TTT_NEW), "w CCCCCC 0 20", tdW("BBBBBB", tdMoveKind(0, 4)), "w BBBBBB 11 10", "w CCCCCC 3 5" };
  int mail0 = msgLogN, in0 = dCore.count[EV_MSG_IN] + dCore.count[EV_VISIT_IN];
  friendNextAt = millis(); nextWaveShowAt = millis() + 5000;
  for (int i = 0; i < 400 && msgLogN == mail0; i++) run(10);
  CHECK(g_relay.gave.size() == 1 && g_relay.gave[0] == 6, "(one answer carried all six)");
  CHECK(tdIs("BBBBBB", "....T....", TTT_THEIRS, TTT_PLAYING), "the two game messages among them went to the board, in their order");
  CHECK(msgLogN == mail0 + 4 && msgLog[mail0].kind == 1 && msgLog[mail0 + 1].kind == 0 && msgLog[mail0 + 2].kind == 11 && msgLog[mail0 + 3].kind == 3 &&
        strcmp(msgLog[mail0].who, "BBBBBB") == 0 && strcmp(msgLog[mail0 + 1].who, "CCCCCC") == 0 && unreadCount(nullptr) == 4,
        "the heart, the wave, the visit and the flowers are in the mail in their order, unread, exactly as they would be without the game messages");
  CHECK(inboxN + (waveT >= 0 ? 1 : 0) == 4, "and all four wait their turn for a paper plane");
  bool noGamePlane = true;
  for (int i = 0; i < 9000 && (inboxN || waveT >= 0 || dCore.count[EV_MSG_IN] + dCore.count[EV_VISIT_IN] < in0 + 4); i++) {
    if (i % 600 == 0) touchAt(30, 30), run(50), lift();                    // someone around, so it stays awake
    run(100);
    if (waveT >= 0 && isTtt(waveNow.kind)) noGamePlane = false;
    for (int j = 0; j < inboxN; j++) if (isTtt(inbox[j].kind)) noGamePlane = false;
  }
  CHECK(noGamePlane && inboxN == 0 && dCore.count[EV_MSG_IN] + dCore.count[EV_VISIT_IN] == in0 + 4, "each of the four arrives, and no more than the four; no game message ever flies");
  ui = UI_WORLD; run(500);
  // going out: a wave and a move in the same queue
  { int m0 = msgLogN; playXpToday = 0; memset(playKindXp, 0, sizeof(playKindXp)); float xp0 = xpF; size_t got0 = g_relay.received.size();
    sim::wifiInRange = false; sim::wifiConnected = false; run(500);
    queueWave(MK_HEART, millis());
    CHECK(tttPlay(0, millis()), "(a move, queued behind a heart while the WiFi is away)"); tdNoAgain();
    queueWave(MK_WAVE, millis());
    CHECK(outboxN == 3 && outbox[0].kind == MK_HEART && outbox[1].kind == tdMoveKind(1, 0) && outbox[2].kind == MK_WAVE && outboxWaves() == 2, "waves and a move share the outbox, in the order they were made");
    CHECK(msgLogN == m0 + 2 && (msgLog[m0].flags & MSG_PENDING) && (msgLog[m0 + 1].flags & MSG_PENDING) && fabsf((xpF - xp0) - 1.0f) < 0.001f, "the two waves are in the mail, on their way, and earned what waves earn; the move is not there");
    sim::wifiInRange = true; friendNextAt = millis(); run(30000);
    CHECK(g_relay.received.size() == got0 + 3 && g_relay.received[got0] == "BBBBBB:1" && g_relay.received[got0 + 1] == "BBBBBB:" + std::to_string(tdMoveKind(1, 0)) && g_relay.received[got0 + 2] == "BBBBBB:0",
          "all three go out in one out=, in order");
    CHECK(outboxN == 0 && tttOwedN == 0 && !(msgLog[m0].flags & MSG_PENDING) && !(msgLog[m0 + 1].flags & MSG_PENDING) && strcmp(friendNote, "Sent!") == 0, "the waves are marked as gone, both of them and only them, and it says Sent! for them"); }
  // the mail's pending marks are not thrown off by game messages ahead of a wave in the queue
  { sim::wifiInRange = false; sim::wifiConnected = false; run(500);
    g_relay.waiting.clear();
    tttArrive("BBBBBB", tdMoveKind(2, 8), millis());                       // their move, handed over as friendResults would
    CHECK(tttPlay(1, millis()), "(a move)"); tdNoAgain();
    int m0 = msgLogN; queueWave(MK_FART, millis());
    CHECK(outboxN == 2 && isTtt(outbox[0].kind) && outbox[1].kind == MK_FART, "(a move, then a wave)");
    // the relay takes only what was waiting when the request began: here, both
    sim::wifiInRange = true; friendNextAt = millis(); run(30000);
    CHECK(outboxN == 0 && !(msgLog[m0].flags & MSG_PENDING) && msgLogN == m0 + 1, "a wave behind a move in the queue is marked as gone when both went"); }
  // a wave tapped while a request that carries only a move is in the air: the relay took the move, not the wave
  // (the answer is handed over here as the internet task hands it over, saying one thing was taken)
  { tttArrive("BBBBBB", tdMoveKind(0, 5), millis());                       // (their move: this toy's turn again)
    CHECK(tttPlay(6, millis()), "(a move)"); tdNoAgain();
    int m0 = msgLogN; queueWave(MK_HEART, millis());
    memcpy(netFriends, friends, sizeof(Friend) * friendN); netFriendN = friendN; netInboxN = 0; netTttN = 0; netTttLostN = 0; netOutSent = 1;
    friendResults(millis());
    CHECK(msgLogN == m0 + 1 && (msgLog[m0].flags & MSG_PENDING) && outboxN == 1 && outbox[0].kind == MK_HEART && tttOwedN == 0 && tttQueued == 0,
          "a move the relay took does not mark a wave behind it as gone: the wave is still owed, and still in the queue");
    run(4000);
    CHECK(!(msgLog[m0].flags & MSG_PENDING) && outboxN == 0 && g_relay.received.back() == "BBBBBB:1", "and goes with the next request"); }
  // a request that takes a move only: no Sent! for it
  { friendNoteSet("", 0); friendNote[0] = 0;
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 3)));            // (does not fit: VOID goes back)
    tdSync(); run(3000);
    CHECK(g_relay.received.back() == "BBBBBB:17" && friendNote[0] == 0, "a game message going out alone leaves no note on the Friends screens"); }
}

static void t_td_full() {
  tdBoot();
  friendSel = 0;
  CHECK(tttNew(millis()), "(a game with Sam's kitten)"); run(4000);
  sim::wifiInRange = false; sim::wifiConnected = false; run(500);
  for (int i = 0; i < 5; i++) queueWave(MK_WAVE, millis());
  CHECK(outboxN == MAX_OUTBOX, "(five waves waiting, the WiFi away: the outbox is full)");
  friendNote[0] = 0;
  CHECK(!tttPlay(4, millis()) && tdIs("BBBBBB", ".........", TTT_MINE, TTT_PLAYING) && outboxN == MAX_OUTBOX && tttOwedN == 0, "the outbox full: the move is not made, and the square stays empty");
  CHECK(friendNote[0] == 0, "and it does not say Slow down!: that is for waves");
  { int n0 = tttN; for (int i = 0; i < friendN; i++) if (!strcmp(friends[i].id, "CCCCCC")) friendSel = i;
    CHECK(!tttNew(millis()) && tttN == n0 && tdGame("CCCCCC") == nullptr, "nor can a game be started: no record is made for one that could not be sent");
    friendSel = 0; }
  // a move that does not fit arrives while the outbox is full: VOID is owed, and goes when there is room
  tttArrive("CCCCCC", tdMoveKind(0, 4), millis());
  tttArrive("CCCCCC", tdMoveKind(1, 5), millis());
  CHECK(tttOwedN == 1 && tttQueued == 0 && outboxN == MAX_OUTBOX && tttOwed[0].kind == MK_TTT_VOID && strcmp(tttOwed[0].who, "CCCCCC") == 0, "a VOID that is called for with the outbox full waits for room (one, however many moves did not fit)");
  CHECK(!tttPlay(4, millis()), "and while one waits no move is taken, so that the order is kept");
  size_t got0 = g_relay.received.size();
  sim::wifiInRange = true; friendNextAt = millis(); run(30000);
  CHECK(g_relay.received.size() == got0 + 6 && g_relay.received[got0 + 4] == "BBBBBB:0" && g_relay.received[got0 + 5] == "CCCCCC:17" && outboxN == 0 && tttOwedN == 0 && tttQueued == 0,
        "the five waves go, then the VOID, once");
  CHECK(tttPlay(4, millis()) && tdIs("BBBBBB", "....M....", TTT_MINE, TTT_PLAYING), "and with room again the move is made");
  run(4000);
  CHECK(g_relay.received.back() == "BBBBBB:24", "(and sent)");
  // five game messages fill it as well
  for (int i = 0; i < 6; i++) tttNew(millis());
  CHECK(outboxN <= MAX_OUTBOX && tttOwedN == outboxN && tttQueued == tttOwedN, "starting over and over fills the outbox like anything else, and no further");
  run(30000);
  CHECK(outboxN == 0 && tttOwedN == 0, "(and it empties)");
}

static void t_td_many() {
  tdBoot();
  friendSel = 0;
  vdCalm();
  // A relay that hands over everything at once (as it did until Dec 21, 2026): ten waves and twelve game messages
  g_relay.perAnswer = 0;
  int mail0 = msgLogN;
  for (int i = 0; i < 10; i++) g_relay.waiting.push_back("w BBBBBB 0 " + std::to_string(100 - i));
  // from Sam's kitten: a whole game it wins, as the second to move would see it sent (this toy's own moves are made in between below)
  // from Kit's axolotl: NEW, a move, AGAIN, a move, AGAIN, a move...
  for (int i = 0; i < 6; i++) { g_relay.waiting.push_back(tdW("CCCCCC", i ? MK_TTT_AGAIN : MK_TTT_NEW)); g_relay.waiting.push_back(tdW("CCCCCC", tdMoveKind(0, i))); }
  tdSync();
  CHECK(g_relay.waiting.empty() && g_relay.gave.back() == 22, "(22 lines in one answer)");
  CHECK(msgLogN == mail0 + 6, "of the ten waves the first six are kept, as before");
  CHECK(tdIs("CCCCCC", ".....T...", TTT_THEIRS, TTT_PLAYING) && tttOwedN == 0, "and all twelve game messages are taken in, in order: the board shows the last start and its move, and nothing called for a VOID");
  // more game messages in one answer than there is room to keep: the game is called off, and they are told
  { CHECK(tttNew(millis()), "(a game with Sam's kitten, which this toy started)"); run(4000);
    CHECK(tttPlay(0, millis()), "(and a first move)"); run(4000);
    g_relay.waiting.clear();
    for (int i = 0; i < 30; i++) g_relay.waiting.push_back(tdW("CCCCCC", i % 2 ? tdMoveKind(0, 1) : MK_TTT_AGAIN));
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 4)));
    size_t got0 = g_relay.received.size();
    tdSync(); run(4000);
    CHECK(tdIs("CCCCCC", ".........", TTT_NONE, TTT_PLAYING), "31 game messages in one answer: the game with the friend whose messages could not all be kept is called off");
    CHECK(tdGame("BBBBBB")->first == TTT_NONE && tttCount(*tdGame("BBBBBB"), TTT_NONE) == 0, "and so is the game with the other friend whose message was let go");
    bool toC = false, toB = false; for (size_t i = got0; i < g_relay.received.size(); i++) { if (g_relay.received[i] == "CCCCCC:17") toC = true; if (g_relay.received[i] == "BBBBBB:17") toB = true; }
    CHECK(toC && toB && g_relay.received.size() == got0 + 2 && !halted, "each of them is told VOID, once: nothing is lost without a word"); }
}

// ---------- the diary ----------
static int tdDayPlays() { int n = 0; for (int i = 0; i < dDays.n; i++) n += dDays.d[i].plays; return n; }
static void t_td_diary() {
  tdBoot();
  friendSel = 0;
  CHECK(strcmp(EV_NAME[EV_TTT], "tic-tac-toe") == 0 && EV_TTT == 30 && EV_TTT < DIARY_KINDS && DIARY_VER == 1 && DIARY_KINDS == 40, "(the diary knows the kind by its number, 30, and its own layout is as it was)");
  int c0 = dCore.count[EV_TTT], p0 = tdDayPlays(), r0 = recentN, m0 = vdDayMsgs();
  unsigned long now = millis();
  // won: this toy starts, takes the top row
  tttNew(now); tttPlay(0, now); run(4000); tttArrive("BBBBBB", tdMoveKind(1, 3), now); tttPlay(1, now); run(4000); tttArrive("BBBBBB", tdMoveKind(3, 4), now);
  CHECK(dCore.count[EV_TTT] == c0, "(nothing is counted while a game is going)");
  CHECK(tttPlay(2, now) && tdIs("BBBBBB", "MMMTT....", TTT_MINE, TTT_WON), "(three in a row: won)");
  CHECK(dCore.count[EV_TTT] == c0 + 1 && dCore.first[EV_TTT] != 0 && tdDayPlays() == p0 + 1, "a game won is one game of tic-tac-toe in the diary, and one more game played in the day's line, as a game of hop is");
  run(4000);
  // what comes after the end does not count again
  tttArrive("BBBBBB", MK_TTT_VOID, now); tttArrive("BBBBBB", tdMoveKind(1, 8), now); run(4000);
  CHECK(dCore.count[EV_TTT] == c0 + 1 && tdDayPlays() == p0 + 1, "a VOID after the end, and a stray move, count nothing");
  // lost: they start and take the middle column
  tttArrive("BBBBBB", MK_TTT_NEW, now); tttArrive("BBBBBB", tdMoveKind(0, 1), now); tttPlay(0, now); run(4000); tttArrive("BBBBBB", tdMoveKind(2, 4), now); tttPlay(2, now); run(4000);
  tttArrive("BBBBBB", tdMoveKind(0, 7), now);
  CHECK(tdIs("BBBBBB", "MTM.T..T.", TTT_THEIRS, TTT_LOST) && dCore.count[EV_TTT] == c0 + 2 && tdDayPlays() == p0 + 2, "a game lost is counted the same, once");
  // drawn
  { const int mine[5] = { 0, 2, 3, 7, 8 }, theirs[4] = { 1, 4, 5, 6 };   // M T M / M T T / T M M
    tttNew(now); run(4000);
    for (int i = 0; i < 5; i++) { CHECK(tttPlay(mine[i], now), "(a move)"); run(4000); if (i < 4) tttArrive("BBBBBB", tdMoveKind(2 * i + 1, theirs[i]), now); }
    CHECK(tdIs("BBBBBB", "MTMMTTTMM", TTT_MINE, TTT_DRAW) && dCore.count[EV_TTT] == c0 + 3 && tdDayPlays() == p0 + 3, "and a game drawn"); }
  // a game that is started over or called off before its end is not a game played
  tttNew(now); tttPlay(4, now); run(4000); tttNew(now); run(4000); tttArrive("BBBBBB", MK_TTT_VOID, now); run(4000);
  CHECK(dCore.count[EV_TTT] == c0 + 3 && tdDayPlays() == p0 + 3, "one started over, or called off, before its end is not counted");
  CHECK(recentN == r0 && vdDayMsgs() == m0 && dCore.count[EV_MSG_OUT] == 0 && dCore.count[EV_MSG_IN] == 0, "none of it is told to its voice, and none of it counts as a message");
  { bool word = false; for (auto& b : sim::relayPosts) if (b.find("tic") != std::string::npos || b.find("toe") != std::string::npos) word = true;
    CHECK(!word, "(no word about a game goes to the relay in any check-in)"); }
}

// ---------- saved ----------
static std::vector<uint8_t> tdBlock() { size_t n = prefs.getBytesLength("ttt"); std::vector<uint8_t> b(n); if (n) prefs.getBytes("ttt", b.data(), n); return b; }
// (Put straight into the rig's settings, as hex, the way the fake store keeps bytes: thousands of these are tried,
// and the store's own way would write its file to disk for each.)
static void tdPut(const std::vector<uint8_t>& b) {
  if (b.empty()) { sim::nvs.erase("ttt"); return; }
  static const char* hx = "0123456789abcdef"; std::string h;
  for (uint8_t c : b) { h += hx[c >> 4]; h += hx[c & 15]; }
  sim::nvs["ttt"] = h;
}
static bool tdAllSound() {
  if (tttN < 0 || tttN > TTT_MAX || tttOwedN < 0 || tttOwedN > TTT_OWED_MAX || tttQueued < 0 || tttQueued > tttOwedN) return false;
  for (int i = 0; i < tttN; i++) { if (!tttSound(ttt[i]) || !tttIdOk(ttt[i].id)) return false; for (int j = 0; j < i; j++) if (!strcmp(ttt[i].id, ttt[j].id)) return false; }
  for (int i = 0; i < tttOwedN; i++) if (!tttKnown(tttOwed[i].kind) || !tttIdOk(tttOwed[i].who)) return false;
  return true;
}
static void t_td_save_1() {
  tdBoot();
  friendSel = 0; unsigned long now = millis();
  tttNew(now); tttPlay(4, now); run(4000);
  tttArrive("BBBBBB", tdMoveKind(1, 0), now);
  for (int i = 0; i < friendN; i++) if (!strcmp(friends[i].id, "CCCCCC")) friendSel = i;
  tttArrive("CCCCCC", MK_TTT_NEW, now); tttArrive("CCCCCC", tdMoveKind(0, 8), now);
  tttFor("CCCCCC", false)->fresh = 0;
  run(4000);
  // away from WiFi: a move that cannot go yet, and a wave
  sim::wifiInRange = false; sim::wifiConnected = false; run(500);
  CHECK(tttPlay(2, millis()), "(a move made away from the WiFi)");
  queueWave(MK_HEART, millis());
  CHECK(tdIs("BBBBBB", "T...M....", TTT_MINE, TTT_PLAYING) && tdIs("CCCCCC", "..M.....T", TTT_THEIRS, TTT_PLAYING) && tttOwedN == 1 && outboxN == 2, "(two games going, one move and one wave not yet sent)");
  CHECK(tdGame("BBBBBB")->fresh == 1 && tttWaiting() == 1, "(one of them waits for this toy's move and has not been looked at)");
  { std::vector<uint8_t> b = tdBlock();
    CHECK(b.size() == 3 + 2 * 24 + 8 && b[0] == 1 && b[1] == 2 && b[2 + 48] == 1, "the saved block: a version byte, two games of 24 bytes, one message owed of 8"); }
  saveCare(); gapNext = 3600;
}
static void t_td_save_2() {
  relayOn(); tdRoster(); onBattery();
  sim::wifiInRange = false;                              // it starts up still away from the WiFi
  bootLive(13); quiet(); run(1000);
  CHECK(tttN == 2 && tdIs("BBBBBB", "T...M....", TTT_MINE, TTT_PLAYING) && tdIs("CCCCCC", "..M.....T", TTT_THEIRS, TTT_PLAYING), "after a power-off both games are as they were");
  CHECK(tdGame("BBBBBB")->fresh == 1 && tttWaiting() == 1, "the one not looked at yet is still marked so, and still counts as waiting for a move");
  CHECK(tttOwedN == 1 && tttQueued == 1 && outboxN == 2 && outbox[0].kind == MK_HEART && outbox[1].kind == tdMoveKind(1, 2) && strcmp(outbox[1].who, "CCCCCC") == 0,
        "the move that never went is back in the outbox, behind the wave the mail remembered");
  CHECK(g_relay.received.empty(), "(nothing has gone yet)");
  // (away from the WiFi since it started, it does not know its friends yet: the list comes from the relay)
  CHECK(friendN == 0 && !tttPlay(8, millis()) && !tttNew(millis()), "until the relay has told it who its friends are, no move can be made; the games wait");
  sim::wifiInRange = true; friendNextAt = millis(); run(40000);
  CHECK(g_relay.received.size() == 2 && g_relay.received[0] == "CCCCCC:1" && g_relay.received[1] == "CCCCCC:" + std::to_string(tdMoveKind(1, 2)),
        "home again: the wave and the move go out, each exactly once");
  friendSel = 0;
  CHECK(friendN == 4 && tttPlay(8, millis()), "(and with its friends known again, another move)");
  run(4000);
  CHECK(g_relay.received.size() == 3 && g_relay.received[2] == "BBBBBB:" + std::to_string(tdMoveKind(2, 8)), "(which goes out)");
  CHECK(tttOwedN == 0 && outboxN == 0, "(nothing is owed any more)");
  saveCare(); gapNext = 60;
}
static void t_td_save_3() {
  relayOn(); tdRoster(); onBattery(); bootLive(14); quiet(); run(3000);
  CHECK(tttN == 2 && tdIs("BBBBBB", "T...M...M", TTT_MINE, TTT_PLAYING) && tttOwedN == 0 && outboxN == 0, "after another restart the later move is on the board, and nothing is sent twice");
  run(70000);
  { bool again = false; for (auto& b : sim::relayPosts) if (tdOut(b) != "?") again = true;
    CHECK(!again && g_relay.received.empty(), "(no check-in of this start carried anything out)"); }
  // a nap keeps them too (nothing is lost from memory, and nothing is written for it)
  noNaps = false; std::vector<uint8_t> before = tdBlock();
  run(40UL * 60000UL);
  CHECK(napping || sim::sleptMs > 0, "(left alone it naps)");
  tap(60, 60); run(2000);
  CHECK(tttN == 2 && tdIs("BBBBBB", "T...M...M", TTT_MINE, TTT_PLAYING) && tdBlock() == before, "after a nap the games are as they were");
}

static void t_td_corrupt() {
  tdBoot();
  friendSel = 0; unsigned long now = millis();
  // a good block, to spoil in every way
  tttNew(now); tttPlay(4, now); run(4000); tttArrive("BBBBBB", tdMoveKind(1, 0), now);
  tttArrive("CCCCCC", MK_TTT_NEW, now); tttArrive("CCCCCC", tdMoveKind(0, 8), now);
  sim::wifiInRange = false; sim::wifiConnected = false; run(500);
  tttPlay(2, millis());
  const std::vector<uint8_t> good = tdBlock();
  CHECK(good.size() == 3 + 48 + 8, "(a good block: two games, one message owed)");
  auto loads = [&](std::vector<uint8_t> b) { tdPut(b); outboxN = 0; tttLoad(); return tttN; };
  CHECK(loads(good) == 2 && tttOwedN == 1 && tttQueued == 1 && outboxN == 1 && tdIs("BBBBBB", "T.M.M....", TTT_MINE, TTT_PLAYING) && tdAllSound(), "the good block is read back whole");
  int ignored = 0, tried = 0;
  auto bad = [&](std::vector<uint8_t> b, const char* what) {
    tried++;
    int n = loads(b);
    if (n == 0 && tttOwedN == 0 && tttQueued == 0 && outboxN == 0 && tttStamp == 0) ignored++; else printf("      not ignored: %s (%d games, %d owed)\n", what, n, tttOwedN);
  };
  auto with = [&](size_t at, uint8_t v) { std::vector<uint8_t> b = good; b[at] = v; return b; };
  bad({}, "no block"); bad({ 1 }, "one byte"); bad({ 1, 0 }, "two bytes");
  bad(with(0, 0), "version 0"); bad(with(0, 2), "version 2"); bad(with(0, 255), "version 255");
  bad(with(1, 1), "says one game, holds two"); bad(with(1, 3), "says three games"); bad(with(1, 7), "says seven games"); bad(with(1, 255), "says 255 games");
  bad(with(2 + 48, 0), "says nothing owed, holds one"); bad(with(2 + 48, 2), "says two owed"); bad(with(2 + 48, 18), "says eighteen owed"); bad(with(2 + 48, 255), "says 255 owed");
  { std::vector<uint8_t> b = good; b.push_back(0); bad(b, "one byte too long"); b.pop_back(); b.pop_back(); bad(b, "one byte too short"); }
  { std::vector<uint8_t> b(300, 1); bad(b, "300 bytes"); std::vector<uint8_t> c(TTT_SAVE_MAX + 1, 0); c[0] = 1; bad(c, "one more than the most there can be"); }
  bad(with(2, 0), "a game with no name"); bad(with(2, ' '), "a name with a space"); bad(with(2, 0xC3), "a name with a letter that is none"); bad(with(2 + 6, 'B'), "a name of seven"); bad(with(2 + 7, 'B'), "a name not ended");
  { std::vector<uint8_t> b = good; b[2 + 3] = 0; bad(b, "a name with letters after its end"); }
  bad(with(2 + 8, 3), "a square that is neither"); bad(with(2 + 8 + 8, 200), "a square of 200");
  bad(with(2 + 17, 3), "a first mover that is neither"); bad(with(2 + 17, 0), "nobody moved first, squares taken"); bad(with(2 + 18, 4), "a way of standing there is none of");
  bad(with(2 + 18, TTT_WON), "won, with no line"); bad(with(2 + 18, TTT_DRAW), "drawn, with squares free"); bad(with(2 + 19, 2), "a mark that is neither");
  bad(with(2 + 17, TTT_THEIRS), "they moved first but this toy has one more");
  { std::vector<uint8_t> b = good; b[2 + 8 + 1] = TTT_MINE; b[2 + 8 + 3] = TTT_MINE; bad(b, "four squares to one"); }
  { std::vector<uint8_t> b = good; const char* s = "MMMTT...."; for (int i = 0; i < 9; i++) b[2 + 8 + i] = s[i] == 'M' ? TTT_MINE : (s[i] == 'T' ? TTT_THEIRS : TTT_NONE); bad(b, "three in a row and still going"); }
  { std::vector<uint8_t> b = good; const char* s = "MMMTTT..."; for (int i = 0; i < 9; i++) b[2 + 8 + i] = s[i] == 'M' ? TTT_MINE : (s[i] == 'T' ? TTT_THEIRS : TTT_NONE); b[2 + 18] = TTT_WON; bad(b, "three in a row for both"); }
  { std::vector<uint8_t> b = good; const char* s = "MMMTT.T.."; for (int i = 0; i < 9; i++) b[2 + 8 + i] = s[i] == 'M' ? TTT_MINE : (s[i] == 'T' ? TTT_THEIRS : TTT_NONE); b[2 + 18] = TTT_WON; bad(b, "won by the side that did not move last"); }
  { std::vector<uint8_t> b = good; memcpy(&b[2 + 24], &b[2], 8); bad(b, "two games with one friend"); }
  bad(with(2 + 48 + 1, 0), "a message owed to nobody"); bad(with(2 + 48 + 1, '!'), "owed to a name that is none"); bad(with(2 + 48 + 1 + 6, 'X'), "owed to a name of seven");
  bad(with(2 + 48 + 8, 18), "owed: a kind it does not know"); bad(with(2 + 48 + 8, 0), "owed: a wave"); bad(with(2 + 48 + 8, 56), "owed: kind 56"); bad(with(2 + 48 + 8, 255), "owed: kind 255");
  CHECK(ignored == tried && tried >= 45 && !halted, "a saved block of the wrong size or version, or with any value out of range, or a board no game could come to, is ignored whole: no games, nothing owed");
  // every single byte spoiled in every single way, and blocks of dice: whatever is taken in is sound
  { long took = 0, refused = 0, unsound = 0;
    for (size_t at = 0; at < good.size(); at++) for (int v = 0; v < 256; v++) { loads(with(at, (uint8_t)v)); if (!tdAllSound()) unsound++; if (tttN || tttOwedN) took++; else refused++; }
    srand(99);
    for (int i = 0; i < 4000; i++) {
      std::vector<uint8_t> b((size_t)(rand() % 280));
      for (auto& c : b) c = (uint8_t)(rand() % (i % 2 ? 256 : 4));
      if (!b.empty() && i % 3) b[0] = 1;
      if (b.size() > 1 && i % 5) b[1] = (uint8_t)(rand() % 3);
      loads(b); if (!tdAllSound()) unsound++; if (tttN || tttOwedN) took++; else refused++;
    }
    for (int i = 0; i < 4000; i++) {                     // a good block with two or three bytes changed
      std::vector<uint8_t> b = good;
      for (int k = 0; k < 2 + rand() % 2; k++) b[(size_t)rand() % b.size()] = (uint8_t)(rand() % 256);
      loads(b); if (!tdAllSound()) unsound++; if (tttN || tttOwedN) took++; else refused++;
    }
    printf("    (%ld spoiled blocks: %ld refused whole, %ld taken, all of those sound)\n", took + refused, refused, took);
    CHECK(unsound == 0 && !halted && refused > 15000, "each byte of a good block set to each of its 256 values, and 8,000 blocks of dice: nothing breaks, and whatever is taken in is games that the rules can make, for names that are names"); }
  // after a spoiled block the toy plays on, and the next save puts a good one in its place
  sim::wifiInRange = true;
  loads({ 9, 9, 9 });
  friendSel = 0;
  CHECK(tttN == 0 && tttNew(millis()) && tdIs("BBBBBB", ".........", TTT_MINE, TTT_PLAYING), "after a block it could not believe, a game can be started as on a new toy");
  { std::vector<uint8_t> b = tdBlock(); CHECK(b.size() == 3 + 24 + 8 && b[0] == 1 && b[1] == 1, "and the store then holds a good block again"); }
  // the store failing, or nearly full: the game goes on in memory
  sim::nvsFailBytes = true;
  CHECK(tttPlay(4, millis()) && tdIs("BBBBBB", "....M....", TTT_MINE, TTT_PLAYING) && !halted, "a save that fails does not stop the game");
  sim::nvsFailBytes = false;
  { tttArrive("BBBBBB", tdMoveKind(1, 0), millis()); std::vector<uint8_t> before = tdBlock();
    CHECK(before.size() >= 3 + 24 && before[2 + 8] == TTT_THEIRS, "(saved again once the store takes it)");
    sim::nvsFree = NVS_SPARE + TTT_ROOM - 1;
    CHECK(tttPlay(8, millis()) && tdBlock() == before && tdIs("BBBBBB", "T...M...M", TTT_MINE, TTT_PLAYING), "with the settings store nearly full the games keep to memory: nothing that matters more is squeezed");
    sim::nvsFree = NVS_SPARE + TTT_ROOM;
    tttArrive("BBBBBB", tdMoveKind(3, 1), millis());
    CHECK(tdBlock() != before && tdBlock()[2 + 8 + 8] == TTT_MINE, "and are written again as soon as there is room");
    sim::nvsFree = 400; }
}
// A unit that starts up with a block it cannot believe
static void t_td_corrupt_boot_1() {
  tdBoot();
  friendSel = 0; tttNew(millis()); tttPlay(0, millis()); run(4000);
  std::vector<uint8_t> b = tdBlock();
  b[2 + 8] = 7;                                          // a square that is no square
  tdPut(b); sim::nvsSave();
  noSaves = true;                                        // (so that nothing of this start writes over it)
}
static void t_td_corrupt_boot_2() {
  relayOn(); tdRoster(); onBattery(); bootLive(13); quiet(); run(3000);
  CHECK(!halted && tttN == 0 && tttOwedN == 0 && sim::nvs.count("ttt") == 1, "started on a spoiled block: it starts, with no games, and the block is let be until there is something to save");
  CHECK(sim::relayPosts.size() >= 1 && friendN == 4 && tdOut(sim::relayPosts.back()) == "?", "everything else of the start is as ever: it checks in, and sends nothing it did not mean to");
  friendSel = 0;
  CHECK(tttNew(millis()) && tttPlay(8, millis()), "(a new game)"); run(4000);
  saveCare(); gapNext = 60;
}
static void t_td_corrupt_boot_3() {
  relayOn(); tdRoster(); onBattery(); bootLive(14); quiet(); run(3000);
  CHECK(tttN == 1 && tdIs("BBBBBB", "........M", TTT_MINE, TTT_PLAYING), "and the game played after it is kept like any other");
}

// The gift-wrap reset
static void t_td_wrap_1() {
  tdBoot();
  friendSel = 0; tttNew(millis()); tttPlay(4, millis()); run(4000);
  sim::wifiInRange = false; sim::wifiConnected = false; run(500);
  tttArrive("BBBBBB", tdMoveKind(1, 0), millis()); tttPlay(8, millis());
  CHECK(sim::nvs.count("ttt") == 1 && tttN == 1 && tttOwedN == 1, "(a game, and a move not yet sent)");
  key('G'); run(1000); key('G');
  CHECK(halted, "(G twice: reset for gift wrapping, and off)");
  CHECK(sim::nvs.count("ttt") == 0 && tttN == 0 && tttOwedN == 0, "the gift-wrap reset clears the games and what was owed, with everything else");
  gapNext = 86400; sim::wifiSaved = false;
}
static void t_td_wrap_2() {
  sim::nvsLoad();
  CHECK(sim::nvs.count("ttt") == 0, "nothing of tic-tac-toe was written back on the way out");
  relayOn(); tdRoster(); onBattery();
  sim::resetReason = ESP_RST_POWERON;
  sim::portalUser = true; sim::portalOwner = "Mo"; sim::portalPet = 1; sim::portalPetName = "Pip";
  boot(); quiet(); run(5000);
  CHECK(everSetUp && !sim::relayPosts.empty(), "(the new owner has set it up, and it has checked in)");
  CHECK(tttN == 0 && tttOwedN == 0 && outboxN == 0 && tttWaiting() == 0, "the new owner starts with no games");
  { bool any = false; for (auto& b : sim::relayPosts) if (tdOut(b) != "?") any = true; CHECK(!any, "and the move the old owner never sent does not go out under the new one"); }
}

// Six games and a seventh friend
static void t_td_seventh() {
  relayOn();
  g_relay.roster.clear();
  const char* ids[8] = { "A00001", "A00002", "A00003", "A00004", "A00005", "A00006", "A00007", "A00008" };
  for (int i = 0; i < 8; i++) { g_relay.roster.push_back(std::string("f ") + ids[i] + " " + std::to_string(i % 4) + " 0 Kid" + std::to_string(i + 1)); g_relay.roster.push_back(std::string("c ") + ids[i] + " 0 1 0 0 1"); }
  onBattery(); bootLive(12); quiet(); run(2000);
  CHECK(friendN == 8, "(eight friends who all play)");
  auto sel = [&](const char* id) { for (int i = 0; i < friendN; i++) if (!strcmp(friends[i].id, id)) friendSel = i; };
  for (int i = 0; i < 6; i++) { sel(ids[i]); CHECK(tttNew(millis()), "(a game)"); run(3000); }
  CHECK(tttN == TTT_MAX, "(six games, one for each of six friends)");
  // played in since: 3, 1, 5, 2, 6 (so the first to be played in least recently is the fourth friend's, then the third's)
  for (int i : { 2, 0, 4, 1, 5 }) { sel(ids[i]); CHECK(tttPlay(i, millis()), "(a move)"); tdNoAgain(); run(3000); }
  size_t got0 = g_relay.received.size();
  sel(ids[6]);
  CHECK(tttNew(millis()) && tttN == TTT_MAX && tdGame(ids[6]) != nullptr && tdGame(ids[3]) == nullptr, "a seventh friend's game takes the place of the one least recently played in");
  { bool rest = true; for (int i : { 0, 1, 2, 4, 5 }) if (!tdGame(ids[i]) || tttCount(*tdGame(ids[i]), TTT_MINE) != 1) rest = false; CHECK(rest, "and the other five are untouched"); }
  run(3000);
  CHECK(g_relay.received.size() == got0 + 1 && g_relay.received.back() == std::string(ids[6]) + ":15", "(the new game goes out as NEW)");
  // the friend whose game made room moves in it: there is no such game here any more, and it is told
  g_relay.waiting.push_back(tdW(ids[3], tdMoveKind(0, 4))); tdSync(); run(3000);
  CHECK(g_relay.received.back() == std::string(ids[3]) + ":17" && tdGame(ids[3]) == nullptr && tttN == TTT_MAX, "a move in the game that made room is answered with VOID, and takes no place");
  // an incoming start makes room the same way; next least recent is the third friend's
  g_relay.waiting.push_back(tdW(ids[7], MK_TTT_NEW)); tdSync();
  CHECK(tdGame(ids[7]) != nullptr && tdGame(ids[7])->first == TTT_THEIRS && tdGame(ids[2]) == nullptr && tttN == TTT_MAX, "a game an eighth friend starts makes room in the same way");
  // a record that holds no game goes before any game; the game on the glass never goes
  tttArrive(ids[7], MK_TTT_VOID, millis()); run(3000);
  CHECK(tdGame(ids[7]) != nullptr && tdGame(ids[7])->first == TTT_NONE, "(the eighth friend's game is called off: its record holds no game)");
  sel(ids[3]);
  CHECK(tttNew(millis()) && tdGame(ids[3]) != nullptr && tdGame(ids[7]) == nullptr && tdGame(ids[0]) != nullptr, "a record with no game in it makes room before any game does");
  run(3000);
  { sel(ids[0]); tdOpen(friendSel); uint32_t low = tdGame(ids[0])->stamp; bool least = true; for (int i = 0; i < tttN; i++) if (ttt[i].stamp < low) least = false;
    CHECK(least, "(the first friend's game is now the least recently played, and it is the one on the glass)");
    tttArrive(ids[2], MK_TTT_NEW, millis());
    CHECK(tdGame(ids[0]) != nullptr && tdGame(ids[2]) != nullptr && tttN == TTT_MAX, "the game on the glass does not make room: the next least recent does");
    tdShut(); }
  CHECK(tdAllSound() && !halted, "(and all six records are sound)");
  // looked for and not made
  CHECK(tttFor("A00099", false) == nullptr && tttFor("", true) == nullptr && tttFor(nullptr, true) == nullptr && tttFor("TOOLONG7", true) == nullptr && tttFor("A B", true) == nullptr && tttN == TTT_MAX,
        "asking for a game there is none of makes none, and no record is made for a name that is no unit's");
}

// ---------- the radio while the board is open ----------
// Keeps the board open for this long, noting every request as it is made (the letters are meet.inc's)
static void tdStay(MeetTrace& tr, unsigned long ms) {
  unsigned long end = sim::ms + ms;
  while (sim::ms < end && !halted) { tdKeepOpen(); tr.go(end - sim::ms < 500 ? end - sim::ms : 500); }
}
// The times of the S's in a trace
static std::vector<long> tdTimes(const std::string& trace, char letter = 'S') {
  std::vector<long> t; size_t at = 0;
  while (at < trace.size()) { size_t e = trace.find(' ', at); if (e == std::string::npos) e = trace.size(); if (trace[e - 1] == letter) t.push_back(atol(trace.c_str() + at)); at = e + 1; }
  return t;
}
static void t_td_radio_pace() {
  tdBoot();
  friendSel = 0;
  run(5000);
  MeetTrace tr; tr.begin(); tr.go(50000);
  CHECK(tr.n <= 1 && tdRadioOff(), "(the board shut: at most one check-in in fifty seconds, and the radio off between)");
  // open
  tdOpen(0); tr.begin(); tdStay(tr, 41000);
  std::vector<long> s = tdTimes(tr.text);
  bool every4 = s.size() >= 10 && s.size() <= 11 && s[0] <= 1500;
  for (size_t i = 2; i < s.size(); i++) if (s[i] - s[i - 1] < 3900 || s[i] - s[i - 1] > 4200) every4 = false;
  if (!every4) printf("      %s\n", tr.text.c_str());
  CHECK(every4, "the board open: a check-in at once, then one every four seconds");
  CHECK(meetCount(tr.text, 'M') == 0 && meetCount(tr.text, 'W') == 0 && (int)s.size() == tr.n, "and they are the ordinary POST /sync, nothing else");
  CHECK(wifiBusy && WiFi.on && (meetHeld || netJob != 0), "the radio stays up between them");
  { bool held = true; for (int i = 0; i < 80; i++) { tdKeepOpen(); run(100); if (!WiFi.on || !wifiBusy) held = false; } CHECK(held, "for eight seconds on end it is never switched off"); }
  CHECK(friendFails == 0 && sim::relayPosts.back().find("&gm=1") != std::string::npos && tdOut(sim::relayPosts.back()) == "?", "(each is a whole check-in, with nothing to send)");
  // a friend's move arrives within one of them
  CHECK(tttNew(millis()), "(a game)"); run(2000);
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 4)));   // (does not fit: this toy moves first. What matters is how soon it is heard)
  { unsigned long t0 = millis(); while (millis() - t0 < 8000 && tdGame("BBBBBB")->first != TTT_NONE) { tdKeepOpen(); run(100); }
    CHECK(millis() - t0 <= 5200, "what a friend sends is on this toy within five seconds"); }
  // shut
  tdKeepOpen(); run(1700);
  tdShut(); tr.begin();
  run(300);
  { unsigned long t0 = millis(); while (millis() - t0 < 5000 && !tdRadioOff()) run(50);
    CHECK(tdRadioOff() && millis() - t0 <= 2500, "the board shut: the radio is off as soon as the request that was running is back"); }
  size_t n0 = (size_t)tr.n;
  tr.go(44000);
  CHECK(tdRadioOff() && !tttWantsRadio(), "45 seconds after it shut the radio is off, with nothing left held");
  CHECK(n0 <= 1 && (size_t)tr.n == n0, "and once the request that was running is back, no other is made in that time: the radio is not switched on again for one last four-second turn");
  tr.begin(); tr.go(200000);
  s = tdTimes(tr.text);
  bool minute = s.size() == 3 || s.size() == 4;
  for (size_t i = 1; i < s.size(); i++) if (s[i] - s[i - 1] != 60993) minute = false;
  if (!minute) printf("      %s\n", tr.text.c_str());
  CHECK(minute && (int)s.size() == tr.n, "and the one-minute rhythm is back, to the millisecond (60,993 from one to the next, as ever)");
  CHECK(tdRadioOff(), "(the radio off again between them)");
}
static void t_td_radio_move() {
  tdBoot();
  friendSel = 0;
  tdOpen(0);
  MeetTrace tr; tr.begin(); tdStay(tr, 9000);
  // wait for an answer to have just come back, then move
  { size_t p = sim::relayPosts.size(); while (sim::relayPosts.size() == p) { tdKeepOpen(); run(20); } while (netJob != 0) run(10); run(200); }
  unsigned long t0 = millis(); size_t p0 = sim::relayPosts.size();
  CHECK(tttNew(millis()), "(a start, just after a check-in came back)");
  while (sim::relayPosts.size() == p0 && millis() - t0 < 6000) { tdKeepOpen(); run(10); }
  CHECK(millis() - t0 <= 1300 && tdOut(sim::relayPosts.back()) == "BBBBBB:15", "a start goes out within about a second, not at the next four-second turn");
  { size_t p = sim::relayPosts.size(); while (netJob != 0) run(10); run(300);
    t0 = millis(); p0 = sim::relayPosts.size(); (void)p;
    CHECK(tttPlay(4, millis()), "(a move)");
    while (sim::relayPosts.size() == p0 && millis() - t0 < 6000) { tdKeepOpen(); run(10); }
    CHECK(millis() - t0 <= 1300 && tdOut(sim::relayPosts.back()) == "BBBBBB:24", "and so does a move"); }
  // one check-in at a time: while one is in the air (the rig's internet task is held back here for six seconds),
  // nothing else is started, whatever falls due and whatever is tapped
  { while (netJob != 0) run(10); run(200);
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 0)));            // (their answer, so that this toy can move again)
    int guard = 0; while (netJob != 1 && guard++ < 20000) { tdKeepOpen(); loop(); if (netJob != 1) netMirror(); }
    CHECK(netJob == 1 && !netMeetJob, "(a check-in is in the air)");
    size_t posts = sim::relayPosts.size(); unsigned long began = wifiStartedAt, tried = friendTriedAt; t0 = millis();
    bool one = true; int made = 0;
    while (millis() - t0 < 6000) {
      tdKeepOpen(); loop();
      if (millis() - t0 > 1000 && made == 0) { if (tttNew(millis())) made++; }
      if (millis() - t0 > 3000 && made == 1) { if (tttPlay(2, millis())) made++; }
      if (netJob != 1 || sim::relayPosts.size() != posts || wifiStartedAt != began || friendTriedAt != tried) one = false;
    }
    CHECK(made == 2 && (long)(millis() - friendNextAt) > 1500, "(a start and a move were made meanwhile, and the next check-in has been due for seconds)");
    CHECK(one, "for six seconds with a check-in in the air, a four-second turn long past and two things tapped: no other check-in is begun");
    netMirror(); posts = sim::relayPosts.size(); t0 = millis();
    while (sim::relayPosts.size() == posts && millis() - t0 < 5000) { tdKeepOpen(); run(10); }
    run(1500);
    CHECK(sim::relayPosts.size() == posts + 1 && outboxN == 0 && tttOwedN == 0, "when it is back, one more follows, and carries what was waiting"); }
  // tapped over and over: never closer than a second from one asking to the next
  tr.begin();
  for (int i = 0; i < 12; i++) { tttNew(millis()); tdStay(tr, 300); }
  tdStay(tr, 3000);
  { std::vector<long> s = tdTimes(tr.text); bool spaced = s.size() >= 3;
    for (size_t i = 1; i < s.size(); i++) if (s[i] - s[i - 1] < 1000) spaced = false;
    if (!spaced) printf("      %s\n", tr.text.c_str());
    CHECK(spaced && outboxN == 0 && tttOwedN == 0, "starting over and over, as fast as a child can tap: the check-ins are never closer than a second, and everything goes"); }
  // far more starts than any game needs: twelve in a row are taken, then one every ten seconds
  { run(130000);                                         // (the allowance is full again)
    int took = 0; for (int i = 0; i < 40; i++) { if (tttNew(millis())) took++; tdStay(tr, 1500); }
    CHECK(took >= 12 + 5 && took <= 12 + 7, "forty starts in a minute: twelve are taken at once, then one every ten seconds (the relay's allowance for game messages is never reached)");
    tdStay(tr, 5000);
    CHECK(outboxN == 0 && tttOwedN == 0, "(and those go)"); }
  // a move made with the board shut (it cannot be, but nothing depends on that): it goes as a wave goes, at once
  tdShut(); run(3000);
  t0 = millis(); p0 = sim::relayPosts.size();
  CHECK(tttNew(millis()), "(a start with the board shut)");
  run(4000);
  CHECK(sim::relayPosts.size() == p0 + 1 && tdOut(sim::relayPosts.back()) == "BBBBBB:16", "with the board shut a game message still goes at once, like a wave");
  (void)t0;
  run(3000);
  CHECK(tdRadioOff(), "(and the radio is off again after it)");
}
static void t_td_radio_weather() {
  tdBoot();
  friendSel = 0;
  MeetTrace tr; tr.begin();
  tr.go(60000);
  tdOpen(0);
  // open for twenty minutes: the weather visit falls due at 1,200,000 ms after the start-up's own, as ever
  tdStay(tr, 19UL * 60000UL + 20000UL);
  std::vector<long> w = tdTimes(tr.text, 'W'), s = tdTimes(tr.text, 'S');
  if (w.size() != 1) printf("      weather visits: %zu\n", w.size());
  CHECK(w.size() == 1 && w[0] >= 1195000 - 5000 && w[0] <= 1200000 + 2000, "the board open for twenty minutes: the 20-minute weather visit is still made, when it falls due");
  CHECK(s.size() > 250 && wifiBusy, "(with a check-in every four seconds all the while, about 290 of them)");
  { bool after = false; for (long t : s) if (t >= w[0] && t <= w[0] + 3000) after = true; CHECK(after && timeOK && haveWx, "and the visit is the whole of it: the weather, the clock, and its own check-in"); }
  // the update check gets its turn too
  { size_t u0 = 0; for (auto& u : sim::urls) if (u.find("/ota/manifest.json") != std::string::npos) u0++;
    otaCheckNow = true; fetchNow = true;
    tdStay(tr, 6000);
    size_t u1 = 0; for (auto& u : sim::urls) if (u.find("/ota/manifest.json") != std::string::npos) u1++;
    CHECK(u1 == u0 + 1 && wifiBusy, "an update check that is asked for while the board is open is made, and the radio is still up for the board after it"); }
  // past the longest the board ever stays open, the radio is let go whatever the board says
  tr.begin(); tdStay(tr, 75000);
  CHECK(tttOpen && ui == UI_TTT && !tttWantsRadio(), "(twenty and a half minutes on, with the board still claiming to be open)");
  tr.begin(); tdStay(tr, 130000);
  s = tdTimes(tr.text);
  CHECK(s.size() <= 3 && tdRadioOff(), "the radio is no longer kept up for it: the check-ins are a minute apart again");
  tdShut(); run(200); tdOpen(0); tr.begin(); tdStay(tr, 20000);
  CHECK(tdTimes(tr.text).size() >= 4, "(shut and opened again, it asks every four seconds again)");
}
static void t_td_radio_fail() {
  tdBoot();
  friendSel = 0;
  tdOpen(0);
  MeetTrace tr; tr.begin(); tdStay(tr, 9000);
  g_relay.status = 500; g_relay.why = "down";
  tr.begin(); tdStay(tr, 75000);
  std::vector<long> s = tdTimes(tr.text);
  bool backs = s.size() >= 5 && s.size() <= 7;
  // the first of these is the last on the four-second turn; after it failed: 8 seconds, then 12, then every 16
  const long want[4] = { 8000, 12000, 16000, 16000 };
  for (size_t i = 1; i < s.size() && i <= 4; i++) if (s[i] - s[i - 1] < want[i - 1] + 800 || s[i] - s[i - 1] > want[i - 1] + 1300) backs = false;
  if (!backs) printf("      %s\n", tr.text.c_str());
  CHECK(backs, "a relay that fails while the board is open is asked again after 8 seconds, then 12, then every 16: not every four");
  CHECK(friendFails == 1 && wifiBusy, "(the usual count of failures has gone up by one only, and the radio is still up)");
  // it answers again
  g_relay.status = 200;
  tr.begin(); tdStay(tr, 30000);
  s = tdTimes(tr.text);
  CHECK(s.size() >= 5 && friendFails == 0 && meetCount(tr.text, 'W') == 1, "when it answers again the four-second turn is back (and, as after any failure, the weather and the clock are fetched straight away)");
  // failing, and then the board is shut: the usual waits begin at their beginning
  g_relay.status = 500;
  tdStay(tr, 30000);
  tdShut(); tr.begin(); tr.go(59000);
  CHECK(tr.n == 0 && tdRadioOff() && friendFails == 1, "shut while the relay is failing: no request for the next minute, the radio off");
  tr.go(4000);
  CHECK(tr.n == 1 && friendFails == 2, "then one, a minute after it shut, as after a first failure");
  tr.begin(); tr.go(118000);
  CHECK(tr.n == 0, "and the next not for two minutes: the usual waits, from their beginning");
  tr.go(5000);
  CHECK(tr.n == 1 && friendFails == 3 && tdRadioOff(), "(then it comes)");
  // a failure after a good answer starts the short waits from their beginning again
  g_relay.status = 200; tdOpen(0); tr.begin(); tdStay(tr, 20000);
  CHECK(friendFails == 0 && tdTimes(tr.text).size() >= 3, "(open again, the relay answering)");
  g_relay.status = 500; tr.begin(); tdStay(tr, 26000);
  { std::vector<long> f = tdTimes(tr.text);
    bool again = f.size() == 3 && f[1] - f[0] >= 8800 && f[1] - f[0] <= 9300 && f[2] - f[1] >= 12800 && f[2] - f[1] <= 13300;
    if (!again) printf("      %s\n", tr.text.c_str());
    CHECK(again, "after a good answer the next failure is followed by 8 seconds again, then 12"); }
  tdShut(); run(1000);
}
static void t_td_radio_nowifi() {
  tdBoot();
  friendSel = 0;
  tdOpen(0);
  MeetTrace tr; tr.begin(); tdStay(tr, 9000);
  CHECK(wifiBusy && tr.n >= 2, "(the board open, the radio up)");
  // the WiFi goes away
  sim::wifiInRange = false; sim::wifiConnected = false;
  tr.begin();
  long on = 0, all = 0;
  for (int i = 0; i < 3000; i++) { tdKeepOpen(); tr.go(100); all++; if (WiFi.on) on++; }
  CHECK(tr.n == 0 && friendFails >= 2, "(five minutes with no WiFi: no request gets through)");
  if (on * 100 >= all * 40) printf("      radio on %ld of %ld\n", on, all);
  CHECK(on * 100 < all * 40, "the board open and no WiFi: the radio is not kept searching; it looks for 20 seconds, then waits a minute, two, five, as for waves");
  // a move made now still tries at once, as a wave does
  { tr.begin(); while (WiFi.on) { tdKeepOpen(); run(100); } CHECK(tttNew(millis()), "(a start, with the radio off)"); tdKeepOpen(); run(1000); CHECK(WiFi.on, "a move made without WiFi switches the radio on to look, at once"); }
  sim::wifiInRange = true;
  { unsigned long t0 = millis(); while (g_relay.received.empty() && millis() - t0 < 1250000UL) { tdKeepOpen(); run(100); }
    CHECK(!g_relay.received.empty() && g_relay.received.back() == "BBBBBB:15", "and it goes out the next time it looks for the WiFi and finds it"); }
  tr.begin(); tdStay(tr, 20000);
  CHECK(tdTimes(tr.text).size() >= 4 && friendFails == 0, "with the four-second turn back after it");
  tdShut(); run(45000);
  CHECK(tdRadioOff(), "(shut: the radio off)");
}
static void t_td_radio_guards() {
  tdBoot();
  friendSel = 0;
  // the flag set and the screen not the board; the board showing and the flag not set
  MeetTrace tr;
  tttOpen = true; ui = UI_WORLD;
  tr.begin(); for (int i = 0; i < 60; i++) { lastTouchAt = millis(); tr.go(500); }
  CHECK(!tttWantsRadio() && tr.n <= 1 && tdRadioOff(), "the flag left set with the board no longer the screen: the radio is not kept, and nothing is asked faster");
  // (Joined with part B: the board's screen up with the flag not set cannot last. Its own code either opens it properly
  // or, with nobody on it to play with, sends it home. Either way the flag and the screen agree within one picture.)
  tttOpen = false; ui = UI_TTT; uiUntil = millis() + 3600000UL;
  run(200);
  CHECK(tttOpen == (ui == UI_TTT), "the board's screen put up without asking: the flag and the screen agree again at once");
  tdShut(); run(45000);
  // a way out that only changes the screen (the cards' own clock does this to any card left alone)
  tdOpen(0); tr.begin(); tdStay(tr, 10000);
  CHECK(tttWantsRadio() && wifiBusy && tr.n >= 2, "(open, asking every four seconds)");
  uiUntil = millis() - 1; run(300);
  CHECK(ui != UI_TTT && !tttWantsRadio(), "(the screen has gone back to the world)");
  run(3000);
  CHECK(tdRadioOff(), "left by a way that did not say so: the radio is let go all the same");
  tr.begin(); tr.go(45000);
  CHECK(tr.n <= 1 && tdRadioOff(), "and nothing more is asked for it");
  tttOpen = false;
  // nobody touching it: past the board's own three minutes (and half a minute's grace) the radio is let go
  tdOpen(0); tr.begin(); tdStay(tr, 5000);
  unsigned long t0 = millis();
  while (millis() - t0 < 205000UL) { uiUntil = millis() + 3600000UL; tr.go(500); }
  CHECK(tttWantsRadio() && wifiBusy, "(three minutes and twenty-five seconds without a touch: still kept)");
  while (millis() - t0 < 216000UL) { uiUntil = millis() + 3600000UL; tr.go(500); }
  CHECK(!tttWantsRadio() && tdRadioOff() && tttOpen && ui == UI_TTT, "a board that stays up untouched past three and a half minutes no longer keeps the radio, whatever it says");
  lastTouchAt = millis(); run(600);
  CHECK(tttWantsRadio(), "(a touch, and it is kept again)");
  // asleep, the battery nearly flat, friends off
  { uint8_t mode = (uint8_t)pet.mode; pet.mode = P_SLEEP; CHECK(!tttWantsRadio(), "asleep: nothing is asked, as for waves"); pet.mode = (decltype(pet.mode))mode; }
  { unsigned long was = lowBatSince; bool bp = batPresent, ch = charging; batPresent = true; charging = false; lowBatSince = 1; CHECK(!tttWantsRadio(), "the battery about to switch it off: the radio is not kept for a game"); lowBatSince = was; batPresent = bp; charging = ch; }
  { const char* was = relayUrl; relayUrl = ""; CHECK(!tttWantsRadio(), "no relay: no radio"); relayUrl = was; }
  { char k = friendKey[0]; friendKey[0] = 0; CHECK(!tttWantsRadio(), "no key yet: no radio"); friendKey[0] = k; }
  tdKeepOpen();
  CHECK(tttWantsRadio(), "(and with all of those put back it is kept)");
  tdShut(); run(45000);
  CHECK(tdRadioOff(), "(shut: off)");
}
// From the meeting place to the board and back, without the world between: the radio is never stranded
static void t_td_radio_switch() {
  meetRelayOn(); tdRoster(); onBattery(); bootLive(12); quiet(); run(3000);
  friendSel = 0;
  enterMeet(millis());
  MeetTrace tr; tr.begin();
  meetStay(9000);
  CHECK(meetOpen && meetHeld && g_meet.bodies.size() >= 2, "(in the meeting place, looking every four seconds)");
  size_t m0 = g_meet.bodies.size();
  // straight to the board
  friendSel = 0; enterTtt(millis()); tdKeepOpen();
  tr.begin();
  bool up = true;
  { unsigned long e = millis() + 20000; while (millis() < e) { tdKeepOpen(); tr.go(1); if (!WiFi.on || !wifiBusy) up = false; } }   // (looked at after every single loop)
  CHECK(!meetOpen && g_meet.byes == 1 && g_meet.bodies.size() == m0 + 1, "from the meeting place straight to the board: the place gets its goodbye, once, and no more looks");
  CHECK(up && tdTimes(tr.text).size() >= 4, "the radio never goes off in between, and the board's check-ins come every four seconds");
  // and straight back
  tttOpen = false; ui = UI_WORLD; enterMeet(millis());
  tr.begin(); up = true;
  { unsigned long e = millis() + 20000; while (millis() < e) { meetKeepOpen(); tr.go(1); if (!WiFi.on || !wifiBusy) up = false; } }
  CHECK(meetOpen && up && meetCount(tr.text, 'M') >= 4 && meetCount(tr.text, 'S') <= 1, "from the board straight to the meeting place: looks every four seconds, the check-ins back to their minute, the radio up throughout");
  leaveMeet(millis());
  run(45000);
  CHECK(tdRadioOff() && !meetByeOwed && !tttWantsRadio() && g_meet.byes == 2, "home from there: 45 seconds on the radio is off and nothing is held");
  // the board opened while a look into the place was still in the air
  enterMeet(millis()); meetStay(6000);
  { int guard = 0; while (!(netJob == 1 && netMeetJob) && guard++ < 6000) { meetKeepOpen(); loop(); if (!(netJob == 1 && netMeetJob)) netMirror(); }
    CHECK(netJob == 1 && netMeetJob, "(a look is in the air)");
    friendSel = 0; enterTtt(millis()); tdKeepOpen(); }
  tr.begin(); up = true;
  { unsigned long e = millis() + 15000; while (millis() < e) { tdKeepOpen(); tr.go(1); if (!WiFi.on || !wifiBusy) up = false; } }
  CHECK(up && !meetOpen && tdTimes(tr.text).size() >= 3 && wifiBusy, "the board opened while a look was in the air: that look comes back, the goodbye goes, and the board has the radio");
  tdShut(); run(45000);
  CHECK(tdRadioOff() && !meetByeOwed && !meetHeld, "and shut: off, nothing held");
}
// With the board never opened, what goes to the internet over an hour, and when, is exactly what it was before
// tic-tac-toe. The traces are meet.inc's, which were measured before the meeting place was built; on the scaffold
// this work began from (commit 73b321d) that file's own checks of them passed, so they are that scaffold's too.
static void tdHourSame(const MeetTrace& tr, const char* want, const char* what) {
  bool same = tr.text == want;
  if (!same) printf("    was:  %s\n    now:  %s\n", want, tr.text.c_str());
  CHECK(same, what);
  CHECK(!tttOpen && !tttWanted && tttRadioSince == 0 && tttFails == 0 && !meetHeld, "(nothing of the board's radio was ever switched on)");
}
// ---------- the last move sent again, and both tapping at once, through the toy ----------
static TttSide& tdSideOf(const char* id) { static TttSide none; const TttGame* g = tdGame(id); if (!g) { memset(&none, 0, sizeof(none)); return none; } return tttSide[g - ttt]; }
// The times (since `since`) of the check-ins after the `from`th that carried exactly this in out=, as they are made
struct TdCarry { size_t seen; unsigned long since; std::string item; std::vector<long> at; int others = 0;
  void begin(const std::string& what, unsigned long t) { seen = sim::relayPosts.size(); since = t; item = what; at.clear(); others = 0; }
  void look() { for (; seen < sim::relayPosts.size(); seen++) { std::string o = tdOut(sim::relayPosts[seen]); if (o == item) at.push_back((long)(millis() - since)); else if (o != "?") others++; } }
  void stay(unsigned long ms, bool open = true) { unsigned long end = sim::ms + ms; while (sim::ms < end && !halted) { if (open) tdKeepOpen(); run(100); look(); } }
};
// A game with Sam's kitten in which this toy has started and taken the middle, both gone to the relay. True: they went.
static bool tdMoved(int square = 4) {
  friendSel = 0;
  if (!tttNew(millis()) || !tttPlay(square, millis())) return false;
  for (int i = 0; i < 100 && !tdSideOf("BBBBBB").gone; i++) { tdKeepOpen(); run(100); }
  return tdSideOf("BBBBBB").gone && outboxN == 0 && tttOwedN == 0;
}
static void t_td_again_three() {
  tdBoot();
  tdOpen(0);
  TdSide s0 = tdSide();
  CHECK(tdMoved(), "(a start and a move, both gone to the relay; the board stays open)");
  TttSide& sd = tdSideOf("BBBBBB");
  CHECK(sd.again == 24 && sd.sends == 0 && g_relay.received.back() == "BBBBBB:24", "(the move is the one to send again; nothing has come of the friend)");
  TdCarry c; c.begin("BBBBBB:24", sd.at);
  c.stay(14000 - (millis() - sd.at));
  CHECK(c.at.empty() && c.others == 0, "for the first fourteen seconds nothing is sent again");
  c.stay(300000);
  bool three = c.at.size() == 3 && c.at[0] >= 15000 && c.at[0] <= 19500 && c.at[1] >= 45000 && c.at[1] <= 49500 && c.at[2] >= 120000 && c.at[2] <= 124500;
  if (!three) { printf("      sent again at:"); for (long t : c.at) printf(" %ld", t); printf("\n"); }
  CHECK(three, "the friend silent: the same move goes again 15 seconds after it went, again at 45, and a last time at 2 minutes (each on the next check-in after that)");
  CHECK(c.others == 0 && sd.sends == 3 && outboxN == 0 && tttOwedN == 0, "three times and no fourth, in five minutes; nothing else is sent");
  { int n = 0; for (auto& r : g_relay.received) if (r == "BBBBBB:24") n++; CHECK(n == 4, "(the relay had the move four times in all)"); }
  CHECK(tdSideSame(s0, tdSide()) && tdIs("BBBBBB", "....M....", TTT_MINE, TTT_PLAYING), "no row in the mail, no XP, no note, and the board is as it was");
  // the move that ends a game is sent again like any other
  { unsigned long now = millis();
    tttArrive("BBBBBB", tdMoveKind(1, 3), now); tttPlay(0, now); run(3000); tttArrive("BBBBBB", tdMoveKind(3, 5), now); tttPlay(8, now);
    CHECK(tdIs("BBBBBB", "M..TMT..M", TTT_MINE, TTT_WON), "(this toy wins)");
    for (int i = 0; i < 100 && !sd.gone; i++) { tdKeepOpen(); run(100); }
    int won = tdMoveKind(4, 8);
    CHECK(sd.gone && sd.again == won, "(the winning move has gone)");
    TdCarry w; w.begin("BBBBBB:" + std::to_string(won), sd.at); w.stay(200000);
    CHECK(w.at.size() == 3 && w.others == 0, "the move that ended the game is sent again three times too: the friend may never have seen how it ended"); }
  // a move that has not yet gone to the relay is not sent again, and its three turns are not used up meanwhile
  { CHECK(tttNew(millis()), "(a new game)"); for (int i = 0; i < 50 && tttOwedN; i++) { tdKeepOpen(); run(100); }
    sim::wifiInRange = false; sim::wifiConnected = false; run(500);
    CHECK(tttPlay(4, millis()), "(a move made with the WiFi away)");
    TdCarry c; c.begin("x", millis()); c.stay(130000);
    CHECK(!sd.gone && sd.sends == 0 && tttOwedN == 1 && outboxN == 1, "a move still waiting to go is not sent again, however long it waits: one copy is owed, and none of its turns has passed");
    for (int i = 0; i < 400 && wifiBusy; i++) { tdKeepOpen(); run(100); }
    sim::wifiInRange = true; friendNextAt = millis();
    for (int i = 0; i < 200 && !sd.gone; i++) { tdKeepOpen(); run(100); }
    CHECK(sd.gone && tttOwedN == 0, "(the WiFi back, it goes)");
    c.begin("BBBBBB:24", sd.at); c.stay(50000);
    CHECK(c.at.size() == 2 && c.at[0] >= 15000 && c.at[1] >= 45000, "and its turns are counted from when it went"); }
  tdShut();
}
static void t_td_again_cancel() {
  tdBoot();
  tdOpen(0);
  TdCarry c;
  // the friend's next move
  CHECK(tdMoved(), "(a move has gone)");
  c.begin("BBBBBB:24", millis());
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 0))); c.stay(140000);
  CHECK(tdIs("BBBBBB", "T...M....", TTT_MINE, TTT_PLAYING) && c.at.empty() && c.others == 0 && tdSideOf("BBBBBB").again == 0, "the friend's next move arrives: nothing is sent again");
  // a move of the friend's that is only a repeat ends nothing: this toy's answer still goes again
  CHECK(tttPlay(8, millis()), "(this toy answers)");
  for (int i = 0; i < 100 && !tdSideOf("BBBBBB").gone; i++) { tdKeepOpen(); run(100); }
  c.begin("BBBBBB:46", millis());
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(1, 0))); c.stay(25000);
  CHECK(c.at.size() == 1 && c.others == 0 && tdIs("BBBBBB", "T...M...M", TTT_MINE, TTT_PLAYING), "the friend's last move arriving a second time (it may be sending again for want of this toy's answer) does not stop the answer going again");
  // this toy's own next move: that one is sent again, the old one no more
  g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(3, 1))); c.stay(6000);
  CHECK(tttPlay(7, millis()), "(the friend moves, this toy moves again)");
  for (int i = 0; i < 100 && !tdSideOf("BBBBBB").gone; i++) { tdKeepOpen(); run(100); }
  { int next = tdMoveKind(4, 7); c.begin("BBBBBB:" + std::to_string(next), millis()); c.stay(25000);
    CHECK(c.at.size() == 1 && c.others == 0 && tdSideOf("BBBBBB").again == next, "after this toy's next move it is that move which goes again, and no older one"); }
  // this toy starts over
  CHECK(tttNew(millis()), "(this toy starts over)"); c.stay(3000);
  c.begin("x", millis()); c.stay(140000);
  CHECK(c.others == 0 && tdSideOf("BBBBBB").again == 0, "after this toy starts over nothing is sent again (a start is never sent again)");
  // a VOID from the friend
  CHECK(tttPlay(4, millis()), "(a first move in the new game)");
  for (int i = 0; i < 100 && !tdSideOf("BBBBBB").gone; i++) { tdKeepOpen(); run(100); }
  g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_VOID)); c.stay(8000);
  CHECK(tdIs("BBBBBB", ".........", TTT_NONE, TTT_PLAYING) && g_relay.received.back() == "BBBBBB:17", "(a VOID arrives; it is answered)");
  c.begin("x", millis()); c.stay(140000);
  CHECK(c.others == 0 && tdSideOf("BBBBBB").again == 0, "after a VOID nothing is sent again (nor is a VOID)");
  // the friend starts over
  CHECK(tdMoved(), "(a new game, a move gone)");
  g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_AGAIN)); c.begin("x", millis()); c.stay(140000);
  CHECK(tdIs("BBBBBB", ".........", TTT_THEIRS, TTT_PLAYING) && c.others == 0 && tdSideOf("BBBBBB").again == 0, "the friend starts over: nothing is sent again");
  // the friend's move ends the game
  { unsigned long now = millis();
    tttArrive("BBBBBB", tdMoveKind(0, 0), now); tttPlay(3, now); c.stay(3000); tttArrive("BBBBBB", tdMoveKind(2, 1), now); tttPlay(4, now);
    for (int i = 0; i < 100 && !tdSideOf("BBBBBB").gone; i++) { tdKeepOpen(); run(100); }
    g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 2))); c.begin("x", millis()); c.stay(140000);
    CHECK(tdIs("BBBBBB", "TTTMM....", TTT_THEIRS, TTT_LOST) && c.others == 0, "the friend's move ends the game: nothing is sent again"); }
  tdShut();
}
static void t_td_again_room() {
  tdBoot();
  tdOpen(0);
  CHECK(tdMoved(), "(a move has gone)");
  TttSide& sd = tdSideOf("BBBBBB");
  // the outbox full when the first turn comes
  g_relay.status = 500; g_relay.why = "down";
  for (int i = 0; i < 5; i++) queueWave(MK_WAVE, millis());
  CHECK(outboxN == MAX_OUTBOX, "(five waves waiting and the relay not answering: the outbox is full)");
  while (millis() - sd.at < 16000) { tdKeepOpen(); run(100); }
  CHECK(sd.sends == 1 && tttOwedN == 0 && outboxN == MAX_OUTBOX, "the outbox full when a turn to send again comes: that turn is let pass, and nothing is queued");
  size_t got0 = g_relay.received.size();
  g_relay.status = 200; friendNextAt = millis();
  TdCarry c; c.begin("BBBBBB:24", sd.at); c.stay(12000);
  CHECK(g_relay.received.size() == got0 + 5 && c.at.empty(), "(the waves go when the relay answers again; the turn that passed is not made up)");
  while (millis() - sd.at < 44000) c.stay(100);
  CHECK(c.at.empty(), "(nothing before the second turn)");
  c.stay(200000);
  CHECK(c.at.size() == 2 && c.at[0] >= 45000 && c.at[1] >= 120000 && sd.sends == 3, "the second and the last turn are taken as ever: two in all");
  // a friend who is no longer in the list, or no longer plays, is sent nothing again
  CHECK(tttNew(millis()) && tttPlay(4, millis()), "(a new game, a move)");
  for (int i = 0; i < 100 && !sd.gone; i++) { tdKeepOpen(); run(100); }
  g_relay.roster = { "f BBBBBB 3 1 Sam", "c BBBBBB 2 7 3 412", "f CCCCCC 2 0 Kit", "c CCCCCC 1 3 0 20 1" };   // Sam's kitten no longer says it plays
  c.begin("BBBBBB:24", sd.at); c.stay(60000);
  CHECK(c.at.empty() && c.others == 0 && sd.sends == 2, "a friend whose card no longer says it plays is sent nothing again");
  tdShut();
}
// With the board shut nothing is hurried for it: a move sent again rides the ordinary check-in, a minute apart
static void t_td_again_shut() {
  tdBoot();
  friendSel = 0;
  CHECK(tttNew(millis()) && tttPlay(4, millis()), "(a start and a move, made with the board shut)");
  TttSide& sd = tdSideOf("BBBBBB");
  for (int i = 0; i < 100 && !sd.gone; i++) run(100);
  CHECK(sd.gone && tdRadioOff(), "(gone, and the radio off again)");
  MeetTrace tr; tr.begin();
  TdCarry c; c.begin("BBBBBB:24", sd.at);
  { unsigned long end = sim::ms + 250000; bool held = false; while (sim::ms < end) { tr.go(100); c.look(); if (meetHeld) held = true; }
    CHECK(!held, "the radio is never kept up for a move to be sent again"); }
  std::vector<long> s = tdTimes(tr.text);
  bool minute = s.size() == 4;
  for (size_t i = 1; i < s.size(); i++) if (s[i] - s[i - 1] != 60993) minute = false;
  if (!minute) printf("      %s\n", tr.text.c_str());
  CHECK(minute && (int)s.size() == tr.n, "with the board shut the check-ins stay a minute apart to the millisecond: nothing is brought forward for a move sent again");
  if (c.at.size() != 2) { printf("      sent again at:"); for (long t : c.at) printf(" %ld", t); printf("\n"); }
  CHECK(c.at.size() == 2 && c.at[0] > 15000 && c.at[1] > 120000 && sd.sends == 3 && c.others == 0, "it rides them: the first turn goes with the next check-in, the second passes (that copy was still waiting), the last goes with the check-in after two minutes");
  CHECK(tdRadioOff(), "(the radio off between them, as ever)");
}
// Both children tap at once, on the real toy (this unit, C3B2A1, is higher than BBBBBB and lower than CCCCCC)
static void t_td_both_tap() {
  tdBoot();
  CHECK(!tttLower("BBBBBB") && tttLower("CCCCCC"), "(this unit is the higher of the two with Sam's kitten, the lower with Kit's axolotl)");
  size_t got0 = g_relay.received.size();
  // the higher unit: its own start and move give way to the lower's
  friendSel = 0; CHECK(tttNew(millis()) && tttPlay(4, millis()), "(this toy taps: a start and the middle square)");
  g_relay.waiting = { tdW("BBBBBB", MK_TTT_NEW), tdW("BBBBBB", tdMoveKind(0, 0)) };
  run(8000);
  CHECK(tdIs("BBBBBB", "T........", TTT_THEIRS, TTT_PLAYING) && tttTurn(*tdGame("BBBBBB")) == TTT_MINE, "both tapped at once, this toy the higher: its own mark is gone, the friend's first move is there, and it is this toy's turn");
  { bool voided = false; for (size_t i = got0; i < g_relay.received.size(); i++) if (g_relay.received[i].find(":17") != std::string::npos) voided = true;
    CHECK(!voided && g_relay.received.size() == got0 + 2, "and no VOID was sent"); }
  run(150000);
  { int again = 0; for (size_t i = got0 + 2; i < g_relay.received.size(); i++) again++; CHECK(again == 0, "(nor is the move that gave way ever sent again)"); }
  // the lower unit: the friend's start is ignored, and its first move, which does not fit, is dropped without a word
  got0 = g_relay.received.size();
  for (int i = 0; i < friendN; i++) if (!strcmp(friends[i].id, "CCCCCC")) friendSel = i;
  CHECK(tttNew(millis()) && tttPlay(4, millis()), "(this toy taps on Kit's board)");
  g_relay.waiting = { tdW("CCCCCC", MK_TTT_NEW), tdW("CCCCCC", tdMoveKind(0, 0)) };
  run(8000);
  CHECK(tdIs("CCCCCC", "....M....", TTT_MINE, TTT_PLAYING) && tttTurn(*tdGame("CCCCCC")) == TTT_THEIRS, "both tapped at once, this toy the lower: its start and its move stand, and it is the friend's turn");
  { bool voided = false; for (size_t i = got0; i < g_relay.received.size(); i++) if (g_relay.received[i].find(":17") != std::string::npos) voided = true;
    CHECK(!voided && g_relay.received.size() == got0 + 2 && tdSideOf("CCCCCC").note.crossed == 0, "the friend's first move was dropped without a VOID"); }
  // the friend, having taken up this toy's start, answers: the game goes on
  g_relay.waiting = { tdW("CCCCCC", tdMoveKind(1, 0)) }; tdSync();
  CHECK(tdIs("CCCCCC", "T...M....", TTT_MINE, TTT_PLAYING), "and the friend's answer in this toy's game fits");
  // the same square on both
  CHECK(tttNew(millis()) && tttNew(millis()), "(start over, to have an empty board this toy moves first on)"); run(3000);
  { unsigned long now = millis(); tttArrive("CCCCCC", MK_TTT_VOID, now); run(3000); }
  got0 = g_relay.received.size();
  CHECK(tttNew(millis()) && tttPlay(4, millis()), "(a new game: this toy taps the middle)");
  g_relay.waiting = { tdW("CCCCCC", MK_TTT_NEW), tdW("CCCCCC", tdMoveKind(0, 4)) }; run(8000);
  { bool voided = false; for (size_t i = got0; i < g_relay.received.size(); i++) if (g_relay.received[i].find(":17") != std::string::npos) voided = true;
    CHECK(!voided && tdIs("CCCCCC", "....M....", TTT_MINE, TTT_PLAYING), "both tapped the same square: the lower unit's stands, and no VOID"); }
  // a late copy through the toy: the friend's last move again, after this toy has started a new game
  { unsigned long now = millis();
    tttArrive("CCCCCC", tdMoveKind(1, 0), now);         // their answer (the last move taken from them)
    CHECK(tttNew(millis()), "(this toy starts over)"); run(3000);
    got0 = g_relay.received.size();
    g_relay.waiting = { tdW("CCCCCC", tdMoveKind(1, 0)), tdW("CCCCCC", tdMoveKind(1, 0)) }; tdSync(); run(3000);
    CHECK(tdIs("CCCCCC", ".........", TTT_MINE, TTT_PLAYING) && g_relay.received.size() == got0, "the friend's last move, sent again and arriving after this toy has started a new game, is dropped as often as it comes: the new game stands, and no VOID");
    g_relay.waiting = { tdW("CCCCCC", tdMoveKind(1, 5)) }; tdSync(); run(3000);
    CHECK(tdIs("CCCCCC", ".........", TTT_NONE, TTT_PLAYING) && g_relay.received.back() == "CCCCCC:17", "(any other move that does not fit there still calls the game off)"); }
}
// The hour with the board never opened and a move waiting to be sent again from its first second: every request
// at the same millisecond as before (the move went to the relay just before the hour begins; it is set up here
// without a request of its own).
static void t_td_hour_again() {
  tdRoster();
  srand(4242); relayOn(); bootLive(12); noNaps = true;
  friendN = 1; friendSel = 0; memset(&friends[0], 0, sizeof(friends[0])); strcpy(friends[0].id, "BBBBBB"); friends[0].card = 1; friends[0].games = 1;
  TttGame* g = tttFor("BBBBBB", true);
  tttCoreStart(*g); int k = tttCoreMove(*g, 4);
  TttSide& sd = tttSide[g - ttt]; sd.again = (uint8_t)k; sd.sends = 0; sd.gone = true; sd.at = millis();
  size_t p0 = sim::relayPosts.size();
  MeetTrace tr; tr.begin(); tr.go(3600000UL);
  CHECK(tr.n == 61, "61 requests in the hour");
  tdHourSame(tr, MEET_HOUR_AWAKE, "an hour with a move sent again and the board never opened: every request at the same millisecond as before");
  int carried = 0, late = 0;
  for (size_t i = p0; i < sim::relayPosts.size(); i++) if (tdOut(sim::relayPosts[i]) == "BBBBBB:24") { carried++; if (i > p0 + 2) late++; }
  CHECK(carried == 2 && late == 0 && sd.sends == 3, "the move rode two of the first three check-ins (the second turn found the first copy still waiting), and no later one");
}
static void t_td_hour_awake() {
  // friends who play, a game that a friend started waiting for this toy's move the whole hour, and never opened
  tdRoster(); g_relay.waiting = { tdW("BBBBBB", MK_TTT_NEW), tdW("BBBBBB", tdMoveKind(0, 4)) };
  MeetTrace tr; meetHourAwake(tr);
  CHECK(tttN == 1 && tttWaiting() == 1 && tdIs("BBBBBB", "....T....", TTT_THEIRS, TTT_PLAYING), "(a game is waiting for this toy's move, not looked at)");
  CHECK(tr.n == 61, "61 requests in the hour");
  tdHourSame(tr, MEET_HOUR_AWAKE, "awake for an hour with a game waiting and the board never opened: every request at the same millisecond as before");
  bool all = true; for (auto& b : sim::relayPosts) if (b.find("&gm=1") == std::string::npos) all = false;
  CHECK(all, "(the one thing new in them: each check-in says gm=1)");
}
static void t_td_hour_naps() {
  MeetTrace tr; meetHourNaps(tr);
  CHECK(tr.n == 31, "31 requests in the hour");
  tdHourSame(tr, MEET_HOUR_NAPS, "an hour with two naps: every request at the same millisecond as before");
}
// The same hour awake, with a game played by messages alone as it goes (the board never opened): a move coming in
// calls for no request of its own. Only a VOID this toy owes brings one forward, as anything to send always has.
static void t_td_hour_moves() {
  tdRoster();
  MeetTrace tr;
  srand(4242); relayOn(); bootLive(12); noNaps = true;
  tr.begin();
  tr.go(10UL * 60000UL); g_relay.waiting.push_back(tdW("BBBBBB", MK_TTT_NEW));
  tr.go(10UL * 60000UL + 30000UL); g_relay.waiting.push_back(tdW("BBBBBB", tdMoveKind(0, 0)));
  tr.go(19UL * 60000UL + 30000UL); g_relay.waiting.push_back(tdW("CCCCCC", MK_TTT_VOID));
  tr.go(20UL * 60000UL);
  CHECK(tdIs("BBBBBB", "T........", TTT_THEIRS, TTT_PLAYING), "(the game arrived)");
  tdHourSame(tr, MEET_HOUR_AWAKE, "an hour in which a friend starts a game and moves, the board never opened: every request at the same millisecond as before");
}

#define TTT_DATA_TESTS \
  { "ttt: data: rules: lines, draws, whose turn", { t_td_rules_lines } }, \
  { "ttt: data: rules: every game there is, on two boards", { t_td_rules_tree } }, \
  { "ttt: data: rules: what is refused", { t_td_rules_refuse } }, \
  { "ttt: data: rules: starting, both at once, VOID", { t_td_rules_start } }, \
  { "ttt: data: two toys against each other", { t_td_two_toys } }, \
  { "ttt: data: two toys, messages that arrive twice", { t_td_two_toys_twice } }, \
  { "ttt: data: two toys, answers lost", { t_td_two_toys_lossy } }, \
  { "ttt: data: two toys, the way they could get stuck", { t_td_two_toys_stuck } }, \
  { "ttt: data: two toys, both tap at once", { t_td_two_toys_taps } }, \
  { "ttt: data: two toys, the last move sent again", { t_td_two_toys_again } }, \
  { "ttt: data: toy: who plays (gm, the c line)", { t_td_card } }, \
  { "ttt: data: toy: a move goes out", { t_td_send } }, \
  { "ttt: data: toy: a move comes in", { t_td_receive } }, \
  { "ttt: data: toy: waves and visits alongside", { t_td_alongside } }, \
  { "ttt: data: toy: the outbox full", { t_td_full } }, \
  { "ttt: data: toy: many at once", { t_td_many } }, \
  { "ttt: data: toy: the diary", { t_td_diary } }, \
  { "ttt: data: saved: a game survives a restart and a nap", { t_td_save_1, t_td_save_2, t_td_save_3 } }, \
  { "ttt: data: saved: spoiled blocks", { t_td_corrupt } }, \
  { "ttt: data: saved: a start on a spoiled block", { t_td_corrupt_boot_1, t_td_corrupt_boot_2, t_td_corrupt_boot_3 } }, \
  { "ttt: data: saved: the gift-wrap reset", { t_td_wrap_1, t_td_wrap_2 } }, \
  { "ttt: data: saved: a seventh friend", { t_td_seventh } }, \
  { "ttt: data: radio: every four seconds only while open", { t_td_radio_pace } }, \
  { "ttt: data: radio: straight after a move", { t_td_radio_move } }, \
  { "ttt: data: radio: the usual visits keep their turns", { t_td_radio_weather } }, \
  { "ttt: data: radio: a relay that fails", { t_td_radio_fail } }, \
  { "ttt: data: radio: no WiFi", { t_td_radio_nowifi } }, \
  { "ttt: data: radio: never kept by mistake", { t_td_radio_guards } }, \
  { "ttt: data: radio: to the meeting place and back", { t_td_radio_switch } }, \
  { "ttt: data: again: three times and no fourth", { t_td_again_three } }, \
  { "ttt: data: again: what ends it", { t_td_again_cancel } }, \
  { "ttt: data: again: no room, no friend", { t_td_again_room } }, \
  { "ttt: data: again: the board shut, nothing hurried", { t_td_again_shut } }, \
  { "ttt: data: toy: both tap at once", { t_td_both_tap } }, \
  { "ttt: data: radio hour: never opened, the hour is as it was", { t_td_hour_awake, t_td_hour_naps, t_td_hour_moves, t_td_hour_again } },
