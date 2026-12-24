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
  again). A move for a square that is already theirs, whose s is one or two less, modulo 4, than the number of
  squares now taken on my board, is a move I already have: I ignore it and nothing changes.
- Otherwise it fits if a game with them is going, it is their turn, the square is empty, and the number of
  squares taken on my board, modulo 4, equals the move's s. If it fits, they take the square.
- If it does not fit, my board and theirs have come apart (a message was lost, or we both started at once in an
  unlucky order): I clear my game with them and send `VOID`.

**What the relay does not promise.** It hands a message over once and does not wait to hear that it arrived. An
answer lost on the way loses the messages in it; a check-in that timed out can deliver its messages twice. The
rules above turn the first into a game called off on both toys, and make the second harmless for moves.

**Receiving `VOID`.** Clear my game with them. Either of us can start a new one.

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
