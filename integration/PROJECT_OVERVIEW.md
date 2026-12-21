# Companion: project overview

For the engineer building the iOS app. Written Dec 21, 2026 against firmware v0.11.18 (commit `34465f6`).
Read this first, then `DEVELOPMENT_HANDOFF.md`.

Everything in this folder that describes Bluetooth, the app's relay access, or backups is a **proposal**. No
Bluetooth code exists in the firmware today. Each document marks what is built, what is measured, and what is
assumed.

## 1. What Companion is

A small creature that lives in a world the size of a watch face. It is a physical toy: a round touch screen
in a printed case on a key ring. The creature wanders a landscape that shows the owner's real weather and time
of day. It can be petted, fed, played with, and sent to bed. Friends' creatures send each other waves, hearts
and songs.

About ten units exist or are being made. They are gifts for family and friends. **Some owners are children.**

Product rules that bind the app as much as the firmware:

- **The toy is the product.** It must keep working with no phone, no internet and no account.
- **Nothing dies, nothing nags.** No streaks, no guilt, no notifications that pull people back.
- **A living world, not a set of chores.** The owner should pick it up out of curiosity.
- **Nothing free-form passes between homes.** A message to a friend is a number (wave, heart, ...). No typed
  text, no audio, no pictures.
- **Sound from the microphone never leaves the toy.** The mic measures loudness only (it dances to music).
- **The creature never says anything needy, frightening or prying.** See the voice rules in `RELAY_API.md`.

The app extends this. It does not move the game onto the phone.

## 2. Hardware

One board, nothing wired: **Waveshare ESP32-S3-Touch-LCD-1.46**.

| Part | Detail | Source |
|---|---|---|
| Processor | ESP32-S3, two cores, 240 MHz | board |
| Memory | 8 MB PSRAM, 16 MB flash | build settings |
| Radio | One 2.4 GHz radio shared by WiFi (b/g/n) and Bluetooth LE 5. No 5 GHz WiFi. No Bluetooth Classic | chip |
| Screen | 412x412 round LCD (SPD2010, QSPI at 40 MHz), capacitive touch, one finger | sketch |
| Sensors | 6-axis motion sensor (shake and movement only), I2S microphone | sketch |
| Sound | I2S speaker; one synthesized voice, no samples. Off by default | sketch |
| Buttons | PWR (menu, home, 2 s hold = off) and BOOT (a pinhole in the case; 6 s hold = Setup) | sketch |
| Battery | 1,100 mAh LiPo, charged over USB-C. **No fuel gauge:** percent is worked out from voltage, shown in steps of 10, and reads high while charging | measured |
| Storage | A 20 KB settings store (NVS) for everything that must survive; a 9.9 MB FAT area that reformats itself if damaged (battery log only) | sketch |

Measured on real units:

| What | Number |
|---|---|
| A charge, awake the whole time | about 8.5 hours |
| A charge with naps (ordinary desk use) | about 20 hours |
| A nap | about 3% an hour |
| One picture of the world | 32 ms (30 a second, with 1 ms to spare) |
| A WiFi visit (join, a request or two, radio off) | 2 to 4 seconds when the network is there; a failed look keeps the radio on about 20 seconds |
| Firmware size | 1,688,255 bytes, 53% of the 3 MB update slot |
| Firmware with a two-way Bluetooth link compiled in (a probe, Dec 19, not shipped) | 1,961,599 bytes, 62% |

Limits that shape every design here:

- **It needs charging about daily.** Anything that keeps a radio or the processor awake is paid for in hours.
- **It is asleep most of the time.** Ten minutes untouched and the screen goes dark and the processor sleeps,
  waking four times a second to feel for movement. At bedtime (10 pm to 6 am) the creature sleeps too.
- **The update slot cannot grow** on gifted units, and they cannot be reached by cable. Everything ships over
  the air, and a bad update has to be able to undo itself (it can: see section 6).
