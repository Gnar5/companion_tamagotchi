# Data model

What a Companion knows, where each piece lives, and who is allowed to change it.

Part 1 is what exists in firmware v0.11.18 and the deployed relay. Part 2 is proposed. The rule that sits over
both:

> **The toy is the only home of the creature.** A phone and the relay may hold copies and may carry
> messages. Neither may overwrite, reduce or erase an owner's progress, and the toy must be able to lose both
> without losing anything it had.

## Part 1: what exists

### 1.1 Where data lives today

| Place | Holds | Survives |
|---|---|---|
| The toy's settings store (NVS namespace `world`, about 45 small values and 5 blocks) | Everything about the creature and its owner | Restarts and updates. Erased by the gift-wrap reset (which keeps three things, below) and by a reflash that erases flash |
| The WiFi driver's own store | One network's name and password | The same. Erased by the gift-wrap reset |
| The toy's FAT area | The battery log | Reformatted if ever found damaged. Nothing that matters lives here |
| The relay's database | A row per unit, messages in transit, the voice log, three settings | Until deleted by the owner |
| The owner's phone | **Nothing** | |

### 1.2 Identity

| Item | Where | Notes |
|---|---|---|
| Unit ID | Derived from the chip every start. Not stored | Six hex digits. Changes if the board is replaced |
| Relay key (`fkey`) | Toy. The relay holds the same text | 16 hex digits made at first start. **Kept through a gift-wrap reset** |
| Personality: liveliness, favorite weather, one habit | **Derived from the chip, never stored** | So a replacement board is a different personality. See 2.6 |
| Creature kind (`pet`) | Toy | 0 dinosaur, 1 sasquatch, 2 axolotl, 3 kitten. Free to change for a week after setup, then only from Setup (`klock`). Kept through a gift-wrap reset |
| Colors (`pal`), hat (`hat`, `nohat`) | Toy | Free to change. Colors are kept through a gift-wrap reset |
| Creature's name (`pname`) | Toy; copied to the relay's roster | At most 12 plain ASCII characters |
| Owner's first name (`owner`) | Toy; copied to the relay's roster | At most 16 characters |
| Owner's birthday (`bdM`, `bdD`) | **Toy only** | Month and day, no year. Never sent anywhere |
| The day they met (`born`) | Toy | A day number. "Day N together" and the yearly gotcha day come from it |

### 1.3 Ownership

There is no owner record anywhere. Whoever holds the toy owns it. The relay knows units, not people.

### 1.4 Experience, levels, needs

| Item | Key | Notes |
|---|---|---|
| XP | `xp` (a float) | Only ever goes up |
| Level | not stored | Worked out from XP against a fixed table: 10, 35, 90, 200, 400, 480, 560, 650, 740, 840, 940, 1050, 1160, 1280, 1400, 1520, 1650, 1780, 1900 for levels 2 to 20 |
| Rewards | not stored | Worked out from the level. A reward that ships later reaches everyone already past it |
| Today's play allowance | `pxp`, `pfirst`, `pday` | Play XP is capped at 30 a day |
| Needs | `food`, `fun`, `love` (0 to 100) | Run down about 25 points a day each, also while asleep or off (`seen` is when it was last awake) |
| Best hop score | `best` | |

Mood, what it is doing, where it stands: not stored. They are recomputed.

### 1.5 Settings

| Item | Key |
|---|---|
| Setup finished | `setupDone` |
| City typed in, or blank for automatic | `city` |
| Last known place | `lat`, `lon`, `haveLoc`, `region` |
| UTC offset | `utcOff` |
| Scene chosen (0 = follow the place) and the scene in use | `sceneSel`, `scene` |
| Sound on | `sound` (off by default) |
| "Let it talk" | `talk` (on by default) |
| Travel nap | `tnap` (off; a bench switch) |
| Picture style | `zoom` (a bench switch) |
| First-days hints done and seen, menu holds | `hdone`, `hseen`, `mholds` |
| Battery bookkeeping | `lastV`, `plugged`, `runMin`, `lastRun` |
| Update bookkeeping | `otaTry`, `otaFails`, `otaBad`, `otaNote` |

### 1.6 The diary

Three blocks and one list, 1,792 bytes together, written since firmware v0.11.1. Layout version 1.

| Block | Bytes | Holds | Lifetime |
|---|---|---|---|
| `dcore` | 336 | For each of 40 kinds of moment (27 in use): the first time and a count. The date of reaching each level. Which kinds of weather it has seen | For good |
| `ddays` | 484 | One line a day: pettings, boops, snacks, play, messages, and marks (a game, a dance, a house visit, a level, a special day) | 60 lines: the first 7 days for good, the rest the newest |
| `dlog` | 772 | Dated moments with a detail: each level, a day's best score, the first of each weather, **a friend's first message (by unit ID)**, being named, updates, birthdays, holidays | The newest 96 |
| `dsaid` | 200 | Which of its own lines it has said lately | Rolling |

