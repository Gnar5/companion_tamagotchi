# Visits (v0.11.20): the contract

A creature can go to a friend's house, see it as it really is, leave one thing, and come home. The friend's toy
shows the visitor turning up at its house the next time it is awake. Nobody has to be awake at the same time,
and no level is needed.

This file is what the relay and the firmware agree on. Change it first, then the code.

## What a toy tells the relay (its house card)

Three more optional fields on `POST /sync`, beside `lv`, which is already sent:

| Field | Meaning | Range |
|---|---|---|
| `sc` | The scene its world is in | 0 to 3 (desert, northwest, beach, city). The relay accepts 0 to 15 |
| `ht` | The hat it has on right now | 0 to 63 |
| `bs` | Its best hop score (the number on its trophy shelf) | 0 to 9999 |

A unit that sends `sc` has a card. A field that is missing or out of range is treated as not sent; the rest of
the sync goes ahead as before.

Nothing about a person is in a card. The local hour is not sent.

## What the relay tells a toy

For each friend that has a card, one more line after that friend's `f` (and `n`) line:

```
c <id> <scene> <level> <hat> <best>
```

- Sent only to a unit whose own sync carried `sc` (so replies to older firmware do not grow).
- Firmware before v0.11.20 ignores lines it does not know, so it is safe either way.
- No `c` line for a friend means that friend's house cannot be visited (it is on older firmware, or has not
  synced since its update).

## A visit is a message

| Kind | Meaning |
|---|---|
| 7 | Came by, left nothing |
| 8 + g | Came by and left thing g, where g is 0 wave, 1 heart, 2 fart, 3 flowers, 4 ball, 5 snack, 6 song |

- Sent in `out=` like any other (`<dest>:<kind>`), and delivered in a `w` line like any other.
- The relay already passes kinds up to 31. The existing limits apply: 5 a sync, 30 an hour, kept 14 days.
- A visit that leaves a song (kind 14) carries no written tune; the toy plays its own.
- The relay's voice writes no reaction line for a visit when the asking unit has a card. A unit without one (older
  firmware) gets what it always got for a kind it does not know: a line about a wave.
- Firmware before v0.11.20 shows an unknown kind as a wave. A new unit never offers a visit to a friend without
  a card, so this should not happen in practice.

## On the toy

- **Going:** Friends, a friend's page, the house button (a picture; shown only when that friend has a card).
  The friend's room is drawn from its card: scene, furniture by level, hat, colors, kind, trophy number. The
  friend's creature is at home; the visitor comes in by the door.
- **There:** pet the host, leave one thing (the things to send, with the sender's own level locks), go home by
  the door. One visit message is queued when the visitor leaves: kind 7, or 8 + g if something was left.
- **Without WiFi:** the visit happens against the card the toy last got, and the message goes later, like any
  other.
- **Receiving:** the visitor's creature turns up beside the house in the world, the thing it left does what
  that thing always does, and the mail keeps a "Visit" row.
- **Diary:** `EV_VISIT_OUT` and `EV_VISIT_IN`, added at the end of the list of kinds. No saved block changes
  size or layout.
- **Nothing new is saved** except those diary counts and the mail's rows (which already hold a kind number).

## Not in this version

Parties, bringing finds, "asleep because it is night there", scrapbook pages (the diary records the visit, so
the page can be made when the scrapbook ships), a replay inside the room.

# The meeting place (v0.11.20): the contract

One shared place. Everyone in the friends group who has it open right now sees everyone else's creature there,
a few seconds behind. It needs both toys awake and on WiFi. It has no level.

## `POST /meet` (while the place is open, every 4 seconds or so)

Form fields:

| Field | Meaning | Range |
|---|---|---|
| `unit`, `key` | As for `/sync`: the unit must be in the group and the key must match the one the relay holds. A unit the relay has never seen is refused (it must `/sync` first) | |
| `x` | Where its creature stands, across the 240-wide canvas | 0 to 239 |
| `e` | The last thing it did, as a message kind (0 wave, 1 heart, 2 fart, 3 flowers, 4 ball, 5 snack, 6 song) | 0 to 6 |
| `n` | A counter that goes up by one with each new thing it does, wrapping at 255 | 0 to 255 |
| `bye` | `1` when it leaves: it is no longer there | |

Reply: `ok`, then one line for each other unit of the group heard from in the last 20 seconds, at most 6,
most recently heard first:

```
m <id> <pet> <pal> <hat> <x> <e> <n> <age>
```

`pet`, `pal` and `hat` are what that unit last told `/sync`. `age` is whole seconds since it was heard from.
A missing value is sent as 0. Errors are a status other than 200 and a first line that does not start `ok`.

- The relay keeps, per unit: when it was last heard from in the place, `x`, `e`, `n`, and when it last wrote them
  down. Nothing else, no history.
- It writes a unit's place to the database at most once every 2 seconds; a faster call is still answered. A `bye`
  is always written.
- It calls no AI model and logs no line for `/meet`.
- A toy plays another creature's `e` once each time that creature's `n` changes.

## Who is there, told on an ordinary `/sync`

One more reply line, only for a unit whose sync carried `sc`, and only when the count is above zero:

```
p <count>
```

`count` is how many other units of the group were heard from in the meeting place in the last 60 seconds. The
toy shows a small picture in the world while it is above zero. A sync without the line means nobody is there.

## What newly leaves a toy

That it has the meeting place open right now, where its creature stands in it, and the last thing it did there.
Only the closed friends group can see it. It is no longer shown to anyone 20 seconds after the toy was last heard
from and no longer counted after 60; the relay erases it at the first call from any unit after that (or at once on
a `bye`). The friends group also sees a toy's level now, on its house card.