- **The settings store is small and its free space has never been read on a real unit.** Bluetooth bonds,
  more WiFi networks and scrapbook pages all want room in it.
- **One person can hold the hardware.** The firmware engineer cannot see a board or a phone. Every claim
  about the glass, the battery or the radio comes from the owner's bench and his logs.

## 3. Firmware architecture

One Arduino sketch: `firmware/companion_world_v0.5_ws146/companion_world_v0.5_ws146.ino` (about 7,600
lines). ESP32 Arduino core 4.0.0, with the libraries GFX Library for Arduino 1.7.0 (screen driver),
LovyanGFX 1.3.1 (the in-memory canvas) and WiFiManager 2.0.17 (the setup page).

- **Main loop:** reads touch, runs the world's rules, draws a 240x240 picture into memory, stretches it to
  412x412 and sends only the rows that changed. All art is shapes drawn in code. There are no bitmaps.
- **Internet task:** a second task does every slow request so the picture never freezes. The main loop hands
  it a job and collects the results. A Bluetooth link will have to fit this same pattern.
- **Saved data:** one NVS namespace, `world`, about 45 small values plus five blocks (diary, message ledger).
  See `DATA_MODEL.md`.
- **Power:** `napWanted()` decides when to nap; a nap is ESP32 light sleep with a 250 ms timer. WiFi is off
  except during visits.
- **Serial keys:** a bench menu over USB (`P` frame timing, `D` diary, `L` battery log, `U` update now, `G`
  twice = reset for gift wrapping, and more).

What the toy talks to today, all over its own WiFi:

| Service | For | Notes |
|---|---|---|
| NTP (`pool.ntp.org`, `time.nist.gov`) | the clock | UTC; the offset comes with the weather |
| the relay's `GET /where` | roughly where it is, when no city was typed in | a tenth of a degree, certificate checked (v0.11.19); this is how it "follows you when you travel". Up to v0.11.18: `ip-api.com` over plain HTTP |
| `api.open-meteo.com` | weather and UTC offset | every 20 minutes while awake; certificate checked and the place sent to a tenth of a degree (v0.11.19). Up to v0.11.18: any certificate accepted, plain HTTP as a fallback, four decimals |
| `raw.githubusercontent.com/.../ota/` | update manifest and firmware file | certificate checked |
| `companion-relay.crosscutanalytics.com` | friends, voice, telemetry | certificate checked; see `RELAY_API.md` |

## 4. What it does today (v0.11.18)

- **A world:** four scenes (desert, forest, beach, city), ten kinds of weather, sun and moon on the real
  clock, a house to go into, a room that gains furniture with levels.
- **Four creatures:** dinosaur, sasquatch, axolotl, kitten. Color sets, hats, a name. The kind is locked a
  week after setup.
- **Care:** three needs (food, fun, love) that run down in about four days; moods; XP and 20 levels (about
  three months for a regular owner). Rewards exist for levels 1 to 8.
- **Play:** petting, booping, fetch, a hop game, hide and seek, tricks, dancing to music.
- **Friends:** every unit is in one group. Seven things to send. Threads, an unread badge, replay.
- **A voice:** short lines in a speech bubble, written by an AI model through the relay and checked against
  strict lists, plus 181 handwritten lines of its own. Each owner can switch it off.