- A time is seconds since 1970 in UTC, shifted to the toy's local time when shown. A time recorded while the
  clock was unknown is marked as a guess, and corrected if the clock is set later in the same run.
- A newer firmware that changes a layout must raise the version and carry the old blocks over. An older
  firmware that meets a newer block leaves it untouched and records nothing.
- **The scrapbook (v0.12, planned) is a viewer of this.** It adds blocks of its own for pages that must never
  roll off and for how the world looked at each memory. It does not change these three.

### 1.7 Friends and messages

| Item | Where | Notes |
|---|---|---|
| Who is in the group | **Relay** (`settings.group`) | The toy holds what the relay last told it, in memory only, 12 at most |
| A friend's name, creature and colors | Relay roster, from that friend's own toy | Not saved on the toy. A friend who leaves the group vanishes, and the diary is left with a bare unit ID |
| Message ledger (`msgs`) | Toy | The last 96 things sent or received with anyone: who (unit ID), kind, when, and flags (ours, unread, not handed to the relay yet). About 1.5 KB |
| Messages in transit | Relay (`waves`) | Deleted on delivery. 14 days, 20 per recipient |
| Lines and tunes written by the AI | Relay log (300 per unit); the toy keeps a few in memory | Never saved on the toy |

### 1.8 What the gift-wrap reset does

Erases the whole `world` store and the WiFi network: name, city, birthday, progress, needs, diary, ledger,
hints. **Keeps:** the creature's kind, its colors, the picture style, and the relay key. Then switches off.
The next start is the new owner's first.

## Part 2: proposed

### 2.1 Who is authoritative

| Data | Authoritative | Copies | Who may change it |
|---|---|---|---|
| Unit ID | The chip | everywhere | nobody |
| Relay key | Toy | Relay | nobody (a reflash makes a new one) |
| Creature kind, XP, level, needs, best score | **Toy** | Relay (level only, in the report); app (shown) | **Only the toy's own rules.** No message from a phone or the relay can set them |
| Diary and scrapbook | **Toy** | Relay backup; app may display | Only the toy |
| Names, city, scene, talk switch | **Toy** | Relay roster (names) | The owner, on the toy's setup page or through the app (`setup.set`). The toy cleans and stores; the app shows what the toy says back |
| Birthday | **Toy** | none | The toy's setup page only. Not readable over Bluetooth |
| WiFi networks | **Toy** | none. The app does not keep passwords | The owner, through setup page or app. Passwords are write-only |
| Clock | NTP when on WiFi; otherwise the phone or the relay | | See `CONNECTIVITY_ARCHITECTURE.md` |
| Group membership | **Relay** | Toy (memory) | The relay's owner |
| A friend's profile | That friend's toy, via the relay | Toy (memory) | That friend |
| Messages in transit | **Relay**, until acknowledged | | |
| Message ledger | **Toy** | none | Only the toy |
| Bluetooth bonds | **Toy** and the phone's OS, half each | | The owner, on the toy or in iOS |
| Owner grants and app tokens | **Relay**, issued on the toy's word | App (Keychain) | Revoked by the toy (epoch) or by expiry |
| App preferences (which toy, display options) | **App** | none | The app |
| Voice lines | **Relay** (written and checked there) | Toy (memory) | Nobody else may put words in the creature's mouth |

Two consequences worth saying outright:

- **The app is a remote control and a window, not a save file.** If the phone is lost, the owner pairs
  another and sees exactly the same creature.
- **There is no "sync" of progress,** so there is no conflict to resolve. The toy tells; others listen.

### 2.2 New values on the toy

| Item | Why | Size |
|---|---|---|
| Start-up count | Builds the `seq` of sealed relay requests | 4 bytes, written once per start |
| Highest message number stored | The `ack` in sealed requests | 4 bytes |
| Grant epoch | Raised by a gift-wrap reset (it must survive the reset, like the relay key) | 2 bytes |
| Bonds | Kept by the Bluetooth stack in its own namespace | **Unknown.** Hundreds of bytes each is typical. Measure before promising two |
| Per-bond role and `app_id` | Owner or guest | about 24 bytes each |
| Saved WiFi networks | Three instead of one | about 100 bytes each |
| Friends' names beside their IDs | So the scrapbook can name a friend who has left | about 13 bytes each |

