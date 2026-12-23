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
- The relay's voice writes no reaction line for kinds it has no name for, unless it is taught one.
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
