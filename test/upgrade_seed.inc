// A unit's first days as the published v0.11.18 lives them. upgrade.sh compiles this into the v0.11.18 rig (the
// sketch and the checks as they stood in the repository when v0.11.18 was published), so the stored state it
// leaves is that version's own: its settings, its diary files, its messages, its key for the relay.
static void seedPlay(int score, int kind) {
  boopIt(); boopIt(); key('f'); run(9000);
  key('g'); run(500); gameScore = score; key('g'); run(500);
  holdAt(120, 60, 1100); menuPick(MI_FRIENDS); run(300); sendKind(kind); run(6000); ui = UI_WORLD; run(500);
}
static void seedEnd(long long off) { saveCare(); diarySave(true); gapNext = off; }
static void t_seed_1() {                                    // Christmas morning: unwrapped, set up, a city typed in
  onBattery(); setDate(12, 25); setHour(9.0f);
  newOwner(); sim::portalCity = "Testville"; relayOn();
  boot(); run(3000); quiet(); waitForZone();
  seedPlay(12, MK_WAVE);
  g_relay.waiting.push_back("w BBBBBB 1 10"); run(90000);
  for (int i = 0; i < 12; i++) boopIt();
  seedEnd(18 * 3600);
}
static void t_seed_2() {                                    // the next day
  onBattery(); relayOn(); boot(); run(3000); quiet(); run(60000);
  key('h'); seedPlay(23, MK_WAVE);
  g_relay.waiting.push_back("w BBBBBB 0 10"); run(90000);
  for (int i = 0; i < 12; i++) { boopIt(); if (i % 4 == 0) { key('f'); run(9000); } }
  seedEnd(22 * 3600);
}
static void t_seed_3() {                                    // and the day after
  onBattery(); relayOn(); boot(); run(3000); quiet(); run(60000);
  seedPlay(31, MK_HEART);
  for (int i = 0; i < 8; i++) boopIt();
  printf("    v%s leaves: %s's %s %s, level %d with %.0f points, %d diary days, %d diary notes, %d messages kept\n",
         FW_VERSION, ownerName.c_str(), PET_NAME[petKind], petName.c_str(), level, (double)xpF, (int)dDays.n, (int)dLog.n, msgLogN);
  CHECK(strcmp(FW_VERSION, "0.11.18") == 0 && level >= 2 && dDays.n >= 3 && msgLogN >= 2 && haveLoc && city == "Testville", "(three days of life under v0.11.18)");
  seedEnd(3600);
}