All of it competes for the same 20 KB store as the diary and the scrapbook. Its free space on a real unit
is the first number to get.

### 2.3 What the app may hold

| Item | Where on the phone | Lifetime |
|---|---|---|
| The peripheral identifier iOS gives it, and the unit ID | App storage | Until the toy is removed |
| `app_id` (random, 16 bytes) | Keychain, this device only | For the life of the install |
| A grant and the relay token it bought | Keychain, this device only | 90 days at most |
| The last `status.get` answer | App storage, to show "last seen" | Replaced each session |
| WiFi passwords | **Never** | Typed, sent, forgotten |
| Sealed envelopes | Memory only, while being carried | Seconds |
| Names | Treated as a child's personal data | Not in analytics, not in crash logs, not in iCloud |

### 2.4 Ownership

Possession stays the root: every right begins with someone holding the toy and tapping its screen.

1. **Bond:** made with the passkey on the toy's screen. Proves presence once.
2. **Role:** the first bonded phone is `owner`. An owner can let a second phone in as `guest`.
3. **Grant:** the toy's signed word to the relay that an app may act for it. Short-lived, scoped, and
   cancelled by a reset.

There is still no account. A parent and a child are two phones bonded to one toy, not two logins. If
parental controls later need "this phone can lock settings", that is a third role on the toy, not a server
feature.

### 2.5 Backup

- **What:** the diary's blocks, the scrapbook's blocks, XP, best score, the day they met, kind, colors, names,
  and the personality number (2.6). Not WiFi, not the birthday, not the message ledger, not bonds.
- **When:** after the diary has changed, at most once a day, when a path is up.
- **How:** sealed by the toy and stored by the relay under the unit ID and epoch. The last three are kept.
- The backup is a **copy for disaster**, not a second source of truth. In normal life nothing ever reads it.

### 2.6 Restore

A restore is the one moment progress flows toward a toy. The rules exist so that it can never cost anything:

| Value | Rule |
|---|---|
| XP, best score | The larger of the two |
| The day they met | The earlier |
| A first time | The earlier that is not empty. If one is a guess and the other is not, the one that is not |
| A count | The larger |
| A level's date | The earlier that is not empty |
| Weather seen | Everything either has seen |
| Day lines | Both sets; for the same day, the larger of each number |
| Dated moments and pinned pages | Both sets, with exact duplicates dropped |
| Names, colors, settings | **The toy's own are kept.** The backup's are used only where the toy has none |
| Needs | Never restored. A restored creature starts content |
| Kind | The backup's, if the toy is still inside its first week; otherwise the owner is asked on the toy |

- Run twice, a restore changes nothing the second time.
- A restore is started by the owner on the toy's screen. Nothing remote can start one.
- **Personality comes from the chip today,** so a replacement board would give the same history to a creature
  that behaves differently. The proposal: store the personality number in the backup and let a restore set
  it. That makes the stored number authoritative over the chip from then on.
- **Proving a replacement board may have the backup** is undecided: see `RELAY_API.md` 2.5.

### 2.7 Messages

Unchanged in the first app release: messages belong to the toys, and the app neither shows nor sends them.

If messaging reaches the app later, the questions to settle first:

- Is a message read on the phone "read" on the toy? (The toy plays each arrival as a small scene. Reading it
  on the phone first would spend the surprise.)
- Does the phone send as the toy? Then the toy's level-locked kinds and its hourly limit have to apply on
  the relay, not in firmware.
- Anything beyond a numbered kind (text, voice) is free-form content between homes, some of them children's.
  That is a product and privacy decision before it is a data model.

### 2.8 Privacy summary

| Data | Leaves the toy to | Notes |
|---|---|---|
| Owner's first name, creature's name and kind | Relay, every group member, the AI model (the creature only; no first name since Dec 21), a paired phone | The model gets no person's name at all (relay, Dec 21): not the unit's own owner's, not a friend's owner's. Friends are described by their creatures, and not at all when their owner has talking switched off. Lines stored for a unit are deleted when its owner switches talking off |
| Level, battery, firmware, restart reason | Relay, a paired phone | |
| City-level place (from the internet address, or the city typed in) | The weather service, as coordinates; the location lookup sees the internet address | Never to the relay. A paired phone is not told it; the phone tells the toy, rounded to about 10 km |
| What happened today, in fixed wordings | Relay and the AI model, only if talking is on | |
| Diary | Relay, once backups exist | Dates, counts, unit IDs |
| Birthday | Nowhere | |
| WiFi password | Nowhere. A phone sends it in; nothing sends it out | |
| Microphone sound | Nowhere | Loudness is measured on the toy |
