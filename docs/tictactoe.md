# Tic-tac-toe (v0.11.22): the contract

Two friends play on a three-by-three board, a square a turn. Each toy keeps its own copy of the board; a move
travels as a message of its own kind through the relay, like a wave. Nobody has to be awake at the same time: a
move waits at the relay (14 days, like any message) and the game goes on when the other toy next checks in. While
the board is open a toy checks in every few seconds, so two children side by side see each other's moves quickly.

This file is what the relay and the firmware agree on. Change it first, then the code.

## Who can play

- A toy that can play says so on every `POST /sync` with one more optional field: `gm=1` (the relay accepts 0 to 15
  and keeps it with the unit; missing or out of range counts as 0).
- The relay passes it on as a sixth number on that unit's `c` line: `c <id> <scene> <level> <hat> <best> <games>`.
  Firmware v0.11.20 and v0.11.21 read the first five and ignore the rest.
- A toy offers the board only for a friend whose `c` line says 1 or more. So a move is never sent to a toy that
  would not understand it. The relay also refuses a game's message (kinds 15 to 63) for a unit whose latest `/sync` did not say `gm` of 1 or more: it is dropped, and uses up none of the sender's allowance.

## The messages

Kinds 15 to 63 are kept for games. The relay passes kinds up to 63 (it was 31).

| Kind | Meaning |
|---|---|
| 15 `NEW` | A new game with you, and I go first. Sent when no game between us is under way |
| 16 `AGAIN` | The same, sent when one is under way: let us start over |
| 17 `VOID` | I have lost track of our game: it is off |
| 20 + 9 × s + q `MOVE` | I take square q (0 to 8, rows from the top, left to right). s is the number of squares already taken before this move, modulo 4. Kinds 20 to 55 |

- They are sent in `out=` and delivered in `w` lines like any message, in the order they were sent.
- They do not count against the 30 messages an hour. They have their own allowance: 600 an hour per sender.
- The relay asks its voice for nothing about them and writes no line for them.
- A toy puts none of them in the mail's list and flies no paper plane for them: they go straight to the board.
- A game kind this version does not know (18, 19, 56 to 63) is dropped quietly.
- A toy on firmware before v0.11.22 shows any of them as a wave. The rule under "Who can play" keeps that from
  happening.

## The rules both toys follow

Each toy keeps, for each friend it plays with: nine squares (empty, mine, theirs), who moved first, and whether
the game is going, won, lost or drawn.

**Whose turn.** With the same number of squares each, the one who moved first. Otherwise the other one. Nobody
once the game is over.

**Starting.** A toy sends `NEW` (or `AGAIN` if a game between them is still going), clears its board, and is the
one who moves first. It may send its first move straight after.

**Receiving `NEW`.**
- If my game with them has me moving first, they have taken no square in it, and it is still going: we both
  started at once. The lower unit number's start stands. (Lower: I ignore theirs. Higher: I clear my board and
  they move first.)
- Otherwise: clear my board; they move first.

**Receiving `AGAIN`.**
- If my game with them has me moving first and its board is empty: we both started over at once; the lower unit
  number's stands, as above.
- Otherwise: clear my board; they move first.

**Receiving a `MOVE`.**
- First, is it a repeat? The same message can arrive twice (a toy whose check-in timed out sends its outbox
  again, and a toy that is waiting sends its last move again: see below). A move for a square that is already
  theirs is a move I already have, and I ignore it, if its s is what that move's would have been: one less,
  modulo 4, than the squares now taken when they were the last to move, and two less when I have answered since.
  (Worked out with a search of every order of events: the looser "one or two less" let two real moves be taken
  for repeats.)
- Otherwise it fits if a game with them is going, it is their turn, the square is empty, and the number of
  squares taken on my board, modulo 4, equals the move's s. If it fits, they take the square.
- If it does not fit, my board and theirs have come apart (a message was lost, or we both started at once in an
  unlucky order): I clear my game with them and send `VOID`.

**What the relay does not promise.** It hands a message over once and does not wait to hear that it arrived. An
answer lost on the way loses the messages in it; a check-in that timed out can deliver its messages twice. The
rules above make the second harmless for moves, and sending the last move again covers a move lost on the
way. What they cannot do is see a lost start, or a move from an old game that happens to fit the new one: then
the two boards can differ for a moment. The next move that does not fit calls the game off on both toys, and
starting a new game always puts them back in step.

**Receiving `VOID`.** Clear my game with them. If I had a game with them going, I say `VOID` back; if I had
none, I say nothing (so two toys cannot go on saying it to each other). Either of us can start a new one. (The
answer is there because a `VOID` sent before its sender took up a newer start would otherwise wipe that start
on one toy only, and leave the two waiting for each other: found by the same search.)

**Sending my last move again.** After my move has gone to the relay, if nothing from them has changed the game
since, I send the same move again after 15 seconds, 45 seconds and 2 minutes, and then no more (a turn is let
pass, not made up later, when there is no room to send or a copy is still waiting to go). A move that was lost
on the way arrives after all; one that was not is ignored as a repeat. Only something that changes the game
stops the copies: their own repeated move changes nothing and stops nothing. The move that ends a game is sent
again too. Starts and `VOID`s are not.

**A late copy is dropped.** I remember the last move I took from them. A move that does not fit and is exactly
that move again is dropped, with no `VOID`: it is one of their copies arriving after I started the next game.
Their start or their `VOID` clears what I remember. (Not saved; a restart forgets it.)

**Both tapping at once.** With no game going, a tap sends `NEW` and the first move together, so when both
children tap at the same moment the higher unit's first move is already on its way when its `NEW` is ignored.
So: after I ignore their `NEW` because my own start stands, the next move from them that does not fit and says
no squares were taken is dropped once, with no `VOID`. The result is one game, the lower unit's, with its first
move in it and the higher unit to move. This is for an ignored `NEW` only, not an ignored `AGAIN`: a toy sends
`NEW` only when it has no game, so it will take my start up; `AGAIN` proves no such thing, and dropping a move
after it left one toy waiting on a move the other never took. (Both starting over in the middle of a game at
the same moment still ends in the game called off on both.)

What is known and left: a copy of a move can fit the friend's newer board by chance (it says one square more
than a multiple of four was taken, and the friend has started and taken one). The boards then differ until the
next move, which calls the game off on both toys or brings them back in step. It never leaves them stuck.

**Starting, not too often.** A toy may start 12 games in a row and then one more every 10 seconds: a start is
the one game message a child can send again and again without the friend doing anything.

**Ending.** Three in a row for either side, or nine squares taken: both toys work that out for themselves from the
same board. No message says who won.

**Limits.** A toy keeps at most 6 games (one for each friend); the one least recently played in makes room.
A game message for which the outbox has no room is not sent and the move is not made: the square stays empty.

## Checking in while the board is open

While the board is open the toy keeps its radio up, as it does in the meeting place, and makes its ordinary
`POST /sync` every 4 seconds (and straight after a move) instead of once a minute. Nothing about `/sync` itself
changes. The board closes by itself after 3 minutes without a touch and after 20 minutes whatever happens; the
game is kept, and the world shows a small picture when it is this toy's move.

## What is saved, and what leaves a toy

- Saved on the toy: its games, in one new block of its own beside everything else (nothing already saved moves or
  changes size). The diary counts games finished (`EV_TTT`), nothing more.
- Newly sent: that the toy can play (`gm`), and its moves. A move is one number. No words travel.
