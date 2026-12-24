// Tic-tac-toe: what the independent review of the joined build found on the board's screen, each with a check.
// (The rules it found wanting are in ttt_data.inc, with the searches.)
static int trevLit() { return pixelsOf(C_CREAM, 190, 70, 225, 96); }                 // lit dots over the friend's piece
static int trevDim() { return pixelsOf(Col{ 78, 86, 134 }, 190, 70, 225, 96); }      // and dim ones

// S3: "the friend is thinking" must not be drawn while this toy's own move has not left, or nothing can be reached
static void t_trev_dots() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board)");
  tscrSet(TSCR_A, "MT..M.M.T", TTT_MINE); tscrStay(300); drawNow();
  auto seen = [](int& litMax, int& dimMin) {
    litMax = 0; dimMin = 1 << 30;
    for (int i = 0; i < 50; i++) { run(40); if (ui == UI_TTT) uiUntil = millis() + TTT_IDLE_MS; litMax = std::max(litMax, trevLit()); dimMin = std::min(dimMin, trevDim()); }
  };
  int lit, dim;
  CHECK(tttOwedN == 0 && tttFails == 0 && friendFails == 0, "(nothing owed, nothing failing)");
  seen(lit, dim);
  CHECK(lit > 0, "the friend's move and everything sent: the dots light");
  int keepOwed = tttOwedN;
  tttOwedN = 1; drawNow(); int l1 = 0, d1 = 1 << 30;
  for (int i = 0; i < 12; i++) { sim::ms += 130; drawNow(); l1 = std::max(l1, trevLit()); d1 = std::min(d1, trevDim()); }
  dumpFrame("ttt_not_sent");
  tttOwedN = keepOwed;
  CHECK(l1 == 0 && d1 > 0, "its own move has not left yet: three dim dots, none lit");
  uint8_t keepF = tttFails; tttFails = 1; l1 = 0; d1 = 1 << 30;
  for (int i = 0; i < 12; i++) { sim::ms += 130; drawNow(); l1 = std::max(l1, trevLit()); d1 = std::min(d1, trevDim()); }
  tttFails = keepF;
  CHECK(l1 == 0 && d1 > 0, "the last asking with the board open failed: the same");
  int keepFF = friendFails; friendFails = 2; l1 = 0; d1 = 1 << 30;
  for (int i = 0; i < 12; i++) { sim::ms += 130; drawNow(); l1 = std::max(l1, trevLit()); d1 = std::min(d1, trevDim()); }
  friendFails = keepFF;
  CHECK(l1 == 0 && d1 > 0, "the relay has not answered lately: the same");
  l1 = 0;
  for (int i = 0; i < 12; i++) { sim::ms += 130; drawNow(); l1 = std::max(l1, trevLit()); }
  CHECK(l1 > 0, "all well again: they light again");
  CHECK(tscrOutside() == 0 && roundFaults().total() == 0, "(inside 90% with dim dots too)");
  leaveTtt(millis());
}

// N1: a move that could not be queued shook nothing: the child saw no answer to the tap at all
static void t_trev_refused() {
  tscrBoot();
  if (tscrOff()) return;
  CHECK(tscrOpen(0), "(the board)");
  tscrSet(TSCR_A, "T.T.M...M", TTT_MINE); tscrStay(300); drawNow();
  CHECK(tscrTurn(*tscrFor(TSCR_A, false)) == TTT_MINE, "(its move)");
  tttNoAt = 0; tscrRefuse(true);
  tscrPick(TT_SQ + 1);
  CHECK(tscrBoard(TSCR_A) == "T.T.M...M", "a move with no room to send it: the board stays as it was");
  CHECK(tttNoAt != 0 && tttPopAt == 0, "and it shakes its head, as it does for a start that cannot be sent");
  tscrRefuse(false); tscrDrain(); run(600);
  CHECK(tttNoAt == 0, "(the shake ends)");
  tscrPick(TT_SQ + 1); tscrDrain();
  CHECK(tscrBoard(TSCR_A) == "TMT.M...M", "with room again the same tap plays");
  leaveTtt(millis());
}

#define TTT_REVIEW_TESTS \
  { "ttt: review: dots only when the friend really is thinking", { t_trev_dots } }, \
  { "ttt: review: a move that cannot be sent shakes its head", { t_trev_refused } },