- **A diary:** since v0.11.1 it records firsts, counts, a line a day and dated moments. Nothing shows it yet.
- **Setup:** the toy opens a WiFi network named `Companion-Setup-<unit ID>` (from v0.11.19 with a password,
  new each time and shown on the toy's screen) with a captive page: WiFi, city,
  owner's first name, birthday, the creature's name, scene, "Let it talk".
- **Updates over the air,** staged to named units.

## 5. Where it is going

Approved direction (details in the project's planning notes; summarised here so the app is not surprised):

- **v0.12, the scrapbook:** a picture book on the toy built from the diary. One memory to a page.
- **Levels 9 to 20:** outings that bring back finds, places where finds live and grow (shelf, garden, water),
  encounters (night sky, friend visits). Released a system at a time through spring 2027.
- **A copy of each diary on the relay,** so a dead board does not lose a creature's history.
- **Bluetooth and this app.** The reasons, in the owner's words: setting WiFi up is the hardest part of
  ownership, a toy on a key ring is usually away from its WiFi, and children do not have hotspots.

What the app is expected to grow into later: scrapbook viewing, backup and restore, messages, parental
controls, and possibly voice features. **None of the voice features are designed.** They would end the rule
that microphone sound never leaves the toy, and that needs the owner's decision first.

## 6. How firmware is built, tested and released

- **Desktop rig** (`test/`): the real sketch compiled for a PC against a fake board, with the firmware's real
  fonts. About 1,600 behavior checks, random-poking soaks, and pictures of every screen. It simulates time,
  touch, WiFi and the relay. It cannot time drawing, and it has no Bluetooth.
- **Relay tests** (`relay/test/`): the relay run locally under Miniflare with a real local database.
- **GitHub build:** every push that touches the sketch is compiled with the real toolchain. Zero compiler
  warnings is the rule.
- **Release:** `ota/release.json` names a version, the units it is for, and a note the creature says after
  updating. The workflow publishes the file and a manifest to the `ota` branch. Each unit checks once a day.
- **Safety net:** a downloaded update is checksummed; a version that fails to draw the world is rolled back
  by the bootloader and never tried again on that unit; each unit reports its version and why it last
  restarted.
- **Staging:** the owner's unit, then test units, then everyone. Experimental features ship switched off.

**For Bluetooth this means:** it is developed as a separate build that only development boards receive (the
update list names units). It reaches a gift unit only after it has passed on the bench.

## 7. Design language

The app should feel like the same object. The toy's look in a paragraph: a charming retro handheld game.
Chunky pixel art, flat colors, soft rounded cards, no gradients in the interface, no thin lines.

| Name | RGB | Job |
|---|---|---|
| Midnight | 30, 34, 60 | backdrop behind cards |
| Cream | 250, 246, 236 | cards and buttons |
| Ink | 30, 28, 44 | text on cream |
| Mint | 96, 196, 120 | the forward action, and only that |
| Honey | 255, 194, 77 | titles, selection, "new" |
| Berry | 236, 64, 100 | love, hearts |
| Slate | 96, 100, 122 | the way back |
| Dusk | 150, 152, 170 | locked, disabled |
| Alert | 232, 70, 80 | unread, failed |
| Stage | 48, 54, 92 | the portrait backdrop |

- **Type on the toy:** FreeSans Bold at two sizes and one thin bitmap font. Plain ASCII only: an accented
  letter draws as a box. Names are at most 16 (owner) and 12 (creature) characters.
- **Words:** short, warm, first person from the creature ("I nap better now!"). Never technical on the toy.
- **Layout on the toy:** everything inside 90% of the screen's radius, text inside 83%, anything tapped at
  least 6.8 mm. One Mint action per screen; the Slate way back at the bottom.
- **The creature is the star.** Interface appears only when needed and goes away by itself.

Picture sheets of every screen can be produced from the rig on request (`test/sheet.py`).

## 8. Words used in these documents

| Word | Means |
|---|---|
| Unit | one toy. **Unit ID:** six hex digits from its chip's address, e.g. `0A1B2C`. Printed on the profile card's second page |
| Relay | the Cloudflare Worker all units talk to |
| Group | the list of unit IDs the relay lets in. Everyone in it is everyone else's friend |
| Visit | one short burst of WiFi: join, a few requests, radio off |
| Nap | screen dark, processor in light sleep |
| Gift-wrap reset | wipes a unit for a new owner. Keeps the creature's kind and the relay key |
| Sealed | signed by the unit with its relay key, so whoever carries it cannot change it |
