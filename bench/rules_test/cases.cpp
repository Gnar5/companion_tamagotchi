// Cases for the pairing rules (bench 3.6). Each names what a person or a phone does, then what must follow.
// The clock is a number handed in; nothing here waits.
static int checks = 0;
#define CHECK(x) do { checks++; if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); std::exit(1); } } while (0)
static const uint16_t FAILURE = PR_COUNTED | PR_DROP;

static PairRules fresh() { PairRules r = {}; return r; }
static Challenge link() { Challenge c = { CH_NONE, 0 }; return c; }

int main() {
  // --- Test 9 as written: a wrong code, then a cancelled sheet, then a sheet left to time out ---
  {
    PairRules r = fresh(); uint32_t t = 1000;
    CHECK(prOpen(r, false, t) == 0 && r.open && r.failed == 0);
    Challenge a = link();                                    // wrong code: the stack reports the failure, then the link is dropped
    CHECK(prShown(r, a) == 0 && a.state == CH_OUT);
    CHECK(prFailed(r, a, t += 9000) == FAILURE && r.failed == 1 && r.open);
    CHECK(prGone(r, a, t += 60) == 0 && r.failed == 1);      // the drop that follows does not count again
    Challenge b = link();                                    // cancelled: the phone just ends the link; the stack reports nothing
    CHECK(prShown(r, b) == 0);
    CHECK(prGone(r, b, t += 6000) == PR_COUNTED && r.failed == 2 && r.open);   // (bench 3.5 left this at 1)
    Challenge c = link();                                    // timeout: the stack reports a failure after its 30 seconds
    CHECK(prShown(r, c) == 0);
    CHECK(prFailed(r, c, t += 30000) == (FAILURE | PR_LOCKED) && r.failed == 3 && !r.open);
    uint32_t lockedAt = t;
    CHECK(prOpen(r, false, t + 1) == 2 && !r.open);          // p again: refused
    CHECK(prOpen(r, false, lockedAt + PR_LOCK_MS - 1) == 2);
    CHECK(prOpen(r, false, lockedAt + PR_LOCK_MS) == 0 && r.open && r.failed == 0);   // five minutes later: opens, from zero
  }
  // --- the same failure arriving twice, in either order, counts once ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    CHECK(prFailed(r, a, 10) == FAILURE && r.failed == 1);
    CHECK(prFailed(r, a, 11) == PR_DROP && r.failed == 1);   // a second callback
    CHECK(prGone(r, a, 12) == 0 && r.failed == 1);
    Challenge b = link(); prShown(r, b);
    CHECK(prGone(r, b, 20) == PR_COUNTED && r.failed == 2);  // the link ended first...
    CHECK(prFailed(r, b, 21) == PR_DROP && r.failed == 2);   // ...and the stack's report came late
  }
  // --- success: one owner, pairing mode closes in the same step ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    CHECK(prSucceeded(r, a, true, false, false, 5000) == PR_ENROLL && !r.open && r.failed == 0 && a.state == CH_DONE);
    CHECK(prSucceeded(r, a, true, true, true, 5001) == PR_OWNER);    // reported again: it is now the owner's link
    CHECK(prGone(r, a, 9000) == 0 && r.failed == 0);                 // the owner leaving is not a failed attempt
    CHECK(prOpen(r, true, 9001) == 1 && !r.open);                    // with an owner, pairing mode does not open
    Challenge o = link();                                            // the owner returns on its bond, pairing mode closed
    CHECK(prSucceeded(r, o, true, true, true, 20000) == PR_OWNER && o.state == CH_NONE);
  }
  // --- a visit with no pairing at all never counts ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge v = link();
    CHECK(prGone(r, v, 3000) == 0 && r.failed == 0 && r.open);
  }
  // --- pairing mode closes (two minutes) with a code unanswered: the attempt is void and can enrol nobody ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    prClose(r);
    CHECK(prVoid(a) == PR_DROP && a.state == CH_DONE);
    CHECK(prVoid(a) == 0);
    CHECK(prSucceeded(r, a, true, false, false, PR_WINDOW_MS + 300) == (PR_LATE | PR_FORGET | PR_DROP));   // the late success: refused, its bond deleted, not H9
    CHECK(prGone(r, a, PR_WINDOW_MS + 400) == 0 && r.failed == 0);   // and it is not a failed attempt either
  }
  // --- the same, when the success arrives before the loop has voided it (the 3.5 race) ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    prClose(r);
    CHECK(prSucceeded(r, a, true, false, false, PR_WINDOW_MS + 1) == (PR_LATE | PR_FORGET | PR_DROP) && a.state == CH_DONE);
  }
  // --- a code from an earlier opening proves nothing in a later one ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    prClose(r);                                              // (not voided: as if the loop had not run yet)
    CHECK(prOpen(r, false, 200000) == 0 && r.window == 2);
    CHECK(prSucceeded(r, a, true, false, false, 200100) == (PR_LATE | PR_FORGET | PR_DROP) && r.open && r.failed == 0);
    Challenge b = link(); prShown(r, b); prClose(r); prOpen(r, false, 400000);
    CHECK(prGone(r, b, 400100) == 0 && r.failed == 0);       // nor does its ending count against the new opening
    Challenge d = link(); prShown(r, d); prClose(r); prOpen(r, false, 600000);
    CHECK(prFailed(r, d, 600100) == PR_DROP && r.failed == 0);
  }
  // --- after a failure, a success on the same link is too late ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    CHECK(prGone(r, a, 100) == PR_COUNTED);
    CHECK(prSucceeded(r, a, true, false, false, 101) == (PR_LATE | PR_FORGET | PR_DROP) && r.failed == 1);
  }
  // --- no code while closed; one attempt per link ---
  {
    PairRules r = fresh();
    Challenge a = link();
    CHECK(prShown(r, a) == (PR_NO_CODE | PR_DROP) && a.state == CH_NONE);
    CHECK(prFailed(r, a, 10) == PR_DROP && r.failed == 0);   // a failure while closed is not counted
    prOpen(r, false, 100);
    Challenge b = link();
    CHECK(prShown(r, b) == 0);
    CHECK(prShown(r, b) == (PR_NO_CODE | PR_DROP));          // a second code on the same link: no
  }
  // --- a pairing the stack refuses at the request (no code shown) counts once while open ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link();
    CHECK(prFailed(r, a, 500) == FAILURE && r.failed == 1);
    CHECK(prGone(r, a, 600) == 0 && r.failed == 1);
  }
  // --- H4: encrypted without the code is never accepted, open or closed, and counts once while open ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link();
    CHECK(prSucceeded(r, a, false, false, false, 500) == (PR_H4 | PR_FORGET | PR_DROP | PR_COUNTED) && r.failed == 1 && r.open);
    CHECK(prSucceeded(r, a, false, false, false, 501) == (PR_H4 | PR_FORGET | PR_DROP) && r.failed == 1);
    PairRules q = fresh();
    Challenge b = link();
    CHECK(prSucceeded(q, b, false, false, false, 500) == (PR_H4 | PR_FORGET | PR_DROP) && q.failed == 0);
    Challenge o = link();                                    // even a link that carries the owner's identity: without the code it is not the owner's link
    uint16_t out = prSucceeded(q, o, false, true, true, 600);
    CHECK((out & PR_H4) && (out & PR_DROP) && !(out & PR_OWNER) && !(out & PR_ENROLL));
  }
  // --- H9: a passkey bond that is not the owner's, on a link that was shown no code ---
  {
    PairRules r = fresh();
    Challenge a = link();
    CHECK(prSucceeded(r, a, true, false, true, 500) == (PR_H9 | PR_FORGET | PR_DROP));
    prOpen(r, false, 1000);
    Challenge b = link();
    CHECK(prSucceeded(r, b, true, false, false, 1500) == (PR_H9 | PR_FORGET | PR_DROP) && r.open);   // even with pairing mode open: no code, no owner
  }
  // --- a code proved while an owner already exists enrols nobody ---
  {
    PairRules r = fresh(); prOpen(r, false, 0);
    Challenge a = link(); prShown(r, a);
    CHECK(prSucceeded(r, a, true, false, true, 100) == (PR_LATE | PR_FORGET | PR_DROP));
  }
  // --- three failures of different kinds lock; the lock holds across the clock wrapping round ---
  {
    PairRules r = fresh(); uint32_t t = 0xFFFFF000u;          // about four seconds before the 32-bit clock wraps
    CHECK(prOpen(r, false, t) == 0);
    Challenge a = link(); CHECK(prFailed(r, a, t + 10) == FAILURE);
    Challenge b = link(); prShown(r, b); CHECK(prGone(r, b, t + 20) == PR_COUNTED);
    Challenge c = link(); CHECK(prSucceeded(r, c, false, false, false, t + 30) == (PR_H4 | PR_FORGET | PR_DROP | PR_COUNTED | PR_LOCKED));
    CHECK(!r.open && prLocked(r, t + 40));
    CHECK(prOpen(r, false, 100) == 2);                       // after the wrap, still locked
    CHECK(prOpen(r, false, (uint32_t)(t + 30 + PR_LOCK_MS)) == 0);
    Challenge d = link();                                    // while locked: no code, and nothing counts
    PairRules k = fresh(); prOpen(k, false, 0);
    Challenge e1 = link(), e2 = link(), e3 = link();
    prFailed(k, e1, 1); prFailed(k, e2, 2); prFailed(k, e3, 3);
    CHECK(prShown(k, d) == (PR_NO_CODE | PR_DROP) && prFailed(k, d, 4) == PR_DROP && k.failed == 3);
  }
  std::printf("pairing rules: %d checks passed\n", checks);
  return 0;
}
