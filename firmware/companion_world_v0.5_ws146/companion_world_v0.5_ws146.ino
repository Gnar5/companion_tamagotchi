// =====================================================================
// Desktop Companion — World v0.5 for the Waveshare ESP32-S3-Touch-LCD-1.46          (this file: v0.11.19)
// (v0.11.19: privacy and security fixes, with nothing else changed. Every request checks the server's certificate,
//            the weather and the place included, and there is no plain HTTP anywhere. With no city typed in, the
//            rough place comes from the relay (WHERE_URL). A place is kept and sent to a tenth of a degree, and one
//            kept from before is rounded at the first start. The setup page's WiFi network has a password, new
//            each time, shown on the screen. What goes to the relay for the voice names a friend by its creature,
//            never by its owner. No stored setting is renamed, moved or removed.)
// (v0.11.18: the diary's first day. The time zone comes with the weather report, after the clock is set. A unit
//            that has never had one (new, or after the gift-wrap reset) counted its days from Greenwich until the
//            report was in, and west of Greenwich in the evening that is already tomorrow: its first moments were
//            filed under tomorrow's date and the rest of the evening under today's, two lines in the wrong order.
//            Now, when its first time zone arrives, the line filed under Greenwich's day is moved to its own day
//            and the day list is put in order. A day list already out of order is put in order at start-up.)
// (v0.11.17: only the screen rows that changed are sent, as a matter of course. It was a trial behind serial key 5;
//            on a board the world went from 53 ms a picture to 28, which is the 30 a second its pacing aims for,
//            and the glass showed the same. New with it: a band of two rows that moves down the picture is sent
//            with every picture whether it changed or not, so every row of the glass is written again every four
//            seconds and a row the glass got wrong puts itself right. The first picture after a nap goes out
//            whole. Key 2 sends the whole picture every time, key 1 the old way; key 5 or a restart goes back.
//            A tap that lands a little under a button is that button's: a thumb reaching for the lowest buttons
//            covers the rim, and one board read three taps of four at the gear well below its middle. Straight
//            below a button, within 24 rows, on nothing else. It looks the same.)
// (v0.11.16: the world, polished, in three steps. 1, grounded: a shadow under the creature, its buddy, its home and
//            the cactus, tree, palm or lamp; the ground a shade deeper toward the viewer, with a lit edge; a glow
//            round the sun and the moon. 2, depth: mesas, a second range, deeper water and a sail, more of the town
//            far off; pebbles, grass, flowers, shells and pavement seams on the ground; an underside to the clouds.
//            3, life: birds by day, butterflies, fireflies and a shooting star after dark, an aeroplane's light
//            over the city, smoke from the cabin in snow. The artwork that was there is untouched, nothing is
//            stored, no random number is drawn, and the world's rules run exactly as before. Step 3 is how it is
//            built; serial key 6 goes round the steps (0 is the world as it was) to compare on the glass.
//            P says for each screen how its pictures went with WiFi on and with it off.)
// (v0.11.15: the picture is sent in strips as a matter of course. On a board that halved the time a picture takes
//            (the world: 111 ms to 53), and the glass shows the same. Serial key 1 still sends it the old way,
//            all at once, to compare; key 2 or a restart goes back to strips.
//            A tap is acted on sooner: the touch chip said the finger had left for about one touch in four, and
//            never went silent in the middle of a touch, so a finger is now taken as gone after 90 ms without
//            word instead of 150.
//            A tap anywhere in the strip under the menu's four tiles opens the settings: the gear there is a
//            fingertip's square, and a near miss used to close the menu. It looks the same.
//            For the bench: serial key 5 sends only the screen rows that changed since they were last sent
//            (a trial, as strips were; key 2 or a restart switches it off).)
// (v0.11.14: less work behind a card that covers the glass. Under Character, Friends, the mail and the things to
//            send, the world is still worked out but no longer painted, and a picture that is the same as the
//            one last sent is not sent again. The pictures are unchanged. Serial key 4 switches both off and
//            on, to compare with P.)
// (v0.11.13: quicker pictures. Measured on a board, v0.11.12 drew 12 pictures a second in the world and 6 to 8 on
//            the cards, not the 30 its pacing aims for, so: cards appear at once again (a 150 ms slide was one
//            extra picture and could not be seen; the slide's code stays, switched off); the dimming behind the
//            menu and the status card is worked out from three short tables, with the same result dot for dot.
//            For the bench: serial key P now also says where a picture's time goes, piece by piece, and keys 2
//            and 1 switch to sending the picture in strips and back (a trial; every restart begins the usual way).
//            P also tallies the touches: what the touch chip said and what was made of it. Key 3 prints every
//            touch as it happens. Both only count and print; what a touch does is unchanged.)
// (v0.11.12: cards rise and leave. The menu, the status card, Character, Friends, the mail and the things to send
//            come up from the bottom of the glass in 150 ms and go back down the same way; a card opened from
//            another rises over it, and going back uncovers it. The world keeps moving behind. Nothing about
//            what a tap does, or when a card closes, is changed: only the pictures in between.
//            For the bench: serial key P prints how long the pictures take, screen by screen.)
// (v0.11.11: Friends is a mailbox, laid out by the round-screen rules. A friend's page has Mail and Send as big
//            buttons; the mail is three large cards at a time, each with a big picture of what was sent (darker
//            while it waits to go, "!" if the relay said no); the things to send are pictures in 44-pixel cells,
//            greyed with their level until earned. The top line of each screen doubles as the note line.)
// (v0.11.10: the Character screen shows what there is to choose instead of naming it: real color swatches, and
//            a wardrobe of hats in which the ones not earned yet are greyed with the level that unlocks them.
//            Two tabs (colors, hats) under a live preview; everything tapped is 44 pixels or more.)
// (v0.11.9: the status card is a character profile on a round card: a portrait, its name and what it is like,
//           its level with a bar to the next one, a bar for each need in its own color, and what the next level
//           brings. Page 2 holds days together, battery, XP in numbers, version and unit ID. A tap turns to
//           page 2 and a tap there closes it. No label sits on top of it.)
// (v0.11.8: the menu is one page of four illustrated tiles (Snack, Play, Friends, Style) with a small cog under
//           them for the settings (Sound, Setup). It is the first screen laid out by the round-screen rules: it
//           lists what can be tapped, draws exactly that, and matches taps against it. A weather or time label
//           no longer sits on top of the menu.)
// (v0.11.7: once its kind is settled the Character screen no longer shows it at all (v0.11.6 showed it greyed with
//           a note). The colors row and the hat row share the room, each half as tall again.)
// (v0.11.6: which creature it is can be changed on the Character screen for the first week after setup. After
//           that it is who it is: the Character screen shows its kind greyed with a note, and only the Setup page
//           can change it. Colors and hats stay free.)
// (v0.11.5: the start of the visual redesign. Round-screen layout rules as shared code, for every screen that is
//           redrawn after this: content inside 90% of the radius, text inside 83%, rows as wide as the circle is at
//           their height, and anything meant to be tapped at least 44 canvas pixels (6.8 mm) on its short side.
//           A screen lists what can be tapped while it draws; taps are matched against the same list.)
// (v0.11.1: a diary of what happens to it, kept from the day it is set up, for a scrapbook to come (nothing shows it
//           yet; key D prints it). What just happened goes to the relay with a request for lines, so its voice talks
//           about its day. Lines of its own, picked to fit the moment, for when the relay has given it nothing to say
//           (and, on a special day and around Christmas, taking turns with the relay's); a unit with "Let it talk"
//           unticked stays silent. Hints for a new owner, one at a time, and a nub that
//           opens the menu until the hold is learned. Away from its WiFi (waits of up to twenty minutes) it looks
//           again within five minutes while someone is using it, and within ten of being moved. Travel naps,
//           switched off: key V.)
// (v0.11.0: touch: every touch now does something. A press of 0.6 to 0.9 s and a tap that slid a few millimetres
//           are taps, a slow swipe is a swipe, and a quick rub on the creature is petting (it used to count as a
//           poke, and five pokes made it grumpy). Status card: what the next level brings is always shown; tap the
//           card (or swipe sideways) for a second page with the battery time, version and unit ID. Messages: one
//           that has not reached the relay yet shows "..." and is sent again after a restart. The menu stays open
//           20 s. Away from home WiFi it tries the relay after 1, 2, 5, 10, then every 20 minutes (not every minute).
//           Each check-in tells the relay its version, battery, level and why it last restarted. Setup page: a name
//           for the creature, and a "Let it talk" tick box.)
// (v0.10.2: fix: an update's note was cut off at 31 letters (now up to 47), and a long label now goes on two lines
//           instead of running off the round screen.)
// (v0.10.1: what it says on its own stays up (with a little chime) until you tap the screen, or a need comes up, or
//           it nods off; every line, hum and reaction is printed to serial; the dance trick has its own music; its
//           first hum comes 5-15 minutes in, then every 45-120 minutes. Key J: hum now.)
// (v0.10.0: its voice. Where the relay has it switched on, Claude writes short lines it says in a speech bubble now
//           and then (and sometimes when booped), what it thinks when something arrives from a friend, a tune for
//           each song sent to a friend, and now and then a tune to hum (sound on). Key Y: say the next line now.)
// (v0.9.1: personalities spread out properly (every unit came out nearly the same before): a third each Mellow,
//          Steady and Peppy, seven favorite weathers that suit the scene, two more habits (a wiggle, a blown kiss).
//          The battery log's start-up line now says "updated over the air" or "vX would not start; back on this one".)
// (v0.9.0: message threads. Menu > Friends > Chat: a ledger of everything sent and received with that friend,
//          swipe to scroll; Send: wave, love and fart from the start, flowers (level 2), a ball (3), a snack (4),
//          a song (5). Each arrives with its own effect. An envelope badge shows unread ones; tap it to read.)
// (v0.8.2: fix: a wave tapped while it was checking in (right after opening Friends) was dropped with "One moment")
// (v0.8.1: checks for waves every minute while awake, not every 5 minutes)
// (v0.8.0: friend waves. Menu > Friends: pick a friend from the group, then Wave or Love. Waves come in every
//          few minutes while it is awake, through a small relay (RELAY_URL; relay/ in the repository), and fly
//          in as a paper plane. Also: a "No hat" choice (see below). Key F: friends.)
// (v0.7.3: a "No hat" choice at the left end of the hat row on the Character screen: no hat at all, not even
//  holiday or birthday hats. The hat row is open from level 1, with No hat and Holidays.)
// (v0.7.2: the room bowl moved under the window, well inside the round screen and easier to tap; the plant took
//  its old spot by the door, and the creature no longer wanders on top of the bowl.)
// (v0.7.1: needs drain about 25 a day (yellow in about 10 hours, empty in about 4 days), with care XP cut to
//          keep about 3 months to level 20; hat arrows stop at the ends; a shorter "next level" line; the
//          bowl looks like a bowl; the clock is re-synced after long naps; no percent in the log while charging)
// (v0.7.0: tap the house to go inside: a room per scene with a weather window, and furniture that comes with
//          levels; levels now run to 20 (about 3 months), with rewards through level 8: hats, furniture, a
//          flip trick, a little buddy that follows it, Sparkle colors; sunglasses in the sun; hide and seek;
//          a secret tap-tap-hold trick; the owner's birthday (setup page) and its yearly gotcha day)
// (v0.6.4: naps to save the battery. Left alone and still for 10 minutes (2 minutes once it is asleep at
//          night) the screen goes dark and the processor sleeps. Any movement, a touch, or the PWR button
//          wakes it, with a stretch. Weather is fetched after it wakes. Key N: no naps until a restart)
// (v0.6.3: battery percent re-measured from a real overnight run, so a full battery reads 100 and the last
//          tenth is honest; "Charged" stays on the card once the charger has finished; pulling the plug on
//          a full battery is noticed in seconds, not minutes)
// (v0.6.2: a test version that crashed on purpose when installed over the air. It proved that the board goes
//          back to the previous version by itself. The crash test is gone from this version on.)
// (v0.6.1: no changes; the first version delivered over the air, to prove that updates work)
// (v0.6.0: over-the-air updates. Once a day it asks GitHub whether a newer version is published, over a
//          certificate-checked connection. It installs by itself while asleep or left alone, with enough
//          battery, checks the download, and goes back to the old version if the new one fails to start.
//          Key U checks and installs now.)
// (v0.5.5: needs run down in about a week; XP for playing as well as for care, with a daily allowance
//          and earlier levels; it sleeps and shelters inside its house; PWR tap = a trick; BOOT is
//          rescue-only; the empty-battery shutoff also works after a restart while low; key G resets a
//          unit for gift wrapping; key T tests the secure connection; unit ID printed at start-up)
// (v0.4.1: internet requests run in the background, so the picture no longer freezes during them)
// (v0.4.2: bedtime is 10 pm to 6 am instead of sunset to sunrise; a touch after bedtime keeps it up 10 minutes)
// (v0.4.3: bigger bold menu on two pages, bigger status card text, battery percent while charging, key v)
// (v0.5.1: battery shown honestly: LiPo curve in steps of 10, no percent while charging, plug and unplug
//          noticed within seconds, time-on-battery counter on the status card)
// (v0.5.4: battery log kept in the board's storage: a line every 10 minutes plus start-ups, plug-ins,
//          bedtime and power-offs. Key L prints it.)
// (v0.5.3: a full battery off the charger no longer flips between "Charging" and "Battery ..."; the
//          time-on-battery count survives a brief plug-in)
// (v0.5.2: knows it is plugged in straight after a restart or an upload; mic dance level 0.65)
// (v0.5: creature and homes drawn bigger, new adobe house and beach hut, Character screen with color
//        combos, holiday hats through the year)
// Same world as v0.3 (four scenes, four creatures, ten weather states,
// real clock and weather), moved to the all-in-one round touch board, plus
// touch play, needs, moods, growth, hats, a mini-game, and sounds.
//
// Board:   Waveshare ESP32-S3-Touch-LCD-1.46 (412x412 round touch screen)
//          Tools > Board "ESP32S3 Dev Module"
//          Flash Size "16MB (128Mb)", PSRAM "OPI PSRAM",
//          Partition Scheme "16M Flash (3MB APP/9.9MB FATFS)",
//          USB CDC On Boot "Enabled"
// Libraries (Tools > Manage Libraries):
//   - GFX Library for Arduino by Moon On Our Nation (drives the screen)
//   - LovyanGFX by lovyan03 (only used to draw the picture in memory)
//   - WiFiManager by tzapu
//
// Nothing to wire. Plug a 3.7 V LiPo into the battery socket (check + and -
// against the board markings first) or run it from USB-C.
//
// TOUCH
//   Tap the creature ....... boop (poke it 5 times fast and it gets grumpy)
//   Rub the creature ....... petting: hearts, fills the Love meter
//   Tap the ground ......... it walks over to that spot
//   Tap the sky ............ time and temperature; tap again for the day count
//   Swipe left or right .... throw a ball for it to chase
//   Swipe up ............... status card (Food, Fun, Love, level, battery)
//   Swipe down ............. close a card, or show the time
//   Hold for 1 second ...... menu, two pages: Snack, Play, Friends / Character, Sound, Setup (swipe or tap More)
//   Menu > Character ....... pick the creature, a color combo, and a hat (or No hat), with a live preview
//   Shake the toy .......... it gets dizzy
// PWR button: tap = it does a trick (in the hop game: jump). Hold 2 s = save and power off (on battery).
// BOOT button (a pinhole once it is in its case): tap = time (demo: next weather), hold 6 s = setup screen.
//
// NAPS: left alone and still for 10 minutes (at night: 2 minutes after it has gone to sleep), the screen
// goes dark and it naps. Pick it up, move it, touch it, or press PWR and it wakes with a stretch.
//
// HOUSE: tap the house to look inside. Furniture comes with levels. Pet it, boop it, tap the bowl for a snack.
// Tap the door or swipe down to go back out. At night it is asleep in bed and can be petted without waking.
// LEVELS run to 20. Rewards so far: hats and furniture (2-6), the flip trick (6), a little buddy (7), Sparkle colors (8).
// HIDE AND SEEK: now and then it hides; tap where it peeks out. SECRET: tap, tap, hold on it.
// BIRTHDAYS: the owner's (setup page) and its gotcha day (a year from Day 1): party hat, confetti, a greeting.
//
// HOME: at bedtime it walks into its house, the lights go out, and the Zzz drifts up from the roof.
// In a storm it shelters indoors and peeks out of the door. A touch brings it back out.
//
// NEEDS: Food, Fun, and Love drain slowly (about a week from full to
// empty). Charging feeds it, and so does a Snack from the menu. Music it can
// dance to, the ball, the game, and boops are Fun. Petting is Love. Nothing dies.
// XP comes from care (a meter going up) and from play (petting, fetch, dancing, snacks, the game,
// tricks), with a bonus the first time each day for each kind of play and a daily allowance for play.
// Levels unlock hats. With no hat picked it wears holiday hats by the calendar:
// New Year, Valentine's, St. Patrick's, Easter, July 4th, Halloween, Thanksgiving, Christmas.
// Sound is OFF until you turn it on in the menu.
//
// UPDATES: new versions are built by GitHub from this repository and published on its "ota" branch
// (see ota/README.md there). A unit only takes a version newer than its own, and only one published
// for it. After an update, the first tap shows a "new tricks" note.
//
// FIRST RUN: the screen shows "Setup". On a phone, join the WiFi network
// "Companion-Setup-" plus its unit ID (shown on its screen) and a page opens: pick the home WiFi, type a city (or
// leave it blank to find it automatically), a name, a scene, and a creature.
// No setup within 3 minutes = demo mode (2-minute days, cycling weather).
//
// Serial Monitor @115200, type a letter + Enter:
//   s scene   c creature   m dance   x demo on/off   p setup   r refresh weather
//   w next weather (demo)  d noon (demo)  n midnight (demo)
//   b boop  t pet  f snack  g game  j jump  h hat  u sound  i status  k shake  l +10 XP  q trick
//   o next color combo   e Character screen   H try on the holiday hats (again to step, wraps to off)
//   v print the battery reading   L print the battery log (copy it into a chat)   W wipe the battery log
//   M battery log every minute for the next 3 hours (normally every 10 minutes)
//   z swap the picture style (whole world stretched / exact 2x with the edges cropped)
//   T test the secure (HTTPS) connection
//   N no naps until the next restart (for working at the bench: a nap drops the Serial Monitor)
//   F friends: the relay, the roster, waves waiting; and check the relay now
//   Y say the next line now (its voice; only if the relay sends lines)
//   U check for an over-the-air update now, and install it straight away if there is one
//   G reset for gift wrapping (type it twice): forgets the WiFi, name, city, progress and battery log,
//     keeps the creature and its colors, then switches off. The next start is the Setup screen.
//
// If the picture is wrong on a new board:
//   colors look negative ......... set PANEL_INVERT to 1
//   red and blue are swapped ..... set SWAP_RED_BLUE to 1
//   touches land mirrored ........ set TOUCH_FLIP_X or TOUCH_FLIP_Y to 1
//   picture glitches ............. lower SPI_HZ to 20000000
// =====================================================================

#include <Arduino_GFX_Library.h>  // screen driver (must come before LovyanGFX)
#include <LovyanGFX.hpp>          // in-memory drawing canvas only
#include <Wire.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>          // "WiFiManager" by tzapu
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESP_I2S.h>
#include <esp_sleep.h>
#include <time.h>
#include <esp_sntp.h>              // to know when the internet clock has answered
#include <FFat.h>                 // the board's 9.9 MB storage area, for the battery log
#include <Update.h>               // over-the-air updates
#include <esp_ota_ops.h>
#include <driver/gpio.h>         // holding pins steady and waking on a pin during naps

#ifndef FW_VERSION
#define FW_VERSION      "0.11.92"
#endif

// Where published updates live: the "ota" branch of the project's GitHub repository
#define OTA_BASE        "https://raw.githubusercontent.com/Gnar5/companion_tamagotchi/ota/"
#define OTA_CHECK_HOURS 24        // how often it asks whether there is a newer version
#define OTA_IDLE_MIN    5         // awake: install only after this many minutes untouched (asleep: one minute)
#define OTA_MIN_BATTERY 40        // on the battery: install only at or above this percent

// Friend waves go through a small relay (a Cloudflare Worker; see relay/ in the repository). "" = friends off.
#ifndef RELAY_URL
#define RELAY_URL       "https://companion-relay.crosscutanalytics.com"
#endif
// (v0.11.19) Where it asks roughly where it is, when no city was typed in: its own relay, over a connection whose
// certificate is checked. The answer is a place to a tenth of a degree and a region's name, nothing finer.
// (Before, a lookup service was asked over plain HTTP.)
#ifndef WHERE_URL
#define WHERE_URL       "https://companion-relay.crosscutanalytics.com/where"
#endif
#define FRIEND_CHECK_S  60        // while awake, it checks for waves this often (WiFi on for a few seconds each time)

// Touch: what counts as a tap, a swipe and a hold (world pixels; one is about 0.15 mm on the glass)
#define TAP_STILL_PX    16        // a finger that drifted less than this stayed put (about 2.5 mm)
#define SWIPE_MIN_PX    38        // a finger that ended at least this far from where it landed swiped (about 6 mm)
#define RUB_PATH_PX     18        // a finger that travelled this far on the creature rubbed it
#define HOLD_MS         900       // a still finger held this long opens the menu
#define TOUCH_GONE_MS   90        // a finger the touch chip has said nothing about for this long has gone (150 until v0.11.15)
#define MENU_OPEN_MS    20000     // the menu closes by itself after this long untouched
#define STATUS_OPEN_MS  15000     // and the status card after this long

// ---------- Things you might tune ----------
#define SPI_HZ          40000000  // screen speed
#define PANEL_INVERT    0
#define SWAP_RED_BLUE   0
#define TOUCH_FLIP_X    0
#define TOUCH_FLIP_Y    0
#define VIEW_ZOOM       0         // first-boot picture style: 0 = whole world fills the screen,
                                  // 1 = exact 2x pixels (crisper, creature bigger, outer edge cropped). Key 'z' swaps it live.
#define USE_MIC         1         // 0 = ignore the microphone
#define MIC_DANCE_LEVEL 0.65f     // how loud before it dances (0..1). Raise if talking sets it off.
#define PET_SCALE       1.4f      // how much bigger the creature is drawn than the original art
#define HOME_SCALE      1.35f     // same for its home
#define BEDTIME_HOUR    22        // it goes to bed at 10 pm...
#define WAKE_HOUR       6         // ...and gets up at 6 am
#define STAY_UP_MIN     10        // a touch after bedtime keeps it up this many minutes
#define BRIGHT_DAY      75        // backlight percent when awake
#define BRIGHT_SLEEP    10        // backlight percent while it sleeps at night
#define NAP_AFTER_MIN   10        // awake: nap after this many minutes with no touch and no movement
#define NAP_NIGHT_MIN   2         // asleep at night: nap after this many minutes
#define NAP_POLL_MS     250       // while napping, it looks for movement this often
#define NAP_WAKE_G      0.10f     // movement that wakes it: tilt away from where it lay (in g). Raise if bumps wake it.
#define NAP_JOLT_G      0.07f     // ...or a change between two looks (in g)
#define TRAVEL_NAP_DEFAULT 0      // travel naps (see "Naps"): 0 = off unless switched on with key V. Not yet proven on a keyring.
#define TRAVEL_RENAP_MIN   3      // carried, woken by movement and never touched: nap again after this many minutes
#define TRAVEL_STILL_S     120    // a travel nap becomes an ordinary nap after this long without movement
#define FOOD_PER_DAY    25.0f     // how many points (of 100) each need loses per day: yellow in about 10 hours, empty in about 4 days
#define FUN_PER_DAY     25.0f
#define LOVE_PER_DAY    25.0f
#define CARE_XP         0.15f     // XP per point a need goes up (cut from 0.25 when the drain went up, to keep about 3 months to level 20)
#define NEED_ASK        90.0f     // below this it starts asking (well under a day)
#define NEED_SAD        76.0f     // below this it looks glum (a day or two)
#define PLAY_XP_PER_DAY   30.0f   // the most XP a day from playing (care XP, from meters going up, is on top of this)
#define PLAY_XP_PER_KIND  8.0f    // the most a day from any one kind of play, so it pays to do a bit of everything
#define FIRST_PLAY_BONUS  3.0f    // extra XP the first time each day for petting, fetch, dancing, the game, and a snack

// ---------- Types (kept above all functions for the Arduino preprocessor) ----------
struct Col { float r, g, b; };
struct SkyKey { float h; Col top, bot; };
struct Particle { float x, y, v; };
struct Cloud { float x, y, s; };
struct Building { int x, w, h; };
typedef float (*CurveFn)(int);   // a ground or skyline curve: y for a given x

enum Weather { W_CLEAR, W_CLOUDY, W_RAIN, W_STORM, W_SNOW, W_FOG, W_WIND, W_DUST, W_HOT, W_COLD, W_COUNT };
const char* WX_NAME[] = { "clear", "cloudy", "rain", "storm", "snow", "fog", "wind", "dust", "hot", "cold" };

enum Scene { SC_DESERT, SC_NORTHWEST, SC_BEACH, SC_CITY, SC_COUNT };
const char* SCENE_NAME[] = { "desert", "northwest", "beach", "city" };

enum PetKind { PK_DINO, PK_SQUATCH, PK_AXOLOTL, PK_KITTEN, PK_COUNT };
const char* PET_NAME[] = { "dinosaur", "sasquatch", "axolotl", "kitten" };

enum PetMode { P_IDLE, P_WALK, P_SLEEP, P_HIDE, P_DANCE, P_EAT, P_DIZZY };
struct Pet { float x; int dir; PetMode mode; float tx; unsigned long nextAt; };

// What a creature needs to know to draw itself this frame
struct Pose { float cx, gy; int d; float sy, t, ph, bob, f1, f2; bool walking, sleep, dance, blink; };
// Where its head, neck, and face ended up, so the umbrella, scarf, hat, and Zzz fit any body
struct Anchor { float hx, top, neck, w, front, fy, ex, ey, es; };   // ex, ey: between the eyes; es: half the eye spacing (0 = one eye, side view)

// A color combo for a creature: its name, four body colors (what each means depends on the creature), and eye color
struct Pal { const char* name; Col a, b, c, d, eye; };
#define PAL_COUNT 5          // the fifth combo, Sparkle, unlocks at level 8
#define PAL_FREE  4

enum Mood { M_SAD, M_GLUM, M_OKAY, M_HAPPY };
enum Icon { IC_NONE, IC_FOOD, IC_FUN, IC_LOVE, IC_SIGH, IC_BATTERY };
// The first five are the ones you can pick (HAT_NONE = "holiday hats only"). The rest appear by the calendar.
enum Hat { HAT_NONE, HAT_FLOWER, HAT_PARTY, HAT_CROWN, HAT_SPINNER, HAT_COUNT,
           HAT_SANTA = HAT_COUNT, HAT_NEWYEAR, HAT_HEARTS, HAT_SHAMROCK, HAT_BUNNY, HAT_USA, HAT_WITCH, HAT_PILGRIM, HAT_END };
const char* HAT_NAME[] = { "none", "flower", "party", "crown", "spinner", "santa", "new year", "valentine", "st patrick", "easter", "july 4th", "halloween", "thanksgiving" };
const char* HAT_LABEL[] = { "Holidays", "Flower", "Party", "Crown", "Spinner" };
const char* PET_LABEL[] = { "Dinosaur", "Sasquatch", "Axolotl", "Kitten" };
enum FxKind { FX_HEART, FX_STAR, FX_CRUMB, FX_CONFETTI, FX_PUFF, FX_STINK };
struct Fx { bool on; uint8_t kind; float x, y, vx, vy, life, span; Col c; };
enum UiMode { UI_WORLD, UI_MENU, UI_STATUS, UI_LOOK, UI_HOUSE, UI_FRIENDS, UI_THREAD, UI_SEND, UI_VISIT, UI_MEET, UI_TTT };   // (v0.11.22) UI_TTT: the tic-tac-toe board;   // (v0.11.20) UI_VISIT: at a friend's house; UI_MEET: the meeting place
struct Btn { int x, y, w, h; };
struct Target { int16_t x, y, w, h; uint8_t id; };   // something on the screen that answers a tap: its box and which one it is
struct Treat { bool on, landed, bolt; float x, y, vy; unsigned long at; };
struct Ball { bool on; float x, y, vx, vy; unsigned long at; };
struct Obstacle { bool on, scored; float x; };
struct Note { uint16_t hz, ms; };
struct TouchState { bool down, wasDown, onPet, stroked, longFired; float x, y, x0, y0, path; unsigned long t0, lastSeen, lastStroke; bool secret; };
// Where the creature's home is: the point it is enlarged around, how much, its door, and the top of its roof
// (door and roof are in the art's own coordinates, before enlarging)
struct HomeSpot { float ax, ay, s, doorX, doorY, doorW, doorH, topX, topY; };
// Kinds of play that earn XP. The first five pay a bonus the first time each day.
enum Play { PLAY_PET, PLAY_FETCH, PLAY_DANCE, PLAY_GAME, PLAY_SNACK, PLAY_KINDS, PLAY_OTHER = PLAY_KINDS };

// (v0.11.1) Kinds of moment. They are saved in the diary by number: add new ones at the end, never reorder.
enum { EV_NONE, EV_MET, EV_BOOP, EV_PET, EV_SNACK, EV_GAME, EV_BEST, EV_BALL, EV_HIDE, EV_HOUSE, EV_DANCE, EV_DIZZY, EV_GRUMPY, EV_TRICK,
       EV_MSG_IN, EV_MSG_OUT, EV_WOKE, EV_MORNING, EV_BED, EV_CHARGE, EV_LEVEL, EV_WX, EV_NAMED, EV_UPDATE, EV_BIRTHDAY, EV_GOTCHA,
       EV_HOLIDAY, EV_FRIEND, EV_VISIT_OUT, EV_VISIT_IN, EV_TTT, EV_KINDS };   // new kinds go on the end: the diary keeps them by number
#define DIARY_VER     1          // raise it, and carry the old blocks over, whenever a block's layout changes
#define DIARY_KINDS   40         // room for kinds of moment that do not exist yet
#define DIARY_DAYS    60
#define DIARY_KEEP    7          // the first days are kept for good
#define DIARY_NOTES   96
#define DIARY_ROOM    70         // entries the settings store must still have to spare before the diary may write
#define NVS_SPARE     126        // (the store always keeps one page of 126 entries back, and counts it as free)
#define RECENT_N      6
enum { DF_GAME = 1, DF_HOUSE = 2, DF_DANCE = 4, DF_DIZZY = 8, DF_SPECIAL = 16, DF_LEVEL = 32, DF_HIDE = 64, DF_GUESS = 128 };
struct DiaryCore { uint8_t ver, kinds; uint16_t wxSeen; uint32_t guessed[2]; uint32_t first[DIARY_KINDS]; uint16_t count[DIARY_KINDS]; uint32_t levelAt[21]; };
struct DiaryDay  { uint16_t day; uint8_t pets, boops, snacks, plays, msgs, flags; };      // flags: DF_
struct DiaryNote { uint32_t when; uint8_t kind, a; uint16_t b; };                        // kind + 128: the time is a guess
struct DiaryDays { uint8_t ver, n; uint16_t spare; DiaryDay d[DIARY_DAYS]; };            // oldest first
struct DiaryLog  { uint8_t ver, n; uint16_t spare; DiaryNote e[DIARY_NOTES]; };          // oldest first
struct Recent    { uint8_t kind; bool told; int a; unsigned long at; char who[18]; };
static_assert(sizeof(DiaryCore) == 336 && sizeof(DiaryDay) == 8 && sizeof(DiaryNote) == 8, "the diary's saved layout must not change by accident");
// Its own lines: when each one fits
enum { OW_ANY, OW_TAP, OW_TIME, OW_WX, OW_PET, OW_PEP, OW_AFTER, OW_MOOD, OW_DAY };
enum { OWN_IDLE, OWN_TAP, OWN_REMARK, OWN_THE_DAY };   // what a line is wanted for: said on its own, said back to a boop, about what
                                                       // just happened, or about today (a special day, or the weeks around Christmas)
enum { OD_NONE, OD_FIRST, OD_DECEMBER, OD_XMAS_EVE, OD_XMAS, OD_AFTER_XMAS, OD_NEWYEAR, OD_HALLOWEEN, OD_BIRTHDAY, OD_GOTCHA,
       OD_WINTER, OD_SPRING, OD_SUMMER, OD_FALL, OD_HEARTS, OD_THANKS, OD_JULY4 };
struct OwnLine { uint8_t when, arg; const char* text; };
// Hints
enum { H_BOOP, H_PET, H_STATUS, H_MENU, H_HOUSE, H_BALL, H_SKY, H_SEND, H_COUNT };

// ---------- Pin map (Waveshare ESP32-S3-Touch-LCD-1.46, all on the board) ----------
#define LCD_CS       21
#define LCD_SCK      40
#define LCD_D0       46
#define LCD_D1       45
#define LCD_D2       42
#define LCD_D3       41
#define PIN_BL       5    // backlight (PWM)
#define I2C_SDA      11   // touch, motion sensor, I/O expander
#define I2C_SCL      10
#define MIC_SCK      15
#define MIC_WS       2
#define MIC_SD       39
#define SPK_BCK      48
#define SPK_WS       38
#define SPK_DOUT     47
#define PIN_BAT      8    // battery voltage, through a 3:1 divider
#define PIN_PWR_KEY  6    // PWR button, LOW when pressed
#define PIN_PWR_HOLD 7    // keep HIGH to stay on when running from the battery
#define PIN_BTN      0    // BOOT button
#define EXIO_ADDR    0x20 // I/O expander: bit 0 = touch reset, bit 1 = screen reset
#define TOUCH_ADDR   0x53
#define PIN_TP_INT   4    // the touch chip pulls this low when there is something to report
#define IMU_ADDR     0x6B

#define SPK_RATE     44100 // speaker samples per second
#define WORLD 240         // the world is drawn at 240x240, exactly like v0.3
#define OUT_PX   412         // and stretched to the 412x412 screen

Arduino_DataBus* bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCK, LCD_D0, LCD_D1, LCD_D2, LCD_D3);
Arduino_SPD2010* tft = new Arduino_SPD2010(bus, GFX_NOT_DEFINED);   // (v0.11.13: by its own type, for sending in strips)
Arduino_GFX* panel = tft;
static LGFX_Sprite canvas;         // the 240x240 world, in PSRAM
uint16_t* cbuf = nullptr;          // direct access to the canvas pixels
uint16_t* outBuf = nullptr;        // the stretched 412x412 frame, in PSRAM
#define STRIPS_DEFAULT 1           // (v0.11.15) 1: the picture is sent in strips (see sendRunStrips); a trial in v0.11.13 and 14
bool stripsOn = STRIPS_DEFAULT;    // serial key 1 sends it the old way, all at once, for the bench; key 2 and setup() put it back
// (v0.11.15, a trial then; v0.11.17, as built) Only the screen rows whose canvas rows have changed since they were last
// sent go to the screen (see presentFrame). Serial key 2 sends the whole picture every time; key 5 and setup() put it back.
#define ROWS_DEFAULT 1
bool rowsOn = ROWS_DEFAULT;
uint64_t rowSum[WORLD];            // a sum over each canvas row, as it was when its screen rows were last sent
bool rowsKnown = false;            // false: what the glass shows is not known row for row, so the whole picture goes
#define ROLL_ROWS 2                // (v0.11.17) canvas rows sent with every picture whether they changed or not: a band that moves
uint8_t rollRows = ROLL_ROWS;      // down the picture, so the whole glass is written again every WORLD / ROLL_ROWS pictures (4 s).
uint8_t rollRow = 0;               // (rollRows is a variable for the rig, which counts rows with the band switched off; setup() puts it back)
// (v0.11.14) The picture last sent to the screen from behind a card that covers the glass: a sum over its dots.
// While the next picture adds up the same, it is not sent again. Any other send forgets it.
uint64_t sentSum = 0;
bool sentOK = false;
bool stillOn = true;               // (serial key 4 and the rig switch this, and hideOn below, off to compare)
uint8_t mapXY[OUT_PX];             // which world column or row each screen pixel shows
bool viewZoom = VIEW_ZOOM;
Preferences prefs;

// ---------- Tables ----------
const SkyKey SKY[] = {
  {  0.0f, {  8,  10,  34 }, {  22,  26,  64 } },
  {  5.0f, {  8,  10,  34 }, {  22,  26,  64 } },
  {  6.5f, { 70,  90, 160 }, { 255, 170, 120 } },   // dawn
  {  8.0f, { 60, 140, 235 }, { 170, 215, 250 } },   // day
  { 17.0f, { 60, 140, 235 }, { 170, 215, 250 } },
  { 18.5f, { 60,  50, 120 }, { 255, 130,  80 } },   // dusk
  { 20.0f, {  8,  10,  34 }, {  22,  26,  64 } },
  { 24.0f, {  8,  10,  34 }, {  22,  26,  64 } },
};
const int SKY_N = sizeof(SKY) / sizeof(SKY[0]);

const Building CITY[] = { { 4, 26, 70 }, { 32, 22, 98 }, { 56, 30, 60 }, { 88, 24, 116 },
                          { 114, 30, 82 }, { 146, 22, 128 }, { 170, 30, 68 }, { 202, 28, 94 } };
const int CITY_N = sizeof(CITY) / sizeof(CITY[0]);

const Col C_WHITE = { 255, 255, 255 };
const Col C_BLACK = { 0, 0, 0 };
const Col C_INK   = { 30, 28, 44 };

// Color combos. Dinosaur: body, dark, belly, spikes. Sasquatch: fur, dark fur, face. Axolotl: body, gills, tail fin, cheeks.
// Kitten: fur, shading, ears and nose, bow.
const Pal PALS[PK_COUNT][PAL_COUNT] = {
  { { "Classic",  { 104, 190, 96 },  { 58, 138, 72 },   { 206, 232, 164 }, { 255, 152, 72 },  { 0, 0, 0 } },
    { "Ocean",    { 96, 164, 232 },  { 56, 108, 184 },  { 204, 228, 250 }, { 255, 214, 96 },  { 0, 0, 0 } },
    { "Berry",    { 174, 124, 224 }, { 120, 78, 172 },  { 228, 208, 246 }, { 255, 150, 190 }, { 0, 0, 0 } },
    { "Ember",    { 238, 124, 86 },  { 180, 74, 58 },   { 255, 222, 172 }, { 255, 214, 96 },  { 0, 0, 0 } },
    { "Sparkle",  { 186, 150, 255 }, { 124, 92, 220 },  { 240, 226, 255 }, { 255, 214, 96 },  { 0, 0, 0 } } },
  { { "Classic",  { 124, 88, 60 },   { 84, 58, 40 },    { 210, 172, 132 }, { 0, 0, 0 },       { 30, 24, 34 } },
    { "Yeti",     { 234, 238, 246 }, { 178, 188, 208 }, { 168, 196, 228 }, { 0, 0, 0 },       { 30, 24, 34 } },
    { "Ginger",   { 200, 114, 58 },  { 144, 74, 36 },   { 238, 194, 154 }, { 0, 0, 0 },       { 30, 24, 34 } },
    { "Shadow",   { 88, 88, 102 },   { 56, 56, 68 },    { 196, 176, 166 }, { 0, 0, 0 },       { 30, 24, 34 } },
    { "Sparkle",  { 214, 200, 250 }, { 150, 128, 214 }, { 250, 232, 246 }, { 0, 0, 0 },       { 30, 24, 34 } } },
  { { "Classic",  { 255, 160, 198 }, { 232, 84, 142 },  { 255, 200, 224 }, { 255, 118, 160 }, { 30, 24, 34 } },
    { "Golden",   { 255, 216, 124 }, { 240, 150, 62 },  { 255, 236, 184 }, { 255, 168, 112 }, { 30, 24, 34 } },
    { "Sky",      { 154, 204, 250 }, { 88, 134, 232 },  { 204, 228, 255 }, { 255, 150, 190 }, { 30, 24, 34 } },
    { "Mint",     { 150, 226, 190 }, { 60, 168, 132 },  { 204, 244, 224 }, { 255, 150, 170 }, { 30, 24, 34 } },
    { "Sparkle",  { 120, 220, 236 }, { 236, 120, 214 }, { 214, 246, 255 }, { 255, 170, 220 }, { 30, 24, 34 } } },
  { { "Classic",  { 247, 239, 231 }, { 212, 196, 194 }, { 255, 150, 182 }, { 255, 92, 150 },  { 30, 24, 34 } },
    { "Ginger",   { 246, 174, 100 }, { 208, 128, 62 },  { 255, 176, 176 }, { 96, 170, 255 },  { 30, 24, 34 } },
    { "Midnight", { 74, 70, 90 },    { 50, 48, 64 },    { 255, 150, 182 }, { 255, 214, 96 },  { 236, 232, 130 } },
    { "Smoke",    { 180, 184, 198 }, { 134, 138, 156 }, { 255, 160, 186 }, { 150, 112, 240 }, { 30, 24, 34 } },
    { "Sparkle",  { 226, 206, 250 }, { 186, 160, 230 }, { 255, 170, 200 }, { 255, 204, 64 },  { 30, 24, 34 } } },
};

// XP needed for level 1, 2, 3 ... 20. About 3 months to level 20 for someone who plays most days (~20 XP a day).
const uint16_t LEVEL_XP[] = { 0, 10, 35, 90, 200, 400, 480, 560, 650, 740, 840, 940, 1050, 1160, 1280, 1400, 1520, 1650, 1780, 1900 };
// What each level brings (shown on level-up and as "Next" on the status card). Levels past 8 arrive in later updates.
const char* REWARD[21] = { "", "", "Flower hat + rug", "Party hat + lamp", "Crown + wall art", "Spinner hat + plant",
                           "Trophy shelf + flip", "A little buddy", "Sparkle colors", "", "", "", "", "", "", "", "", "", "", "", "" };
// The same, short enough for the bottom line of the status card
const char* REWARD_SHORT[21] = { "", "", "Flower + rug", "Party + lamp", "Crown + art", "Spinner + plant",
                                 "Trophy + flip", "A buddy", "Sparkle colors", "", "", "", "", "", "", "", "", "", "", "", "" };
#define LV_RUG 2
#define LV_LAMP 3
#define LV_ART 4
#define LV_PLANT 5
#define LV_SHELF 6
#define LV_FLIP 6
#define LV_BUDDY 7
#define LV_SPARKLE 8
const int LEVEL_N = sizeof(LEVEL_XP) / sizeof(LEVEL_XP[0]);

// ---------- State: world ----------
int scene = SC_DESERT;
int petKind = PK_AXOLOTL;
uint8_t petPal = 0;                // which color combo
Weather weather = W_CLEAR;
bool autoWeather = true, fastClock = true, danceKey = false;
float dayHour = 9.0f;              // 0..24
float dayAmt = 1.0f;               // 0 = night, 1 = full day
float nowS = 0;                    // seconds since boot
Col skyTop = { 60, 140, 235 }, skyBot = { 170, 215, 250 };
Col tintCol = { 120, 130, 145 };
Col snowCol = { 238, 242, 250 };
float tintAmt = 0, cloudAmt = 0, snowAmt = 0, wetAmt = 0;

const int NPART = 48;
Particle parts[NPART];
Cloud clouds[3] = { { 30, 52, 1.0f }, { 130, 38, 1.3f }, { 215, 60, 0.9f } };
// (v0.11.16) World polish, in steps (serial key 6 goes round them, to compare on the glass):
//   0  the world as it was
//   1  grounded: shadows under what stands on the ground, a lit edge and a nearer tone to the ground, a glow round sun and moon
//   2  and depth: a far range behind each scene, small things on the ground, an underside to the clouds
//   3  and life: birds and butterflies by day, fireflies and a shooting star after dark, smoke from the cabin (as built)
// All of it is drawn with the helpers the world already uses, in colors worked out from the ones already there.
#define POLISH_DEFAULT 3
uint8_t polish = POLISH_DEFAULT;
Col groundCol = { 214, 168, 104 };  // the ground's color in the picture being drawn (drawGround sets it)
int16_t groundTop[WORLD];          // and the row where the ground begins in each column, exactly as band() draws it: worked out once
                                   //   a picture, so that the shadows and the ground's own shading need no sines of their own
int8_t nearWave[WORLD]; bool nearWaveSet = false;   // a slow wave along the nearer tone's edge (worked out once)
uint8_t glassEnd[WORLD];           // the last row of each column that the round glass shows (worked out once, with the wave)
int starX[28], starY[28];

Pet pet = { 120, 1, P_IDLE, 120, 0 };
bool petInside = false;            // it has gone indoors (asleep, or sheltering from a storm)
float doorAnim = 0;                // 0 = fully outside, 1 = through the door and out of sight
unsigned long nextBlinkAt = 0, blinkUntil = 0;
unsigned long nextWeatherAt = 0, labelUntil = 0;
unsigned long nextFlashAt = 0, flashUntil = 0;
char labelBuf[48] = "";
int boltX = 120;
unsigned long lastFrame = 0;
bool btnWas = true;
unsigned long btnDownAt = 0;

// ---------- State: network, clock, real weather ----------
#define AP_NAME "Companion-Setup"   // the setup network adds the unit ID: "Companion-Setup-D0C258"
char apName[32] = AP_NAME;          // so that boxes opened side by side each show their own network (v0.11.3)
#define FETCH_EVERY_MS   (20UL * 60UL * 1000UL)   // refresh weather every 20 minutes
#define RETRY_AFTER_MS   (3UL * 60UL * 1000UL)    // try again sooner after a failure
#define FIRST_RETRY_MS   (30UL * 1000UL)          // and much sooner while we have no weather at all
WiFiManager wm;
WiFiManagerParameter pCity("city", "City (leave blank to find it automatically)", "", 40);
WiFiManagerParameter pOwner("owner", "Your name (optional)", "", 16);
WiFiManagerParameter pBday("bday", "Your birthday, month/day like 4/17 (optional)", "", 6);
WiFiManagerParameter pPetName("pname", "Name your creature (optional, up to 12 letters)", "", 12);
WiFiManagerParameter pScene, pPet, pTalk;         // dropdowns and the tick box, built at runtime
char sceneHtml[520], petHtml[420], talkHtml[420];
bool demoMode = true;              // true = fast clock + cycling weather
bool userDemo = false;             // demo was switched on by hand (key 'x'), so don't leave it automatically
bool haveWifi = false;             // WiFi credentials are saved
bool wifiBusy = false;             // radio is on, waiting to connect
unsigned long wifiStartedAt = 0, lastFetchTry = 0, fetchInterval = 0;
bool fetchNow = false, wantPortal = false, paramsChanged = false;
// Internet work runs on its own task so a slow or failed request never freezes the picture
volatile uint8_t netJob = 0;       // 0 idle, 1 running, 2 finished ok, 3 finished without weather
volatile bool wantResolveScene = false, wantTimeAway = false, wantHttpsTest = false;
int netFails = 0;                  // failures in a row; each one waits longer before the next try
int friendFails = 0;               // the same for visits to the relay (see friendRetryDelay)
String city = "", region = "", placeName = "", ownerName = "";
String petName = "";               // the name its owner gave it on the setup page ("" = not named yet)
bool voiceOn = true;               // "Let it talk" on the setup page: its own lines, and lines and tunes written for it through the relay
bool locatedThisBoot = false;      // with no city typed in, look up where we are once per power-up
float lat = 0, lon = 0;
bool haveLoc = false, haveWx = false, timeOK = false;
long utcOffset = 0;
bool zoneOK = false;               // (v0.11.18) it has had a time zone: saved by an earlier run, or come with a weather report in this one
volatile bool wantZoneFirst = false;   // its first ever has just arrived (the internet task says so; the main loop acts on it)
float tempF = 0, windMph = 0, gustMph = 0;
int wxCode = 0;
int sceneSel = 0;                  // 0 = match location, 1..4 = desert, northwest, beach, city
char infoText[48];

// ---------- State: over-the-air updates ----------
char otaVersion[16] = "", otaBin[40] = "", otaMd5[36] = "", otaNotes[48] = "";   // the update on offer
long otaSize = 0;
volatile uint8_t otaState = 0;     // 0 = nothing waiting, 1 = a newer version is waiting to be installed
volatile bool otaCheckNow = false; // key U: ask GitHub at the next internet visit, whatever the schedule
volatile bool otaInstallNow = false;   // key U: install as soon as it is found, without waiting to be left alone
unsigned long otaNextCheckAt = 0, otaNextTryAt = 0;
uint8_t otaFails = 0;              // failed installs of the version on offer
String otaSkip = "";               // a version that would not start on this unit: never try it again
bool newTricks = false;            // it has just been updated; the first tap says so
char startNote[64] = "";           // for the start-up line of the battery log after an update (or a failed one)
bool otaUnconfirmed = false;       // running a freshly installed version that has not proved itself yet
int otaFrames = 0;

// ---------- State: microphone and speaker ----------
float micLevel = 0;
unsigned long loudSince = 0, lastLoud = 0, danceUntil = 0;
unsigned long heardUntil = 0;       // music heard or playing (a song, a hum): no nap until it ends. Its habit's wiggle is not music
I2SClass mic, spk;
bool micOK = false, spkOK = false;
int32_t micBuf[256];
bool soundOn = false;
QueueHandle_t noteQ = nullptr;
volatile unsigned long soundBusyUntil = 0;

// ---------- State: touch, motion, power ----------
TouchState tp = { false, false, false, false, false, 0, 0, 0, 0, 0, 0, 0, 0 };
bool touchOK = false, imuOK = false;
float accPrev[3] = { 0, 0, 0 };    // the last motion sensor reading, in g
unsigned long lastMotionAt = 0;    // when it last felt itself being moved
bool napping = false, napEnded = false, noNaps = false, napTouchWake = false;
unsigned long napStartAt = 0, napEndAt = 0, napDrainedAt = 0, asleepSince = 0;
float napRef[3] = { 0, 0, 1 };     // which way up it was lying when the nap started
uint8_t napOddWakes = 0;           // touch-pin wakes with no touch behind them
uint8_t exioOut = 0xFF;
unsigned long lastTouchAt = 0, lastInfoTapAt = 0;
unsigned long joltAt[3] = { 0, 0, 0 };
unsigned long lastShakeAt = 0, shakeTimes[3] = { 0, 0, 0 };
float vbat = 0;
int batPct = 100;
bool batPresent = false, charging = false, batSeenOk = false;
float lastBatV = 0;                // the previous reading, to spot the jump when USB is plugged in or pulled
unsigned long batSettleUntil = 0, fullSince = 0, nextRunSaveAt = 0, stateSince = 0, chargeStartedAt = 0;
bool chargedLatch = false;         // the charger has finished; the card says "Charged" until the plug is pulled
uint8_t dropCount = 0;             // readings in a row that sit below where a resting battery had been
bool hostWas = false;              // a computer was on the USB port at the last check
uint16_t logTouches = 0;           // touches since the last battery-log line
float runMin = 0;                  // minutes on the battery since it was last unplugged
uint16_t lastRunMin = 0;           // how long the previous stretch on the battery lasted
float vbatHist[4] = { 0, 0, 0, 0 };
unsigned long nextBatAt = 0, nextBatHistAt = 0, lowBatSince = 0;
float blNow = 0;
bool pwrArmed = false;
bool pwrWokeIt = false;            // the press that is down ended a nap: when it is let go it does nothing more
bool everSetUp = false;            // the setup page has been filled in at least once
unsigned long pwrDownAt = 0;
char unitId[8] = "";               // this unit's ID: the last six digits of its chip address
unsigned long wrapAskAt = 0;       // key G was typed once; a second one within 8 seconds does the reset
bool noSaves = false;              // set by the gift-wrap reset so powering off does not save anything back

// ---------- State: care, mood, growth ----------
float needFood = 82, needFun = 82, needLove = 82;
float xpF = 0;                     // experience points (fractional so small acts add up)
int level = 1;
uint8_t hatSel = HAT_NONE;
bool noHat = false;                // the owner picked "No hat": nothing on its head, holidays and birthdays included
int hatPreview = 0;                // serial key H: try on the holiday hats
uint16_t bestScore = 0;
float playXpToday = 0;             // XP earned from playing today (there is a daily allowance)
float playKindXp[PLAY_KINDS + 1];  // and how much of it came from each kind of play
uint8_t playFirsts = 0;            // which kinds of play have had their first-of-the-day bonus
unsigned long playDayStartMs = 0;  // with no clock, a "day" is 24 hours of running
float danceXpS = 0;                // seconds danced since the last dance XP
int lastDayOfYear = -1, greetedDay = -1;
uint32_t bornEpoch = 0, lastSeenEpoch = 0;
bool offlineApplied = false;
Mood mood = M_OKAY;
float pep = 1.0f;                  // personality: how lively this particular unit is
uint64_t persHash = 0;             // personality: a well-mixed number from the chip ID; each trait reads its own bits
int quirk = 0;                     // personality: 0 hops, 1 spins, 2 looks around, 3 wiggles, 4 blows a kiss
Weather favWeatherNow();
unsigned long nextSaveAt = 0, nextBubbleAt = 0, bubbleUntil = 0, nextQuirkAt = 0, quirkUntil = 0;
unsigned long nextChargeSnackAt = 0, nextJoyAt = 0;
Icon bubbleIcon = IC_NONE;

// ---------- State: the house, hide and seek, the buddy, birthdays ----------
float roomX = 105, roomTx = 105;   // where it is in its room (tap the house to go in)
int roomDir = 1;
unsigned long roomNextAt = 0, roomEatUntil = 0, roomShhAt = 0;
bool roomWantsBowl = false;        // a snack is in the bowl and it is on its way
uint8_t hideState = 0;             // hide and seek: 0 = not playing, 1 = hiding
int hideKind = 0;                  // 0 = round the side of its house, 1 = behind the tree (or cactus, palm, lamp), 2 = up from the bottom edge
float hideX = 0, hideY = 0;
unsigned long hideUntil = 0, nextHideAt = 0, notHereAt = 0;
float buddyX = 90, buddyLift = 0;  // level 7: its own little buddy that follows it around
int buddyDir = 1;
unsigned long petTapAt[2] = { 0, 0 };   // the last two taps on the creature, for the secret tap-tap-hold
uint8_t bdayMonth = 0, bdayDay = 0;     // the owner's birthday, from the setup page (0 = not given)
unsigned long nextPartyAt = 0;
bool birthdayToday();
bool gotchaToday(int* years);
bool overHouse(float x, float y);
void enterHouse(unsigned long now);

// ---------- State: friend waves (through the relay) ----------
const char* relayUrl = RELAY_URL;      // where the relay is (empty = friends off)
struct Friend { char id[8]; uint8_t pet, pal; char name[17]; char pname[13];   // name: its owner's; pname: its own
                // Its house card (v0.11.20), from the relay's "c" line: card = 1 once one has come. Without one its house cannot be visited.
                uint8_t card, scene, lv, hat; uint16_t best;
                uint8_t games; };                      // (v0.11.22) 1: it can play tic-tac-toe (the sixth number on its "c" line)
struct WaveMsg { char who[8]; uint8_t kind; uint32_t age; char tune[200]; char react[46]; bool again; };   // kind: see MsgKind; age: seconds since sent;
                                                                                              // tune: a song's "title|hz:ms,..."; react: what it says about it
#define MAX_FRIENDS 12
#define MAX_INBOX   6
#define MAX_OUTBOX  5
Friend friends[MAX_FRIENDS];       // the rest of the group, as the relay last told it
int friendN = 0, friendSel = 0;
WaveMsg inbox[MAX_INBOX];          // waves that came in and have not been shown yet
int inboxN = 0;
WaveMsg outbox[MAX_OUTBOX];        // waves waiting to go out (the main loop leaves these alone while a request runs)
volatile int outboxN = 0;          // (the internet task reads it at the start of a request; the main loop only adds past that point)
char friendKey[24] = "";           // this unit's own secret for the relay, made up once and kept
unsigned long friendNextAt = 0, friendNoteUntil = 0, nextWaveShowAt = 0;
char friendNote[32] = "";
bool relayRefusedLogged = false;
// Handed over by the internet task; read by the main loop in applyNetResults
Friend netFriends[MAX_FRIENDS];
WaveMsg netInbox[MAX_INBOX];
volatile int netFriendN = -1, netInboxN = 0, netOutSent = 0, relayStatus = 0;
volatile bool wantFriendResults = false, netFriendsOnly = false;
char relayWhy[40] = "";
float waveT = -1;                  // 0..1 while a wave flies in, -1 = none

// ---------- State: its voice (lines and tunes written by Claude, through the relay) ----------
// Nothing here runs unless the relay sends lines, which it does only for units switched on there.
#define TALK_LINES 4
char talkIdle[TALK_LINES][46], talkTap[TALK_LINES][46];   // things to say now and then, and when tapped
int talkIdleN = 0, talkTapN = 0;
char humTune[200] = "";            // a tune to hum: "title|hz:ms,hz:ms,..."
char sayText[48] = "";             // what is in its speech bubble right now
unsigned long sayUntil = 0, nextSayAt = 0, nextHumAt = 0, saidAt = 0;
bool saySticky = false;            // said on its own: stays up until a tap (or a need, or sleep)
int sayBox[4] = { 0, 0, 0, 0 };    // where the bubble was drawn: x0, y0, x1, y1
#define SAY_STICKY_MS (30UL * 60000UL)   // even so, gone after half an hour
#define SAY_SHRINK_MS 45000UL             // after this long a line said on its own shrinks to a small "..." (tap it to read the line again)
struct TalkReact { char who[8]; uint8_t kind; char text[46]; };
char netIdle[TALK_LINES][46], netTap[TALK_LINES][46], netHum[200];   // handed over by the internet task
TalkReact netReact[MAX_INBOX];
volatile int netIdleN = 0, netTapN = 0, netReactN = 0;
void say(const char* text, unsigned long ms);
void unsay();
void sfxDance();
unsigned long playTune(const char* data, char* title, size_t titleN);
bool popLine(char lines[][46], int& n, char* out, size_t outN);
WaveMsg waveNow;
bool friendsOn();
void friendsTap(float x, float y, unsigned long now);
void drawFriends(unsigned long now);
void waveTick(float dt, unsigned long now);
void drawWavePlane();
void friendResults(unsigned long now);
void drawThread(unsigned long now);
void drawSend(unsigned long now);
void threadTap(float x, float y, unsigned long now);
void sendTap(float x, float y, unsigned long now);
void threadScrollBy(int lines);
void drawBadge();
bool badgeTap(float x, float y, unsigned long now);
void drawBouquet(float x, float y);
void msgLoad();
int unreadCount(const char* who);
// (v0.11.1) the diary, "what just happened", its own lines, and hints: defined with its voice, further down
void happened(uint8_t kind, int a = 0, const char* who = nullptr);
bool ownLine(uint8_t mode, char* out, size_t outN);   // mode: OWN_IDLE, OWN_TAP, OWN_REMARK or OWN_THE_DAY
uint32_t ownRand(uint32_t n);
void diarySave(bool force);
void diaryClockSet();
void hintDid(uint8_t h);
void friendTrySoon(unsigned long now, bool someoneIsHere);
extern bool travelNap;
extern unsigned long friendAskAt, friendTriedAt;
extern unsigned long flowersUntil;

// ---------- State: reactions and toys ----------
Fx fx[28];
Treat treat = { false, false, false, 0, 0, 0, 0 };
Ball ball = { false, 0, 0, 0, 0, 0 };
float petLift = 0;                 // how far off the ground it is (hops, jumps)
float hopT = -1;                   // 0..1 through a hop, -1 = not hopping
float hopHeight = 10;
unsigned long eatUntil = 0, dizzyUntil = 0, grumpyUntil = 0, awakeUntil = 0, gotoUntil = 0;
unsigned long spinUntil = 0, trickBusyUntil = 0;
float gotoX = 120;
unsigned long pokeAt[5] = { 0, 0, 0, 0, 0 };
UiMode ui = UI_WORLD;
int menuPage = 0;                  // the menu: 0 the four tiles, 1 the settings behind the cog
unsigned long uiUntil = 0;

// ---------- State: the hop game ----------
bool gameOn = false;
int gameScore = 0, gameLives = 3;
float gameSpeed = 80, jumpV = 0;
Obstacle obst[3] = { { false, false, 0 }, { false, false, 0 }, { false, false, 0 } };
unsigned long nextObstAt = 0, gameOverAt = 0, hurtUntil = 0;

// ---------- Color helpers ----------
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline float clamp01(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float smooth(float a, float b, float v) {
  float t = clamp01((v - a) / (b - a));
  return t * t * (3 - 2 * t);
}
static inline Col blend(Col a, Col b, float t) {
  return { lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t) };
}
static inline uint16_t c565(Col c) {
  return canvas.color565((uint8_t)(clamp01(c.r / 255.0f) * 255),
                         (uint8_t)(clamp01(c.g / 255.0f) * 255),
                         (uint8_t)(clamp01(c.b / 255.0f) * 255));
}
// Dim a daytime color for night (blue channel survives longest)
static inline Col lit(Col c, float d) {
  return { c.r * (0.28f + 0.72f * d), c.g * (0.34f + 0.66f * d), c.b * (0.50f + 0.50f * d) };
}
static inline Col lite(Col c) { return lit(c, dayAmt); }                       // scenery in the current light
static inline Col snowy(Col c, float k) { return blend(c, snowCol, snowAmt * k); }
static inline Col skyAt(float y) { return blend(skyTop, skyBot, clamp01(y / 190.0f)); }

// ---------- Round-screen layout rules ----------
// The glass is a circle, so a screen is laid out against the circle and not against a square:
//   - nothing meant to be seen or tapped lies outside 90% of the radius (the curve and the rim of the case take the rest),
//   - no text lies outside 83%,
//   - a row is as wide as the circle is at that row's height: wide in the middle, narrow at the top and bottom,
//   - anything meant to be tapped is at least 44 canvas pixels (6.8 mm on the glass) on its short side.
// A screen says what can be tapped by listing "targets" while it draws, and a tap is matched against that same list,
// so what is drawn and what answers a finger cannot drift apart. The desktop rig reads the list and the text of
// every frame and fails when either breaks a rule (roundFaults() in test/tests.cpp).
#define ROUND_MID      119.5f     // the middle of the 240x240 canvas, in pixel centres
#define ROUND_R        120.0f     // the edge of the glass
#define SAFE_CONTENT   0.90f      // of the radius: what is seen or tapped
#define SAFE_TEXT      0.83f      // of the radius: text
#define TARGET_MIN     44         // canvas pixels, the short side of anything tapped
#define TARGET_GAP     4          // a tap this close to a target still counts as on it (when it is the nearest)
#define TARGET_LOW     24         // (v0.11.17) and one this far straight below a target, on nothing else, is that target's too
#define TARGET_MAX     16

// Half the width of the circle at canvas row y, at this share of the radius (0 where the row misses it)
float roundHalfAt(float y, float frac) {
  float r = ROUND_R * frac, d = y - ROUND_MID;
  return fabsf(d) >= r ? 0 : sqrtf(r * r - d * d);
}
// The widest row of height h with its top at y that stays inside this share of the radius: its left edge and
// its width, both in whole pixels. False when no row of that height fits there.
bool roundRow(int y, int h, float frac, int& x, int& w) {
  float a = roundHalfAt((float)y, frac), b = roundHalfAt((float)(y + h - 1), frac);
  float half = a < b ? a : b;
  int left = (int)ceilf(ROUND_MID - half), right = (int)floorf(ROUND_MID + half);
  x = left; w = right - left + 1;
  return half > 0 && w > 0;
}
// Is the whole box (its four corner pixels) inside this share of the radius?
bool roundHolds(int x, int y, int w, int h, float frac) {
  if (w <= 0 || h <= 0) return false;
  float r = ROUND_R * frac, r2 = r * r;
  float xs[2] = { x - ROUND_MID, x + w - 1 - ROUND_MID }, ys[2] = { y - ROUND_MID, y + h - 1 - ROUND_MID };
  for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) if (xs[i] * xs[i] + ys[j] * ys[j] > r2) return false;
  return true;
}

// What can be tapped on the screen being shown. A screen empties the list and fills it again each time it draws.
Target targets[TARGET_MAX];
uint8_t targetN = 0;
void targetsClear() { targetN = 0; }
void targetAdd(uint8_t id, int x, int y, int w, int h) {
  if (targetN >= TARGET_MAX) return;
  targets[targetN++] = { (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h, id };
}
// Which target a tap at x, y is on: its id, or -1 for none. A tap just beside a target (within TARGET_GAP)
// goes to the nearest one, since a fingertip is not a point.
// (v0.11.17) Nor is a thumb where it seems to be. Reaching for a button, its pad lands lower than the tip aimed,
// and at the lowest buttons it covers the rim: a board read three taps of four at the gear 23 to 33 rows under the
// gear's middle, past the 4 rows above. So a tap that is on nothing, but straight below a target (within its width
// and the gap beside it) and no more than TARGET_LOW rows under it, is that target's; of two, the nearer above.
// A tap that is on a target, or within the gap of one, is never moved.
int targetAt(float x, float y) {
  int best = -1; float bestD = TARGET_GAP + 0.01f;
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    float dx = x < t.x ? t.x - x : (x > t.x + t.w - 1 ? x - (t.x + t.w - 1) : 0);
    float dy = y < t.y ? t.y - y : (y > t.y + t.h - 1 ? y - (t.y + t.h - 1) : 0);
    float d = dx > dy ? dx : dy;
    if (d < bestD) { bestD = d; best = t.id; }
  }
  if (best >= 0) return best;
  bestD = TARGET_LOW + 0.01f;
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    if (x < t.x - TARGET_GAP || x > t.x + t.w - 1 + TARGET_GAP) continue;
    float under = y - (t.y + t.h - 1);
    if (under > 0 && under < bestD) { bestD = under; best = t.id; }
  }
  return best;
}
static inline int ri(float v) { return (int)lroundf(v); }
static inline int atLeast1(float v) { int i = (int)lroundf(v); return i < 1 ? 1 : i; }

// ---------- Drawing helpers (same names as the World Lab) ----------
// Anything drawn between scaleOn() and scaleOff() is enlarged around one fixed point. The creature
// (around its feet) and its home (around its doorstep) use this, so they can be bigger than the
// art was first drawn without redrawing any of it.
bool xfOn = false;
float xfS = 1, xfX = 0, xfY = 0;
static inline void scaleOn(float x, float y, float s) { xfOn = true; xfX = x; xfY = y; xfS = s; }
static inline void scaleOff() { xfOn = false; }
static inline float wX(float x) { return xfOn ? xfX + (x - xfX) * xfS : x; }
static inline float wY(float y) { return xfOn ? xfY + (y - xfY) * xfS : y; }
static inline float wS(float v) { return xfOn ? v * xfS : v; }
// (v0.11.13) The bench's stopwatch, part one: where the time of one picture goes. The loop puts down a mark after
// each piece of its work, and the time since the mark before goes to that piece. Serial key P prints the averages
// (the rest of the stopwatch is further down, after the cards). Nothing else reads any of this.
enum PacePart { PP_NET, PP_MIC, PP_TOUCH, PP_SENSE, PP_RULES, PP_SCENE, PP_ACTORS, PP_FRONT, PP_CARDS, PP_DIM, PP_SAME, PP_STRETCH, PP_SEND, PP_AFTER, PP_COUNT };
uint32_t paceLap[PP_COUNT];            // this picture's pieces so far, in microseconds
uint32_t paceLast = 0;                 // when the last mark was put down (the microsecond clock starts over every 71.6 minutes)
uint32_t paceDimUs = 0;                // of this picture's card time, how much went on dimming the world behind
bool paceUnsent = false;               // this picture was not sent: it was the same as the last
uint16_t paceRows = 0;                 // screen rows sent in this picture
static inline void paceMark(int part) {
  uint32_t t = (uint32_t)micros();
  paceLap[part] += t - paceLast;       // (in 32 bits throughout, so it is right across the clock's start-over too)
  paceLast = t;
}

// (v0.11.12) A card on its way in or out is drawn shifted down by slideY whole pixels. It is zero at every other
// time. It is added after rounding, so everything on the card moves by exactly the same amount.
int slideY = 0;
static inline int rY(float y) { return ri(wY(y)) + slideY; }
// (v0.11.14) Under a card that covers the whole glass (Character, Friends, the mail, the things to send, at rest)
// the world is still worked out in every picture: its clouds drift, its rain falls, whatever its drawing keeps
// track of goes on. But none of it is painted: while drawOff is set, every drawing helper returns at once. The
// card paints every dot of the canvas afterwards, so the picture is the same, dot for dot.
bool drawOff = false;
bool hideOn = true;

static inline void fRect(float x, float y, float w, float h, Col c) {
  if (drawOff) return;
  if (w < 0) { x += w; w = -w; }
  if (!xfOn) { canvas.fillRect(ri(x), ri(y) + slideY, atLeast1(w), atLeast1(h), c565(c)); return; }
  int x0 = ri(wX(x)), y0 = rY(y), x1 = ri(wX(x + w)), y1 = rY(y + h);   // edges, so neighbors still meet
  canvas.fillRect(x0, y0, x1 > x0 ? x1 - x0 : 1, y1 > y0 ? y1 - y0 : 1, c565(c));
}
static inline void fCirc(float x, float y, float r, Col c) { if (drawOff) return; canvas.fillCircle(ri(wX(x)), rY(y), atLeast1(wS(r)), c565(c)); }
static inline void oCirc(float x, float y, float r, Col c) { if (drawOff) return; canvas.drawCircle(ri(wX(x)), rY(y), atLeast1(wS(r)), c565(c)); }
static inline void fEll(float x, float y, float rx, float ry, Col c) { if (drawOff) return; canvas.fillEllipse(ri(wX(x)), rY(y), atLeast1(wS(rx)), atLeast1(wS(ry)), c565(c)); }
static inline void fRR(float x, float y, float w, float h, float r, Col c) {
  if (drawOff) return;
  if (!xfOn) { canvas.fillRoundRect(ri(x), ri(y) + slideY, atLeast1(w), atLeast1(h), atLeast1(r), c565(c)); return; }
  int x0 = ri(wX(x)), y0 = rY(y), x1 = ri(wX(x + w)), y1 = rY(y + h);
  int rw = x1 > x0 ? x1 - x0 : 1, rh = y1 > y0 ? y1 - y0 : 1, rr = atLeast1(wS(r));
  if (rr > rw / 2) rr = rw / 2;
  if (rr > rh / 2) rr = rh / 2;
  canvas.fillRoundRect(x0, y0, rw, rh, rr, c565(c));
}
static inline void fTri(float x1, float y1, float x2, float y2, float x3, float y3, Col c) {
  if (drawOff) return;
  canvas.fillTriangle(ri(wX(x1)), rY(y1), ri(wX(x2)), rY(y2), ri(wX(x3)), rY(y3), c565(c));
}
static inline void fArc(float x, float y, float r0, float r1, float a0, float a1, Col c) {
  if (drawOff) return;
  canvas.fillArc(ri(wX(x)), rY(y), ri(wS(r0)), ri(wS(r1)), a0, a1, c565(c));
}
static inline void dot(float x, float y, Col c) { fRect(ri(x), ri(y), 1, 1, c); }             // one art pixel
static inline void ln(float x1, float y1, float x2, float y2, Col c) {
  if (drawOff) return;
  uint16_t k = c565(c);
  int ax = ri(wX(x1)), ay = rY(y1), bx = ri(wX(x2)), by = rY(y2);
  canvas.drawLine(ax, ay, bx, by, k);
  if (xfOn && xfS >= 1.3f) canvas.drawLine(ax, ay + 1, bx, by + 1, k);                        // keep thin lines visible when enlarged
}
static inline void lnThick(float x1, float y1, float x2, float y2, Col c) {
  if (drawOff) return;
  uint16_t k = c565(c);
  int ax = ri(wX(x1)), ay = rY(y1), bx = ri(wX(x2)), by = rY(y2);
  int extra = xfOn ? ri(xfS) : 1;
  canvas.drawLine(ax, ay, bx, by, k);
  for (int o = 1; o <= extra; o++) {
    canvas.drawLine(ax + o, ay, bx + o, by, k);
    canvas.drawLine(ax, ay + o, bx, by + o, k);
  }
}
// Fill everything below a curve y = fn(x)
void band(CurveFn fn, Col c) {
  if (drawOff) return;
  uint16_t k = c565(c);
  for (int x = 0; x < WORLD; x++) {
    int y = (int)fn(x);
    if (y < 0) y = 0;
    if (y < WORLD) canvas.drawFastVLine(x, y, WORLD - y, k);
  }
}
static inline float hash3(int a, int b, int c) {
  uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2147483647u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777215.0f;
}
// See-through paint, straight into the canvas memory (pixels are stored high byte first).
// amount is 0..255. Used for fog and for dimming the world behind a menu.
static inline void blendPx(int x, int y, int r, int g, int b, int amount) {
  if (drawOff || x < 0 || y < 0 || x >= WORLD || y >= WORLD || !cbuf) return;
  uint16_t* p = cbuf + y * WORLD + x;
  uint16_t v = (uint16_t)((*p >> 8) | (*p << 8));
  int pr = (v >> 11) << 3, pg = ((v >> 5) & 63) << 2, pb = (v & 31) << 3;
  pr += ((r - pr) * amount) >> 8;
  pg += ((g - pg) * amount) >> 8;
  pb += ((b - pb) * amount) >> 8;
  v = (uint16_t)(((pr >> 3) << 11) | ((pg >> 2) << 5) | (pb >> 3));
  *p = (uint16_t)((v >> 8) | (v << 8));
}
// (v0.11.13: blendPx toward 10, 12, 28 for every dot, as before, but worked out once per shade instead of once per
// dot. A dot's red, green and blue darken independently of each other, so three short tables of 32, 64 and 32
// answers serve all 57,600 dots. The tables hold their answers the way the canvas keeps a dot: high byte first.)
void dimWorld(int amount) {
  amount = amount * (WORLD - slideY) / WORLD;            // (v0.11.12) lighter while the card it is behind is still on its way
  if (amount <= 0 || !cbuf) return;
  uint32_t t0 = (uint32_t)micros();
  uint16_t rT[32], gT[64], bT[32];
  for (int i = 0; i < 64; i++) {
    int pg = i << 2; pg += ((12 - pg) * amount) >> 8;
    uint16_t v = (uint16_t)((pg >> 2) << 5);
    gT[i] = (uint16_t)((v >> 8) | (v << 8));
    if (i >= 32) continue;
    int pr = i << 3; pr += ((10 - pr) * amount) >> 8;
    int pb = i << 3; pb += ((28 - pb) * amount) >> 8;
    v = (uint16_t)((pr >> 3) << 11); rT[i] = (uint16_t)((v >> 8) | (v << 8));
    v = (uint16_t)(pb >> 3);         bT[i] = (uint16_t)((v >> 8) | (v << 8));
  }
  uint16_t* end = cbuf + WORLD * WORLD;
  for (uint16_t* p = cbuf; p < end; p++) {
    uint16_t s = *p;                                     // as kept: the low eight bits are RRRRRGGG, the high eight GGGBBBBB
    *p = (uint16_t)(rT[(s >> 3) & 31] | gT[((s & 7) << 3) | (s >> 13)] | bT[(s >> 8) & 31]);
  }
  paceDimUs += (uint32_t)micros() - t0;                  // (timed by itself for the bench's stopwatch)
}
void drawHeart(float x, float y, float s, Col c) {
  fCirc(x - s * 0.5f, y - s * 0.25f, s * 0.6f, c);
  fCirc(x + s * 0.5f, y - s * 0.25f, s * 0.6f, c);
  fTri(x - s * 1.05f, y, x + s * 1.05f, y, x, y + s * 1.2f, c);
}
void drawStar(float x, float y, float s, Col c) {
  fRect(x - s, y - 0.5f, s * 2 + 1, 1, c);
  fRect(x - 0.5f, y - s, 1, s * 2 + 1, c);
  dot(ri(x) - 1, ri(y) - 1, c); dot(ri(x) + 1, ri(y) - 1, c);
  dot(ri(x) - 1, ri(y) + 1, c); dot(ri(x) + 1, ri(y) + 1, c);
}
void drawCookie(float x, float y, float r) {
  fCirc(x, y, r, { 196, 138, 78 });
  dot(x - r * 0.4f, y - r * 0.3f, { 90, 52, 30 });
  dot(x + r * 0.4f, y, { 90, 52, 30 });
  dot(x - r * 0.1f, y + r * 0.5f, { 90, 52, 30 });
}
void drawNote(float x, float y, Col c) {
  fCirc(x, y, 2, c);
  fRect(x + 1, y - 7, 1, 7, c);
  fRect(x + 1, y - 7, 4, 2, c);
}

// ---------- Scene geometry ----------
float groundY(float x) {
  switch (scene) {
    case SC_NORTHWEST: return 176 + 4 * sinf(x * 0.028f + 0.6f) + 2 * sinf(x * 0.07f);
    case SC_BEACH:     return 186 + 3 * sinf(x * 0.022f + 0.5f) - x * 0.02f;
    case SC_CITY:      return 180;
    default:           return 172 + 7 * sinf(x * 0.030f) + 3 * sinf(x * 0.075f + 1.0f);
  }
}
static float groundFn(int x) { return groundY((float)x); }
float houseX() { return scene == SC_CITY ? 180 : 178; }
float doorX() { return houseX(); }            // where it goes in: every home has its door in the middle
// The door and roof of the home in this scene. Keep in step with the house art in sceneProps().
HomeSpot homeSpot() {
  float H = houseX(), hy = groundY(H);
  switch (scene) {
    case SC_NORTHWEST: return { H, hy + 2, HOME_SCALE, H - 5, hy - 11, 9, 14, H + 10, hy - 34 };          // cabin: Zzz from the chimney
    case SC_BEACH:     return { H, hy + 2, HOME_SCALE, H - 4, hy - 21, 9, 13, H, hy - 41 };               // hut on stilts
    case SC_CITY:      return { H, 180, HOME_SCALE * 0.9f, H - 6, 160, 12, 20, H, 128 };                  // brownstone
    default:           return { H, hy + 2, HOME_SCALE, H - 6, hy - 11, 11, 16, H - 1, hy - 37 };          // adobe house
  }
}
bool asleepInside() { return petInside && doorAnim >= 1.0f && pet.mode == P_SLEEP; }
// A window of its home: daylight on the glass by day, lamplight by night, and dark once it has gone to bed
Col windowGlow(Col dayGlass) {
  if (asleepInside()) return lite({ 46, 54, 86 });
  return blend(lite(dayGlass), { 255, 214, 110 }, 1.0f - dayAmt);
}
float roamMin() { return scene == SC_BEACH ? 70 : (scene == SC_CITY ? 72 : (scene == SC_NORTHWEST ? 50 : 45)); }
float roamMax() { return scene == SC_CITY ? 198 : 196; }

static float desertHillFn(int x) { return 150 - 18 * sinf(x * 0.020f + 0.5f) - 8 * sinf(x * 0.050f + 2.0f); }
static float treeLineFn(int x)   { int s = x % 12; return 152 - 6 * sinf(x * 0.025f + 1.0f) - (s < 6 ? s : 12 - s) * 1.8f; }
static float riverFn(int x)      { return 206 + 4 * sinf(x * 0.03f + 1.0f); }

// ---------- (v0.11.16) World polish: the pieces ----------
// How dark a shadow lies on the ground just now: strongest under a clear midday sun, faint by moonlight
static inline Col shadowCol() {
  float k = 0.09f + 0.17f * dayAmt * (1.0f - 0.7f * cloudAmt);
  return blend(groundCol, snowAmt > 0.5f ? Col{ 70, 90, 150 } : Col{ 24, 16, 36 }, k);
}
// Which way shadows lean: away from the sun, or from the moon, by a few pixels
static inline float shadowLean() {
  float p = (dayHour >= 6.0f && dayHour <= 18.0f) ? (dayHour - 6.0f) / 12.0f : (dayHour > 18.0f ? dayHour - 18.0f : dayHour + 6.0f) / 12.0f;
  return cosf(p * PI);
}
// A shadow on the ground under something that stands at x: w and h are half its width and half its height. It
// lies on the ground whatever the slope: column by column it follows the ground line and never shows above it.
// drop is how far below the ground line its middle lies (a home is drawn standing a little way into the ground).
void groundShadow(float x, float w, float h, float drop = 2) {
  if (polish < 1 || w < 1) return;
  Col c = shadowCol();
  float cx = x + shadowLean() * w * 0.3f;
  for (int px = (int)floorf(cx - w); px <= (int)ceilf(cx + w); px++) {
    if (px < 0 || px >= WORLD) continue;
    float u = (px + 0.5f - cx) / w;
    if (u <= -1 || u >= 1) continue;
    int edge = scene == SC_CITY ? 180 : groundTop[px];
    float half = h * sqrtf(1 - u * u);
    int top = ri(edge + drop - half), bottom = ri(edge + drop + half);
    if (top < edge) top = edge;
    if (bottom > top) fRect(px, top, 1, bottom - top, c);
  }
}
// The ground line of the picture being drawn, column by column (drawGround calls this before anything is laid on it)
void groundLine() {
  for (int x = 0; x < WORLD; x++) { int y = (int)groundY((float)x); groundTop[x] = (int16_t)(y < 0 ? 0 : y); }
  if (!nearWaveSet) {
    nearWaveSet = true;
    for (int x = 0; x < WORLD; x++) {
      nearWave[x] = (int8_t)lroundf(3 * sinf(x * 0.045f + 1.3f));
      float dx = x + 0.5f - WORLD / 2.0f, r = WORLD / 2.0f;
      int end = (int)ceilf(WORLD / 2.0f + sqrtf(fmaxf(0.0f, r * r - dx * dx))) + 1;      // (a row to spare, for the stretch)
      glassEnd[x] = (uint8_t)(end > WORLD - 1 ? WORLD - 1 : end);
    }
  }
}
// A strip two or more rows deep along the ground line, drawn in runs of columns that share a row
static void alongGround(int below, int deep, Col c) {
  for (int x = 0; x < WORLD; ) {
    int y = groundTop[x], x1 = x + 1;
    while (x1 < WORLD && groundTop[x1] == y) x1++;
    fRect(x, y + below, x1 - x, deep, c);
    x = x1;
  }
}
// The ground itself: a shade deeper toward the viewer, and a lit edge where it meets what lies behind it
void groundDepth() {
  if (scene != SC_CITY) {
    Col nearer = blend(groundCol, { 30, 20, 40 }, 0.075f);
    for (int x = 0; x < WORLD; x++) {                    // (only as far down as the round glass shows: the corners are never seen)
      int y = groundTop[x] + 21 + nearWave[x];
      if (y <= glassEnd[x]) fRect(x, y, 1, glassEnd[x] + 1 - y, nearer);
    }
  }
  if (scene != SC_CITY && scene != SC_BEACH) alongGround(0, 2, blend(groundCol, C_WHITE, 0.10f + 0.10f * dayAmt));
}
// Small things on the ground. Each is at least two canvas pixels across: the picture is stretched for the glass,
// and a single pixel comes out one dot wide in some places and two in others.
void groundDetails() {
  if (snowAmt > 0.55f) return;                           // under the snow
  Col dark = blend(groundCol, { 30, 20, 40 }, 0.22f), light = blend(groundCol, C_WHITE, 0.08f + 0.16f * dayAmt);   // (quieter by night)
  switch (scene) {
    case SC_DESERT: {
      for (int i = 0; i < 10; i++) {                     // pebbles
        float x = 16 + hash3(i, 1, 7) * 208, y = groundY(x) + 7 + hash3(i, 2, 7) * 46;
        fRect(x, y, 2 + (i % 2), 2, dark);
      }
      for (int i = 0; i < 5; i++) {                      // the wind's lines in the sand
        float x = 26 + hash3(i, 3, 7) * 160, y = groundY(x) + 12 + hash3(i, 4, 7) * 40;
        fRect(x, y, 12 + (i % 3) * 6, 2, light);
      }
      for (int i = 0; i < 3; i++) {                      // dry tufts
        float x = 34 + hash3(i, 5, 7) * 176, y = groundY(x) + 6 + hash3(i, 6, 7) * 26;
        Col tuft = blend(groundCol, lite({ 120, 132, 70 }), 0.7f);
        fTri(x - 3, y, x - 2, y - 5, x, y, tuft); fTri(x - 1, y, x + 1, y - 7, x + 2, y, tuft); fTri(x + 1, y, x + 4, y - 4, x + 3, y, tuft);
      }
      break;
    }
    case SC_NORTHWEST: {
      Col blade = blend(groundCol, lite({ 40, 104, 60 }), 0.75f);
      for (int i = 0; i < 12; i++) {                     // grass
        float x = 12 + hash3(i, 1, 9) * 216, y = groundY(x) + 6 + hash3(i, 2, 9) * 20;
        fTri(x - 2, y, x - 1, y - 4, x, y, blade); fTri(x, y, x + 2, y - 5, x + 3, y, blade);
      }
      const Col petals[3] = { { 250, 246, 236 }, { 255, 214, 96 }, { 244, 150, 190 } };
      for (int i = 0; i < 6; i++) {                      // flowers
        float x = 20 + hash3(i, 3, 9) * 200, y = groundY(x) + 8 + hash3(i, 4, 9) * 16;
        fRect(x, y, 2, 2, lite(petals[i % 3]));
      }
      break;
    }
    case SC_BEACH: {
      alongGround(1, 4, blend(groundCol, lite({ 150, 120, 84 }), 0.35f));   // wet sand by the water
      for (int i = 0; i < 5; i++) {                      // lines the water left
        float x = 40 + hash3(i, 1, 11) * 150, y = groundY(x) + 14 + hash3(i, 2, 11) * 30;
        fRect(x, y, 12 + (i % 3) * 5, 2, light);
      }
      const Col shells[2] = { { 255, 236, 226 }, { 244, 170, 150 } };
      for (int i = 0; i < 5; i++) {                      // shells
        float x = 30 + hash3(i, 3, 11) * 180, y = groundY(x) + 10 + hash3(i, 4, 11) * 32;
        fRect(x, y, 3, 2, lite(shells[i % 2])); fRect(x + 1, y - 1, 1, 1, lite(shells[i % 2]));
      }
      break;
    }
    case SC_CITY: {
      Col seam = blend(groundCol, { 30, 20, 40 }, 0.16f);
      for (int x = 14; x < WORLD; x += 30) fRect(x, 183, 2, 13, seam);   // the pavement's slabs
      break;
    }
  }
}
// A little life in the sky and near the ground (polish 3). All of it is worked out from the time alone: nothing
// is kept from one picture to the next and no random number is drawn, so the rest of the world goes on exactly
// as it would without it.
static inline bool calmAir() { return weather == W_CLEAR || weather == W_CLOUDY || weather == W_HOT || weather == W_COLD; }
void drawShootingStar() {                                // on a clear night, one every minute and a half or so
  if (polish < 3 || dayAmt > 0.15f || cloudAmt > 0.3f) return;
  const float every = 83.0f, lasts = 0.9f;
  int n = (int)(nowS / every); float t = nowS - n * every;
  if (t > lasts) return;
  float k = t / lasts, x = 46 + hash3(n, 3, 21) * 120 + k * 48, y = 22 + hash3(n, 4, 21) * 30 + k * 22;
  Col c = blend(skyAt(y), { 255, 255, 236 }, 1.0f - 0.6f * k);
  float tail = 14 * (1.0f - 0.4f * k);
  lnThick(x - tail, y - tail * 0.46f, x, y, c);
}
void drawSkyLife() {
  if (polish < 3) return;
  if (calmAir() && dayAmt > 0.6f) {                      // birds: by day, three of them cross every three quarters of a minute
    const float every = 46.0f;
    int n = (int)(nowS / every); float t = nowS - n * every;
    if (t < 15.0f) {
      int dir = hash3(n, 1, 21) < 0.5f ? 1 : -1;
      float y0 = 44 + hash3(n, 2, 21) * 36;
      Col c = blend(skyAt(y0), { 30, 34, 52 }, 0.8f);
      for (int i = 0; i < 3; i++) {
        float x = (dir > 0 ? -18 + t * 19 : 258 - t * 19) - dir * i * 10, y = y0 + (i == 1 ? -5 : (i == 2 ? 5 : 0)) + sinf(t * 1.1f + i) * 3;
        float flap = sinf(nowS * 10 + i * 1.3f) * 2.5f;
        for (int th = 0; th < 2; th++) { ln(x - 4, y - flap + th, x, y + th, c); ln(x, y + th, x + 4, y - flap + th, c); }   // two pixels thick: one can be lost in the stretch
      }
    }
  }
  if (scene == SC_CITY && dayAmt < 0.3f && cloudAmt < 0.6f) {   // over the city by night, an aeroplane's light
    const float every = 67.0f;
    int n = (int)(nowS / every); float t = nowS - n * every;
    if (t < 22.0f) {
      float x = hash3(n, 5, 21) < 0.5f ? -8 + t * 12 : 248 - t * 12, y = 26 + hash3(n, 6, 21) * 26;
      bool red = fmodf(nowS, 1.2f) < 0.6f;
      fRect(x, y, 2, 2, red ? Col{ 255, 90, 90 } : Col{ 236, 240, 250 });
    }
  }
}
void drawGroundLife() {
  if (polish < 3) return;
  bool wild = scene == SC_NORTHWEST || scene == SC_DESERT;
  if (wild && dayAmt < 0.45f && calmAir()) {             // fireflies after sundown
    for (int i = 0; i < 6; i++) {
      float glow = sinf(nowS * (0.9f + i * 0.13f) + i * 2.1f);
      if (glow < 0.25f) continue;
      float x = 24 + hash3(i, 5, 22) * 192 + sinf(nowS * 0.4f + i) * 9;
      float y = groundY(x) - 6 - hash3(i, 6, 22) * 34 + cosf(nowS * 0.55f + i * 1.7f) * 5;
      fRect(x, y, 2, 2, blend({ 96, 130, 60 }, { 226, 255, 140 }, (glow - 0.25f) / 0.75f));
    }
  }
  if (scene != SC_CITY && dayAmt > 0.6f && calmAir() && weather != W_COLD && snowAmt < 0.3f) {   // a butterfly or two by day
    const Col wings[2] = { { 255, 226, 110 }, { 250, 250, 244 } };
    for (int i = 0; i < 2; i++) {
      float x = 52 + i * 52 + sinf(nowS * 0.23f + i * 2.4f) * 30 + sinf(nowS * 1.7f + i) * 4;   // (they keep to the open ground, clear of the house)
      float y = groundY(x) - 16 - i * 9 + sinf(nowS * 0.9f + i * 1.9f) * 7;
      float w = 1.0f + 2.0f * fabsf(sinf(nowS * 11 + i * 2));
      fRect(x - w, y, w, 3, wings[i]); fRect(x + 1, y, w, 3, wings[i]); fRect(x, y, 1, 3, { 60, 50, 60 });
    }
  }
  if (scene == SC_NORTHWEST && !(petInside && pet.mode == P_SLEEP) && (weather == W_COLD || weather == W_SNOW || petInside)) {   // the cabin's fire is lit
    HomeSpot h = homeSpot();
    float cx = h.ax + (h.topX - h.ax) * h.s + 0.5f * h.s, top = h.ay + (h.topY - h.ay) * h.s;
    for (int i = 0; i < 3; i++) {
      float ph = fmodf(nowS * 0.32f + i / 3.0f, 1.0f);
      float y = top - 3 - ph * 24, x = cx + sinf(ph * 4.2f + i * 2) * 2.5f + ph * (weather == W_WIND ? 14 : 5);
      fCirc(x, y, 2.0f + ph * 3.0f, blend(skyAt(y), lite({ 214, 214, 222 }), 0.55f * (1.0f - ph)));
    }
  }
}
// A flat-topped hill far off (the desert's mesas)
static void mesa(float x, float top, float w, float base, Col c) {
  fRect(x - w / 2, top, w, base - top, c);
  float lean = (base - top) * 0.3f;
  fTri(x - w / 2 - lean, base, x - w / 2, top, x - w / 2, base, c);
  fTri(x + w / 2, top, x + w / 2 + lean, base, x + w / 2, base, c);
}

// ---------- Scenes: far layer ----------
void sceneBack() {
  switch (scene) {
    case SC_DESERT: {
      Col hill = blend(lite({ 150, 96, 120 }), tintCol, tintAmt * 0.6f);
      if (polish >= 2) {                                 // mesas far off, pale with distance
        Col far = blend(snowy(hill, 0.5f), skyAt(140), 0.52f);
        mesa(108, 122, 40, 150, far); mesa(228, 134, 34, 180, far); mesa(34, 126, 20, 150, far);
      }
      band(desertHillFn, snowy(hill, 0.5f));
      break;
    }
    case SC_NORTHWEST: {
      Col rock = blend(lite({ 112, 122, 150 }), tintCol, tintAmt * 0.6f);
      Col cap = lite({ 240, 244, 252 });
      if (polish >= 2) {                                 // a farther range, pale with distance
        Col far = blend(rock, skyAt(130), 0.55f);
        fTri(-3.4f, 162, 44, 112, 86.3f, 162, far); fTri(190.0f, 162, 250, 120, 280.0f, 162, far); fTri(75.4f, 162, 92, 132, 111.7f, 162, far);   // (cut off at row 162: the tree line covers the rest)
      }
      fTri(40, 190, 138, 62, 236, 190, rock);
      fTri(170, 190, 214, 104, 258, 190, blend(rock, C_BLACK, 0.12f));
      fTri(118, 88, 138, 62, 158, 88, cap);
      fTri(118, 88, 128, 98, 138, 86, cap);
      fTri(138, 86, 148, 99, 158, 88, cap);
      Col far = snowy(blend(lite({ 44, 92, 70 }), tintCol, tintAmt * 0.4f), 0.35f);
      band(treeLineFn, far);
      break;
    }
    case SC_BEACH: {
      fEll(64, 142, 26, 9, blend(lite({ 70, 120, 96 }), tintCol, tintAmt * 0.5f));
      Col sea = blend(lite({ 36, 128, 190 }), tintCol, tintAmt * 0.35f);
      fRect(0, 142, 240, 98, sea);
      fRect(0, 142, 240, 2, blend(sea, C_WHITE, 0.35f));
      if (polish >= 2) {                                 // deeper water far out, and a sail on the horizon
        fRect(0, 144, 240, 7, blend(sea, { 14, 40, 96 }, 0.22f));
        float bx = fmodf(196 + nowS * 0.6f, 300.0f) - 30;
        Col sail = blend(lite({ 250, 246, 236 }), skyAt(140), 0.25f);
        fTri(bx, 132, bx, 141, bx + 6, 141, sail); fTri(bx - 1, 135, bx - 1, 141, bx - 5, 141, sail);
        fRect(bx - 6, 141, 13, 2, blend(lite({ 120, 70, 60 }), skyAt(140), 0.25f));
      }
      Col foam = blend(sea, C_WHITE, 0.6f);
      for (int r = 0; r < 3; r++) {
        float y = 153 + r * 9 + sinf(nowS * 1.2f + r) * 2;
        for (int i = 0; i < 9; i++) {
          float x = fmodf(i * 34 + nowS * (8 + r * 5), 300.0f) - 30;
          fRect(x, y, 8 + r * 3, 2, foam);
        }
      }
      break;
    }
    case SC_CITY: {
      float night = 1.0f - dayAmt;
      if (polish >= 2) {                                 // the rest of the town, pale with distance
        Col far = blend(blend(lite({ 82, 94, 127 }), tintCol, tintAmt * 0.5f), skyAt(150), 0.6f);
        const int fx[7] = { 0, 20, 50, 78, 112, 150, 206 }, fw[7] = { 18, 16, 20, 14, 26, 22, 30 }, fh[7] = { 42, 84, 108, 72, 52, 92, 64 };
        for (int i = 0; i < 7; i++) fRect(fx[i], 180 - fh[i], fw[i], fh[i], far);
      }
      for (int bi = 0; bi < CITY_N; bi++) {
        int x = CITY[bi].x, w = CITY[bi].w, h = CITY[bi].h, y = 180 - h;
        Col base = (bi % 2) ? Col{ 92, 104, 136 } : Col{ 72, 84, 118 };
        Col wall = blend(lite(base), tintCol, tintAmt * 0.5f);
        fRect(x, y, w, h, wall);
        if (bi == 5) {
          fRect(x + w / 2 - 1, y - 14, 2, 14, wall);
          fCirc(x + w / 2, y - 14, 2, night > 0.5f ? Col{ 255, 80, 80 } : wall);
        }
        for (int r = 0; r * 9 + 6 < h - 4; r++) {
          for (int c = 0; c * 7 + 4 < w - 3; c++) {
            bool on = hash3(bi, r, c) < 0.25f + night * 0.4f;
            Col glass;
            if (night > 0.4f) glass = on ? Col{ 255, 214, 120 } : blend(wall, C_BLACK, 0.25f);
            else glass = blend(wall, { 200, 225, 250 }, on ? 0.5f : 0.22f);
            fRect(x + 4 + c * 7, y + 6 + r * 9, 4, 5, glass);
          }
        }
        if (snowAmt > 0.3f) fRect(x, y - 2, w, 3, snowCol);
      }
      break;
    }
  }
}

// ---------- Scenes: props on the ground ----------
void drawTree(float X, float h) {
  float gy = groundY(X);
  Col dark = lite({ 34, 96, 62 }), trunk = lite({ 92, 62, 44 });
  fRect(X - 2, gy - 8, 4, 10, trunk);
  for (int i = 0; i < 3; i++) {
    float w = 15 - i * 3.5f, y = gy - 6 - i * (h / 3.4f);
    fTri(X - w, y, X, y - h / 2.2f, X + w, y, dark);
    if (snowAmt > 0.3f) fTri(X - w * 0.45f, y - h / 4.4f, X, y - h / 2.2f, X + w * 0.45f, y - h / 4.4f, snowCol);
  }
}

void sceneProps() {
  switch (scene) {
    case SC_DESERT: {
      float X = 58, gy = groundY(X);
      Col green = lite({ 70, 150, 84 });
      groundShadow(X, 13, 3); groundShadow(houseX(), 33, 4, 7.5f);
      fRR(X - 5, gy - 44, 10, 47, 5, green);
      fRR(X - 17, gy - 30, 14, 6, 3, green);
      fRR(X - 17, gy - 41, 6, 16, 3, green);
      fRR(X + 3, gy - 22, 14, 6, 3, green);
      fRR(X + 11, gy - 35, 6, 18, 3, green);
      if (snowAmt > 0.3f) {
        fRR(X - 5, gy - 46, 10, 5, 2, snowCol);
        fRR(X - 17, gy - 43, 6, 4, 2, snowCol);
        fRR(X + 11, gy - 37, 6, 4, 2, snowCol);
      }
      // Home: a little adobe house with a second story, roof beams, a wooden door and lit windows
      float H = houseX(), hy = groundY(H);
      Col adobe = lite({ 204, 136, 92 }), shade = lite({ 168, 104, 70 }), wood = lite({ 96, 58, 40 }), trim = lite({ 64, 170, 168 });
      Col glow = windowGlow({ 110, 150, 180 });
      scaleOn(H, hy + 2, HOME_SCALE);
      fRR(H - 12, hy - 37, 22, 18, 3, shade);                 // upper room, set back
      fRect(H - 5, hy - 32, 7, 7, trim); fRect(H - 4, hy - 31, 5, 5, glow);
      fRR(H - 21, hy - 23, 42, 29, 4, adobe);                 // main room
      fRect(H - 21, hy - 19, 42, 2, shade);                   // roof line
      for (int i = 0; i < 6; i++) fCirc(H - 16 + i * 6.5f, hy - 15, 1.3f, wood);   // beam ends
      fRR(H - 6, hy - 11, 11, 16, 4, wood);                   // door
      dot(H + 2, hy - 3, lite({ 230, 190, 110 }));
      fRect(H + 9, hy - 11, 9, 9, trim); fRect(H + 10, hy - 10, 7, 7, glow);       // window
      fRect(H + 13, hy - 10, 1, 7, trim);
      fRect(H - 19, hy - 9, 8, 8, trim); fRect(H - 18, hy - 8, 6, 6, glow);
      if (snowAmt > 0.3f) { fRR(H - 21, hy - 25, 42, 5, 2, snowCol); fRR(H - 12, hy - 39, 22, 5, 2, snowCol); }
      scaleOff();
      break;
    }
    case SC_NORTHWEST: {
      groundShadow(38, 15, 3.5f); groundShadow(66, 12, 3); groundShadow(212, 11, 3); groundShadow(houseX(), 27, 3.5f, 3.5f);
      drawTree(38, 44); drawTree(66, 34); drawTree(212, 30);
      // Home: a log cabin with a chimney
      float H = houseX(), hy = groundY(H);
      Col logs = lite({ 150, 98, 62 }), dark = lite({ 108, 60, 48 });
      scaleOn(H, hy + 2, HOME_SCALE);
      fRect(H + 8, hy - 34, 5, 12, lite({ 120, 112, 110 }));                       // chimney
      fRect(H - 16, hy - 17, 32, 20, logs);
      for (int i = 0; i < 4; i++) fRect(H - 16, hy - 13 + i * 5, 32, 1, dark);     // log lines
      fTri(H - 20, hy - 16, H, hy - 34, H + 20, hy - 16, snowAmt > 0.3f ? snowCol : dark);
      fRect(H - 5, hy - 11, 9, 14, lite({ 70, 42, 32 }));                          // door
      dot(H + 2, hy - 4, lite({ 230, 190, 110 }));
      fRect(H + 6, hy - 12, 7, 7, lite({ 70, 42, 32 }));
      fRect(H + 7, hy - 11, 5, 5, windowGlow({ 110, 150, 180 }));
      scaleOff();
      break;
    }
    case SC_BEACH: {
      // Shore foam along the sand line
      float surge = (sinf(nowS * 1.4f) + 1) * 2;
      uint16_t foam = c565(blend(lite(C_WHITE), tintCol, 0.1f));
      for (int x = 0; x < WORLD; x++) {
        int y = ri(groundY(x) - 2 - surge + sinf(x * 0.2f + nowS * 2));
        if (!drawOff) canvas.drawFastVLine(x, y, 3, foam);
      }
      // Palm
      float X = 44, gy = groundY(X);
      Col trunk = lite({ 150, 110, 70 }), leaf = lite({ 48, 150, 84 });
      groundShadow(X + 8, 14, 3); groundShadow(houseX(), 24, 3.5f, 4);
      bool gusty = (weather == W_WIND || weather == W_STORM);
      float sway = sinf(nowS * (gusty ? 5.0f : 1.2f)) * (gusty ? 4.0f : 1.5f);
      float tx = X, ty = gy + 2;
      for (int i = 0; i < 9; i++) { fRR(tx - 3, ty - 6, 6, 7, 2, trunk); tx += 1.2f + sway * 0.06f * i; ty -= 5.4f; }
      const float fronds[] = { -2.7f, -2.1f, -1.2f, -0.5f, 0.1f };
      for (int i = 0; i < 5; i++) {
        float a = fronds[i];
        float ex = tx + cosf(a) * 24 + sway, ey = ty + sinf(a) * 15 + 6;
        fTri(tx, ty - 3, ex, ey, tx + cosf(a) * 9, ty + 4 + sinf(a) * 3, leaf);
      }
      fCirc(tx, ty, 3, lite({ 120, 84, 56 }));
      // Home: a striped beach hut on stilts
      float H = houseX(), hy = groundY(H);
      Col wood = lite({ 176, 132, 88 }), wall = lite({ 250, 242, 226 }), stripe = lite({ 110, 196, 228 });
      scaleOn(H, hy + 2, HOME_SCALE);
      fRect(H - 13, hy - 6, 2, 9, wood); fRect(H + 11, hy - 6, 2, 9, wood);        // stilts
      fRect(H - 17, hy - 8, 34, 3, wood);                                          // deck
      fRect(H - 14, hy - 27, 28, 19, wall);
      for (int i = 0; i < 4; i++) fRect(H - 14 + i * 8, hy - 27, 4, 19, stripe);
      fTri(H - 19, hy - 26, H, hy - 41, H + 19, hy - 26, snowAmt > 0.3f ? snowCol : lite({ 240, 96, 96 }));
      fRect(H - 4, hy - 21, 9, 13, lite({ 84, 140, 184 }));                        // door
      dot(H + 3, hy - 15, lite({ 250, 230, 150 }));
      fCirc(H + 9, hy - 18, 3, lite({ 255, 150, 60 })); fCirc(H + 9, hy - 18, 1.2f, wall);   // life ring
      scaleOff();
      break;
    }
    case SC_CITY: {
      float X = 52, gy = 180;
      Col metal = lite({ 60, 64, 78 });
      groundShadow(X + 4, 7, 2); groundShadow(houseX(), 28, 3);
      fRect(X - 1, gy - 44, 3, 44, metal);
      fRect(X - 1, gy - 44, 12, 2, metal);
      bool lampOn = dayAmt < 0.5f;
      if (lampOn) fCirc(X + 11, gy - 40, 7, blend(skyAt(gy - 40), { 255, 220, 130 }, 0.3f));
      fCirc(X + 11, gy - 41, 4, lampOn ? Col{ 255, 232, 160 } : lite({ 210, 214, 224 }));
      float H = houseX();
      scaleOn(H, gy, HOME_SCALE * 0.9f);                                           // the brownstone is already tall
      fRect(H - 20, gy - 50, 40, 50, lite({ 156, 84, 72 }));
      fRect(H - 20, gy - 52, 40, 4, snowAmt > 0.3f ? snowCol : lite({ 112, 58, 52 }));
      fRect(H - 6, gy - 20, 12, 20, lite({ 70, 44, 40 }));
      fRect(H - 10, gy - 27, 20, 7, lite({ 255, 120, 150 }));
      Col win = windowGlow({ 190, 215, 240 });
      fRect(H - 15, gy - 44, 9, 11, win);
      fRect(H + 6, gy - 44, 9, 11, win);
      fRect(H - 9, gy - 2, 18, 3, lite({ 200, 200, 208 }));
      scaleOff();
      break;
    }
  }
}

// ---------- Scenes: things in front of the creature ----------
void sceneFront() {
  if (scene == SC_NORTHWEST) {
    bool frozen = (weather == W_COLD || snowAmt > 0.6f);
    Col water = frozen ? lite({ 186, 214, 236 }) : lite({ 58, 132, 196 });
    band(riverFn, water);
    Col hi = blend(water, C_WHITE, 0.45f);
    for (int i = 0; i < 7; i++) {
      float x = fmodf(i * 41 + nowS * 14, 280.0f) - 20;
      fRect(x, riverFn((int)x) + 5 + (i % 3) * 5, 12, 2, hi);
    }
  } else if (scene == SC_CITY) {
    Col road = blend(lite({ 62, 64, 76 }), lite({ 34, 36, 46 }), wetAmt * 0.5f);
    fRect(0, 198, 240, 42, snowy(road, 0.55f));
    fRect(0, 196, 240, 3, lite({ 120, 122, 134 }));
    for (int x = 30; x < 220; x += 34) fRect(x, 214, 16, 3, lite({ 240, 206, 96 }));
  }
}

// ---------- Creatures ----------
static inline Col bodyTint(Col c) {
  if (weather == W_HOT) return blend(c, { 255, 120, 90 }, 0.22f);
  if (weather == W_COLD || weather == W_SNOW) return blend(c, { 150, 190, 255 }, 0.2f);
  return c;
}
static inline Col pc(Col c) { return lit(bodyTint(c), fmaxf(dayAmt, 0.45f)); }
static inline Col gear(Col c) { return lit(c, fmaxf(dayAmt, 0.5f)); }           // hats and toys

void drawEye(float x, float y, float r, int d, bool closed) {
  if (closed) { fRect(x - r, y, r * 2, 1, C_BLACK); return; }
  fCirc(x, y, r, C_WHITE);
  fCirc(x + d * r * 0.35f, y, r * 0.5f, C_BLACK);
}
void drawDot(float x, float y, float r, bool closed) {
  Col eye = PALS[petKind][petPal].eye;
  if (closed) { fRect(x - r, y, r * 2, 1, eye); return; }
  fCirc(x, y, r, eye);
  dot(ri(x) - 1, ri(y) - 1, (eye.r > 128) ? C_INK : C_WHITE);       // the glint
}

Anchor drawDino(const Pose& P) {
  float cx = P.cx, gy = P.gy, sy = P.sy; int d = P.d;
  bool shut = P.blink || P.sleep;
  const Pal& L = PALS[PK_DINO][petPal];
  Col B = pc(L.a), D = pc(L.b), belly = pc(L.c), spike = pc(L.d);
  float by = gy - 12 * sy - P.bob;
  fTri(cx - d * 7, by - 3 * sy, cx - d * 27, by + 8 * sy, cx - d * 5, by + 9 * sy, B);
  if (!P.sleep) { fEll(cx - 5, gy - 2 - P.f1, 4.5f, 2.8f, D); fEll(cx + 5, gy - 2 - P.f2, 4.5f, 2.8f, D); }
  for (int i = 0; i < 3; i++) {
    float sx = cx - d * (9 - i * 6), s0 = by - (i == 1 ? 10 : 8) * sy;
    fTri(sx - 3, s0 + 3, sx, s0 - 5 * sy, sx + 3, s0 + 3, spike);
  }
  fEll(cx, by, 12, 10 * sy, B);
  fEll(cx + d * 3, by + 3 * sy, 7, 6 * sy, belly);
  float hx = cx + d * (P.sleep ? 13 : 10), hy = by - (P.sleep ? 2 : 10) * sy;
  fCirc(hx, hy, 7, B);
  fEll(hx + d * 5, hy + 2, 5, 4, B);
  drawEye(hx + d * 2, hy - 1.5f, 2.6f, d, shut);
  dot(hx + d * 8, hy + 1, D);
  if (!P.sleep) fRect(cx + d * 7, by - 1, d * 5, 2, D);
  return { hx, hy - 8, by - 7 * sy, 11, hx + d * 11, hy + 2, hx + d * 2, hy - 1.5f, 0 };
}

Anchor drawSquatch(const Pose& P) {
  float cx = P.cx, gy = P.gy; int d = P.d;
  bool shut = P.blink || P.sleep;
  const Pal& L = PALS[PK_SQUATCH][petPal];
  Col Fur = pc(L.a), Dk = pc(L.b), face = pc(L.c);
  if (P.sleep) {
    fEll(cx, gy - 8, 17, 9, Fur);
    float hx = cx + d * 13;
    fCirc(hx, gy - 9, 8, Fur);
    fEll(hx + d * 2, gy - 8, 5, 4, face);
    drawDot(hx + d * 0.5f, gy - 9, 1.2f, true);
    drawDot(hx + d * 4, gy - 9, 1.2f, true);
    return { hx, gy - 18, gy - 8, 12, hx + d * 10, gy - 8, hx + d * 2, gy - 9, 1.8f };
  }
  float H = 33 * P.sy, top = gy - H - P.bob;
  float sw = (P.walking || P.dance) ? sinf(P.ph) * 3.5f : 0;
  fEll(cx - 5 + d, gy - 2 - P.f1, 6.5f, 3, Dk);
  fEll(cx + 5 + d, gy - 2 - P.f2, 6.5f, 3, Dk);
  fRR(cx - 14, top + 11 + sw, 6, P.dance ? 9 : 16, 3, Dk);
  fRR(cx + 8, top + 11 - sw, 6, P.dance ? 9 : 16, 3, Dk);
  fRR(cx - 10, top, 20, H - 2, 9, Fur);
  for (int i = 0; i < 4; i++) fTri(cx - 10 + i * 5, gy - 5, cx - 7.5f + i * 5, gy - 0.5f, cx - 5 + i * 5, gy - 5, Fur);
  fTri(cx - 10, top + 12, cx - 13, top + 17, cx - 10, top + 19, Fur);
  fTri(cx + 10, top + 14, cx + 13, top + 19, cx + 10, top + 21, Fur);
  float fx0 = cx + d * 2;
  fEll(fx0, top + 10, 6.5f, 5.5f, face);
  fRect(fx0 - 5.5f, top + 6, 11, 2, Dk);
  drawDot(fx0 - 2.6f, top + 9.5f, 1.3f, shut);
  drawDot(fx0 + 2.6f, top + 9.5f, 1.3f, shut);
  fRect(fx0 - 1.5f, top + 13, 3, 1, Dk);
  return { cx, top - 1, top + 17, 10, cx + d * 14, top + 11, fx0, top + 9.5f, 2.6f };
}

Anchor drawAxolotl(const Pose& P) {
  float cx = P.cx, gy = P.gy, sy = P.sy; int d = P.d;
  bool shut = P.blink || P.sleep;
  const Pal& L = PALS[PK_AXOLOTL][petPal];
  Col B = pc(L.a), G = pc(L.b), fin = pc(L.c), cheek = pc(L.d);
  float by = gy - 9 * sy - P.bob, tw = sinf(P.t * 3) * 2;
  fTri(cx - d * 8, by - 6 * sy, cx - d * 28, by + 1 + tw, cx - d * 8, by + 7 * sy, fin);
  fTri(cx - d * 8, by - 3 * sy, cx - d * 23, by + 1 + tw, cx - d * 8, by + 5 * sy, B);
  if (!P.sleep) { fEll(cx - d * 7, gy - 1 - P.f1, 3, 2, G); fEll(cx + d * 2, gy - 1 - P.f2, 3, 2, G); }
  fEll(cx - d * 2, by + 1, 12, 7 * sy, B);
  float hx = cx + d * 8, hy = by - 4 * sy;
  for (int s = -1; s <= 1; s += 2) {
    for (int i = 0; i < 3; i++) {
      float a = (-90 + s * (40 + i * 27)) * PI / 180.0f + sinf(P.t * 2 + i) * 0.08f;
      float x1 = hx + cosf(a) * 7, y1 = hy + sinf(a) * 6 * sy;
      float x2 = hx + cosf(a) * 15.5f, y2 = hy + sinf(a) * 12 * sy;
      lnThick(x1, y1, x2, y2, G);
      fCirc(x2, y2, 2, G);
    }
  }
  fEll(hx, hy, 10, 8 * sy, B);
  drawDot(hx - 5 + d, hy - 1, 1.6f, shut);
  drawDot(hx + 5 + d, hy - 1, 1.6f, shut);
  fCirc(hx - 6.5f + d, hy + 3 * sy, 1.7f, cheek);
  fCirc(hx + 6.5f + d, hy + 3 * sy, 1.7f, cheek);
  // smile
  Col mouth = blend(G, C_BLACK, 0.45f);
  int mx = ri(hx + d), my = ri(hy + 3 * sy);
  dot(mx - 2, my, mouth); dot(mx + 2, my, mouth);
  fRect(mx - 1, my + 1, 3, 1, mouth);
  return { hx, hy - 9 * sy - 3, by - 2 * sy, 11, hx + d * 12, hy + 1, hx + d, hy - 1, 5 };
}

Anchor drawKitten(const Pose& P) {
  float cx = P.cx, gy = P.gy, sy = P.sy; int d = P.d;
  bool shut = P.blink || P.sleep;
  const Pal& L = PALS[PK_KITTEN][petPal];
  Col B = pc(L.a), Sh = pc(L.b), pink = pc(L.c), bow = pc(L.d);
  float by = gy - 11 * sy - P.bob;
  for (int i = 0; i < 6; i++) {
    fCirc(cx - d * (9 + i * 2.3f), by + 5 * sy - i * i * 0.55f * sy + sinf(P.t * 3 + i * 0.5f) * i * 0.5f, 2.4f, i > 3 ? Sh : B);
  }
  if (!P.sleep) { fEll(cx - 5, gy - 2 - P.f1, 3.8f, 2.6f, Sh); fEll(cx + 5, gy - 2 - P.f2, 3.8f, 2.6f, Sh); }
  fEll(cx, by + 1, 10, 9 * sy, B);
  float hx = cx + d * (P.sleep ? 9 : 4), hy = by - (P.sleep ? 4 : 11) * sy;
  fTri(hx - 9, hy - 2, hx - 7.5f, hy - 13, hx - 1, hy - 7, B);
  fTri(hx + 9, hy - 2, hx + 7.5f, hy - 13, hx + 1, hy - 7, B);
  fTri(hx - 7.6f, hy - 5, hx - 7, hy - 10.5f, hx - 3.6f, hy - 7.2f, pink);
  fTri(hx + 7.6f, hy - 5, hx + 7, hy - 10.5f, hx + 3.6f, hy - 7.2f, pink);
  fEll(hx, hy, 9.5f, 8.2f, B);
  drawDot(hx - 4 + d, hy - 0.5f, 1.9f, shut);
  drawDot(hx + 4 + d, hy - 0.5f, 1.9f, shut);
  fTri(hx + d - 1.3f, hy + 2.4f, hx + d + 1.3f, hy + 2.4f, hx + d, hy + 4, pink);
  for (int s = -1; s <= 1; s += 2) {
    ln(hx + s * 6, hy + 3, hx + s * 12, hy + 2, Sh);
    ln(hx + s * 6, hy + 4, hx + s * 12, hy + 5, Sh);
  }
  float bx = hx - d * 5.5f, bY = hy - 8.5f;
  fTri(bx, bY, bx - 5.5f, bY - 3.5f, bx - 5.5f, bY + 3.5f, bow);
  fTri(bx, bY, bx + 5.5f, bY - 3.5f, bx + 5.5f, bY + 3.5f, bow);
  fCirc(bx, bY, 1.8f, blend(bow, C_WHITE, 0.4f));
  return { hx, hy - 14, by - 7 * sy, 9, hx + d * 12, hy + 2, hx + d, hy - 0.5f, 4 };
}

// ---------- Clock helpers ----------
// Local date, once the clock is set. mon 1..12, mday 1..31, yday 0..365, hour 0..23.
bool localDate(int& mon, int& mday, int& yday, int& hour) {
  if (!timeOK || demoMode) return false;
  time_t local = time(nullptr) + utcOffset;
  struct tm t;
  gmtime_r(&local, &t);
  mon = t.tm_mon + 1; mday = t.tm_mday; yday = t.tm_yday; hour = t.tm_hour;
  return true;
}

// Which holiday hat the calendar calls for right now, or HAT_NONE. *theDay is set on the holiday itself.
// New Year (Dec 30 - Jan 1), Valentine's (Feb 12-14), St. Patrick's (Mar 15-17), Easter (Fri-Sun),
// July 4th (Jul 2-4), Halloween (Oct 24-31), Thanksgiving (Mon-Thu), Christmas (Dec 1-26).
int holidayHat(bool* theDay) {
  if (theDay) *theDay = false;
  if (!timeOK || demoMode) return HAT_NONE;
  time_t local = time(nullptr) + utcOffset;
  struct tm t;
  gmtime_r(&local, &t);
  int mon = t.tm_mon + 1, d = t.tm_mday, year = t.tm_year + 1900;
  int hat = HAT_NONE; bool day = false;
  if ((mon == 12 && d >= 30) || (mon == 1 && d == 1)) { hat = HAT_NEWYEAR; day = (mon == 1); }
  else if (mon == 2 && d >= 12 && d <= 14) { hat = HAT_HEARTS; day = (d == 14); }
  else if (mon == 3 && d >= 15 && d <= 17) { hat = HAT_SHAMROCK; day = (d == 17); }
  else if (mon == 7 && d >= 2 && d <= 4) { hat = HAT_USA; day = (d == 4); }
  else if (mon == 10 && d >= 24) { hat = HAT_WITCH; day = (d == 31); }
  else if (mon == 12 && d <= 26) { hat = HAT_SANTA; day = (d == 25); }
  else if (mon == 11) {                                   // Thanksgiving: the fourth Thursday of November
    int nov1 = ((t.tm_wday - (d - 1)) % 7 + 7) % 7;       // weekday of November 1st (0 = Sunday)
    int thanks = 1 + (4 - nov1 + 7) % 7 + 21;
    if (d >= thanks - 3 && d <= thanks) { hat = HAT_PILGRIM; day = (d == thanks); }
  } else if (mon == 3 || mon == 4) {                      // Easter Sunday moves every year
    int a = year % 19, b = year / 100, c = year % 100, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    int h = (19 * a + b - b / 4 - g + 15) % 30, k = c % 4, l = (32 + 2 * e + 2 * (c / 4) - h - k) % 7, m = (a + 11 * h + 22 * l) / 451;
    int em = (h + l - 7 * m + 114) / 31, ed = (h + l - 7 * m + 114) % 31 + 1;
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int easterY = (em == 3 ? 59 : 90) + (leap ? 1 : 0) + ed - 1;    // as a day of the year
    if (t.tm_yday >= easterY - 2 && t.tm_yday <= easterY) { hat = HAT_BUNNY; day = (t.tm_yday == easterY); }
  }
  if (theDay) *theDay = day;
  return hat;
}

// ---------- Labels (the line of text near the bottom) ----------
void showLabelFor(const char* text, unsigned long ms) {
  strlcpy(labelBuf, text, sizeof(labelBuf));
  labelUntil = millis() + ms;
}
void showLabel(const char* text) { showLabelFor(text, 2200); }

void drawLabel(unsigned long now) {
  if (now > labelUntil || !labelBuf[0] || ui == UI_MENU || ui == UI_STATUS || ui == UI_LOOK || ui == UI_FRIENDS || ui == UI_THREAD || ui == UI_SEND || ui == UI_TTT) return;   // no room for it over the menu or these screens (nor over the game board, v0.11.22)
  canvas.setFont(&fonts::Font2);
  if (canvas.textWidth(labelBuf) > 132) canvas.setFont(&fonts::Font0);   // long line: smaller letters
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(TFT_WHITE);
  if (canvas.textWidth(labelBuf) <= 150) {
    int w = canvas.textWidth(labelBuf) + 14;
    fRR(120 - w / 2, 187, w, 19, 9, { 16, 20, 40 });
    canvas.drawString(labelBuf, 120, 196);
    return;
  }
  // Too long for one line on the round screen: two lines, split at the space nearest the middle
  char l1[48], l2[48] = "";
  strlcpy(l1, labelBuf, sizeof(l1));
  int n = (int)strlen(l1), best = -1;
  for (int i = 0; i < n; i++) if (l1[i] == ' ' && (best < 0 || abs(i - n / 2) < abs(best - n / 2))) best = i;
  if (best > 0) { strlcpy(l2, l1 + best + 1, sizeof(l2)); l1[best] = 0; }
  int w1 = canvas.textWidth(l1), w2 = canvas.textWidth(l2), w = (w1 > w2 ? w1 : w2) + 14;
  fRR(120 - w / 2, 176, w, 29, 10, { 16, 20, 40 });
  canvas.drawString(l1, 120, 186);
  canvas.drawString(l2, 120, 196);
}

// ---------- Little effects: hearts, stars, crumbs, confetti, puffs ----------
void spawnFx(uint8_t kind, float x, float y, float vx, float vy, float span, Col c) {
  for (int i = 0; i < 28; i++) {
    if (fx[i].on) continue;
    fx[i] = { true, kind, x, y, vx, vy, 0, span, c };
    return;
  }
}
void burst(uint8_t kind, float x, float y, int n, Col c) {
  for (int i = 0; i < n; i++) {
    float a = random(0, 628) / 100.0f, s = random(25, 70);
    spawnFx(kind, x, y, cosf(a) * s, sinf(a) * s - 30, 0.7f + random(0, 50) / 100.0f, c);
  }
}
void confetti(float x, float y) {
  const Col cols[4] = { { 255, 92, 150 }, { 255, 214, 96 }, { 96, 200, 255 }, { 140, 230, 140 } };
  for (int i = 0; i < 18; i++) {
    float a = random(0, 628) / 100.0f, s = random(40, 110);
    spawnFx(FX_CONFETTI, x, y, cosf(a) * s, sinf(a) * s - 60, 1.0f + random(0, 60) / 100.0f, cols[i % 4]);
  }
}
void updateFx(float dt) {
  for (int i = 0; i < 28; i++) {
    Fx& f = fx[i];
    if (!f.on) continue;
    f.life += dt;
    if (f.life >= f.span) { f.on = false; continue; }
    if (f.kind == FX_CRUMB || f.kind == FX_CONFETTI) f.vy += 220 * dt;
    f.x += f.vx * dt; f.y += f.vy * dt;
    float k = 1.0f - f.life / f.span;          // 1 = fresh, 0 = gone
    switch (f.kind) {
      case FX_HEART:    drawHeart(f.x + sinf(f.life * 6) * 2, f.y, 2.2f + 3.0f * k, f.c); break;
      case FX_STAR:     drawStar(f.x, f.y, 1.5f + 2.5f * k, f.c); break;
      case FX_CRUMB:    fRect(f.x, f.y, 2, 2, f.c); break;
      case FX_CONFETTI: fRect(f.x, f.y, 3, 2, f.c); break;
      case FX_STINK:                                     // a fart cloud: big, green, and slow to fade
        fCirc(f.x, f.y, 3 + 5 * (1 - k), blend(f.c, skyAt(f.y), (1 - k) * 0.7f));
        if (k > 0.4f) { float w = sinf(f.life * 8) * 2; ln(f.x - 2 + w, f.y - 10, f.x + w, f.y - 14, { 110, 160, 70 }); }
        break;
      default:          fCirc(f.x, f.y, 1 + 4 * (1 - k), blend(f.c, skyAt(f.y), 1 - k)); break;
    }
  }
}

// ---------- Hats and thought bubbles ----------
int hatNow() {
  if (hatPreview) return hatPreview;
  if (noHat) return HAT_NONE;                                               // the owner said no hat
  if (birthdayToday() || gotchaToday(nullptr)) return HAT_PARTY;            // party hat all day on a birthday
  if (hatSel != HAT_NONE) return hatSel;
  return holidayHat(nullptr);                // nothing picked: wear the holiday hat when there is one
}

void drawHat(const Anchor& A, int d, int hat) {
  float x = A.hx, y = A.top;
  switch (hat) {
    case HAT_FLOWER: {
      float fx0 = x - d * 5, fy0 = y + 1;
      for (int i = 0; i < 5; i++) {
        float a = i * 1.2566f + 0.3f;
        fCirc(fx0 + cosf(a) * 3, fy0 + sinf(a) * 3, 2, gear({ 255, 150, 190 }));
      }
      fCirc(fx0, fy0, 1.6f, gear({ 255, 220, 90 }));
      break;
    }
    case HAT_PARTY: {
      Col body = gear({ 150, 110, 240 });
      fTri(x - 6, y + 2, x + 6, y + 2, x + d, y - 13, body);
      fRect(x - 4, y - 2, 8, 2, gear({ 255, 214, 96 }));
      fRect(x - 2, y - 7, 5, 2, gear({ 255, 214, 96 }));
      fCirc(x + d, y - 13, 2, gear(C_WHITE));
      break;
    }
    case HAT_CROWN: {
      Col gold = gear({ 255, 204, 64 });
      fRect(x - 6, y - 2, 13, 5, gold);
      fTri(x - 6, y - 2, x - 6, y - 8, x - 2, y - 2, gold);
      fTri(x - 3, y - 2, x, y - 9, x + 3, y - 2, gold);
      fTri(x + 2, y - 2, x + 6, y - 8, x + 6, y - 2, gold);
      fRect(x - 1, y, 2, 2, gear({ 230, 60, 80 }));
      break;
    }
    case HAT_SPINNER: {
      fRR(x - 6, y - 1, 12, 5, 2, gear({ 70, 130, 235 }));
      fRect(x - 6, y + 2, 12, 2, gear({ 255, 214, 96 }));
      fRect(x - 0.5f, y - 6, 1, 5, gear({ 60, 60, 70 }));
      float w = 2 + 6 * fabsf(cosf(nowS * 11));
      fRect(x - w, y - 7, w * 2, 2, gear({ 240, 70, 70 }));
      break;
    }
    case HAT_SANTA: {
      Col red = gear({ 226, 52, 52 }), white = gear({ 250, 250, 250 });
      fTri(x - 7, y + 2, x + 7, y + 2, x - d * 3, y - 11, red);
      fTri(x - d * 3, y - 11, x - d * 11, y - 4, x - d, y - 5, red);
      fCirc(x - d * 11, y - 3, 2.6f, white);
      fRR(x - 8, y, 16, 4, 2, white);
      break;
    }
    case HAT_NEWYEAR: {                       // gold party cone with a star on top
      fTri(x - 6, y + 2, x + 6, y + 2, x + d, y - 14, gear({ 255, 204, 64 }));
      fRect(x - 4, y - 2, 8, 2, gear(C_WHITE));
      fRect(x - 2, y - 7, 5, 2, gear(C_WHITE));
      drawStar(x + d, y - 16, 2.5f, gear({ 255, 250, 200 }));
      break;
    }
    case HAT_HEARTS: {                        // Valentine's: two hearts bobbing on a headband
      Col red = gear({ 236, 64, 100 });
      float bob = sinf(nowS * 6) * 1.2f;
      fRect(x - 6, y, 12, 2, red);
      ln(x - 4, y, x - 6, y - 8 + bob, gear({ 70, 60, 80 }));
      ln(x + 4, y, x + 6, y - 8 - bob, gear({ 70, 60, 80 }));
      drawHeart(x - 6, y - 10 + bob, 3, red);
      drawHeart(x + 6, y - 10 - bob, 3, red);
      break;
    }
    case HAT_SHAMROCK: {                      // St. Patrick's: green top hat with a buckle
      Col green = gear({ 44, 160, 78 });
      fRect(x - 9, y, 18, 3, green);
      fRect(x - 6, y - 11, 12, 12, green);
      fRect(x - 6, y - 4, 12, 3, gear({ 22, 64, 36 }));
      fRect(x - 2, y - 5, 4, 5, gear({ 255, 204, 64 }));
      fRect(x - 1, y - 4, 2, 3, gear({ 22, 64, 36 }));
      break;
    }
    case HAT_BUNNY: {                         // Easter: bunny ears
      Col white = gear({ 250, 250, 250 }), pink = gear({ 255, 170, 196 });
      fEll(x - 4, y - 8, 2.6f, 8, white); fEll(x + 4, y - 8, 2.6f, 8, white);
      fEll(x - 4, y - 8, 1.1f, 5.5f, pink); fEll(x + 4, y - 8, 1.1f, 5.5f, pink);
      fRect(x - 6, y, 12, 2, white);
      break;
    }
    case HAT_USA: {                           // July 4th: stars and stripes top hat
      Col white = gear({ 250, 250, 250 }), red = gear({ 226, 52, 52 }), blue = gear({ 50, 90, 200 });
      fRect(x - 9, y, 18, 3, white);
      fRect(x - 6, y - 12, 12, 12, white);
      for (int i = 0; i < 3; i++) fRect(x - 5 + i * 4, y - 12, 2, 8, red);
      fRect(x - 6, y - 4, 12, 4, blue);
      for (int i = 0; i < 3; i++) dot(x - 4 + i * 4, y - 3, white);
      break;
    }
    case HAT_WITCH: {                         // Halloween: witch hat
      Col dark = gear({ 58, 44, 84 });
      fEll(x, y + 1, 11, 2.5f, dark);
      fTri(x - 7, y, x + 7, y, x - d * 2, y - 16, dark);
      fTri(x - d * 2, y - 16, x - d * 8, y - 12, x - d, y - 11, dark);
      fRect(x - 6, y - 3, 12, 3, gear({ 255, 140, 40 }));
      break;
    }
    case HAT_PILGRIM: {                       // Thanksgiving: pilgrim hat
      Col dark = gear({ 44, 44, 54 });
      fRect(x - 9, y, 18, 3, dark);
      fRect(x - 5, y - 11, 10, 12, dark);
      fRect(x - 5, y - 4, 10, 3, gear({ 250, 250, 250 }));
      fRect(x - 2, y - 5, 4, 5, gear({ 255, 204, 64 }));
      fRect(x - 1, y - 4, 2, 3, dark);
      break;
    }
    default: break;
  }
}

void drawIcon(Icon ic, float x, float y) {
  switch (ic) {
    case IC_FOOD: drawCookie(x, y, 5); break;
    case IC_FUN:  fCirc(x, y, 5, { 240, 70, 70 }); fRect(x - 5, y - 1, 11, 2, C_WHITE); break;   // the ball
    case IC_LOVE: drawHeart(x, y - 1, 4, { 236, 64, 100 }); break;
    case IC_SIGH: fCirc(x - 5, y, 1.5f, C_INK); fCirc(x, y, 1.5f, C_INK); fCirc(x + 5, y, 1.5f, C_INK); break;
    case IC_BATTERY:
      fRect(x - 7, y - 4, 13, 8, C_INK); fRect(x + 6, y - 2, 2, 4, C_INK);
      fRect(x - 6, y - 3, 11, 6, C_WHITE); fRect(x - 6, y - 3, 3, 6, { 230, 60, 60 });
      break;
    default: break;
  }
}

void drawBubble(const Anchor& A, int d, Icon ic) {
  float bx = A.hx + d * 18, by = A.top - 22;
  if (xfOn) {                                   // keep it on the glass after enlarging
    bx = clampf(bx, xfX + (44 - xfX) / xfS, xfX + (196 - xfX) / xfS);
    by = fmaxf(by, xfY + (40 - xfY) / xfS);
  } else { bx = clampf(bx, 44, 196); by = fmaxf(by, 40); }
  Col paper = { 250, 250, 252 };
  fCirc(A.hx + d * 6, A.top - 5, 2, paper);
  fCirc(A.hx + d * 11, A.top - 10, 3, paper);
  fEll(bx, by, 14, 11, paper);
  drawIcon(ic, bx, by);
}

// ---------- The creature ----------
bool petAsleep() { return pet.mode == P_SLEEP; }
float petMidY() { return groundY(pet.x) - (petKind == PK_SQUATCH ? 17 : 11) * PET_SCALE - petLift; }
float petTopY() { return groundY(pet.x) - (petKind == PK_SQUATCH ? 36 : 27) * PET_SCALE - petLift; }   // just above its head
bool nearPet(float x, float y, float r) { return hypotf(x - pet.x, y - petMidY()) < r; }

Anchor drawCreature(const Pose& P) {
  switch (petKind) {
    case PK_DINO:    return drawDino(P);
    case PK_SQUATCH: return drawSquatch(P);
    case PK_KITTEN:  return drawKitten(P);
    default:         return drawAxolotl(P);
  }
}

// The creature is indoors, so only its home shows signs of life.
// Asleep: Zzz drifts up from the roof, with a dream now and then. Sheltering from a storm: two eyes at the door.
void drawAtHome(unsigned long now) {
  HomeSpot h = homeSpot();
  if (pet.mode == P_SLEEP) {
    float topX = h.ax + (h.topX - h.ax) * h.s, topY = h.ay + (h.topY - h.ay) * h.s;   // the roof top, as drawn
    canvas.setFont(&fonts::Font2);
    canvas.setTextDatum(middle_center);
    for (int i = 0; i < 3; i++) {
      float p = fmodf(nowS * 0.3f + i / 3.0f, 1.0f);
      uint8_t c = (uint8_t)(220 * sinf(p * PI));
      canvas.setTextColor(canvas.color565(c, c, 255));
      if (!drawOff) canvas.drawString("z", ri(topX + 4 + p * 10), ri(topY - 5 - p * 30));
    }
    if (now < bubbleUntil) {                                           // a dream
      Anchor A = { topX - 4, topY - 2, topY, 8, topX, topY, topX, topY, 0 };
      drawBubble(A, -1, bubbleIcon);
    }
    return;
  }
  scaleOn(h.ax, h.ay, h.s);                                            // the door stands ajar, and it peeks out
  fRect(h.doorX + 1, h.doorY + 1, h.doorW - 2, h.doorH - 2, { 18, 16, 28 });
  float ex = h.doorX + h.doorW * 0.5f, ey = h.doorY + h.doorH * 0.36f;
  for (int side = -1; side <= 1; side += 2) {
    float x0 = ex + side * 2.3f - 1;
    if (now < blinkUntil) fRect(x0, ey + 1, 2, 1, { 200, 204, 220 });
    else { fRect(x0, ey, 2, 2, C_WHITE); fRect(x0, ey + 1, 1, 1, C_INK); }
  }
  scaleOff();
}

// Sunglasses on a sunny day outdoors (like the scarf and umbrella, nobody has to pick them)
bool sunnyOut() {
  return !petInside && !gameOn && dayAmt > 0.6f && cloudAmt < 0.3f && (weather == W_CLEAR || weather == W_HOT);
}
void drawSunglasses(const Anchor& A, int d) {
  Col lens = { 24, 24, 34 }, shine = { 120, 130, 160 };
  if (A.es <= 0) {                                       // side view: one lens and the arm back over the head
    fRR(A.ex - 3.5f, A.ey - 2.5f, 7, 5, 2, lens);
    ln(A.ex - d * 3.5f, A.ey - 1.5f, A.ex - d * 9, A.ey - 2.5f, lens);
    dot(A.ex + d * 1, A.ey - 1.5f, shine);
    return;
  }
  float r = A.es < 3 ? 2.3f : 3.0f;
  fRR(A.ex - A.es - r, A.ey - r * 0.8f, r * 2, r * 1.6f, r * 0.6f, lens);
  fRR(A.ex + A.es - r, A.ey - r * 0.8f, r * 2, r * 1.6f, r * 0.6f, lens);
  ln(A.ex - A.es + r - 0.5f, A.ey - 0.6f, A.ex + A.es - r + 0.5f, A.ey - 0.6f, lens);
  dot(A.ex - A.es - r * 0.4f, A.ey - r * 0.4f, shine);
  dot(A.ex + A.es - r * 0.4f, A.ey - r * 0.4f, shine);
}

// Level 7: a little buddy, a different one in each scene: beetle (desert), snail (forest), crab (beach), pigeon (city)
void drawBuddySprite(float x, float gy, int d, bool sleeping) {
  switch (scene) {
    case SC_NORTHWEST: {                                 // snail
      fEll(x + d * 1, gy - 1.5f, 5, 1.8f, lite({ 196, 170, 140 }));
      fCirc(x - d * 1, gy - 4.5f, 3.6f, lite({ 168, 110, 60 }));
      oCirc(x - d * 1, gy - 4.5f, 1.8f, lite({ 110, 70, 40 }));
      if (!sleeping) { ln(x + d * 4, gy - 2, x + d * 5, gy - 5, lite({ 160, 140, 120 })); dot(x + d * 5, gy - 6, C_INK); }
      break;
    }
    case SC_BEACH: {                                     // crab
      Col red = lite({ 232, 84, 64 });
      fEll(x, gy - 3, 4.5f, 2.8f, red);
      fCirc(x - 5, gy - 5, 1.6f, red); fCirc(x + 5, gy - 5, 1.6f, red);
      for (int i = -1; i <= 1; i += 2) { ln(x + i * 2, gy - 1, x + i * 4, gy + 0.5f, red); }
      if (!sleeping) { dot(x - 1, gy - 6, C_INK); dot(x + 1, gy - 6, C_INK); }
      break;
    }
    case SC_CITY: {                                      // pigeon
      Col grey = lite({ 150, 156, 172 });
      fEll(x - d * 1, gy - 3.5f, 4.5f, 3, grey);
      fCirc(x + d * 3, gy - 6.5f, 2.2f, lite({ 120, 128, 150 }));
      dot(x + d * 5, gy - 6.5f, lite({ 240, 160, 70 }));
      if (!sleeping) dot(x + d * 3, gy - 7, C_INK);
      fTri(x - d * 5, gy - 4, x - d * 8, gy - 2, x - d * 4, gy - 2, grey);
      break;
    }
    default: {                                           // beetle
      Col shell = lite({ 52, 120, 96 });
      fEll(x, gy - 3, 4, 3, shell);
      fCirc(x + d * 4, gy - 3, 1.8f, lite({ 40, 44, 52 }));
      ln(x, gy - 6, x, gy, lite({ 30, 80, 64 }));
      for (int i = -1; i <= 1; i++) dot(x + i * 2.5f, gy + 0.5f, lite({ 40, 44, 52 }));
      break;
    }
  }
  if (sleeping) {                                        // a tiny z
    float p = fmodf(nowS * 0.4f, 1.0f);
    dot(x + 3 + p * 4, gy - 8 - p * 8, blend(skyAt(gy - 10), C_WHITE, sinf(p * PI)));
  }
}

// Hide and seek: only a bit of its head and two eyes show
void drawPeek(unsigned long now) {
  const Pal& L = PALS[petKind][petPal];
  Col body = pc(L.a);
  float bob = sinf(nowS * 3) * 1.2f, x = hideX, y = hideY + bob;
  if (hideKind == 2) {                                   // up from the bottom edge
    fEll(x, y + 6, 13, 10, body);
  } else {                                               // round the side of something
    fEll(x, y, 8, 10, body);
  }
  bool blink = now < blinkUntil;
  for (int s = -1; s <= 1; s += 2) {
    float ex = x + s * 3.5f, ey = y - 2;
    if (blink) fRect(ex - 1.5f, ey, 3, 1, C_INK);
    else { fCirc(ex, ey, 2, C_WHITE); fCirc(ex + 0.6f, ey, 1.1f, C_INK); }
  }
}

void drawPet(unsigned long now) {
  if (hideState) { drawPeek(now); return; }
  if (petInside && doorAnim >= 1.0f) { drawAtHome(now); return; }
  bool going = doorAnim > 0;                                           // on its way in or out of the door
  bool dance = (pet.mode == P_DANCE), walking = (pet.mode == P_WALK) || going;
  bool eat = (pet.mode == P_EAT), dizzy = (pet.mode == P_DIZZY), grumpy = (now < grumpyUntil);
  bool slow = (petKind == PK_SQUATCH);
  float x = pet.x;
  if (pet.mode == P_HIDE || weather == W_COLD) x += (random(3) - 1);   // shiver
  if (dance) x += sinf(nowS * 4) * 4;
  if (dizzy) x += sinf(nowS * 9) * 3;                                  // wobble
  float ph = nowS * (slow ? 7.0f : 10.0f) * (dance ? 0.8f : 1.0f);
  if (gameOn) ph = nowS * 14;                                          // running

  Pose P;
  P.cx = x + (weather == W_WIND ? -2 : 0);
  P.gy = groundY(x) - petLift;
  if (going) {                                                         // step up to the doorsill where the door is off the ground
    HomeSpot h = homeSpot();
    float sill = h.ay + (h.doorY + h.doorH - h.ay) * h.s;
    P.gy -= doorAnim * fmaxf(0.0f, groundY(x) - sill);
  }
  P.d = pet.dir;
  if ((now < quirkUntil && quirk == 1) || now < spinUntil) P.d = sinf(nowS * 14) > 0 ? 1 : -1;   // a quick spin
  P.sy = (mood <= M_GLUM && !dance && !gameOn) ? 0.92f : 1.0f;                        // droops a little when glum
  P.t = nowS; P.ph = ph;
  P.walking = walking; P.sleep = false; P.dance = dance;               // (it sleeps indoors now, out of sight)
  P.blink = now < blinkUntil || dizzy || grumpy;
  P.bob = dance ? fabsf(sinf(nowS * 8)) * 5 : eat ? fabsf(sinf(nowS * 11)) * 2.5f
        : walking ? fabsf(sinf(ph)) * 3 : sinf(nowS * 2) * 1.2f;
  bool steps = (walking || dance) && petLift < 1;
  P.f1 = steps ? fmaxf(0.0f, sinf(ph)) * 3 : 0;
  P.f2 = steps ? fmaxf(0.0f, sinf(ph + PI)) * 3 : 0;

  if (polish >= 1) {                                                   // (v0.11.16) its shadow: smaller the higher it is off the ground
    float up = fmaxf(0.0f, groundY(x) - P.gy), k = (1.0f - 0.5f * doorAnim) / (1.0f + up / 24.0f);
    groundShadow(P.cx, (petKind == PK_SQUATCH ? 11.0f : 13.0f) * PET_SCALE * k, 3.0f * k);
  }
  scaleOn(P.cx, P.gy, PET_SCALE * (1.0f - 0.5f * doorAnim));           // enlarge it around its feet (it shrinks away through the door)
  Anchor A = drawCreature(P);
  drawHat(A, P.d, hatNow());
  if (sunnyOut() && !going && !dizzy) drawSunglasses(A, P.d);
  if (millis() < flowersUntil && !going) drawBouquet(A.front - P.d * 2, A.fy + 6);   // flowers a friend sent
  if (going) { scaleOff(); return; }                                   // no umbrella or bubbles in the doorway
  if (petPal == PAL_FREE && random(100) < 4)           // Sparkle colors twinkle
    spawnFx(FX_STAR, wX(P.cx + random(-12, 13)), wY(A.top + random(4, 24)), 0, -10, 0.6f, { 255, 248, 210 });
  if (dance) {
    for (int i = 0; i < 2; i++) {
      float p = fmodf(nowS * 0.5f + i / 2.0f, 1.0f);
      float nx = A.hx + (i ? 16 : -16) + sinf(p * 6) * 3, ny = A.top - 2 - p * 22;
      drawNote(nx, ny, blend(skyAt(ny), C_WHITE, sinf(p * PI)));
    }
  }
  if (weather == W_RAIN) {                                             // umbrella
    fRect(A.hx - 1, A.top - 6, 2, A.neck - A.top + 6, { 60, 40, 40 });
    fArc(A.hx, A.top - 4, 0, 17, 180, 360, { 230, 70, 70 });
  }
  if (weather == W_COLD || weather == W_SNOW) {                        // scarf
    Col red = { 225, 60, 60 };
    fRect(P.cx - A.w, A.neck, A.w * 2, 3, red);
    fRect(P.cx - P.d * (A.w - 3) - 1.5f, A.neck + 1, 3, 7, red);
  }
  if (weather == W_COLD) {                                             // breath puff
    float p = fmodf(nowS * 0.6f, 1.0f);
    if (p < 0.6f) oCirc(A.front + P.d * p * 12, A.fy - p * 8, 2 + (int)(p * 5), { 225, 235, 245 });
  }
  if (weather == W_HOT) {                                              // sweat drop
    float p = fmodf(nowS * 0.8f, 1.0f);
    fCirc(A.hx - P.d * 12, A.top + 6 + p * 12, 2, { 120, 200, 255 });
  }
  if (eat && random(100) < 22) {                                       // crumbs
    spawnFx(FX_CRUMB, wX(A.front), wY(A.fy + 2), P.d * random(5, 30), -random(10, 50), 0.5f, { 196, 138, 78 });
  }
  if (dizzy) {                                                         // stars circling its head
    for (int i = 0; i < 3; i++) {
      float a = nowS * 5 + i * 2.094f;
      drawStar(A.hx + cosf(a) * 11, A.top - 5 + sinf(a) * 3, 2, { 255, 226, 110 });
    }
  } else if (grumpy) {                                                 // a little storm cloud
    Col dark = { 70, 72, 90 };
    float gx = A.hx - P.d * 2, gy = A.top - 10 + sinf(nowS * 5) * 1.5f;
    fCirc(gx - 4, gy, 3.5f, dark); fCirc(gx + 1, gy - 2, 4.5f, dark); fCirc(gx + 6, gy, 3.5f, dark);
  } else if (now < bubbleUntil && !gameOn && now >= sayUntil) {     // (its speech bubble wins over a thought bubble)
    drawBubble(A, P.d, bubbleIcon);
  }
  scaleOff();
}

// ---------- Weather + sky ----------
void scatterParticles() {
  for (int i = 0; i < NPART; i++) {
    parts[i].x = random(0, 250);
    parts[i].y = random(0, 215);
    parts[i].v = random(60, 141) / 100.0f;
  }
}

void setWeather(Weather w) {
  if (!demoMode && haveWx && w != weather) happened(EV_WX, (int)w);
  weather = w;
  scatterParticles();
  nextFlashAt = millis() + 1200;
  showLabel(WX_NAME[w]);
  Serial.printf("Weather -> %s\n", WX_NAME[w]);
}

void setScene(int s) {
  scene = s % SC_COUNT;
  sceneSel = scene + 1;                    // picking by hand turns off "match my location"
  prefs.putUChar("sceneSel", (uint8_t)sceneSel);
  pet.x = 120; pet.mode = P_IDLE; pet.nextAt = 0;
  petInside = false; doorAnim = 0;
  snowAmt = 0; wetAmt = 0;
  prefs.putUChar("scene", (uint8_t)scene);
  showLabel(SCENE_NAME[scene]);
  Serial.printf("Scene -> %s\n", SCENE_NAME[scene]);
}

void setPet(int k) {
  petKind = k % PK_COUNT;
  prefs.putUChar("pet", (uint8_t)petKind);
  showLabel(PET_NAME[petKind]);
  Serial.printf("Creature -> %s\n", PET_NAME[petKind]);
}

void updateSky(float dt) {
  for (int i = 0; i < SKY_N - 1; i++) {
    if (dayHour >= SKY[i].h && dayHour <= SKY[i + 1].h) {
      float t = (dayHour - SKY[i].h) / (SKY[i + 1].h - SKY[i].h);
      skyTop = blend(SKY[i].top, SKY[i + 1].top, t);
      skyBot = blend(SKY[i].bot, SKY[i + 1].bot, t);
      break;
    }
  }
  dayAmt = smooth(5.5f, 7.5f, dayHour) * (1.0f - smooth(17.5f, 19.5f, dayHour));

  Col tc = { 120, 130, 145 }; float ta = 0, ca = 0;
  switch (weather) {
    case W_CLOUDY: ta = 0.45f; ca = 1; break;
    case W_RAIN:   ta = 0.65f; ca = 1; tc = { 95, 105, 125 }; break;
    case W_STORM:  ta = 0.80f; ca = 1; tc = { 60, 64, 82 }; break;
    case W_SNOW:   ta = 0.55f; ca = 1; tc = { 200, 205, 215 }; break;
    case W_FOG:    ta = 0.60f; tc = { 190, 195, 200 }; break;
    case W_WIND:   ta = 0.10f; break;
    case W_DUST:   ta = 0.70f; tc = { 205, 160, 100 }; break;
    case W_HOT:    ta = 0.22f; tc = { 255, 200, 120 }; break;
    case W_COLD:   ta = 0.25f; tc = { 170, 200, 235 }; break;
    default: break;
  }
  tc = lit(tc, dayAmt);
  tintCol  = blend(tintCol, tc, 0.05f);
  tintAmt  = lerpf(tintAmt, ta, 0.05f);
  cloudAmt = lerpf(cloudAmt, ca, 0.04f);
  skyTop = blend(skyTop, tintCol, tintAmt);
  skyBot = blend(skyBot, tintCol, tintAmt * 0.85f);

  snowAmt = clamp01(snowAmt + (weather == W_SNOW ? dt / 8.0f : -dt / 10.0f));
  bool raining = (weather == W_RAIN || weather == W_STORM);
  wetAmt = clamp01(wetAmt + (raining ? dt / 4.0f : -dt / 12.0f));
  snowCol = lit({ 238, 242, 250 }, dayAmt);
}

void drawSky(unsigned long now) {
  bool flash = now < flashUntil;
  for (int y = 0; y < WORLD; y += 4) {
    Col c = skyAt(y);
    if (flash) c = blend(c, C_WHITE, 0.55f);
    if (!drawOff) canvas.fillRect(0, y, WORLD, 4, c565(c));
  }
  float starVis = (1.0f - dayAmt) * (1.0f - cloudAmt);
  if (starVis > 0.05f) {
    for (int i = 0; i < 28; i++) {
      float tw = starVis * (0.55f + 0.45f * sinf(nowS * 2.0f + i * 1.7f));
      if (!drawOff) canvas.drawPixel(starX[i], starY[i], c565(blend(skyAt(starY[i]), { 255, 255, 240 }, tw)));
    }
  }
  drawShootingStar();
  // Sun (6:00-18:00) and moon (18:00-6:00) ride the same arc
  float sunP = (dayHour - 6.0f) / 12.0f;
  if (sunP > -0.05f && sunP < 1.05f && cloudAmt < 0.6f) {
    float sx = 120 - 105 * cosf(sunP * PI), sy = 158 - 120 * sinf(sunP * PI);
    float r = (weather == W_HOT) ? 20 : 14;
    if (weather == W_HOT) fCirc(sx, sy, r + 5, blend(skyAt(sy), { 255, 190, 80 }, 0.5f));
    else if (polish >= 1) {                              // (v0.11.16) a glow round the sun
      fCirc(sx, sy, r + 10, blend(skyAt(sy), { 255, 240, 170 }, 0.14f));
      fCirc(sx, sy, r + 5, blend(skyAt(sy), { 255, 236, 150 }, 0.32f));
    }
    fCirc(sx, sy, r, { 255, 222, 96 });
  }
  if ((dayHour >= 18.0f || dayHour <= 6.0f) && cloudAmt < 0.6f) {
    float moonP = (dayHour >= 18.0f ? dayHour - 18.0f : dayHour + 6.0f) / 12.0f;
    float mx = 120 - 105 * cosf(moonP * PI), my = 158 - 120 * sinf(moonP * PI);
    Col behind = skyAt(my);
    if (polish >= 1) { behind = blend(behind, { 236, 236, 214 }, 0.07f); fCirc(mx, my, 15, behind); }   // (v0.11.16) and, fainter, round the moon
    fCirc(mx, my, 11, { 236, 236, 214 });
    fCirc(mx + 5, my - 3, 9, behind);      // carve a crescent
  }
}

void drawClouds(float dt) {
  if (cloudAmt < 0.03f) return;
  bool dark = (weather == W_RAIN || weather == W_STORM);
  Col cc = dark ? Col{ 92, 98, 116 } : Col{ 238, 240, 246 };
  Col col = lit(cc, fmaxf(dayAmt, 0.25f));
  float drift = (weather == W_STORM) ? 22 : 7;
  for (int i = 0; i < 3; i++) {
    clouds[i].x += drift * dt;
    if (clouds[i].x > 290) clouds[i].x = -50;
    float x = clouds[i].x, y = clouds[i].y - (1.0f - cloudAmt) * 100, s = clouds[i].s;
    if (polish >= 2) fRR(x - 26 * s, y + 8 * s, 54 * s, 12 * s, 6 * s, blend(col, dark ? Col{ 30, 34, 50 } : Col{ 150, 164, 196 }, 0.3f));   // its underside
    fCirc(x - 16 * s, y + 4 * s, 12 * s, col);
    fCirc(x, y - 4 * s, 17 * s, col);
    fCirc(x + 18 * s, y + 3 * s, 13 * s, col);
    fRR(x - 28 * s, y + 4 * s, 58 * s, 13 * s, 6 * s, col);
  }
}

void drawLightning(unsigned long now) {
  if (weather != W_STORM) return;
  if (now > nextFlashAt) {
    flashUntil = now + 130;
    nextFlashAt = now + random(2500, 7000);
    boltX = random(50, 190);
  }
  if (now < flashUntil) {
    int x = boltX, y = 48;
    for (int i = 0; i < 5; i++) {
      int nx = x + ((i % 2) ? -10 : 13), ny = y + 22;
      if (!drawOff) canvas.drawLine(x, y, nx, ny, TFT_WHITE);
      if (!drawOff) canvas.drawLine(x + 1, y, nx + 1, ny, TFT_WHITE);
      x = nx; y = ny;
    }
  }
}

void drawGround() {
  Col ground, wet;
  switch (scene) {
    case SC_NORTHWEST: ground = { 92, 150, 84 };   wet = { 58, 104, 62 };   break;
    case SC_BEACH:     ground = { 236, 212, 160 }; wet = { 176, 150, 112 }; break;
    case SC_CITY:      ground = { 156, 158, 168 }; wet = { 96, 100, 114 };  break;
    default:           ground = { 214, 168, 104 }; wet = { 120, 90, 60 };   break;
  }
  Col c = lite(ground);
  c = blend(c, lite(wet), wetAmt * 0.45f);
  c = blend(c, snowCol, snowAmt * 0.9f);
  band(groundFn, c);
  groundCol = c;
  if (polish >= 1) { groundLine(); groundDepth(); }
  if (polish >= 2) groundDetails();
}

void drawParticles(float dt) {
  float t = nowS;
  switch (weather) {
    case W_RAIN:
    case W_STORM: {
      uint16_t c = c565({ 170, 200, 255 });
      float fall = (weather == W_STORM) ? 520 : 400;
      for (int i = 0; i < NPART; i++) {
        Particle& p = parts[i];
        p.y += fall * p.v * dt; p.x -= 70 * dt;
        if (p.y > 215) { p.y = random(-30, 0); p.x = random(0, 270); }
        if (!drawOff) canvas.drawLine((int)p.x, (int)p.y, (int)p.x + 2, (int)p.y - 7, c);
      }
      break;
    }
    case W_SNOW: {
      for (int i = 0; i < NPART; i++) {
        Particle& p = parts[i];
        p.y += 38 * p.v * dt; p.x += sinf(t * 1.3f + i) * 14 * dt;
        if (p.y > 215) { p.y = random(-20, 0); p.x = random(0, 240); }
        if (!drawOff) canvas.fillCircle((int)p.x, (int)p.y, (i % 3 == 0) ? 2 : 1, TFT_WHITE);
      }
      break;
    }
    case W_WIND: {
      uint16_t c = c565({ 235, 240, 245 });
      for (int i = 0; i < 14; i++) {
        Particle& p = parts[i];
        p.x += 240 * p.v * dt;
        if (p.x > 260) { p.x = random(-60, -10); p.y = random(30, 200); }
        if (!drawOff) canvas.drawFastHLine((int)p.x, (int)(p.y + sinf(t * 3 + i) * 3), 16, c);
      }
      break;
    }
    case W_DUST: {
      uint16_t c = c565(lit({ 232, 196, 140 }, fmaxf(dayAmt, 0.4f)));
      for (int i = 0; i < NPART; i++) {
        Particle& p = parts[i];
        p.x += 150 * p.v * dt; p.y += sinf(t * 2 + i) * 10 * dt;
        if (p.x > 250) { p.x = random(-30, 0); p.y = random(40, 210); }
        if (!drawOff) canvas.fillRect((int)p.x, (int)p.y, (i % 4 == 0) ? 3 : 2, 2, c);
      }
      break;
    }
    case W_FOG: {
      // Soft drifting fog banks, see-through, thick in the middle and thin at the edges.
      // (v0.3 used a dot pattern here; on this screen the picture is stretched, which would turn dots into stripes.)
      Col fc = lit({ 214, 218, 224 }, fmaxf(dayAmt, 0.3f));
      int fr = (int)fc.r, fg = (int)fc.g, fb = (int)fc.b;
      for (int i = 0; i < 6; i++) {
        int rx = 52 + (i * 13) % 26;
        int ry = 14 + (i * 7) % 10;
        float speed = 5.0f + (i % 3) * 3.0f;
        int bx = (int)fmodf(i * 67.0f + t * speed, 360.0f) - 60;
        int by = 122 + (i * 29) % 78 + (int)(sinf(t * 0.5f + i) * 3);
        for (int dy = -ry; dy <= ry; dy++) {
          int py = by + dy;
          if (py < 0 || py >= WORLD) continue;
          float fy = (float)dy / ry;
          for (int dx = -rx; dx <= rx; dx++) {
            int px = bx + dx;
            if (px < 0 || px >= WORLD) continue;
            float fxn = (float)dx / rx;
            float a = (1.0f - (fxn * fxn + fy * fy)) * 0.62f;
            if (a <= 0) continue;
            blendPx(px, py, fr, fg, fb, (int)(a * 255));
          }
        }
      }
      break;
    }
    case W_HOT: {
      uint16_t c = c565({ 255, 236, 190 });
      for (int row = 0; row < 3; row++) {
        int y0 = 150 + row * 7;
        for (int x = 24; x < 216; x += 2)
          if (!drawOff) canvas.drawPixel(x, y0 + (int)(sinf(x * 0.15f + t * 4.0f + row) * 2), c);
      }
      break;
    }
    default: break;
  }
}

// ---------- Sound (off until switched on in the menu) ----------
void beep(uint16_t hz, uint16_t ms) {
  if (!soundOn || !spkOK || !noteQ) return;
  Note n = { hz, ms };
  if (xQueueSend(noteQ, &n, 0) == pdTRUE) {
    unsigned long base = millis();
    if (soundBusyUntil > base) base = soundBusyUntil;
    soundBusyUntil = base + ms + 150;       // the mic ignores our own noises
  }
}
void sfxBoop()   { beep(880, 45); beep(1320, 70); }
void sfxPurr()   { beep(660, 40); beep(784, 40); beep(660, 40); beep(784, 60); }
void sfxMunch()  { for (int i = 0; i < 4; i++) { beep(240, 45); beep(0, 90); } }
void sfxJingle() { beep(523, 90); beep(659, 90); beep(784, 90); beep(1047, 180); }
void sfxJump()   { beep(620, 35); beep(830, 45); }
void sfxPoint()  { beep(1175, 50); }
void sfxHit()    { beep(196, 90); beep(147, 160); }
void sfxYawn()   { beep(620, 90); beep(520, 90); beep(415, 140); }
void sfxGrump()  { beep(196, 120); beep(165, 200); }
void sfxDizzy()  { beep(988, 60); beep(784, 60); beep(587, 60); beep(440, 60); beep(330, 110); }
void sfxCatch()  { beep(784, 50); beep(1047, 90); }

// Runs on its own so a sound never makes the picture stutter
void soundTask(void* arg) {
  (void)arg;
  static int16_t buf[512];                  // 256 stereo samples
  float phase = 0;
  for (;;) {
    Note n;
    if (xQueueReceive(noteQ, &n, portMAX_DELAY) != pdTRUE) continue;
    int total = (int)n.ms * SPK_RATE / 1000, done = 0;
    float step = 6.2832f * n.hz / SPK_RATE;
    while (done < total) {
      int cnt = total - done;
      if (cnt > 256) cnt = 256;
      for (int i = 0; i < cnt; i++) {
        int k = done + i;
        float env = 1.0f;                   // short fade in and out so notes do not click
        if (k < 130) env = k / 130.0f;
        if (total - k < 130) env = (total - k) / 130.0f;
        int16_t s = n.hz ? (int16_t)(sinf(phase) * 7000.0f * env) : 0;
        phase += step;
        if (phase > 6.2832f) phase -= 6.2832f;
        buf[i * 2] = s; buf[i * 2 + 1] = s;
      }
      spk.write((uint8_t*)buf, (size_t)cnt * 4);
      done += cnt;
    }
    if (uxQueueMessagesWaiting(noteQ) == 0) {   // finish on silence
      memset(buf, 0, sizeof(buf));
      spk.write((uint8_t*)buf, sizeof(buf));
      spk.write((uint8_t*)buf, sizeof(buf));
    }
  }
}

// ---------- Care: needs, XP, levels ----------
void saveCare() {
  prefs.putFloat("food", needFood);
  prefs.putFloat("fun", needFun);
  prefs.putFloat("love", needLove);
  prefs.putFloat("xp", xpF);
  prefs.putUChar("hat", hatSel);
  prefs.putBool("sound", soundOn);
  prefs.putUShort("best", bestScore);
  prefs.putFloat("pxp", playXpToday);
  prefs.putUChar("pfirst", playFirsts);
  prefs.putShort("pday", (int16_t)lastDayOfYear);
  if (timeOK) {
    lastSeenEpoch = (uint32_t)time(nullptr);
    prefs.putULong("seen", lastSeenEpoch);
    if (!bornEpoch) bornEpoch = lastSeenEpoch;
    prefs.putULong("born", bornEpoch);
  }
  diarySave(true);
}

int levelFor(float points) {
  int lv = 1;
  for (int i = 1; i < LEVEL_N; i++) if (points >= LEVEL_XP[i]) lv = i + 1;
  return lv;
}

void addXp(float points) {
  xpF += points;
  int lv = levelFor(xpF);
  if (lv > level) {
    level = lv;
    happened(EV_LEVEL, level);
    char msg[40];
    if (level < 21 && REWARD[level][0]) snprintf(msg, sizeof(msg), "Level %d! %s", level, REWARD[level]);
    else snprintf(msg, sizeof(msg), "Level %d!", level);
    showLabelFor(msg, 3500);
    confetti(pet.x, petTopY());
    sfxJingle();
    saveCare();
  }
}

// Raise a need. XP comes from how much it actually went up, so topping off a full meter earns nothing.
void gainNeed(float& need, float amount) {
  float before = need;
  need = fminf(100.0f, need + amount);
  addXp((need - before) * CARE_XP);
}

// XP for playing, whether or not a meter went up. Each kind of play pays a bonus the first time each day.
// Any one kind of play only pays so much a day, and so does play as a whole, so levels take days rather
// than an afternoon and it pays to do a bit of everything. Past the allowance the hearts and hops still
// happen; they just stop counting.
void playXp(int kind, float points) {
  float room = PLAY_XP_PER_DAY - playXpToday;
  if (room <= 0) return;
  points = fminf(points, PLAY_XP_PER_KIND - playKindXp[kind]);
  if (points < 0) points = 0;
  playKindXp[kind] += points;
  if (kind < PLAY_KINDS && !(playFirsts & (1 << kind))) {              // first time today for this kind of play
    playFirsts |= (uint8_t)(1 << kind);
    points += FIRST_PLAY_BONUS;
    burst(FX_STAR, pet.x, petTopY(), 4, { 255, 226, 110 });
  }
  if (points <= 0) return;
  if (points > room) points = room;
  playXpToday += points;
  addXp(points);
}

// The clock just got set: account for the time the toy was switched off.
void applyTimeAway() {
  if (offlineApplied || !timeOK) return;
  offlineApplied = true;
  uint32_t nowE = (uint32_t)time(nullptr);
  if (!bornEpoch) { bornEpoch = nowE; prefs.putULong("born", bornEpoch); }
  if (lastSeenEpoch && nowE > lastSeenEpoch) {
    float days = (nowE - lastSeenEpoch) / 86400.0f;
    if (days > 21) days = 21;
    needFood = fmaxf(0.0f, needFood - FOOD_PER_DAY * days);
    needFun  = fmaxf(0.0f, needFun - FUN_PER_DAY * days);
    needLove = fmaxf(0.0f, needLove - LOVE_PER_DAY * days);
    Serial.printf("Away for %.1f days. Food %.0f, Fun %.0f, Love %.0f\n", days, needFood, needFun, needLove);
  }
  diaryClockSet();                                       // the clock is known now: put this run's guessed times right
}

// Every unit is a little different. Its chip ID decides how lively it is, the weather it loves, and its habit.
// (Before v0.9.1 the chip ID was mixed too weakly: units share their first three address bytes, so they came out
// nearly the same. A full 64-bit mixer now spreads them evenly: a third each Mellow, Steady and Peppy.)
uint64_t mix64(uint64_t z) {                             // splitmix64's finalizer
  z += 0x9E3779B97F4A7C15ULL;
  z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31);
}
void makePersonality() {
  persHash = mix64(ESP.getEfuseMac());
  const float base[3] = { 0.85f, 0.98f, 1.13f };       // Mellow 0.85-0.95, Steady 0.98-1.08, Peppy 1.13-1.23
  pep = base[persHash % 3] + ((persHash >> 8) % 11) / 100.0f;
  quirk = (int)((persHash >> 16) % 5);
}
// The weather it loves. Never one its scene hardly ever gets: no snow lover in the desert or at the beach,
// no heat lover in the northwest forest. So it can change if the scene does.
Weather favWeatherNow() {
  const Weather favs[7] = { W_CLEAR, W_RAIN, W_SNOW, W_WIND, W_CLOUDY, W_FOG, W_HOT };
  int i = (int)((persHash >> 24) % 7);
  for (int step = 0; step < 7; step++) {
    Weather w = favs[(i + step * (1 + (int)((persHash >> 40) % 6))) % 7];
    if (w == W_SNOW && (scene == SC_DESERT || scene == SC_BEACH)) continue;
    if (w == W_HOT && scene == SC_NORTHWEST) continue;
    return w;
  }
  return W_CLEAR;
}
const char* favWord() {
  switch (favWeatherNow()) {
    case W_CLEAR: return "sun";
    case W_CLOUDY: return "clouds";
    case W_HOT: return "heat";
    default: return WX_NAME[favWeatherNow()];
  }
}
const char* pepWord() { return pep < 0.97f ? "Mellow" : (pep < 1.12f ? "Steady" : "Peppy"); }

// ---------- Bedtime ----------
bool isBedtime() { return dayHour >= BEDTIME_HOUR || dayHour < WAKE_HOUR; }
void stayUp(unsigned long now) {                       // someone is here: stay up a while longer
  unsigned long until = now + STAY_UP_MIN * 60000UL;
  if (isBedtime() && until > awakeUntil) awakeUntil = until;
}

// ---------- Reactions ----------
void startHop(float height) { if (hopT < 0 && !gameOn) { hopT = 0; hopHeight = height; } }

void updateHop(float dt) {
  if (hopT < 0) return;
  hopT += dt / 0.36f;
  if (hopT >= 1) { hopT = -1; petLift = 0; }
  else petLift = hopHeight * 4 * hopT * (1 - hopT);
}

void doBoop(unsigned long now) {
  if (petAsleep()) {                                  // poked awake: it stirs, then dozes off again
    stayUp(now);
    sfxYawn();
    return;
  }
  if (now < grumpyUntil) {                            // still sulking
    spawnFx(FX_PUFF, pet.x, petTopY(), 0, -18, 0.6f, { 70, 72, 90 });
    return;
  }
  for (int i = 0; i < 4; i++) pokeAt[i] = pokeAt[i + 1];
  pokeAt[4] = now;
  if (pokeAt[0] && now - pokeAt[0] < 3200) {          // five pokes in about three seconds: grumpy
    grumpyUntil = now + 12000;
    happened(EV_GRUMPY);
    pet.dir = -pet.dir;
    for (int i = 0; i < 5; i++) pokeAt[i] = 0;
    sfxGrump();
    return;
  }
  startHop(9);
  spawnFx(FX_HEART, pet.x, petTopY(), 0, -26, 0.9f, { 236, 64, 100 });
  sfxBoop();
  happened(EV_BOOP); hintDid(H_BOOP);
  // now and then a boop gets a line back: one from the relay, or with none waiting, one of its own
  if ((talkTapN ? random(3) == 0 : (voiceOn && ownRand(3) == 0)) && now >= sayUntil) {
    char line[46];
    if (talkTapN ? popLine(talkTap, talkTapN, line, sizeof(line)) : ownLine(OWN_TAP, line, sizeof(line))) say(line, 3500);
  }
  gainNeed(needFun, 1.5f);
  gainNeed(needLove, 1.0f);
  playXp(PLAY_OTHER, 0.5f);
}

void doPet(unsigned long now) {                       // one stroke
  happened(EV_PET); hintDid(H_PET);
  if (now < grumpyUntil) { if (grumpyUntil > now + 1500) grumpyUntil = now + 1500; }   // petting calms it down
  spawnFx(FX_HEART, pet.x + random(-8, 9), petTopY(), random(-8, 9), -30, 1.0f, { 236, 64, 100 });
  if (millis() > soundBusyUntil) sfxPurr();
  gainNeed(needLove, 3.0f);
  playXp(PLAY_PET, 0.5f);
}

// A trick, picked at random. Until v0.11.5 this was the PWR button's job. PWR opens the menu now, so a trick is
// its own idea (ownTrickTick, further down); serial key q still asks for one. One it was asked for counts as
// play (a little Fun, a little XP, a line in the diary). One of its own is only something to watch.
void trickNow(unsigned long now, bool asked) {
  static int lastTrick = -1;
  if (now < trickBusyUntil || now < eatUntil || now < dizzyUntil || gameOn || petInside) return;
  if (now < grumpyUntil) {                            // sulking: no tricks
    if (asked) spawnFx(FX_PUFF, pet.x, petTopY(), 0, -18, 0.6f, { 70, 72, 90 });
    return;
  }
  trickBusyUntil = now + 1600;
  if (asked) happened(EV_TRICK);
  int kinds = level >= LV_FLIP ? 6 : 5;               // level 6 adds the flip
  int t = (int)random(kinds);
  if (t == lastTrick) t = (t + 1) % kinds;            // never the same one twice running
  lastTrick = t;
  switch (t) {
    case 0: spinUntil = now + 1100; sfxPoint(); break;                                             // a spin
    case 1: startHop(18); burst(FX_STAR, pet.x, petTopY(), 6, { 255, 226, 110 }); sfxJump(); break;   // a big jump
    case 2: danceUntil = now + 3000; sfxDance(); break;                                           // a little dance
    case 3:                                                                                        // blows kisses
      for (int i = 0; i < 5; i++) spawnFx(FX_HEART, pet.x + random(-10, 11), petTopY(), random(-14, 15), -34, 1.1f, { 236, 64, 100 });
      sfxPurr();
      break;
    case 5: startHop(24); spinUntil = now + 700; burst(FX_STAR, pet.x, petTopY(), 8, { 255, 226, 110 }); sfxJump(); break;   // a flip
    default: startHop(10); confetti(pet.x, petTopY()); sfxCatch(); break;                          // party popper
  }
  gotoUntil = 0;
  if (!asked) return;
  gainNeed(needFun, 1.0f);
  playXp(PLAY_OTHER, 0.5f);
}
void doTrick(unsigned long now) { trickNow(now, true); }

// A trick of its own, now and then, for someone who is there: it is happy, it was touched in the last five
// minutes, and nothing else is going on. Every three to six minutes at most.
#define TRICK_OWN_MIN_S   180
#define TRICK_OWN_MAX_S   360
#define TRICK_OWN_NEAR_MS 300000UL
bool ownTricksOn = true;                      // (the desktop rig switches this off for checks that are about other things)
unsigned long nextOwnTrickAt = 0;
void ownTrickTick(unsigned long now, bool idle) {
  if (!nextOwnTrickAt) nextOwnTrickAt = now + (unsigned long)random(TRICK_OWN_MIN_S, TRICK_OWN_MAX_S + 1) * 1000UL;
  if (now < nextOwnTrickAt) return;
  bool watched = everSetUp && now - lastTouchAt < TRICK_OWN_NEAR_MS;
  bool clear = idle && mood == M_HAPPY && !petAsleep() && !petInside && !hideState && waveT < 0 && now >= sayUntil && now >= labelUntil;
  if (!ownTricksOn || !watched || !clear) { nextOwnTrickAt = now + 20000UL; return; }   // not now: look again in a while
  nextOwnTrickAt = now + (unsigned long)random(TRICK_OWN_MIN_S, TRICK_OWN_MAX_S + 1) * 1000UL;
  trickNow(now, false);
}

void gameJump();                              // defined further down, with the hop game

// A short press of the PWR button, the one button you can reach once it is in its case.
// In the world it opens the menu (v0.11.5; it used to do a trick). On any other screen it goes home.
// In the hop game it is still the jump button. Held for two seconds it switches off.
void leaveVisit(unsigned long now);            // defined further down, with the visit's screens
void leaveMeet(unsigned long now);             // and with the meeting place
void leaveTtt(unsigned long now);              // and with the game board
void pwrTap(unsigned long now) {
  bool wasAsleep = petAsleep();
  friendTrySoon(now, true);
  lastTouchAt = now;
  logTouches++;
  stayUp(now);
  if (ui == UI_VISIT) { leaveVisit(now); return; }    // (v0.11.20) from a friend's house or the meeting place it goes home the proper way,
  if (ui == UI_MEET) { leaveMeet(now); return; }      // so the visit is sent and the place is told it has left
  if (ui == UI_TTT) { leaveTtt(now); return; }        // (v0.11.22) and from the game board the way it came: to the friend's page, or the world
  if (ui != UI_WORLD) { ui = UI_WORLD; return; }      // closes a card or the menu
  if (gameOn) { gameJump(); return; }                 // in the hop game it is a jump button
  if (wasAsleep) sfxYawn();                           // (it also wakes it, and out it comes)
  ui = UI_MENU; menuPage = 0; uiUntil = now + MENU_OPEN_MS;
}

void doShake(unsigned long now) {
  if (gameOn) return;
  stayUp(now);
  dizzyUntil = now + 3200;
  happened(EV_DIZZY);
  sfxDizzy();
  shakeTimes[0] = shakeTimes[1]; shakeTimes[1] = shakeTimes[2]; shakeTimes[2] = now;
  if (shakeTimes[0] && now - shakeTimes[0] < 25000) { grumpyUntil = now + 3200 + 12000; shakeTimes[0] = shakeTimes[1] = shakeTimes[2] = 0; }
  else gainNeed(needFun, 1.0f);
}

// ---------- Toys: snack and ball ----------
void dropTreat(bool bolt, unsigned long now) {
  if (treat.on) return;
  float side = random(2) ? 1.0f : -1.0f;
  treat.on = true; treat.landed = false; treat.bolt = bolt;
  treat.x = clampf(pet.x + side * random(22, 40), 44, 196);
  treat.y = 24; treat.vy = 0; treat.at = now;
}

void throwBall(float x, float y, float vx, float vy, unsigned long now) {
  ball.on = true;
  ball.x = clampf(x, 40, 200);
  ball.y = fminf(y, groundY(ball.x) - 6);
  ball.vx = vx; ball.vy = vy; ball.at = now;
}

void updateToys(float dt, unsigned long now) {
  if (treat.on) {
    if (!treat.landed) {
      treat.vy += 300 * dt; treat.y += treat.vy * dt;
      float gy = groundY(treat.x) - 4;
      if (treat.y >= gy) { treat.y = gy; treat.landed = true; }
    }
    if (now - treat.at > 25000) treat.on = false;      // nobody came for it
  }
  if (ball.on) {
    ball.vy += 320 * dt;
    ball.x += ball.vx * dt; ball.y += ball.vy * dt;
    if (ball.x < 36)  { ball.x = 36;  ball.vx = -ball.vx * 0.6f; }
    if (ball.x > 204) { ball.x = 204; ball.vx = -ball.vx * 0.6f; }
    float gy = groundY(ball.x) - 4;
    if (ball.y > gy) {
      ball.y = gy;
      ball.vy = -ball.vy * 0.55f;
      if (fabsf(ball.vy) < 28) ball.vy = 0;
      ball.vx *= 0.82f;
    }
    if (ball.y >= gy - 0.5f) ball.vx *= (1.0f - fminf(1.0f, 1.4f * dt));   // rolling to a stop
    if (now - ball.at > 14000) { ball.on = false; spawnFx(FX_PUFF, ball.x, ball.y, 0, -10, 0.5f, C_WHITE); }
  }
}

void drawTreat() {
  if (!treat.on) return;
  if (treat.bolt) {                                    // a charging snack: a little lightning bolt
    Col y = { 255, 222, 80 };
    fTri(treat.x + 2, treat.y - 8, treat.x - 4, treat.y, treat.x + 1, treat.y, y);
    fTri(treat.x - 1, treat.y - 1, treat.x + 4, treat.y - 1, treat.x - 2, treat.y + 6, y);
  } else drawCookie(treat.x, treat.y, 4);
}

void drawBall() {
  if (!ball.on) return;
  { float up = fmaxf(0.0f, groundY(ball.x) - 4 - ball.y); groundShadow(ball.x, 4.5f / (1.0f + up / 30.0f), 1.6f); }
  fCirc(ball.x, ball.y, 4, gear({ 240, 70, 70 }));
  float a = ball.x * 0.25f;
  ln(ball.x - cosf(a) * 4, ball.y - sinf(a) * 4, ball.x + cosf(a) * 4, ball.y + sinf(a) * 4, gear(C_WHITE));
}

// ---------- The hop game: tap to jump over what rolls by ----------
void startGame(unsigned long now) {
  gameOn = true; gameScore = 0; gameLives = 3; gameSpeed = 80; jumpV = 0; petLift = 0; hopT = -1;
  petInside = false; doorAnim = 0;
  for (int i = 0; i < 3; i++) obst[i].on = false;
  nextObstAt = now + 1500; gameOverAt = 0; hurtUntil = 0;
  ui = UI_WORLD; ball.on = false; treat.on = false;
  eatUntil = 0; dizzyUntil = 0; grumpyUntil = 0; gotoUntil = 0;
  awakeUntil = now + 180000UL;
  showLabelFor("Tap to hop!", 2000);
}

void endGame(unsigned long now) {
  gameOn = false; petLift = 0; jumpV = 0;
  awakeUntil = 0;
  stayUp(now);
  pet.mode = P_IDLE; pet.nextAt = now + 2000;
  happened(EV_GAME, gameScore);
  if (gameScore > bestScore) { bestScore = (uint16_t)gameScore; happened(EV_BEST, gameScore); }
  int funGain = 6 + gameScore * 2;
  if (funGain > 30) funGain = 30;
  gainNeed(needFun, (float)funGain);
  int bonus = gameScore / 2;                           // XP for playing; counts toward the day's play allowance
  if (bonus > 8) bonus = 8;
  playXp(PLAY_GAME, (float)bonus);
  saveCare();
}

void gameJump() {
  if (gameOverAt || petLift > 0.5f) return;
  jumpV = 165;
  sfxJump();
}

void updateGame(float dt, unsigned long now) {
  if (gameOverAt) { if (now > gameOverAt) endGame(now); return; }
  pet.x += (72 - pet.x) * fminf(1.0f, dt * 6);
  pet.dir = 1; pet.mode = P_WALK;
  if (petLift > 0 || jumpV > 0) {
    petLift += jumpV * dt; jumpV -= 520 * dt;
    if (petLift <= 0) { petLift = 0; jumpV = 0; }
  }
  if (now > nextObstAt) {
    for (int i = 0; i < 3; i++) {
      if (obst[i].on) continue;
      obst[i].on = true; obst[i].scored = false; obst[i].x = 262;
      break;
    }
    nextObstAt = now + (unsigned long)(random(1200, 2100) * 80.0f / gameSpeed);
  }
  for (int i = 0; i < 3; i++) {
    Obstacle& o = obst[i];
    if (!o.on) continue;
    o.x -= gameSpeed * dt;
    if (o.x < -12) { o.on = false; continue; }
    if (!o.scored && fabsf(o.x - pet.x) < 13 && petLift < 9) {          // bonk
      o.on = false;
      gameLives--;
      hurtUntil = now + 500;
      sfxHit();
      burst(FX_STAR, pet.x + 8, petMidY(), 5, { 255, 226, 110 });
      if (gameLives <= 0) {
        gameOverAt = now + 2800;
        int best = gameScore > bestScore ? gameScore : bestScore;
        char msg[40];
        snprintf(msg, sizeof(msg), "Score %d  Best %d", gameScore, best);
        showLabelFor(msg, 2800);
      }
    } else if (!o.scored && o.x < pet.x - 12) {                        // cleared it
      o.scored = true;
      gameScore++;
      if (gameSpeed < 170) gameSpeed += 4;
      sfxPoint();
    }
  }
}

void drawObstacles() {
  if (!gameOn) return;
  Col body, mark;
  switch (scene) {
    case SC_NORTHWEST: body = { 132, 88, 54 };   mark = { 196, 150, 100 }; break;   // log
    case SC_BEACH:     body = { 250, 250, 250 }; mark = { 240, 90, 90 };   break;   // beach ball
    case SC_CITY:      body = { 50, 52, 62 };    mark = { 170, 174, 186 }; break;   // tire
    default:           body = { 170, 126, 72 };  mark = { 110, 78, 44 };   break;   // tumbleweed
  }
  for (int i = 0; i < 3; i++) {
    if (!obst[i].on) continue;
    float x = obst[i].x, y = groundY(x) - 7, a = -x / 7.0f;
    fCirc(x, y, 8, gear(C_INK));                          // dark rim so it stands out on any ground
    fCirc(x, y, 7, gear(body));
    for (int k = 0; k < 2; k++) {
      float b = a + k * 1.5708f;
      lnThick(x - cosf(b) * 6, y - sinf(b) * 6, x + cosf(b) * 6, y + sinf(b) * 6, gear(mark));
    }
    fCirc(x, y, 2, gear(mark));
  }
}

void drawGameHud(unsigned long now) {
  if (!gameOn) return;
  char num[8];
  snprintf(num, sizeof(num), "%d", gameScore);
  canvas.setFont(&fonts::Font4);
  canvas.setTextDatum(middle_center);
  int w = canvas.textWidth(num) + 22;
  if (w < 58) w = 58;
  fRR(120 - w / 2, 78, w, 44, 12, { 16, 20, 40 });        // score plate, clear of the sun and moon
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(num, 120, 93);
  for (int i = 0; i < 3; i++) {
    Col c = i < gameLives ? Col{ 236, 64, 100 } : Col{ 90, 92, 110 };
    drawHeart(106 + i * 14, 111, 3.5f, c);
  }
  if (now < hurtUntil) canvas.drawCircle(ri(pet.x), ri(petMidY()), 22, TFT_WHITE);
}

// ---------- Creature behavior ----------
void updatePet(float dt, unsigned long now) {
  bool night = isBedtime() && now > awakeUntil;      // asleep 10 pm to 6 am, unless someone is keeping it up
  if (ui == UI_VISIT || ui == UI_MEET || ui == UI_TTT) {   // (v0.11.20) away at a friend's house or the meeting place: the picture shows it there and awake,
    pet.mode = P_IDLE;                               // so at home nothing moves and it does not go to bed (asleep, the screen would dim under the visit)
                                                     // (v0.11.22: the same at the game board, where it is busy playing)
    if (now > nextBlinkAt) { blinkUntil = now + 140; nextBlinkAt = now + random(2000, 6000); }
    return;
  }
  if (ui == UI_HOUSE || hideState) {                 // looking into its room, or it is hiding: the room or the peek is the picture
    if (ui == UI_HOUSE) { petInside = true; doorAnim = 1; pet.x = doorX(); pet.mode = night ? P_SLEEP : P_HIDE; }
    else pet.mode = P_IDLE;
    if (now > nextBlinkAt) { blinkUntil = now + 140; nextBlinkAt = now + random(2000, 6000); }
    return;
  }
  float speed = 24 * pep;
  if (weather == W_HOT)   speed = 12;
  if (weather == W_WIND)  speed = 16;
  if (weather == W_STORM) speed = 42;
  if (petKind == PK_SQUATCH) speed *= 0.75f;
  if (mood <= M_GLUM) speed *= 0.7f;

  bool busy = now < eatUntil || now < dizzyUntil;
  bool sulking = now < grumpyUntil;
  bool wantDance = (danceKey || now < danceUntil) && !sulking;
  bool wantHome = night || weather == W_STORM;
  bool moved = false;

  // Something to run to: a snack, the ball, or a spot that was tapped
  bool chase = false; float chaseX = 0;
  if (!night && !busy && !sulking) {
    if (treat.on && treat.landed) { chase = true; chaseX = treat.x; }
    else if (ball.on)             { chase = true; chaseX = ball.x; }
    else if (now < gotoUntil)     { chase = true; chaseX = gotoX; }
  }

  // Home is indoors now: at bedtime and in storms it walks to its door and goes in. Anything else to do
  // (a touch after bedtime, a snack, the ball, a tapped spot, a shake) brings it back out.
  bool goHome = wantHome && !busy && !chase && !(wantDance && !night);
  if (!goHome && petInside) {
    petInside = false;
    pet.dir = -1;
    spawnFx(FX_PUFF, doorX(), groundY(doorX()) - 6, 0, -10, 0.5f, C_WHITE);
  }

  if (busy) {
    pet.mode = now < eatUntil ? P_EAT : P_DIZZY;
  } else if (chase) {
    float d = chaseX - pet.x;
    if (fabsf(d) > 3.5f) {
      pet.mode = P_WALK; pet.dir = d > 0 ? 1 : -1;
      pet.x += pet.dir * fmaxf(speed * 2.0f, 40.0f) * dt;
      moved = true;
    } else if (treat.on && treat.landed) {             // got the snack
      treat.on = false;
      eatUntil = now + 2400;
      happened(EV_SNACK, treat.bolt ? 1 : 0);
      sfxMunch();
      gainNeed(needFood, treat.bolt ? 10.0f : 12.0f);
      playXp(PLAY_SNACK, 1.0f);
    } else if (ball.on) {
      pet.mode = P_IDLE;
      if (ball.y > groundY(ball.x) - 16) {             // caught the ball
        ball.on = false;
        startHop(12);
        burst(FX_STAR, pet.x, petMidY() - 6, 6, { 255, 226, 110 });
        sfxCatch();
        gainNeed(needFun, 5.0f);
        playXp(PLAY_FETCH, 2.0f);
      }
    } else {                                           // reached the tapped spot
      gotoUntil = 0;
      pet.mode = P_IDLE; pet.nextAt = now + 2500;
    }
  } else if (wantDance && !night) {
    if (pet.mode != P_DANCE) happened(EV_DANCE);
    pet.mode = P_DANCE;
  } else if (wantHome) {
    if (!petInside && fabsf(pet.x - doorX()) > 2.0f) { pet.mode = P_WALK; pet.tx = doorX(); }
    else { petInside = true; pet.x = doorX(); pet.mode = night ? P_SLEEP : P_HIDE; }
  } else {
    if (pet.mode != P_IDLE && pet.mode != P_WALK) { pet.mode = P_IDLE; pet.nextAt = now + 800; }
    if (pet.mode == P_IDLE && now > pet.nextAt && !sulking) {
      int roamChance = mood <= M_GLUM ? 45 : 70;       // mopes around less when glum
      if (random(100) < roamChance) { pet.mode = P_WALK; pet.tx = random((long)roamMin(), (long)roamMax() + 1); }
      else pet.nextAt = now + (unsigned long)(random(1000, 4000) / pep);
    }
  }

  if (pet.mode == P_WALK && !moved) {
    float d = pet.tx - pet.x;
    if (fabsf(d) < 1.5f) { pet.mode = P_IDLE; pet.nextAt = now + (unsigned long)(random(1500, 5000) / pep); }
    else { pet.dir = d > 0 ? 1 : -1; pet.x += pet.dir * speed * dt; }
  }
  pet.x = clampf(pet.x, 38, 202);
  doorAnim = clamp01(doorAnim + (petInside ? dt : -dt) / 0.4f);        // slips in or out of the door in under half a second

  if (now > nextBlinkAt) { blinkUntil = now + 140; nextBlinkAt = now + random(2000, 6000); }
}

// ---------- Care loop: needs drain, mood, thought bubbles, habits ----------
void careTick(float dt, unsigned long now) {
  static float drainS = 0;
  drainS += dt;
  if (drainS >= 60) {                                  // drain in one-minute steps
    float k = drainS / 86400.0f;
    drainS = 0;
    needFood = fmaxf(0.0f, needFood - FOOD_PER_DAY * k);
    needFun  = fmaxf(0.0f, needFun - FUN_PER_DAY * k);
    needLove = fmaxf(0.0f, needLove - LOVE_PER_DAY * k);
  }
  if (pet.mode == P_DANCE) {                                             // dancing to music is fun
    gainNeed(needFun, 0.6f * dt);
    danceXpS += dt;
    if (danceXpS >= 10) { danceXpS -= 10; playXp(PLAY_DANCE, 1.0f); }
  }
  if (micLevel > 0.30f && micLevel < MIC_DANCE_LEVEL && millis() > soundBusyUntil)
    needLove = fminf(100.0f, needLove + 0.01f * dt);                     // it likes hearing people nearby

  // Charging feeds it
  if (charging && needFood < 99.0f && now > nextChargeSnackAt) {
    nextChargeSnackAt = now + 30000;
    if (!petAsleep() && ui == UI_WORLD && !gameOn) dropTreat(true, now);
    else gainNeed(needFood, 10.0f);
  }

  // Mood: the average of the three needs, pulled down by the worst one
  float lowest = fminf(needFood, fminf(needFun, needLove));
  float m = 0.5f * (needFood + needFun + needLove) / 3.0f + 0.5f * lowest;
  if (weather == favWeatherNow()) m += 4;
  mood = m >= 88 ? M_HAPPY : (m >= NEED_SAD ? M_OKAY : (m >= 40 ? M_GLUM : M_SAD));

  bool freeNow = ui == UI_WORLD && !gameOn && now > eatUntil && now > dizzyUntil && now > grumpyUntil;
  bool idle = freeNow && (pet.mode == P_IDLE || pet.mode == P_WALK) && !ball.on && !treat.on;

  // Thought bubbles: what it wants. Dreams while asleep.
  if (freeNow && now > nextBubbleAt && now > bubbleUntil) {
    if (petAsleep()) {
      const Icon dreams[3] = { IC_FOOD, IC_FUN, IC_LOVE };
      bubbleIcon = dreams[random(3)];
      bubbleUntil = now + 4000;
      nextBubbleAt = now + random(20000, 45000);
    } else {
      Icon want = IC_NONE;
      if (batPresent && batPct < 15 && !charging) want = IC_BATTERY;
      else if (lowest < NEED_ASK) {
        want = (lowest == needFood) ? IC_FOOD : ((lowest == needFun) ? IC_FUN : IC_LOVE);
        if (mood <= M_GLUM && random(3) == 0) want = IC_SIGH;
      }
      if (want != IC_NONE) { bubbleIcon = want; bubbleUntil = now + 4500; }
      nextBubbleAt = now + (lowest < 40 ? random(20000, 35000) : (lowest < NEED_SAD ? random(35000, 60000) : random(60000, 110000)));
    }
  }

  // A birthday or gotcha day: confetti now and then, all day
  if (idle && now > nextPartyAt && (birthdayToday() || gotchaToday(nullptr))) {
    nextPartyAt = now + random(120000, 240000);
    startHop(10);
    confetti(pet.x, petTopY());
  }
  // Happy moments, and the one habit this unit has
  if (idle && now > nextJoyAt) {
    nextJoyAt = now + random(25000, 60000);
    if (mood == M_HAPPY || weather == favWeatherNow()) {
      startHop(7);
      spawnFx(weather == favWeatherNow() ? FX_HEART : FX_STAR, pet.x, petTopY(), 0, -24, 0.9f,
              weather == favWeatherNow() ? Col{ 236, 64, 100 } : Col{ 255, 226, 110 });
    }
  }
  ownTrickTick(now, idle);
  if (idle && now > nextQuirkAt && mood >= M_OKAY) {
    nextQuirkAt = now + (unsigned long)(random(40000, 90000) / pep);
    quirkUntil = now + 1100;
    if (quirk == 0) startHop(8);
    else if (quirk == 2) pet.dir = -pet.dir;
    else if (quirk == 3) danceUntil = now + 1400;                       // a little wiggle
    else if (quirk == 4) spawnFx(FX_HEART, pet.x + pet.dir * 10, petTopY(), pet.dir * 20, -20, 1.0f, { 236, 64, 100 });   // blows a kiss
  }

  // New day: the play XP allowance and the first-of-the-day bonuses start over.
  // With no clock (demo mode) a "day" is 24 hours of running.
  int mon, mday, yday, hour;
  bool newDay = false;
  if (localDate(mon, mday, yday, hour)) { if (yday != lastDayOfYear) { lastDayOfYear = yday; newDay = true; } }
  else if (now - playDayStartMs > 86400000UL) newDay = true;
  if (newDay) {
    playDayStartMs = now; playXpToday = 0; playFirsts = 0;
    for (int i = 0; i <= PLAY_KINDS; i++) playKindXp[i] = 0;
  }

  if (now > nextSaveAt) { nextSaveAt = now + 15UL * 60UL * 1000UL; saveCare(); }
}

// ---------- Birthdays ----------
// The owner's birthday comes from the setup page. The creature's "gotcha day" is the yearly anniversary of its Day 1.
bool birthdayToday() {
  int mon, mday, yday, hour;
  if (!bdayMonth || !localDate(mon, mday, yday, hour)) return false;
  if (mon == bdayMonth && mday == bdayDay) return true;
  return bdayMonth == 2 && bdayDay == 29 && mon == 2 && mday == 28;   // a leap-day birthday gets the 28th too
}
bool gotchaToday(int* years) {
  int mon, mday, yday, hour;
  if (!bornEpoch || !localDate(mon, mday, yday, hour)) return false;
  time_t b = (time_t)bornEpoch + utcOffset, n = time(nullptr) + utcOffset;
  struct tm tb, tn;
  gmtime_r(&b, &tb); gmtime_r(&n, &tn);
  if (tb.tm_mon != tn.tm_mon || tb.tm_mday != tn.tm_mday || tn.tm_year <= tb.tm_year) return false;
  if (years) *years = tn.tm_year - tb.tm_year;
  return true;
}
// "4/17", "04/17", "4-17" -> month and day. Anything else, or blank, clears it.
void parseBirthday(const String& t) {
  int m = 0, d = 0;
  if (sscanf(t.c_str(), "%d%*[/.-]%d", &m, &d) != 2 || m < 1 || m > 12 || d < 1 || d > 31) m = d = 0;
  bdayMonth = (uint8_t)m; bdayDay = (uint8_t)d;
  prefs.putUChar("bdM", bdayMonth); prefs.putUChar("bdD", bdayDay);
}

// ---------- The secret trick: tap, tap, hold on the creature ----------
void doSecret(unsigned long now) {
  petTapAt[0] = petTapAt[1] = 0;
  spinUntil = now + 900;
  startHop(16);
  blinkUntil = now + 300;
  for (int i = 0; i < 12; i++)                           // hearts rain down
    spawnFx(FX_HEART, random(50, 191), random(20, 60), random(-6, 7), random(30, 60), 1.8f, { 236, 64, 100 });
  showLabelFor("Secret trick!", 2500);
  sfxJingle();
  gainNeed(needLove, 3.0f);
  playXp(PLAY_OTHER, 1.0f);
}

// ---------- Level 7: the little buddy follows it around ----------
void updateBuddy(float dt, unsigned long now) {
  if (level < LV_BUDDY) return;
  float target;
  if (hideState) target = hideX;                         // it gives the hiding place away, a little
  else if (petInside) target = doorX() - 22;
  else target = pet.x - pet.dir * 20;
  target = clampf(target, 40, 200);
  float d = target - buddyX;
  bool moving = fabsf(d) > 2 && !(petAsleep() && petInside && fabsf(d) < 6);
  if (moving) {
    buddyDir = d > 0 ? 1 : -1;
    buddyX += buddyDir * fminf(fabsf(d), (fabsf(d) > 30 ? 34.0f : 18.0f) * dt);
    buddyLift = fabsf(sinf(nowS * 12)) * 2;
  } else buddyLift = 0;
}
void drawBuddy() {
  if (level < LV_BUDDY || gameOn) return;
  if (!(petAsleep() && petInside)) groundShadow(buddyX, 5.5f / (1.0f + buddyLift / 12.0f), 1.8f);
  drawBuddySprite(buddyX, groundY(buddyX) - buddyLift, buddyDir, petAsleep() && petInside);
}

// ---------- Hide and seek ----------
// Now and then, while someone is around (touched in the last 3 minutes, but not the last 15 seconds), it runs off
// and hides: round the side of its house, behind the tree (cactus, palm, lamp), or down below the bottom edge.
// Tap where it peeks out to find it. After 90 seconds it gives up and pops out.
float propX() { return scene == SC_DESERT ? 58 : (scene == SC_NORTHWEST ? 66 : (scene == SC_BEACH ? 44 : 52)); }
void endHide(unsigned long now, bool found) {
  hideState = 0;
  nextHideAt = now + random(10, 21) * 60000UL;
  pet.x = clampf(hideX, 40, 200);
  pet.mode = P_IDLE; pet.nextAt = now + 2500;
  startHop(found ? 14 : 9);
  if (found) {
    happened(EV_HIDE);
    confetti(pet.x, petTopY());
    sfxCatch();
    showLabelFor("Found me!", 2200);
    gainNeed(needFun, 4.0f);
    playXp(PLAY_OTHER, 2.0f);
  } else {
    showLabelFor("Peekaboo!", 2200);
    sfxBoop();
  }
}
void hideTick(unsigned long now) {
  if (hideState) {
    if (gameOn || ui == UI_HOUSE || ui == UI_VISIT || ui == UI_MEET || ui == UI_TTT || isBedtime() || weather == W_STORM) { hideState = 0; return; }   // (it cannot hide at home while it is out, or at the game board)
    if (now > hideUntil) endHide(now, false);
    return;
  }
  if (!nextHideAt) { nextHideAt = now + random(6, 13) * 60000UL; return; }
  if (now < nextHideAt || ui != UI_WORLD || gameOn || petInside || petAsleep() || isBedtime() || weather == W_STORM) return;
  if (mood < M_OKAY || ball.on || treat.on || now < eatUntil || now < dizzyUntil || now < grumpyUntil) return;
  if (pet.mode != P_IDLE && pet.mode != P_WALK) return;
  if (now - lastTouchAt > 180000UL) { nextHideAt = now + 60000UL; return; }      // nobody around to look for it
  if (now - lastTouchAt < 15000UL) return;                                         // in the middle of something
  hideKind = (int)random(3);
  if (hideKind == 0) {
    HomeSpot h = homeSpot();
    hideX = h.ax - 22 * h.s; hideY = groundY(hideX) - 14;
  } else if (hideKind == 1) {
    hideX = propX() + 11; hideY = groundY(hideX) - 20;
  } else {
    hideX = random(92, 149); hideY = 224;
  }
  hideState = 1;
  hideUntil = now + 90000UL;
  spawnFx(FX_PUFF, pet.x, petMidY(), 0, -10, 0.5f, C_WHITE);
  showLabelFor("Hide and seek!", 2200);
  sfxPoint();
}
// A tap while it is hiding: found it, or not there
void hideTap(float x, float y, unsigned long now) {
  if (hypotf(x - hideX, y - hideY) < 24) { endHide(now, true); return; }
  spawnFx(FX_PUFF, x, y, 0, -6, 0.4f, C_WHITE);
  if (now - notHereAt > 4000) { notHereAt = now; showLabel("Not there!"); }
}

// ---------- Inside the house: tap the house to look in ----------
// One room per scene, with a window that shows the real weather. Furniture comes with levels: bed from the start,
// rug (2), lamp (3), wall art (4), plant (5), trophy shelf with the best hop score (6). Its buddy (7) sits on the rug.
// Inside: petting, boops and snacks (tap the bowl). The ball and the game stay outside. Tap the door, or swipe
// down, to go back out. At night it is asleep in bed and can be petted without waking it.
#define ROOM_FLOOR 200           // where its feet are
#define ROOM_BOWL_X 62            // under the window, at the back of the floor
#define ROOM_BOWL_Y 180
#define ROOM_WALK_MIN 94         // keeps it off the bowl so the bowl stays in view
bool overHouse(float x, float y) {
  HomeSpot h = homeSpot();
  float top = h.ay + (h.topY - h.ay) * h.s - 4;
  return fabsf(x - h.ax) < 24 * h.s && y > top && y < h.ay + 4;
}
void enterHouse(unsigned long now) {
  happened(EV_HOUSE); hintDid(H_HOUSE);
  ui = UI_HOUSE; uiUntil = now + 60000;
  hideState = 0; ball.on = false; treat.on = false; gotoUntil = 0;
  if (!petInside) {                                      // it runs in ahead of you
    petInside = true; doorAnim = 1; pet.x = doorX();
    if (!petAsleep()) pet.mode = P_HIDE;
  }
  roomX = roomTx = 110; roomDir = 1; roomNextAt = now + 1500; roomWantsBowl = false; roomEatUntil = 0;
  static bool bowlHint = false;                          // the first time in after a start-up: point out the bowl
  if (!bowlHint && !petAsleep()) { bowlHint = true; showLabelFor("Tap the bowl for a snack", 3000); }
  beep(523, 40); beep(659, 60);
}
void leaveHouse(unsigned long now) {
  ui = UI_WORLD;
  roomWantsBowl = false;
  spawnFx(FX_PUFF, doorX(), groundY(doorX()) - 8, 0, -10, 0.5f, C_WHITE);
  (void)now;
}
float roomPetTop() { return ROOM_FLOOR - (petKind == PK_SQUATCH ? 40 : 30) * 1.7f - petLift; }
bool nearRoomPet(float x, float y, float r) {
  if (petAsleep()) return hypotf(x - 142, y - 158) < r;
  return hypotf(x - roomX, y - (ROOM_FLOOR - 26 - petLift)) < r;
}
bool visitNearHost(float x, float y, float r);            // defined further down, with the visit's screens
// The creature a finger can stroke on the screen that is showing: its own, in the world or in its room; at a
// friend's house (v0.11.20) the friend's. In the meeting place there is none here: that screen takes its own taps.
bool onCreature(float x, float y, float r) {
  if (ui == UI_VISIT) return visitNearHost(x, y, r);
  if (ui == UI_MEET || ui == UI_TTT) return false;    // (v0.11.22: nor at the game board)
  return ui == UI_HOUSE ? nearRoomPet(x, y, r) : nearPet(x, y, r);
}
void roomPet(unsigned long now) {                        // one stroke, indoors
  float hx = petAsleep() ? 142 : roomX, hy = petAsleep() ? 140 : roomPetTop();
  spawnFx(FX_HEART, hx + random(-8, 9), hy, random(-8, 9), -30, 1.0f, { 236, 64, 100 });
  if (!petAsleep() && millis() > soundBusyUntil) sfxPurr();
  gainNeed(needLove, 3.0f);
  playXp(PLAY_PET, 0.5f);
  uiUntil = now + 60000;
}
void houseTap(float x, float y, unsigned long now) {
  uiUntil = now + 60000;
  if (x > 176 && x < 214 && y > 98 && y < 178) { leaveHouse(now); return; }       // the door
  if (hypotf(x - ROOM_BOWL_X, y - ROOM_BOWL_Y) < 19) {                       // the bowl: a snack
    if (petAsleep()) { showLabel("Asleep"); return; }
    if (needFood > 96) { showLabel("Not hungry"); return; }
    roomWantsBowl = true; roomTx = ROOM_WALK_MIN;
    return;
  }
  if (nearRoomPet(x, y, 30)) {
    if (petAsleep()) {                                   // shh: a heart, no waking
      spawnFx(FX_HEART, 142, 140, 0, -20, 0.9f, { 236, 64, 100 });
      if (now - roomShhAt > 4000) { roomShhAt = now; showLabel("Shh... asleep"); }
      return;
    }
    startHop(9);
    spawnFx(FX_HEART, roomX, roomPetTop(), 0, -26, 0.9f, { 236, 64, 100 });
    sfxBoop();
    gainNeed(needFun, 1.5f);
    gainNeed(needLove, 1.0f);
    playXp(PLAY_OTHER, 0.5f);
    return;
  }
  if (!petAsleep() && y > 150) { roomTx = clampf(x, ROOM_WALK_MIN, 160); roomNextAt = now + 4000; }   // come here
}
void updateRoom(float dt, unsigned long now) {
  if (petAsleep()) return;
  if (now < roomEatUntil) return;
  float d = roomTx - roomX;
  if (fabsf(d) > 1.5f) { roomDir = d > 0 ? 1 : -1; roomX += roomDir * fminf(fabsf(d), 30 * dt); return; }
  if (roomWantsBowl) {                                   // got to the bowl
    roomWantsBowl = false;
    roomDir = -1;                                        // face the bowl
    roomEatUntil = now + 2400;
    happened(EV_SNACK);
    sfxMunch();
    gainNeed(needFood, 12.0f);
    playXp(PLAY_SNACK, 1.0f);
    return;
  }
  if (now > roomNextAt) { roomTx = random(ROOM_WALK_MIN, 161); roomNextAt = now + random(2500, 7000); }
}
// The room itself, without anyone in it: walls, window, door, furniture, bowl and buddy, for the scene, level and
// best score that are set when it is called. (v0.11.20) Split off from drawRoom so that a friend's room can be
// drawn with the same code: drawVisit borrows scene, level and bestScore for the length of this call and puts
// them back. k is how lit the room is; asleep is whether its buddy sleeps; lampOn is whether the lamp is lit.
void drawRoomShell(float k, bool asleep, bool lampOn) {
  Col wall, wall2, floor, trim;
  switch (scene) {
    case SC_NORTHWEST: wall = { 172, 118, 76 };  wall2 = { 140, 92, 58 };   floor = { 118, 84, 58 };  trim = { 96, 62, 40 };   break;
    case SC_BEACH:     wall = { 230, 242, 246 }; wall2 = { 150, 206, 232 }; floor = { 222, 198, 152 }; trim = { 84, 140, 184 };  break;
    case SC_CITY:      wall = { 214, 196, 170 }; wall2 = { 190, 168, 142 }; floor = { 140, 96, 70 };  trim = { 112, 58, 52 };   break;
    default:           wall = { 232, 196, 150 }; wall2 = { 214, 172, 126 }; floor = { 176, 120, 80 }; trim = { 64, 170, 168 };  break;
  }
  fRect(0, 0, 240, 172, lit(wall, k));
  if (scene == SC_NORTHWEST) for (int y = 14; y < 168; y += 12) fRect(0, y, 240, 2, lit(wall2, k));       // log walls
  else if (scene == SC_BEACH) for (int x = 6; x < 240; x += 20) fRect(x, 0, 8, 168, lit(wall2, k));       // stripes
  else if (scene == SC_CITY) for (int x = 10; x < 240; x += 16) fRect(x, 0, 2, 168, lit(wall2, k));        // wallpaper
  else fRect(0, 140, 240, 28, lit(wall2, k));                                                             // adobe wainscot
  fRect(0, 168, 240, 4, lit(trim, k));
  fRect(0, 172, 240, 68, lit(floor, k));
  for (int x = 0; x < 240; x += 26) fRect(x, 172, 1, 68, lit(blend(floor, C_BLACK, 0.2f), k));

  // The window shows the real sky and weather
  fRect(38, 62, 56, 50, lit(trim, k));
  for (int y = 0; y < 44; y += 4) fRect(41, 65 + y, 50, 4, blend(skyTop, skyBot, y / 44.0f));
  if (dayAmt < 0.4f && cloudAmt < 0.5f) { dot(50, 72, { 255, 255, 230 }); dot(76, 70, { 255, 255, 230 }); dot(84, 84, { 255, 255, 230 }); }
  if (cloudAmt > 0.3f) { Col c = lit((weather == W_RAIN || weather == W_STORM) ? Col{ 110, 116, 132 } : Col{ 236, 238, 244 }, fmaxf(dayAmt, 0.3f));
                         fEll(58 + fmodf(nowS * 3, 40), 74, 10, 4, c); }
  if (weather == W_RAIN || weather == W_STORM) for (int i = 0; i < 9; i++) { float x = 42 + fmodf(i * 13.7f, 48), y = 65 + fmodf(nowS * 70 + i * 17, 42); ln(x, y, x - 1, y + 3, { 170, 200, 255 }); }
  if (weather == W_SNOW) for (int i = 0; i < 9; i++) { float x = 42 + fmodf(i * 13.7f + sinf(nowS + i) * 2, 48), y = 65 + fmodf(nowS * 14 + i * 17, 42); dot(x, y, C_WHITE); }
  if (weather == W_STORM && (int)(nowS * 2) % 7 == 0) fRect(41, 65, 50, 44, { 230, 230, 250 });
  fRect(64, 65, 3, 44, lit(trim, k)); fRect(41, 85, 50, 3, lit(trim, k));
  fRect(34, 111, 64, 4, lit(blend(trim, C_WHITE, 0.2f), k));                     // sill

  // The door, out
  fRR(182, 104, 26, 68, 4, lit({ 120, 78, 50 }, k));
  fRR(186, 110, 18, 24, 3, lit({ 140, 92, 60 }, k));
  fCirc(203, 142, 1.8f, lit({ 230, 190, 110 }, k));

  if (level >= LV_ART) {                                 // wall art: a little landscape
    fRect(104, 46, 42, 30, lit({ 92, 62, 40 }, k));
    fRect(107, 49, 36, 24, lit({ 150, 200, 240 }, k));
    fTri(107, 73, 122, 56, 137, 73, lit({ 90, 150, 110 }, k));
    fTri(124, 73, 134, 62, 143, 73, lit({ 70, 120, 92 }, k));
    fCirc(136, 55, 3, lit({ 255, 214, 96 }, k));
  }
  if (level >= LV_SHELF) {                               // trophy shelf with the best hop score
    fRect(150, 92, 30, 3, lit({ 112, 72, 46 }, k));
    Col gold = lit({ 255, 204, 64 }, k);
    fRR(156, 80, 9, 8, 3, gold); fRect(159, 88, 3, 3, gold); fRect(156, 90, 9, 2, gold);
    char num[8]; snprintf(num, sizeof(num), "%d", bestScore);
    canvas.setFont(&fonts::Font0); canvas.setTextDatum(middle_center);
    canvas.setTextColor(c565(lit({ 60, 40, 30 }, k))); canvas.drawString(num, 172, 86);
  }
  if (level >= LV_LAMP) {                                // floor lamp
    if (lampOn) fCirc(32, 118, 22, blend(lit(wall, k), { 255, 220, 140 }, 0.35f));
    fRect(31, 124, 2, 46, lit({ 70, 66, 72 }, k));
    fEll(32, 171, 6, 2, lit({ 70, 66, 72 }, k));
    fTri(23, 126, 41, 126, 32, 112, lampOn ? Col{ 255, 226, 150 } : lit({ 236, 220, 190 }, k));
  }
  if (level >= LV_PLANT) {                               // plant in a pot
    Col leaf = lit({ 70, 150, 84 }, k);
    fEll(190, 178, 5, 10, leaf); fEll(200, 174, 5, 11, leaf); fEll(196, 182, 8, 6, leaf);
    fRR(188, 186, 16, 14, 3, lit({ 196, 104, 64 }, k));
  }
  // Bed, always
  Col wood = lit({ 130, 86, 56 }, k);
  fRect(114, 150, 4, 24, wood); fRect(170, 156, 4, 18, wood);
  fRR(116, 156, 56, 12, 3, lit({ 246, 244, 236 }, k));
  fRR(116, 154, 14, 8, 3, lit(C_WHITE, k));
  fRR(126, 158, 46, 12, 3, lit({ 110, 140, 220 }, k));
  if (level >= LV_RUG) { fEll(104, 206, 46, 10, lit({ 196, 72, 88 }, k)); fEll(104, 206, 36, 7, lit({ 232, 186, 110 }, k)); }
  // The bowl (tap it for a snack)
  fEll(ROOM_BOWL_X, ROOM_BOWL_Y + 7, 15, 3, lit({ 40, 40, 52 }, k));               // shadow
  fRR(ROOM_BOWL_X - 13, ROOM_BOWL_Y - 2, 26, 9, 4, lit({ 214, 70, 70 }, k));        // a red bowl
  fEll(ROOM_BOWL_X, ROOM_BOWL_Y - 2, 13, 3, lit({ 170, 44, 50 }, k));              // its rim
  for (int i = 0; i < 8; i++) fCirc(ROOM_BOWL_X - 8 + i * 2.3f, ROOM_BOWL_Y - 4 - (i % 2), 1.6f, lit({ 176, 120, 64 }, k));   // kibble
  if (roomWantsBowl) drawCookie(ROOM_BOWL_X, ROOM_BOWL_Y - 1, 3);
  if (level >= LV_BUDDY) drawBuddySprite(70, 208, 1, asleep);
}
void drawRoom(unsigned long now) {
  bool asleep = petAsleep();
  bool lampOn = level >= LV_LAMP && !asleep && dayAmt < 0.5f;
  float k = asleep ? 0.38f : fmaxf(fmaxf(dayAmt, 0.55f), lampOn ? 0.8f : 0.0f);   // how lit the room is
  drawRoomShell(k, asleep, lampOn);

  // The creature
  Pose P;
  P.d = roomDir; P.t = nowS; P.sy = 1; P.dance = !asleep && now < danceUntil;
  P.walking = !asleep && fabsf(roomTx - roomX) > 1.5f && now >= roomEatUntil;
  P.ph = nowS * (petKind == PK_SQUATCH ? 7.0f : 10.0f);
  P.sleep = asleep; P.blink = asleep || now < blinkUntil;
  bool eating = now < roomEatUntil;
  P.bob = P.dance ? fabsf(sinf(nowS * 8)) * 5 : eating ? fabsf(sinf(nowS * 11)) * 2.5f : P.walking ? fabsf(sinf(P.ph)) * 3 : sinf(nowS * 2) * 1.2f;
  P.f1 = P.walking ? fmaxf(0.0f, sinf(P.ph)) * 3 : 0;
  P.f2 = P.walking ? fmaxf(0.0f, sinf(P.ph + PI)) * 3 : 0;
  float keepDay = dayAmt; dayAmt = k;                    // light it like the room
  if (asleep) { P.cx = 142; P.gy = 162; P.d = -1; scaleOn(P.cx, P.gy, 1.35f); }
  else { P.cx = roomX; P.gy = ROOM_FLOOR - petLift; if ((now / 250) % 40 == 0 && !P.walking) P.d = -P.d; scaleOn(P.cx, P.gy, 1.7f); }
  Anchor A = drawCreature(P);
  drawHat(A, P.d, hatNow());
  scaleOff();
  dayAmt = keepDay;
  if (asleep) {
    fRR(118, 158, 54, 12, 4, lit({ 110, 140, 220 }, k));          // tucked in
    fRect(118, 158, 54, 2, lit({ 150, 176, 236 }, k));
    canvas.setFont(&fonts::Font2); canvas.setTextDatum(middle_center);
    for (int i = 0; i < 3; i++) {
      float p = fmodf(nowS * 0.3f + i / 3.0f, 1.0f);
      uint8_t c = (uint8_t)(220 * sinf(p * PI));
      canvas.setTextColor(canvas.color565(c, c, 255));
      canvas.drawString("z", ri(150 + p * 12), ri(132 - p * 34));
    }
  }
  if (eating && random(100) < 20) spawnFx(FX_CRUMB, roomX - 14, ROOM_FLOOR - 14, -random(5, 30), -random(10, 50), 0.5f, { 196, 138, 78 });
}

// ---------- Info lines ----------
void showInfo() {
  if (demoMode || !timeOK) { showLabel("demo mode"); return; }
  time_t local = time(nullptr) + utcOffset;
  int h = (local % 86400L) / 3600, m = (local % 3600L) / 60;
  int h12 = ((h + 11) % 12) + 1;
  if (haveWx) snprintf(infoText, sizeof(infoText), "%d:%02d %s  %d F", h12, m, h < 12 ? "AM" : "PM", (int)lroundf(tempF));
  else        snprintf(infoText, sizeof(infoText), "%d:%02d %s", h12, m, h < 12 ? "AM" : "PM");
  showLabel(infoText);
}

int daysTogether() {
  if (!timeOK || !bornEpoch) return 0;
  uint32_t nowE = (uint32_t)time(nullptr);
  return nowE > bornEpoch ? (int)((nowE - bornEpoch) / 86400UL) + 1 : 1;
}

// Second tap on the sky: Christmas countdown in December, otherwise how long it has been yours
void showExtra() {
  int mon, mday, yday, hour;
  if (!localDate(mon, mday, yday, hour)) { showInfo(); return; }
  int years = 0;
  if (birthdayToday()) snprintf(infoText, sizeof(infoText), "It's your birthday!");
  else if (gotchaToday(&years)) snprintf(infoText, sizeof(infoText), "%d year%s together!", years, years == 1 ? "" : "s");
  else if (mon == 12 && mday < 25) snprintf(infoText, sizeof(infoText), "%d day%s to Christmas", 25 - mday, (25 - mday) == 1 ? "" : "s");
  else if (mon == 12 && mday == 25) snprintf(infoText, sizeof(infoText), "Merry Christmas!");
  else snprintf(infoText, sizeof(infoText), "Day %d together", daysTogether());
  showLabelFor(infoText, 2800);
}

// First touch of the day gets a hello
bool greet() {
  int mon, mday, yday, hour;
  if (!localDate(mon, mday, yday, hour) || yday == greetedDay) return false;
  greetedDay = yday;
  const char* hello = hour < 5 ? "Hi" : (hour < 12 ? "Good morning" : (hour < 18 ? "Hi" : "Good evening"));
  bool theDay = false;
  switch (holidayHat(&theDay)) {                    // on the holiday itself, say so
    case HAT_NEWYEAR:  if (theDay) hello = "Happy New Year"; break;
    case HAT_HEARTS:   if (theDay) hello = "Happy Valentine's"; break;
    case HAT_SHAMROCK: if (theDay) hello = "Happy St. Pat's"; break;
    case HAT_BUNNY:    if (theDay) hello = "Happy Easter"; break;
    case HAT_USA:      if (theDay) hello = "Happy 4th"; break;
    case HAT_WITCH:    if (theDay) hello = "Happy Halloween"; break;
    case HAT_PILGRIM:  if (theDay) hello = "Happy Thanksgiving"; break;
    case HAT_SANTA:    if (theDay) hello = "Merry Christmas"; break;
    default: break;
  }
  if (gotchaToday(nullptr)) hello = "Happy gotcha day";
  if (birthdayToday()) hello = "Happy birthday";
  if (birthdayToday() || gotchaToday(nullptr)) confetti(pet.x, petTopY());
  if (ownerName.length()) snprintf(infoText, sizeof(infoText), "%s, %s!", hello, ownerName.c_str());
  else snprintf(infoText, sizeof(infoText), "%s!", hello);
  showLabelFor(infoText, 3000);
  return true;
}

// ---------- Menu and status card ----------
// The backdrop of a card that fills the screen (Character, Friends, the mail, the things to send). At rest it is
// the whole canvas; on its way in or out it is a sheet with round shoulders and a lighter rim along its top, so it
// reads as a card even when the one under it is the same color.
void cardSheet(Col c) {
  if (!slideY) { canvas.fillScreen(c565(c)); return; }
  fRR(0, 0, WORLD, WORLD + 60, 36, { 74, 82, 128 });
  fRR(0, 2, WORLD, WORLD + 60, 36, c);
}
void textAt(const char* s, int x, int y, Col c) {
  if (drawOff) return;
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(c565(c));
  canvas.drawString(s, x, y + slideY);
}

// ---------- The menu (v0.11.8): four illustrated tiles, and a small cog for the settings ----------
// Laid out by the round-screen rules. The 2x2 of tiles is the biggest that fits inside 90% of the radius above
// the cog; every label is inside 83%; everything that can be tapped is at least 44 pixels on its short side.
// menuLayout() lists what can be tapped. drawMenu() draws that list and menuTap() matches the finger against
// it, so the picture and the touch cannot drift apart (and the desktop rig checks every frame against the rules).
enum MenuItem { MI_SNACK = 1, MI_PLAY, MI_FRIENDS, MI_STYLE, MI_COG, MI_SOUND, MI_SETUP, MI_BACK };
#define TILE_W    72
#define TILE_H    62
#define TILE_GAP   8
#define TILE_X0   44               // the grid's left and top edges
#define TILE_Y0   44
const char* const TILE_NAME[4] = { "Snack", "Play", "Friends", "Style" };
const Col C_CREAM = { 250, 246, 236 }, C_HONEY = { 255, 194, 77 }, C_MINT = { 96, 196, 120 }, C_BERRY = { 236, 64, 100 };
const Col C_SLATE = { 96, 100, 122 }, C_DUSK = { 150, 152, 170 }, C_ALERT = { 232, 70, 80 }, C_STAGE = { 48, 54, 92 };

void menuLayout() {
  targetsClear();
  if (menuPage == 0) {
    for (int i = 0; i < 4; i++) targetAdd(MI_SNACK + i, TILE_X0 + (i % 2) * (TILE_W + TILE_GAP), TILE_Y0 + (i / 2) * (TILE_H + TILE_GAP), TILE_W, TILE_H);
    targetAdd(MI_COG, 98, 182, TARGET_MIN, TARGET_MIN);        // small to look at, a fingertip to tap (and see menuTap)
  } else {
    targetAdd(MI_SOUND, 36, 62, 168, 44);
    targetAdd(MI_SETUP, 36, 114, 168, 44);
    targetAdd(MI_BACK, 70, 170, 100, 44);
  }
}

void drawCog(float x, float y, float r, Col c, Col hole) {
  for (int i = 0; i < 8; i++) {                                        // eight square teeth round a wheel
    float a = i * 0.785398f, ux = cosf(a), uy = sinf(a), nx = -uy, ny = ux;
    float r0 = r * 0.6f, r1 = r * 1.2f, hw = r * 0.21f;
    float ax = x + ux * r0, ay = y + uy * r0, bx = x + ux * r1, by = y + uy * r1;
    fTri(ax - nx * hw, ay - ny * hw, bx - nx * hw, by - ny * hw, bx + nx * hw, by + ny * hw, c);
    fTri(ax - nx * hw, ay - ny * hw, bx + nx * hw, by + ny * hw, ax + nx * hw, ay + ny * hw, c);
  }
  fCirc(x, y, r * 0.78f, c);
  fCirc(x, y, r * 0.36f, hole);
}

// The creature as a portrait: in plain daylight whatever the weather, hat and all, standing at cx, gy
void drawPortrait(float cx, float gy, float s) {
  float keepDay = dayAmt; Weather keepWx = weather;
  dayAmt = 1; weather = W_CLEAR;
  Pose P;
  P.cx = cx; P.gy = gy; P.d = 1; P.sy = 1; P.t = nowS; P.ph = nowS * 10; P.bob = 0; P.f1 = 0; P.f2 = 0;
  P.walking = false; P.sleep = false; P.dance = false; P.blink = millis() < blinkUntil;
  scaleOn(cx, gy, s);
  Anchor A = drawCreature(P);
  drawHat(A, 1, hatNow());
  scaleOff();
  dayAmt = keepDay; weather = keepWx;
}

// One tile: a cream card, a colored picture, a name under it
void drawTile(const Target& t) {
  static const Col PANEL[4] = { C_HONEY, C_MINT, C_BERRY, C_STAGE };
  int k = t.id - MI_SNACK;
  fRR(t.x, t.y + 3, t.w, t.h, 12, { 14, 16, 34 });                    // its shadow
  fRR(t.x, t.y, t.w, t.h, 12, C_CREAM);
  float px = t.x + 5, py = t.y + 5, pw = t.w - 10, ph = 34;
  fRR(px, py, pw, ph, 8, PANEL[k]);
  float cx = t.x + t.w / 2.0f, cy = py + ph / 2.0f;
  if (t.id == MI_SNACK) {                                             // a big cookie with a bite out of it
    scaleOn(cx, cy, 2.6f); drawCookie(cx, cy, 5); scaleOff();
    fCirc(cx + 11, cy - 9, 5.5f, C_HONEY);
    fCirc(cx + 19, cy + 6, 1.5f, { 196, 138, 78 }); fCirc(cx - 20, cy + 9, 1.5f, { 196, 138, 78 });   // crumbs
  } else if (t.id == MI_PLAY) {                                       // its ball, on the grass
    fEll(cx, cy + 13, 12, 2.5f, { 66, 152, 90 });
    fCirc(cx, cy - 1, 12, { 240, 70, 70 });
    float ux = 0.906f, uy = -0.423f, nx = 0.423f, ny = 0.906f;         // a white stripe across it, tilted
    float ax = cx - ux * 11, ay = cy - 1 - uy * 11, bx = cx + ux * 11, by = cy - 1 + uy * 11;
    fTri(ax - nx * 2.5f, ay - ny * 2.5f, bx - nx * 2.5f, by - ny * 2.5f, bx + nx * 2.5f, by + ny * 2.5f, C_WHITE);
    fTri(ax - nx * 2.5f, ay - ny * 2.5f, bx + nx * 2.5f, by + ny * 2.5f, ax + nx * 2.5f, ay + ny * 2.5f, C_WHITE);
    fCirc(cx - 5, cy - 7, 2, { 255, 200, 200 });                      // and a shine
  } else if (t.id == MI_FRIENDS) {                                    // a letter, sealed with a heart
    fRR(cx - 17, cy - 11, 34, 23, 3, C_CREAM);
    fTri(cx - 17, cy - 10, cx + 17, cy - 10, cx, cy + 3, { 224, 216, 198 });
    drawHeart(cx, cy + 1, 3.2f, C_BERRY);
    int n = unreadCount(nullptr);
    if (n) {                                                          // unread: a red dot with the count, on the tile's corner
      float bx = t.x + t.w - 9, by = t.y + 9;
      fCirc(bx, by, 9, C_ALERT);
      char num[8]; snprintf(num, sizeof(num), n > 9 ? "9+" : "%d", n);
      canvas.setFont(&fonts::Font0); canvas.setTextDatum(middle_center); canvas.setTextColor(TFT_WHITE);
      canvas.drawString(num, ri(bx), ri(by) + slideY);
    }
  } else {                                                            // itself, hat and all, on a little stage
    fEll(cx, py + ph - 5, 22, 3.5f, { 74, 82, 128 });
    drawPortrait(cx, py + ph - 5, 0.8f);
  }
  canvas.setFont(&fonts::FreeSansBold9pt7b);
  textAt(TILE_NAME[k], ri(cx), t.y + 50, C_INK);
}

void drawMenu() {
  dimWorld(175);
  menuLayout();
  if (menuPage == 0) {
    for (int i = 0; i < targetN; i++) {
      const Target& t = targets[i];
      if (t.id == MI_COG) {
        float x = t.x + t.w / 2.0f, y = t.y + t.h / 2.0f;
        fCirc(x, y, 17, { 40, 44, 76 });
        drawCog(x, y, 10, C_CREAM, { 40, 44, 76 });
      } else drawTile(t);
    }
    return;
  }
  canvas.setFont(&fonts::FreeSansBold9pt7b);                            // the settings
  textAt("Settings", 120, 42, C_WHITE);
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    int mid = t.y + t.h / 2;
    if (t.id == MI_BACK) {
      fRR(t.x, t.y, t.w, t.h, 22, C_SLATE);
      canvas.setFont(&fonts::FreeSansBold12pt7b);
      textAt("Back", t.x + t.w / 2, mid, C_WHITE);
      continue;
    }
    fRR(t.x, t.y, t.w, t.h, 14, C_CREAM);
    canvas.setFont(&fonts::FreeSansBold12pt7b);
    canvas.setTextDatum(middle_left); canvas.setTextColor(c565(C_INK));
    canvas.drawString(t.id == MI_SOUND ? "Sound" : "Setup", t.x + 16, mid + slideY);
    if (t.id == MI_SOUND) {                                            // on or off, as a little switch
      fRR(t.x + t.w - 62, t.y + 8, 52, 28, 14, soundOn ? C_MINT : C_DUSK);
      canvas.setFont(&fonts::FreeSansBold9pt7b);
      textAt(soundOn ? "On" : "Off", t.x + t.w - 36, mid, soundOn ? C_INK : C_WHITE);
    } else fTri(t.x + t.w - 30, mid - 8, t.x + t.w - 30, mid + 8, t.x + t.w - 18, mid, C_INK);   // Setup leads somewhere else
  }
}

void openLook(unsigned long now);              // defined further down, with the Character screen
void menuTap(float x, float y, unsigned long now) {
  menuLayout();
  int hit = targetAt(x, y);
  // (v0.11.15) Under the four tiles there is only the gear, so a tap anywhere in that strip is meant for it. The
  // gear's own target stays a fingertip's square, as the round-screen rules have it, and a near miss closed the menu.
  if (hit < 0 && menuPage == 0 && y >= TILE_Y0 + 2 * TILE_H + TILE_GAP && x >= TILE_X0 && x < TILE_X0 + 2 * TILE_W + TILE_GAP) hit = MI_COG;
  uiUntil = now + MENU_OPEN_MS;
  switch (hit) {
    case MI_SNACK:
      ui = UI_WORLD;
      if (needFood > 96) showLabel("Not hungry");
      else dropTreat(false, now);
      break;
    case MI_PLAY: startGame(now); break;
    case MI_FRIENDS:
      ui = UI_FRIENDS; uiUntil = now + 60000;
      if (friendsOn() && now - friendNextAt > 60000UL) { friendNextAt = now; friendAskAt = now ? now : 1; }   // fetch the latest roster
      break;
    case MI_STYLE: openLook(now); break;                                // the Character screen
    case MI_COG: menuPage = 1; break;
    case MI_SOUND:
      soundOn = !soundOn;
      prefs.putBool("sound", soundOn);
      if (soundOn) sfxJingle();
      break;
    case MI_SETUP: ui = UI_WORLD; wantPortal = true; break;
    case MI_BACK: menuPage = 0; break;
    default: ui = UI_WORLD; break;                                     // a tap beside everything closes the menu
  }
}

// ---------- Character screen: pick the creature, its colors, and its hat, with a live preview ----------

// Which creature it is stays open for the first week after setup, then it is settled (v0.11.6). After that the
// Setup page can still change it; the Character screen cannot. Once the week is seen to be over it is written
// down, so a unit that later starts up without the time (no WiFi) stays settled. Until the clock is known, or
// before setup, it is open. The gift-wrap reset clears it with everything else: the new owner gets a week.
#define KIND_FREE_DAYS 7
bool kindSettled = false;                     // read from the settings store at start-up ("klock")
bool kindLocked() {
  if (kindSettled) return true;
  if (!everSetUp || !timeOK || !bornEpoch) return false;
  if ((uint32_t)time(nullptr) < bornEpoch + (uint32_t)KIND_FREE_DAYS * 86400UL) return false;
  kindSettled = true;
  prefs.putBool("klock", true);
  return true;
}
int hatsUnlocked() { return level < HAT_COUNT ? level : HAT_COUNT; }    // "Holidays" plus one hat a level from 2 to 5
// The hat row, left to right: No hat, Holidays, then the hats unlocked so far
int hatPos() { return noHat ? 0 : hatSel + 1; }
int hatPosMax() { return hatsUnlocked(); }

// The Character screen (v0.11.10), laid out by the round-screen rules: a live preview on top, a grid of up to
// six cells in the middle, and two buttons under it. It has two tabs:
//   colors: a swatch for each color combo (Sparkle greyed until level 8), and, for the first week only, a cell
//           that turns it into the next kind of creature;
//   hats:   No hat, Holidays (the hat of the day when there is one), and the four hats, each greyed with the
//           level that unlocks it until that level is reached.
// lookLayout() lists what can be tapped; drawLook() draws that list and lookTap() matches the finger against it.
enum LookItem { LK_CELL = 1, LK_TAB = 7, LK_OK = 8 };   // cells are LK_CELL + 0..5
#define LOOK_CELL   44
#define LOOK_GAP     6
#define LOOK_ROW1   74
#define LOOK_ROW2  121
int lookTab = 0;                              // 0 colors, 1 hats
void openLook(unsigned long now) { ui = UI_LOOK; lookTab = 0; uiUntil = now + 60000; }
int lookCells() { return lookTab == 1 ? 6 : (kindLocked() ? PAL_COUNT : PAL_COUNT + 1); }
void lookLayout() {
  targetsClear();
  int n = lookCells();
  for (int i = 0; i < n; i++) {
    int inRow = i < 3 ? 3 : n - 3;                        // three on top; the rest centred under them
    int col = i < 3 ? i : i - 3;
    int x0 = 120 - (inRow * LOOK_CELL + (inRow - 1) * LOOK_GAP) / 2;
    targetAdd(LK_CELL + i, x0 + col * (LOOK_CELL + LOOK_GAP), i < 3 ? LOOK_ROW1 : LOOK_ROW2, LOOK_CELL, LOOK_CELL);
  }
  targetAdd(LK_TAB, 66, 170, 44, 44);
  targetAdd(LK_OK, 114, 170, 60, 44);
}
// What a cell holds, and whether it can be picked yet (0), or the level that unlocks it
bool lookCellPicked(int i) {
  if (lookTab == 0) return i < PAL_COUNT && petPal == i;
  return hatPos() == i;
}
int lookCellLockLevel(int i) {
  if (lookTab == 0) return (i >= PAL_FREE && i < PAL_COUNT && level < LV_SPARKLE) ? LV_SPARKLE : 0;
  return i > hatPosMax() ? i : 0;                       // hats: position 2 (the flower) comes at level 2, and so on to 5
}
// A hat by itself, twice life size, for a wardrobe cell
void drawHatAlone(float cx, float cy, int hat, float size) {
  float keepDay = dayAmt; dayAmt = 1;
  Anchor A = {}; A.hx = cx; A.top = cy;
  scaleOn(cx, cy, size);
  drawHat(A, 1, hat);
  scaleOff();
  dayAmt = keepDay;
}
void greyOut(int x, int y, int w, int h, int r) {      // what is not earned yet: washed out, still recognisable
  for (int yy = 0; yy < h; yy++) for (int xx = 0; xx < w; xx++) {
    int cx = xx < r ? r : (xx >= w - r ? w - 1 - r : xx), cy = yy < r ? r : (yy >= h - r ? h - 1 - r : yy);   // (keep to the rounded corners)
    if ((xx - cx) * (xx - cx) + (yy - cy) * (yy - cy) > r * r) continue;
    blendPx(x + xx, y + yy + slideY, 150, 152, 170, 185);
  }
}

void drawLook() {
  cardSheet({ 30, 34, 60 });                          // plain backdrop so the colors read true
  fEll(120, 67, 40, 6, C_STAGE);                      // a little stage, and itself on it as it will look
  drawPortrait(120, 66, 1.15f);
  lookLayout();
  for (int k = 0; k < targetN; k++) {
    const Target& t = targets[k];
    float cx = t.x + t.w / 2.0f, cy = t.y + t.h / 2.0f;
    if (t.id == LK_OK) {
      fRR(t.x, t.y, t.w, t.h, 16, C_MINT);
      canvas.setFont(&fonts::FreeSansBold12pt7b);
      textAt("OK", ri(cx), ri(cy), C_INK);
      continue;
    }
    if (t.id == LK_TAB) {                              // the way to the other tab, showing what is there
      fRR(t.x, t.y, t.w, t.h, 16, C_SLATE);
      if (lookTab == 0) drawHatAlone(cx, cy + 9, HAT_PARTY, 2.0f);
      else { fCirc(cx - 4, cy - 2, 11, C_HONEY); fCirc(cx + 6, cy + 5, 8, C_BERRY); }
      continue;
    }
    int i = t.id - LK_CELL, lock = lookCellLockLevel(i);
    bool picked = lookCellPicked(i);
    fRR(t.x, t.y, t.w, t.h, 11, picked ? C_HONEY : C_CREAM);       // the one in use has a honey rim
    if (picked) fRR(t.x + 3, t.y + 3, t.w - 6, t.h - 6, 8, C_CREAM);
    if (lookTab == 0 && i < PAL_COUNT) {                // a color combo: its two main colors
      const Pal& p = PALS[petKind][i];
      fCirc(cx - 2, cy - 2, 15, { 204, 196, 180 });      // (a soft edge, so a pale combo still shows on the cream)
      fCirc(cx - 2, cy - 2, 14, p.a);
      fCirc(cx + 8, cy + 8, 8, C_CREAM);
      fCirc(cx + 8, cy + 8, 6, p.b);
    } else if (lookTab == 0) {                         // first week only: the next kind of creature, to become it
      int keepKind = petKind; uint8_t keepPal = petPal;
      petKind = (petKind + 1) % PK_COUNT;
      fEll(cx, cy + 15, 14, 3, { 226, 220, 206 });
      drawPortrait(cx, cy + 15, 0.55f);
      petKind = keepKind; petPal = keepPal;
      fTri(t.x + t.w - 13, t.y + 6, t.x + t.w - 13, t.y + 16, t.x + t.w - 5, t.y + 11, C_INK);   // (an arrow: tap to change)
    } else if (i == 0) {                               // no hat: a ring with a bar through it
      fCirc(cx, cy, 13, C_SLATE); fCirc(cx, cy, 9, C_CREAM);
      fTri(cx - 10, cy - 7, cx - 7, cy - 10, cx + 10, cy + 7, C_SLATE); fTri(cx - 10, cy - 7, cx + 10, cy + 7, cx + 7, cy + 10, C_SLATE);
    } else if (i == 1) {                               // Holidays: the hat of the season, with a star for "whenever there is one"
      drawHatAlone(cx + 3, cy + 11, HAT_SANTA, 1.6f);
      drawStar(t.x + t.w - 9, t.y + 9, 4, C_HONEY);
    } else drawHatAlone(cx, cy + (i == 2 ? 2 : 11), i - 1, 2.0f);   // a hat (the flower sits on the head, the others stand on it)
    if (lock) {
      greyOut(t.x, t.y, t.w, t.h, 10);
      char lv[8]; snprintf(lv, sizeof(lv), "Lv %d", lock);
      canvas.setFont(&fonts::FreeSansBold9pt7b);
      textAt(lv, ri(cx), ri(cy), C_INK);
    }
  }
}

void lookTap(float x, float y, unsigned long now) {
  uiUntil = now + 60000;
  lookLayout();
  int hit = targetAt(x, y);
  if (hit == LK_OK) { ui = UI_WORLD; return; }
  if (hit == LK_TAB) { lookTab = 1 - lookTab; return; }
  if (hit < LK_CELL || hit >= LK_CELL + lookCells()) return;            // beside everything: nothing
  int i = hit - LK_CELL;
  if (lookCellLockLevel(i)) return;                                     // not earned yet
  if (lookTab == 0) {
    if (i < PAL_COUNT) { petPal = (uint8_t)i; prefs.putUChar("pal", petPal); }
    else if (!kindLocked()) { petKind = (petKind + 1) % PK_COUNT; prefs.putUChar("pet", (uint8_t)petKind); }
  } else {
    noHat = i == 0;
    if (!noHat) hatSel = (uint8_t)(i - 1);
    prefs.putBool("nohat", noHat);
    prefs.putUChar("hat", hatSel);
  }
}

// ---------- Friend waves: the Friends screen, and waves arriving ----------
void logLine(const char* event, const char* note);   // with the battery log, further down
// Menu > Friends: pick a friend from the group (arrows or swipe). Chat opens the thread with them (a ledger of what
// went back and forth, newest at the bottom, swipe to scroll); Send opens a grid of things to send. It goes out within
// seconds if WiFi is there. What comes in is collected every minute while it is awake, logged in the thread at once
// (an envelope badge shows how many are unread; tapping it plays the missed ones again), and played on screen when the creature is outside and free: a paper
// plane flies in, then the thing itself (a ball to chase, a snack, flowers, a fart cloud, a song to dance to).
// Nothing free-form is ever sent: only the kind, the owner's name from the setup page and the creature.
enum MsgKind { MK_WAVE, MK_HEART, MK_FART, MK_FLOWERS, MK_BALL, MK_SNACK, MK_SONG, MK_COUNT };
// A visit (v0.11.20) travels as a message of its own kind: MK_VISIT is "came by", MK_VISIT_GIFT + g is "came by and left
// thing g" (g is one of the kinds above). A unit on an older version shows any of them as a wave.
#define MK_VISIT       7
#define MK_VISIT_GIFT  8
inline bool isVisit(int k) { return k >= MK_VISIT && k < MK_VISIT_GIFT + MK_COUNT; }
inline int visitGift(int k) { return k >= MK_VISIT_GIFT && k < MK_VISIT_GIFT + MK_COUNT ? k - MK_VISIT_GIFT : -1; }   // -1: nothing left
inline int visitKind(int gift) { return gift >= 0 && gift < MK_COUNT ? MK_VISIT_GIFT + gift : MK_VISIT; }
// Visits, part A (data): send a visit to the friend now selected, and play one that came in.
bool queueVisit(int gift, unsigned long now);          // gift: a MsgKind left behind, or -1. False: it could not be sent
void visitArrive(unsigned long now);                   // waveNow is a visit: the visitor turns up at the house
// Visits, part B (screens): the friend's house on the glass.
void enterVisit(unsigned long now);                    // from the friend's page; only if that friend has a card
void leaveVisit(unsigned long now);
void updateVisit(float dt, unsigned long now);
void drawVisit(unsigned long now);
void visitTap(float x, float y, unsigned long now);
// The meeting place, part C (v0.11.20): one shared place where the creatures of everyone who is there right now are together.
// While it is open the toy asks the relay every few seconds who is here (POST /meet) and says where it is and what it just did.
#define VISITS_ON 1                                    // 0 takes the house button off the friend's page
#define MEET_ON   1                                    // 0 takes away every way into the meeting place
#define MEET_MAX  6                                    // other creatures shown at once
#define MEET_POLL_MS 4000UL
#define MEET_GAP_MS  2000UL                            // (found in review) and never sooner than this after the last look came back
#define MEET_STAY_MS (20UL * 60000UL)                  // the longest one stay: then it goes home (it can come straight back)
struct MeetGuest { char id[8]; uint8_t pet, pal, hat; uint8_t x; uint8_t emote, n; uint16_t age; };   // emote: a MsgKind; n: counts up with each one; age: seconds since it was heard from
extern MeetGuest netMeet[MEET_MAX];                    // handed over by the internet task
extern volatile int netMeetN;                          // -1: that request failed
extern volatile bool wantMeetResults;
extern volatile int netMeetHere;                       // from an ordinary sync's "p" line: how many friends are in the meeting place now
void enterMeet(unsigned long now);
void leaveMeet(unsigned long now);
void updateMeet(float dt, unsigned long now);
void drawMeet(unsigned long now);
void meetTap(float x, float y, unsigned long now);
bool meetSync();                                       // one POST /meet; runs on the internet task, WiFi already up

// Tic-tac-toe (v0.11.22): a game with one friend at a time, a square per turn. A move travels as a message of its own
// kind, so a game goes on across naps and power-offs; while the board is open the toy asks the relay every few seconds.
// The contract is docs/tictactoe.md.
#define TTT_ON 1                                       // 0 takes away every way to the board
#define MK_TTT_NEW   15                                // "a new game with you, and I go first" (sent when no game with you is under way)
#define MK_TTT_AGAIN 16                                // the same, sent when one is under way: "let us start over"
#define MK_TTT_VOID  17                                // "I have lost track of our game: it is off" (a move arrived that does not fit my board)
#define MK_TTT_MOVE  20                                // + 9 * (squares taken before this move, modulo 4) + the square 0..8: kinds 20..55
inline int tttMoveKind(int taken, int square) { return MK_TTT_MOVE + 9 * (taken & 3) + square; }
inline bool isTtt(int k) { return k >= 15 && k <= 63; }   // 15 to 63 are kept for games: one this version does not know is dropped quietly, never shown as a wave
#define TTT_MAX 6                                      // games kept, one for each friend played with (the least recently touched makes room)
enum TttSquare : uint8_t { TTT_NONE, TTT_MINE, TTT_THEIRS };
enum TttOver : uint8_t { TTT_PLAYING, TTT_WON, TTT_LOST, TTT_DRAW };
struct TttGame { char id[8];                           // the friend's unit
                 uint8_t sq[9];                        // a TttSquare each, rows from the top, left to right
                 uint8_t first;                        // who moved first in this game: TTT_MINE or TTT_THEIRS
                 uint8_t over;                         // a TttOver
                 uint8_t fresh;                        // 1: something happened in it that has not been looked at yet
                 uint32_t stamp; };                    // a count that goes up with everything that happens in any game: the lowest makes room
extern TttGame ttt[TTT_MAX];
extern int tttN;
// Part A (rules and messages)
TttGame* tttFor(const char* id, bool make);            // the game with that friend; make: start an empty record if there is none
int tttTurn(const TttGame& g);                         // whose move: TTT_MINE, TTT_THEIRS, or TTT_NONE once it is over or not begun
int tttLine(const TttGame& g, int out[3]);             // 0, or who has three in a row (TTT_MINE / TTT_THEIRS) and which squares
bool tttOffered(int friendIdx);                        // that friend can play (it has a card and says it plays)
bool tttPlay(int square, unsigned long now);           // my move in the game with the friend now selected; false: not allowed, nothing sent
bool tttNew(unsigned long now);                        // a new game with the friend now selected, and I go first; false: could not be sent
void tttArrive(const char* from, int kind, unsigned long now);   // a game message came in
int tttWaiting();                                      // how many games are waiting for my move and have not been looked at
bool tttWantsRadio();                                  // the board is open: ask the relay every few seconds
// Part B (the board on the glass)
void enterTtt(unsigned long now);                      // from the friend's page, or from the world's "your move" picture
void leaveTtt(unsigned long now);
void updateTtt(float dt, unsigned long now);
void drawTtt(unsigned long now);
void tttTap(float x, float y, unsigned long now);
const char* MSG_NAME[MK_COUNT]  = { "wave", "heart", "fart", "flowers", "ball", "snack", "song" };
const char* MSG_LABEL[MK_COUNT] = { "Wave", "Love", "Fart", "Flowers", "Ball", "Snack", "Song" };
const char* MSG_GOT[MK_COUNT]   = { "waved hi!", "sent a heart!", "sent a fart!", "sent flowers!", "sent a ball!", "sent a snack!", "sent a song!" };
const uint8_t MSG_LEVEL[MK_COUNT] = { 1, 1, 1, 2, 3, 4, 5 };      // the level that unlocks sending each one

// The ledger: the last MSG_LOG things sent or received, with every friend, oldest first. Kept across restarts.
struct MsgLog { char who[7]; uint8_t kind; uint8_t flags; uint32_t when; };   // flags: 1 = sent by us, 2 = not read yet,
#define MSG_LOG 96                                                             //        4 = ours, and not handed to the relay yet
#define MSG_MINE 1
#define MSG_UNREAD 2
#define MSG_PENDING 4
MsgLog msgLog[MSG_LOG];
int msgLogN = 0;
int threadScroll = 0;              // lines scrolled up from the newest
unsigned long flowersUntil = 0;    // holding flowers someone sent

bool friendsOn() { return relayUrl[0] && everSetUp && haveWifi; }

void msgSave() { prefs.putBytes("msgs", msgLog, sizeof(MsgLog) * msgLogN); }
void msgLoad() {
  size_t n = prefs.getBytesLength("msgs");
  if (n % sizeof(MsgLog) || n > sizeof(msgLog)) n = 0;
  msgLogN = n ? (int)(prefs.getBytes("msgs", msgLog, n) / sizeof(MsgLog)) : 0;
}
void msgAdd(const char* who, uint8_t kind, uint8_t flags, uint32_t when) {
  if (msgLogN == MSG_LOG) { memmove(msgLog, msgLog + 1, sizeof(MsgLog) * (MSG_LOG - 1)); msgLogN--; }
  MsgLog& m = msgLog[msgLogN++];
  strlcpy(m.who, who, sizeof(m.who));
  m.kind = kind; m.flags = flags; m.when = when;
  msgSave();
}
int unreadCount(const char* who) {
  int n = 0;
  for (int i = 0; i < msgLogN; i++) if ((msgLog[i].flags & MSG_UNREAD) && (!who || strcmp(msgLog[i].who, who) == 0)) n++;
  return n;
}
void markRead(const char* who) {
  bool changed = false;
  for (int i = 0; i < msgLogN; i++) if ((msgLog[i].flags & MSG_UNREAD) && strcmp(msgLog[i].who, who) == 0) { msgLog[i].flags &= ~MSG_UNREAD; changed = true; }
  if (changed) msgSave();
}
uint32_t epochNow() { return timeOK ? (uint32_t)time(nullptr) : 0; }
// The relay took the first n things that were waiting to go: they are no longer pending
void msgSent(int n) {
  bool changed = false;
  for (int i = 0; i < msgLogN && n > 0; i++) if (msgLog[i].flags & MSG_PENDING) { msgLog[i].flags &= ~MSG_PENDING; n--; changed = true; }
  if (changed) msgSave();
}
// After a restart: whatever never went out is still owed, so it goes back in the queue (the queue itself is not saved)
void outboxFromLedger() {
  int n = 0;
  for (int i = 0; i < msgLogN && n < MAX_OUTBOX; i++) {
    if ((msgLog[i].flags & (MSG_MINE | MSG_PENDING)) != (MSG_MINE | MSG_PENDING)) continue;
    memset(&outbox[n], 0, sizeof(outbox[0]));
    strlcpy(outbox[n].who, msgLog[i].who, sizeof(outbox[0].who));
    outbox[n].kind = msgLog[i].kind;
    n++;
  }
  outboxN = n;
}

void friendLabel(const char* id, char* out, size_t n) {
  for (int i = 0; i < friendN; i++) {
    if (strcmp(friends[i].id, id) != 0) continue;
    const char* kind = PET_NAME[friends[i].pet % PK_COUNT];
    const char* own = friends[i].pname;                  // its own name, if it has been given one: "Sam's Biscuit"
    if (friends[i].name[0]) snprintf(out, n, "%s's %s", friends[i].name, own[0] ? own : kind);
    else if (own[0]) snprintf(out, n, "%s", own);
    else snprintf(out, n, "%s %s", kind[0] == 'a' ? "An" : "A", kind);
    return;
  }
  snprintf(out, n, "A friend");
}
// Just the name for the ledger: the owner's name, or the creature ("Kitten")
void friendShort(const char* id, char* out, size_t n) {
  for (int i = 0; i < friendN; i++) {
    if (strcmp(friends[i].id, id) != 0) continue;
    if (friends[i].name[0]) strlcpy(out, friends[i].name, n);
    else if (friends[i].pname[0]) strlcpy(out, friends[i].pname, n);
    else strlcpy(out, PET_LABEL[friends[i].pet % PK_COUNT], n);
    return;
  }
  strlcpy(out, "Friend", n);
}

// (v0.11.19) What a friend is called in what goes to the relay for the voice: its creature's own name, or the kind
// of creature it is. Never its owner's name: a person's name is not handed on to the service that writes the lines.
// (On the toy's own screen friends are named as ever: that goes nowhere.)
void friendForVoice(const char* id, char* out, size_t n) {
  for (int i = 0; i < friendN; i++) {
    if (strcmp(friends[i].id, id) != 0) continue;
    const char* kind = PET_NAME[friends[i].pet % PK_COUNT];
    if (friends[i].pname[0]) strlcpy(out, friends[i].pname, n);
    else snprintf(out, n, "%s %s", kind[0] == 'a' ? "an" : "a", kind);
    return;
  }
  strlcpy(out, "a friend", n);
}

void friendNoteSet(const char* text, unsigned long ms) {
  strlcpy(friendNote, text, sizeof(friendNote));
  friendNoteUntil = millis() + ms;
}

// (v0.11.22) Tic-tac-toe's messages share the queue below and the relay's answer. A game message is put in the
// queue by tttSend (never by outboxPut: it has no row in the mail, earns nothing and says nothing on the screen).
// This is what the functions here need of it; the rest is in "TIC-TAC-TOE, part A", further down.
struct TttIn { char who[8]; uint8_t kind; };           // one game message as it came in
#define TTT_IN_MAX 24                                  // how many are kept from one answer (the relay hands over six messages at a time)
extern TttIn netTtt[TTT_IN_MAX];                       // handed over by the internet task, like netInbox
extern volatile int netTttN;
extern char netTttLost[MAX_FRIENDS][8];                // friends with a game message in that answer that there was no room to keep
extern volatile int netTttLostN;
int outboxWaves();
void tttSent(int n, unsigned long now);
bool tttFlush();
void tttLostTrack(const char* from, unsigned long now);
unsigned long tttNextAsk(unsigned long now);
unsigned long tttAfterMove(unsigned long now);
unsigned long tttRetryMs();
extern uint8_t tttFails;

// One thing for the friend now selected goes in the queue and in the ledger, and the relay is called at once.
// False: the queue is full, and it said so. (Shared by the things to send and, since v0.11.20, by visits.)
bool outboxPut(int kind, unsigned long now) {
  if (outboxN >= MAX_OUTBOX) { friendNoteSet("Slow down!", 2500); return false; }
  // Safe even while a request is running: that request only sends what was waiting when it began,
  // and this one goes on the next visit, straight after.
  strlcpy(outbox[outboxN].who, friends[friendSel].id, sizeof(outbox[0].who));
  outbox[outboxN].kind = (uint8_t)kind;
  outboxN = outboxN + 1;
  msgAdd(friends[friendSel].id, (uint8_t)kind, MSG_MINE | MSG_PENDING, epochNow());   // pending until the relay has it
  threadScroll = 0;
  friendNextAt = now;                                    // go now
  friendAskAt = now ? now : 1;
  return true;
}
void queueWave(int kind, unsigned long now) {
  if (!friendN) return;
  if (!outboxPut(kind, now)) return;
  happened(EV_MSG_OUT, kind, friends[friendSel].id); hintDid(H_SEND);
  friendNoteSet("Sending...", 20000);
  sfxPoint();
  playXp(PLAY_OTHER, 0.5f);
}

// How long to wait after a visit for waves failed (no WiFi here, or the relay did not answer): 1, 2, 5, 10, then
// every 20 minutes. Away from home this keeps the radio off: before v0.11 it tried for 20 seconds every minute.
// Opening Friends or sending something still tries at once.
unsigned long friendRetryDelay() {
  const unsigned long steps[5] = { 60000UL, 120000UL, 300000UL, 600000UL, 1200000UL };
  return steps[friendFails < 1 ? 0 : (friendFails > 5 ? 4 : friendFails - 1)];
}

// The answer from the relay, handed over by the internet task
void friendResults(unsigned long now) {
  int sent = netOutSent;
  netOutSent = 0;
  if (netFriendN >= 0) {
    char keep[8] = "";
    if (friendN) strlcpy(keep, friends[friendSel].id, sizeof(keep));
    friendN = netFriendN;
    memcpy(friends, netFriends, sizeof(Friend) * friendN);
    friendSel = 0;
    for (int i = 0; i < friendN; i++) if (strcmp(friends[i].id, keep) == 0) friendSel = i;
    int got = 0;
    uint32_t e = epochNow();
    bool looking = ui == UI_THREAD && friendN;           // the thread with this friend is open: it is read already
    TttIn games[MAX_INBOX]; int gameN = 0;               // (v0.11.22) game messages are no waves: no mail, no paper plane (see below)
    for (int i = 0; i < netInboxN; i++) {
      const WaveMsg& w = netInbox[i];
      if (isTtt(w.kind)) {                               // (the reader keeps them apart already; this is for one that was not)
        if (gameN < MAX_INBOX) { strlcpy(games[gameN].who, w.who, sizeof(games[0].who)); games[gameN].kind = w.kind; gameN++; }
        continue;
      }
      bool seen = looking && strcmp(friends[friendSel].id, w.who) == 0;
      msgAdd(w.who, w.kind, seen ? 0 : MSG_UNREAD, e && e > w.age ? e - w.age : e);
      if (inboxN < MAX_INBOX) inbox[inboxN++] = w;
      got++;
    }
    netInboxN = 0;
    for (int i = 0; i < netReactN; i++)                  // what it will say about each one when it arrives on screen
      for (int j = inboxN - 1; j >= 0; j--)
        if (!inbox[j].react[0] && inbox[j].kind == netReact[i].kind && strcmp(inbox[j].who, netReact[i].who) == 0) { strlcpy(inbox[j].react, netReact[i].text, sizeof(inbox[j].react)); break; }
    for (int i = 0; i < netIdleN && talkIdleN < TALK_LINES; i++) strlcpy(talkIdle[talkIdleN++], netIdle[i], sizeof(talkIdle[0]));
    for (int i = 0; i < netTapN && talkTapN < TALK_LINES; i++) strlcpy(talkTap[talkTapN++], netTap[i], sizeof(talkTap[0]));
    if (netHum[0] && !humTune[0]) strlcpy(humTune, netHum, sizeof(humTune));
    netIdleN = 0; netTapN = 0; netReactN = 0;
    if (got) { char n[16]; snprintf(n, sizeof(n), "%d", got); logLine("waves in", n); }
    if (sent > 0) {
      int waves = 0;                                     // (v0.11.22) game messages went in the same queue, but the mail and the notes know nothing of them
      for (int i = 0; i < sent && i < outboxN; i++) if (!isTtt(outbox[i].kind)) waves++;
      for (int i = sent; i < outboxN; i++) outbox[i - sent] = outbox[i];
      outboxN -= sent;
      msgSent(waves);
      tttSent(sent - waves, now);
      if (waves) {
        char n[16]; snprintf(n, sizeof(n), "%d", waves); logLine("waves out", n);
        if (!outboxWaves()) friendNoteSet("Sent!", 2500);
      }
    }
    relayRefusedLogged = false;
    // (v0.11.22) Tic-tac-toe. Game messages go straight to the board, in the order they came, and only now that
    // the queue has been cleared of what the relay took: one of them may call for an answer, which needs room.
    tttFlush();
    for (int i = 0; i < gameN; i++) tttArrive(games[i].who, games[i].kind, now);
    for (int i = 0; i < netTttN && i < TTT_IN_MAX; i++) tttArrive(netTtt[i].who, netTtt[i].kind, now);
    for (int i = 0; i < netTttLostN && i < MAX_FRIENDS; i++) tttLostTrack(netTttLost[i], now);
    netTttN = 0; netTttLostN = 0;
  } else {
    if (outboxWaves()) friendNoteSet(relayStatus == 403 ? "The relay said no" : "Not sent yet", 4000);
    if ((relayStatus == 403 || relayStatus == 400) && !relayRefusedLogged) { relayRefusedLogged = true; logLine("relay refused", relayWhy); }
  }
  // It worked: back to every minute (or at once, if more was tapped while that request was running).
  // It failed: wait longer each time.
  if (netFriendN >= 0) {
    if (friendFails > 0 && netFriendsOnly) fetchNow = true;     // back in reach: the weather and the clock straight after
    friendFails = 0; friendAskAt = 0;
    tttFails = 0;
    friendNextAt = outboxN ? now : now + FRIEND_CHECK_S * 1000UL;
    if (!outboxN && tttWantsRadio()) friendNextAt = tttNextAsk(now);      // (v0.11.22) the board is open: again in a few seconds
    else if (outboxN && !outboxWaves()) friendNextAt = tttAfterMove(now); // only game messages are waiting: at once, but a second apart
  }
  else if (tttWantsRadio()) {                            // (v0.11.22) the board is open: asked again sooner than the usual waits, but
    if (!friendFails) friendFails = 1;                   // less and less often. The usual count of failures is not run up by these, so
    friendNextAt = now + tttRetryMs();                   // that when the board shuts the usual waits begin at their beginning
  }
  else { friendFails++; friendNextAt = now + friendRetryDelay(); }
}

void sfxFart() { beep(110, 140); beep(82, 200); beep(98, 120); }

// ---------- What happens to it (v0.11.1): a diary for later, and "what just happened" for its voice ----------
// One call, happened(), for every moment worth keeping. It feeds three things:
//  1. The diary, kept in the settings store, so that a scrapbook can one day show a history that was being
//     written all along. Nothing shows it yet; serial key D prints it.
//  2. "What just happened": the last few moments, sent to the relay when it asks for lines, so that its voice
//     talks about its day.
//  3. Its own lines (further down), which are picked to fit what just happened.
// Nothing is recorded before the setup page has been filled in: the history is the owner's, from their first day.
//
// The diary is three small blocks, each saved on its own:
//   "dcore"  for each kind of moment, when it first happened and how many times since; when each level was
//            reached; which kinds of weather it has seen. Never thrown away.
//   "ddays"  one line per day: how many pettings, boops, snacks, games and messages. The newest 60 days, except
//            that the first week is kept for good.
//   "dlog"   dated moments that carry a detail (a level, a score, a friend, a kind of weather): the newest 96.
// Times: with the clock unknown (no WiFi since it started) a time is a guess, the last real time it knew when it
// started plus how long it has been running, and is marked as a guess. When the clock is set, this run's guesses
// are put right. The same thing twice running is written once, and counts stop at their top instead of wrapping.
// Updates: each block starts with a version number. A block written by a NEWER version is left exactly as it is
// (an update that would not start must not cost the diary) and nothing is recorded until that version is back.
// The gift-wrap reset wipes the settings store and the diary with it.
DiaryCore dCore; DiaryDays dDays; DiaryLog dLog;
bool diaryOn = true;                       // false: a newer version's diary is in the store, hands off
bool dCoreDirty = false, dDaysDirty = false, dLogDirty = false, diaryFullSaid = false;
unsigned long diarySoonAt = 0, dDaysSavedAt = 0;
uint32_t diaryBootBase = 0;                // the last real time it knew when it started
uint64_t dRunFirst = 0;                    // this run's guessed times, to put right when the clock is set
int dRunNotes = 0, dRunDays = 0;
Recent recent[RECENT_N]; int recentN = 0;
unsigned long ownRemarkAt = 0, ownTryAt = 0, ownSoonAt = 0;
bool travelNap = TRAVEL_NAP_DEFAULT;       // see "Naps"; key V
const char* const EV_NAME[EV_KINDS] = { "", "met", "boop", "petting", "snack", "hop game", "best score", "ball", "hide and seek", "house visit",
  "dance", "dizzy", "grumpy", "trick", "message in", "message out", "woke from a nap", "morning", "bedtime", "plugged in", "level", "weather",
  "named", "update", "birthday", "gotcha day", "holiday", "friend", "went visiting", "had a visitor", "tic-tac-toe" };

uint32_t diaryTime(bool& guess) {
  guess = !timeOK;
  uint32_t t = timeOK ? (uint32_t)time(nullptr) : diaryBootBase + (uint32_t)(millis() / 1000UL);
  return t ? t : 1;
}
// Days are counted in local time, from a day a while before the first gift, so that they fit in two bytes
uint16_t diaryDayAt(uint32_t t, long offset) {
  long d = (long)(((long long)t + offset) / 86400LL) - 20000L;
  return d < 0 ? 0 : (d > 65000L ? (uint16_t)65000 : (uint16_t)d);
}
uint16_t diaryDayOf(uint32_t t) { return diaryDayAt(t, utcOffset); }
void diaryMark(int bit, bool guess) {
  uint32_t m = (uint32_t)1 << (bit % 32);
  if (guess) dCore.guessed[bit / 32] |= m; else dCore.guessed[bit / 32] &= ~m;
}
uint8_t sat8(int v) { return v > 255 ? 255 : (uint8_t)v; }
// The day list in order of day, with two lines for one day made into one. (A day whose date is a guess keeps a
// line of its own beside a day whose date is known: what happened on it may belong to a later day.)
static inline long diaryDayKey(const DiaryDay& d) { return (long)d.day * 2 + ((d.flags & DF_GUESS) ? 1 : 0); }
void diaryDaysTidy() {
  for (int i = 1; i < dDays.n; i++) {
    DiaryDay d = dDays.d[i]; int j = i - 1;
    while (j >= 0 && diaryDayKey(dDays.d[j]) > diaryDayKey(d)) { dDays.d[j + 1] = dDays.d[j]; j--; }
    dDays.d[j + 1] = d;
  }
  int w = 0;
  for (int i = 0; i < dDays.n; i++) {
    if (w && diaryDayKey(dDays.d[w - 1]) == diaryDayKey(dDays.d[i])) {
      DiaryDay& x = dDays.d[w - 1]; const DiaryDay y = dDays.d[i];
      x.pets = sat8(x.pets + y.pets); x.boops = sat8(x.boops + y.boops); x.snacks = sat8(x.snacks + y.snacks);
      x.plays = sat8(x.plays + y.plays); x.msgs = sat8(x.msgs + y.msgs);
      x.flags |= y.flags;
    } else dDays.d[w++] = dDays.d[i];
  }
  dDays.n = (uint8_t)w;
}
void diaryNote(uint8_t kind, uint8_t a, uint16_t b, uint32_t t, bool guess);
// Is today a special day? Asked (from diaryTick, once it knows the real date and is not in demo mode) after
// today's line is made and after the clock is set: a line made before then could not know. Each special day is
// marked once, however often this is asked.
bool dSpecialAsk = false;
bool diaryDaysInOrder() { for (int i = 1; i < dDays.n; i++) if (dDays.d[i].day < dDays.d[i - 1].day) return false; return true; }
// (v0.11.18) Its first time zone has just arrived. The clock is set before the weather report that brings the zone,
// so until now it counted days from Greenwich: for as long as the requests took, or, when the weather service did
// not answer, until this later visit. West of Greenwich in the evening Greenwich is already on tomorrow. What
// happened in that time was filed under tomorrow's date, and from here on the list would go on with today's: two
// lines for one evening, the later day first. So a line filed under Greenwich's today, when that is a day ahead of
// the unit's own, is moved to its own today: everything on it happened since Greenwich's midnight, which was this
// afternoon here. Then the list is put in order, which makes one line of two for the same day.
// East of Greenwich those moments are filed under yesterday. That line is left as it is: part of what is on it may
// really have been yesterday, and it is in order where it stands. A day whose date is a guess is never touched here
// (diaryClockSet puts those right). Only called from the main loop.
void diaryZoneFirst() {
  if (!diaryOn || !timeOK) return;                       // (no clock yet: every date so far is a guess, and is put right when it is set)
  uint32_t now = (uint32_t)time(nullptr);
  uint16_t theirs = diaryDayAt(now, 0), ours = diaryDayOf(now);       // today in Greenwich (no zone is an offset of none), and here
  bool changed = false;
  if (theirs > ours)
    for (int i = dDays.n - 1; i >= 0 && i >= dDays.n - 3; i--)
      if (dDays.d[i].day == theirs && !(dDays.d[i].flags & DF_GUESS)) { dDays.d[i].day = ours; changed = true; }
  if (changed || !diaryDaysInOrder()) {
    diaryDaysTidy();
    dSpecialAsk = true;                                  // (the line was made before it could know what day it was here)
    dDaysDirty = true;
    diarySave(true);                                     // written at once, not at the day list's usual ten minutes: this comes once in a
  }                                                      // unit's life, and a unit switched off before then would keep the line as it was
}
void diarySpecialDay(DiaryDay* d, uint32_t t) {
  if (!timeOK || diaryDayOf(t) != diaryDayOf((uint32_t)time(nullptr))) return;      // (a line for a day gone by: no telling)
  bool theDay = false;
  int hat = holidayHat(&theDay);
  uint8_t kinds[3], args[3]; int n = 0;
  if (theDay && hat != HAT_NONE) { kinds[n] = EV_HOLIDAY; args[n++] = (uint8_t)hat; }
  if (birthdayToday()) { kinds[n] = EV_BIRTHDAY; args[n++] = 0; }
  if (gotchaToday(nullptr)) { kinds[n] = EV_GOTCHA; args[n++] = 0; }
  for (int i = 0; i < n; i++) {
    d->flags |= DF_SPECIAL;
    bool noted = false;
    for (int j = dLog.n - 1; j >= 0 && !noted; j--) noted = dLog.e[j].kind == kinds[i] && diaryDayOf(dLog.e[j].when) == diaryDayOf(t);
    if (noted) continue;
    if (!dCore.first[kinds[i]]) { dCore.first[kinds[i]] = t; diaryMark(kinds[i], false); }
    if (dCore.count[kinds[i]] < 65535) dCore.count[kinds[i]]++;
    diaryNote(kinds[i], args[i], 0, t, false);
    dCoreDirty = true;
  }
}
// Today's line in the day list (made if this is the day's first moment)
DiaryDay* diaryToday(uint32_t t, bool guess) {
  uint16_t day = diaryDayOf(t);
  for (int i = dDays.n - 1; i >= 0 && i >= dDays.n - 3; i--)
    if (dDays.d[i].day == day && ((dDays.d[i].flags & DF_GUESS) != 0) == guess) return &dDays.d[i];
  if (dDays.n >= DIARY_DAYS) {                           // full: the oldest goes, but the first week stays for good
    memmove(&dDays.d[DIARY_KEEP], &dDays.d[DIARY_KEEP + 1], sizeof(DiaryDay) * (DIARY_DAYS - DIARY_KEEP - 1));
    dDays.n = DIARY_DAYS - 1;
  }
  DiaryDay* d = &dDays.d[dDays.n++];
  memset(d, 0, sizeof(*d));
  d->day = day;
  if (guess) { d->flags |= DF_GUESS; dRunDays++; }
  else dSpecialAsk = true;
  dDaysDirty = true;
  return d;
}
bool diaryHasNote(uint8_t kind, uint8_t a, uint16_t b) {
  for (int i = 0; i < dLog.n; i++) if ((dLog.e[i].kind & 0x7F) == kind && dLog.e[i].a == a && dLog.e[i].b == b) return true;
  return false;
}
void diaryNote(uint8_t kind, uint8_t a, uint16_t b, uint32_t t, bool guess) {
  if (dLog.n) {                                          // the same thing twice running is one thing
    const DiaryNote& last = dLog.e[dLog.n - 1];
    if ((last.kind & 0x7F) == kind && last.a == a && last.b == b && t - last.when < 3600UL) return;
  }
  if (dLog.n >= DIARY_NOTES) {                           // full: the oldest goes
    memmove(&dLog.e[0], &dLog.e[1], sizeof(DiaryNote) * (DIARY_NOTES - 1));
    dLog.n = DIARY_NOTES - 1;
  }
  DiaryNote& e = dLog.e[dLog.n++];
  e.when = t; e.kind = (uint8_t)(kind | (guess ? 0x80 : 0)); e.a = a; e.b = b;
  if (guess) dRunNotes++;
  dLogDirty = true;
  diarySoonAt = millis() + 20000UL;
}
// The day they met. A unit that was set up before it had a diary knows the day from its "Day N together" count.
void diaryMet() {
  bool guess = false;
  uint32_t t = bornEpoch ? bornEpoch : diaryTime(guess);
  dCore.first[EV_MET] = t; dCore.count[EV_MET] = 1;
  diaryMark(EV_MET, guess);
  if (guess) dRunFirst |= 1ULL << EV_MET;
  diaryNote(EV_MET, 0, 0, t, guess);
  diaryToday(t, guess);
  dCoreDirty = true;
}
// The clock has just been set: put this run's guessed times right
void diaryClockSet() {
  if (!diaryOn || (!dRunFirst && !dRunNotes && !dRunDays)) return;
  uint32_t real = (uint32_t)time(nullptr), guessNow = diaryBootBase + (uint32_t)(millis() / 1000UL);
  long long delta = (long long)real - (long long)guessNow;
  for (int k = 0; k < DIARY_KINDS; k++) if (dRunFirst & (1ULL << k)) { dCore.first[k] = (uint32_t)((long long)dCore.first[k] + delta); diaryMark(k, false); }
  for (int l = 0; l <= 20; l++) if (dRunFirst & (1ULL << (40 + l))) { dCore.levelAt[l] = (uint32_t)((long long)dCore.levelAt[l] + delta); diaryMark(40 + l, false); }
  for (int i = dLog.n - 1, left = dRunNotes; i >= 0 && left > 0; i--) {
    if (!(dLog.e[i].kind & 0x80)) continue;
    dLog.e[i].when = (uint32_t)((long long)dLog.e[i].when + delta); dLog.e[i].kind &= 0x7F; left--;
  }
  int shift = (int)diaryDayOf(real) - (int)diaryDayOf(guessNow);
  for (int i = dDays.n - 1, left = dRunDays; i >= 0 && left > 0; i--) {
    if (!(dDays.d[i].flags & DF_GUESS)) continue;
    int day = (int)dDays.d[i].day + shift;
    dDays.d[i].day = (uint16_t)(day < 0 ? 0 : day); dDays.d[i].flags &= (uint8_t)~DF_GUESS; left--;
  }
  diaryDaysTidy();
  dRunFirst = 0; dRunNotes = 0; dRunDays = 0;
  dSpecialAsk = true;                                    // (today's line was made before it could know what day it was)
  dCoreDirty = dDaysDirty = dLogDirty = true;
  diarySoonAt = millis() + 2000UL;
}
// One block from the settings store. False: a newer version wrote it, and it must be left alone.
bool diaryRead(const char* key, void* into, size_t n) {
  static uint8_t buf[sizeof(DiaryLog)];                  // (the largest block)
  size_t have = prefs.isKey(key) ? prefs.getBytesLength(key) : 0;
  if (!have) return true;                                // nothing saved yet
  if (have > sizeof(buf)) return false;                  // bigger than anything this version writes: newer
  prefs.getBytes(key, buf, have);
  if (buf[0] > DIARY_VER) return false;
  if (buf[0] == DIARY_VER && have == n) memcpy(into, buf, n);
  return true;                                           // (anything else is not a block this version can use: that block starts afresh)
}
uint8_t ownSaid[200]; bool ownSaidDirty = false;         // its own lines: the day each was last said (see "Lines of its own")
void diaryLoad() {
  memset(&dCore, 0, sizeof(dCore)); memset(&dDays, 0, sizeof(dDays)); memset(&dLog, 0, sizeof(dLog));
  dCore.ver = dDays.ver = dLog.ver = DIARY_VER; dCore.kinds = DIARY_KINDS;
  bool a = diaryRead("dcore", &dCore, sizeof(dCore)), b = diaryRead("ddays", &dDays, sizeof(dDays)), c = diaryRead("dlog", &dLog, sizeof(dLog));
  diaryOn = a && b && c;
  if (dDays.n > DIARY_DAYS) dDays.n = DIARY_DAYS;
  if (dLog.n > DIARY_NOTES) dLog.n = DIARY_NOTES;
  dCoreDirty = dDaysDirty = dLogDirty = false;
  if (diaryOn && !diaryDaysInOrder()) { diaryDaysTidy(); dDaysDirty = true; }   // (v0.11.18) a list an earlier version left with a later day
                                                                               // before an earlier one (see diaryZoneFirst) is put in order
  dRunFirst = 0; dRunNotes = 0; dRunDays = 0;
  diaryBootBase = lastSeenEpoch;
  if (!diaryOn) Serial.println("The diary in the settings store is from a newer version: leaving it alone.");
  memset(ownSaid, 0, sizeof(ownSaid)); ownSaidDirty = false;
  if (prefs.isKey("dsaid") && prefs.getBytesLength("dsaid") == sizeof(ownSaid)) prefs.getBytes("dsaid", ownSaid, sizeof(ownSaid));
}
// Forget it all (the gift-wrap reset has just emptied the settings store): nothing may be written back
void diaryWipe() {
  memset(&dCore, 0, sizeof(dCore)); memset(&dDays, 0, sizeof(dDays)); memset(&dLog, 0, sizeof(dLog));
  dCoreDirty = dDaysDirty = dLogDirty = ownSaidDirty = dSpecialAsk = false;
  diaryOn = false; diarySoonAt = 0; recentN = 0;
}
void diarySave(bool force) {
  unsigned long now = millis();
  diarySoonAt = 0;
  if (noSaves) return;
  if (ownSaidDirty && prefs.putBytes("dsaid", ownSaid, sizeof(ownSaid)) == sizeof(ownSaid)) ownSaidDirty = false;
  if (!diaryOn || !(dCoreDirty || dDaysDirty || dLogDirty)) return;
  if (prefs.freeEntries() < NVS_SPARE + DIARY_ROOM) {    // never squeeze the settings that matter more (WiFi, progress, messages)
    if (!diaryFullSaid) { diaryFullSaid = true; Serial.println("The settings store is nearly full: the diary is keeping to memory for now."); }
    return;
  }
  if (dCoreDirty && prefs.putBytes("dcore", &dCore, sizeof(dCore)) == sizeof(dCore)) dCoreDirty = false;
  if (dLogDirty && prefs.putBytes("dlog", &dLog, sizeof(dLog)) == sizeof(dLog)) dLogDirty = false;
  if (dDaysDirty && (force || !dDaysSavedAt || now - dDaysSavedAt > 600000UL)) {     // (the tallies change all day: at most every ten minutes)
    if (prefs.putBytes("ddays", &dDays, sizeof(dDays)) == sizeof(dDays)) dDaysDirty = false;
    dDaysSavedAt = now ? now : 1;
  }
}
void diaryTick(unsigned long now) {
  if (diaryOn && everSetUp && !dCore.first[EV_MET]) diaryMet();
  if (dSpecialAsk && diaryOn && everSetUp && timeOK && !demoMode) {
    dSpecialAsk = false;
    uint32_t t = (uint32_t)time(nullptr);
    for (int i = dDays.n - 1; i >= 0; i--)
      if (dDays.d[i].day == diaryDayOf(t) && !(dDays.d[i].flags & DF_GUESS)) { diarySpecialDay(&dDays.d[i], t); break; }
  }
  if (diarySoonAt && (long)(now - diarySoonAt) >= 0 && !gameOn) diarySave(false);   // (not in the middle of the hop game: a save can hold a frame up)
}
// When, as "2026-12-25 08:14" local time ("~" in front of a guess)
void diaryWhen(uint32_t t, bool guess, char* out, size_t n) {
  time_t local = (time_t)t + utcOffset;
  struct tm tmv;
  gmtime_r(&local, &tmv);
  snprintf(out, n, "%s%04d-%02d-%02d %02d:%02d", guess ? "~" : "", tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min);
}
void diaryPrint() {
  char w[24];
  if (!diaryOn) { Serial.println("Diary: written by a newer version, left alone."); return; }
  int kinds = 0;
  for (int k = 1; k < EV_KINDS; k++) if (dCore.first[k]) kinds++;
  size_t freeNow = prefs.freeEntries();
  Serial.printf("Diary: %d kinds of moment, %d days, %d dated moments. %u bytes in the settings store, which has %u entries to spare (it pauses under %d).\n",
                kinds, (int)dDays.n, (int)dLog.n, (unsigned)(sizeof(dCore) + sizeof(dDays) + sizeof(dLog)),
                (unsigned)(freeNow > NVS_SPARE ? freeNow - NVS_SPARE : 0), DIARY_ROOM);
  for (int k = 1; k < EV_KINDS; k++) {
    if (!dCore.first[k]) continue;
    diaryWhen(dCore.first[k], (dCore.guessed[k / 32] >> (k % 32)) & 1, w, sizeof(w));
    Serial.printf("  first %-16s %s   %u in all\n", EV_NAME[k], w, (unsigned)dCore.count[k]);
  }
  for (int l = 1; l <= 20; l++) {
    if (!dCore.levelAt[l]) continue;
    diaryWhen(dCore.levelAt[l], (dCore.guessed[(40 + l) / 32] >> ((40 + l) % 32)) & 1, w, sizeof(w));
    Serial.printf("  level %-2d               %s\n", l, w);
  }
  for (int i = 0; i < dDays.n; i++) {
    const DiaryDay& d = dDays.d[i];
    diaryWhen((uint32_t)(((long long)d.day + 20000LL) * 86400LL - utcOffset), (d.flags & DF_GUESS) != 0, w, sizeof(w));
    w[strlen(w) - 6] = 0;                                  // the date alone
    Serial.printf("  day %s: pettings %d, boops %d, snacks %d, play %d, messages %d%s%s%s%s\n", w, d.pets, d.boops, d.snacks, d.plays, d.msgs,
                  (d.flags & DF_GAME) ? ", hop game" : "", (d.flags & DF_HOUSE) ? ", house" : "", (d.flags & DF_DANCE) ? ", danced" : "", (d.flags & DF_LEVEL) ? ", leveled up" : "");
  }
  for (int i = 0; i < dLog.n; i++) {
    const DiaryNote& e = dLog.e[i];
    int k = e.kind & 0x7F;
    diaryWhen(e.when, (e.kind & 0x80) != 0, w, sizeof(w));
    Serial.printf("  %s  %s", w, k < EV_KINDS ? EV_NAME[k] : "?");
    if (k == EV_LEVEL) Serial.printf(" %d", (int)e.a);
    else if (k == EV_BEST) Serial.printf(" %u", (unsigned)e.b);
    else if (k == EV_WX && e.a < W_COUNT) Serial.printf(": first %s", WX_NAME[e.a]);
    else if (k == EV_FRIEND) Serial.printf(": first message from %02X%04X", (unsigned)e.a, (unsigned)e.b);
    else if (k == EV_UPDATE) Serial.printf(" to v%u.%u.%u", (unsigned)e.a, (unsigned)(e.b >> 8), (unsigned)(e.b & 0xFF));
    Serial.println();
  }
}

// What just happened, newest first. The same kind of thing again within ten minutes is the same happening.
void recentAdd(uint8_t kind, int a, const char* who, unsigned long now) {
  int at = -1;
  for (int i = 0; i < recentN; i++) if (recent[i].kind == kind && now - recent[i].at < 600000UL) { at = i; break; }
  Recent r;
  memset(&r, 0, sizeof(r));
  r.kind = kind; r.a = a; r.at = now;
  r.told = at >= 0 && recent[at].told && now - recent[at].at < 120000UL;
  strlcpy(r.who, who ? who : "", sizeof(r.who));
  if (at < 0) at = recentN < RECENT_N ? recentN++ : RECENT_N - 1;
  for (int i = at; i > 0; i--) recent[i] = recent[i - 1];
  recent[0] = r;
}
// One of them in a few plain words, for the relay to build a line on. False: not a thing to tell.
const char* const WX_TOLD[W_COUNT] = { "the sky cleared up", "it clouded over", "it started to rain", "a storm rolled in", "it started to snow",
                                       "it got foggy", "it got windy", "it got dusty", "it got hot out", "it got cold out" };
bool recentText(const Recent& r, char* out, size_t n) {
  char who[28];
  int mk = r.a >= 0 && r.a < MK_COUNT ? r.a : (int)MK_WAVE;
  switch (r.kind) {
    case EV_BOOP:    strlcpy(out, "got booped", n); break;
    case EV_PET:     strlcpy(out, "got petted", n); break;
    case EV_SNACK:   strlcpy(out, r.a ? "ate a lightning snack off the charger" : "had a snack", n); break;
    case EV_GAME:    snprintf(out, n, "played the hop game, scored %d", r.a); break;
    case EV_BEST:    snprintf(out, n, "set a new best hop score of %d", r.a); break;
    case EV_BALL:    strlcpy(out, "chased the ball", n); break;
    case EV_HIDE:    strlcpy(out, "was found at hide and seek", n); break;
    case EV_HOUSE:   strlcpy(out, "had a visitor in its house", n); break;
    case EV_DANCE:   strlcpy(out, "danced to some music", n); break;
    case EV_DIZZY:   strlcpy(out, "got shaken and went dizzy", n); break;
    case EV_GRUMPY:  strlcpy(out, "got poked a whole lot", n); break;
    case EV_TRICK:   strlcpy(out, "did a trick", n); break;
    case EV_MSG_IN:  friendForVoice(r.who, who, sizeof(who)); snprintf(out, n, mk == MK_FLOWERS ? "got %s from %s" : "got a %s from %s", MSG_NAME[mk], who); break;
    case EV_MSG_OUT: friendForVoice(r.who, who, sizeof(who)); snprintf(out, n, mk == MK_FLOWERS ? "sent %s %s" : "sent %s a %s", who, MSG_NAME[mk]); break;
    // (v0.11.20) A visit, either way. Here the number is the thing that was left (a MsgKind), or -1 for nothing.
    case EV_VISIT_OUT:
      friendForVoice(r.who, who, sizeof(who));
      if (r.a < 0 || r.a >= MK_COUNT) snprintf(out, n, "visited %s", who);
      else snprintf(out, n, r.a == MK_FLOWERS ? "visited %s, left %s" : "visited %s, left a %s", who, MSG_NAME[r.a]);
      break;
    case EV_VISIT_IN:
      friendForVoice(r.who, who, sizeof(who));
      if (r.a < 0 || r.a >= MK_COUNT) snprintf(out, n, "%s came to visit", who);
      else snprintf(out, n, r.a == MK_FLOWERS ? "%s visited, left %s" : "%s visited, left a %s", who, MSG_NAME[r.a]);
      break;
    case EV_WOKE:    strlcpy(out, "woke up from a nap", n); break;
    case EV_MORNING: strlcpy(out, "woke up for the day", n); break;
    case EV_CHARGE:  strlcpy(out, "got plugged in to charge", n); break;
    case EV_LEVEL:   snprintf(out, n, "reached level %d", r.a); break;
    case EV_WX:      strlcpy(out, WX_TOLD[r.a >= 0 && r.a < W_COUNT ? r.a : 0], n); break;
    case EV_NAMED:   snprintf(out, n, "was given the name %s", r.who); break;
    default:         out[0] = 0; return false;
  }
  for (char* p = out; *p; p++) if (*p == ';' || *p == '~') *p = ' ';      // (these would break up the list it travels in)
  return true;
}
// Is this a thing it might remark on, with a line of its own?
bool ownRemarks(uint8_t kind) {
  return kind == EV_SNACK || kind == EV_GAME || kind == EV_BEST || kind == EV_HIDE || kind == EV_HOUSE || kind == EV_DANCE || kind == EV_DIZZY ||
         kind == EV_MSG_IN || kind == EV_MSG_OUT || kind == EV_WOKE || kind == EV_MORNING || kind == EV_CHARGE || kind == EV_LEVEL || kind == EV_TRICK ||
         kind == EV_PET || kind == EV_BALL || kind == EV_VISIT_IN || kind == EV_VISIT_OUT;
}

void happened(uint8_t kind, int a, const char* who) {
  unsigned long now = millis();
  static unsigned long lastAt[DIARY_KINDS];              // some things come in bursts: strokes, beats, stirrings
  if (kind == EV_NONE || kind >= DIARY_KINDS) return;
  unsigned long gap = kind == EV_PET ? 20000UL : (kind == EV_DANCE ? 300000UL : ((kind == EV_MORNING || kind == EV_BED) ? 6UL * 3600000UL : 0));
  bool again = gap && lastAt[kind] && now - lastAt[kind] < gap;
  lastAt[kind] = now ? now : 1;
  if (again) return;
  char text[48];
  Recent probe; memset(&probe, 0, sizeof(probe)); probe.kind = kind;
  if (recentText(probe, text, sizeof(text))) recentAdd(kind, a, who, now);
  // A remark of its own about it, in a few seconds, if the relay has given it nothing to say (at most one every 20 minutes)
  if (voiceOn && !talkIdleN && ownRemarks(kind) && (!ownRemarkAt || now - ownRemarkAt > 20UL * 60000UL)) {
    ownSoonAt = now + 6000UL + ownRand(9000);
    if (!ownSoonAt) ownSoonAt = 1;
  }
  if (!diaryOn || !everSetUp) return;
  if (!dCore.first[EV_MET]) diaryMet();                  // (the day they met comes before everything else)
  bool guess = false;
  uint32_t t = diaryTime(guess);
  if (!dCore.first[kind]) {
    dCore.first[kind] = t; diaryMark(kind, guess);
    if (guess) dRunFirst |= 1ULL << kind;
    diarySoonAt = now + 20000UL;
  }
  if (dCore.count[kind] < 65535) dCore.count[kind]++;
  dCoreDirty = true;
  DiaryDay* d = diaryToday(t, guess);
  uint8_t* tally = nullptr; uint8_t flag = 0;
  switch (kind) {
    case EV_PET:   tally = &d->pets; break;
    case EV_BOOP:  tally = &d->boops; break;
    case EV_SNACK: tally = &d->snacks; break;
    case EV_GAME:  tally = &d->plays; flag = DF_GAME; break;
    case EV_HIDE:  tally = &d->plays; flag = DF_HIDE; break;
    case EV_BALL: case EV_TRICK: case EV_TTT: tally = &d->plays; break;   // (v0.11.22) a game of tic-tac-toe finished is a game played
    case EV_MSG_IN: case EV_MSG_OUT: case EV_VISIT_IN: case EV_VISIT_OUT: tally = &d->msgs; break;   // (a visit is a message too)
    case EV_HOUSE: flag = DF_HOUSE; break;
    case EV_DANCE: flag = DF_DANCE; break;
    case EV_DIZZY: flag = DF_DIZZY; break;
    case EV_LEVEL: flag = DF_LEVEL; break;
    default: break;
  }
  if (tally && *tally < 255) { (*tally)++; dDaysDirty = true; }
  if (flag && !(d->flags & flag)) { d->flags |= flag; dDaysDirty = true; }
  switch (kind) {                                        // the moments that carry a detail go in the dated list as well
    case EV_NAMED:   diaryNote(kind, 0, 0, t, guess); break;
    case EV_UPDATE:  diaryNote(kind, (uint8_t)(a >> 16), (uint16_t)a, t, guess); break;         // the version, packed
    case EV_BEST: {                                      // one a day: a run of better and better scores is that day's best
      int at = -1;
      for (int i = dLog.n - 1; i >= 0 && at < 0; i--)
        if ((dLog.e[i].kind & 0x7F) == EV_BEST && ((dLog.e[i].kind & 0x80) != 0) == guess && diaryDayOf(dLog.e[i].when) == diaryDayOf(t)) at = i;
      if (at >= 0) { dLog.e[at].b = (uint16_t)a; dLog.e[at].when = t; dLogDirty = true; diarySoonAt = now + 20000UL; }
      else diaryNote(kind, 0, (uint16_t)a, t, guess);
      break;
    }
    case EV_LEVEL:                                       // (a level jumped over gets the same date)
      for (int l = 2; l <= a && l <= 20; l++) if (!dCore.levelAt[l]) { dCore.levelAt[l] = t; diaryMark(40 + l, guess); if (guess) dRunFirst |= 1ULL << (40 + l); }
      diaryNote(kind, (uint8_t)a, 0, t, guess);
      break;
    case EV_WX:                                          // the first time it sees each kind of weather
      if (a >= 0 && a < 16 && !(dCore.wxSeen & (1 << a))) { dCore.wxSeen |= (uint16_t)(1 << a); diaryNote(kind, (uint8_t)a, 0, t, guess); }
      break;
    case EV_MSG_IN: case EV_VISIT_IN: {                  // the first message from each friend (a visit is one too)
      unsigned long id = who ? strtoul(who, nullptr, 16) : 0;
      if (id && !diaryHasNote(EV_FRIEND, (uint8_t)(id >> 16), (uint16_t)id)) diaryNote(EV_FRIEND, (uint8_t)(id >> 16), (uint16_t)id, t, guess);
      break;
    }
    default: break;
  }
}

// ---------- Lines of its own (v0.11.1) ----------
// Handwritten lines, for when the relay has given it nothing to say: no WiFi, away from home, or the voice not
// switched on at the relay. (A unit whose owner unticked "Let it talk" stays silent.) Each line has a condition,
// and one is only said when it fits: what just happened, what is special about today, the weather, the time of
// day, its mood, the kind of creature it is, its personality, or (OW_ANY) nothing in particular. A line is not
// said again for a week, and there is a small daily allowance, so that a week away from WiFi does not wear the
// lines out. When nothing fresh fits, it says nothing. It only speaks to someone who has touched it in the last
// ten minutes: lines said on a keyring to nobody would be lines wasted. The Christmas lines make no claims about anyone.
// One kind is said even when the relay has lines waiting: the lines for a special day (its first day, Christmas
// Eve and Day, New Year, a birthday...) and for the weeks around Christmas. The relay's voice is kept off some of
// those subjects on purpose, so on such a day every other line it says on its own is one of these, while they last.
#define OWN_REST_DAYS   7
#define OWN_IDLE_A_DAY  12
#define OWN_TAP_A_DAY   10
bool ownLinesOn = true;                    // (the desktop rig switches this off for checks that are about other things)
const OwnLine OWN[] = {
  // nothing in particular
  { OW_ANY, 0, "I counted my toes. I lost count." }, { OW_ANY, 0, "Do rocks ever get bored?" }, { OW_ANY, 0, "I had a plan. It got away." },
  { OW_ANY, 0, "What is under the ground? More ground?" }, { OW_ANY, 0, "I am saving a crumb for later." }, { OW_ANY, 0, "Somebody should invent naps. Oh wait." },
  { OW_ANY, 0, "I made up a song. It has one note." }, { OW_ANY, 0, "My shadow keeps copying me." }, { OW_ANY, 0, "I almost remembered something." },
  { OW_ANY, 0, "How long is a minute, really?" }, { OW_ANY, 0, "I practiced a new face. This is it." }, { OW_ANY, 0, "I tried standing very still. Nailed it." },
  { OW_ANY, 0, "A very small bug waved at me. Maybe." }, { OW_ANY, 0, "I wonder what clouds taste like." }, { OW_ANY, 0, "Seven hops to the edge. I checked." },
  { OW_ANY, 0, "I have a favorite number. It is four." }, { OW_ANY, 0, "Tiptoeing is just quiet walking." }, { OW_ANY, 0, "I found the best spot to sit. Here." },
  { OW_ANY, 0, "Thinking a very slow thought." }, { OW_ANY, 0, "That pebble has a nice shape." }, { OW_ANY, 0, "I blinked and missed something." },
  { OW_ANY, 0, "If I had pockets, they would be full." }, { OW_ANY, 0, "I am taller when I hop." }, { OW_ANY, 0, "Was that a hiccup or an idea?" },
  { OW_ANY, 0, "Today I am mostly round." }, { OW_ANY, 0, "I won a staring contest with nothing." }, { OW_ANY, 0, "The wind has no manners." },
  { OW_ANY, 0, "I keep my best thoughts for later." },
  // when booped
  { OW_TAP, 0, "Boop received." }, { OW_TAP, 0, "Hey! Hi." }, { OW_TAP, 0, "That tickles." }, { OW_TAP, 0, "Yes? I was busy being me." },
  { OW_TAP, 0, "Again! Maybe." }, { OW_TAP, 0, "I felt that in my toes." }, { OW_TAP, 0, "You found my boop button." }, { OW_TAP, 0, "Hello up there." },
  { OW_TAP, 0, "Oh! It's you. Good." }, { OW_TAP, 0, "Boing." }, { OW_TAP, 0, "I was just thinking about that." }, { OW_TAP, 0, "Careful, I am ticklish all over." },
  { OW_TAP, 0, "One boop, received with thanks." }, { OW_TAP, 0, "Noted. Booped. Filed." },
  { OW_TAP, 0, "Beep. Wait, I don't beep." }, { OW_TAP, 0, "You have very good aim." }, { OW_TAP, 0, "Boop back! In spirit." }, { OW_TAP, 0, "Hee hee." },
  { OW_TAP, 0, "That one felt like a high five." }, { OW_TAP, 0, "I am officially booped." }, { OW_TAP, 0, "Right on the nose. Do I have one?" },
  { OW_TAP, 0, "Oh, hello finger." }, { OW_TAP, 0, "Did you feel that too?" }, { OW_TAP, 0, "Boops make me bouncy." },
  // the time of day: 0 morning, 1 afternoon, 2 evening, 3 late
  { OW_TIME, 0, "Good morning. I did a stretch." }, { OW_TIME, 0, "Morning smells like possibilities." }, { OW_TIME, 0, "I woke up before my feet did." },
  { OW_TIME, 0, "First hop of the day. Felt good." },
  { OW_TIME, 1, "Afternoon. Prime sitting weather." }, { OW_TIME, 1, "The middle of the day is the longest." }, { OW_TIME, 1, "Snack o'clock is any minute now." },
  { OW_TIME, 2, "The sky is getting sleepy colors." }, { OW_TIME, 2, "Evening. I did a lot of nothing today." }, { OW_TIME, 2, "Almost star time." },
  { OW_TIME, 3, "It is late. I am practicing yawns." }, { OW_TIME, 3, "Everything is quiet. I like quiet." }, { OW_TIME, 3, "Up late. My pillow is waiting." },
  // the weather on the screen
  { OW_WX, W_CLEAR, "Blue sky. I checked all of it." }, { OW_WX, W_CLEAR, "Good day for a long look around." },
  { OW_WX, W_CLOUDY, "That cloud looks like a bigger cloud." }, { OW_WX, W_CLOUDY, "Gray sky. Cozy sky." },
  { OW_WX, W_RAIN, "Rain! The puddles are back." }, { OW_WX, W_RAIN, "I like the sound rain makes." },
  { OW_WX, W_STORM, "Big rumbles. I am being brave." }, { OW_WX, W_STORM, "Thunder is just the sky clapping." },
  { OW_WX, W_SNOW, "Snow! Everything is quieter." }, { OW_WX, W_SNOW, "I caught a snowflake. It left." },
  { OW_WX, W_FOG, "Fog. The world is being shy." }, { OW_WX, W_FOG, "I can't see far. Mysterious." },
  { OW_WX, W_WIND, "The wind keeps moving my thoughts." }, { OW_WX, W_WIND, "Whoosh. That was a big one." },
  { OW_WX, W_DUST, "Dusty out. I am squinting." }, { OW_WX, W_DUST, "The air is wearing a sweater." },
  { OW_WX, W_HOT, "It is hot. I am mostly melting." }, { OW_WX, W_HOT, "Too warm to hop. Almost." },
  { OW_WX, W_COLD, "Brr. My toes are thinking warm." }, { OW_WX, W_COLD, "Cold enough to see my breath. Fun." },
  // the kind of creature it is
  { OW_PET, PK_DINO, "Rawr. That was my quiet one." }, { OW_PET, PK_DINO, "My tail has a mind of its own." }, { OW_PET, PK_DINO, "I am small, but my roar is medium." },
  { OW_PET, PK_DINO, "Stomp, stomp. Very tiny stomps." },
  { OW_PET, PK_SQUATCH, "Big feet, soft steps." }, { OW_PET, PK_SQUATCH, "Nobody ever gets a clear photo of me." }, { OW_PET, PK_SQUATCH, "I comb my fur with the wind." },
  { OW_PET, PK_SQUATCH, "I am excellent at hide and seek." },
  { OW_PET, PK_AXOLOTL, "My gills are doing their wiggle." }, { OW_PET, PK_AXOLOTL, "I smile a lot. It is just my face." }, { OW_PET, PK_AXOLOTL, "Glub. That means hello." },
  { OW_PET, PK_AXOLOTL, "I am part water, part wiggle." },
  { OW_PET, PK_KITTEN, "I knocked nothing off anything. Yet." }, { OW_PET, PK_KITTEN, "Purr mode: on." }, { OW_PET, PK_KITTEN, "I chased my tail. It won." },
  { OW_PET, PK_KITTEN, "Whiskers say it is a good day." },
  // its personality: 0 Mellow, 1 Steady, 2 Peppy
  { OW_PEP, 0, "No rush. The day will wait." }, { OW_PEP, 0, "Slow is my favorite speed." }, { OW_PEP, 0, "I am just sitting. It is going well." }, { OW_PEP, 0, "Cozy thoughts only." },
  { OW_PEP, 1, "I notice things. That is my hobby." }, { OW_PEP, 1, "One thing at a time. This one." }, { OW_PEP, 1, "I looked left. Then right. All good." },
  { OW_PEP, 1, "Everything is where I left it." },
  { OW_PEP, 2, "Hop hop hop! That is three!" }, { OW_PEP, 2, "I have so many ideas! Zero plans!" }, { OW_PEP, 2, "So much to do! Or nothing! Fast!" },
  { OW_PEP, 2, "I could run in a circle forever!" },
  // what just happened
  { OW_AFTER, EV_WOKE, "That nap was just right." }, { OW_AFTER, EV_WOKE, "I am back. Was there a snack?" }, { OW_AFTER, EV_WOKE, "Mm. I dreamed about soup." },
  { OW_AFTER, EV_MORNING, "I slept like a pebble." }, { OW_AFTER, EV_MORNING, "New day. Same great me." },
  { OW_AFTER, EV_SNACK, "Yum. That was a good one." }, { OW_AFTER, EV_SNACK, "Crumbs are just tiny seconds." }, { OW_AFTER, EV_SNACK, "Snack: complete. Mood: excellent." },
  { OW_AFTER, EV_SNACK, "I chewed that very thoroughly." },
  { OW_AFTER, EV_GAME, "Good hopping. My legs say hi." }, { OW_AFTER, EV_GAME, "I jumped over so many things." }, { OW_AFTER, EV_GAME, "Phew. Hop champion needs a sit." },
  { OW_AFTER, EV_BEST, "A new best! I am unstoppable-ish." },
  { OW_AFTER, EV_BALL, "The ball and I have an understanding." }, { OW_AFTER, EV_BALL, "I almost caught it. Almost counts." },
  { OW_AFTER, EV_PET, "That was nice. I feel all warm." }, { OW_AFTER, EV_PET, "Pets are the best invention." }, { OW_AFTER, EV_PET, "Mmm. That is the spot." },
  { OW_AFTER, EV_HIDE, "Found! I will hide better next time." }, { OW_AFTER, EV_HIDE, "My hiding spot was pretty good." },
  { OW_AFTER, EV_HOUSE, "Thanks for visiting my house." }, { OW_AFTER, EV_HOUSE, "I tidied up. It does not show." },
  { OW_AFTER, EV_DANCE, "Good song. My feet agree." }, { OW_AFTER, EV_DANCE, "I have moves. Three of them." },
  { OW_AFTER, EV_DIZZY, "The world is still spinning a bit." }, { OW_AFTER, EV_DIZZY, "Whoa. I saw two of everything." },
  { OW_AFTER, EV_MSG_IN, "I got mail! I love mail." }, { OW_AFTER, EV_MSG_IN, "Somebody thought of us. Nice." },
  { OW_AFTER, EV_MSG_OUT, "Sent! Off it goes." }, { OW_AFTER, EV_MSG_OUT, "I hope they like it." },
  { OW_AFTER, EV_CHARGE, "Mmm. Lightning snacks." }, { OW_AFTER, EV_CHARGE, "Charging. My toes are buzzing." },
  { OW_AFTER, EV_LEVEL, "I leveled up. I feel taller." }, { OW_AFTER, EV_LEVEL, "Look at me, growing and stuff." },
  { OW_AFTER, EV_TRICK, "Ta-da! Thank you, thank you." },
  // its mood: 0 low, 1 happy
  { OW_MOOD, 0, "A snack would be nice. No rush." }, { OW_MOOD, 0, "I could go for a game sometime." }, { OW_MOOD, 0, "Quiet day. I am okay with quiet." },
  { OW_MOOD, 1, "I feel good. No reason. Just do." }, { OW_MOOD, 1, "Today is a good one." },
  // what is special about today
  { OW_DAY, OD_FIRST, "Hello! I live here now." }, { OW_DAY, OD_FIRST, "So this is home. I like it." }, { OW_DAY, OD_FIRST, "Nice to meet you. I am new." },
  { OW_DAY, OD_DECEMBER, "The lights are my favorite part." }, { OW_DAY, OD_DECEMBER, "It smells like cookies. I hope." }, { OW_DAY, OD_DECEMBER, "I made a snowflake. It melted." },
  { OW_DAY, OD_DECEMBER, "December feels sparkly." },
  { OW_DAY, OD_XMAS_EVE, "I am listening for sleigh bells." }, { OW_DAY, OD_XMAS_EVE, "Too excited to nap. Almost." }, { OW_DAY, OD_XMAS_EVE, "Tonight feels like magic." },
  { OW_DAY, OD_XMAS, "Merry Christmas! I like today." }, { OW_DAY, OD_XMAS, "Best. Morning. Ever." }, { OW_DAY, OD_XMAS, "Today feels extra sparkly." },
  { OW_DAY, OD_AFTER_XMAS, "I am still full of Christmas." },
  { OW_DAY, OD_NEWYEAR, "Happy New Year! I stayed up. Sort of." }, { OW_DAY, OD_NEWYEAR, "A whole new year to hop in." },
  { OW_DAY, OD_HALLOWEEN, "Happy Halloween! I am dressed as me." }, { OW_DAY, OD_HALLOWEEN, "I hope there is candy for small pets." },
  { OW_DAY, OD_BIRTHDAY, "It is your birthday! I knew that." }, { OW_DAY, OD_BIRTHDAY, "Happy birthday! I practiced all week." },
  { OW_DAY, OD_GOTCHA, "Today is our day. Happy us." },
  { OW_DAY, OD_WINTER, "Winter is cozy season." }, { OW_DAY, OD_SPRING, "Things are growing. Me too, maybe." },
  { OW_DAY, OD_SUMMER, "Long days. More time for sitting." }, { OW_DAY, OD_FALL, "The leaves are showing off." },
  { OW_DAY, OD_HEARTS, "Happy heart day. Here is a heart." }, { OW_DAY, OD_THANKS, "I am thankful for snacks. And you." }, { OW_DAY, OD_JULY4, "Happy 4th! I like the sparkly part." },
  // (v0.11.20) after a visit, either way. New lines go here, at the end: the said-list keeps each line by its place.
  { OW_AFTER, EV_VISIT_IN, "A visitor! I love visitors." }, { OW_AFTER, EV_VISIT_IN, "Somebody came all this way for me." },
  { OW_AFTER, EV_VISIT_OUT, "I went visiting. I wiped my feet." }, { OW_AFTER, EV_VISIT_OUT, "What a nice house they have." },
};
#define OWN_N ((int)(sizeof(OWN) / sizeof(OWN[0])))
static_assert(sizeof(OWN) / sizeof(OWN[0]) <= sizeof(ownSaid), "more lines than the said-list has room for");
uint32_t ownSeed = 0;
uint8_t ownDayNo = 0, ownIdleToday = 0, ownTapToday = 0;
// Its own dice, so that adding lines does not change how the rest of its world rolls
uint32_t ownRand(uint32_t n) {
  if (!ownSeed) ownSeed = ((uint32_t)(ESP.getEfuseMac() >> 4) ^ (uint32_t)(millis() * 2654435761UL) ^ lastSeenEpoch) | 1;
  ownSeed ^= ownSeed << 13; ownSeed ^= ownSeed >> 17; ownSeed ^= ownSeed << 5;
  return n ? ownSeed % n : 0;
}
int pepClass() { return pep < 0.97f ? 0 : (pep < 1.12f ? 1 : 2); }
// What is special about today (up to three things), and the season. Nothing, with the clock unknown.
void ownToday(uint8_t days[3], uint8_t& season) {
  days[0] = days[1] = days[2] = OD_NONE; season = OD_NONE;
  int mon, mday, yday, hour, n = 0;
  if (!localDate(mon, mday, yday, hour)) return;
  bool theDay = false;
  int hat = holidayHat(&theDay);
  if (birthdayToday()) days[n++] = OD_BIRTHDAY;
  if (gotchaToday(nullptr) && n < 3) days[n++] = OD_GOTCHA;
  if (daysTogether() == 1 && n < 3) days[n++] = OD_FIRST;
  uint8_t h = OD_NONE;
  if (mon == 12 && mday == 24) h = OD_XMAS_EVE;
  else if (theDay) h = hat == HAT_SANTA ? OD_XMAS : (hat == HAT_NEWYEAR ? OD_NEWYEAR : (hat == HAT_WITCH ? OD_HALLOWEEN : (hat == HAT_HEARTS ? OD_HEARTS :
                       (hat == HAT_PILGRIM ? OD_THANKS : (hat == HAT_USA ? OD_JULY4 : OD_NONE)))));
  if (h != OD_NONE && n < 3) days[n++] = h;
  if (mon == 12 && mday < 24) season = OD_DECEMBER;
  else if (mon == 12 && mday > 25) season = OD_AFTER_XMAS;
  else if (mon == 12) season = OD_NONE;                                   // (the two days themselves have their own lines)
  else season = mon <= 2 ? OD_WINTER : (mon <= 5 ? OD_SPRING : (mon <= 8 ? OD_SUMMER : OD_FALL));
}
// A line of its own that fits this moment and has not been said for a week. False: nothing fresh fits, say nothing.
bool ownLine(uint8_t mode, char* out, size_t outN) {
  if (!voiceOn || !ownLinesOn || !everSetUp) return false;     // (not before its owner has been asked, on the setup page)
  bool tap = mode == OWN_TAP;
  unsigned long now = millis();
  if (now - lastTouchAt > 600000UL) return false;        // nobody has touched it for ten minutes: nobody to say it to
  bool guess = false;
  uint8_t today = (uint8_t)(diaryDayOf(diaryTime(guess)) % 250 + 1);
  if (today != ownDayNo) { ownDayNo = today; ownIdleToday = ownTapToday = 0; }
  if (tap ? ownTapToday >= OWN_TAP_A_DAY : ownIdleToday >= OWN_IDLE_A_DAY) return false;
  uint8_t days[3], season;
  ownToday(days, season);
  int slot = dayHour >= 5 && dayHour < 12 ? 0 : (dayHour >= 12 && dayHour < 17 ? 1 : (dayHour >= 17 && dayHour < 21 ? 2 : 3));
  int pick[3] = { -1, -1, -1 }, seen[3] = { 0, 0, 0 }, pickRecent[3] = { -1, -1, -1 };
  int newest = -1;                                        // a remark is about the newest thing that happened, not one before it
  if (mode == OWN_REMARK) for (int r = 0; r < recentN && newest < 0; r++) if (!recent[r].told && now - recent[r].at < 240000UL && ownRemarks(recent[r].kind)) newest = r;
  for (int i = 0; i < OWN_N; i++) {
    const OwnLine& L = OWN[i];
    if ((L.when == OW_TAP) != tap) continue;
    if (mode == OWN_REMARK && L.when != OW_AFTER) continue;
    if (mode == OWN_THE_DAY && L.when != OW_DAY) continue;
    if (ownSaid[i] && (uint8_t)((today + 250 - ownSaid[i]) % 250) < OWN_REST_DAYS) continue;      // said within the week
    int tier = 0, fromRecent = -1;
    switch (L.when) {
      case OW_TIME:  if (L.arg != slot) continue; tier = 1; break;
      case OW_WX:    if (L.arg != (uint8_t)weather) continue; tier = 1; break;      // (the weather on its screen, real or not)
      case OW_PET:   if (L.arg != (uint8_t)petKind) continue; break;
      case OW_PEP:   if (L.arg != pepClass()) continue; break;
      case OW_MOOD:  if (L.arg == 0 ? mood > M_GLUM : mood != M_HAPPY) continue; tier = 1; break;
      case OW_DAY:
        if (L.arg == days[0] || L.arg == days[1] || L.arg == days[2]) tier = 2;
        else if (L.arg == season && season != OD_NONE) {
          if (mode == OWN_THE_DAY && season != OD_DECEMBER && season != OD_AFTER_XMAS) continue;    // (an ordinary season is not a day worth breaking in for)
          tier = 1;
        }
        else continue;
        break;
      case OW_AFTER:
        for (int r = 0; r < recentN; r++) if (recent[r].kind == L.arg && !recent[r].told && now - recent[r].at < 240000UL) { fromRecent = r; break; }
        if (fromRecent < 0 || (mode == OWN_REMARK && fromRecent != newest)) continue;
        tier = 2;
        break;
      default: break;
    }
    if (ownRand((uint32_t)++seen[tier]) == 0) { pick[tier] = i; pickRecent[tier] = fromRecent; }
  }
  int t = pick[2] >= 0 && ownRand(100) < 85 ? 2 : (pick[1] >= 0 && ownRand(100) < 60 ? 1 : 0);
  if (pick[t] < 0) for (t = 2; t >= 0 && pick[t] < 0; t--) { }
  if (t < 0) return false;
  strlcpy(out, OWN[pick[t]].text, outN);
  ownSaid[pick[t]] = today; ownSaidDirty = true;
  if (pickRecent[t] >= 0) recent[pickRecent[t]].told = true;
  if (tap) ownTapToday++; else ownIdleToday++;
  if (!diarySoonAt) diarySoonAt = now + 60000UL;          // (the said-list is saved with the diary)
  return true;
}

// ---------- Hints for the first days, and the menu nub (v0.11.1) ----------
// A new owner is shown one thing at a time: a short label at a quiet moment while they are looking at it. A hint
// is gone for good once the thing has been done, is given at most three times, and never twice within ten
// minutes. While the hold that opens the menu is still new (done fewer than three times), a small nub at the
// bottom of the screen opens the menu with a tap. Key A starts the hints over.
#define HINT_TIMES       3
#define NUB_UNTIL_HOLDS  3
const char* const HINT_TEXT[H_COUNT] = { "Tap me to say hi", "A gentle rub is a pet", "Swipe up to see how I am", "Hold a finger down for more",
                                         "Tap my house to look in", "Flick sideways for the ball", "Tap the sky for the time", "Hold, then Friends, to say hi" };
uint16_t hintDone = 0; uint32_t hintSeen = 0; uint8_t menuHolds = 0;
unsigned long hintNextAt = 0, hintLastAt[H_COUNT];
void hintsLoad() {
  hintDone = prefs.getUShort("hdone", 0); hintSeen = prefs.getULong("hseen", 0); menuHolds = prefs.getUChar("mholds", 0);
  hintNextAt = 0; memset(hintLastAt, 0, sizeof(hintLastAt));
}
void hintDid(uint8_t h) {
  if (!everSetUp || h >= H_COUNT || (hintDone & (1 << h))) return;    // (poking at it before it is set up teaches its owner nothing)
  hintDone |= (uint16_t)(1 << h);
  if (!noSaves) prefs.putUShort("hdone", hintDone);
}
void hintTick(unsigned long now) {
  if (!everSetUp || now < 20000UL || (long)(now - hintNextAt) < 0) return;
  if (ui != UI_WORLD || gameOn || hideState || petAsleep() || petInside || waveT >= 0) return;
  if (now < sayUntil || now < labelUntil || now < grumpyUntil || now < dizzyUntil || now < eatUntil) return;
  unsigned long idle = now - lastTouchAt;
  if (idle < 2500UL || idle > 15000UL) return;           // someone is here, and their finger is off the glass
  for (int h = 0; h < H_COUNT; h++) {
    if ((hintDone & (1 << h)) || (int)((hintSeen >> (h * 3)) & 7) >= HINT_TIMES) continue;
    if (hintLastAt[h] && now - hintLastAt[h] < 600000UL) continue;
    if (h == H_HOUSE && isBedtime()) continue;
    if (h == H_BALL && (ball.on || treat.on)) continue;
    if (h == H_SEND && !(friendsOn() && friendN > 0)) continue;
    showLabelFor(HINT_TEXT[h], 3200);
    hintSeen += (uint32_t)1 << (h * 3);
    if (!noSaves) prefs.putULong("hseen", hintSeen);
    hintLastAt[h] = now;
    hintNextAt = now + 75000UL;
    return;
  }
  hintNextAt = now + 300000UL;                           // nothing to show just now: look again later
}
bool nubShown() { return everSetUp && menuHolds < NUB_UNTIL_HOLDS && ui == UI_WORLD && !gameOn && !hideState; }
void drawNub() {
  if (!nubShown()) return;
  fRR(104, 214, 32, 12, 6, { 30, 34, 60 });                // (clear of the label above it, and of the rim of the case below)
  for (int i = 0; i < 3; i++) fCirc(112 + i * 8, 220, 2, { 250, 246, 236 });
}

// While it is waiting longer and longer between tries (out of reach of its WiFi, up to twenty minutes), some
// things suggest it may be back in reach, and bring the next try forward:
//   someone is using it (a touch, the charger going in, a nap ended by a touch or the button):
//     it looks for its WiFi at once if it has not looked for five minutes, and otherwise five minutes after it last looked;
//   it has been moved but nobody is using it (a nap ended by movement, being set down after being carried):
//     the same, with ten minutes. On a keyring those happen all day, and every look costs twenty seconds of radio.
// Sending something or opening Friends always tries at once.
#define FRIEND_SOON_HERE_MS   300000UL
#define FRIEND_SOON_MOVED_MS  600000UL
unsigned long friendAskAt = 0;             // when something was last sent (so a try already under way does not count as its try)
unsigned long friendTriedAt = 0;           // when it last started looking for its WiFi
bool napTravel = false, napEndMoved = false; unsigned long napMovedAt = 0;   // see "Naps"
void friendTrySoon(unsigned long now, bool someoneIsHere) {
  if (friendFails <= 0 || !friendsOn()) return;
  unsigned long gap = someoneIsHere ? FRIEND_SOON_HERE_MS : FRIEND_SOON_MOVED_MS;
  unsigned long at = (friendTriedAt && now - friendTriedAt < gap) ? friendTriedAt + gap : now;
  if ((long)(friendNextAt - at) > 0) friendNextAt = at;
}

// ---------- Its voice ----------
// ms = 0: it said this on its own, so the bubble stays until dismissed (with a little chime first)
void say(const char* text, unsigned long ms) {
  strlcpy(sayText, text, sizeof(sayText));
  saidAt = millis();
  saySticky = (ms == 0);
  sayUntil = saidAt + (saySticky ? SAY_STICKY_MS : ms);
  if (saySticky) { beep(1047, 50); beep(1568, 90); }
  Serial.printf("Says: %s\n", text);
}
void unsay() { saySticky = false; sayUntil = 0; sayText[0] = 0; }
// Has what it said on its own shrunk to the small "..."? (A line with a time of its own never does: it just ends.)
bool saySmall(unsigned long now) { return saySticky && now < sayUntil && now - saidAt >= SAY_SHRINK_MS; }
// Hum the tune it has waiting (Serial key J does it now). Returns false with nothing to hum.
bool humNow(unsigned long now) {
  if (!humTune[0]) return false;
  char title[24];
  unsigned long ms = playTune(humTune, title, sizeof(title));
  Serial.printf("Hums: %s%s\n", title, soundOn ? "" : " (sound is off, so silently)");
  humTune[0] = 0;
  if (ms) {
    danceUntil = heardUntil = now + ms;
    char line[48]; snprintf(line, sizeof(line), "Hmm hm... %s", title);
    say(line, ms + 1500);
  }
  return true;
}
// A little tune for the dance trick, about three seconds, a different one from last time
void sfxDance() {
  static const uint16_t T[3][12][2] = {
    { {523,170},{659,170},{784,170},{659,170},{698,170},{880,170},{784,340},{659,170},{523,170},{587,170},{659,170},{523,340} },
    { {784,170},{784,170},{659,170},{784,170},{880,340},{784,170},{659,170},{587,170},{659,170},{523,340},{0,0},{0,0} },
    { {392,170},{523,170},{659,170},{523,170},{392,170},{523,170},{659,170},{784,340},{698,170},{659,170},{587,170},{523,340} } };
  static int last = -1;
  int t = (int)random(3);
  if (t == last) t = (t + 1) % 3;
  last = t;
  for (int i = 0; i < 12 && T[t][i][1]; i++) beep(T[t][i][0], T[t][i][1]);
}
// Take the first line from a list of lines
bool popLine(char lines[][46], int& n, char* out, size_t outN) {
  if (n <= 0) return false;
  strlcpy(out, lines[0], outN);
  for (int i = 1; i < n; i++) memcpy(lines[i - 1], lines[i], sizeof(lines[0]));
  n--;
  return true;
}
// Play "title|hz:ms,hz:ms,..." (0 hz = a rest). Returns how long it lasts. The notes only sound with the sound on.
unsigned long playTune(const char* data, char* title, size_t titleN) {
  const char* bar = strchr(data, '|');
  if (!bar) return 0;
  size_t tl = (size_t)(bar - data);
  if (title && titleN) { if (tl >= titleN) tl = titleN - 1; memcpy(title, data, tl); title[tl] = 0; }
  unsigned long total = 0;
  int notes = 0;
  for (const char* p = bar + 1; *p && notes < 20; notes++) {
    int hz = 0, ms = 0;
    if (sscanf(p, "%d:%d", &hz, &ms) != 2 || ms <= 0 || ms > 800 || hz < 0 || hz > 2000) break;
    beep((uint16_t)hz, (uint16_t)ms);
    total += ms;
    const char* c = strchr(p, ',');
    if (!c) break;
    p = c + 1;
  }
  return total;
}
// A little about it and its day, for the relay to write lines that fit: creature, personality, mood, weather,
// time of day, scene, level, season. Nothing about the owner beyond the first name the relay already has.
// (v0.11.20, found in review) What a request says about this toy itself. The pictures of a friend's house, of the
// meeting place and of a friend's creature borrow the world's own variables (which creature, which colors, the
// scene, the level, the best score) for the length of one picture and put them back. The internet task runs at the
// same time on the other core, so a request built at just that moment would tell the relay a friend's values as this
// toy's own. So the main loop takes a copy just before it hands a request over (never in the middle of a picture),
// and the request reads the copy. Called directly from the main loop there is no copy, and the real ones are read.
struct NetSelf { volatile bool fresh; int pet, level, scene; uint8_t pal; uint16_t best; };
NetSelf netSelf = { false, 0, 1, 0, 0, 0 };
void netSelfSnap() { netSelf.pet = petKind; netSelf.pal = petPal; netSelf.level = level; netSelf.scene = scene; netSelf.best = bestScore; netSelf.fresh = true; }
int selfPet() { return netSelf.fresh ? netSelf.pet : petKind; }
int selfPal() { return netSelf.fresh ? (int)netSelf.pal : (int)petPal; }
int selfLevel() { return netSelf.fresh ? netSelf.level : level; }
int selfScene() { return netSelf.fresh ? netSelf.scene : scene; }
int selfBest() { return netSelf.fresh ? (int)netSelf.best : (int)bestScore; }

String talkContext() {
  const char* moodW[4] = { "sad", "glum", "okay", "happy" };
  const char* habits[5] = { "hops", "spins", "looks around", "wiggles", "blows kisses" };
  const char* sceneW[4] = { "desert", "forest", "beach", "city" };
  const char* doing = gameOn ? "playing the hop game" : (petInside ? "inside its house" : (pet.mode == P_DANCE ? "dancing" : "hanging out"));
  int mon = 0, mday = 0, yday = 0, hour = (int)dayHour;
  const char* season = "";
  if (localDate(mon, mday, yday, hour)) season = mon == 12 ? "christmas time" : (mon == 10 ? "halloween time" : (mon <= 2 ? "winter" : (mon <= 5 ? "spring" : (mon <= 8 ? "summer" : "fall"))));
  char c[460];
  int len = snprintf(c, sizeof(c), "pet:%s;pep:%s;fav:%s;mood:%s;wx:%s;hour:%d;scene:%s;lv:%d;doing:%s;season:%s",
                     PET_NAME[selfPet() % PK_COUNT], pepWord(), favWord(), moodW[mood], WX_NAME[weather], hour, sceneW[selfScene() % 4], selfLevel(), doing, season);
  (void)habits;
  if (len < 0 || len >= (int)sizeof(c)) return String(c);
  int days = daysTogether();
  if (days > 0 && len < (int)sizeof(c) - 12) len += snprintf(c + len, sizeof(c) - len, ";day:%d", days);
  // What just happened (the last three hours, newest first), so that its lines can be about its day
  unsigned long now = millis();
  int told = 0;
  for (int i = 0; i < recentN && told < 5; i++) {
    char t[48];
    if (now - recent[i].at > 3UL * 3600000UL || !recentText(recent[i], t, sizeof(t))) continue;
    if (len + (int)strlen(t) + 6 >= (int)sizeof(c)) break;
    len += snprintf(c + len, sizeof(c) - len, "%s%s", told ? "~" : ";ev:", t);
    told++;
  }
  return String(c);
}
// Now and then it says something, or hums, while someone is around to see it
void talkTick(unsigned long now) {
  if (saySticky && now < sayUntil) {               // what it said on its own gives way to a need, or to sleep
    if ((bubbleUntil > now && now - saidAt > 8000) || petAsleep() || petInside) unsay();
  }
  bool free = ui == UI_WORLD && !gameOn && !petAsleep() && !petInside && !hideState && waveT < 0 && now >= sayUntil;
  bool around = now - lastTouchAt < 600000UL || now - lastMotionAt < 600000UL;
  if (!free || !around) return;
  if (talkIdleN && now > nextSayAt) {
    char line[46];
    if (ownRand(2) == 0 && ownLine(OWN_THE_DAY, line, sizeof(line))) say(line, 0);   // a special day: as often as not, one of its own for the day
    else if (popLine(talkIdle, talkIdleN, line, sizeof(line))) say(line, 0);
    nextSayAt = now + random(15, 41) * 60000UL;
    return;
  }
  if (!talkIdleN) {                                        // nothing from the relay: one of its own, if a fresh one fits
    char line[46];
    if (ownSoonAt && (long)(now - ownSoonAt) >= 0) {       // a remark about what just happened: shown for a few seconds
      ownSoonAt = 0;
      if (ownLine(OWN_REMARK, line, sizeof(line))) { say(line, 4500); ownRemarkAt = now ? now : 1; return; }
    }
    if (now > nextSayAt && now > ownTryAt) {
      ownTryAt = now + 60000UL;                            // (it looks at most once a minute)
      if (ownLine(OWN_IDLE, line, sizeof(line))) {
        say(line, 0);
        nextSayAt = now + (20UL + ownRand(31)) * 60000UL;
        return;
      }
    }
  }
  if (soundOn && humTune[0] && now > nextHumAt && !isBedtime()) {
    humNow(now);
    nextHumAt = now + random(45, 121) * 60000UL;
  }
}
// Its speech bubble, above its head
void drawSay(unsigned long now) {
  if (now >= sayUntil || !sayText[0] || ui != UI_WORLD || petInside || hideState || gameOn) return;
  if (saySmall(now)) {                                  // 45 seconds on: three dots above its head, and the line is a tap away
    const int w = 30, h = 16;
    float head = petTopY();
    float cx = clampf(pet.x, 26 + w / 2.0f, 214 - w / 2.0f);
    float top = fmaxf(head - 10 - h, 30);
    Col paper = { 250, 250, 252 };
    fTri(cx - 4, top + h - 1, cx + 4, top + h - 1, clampf(pet.x, cx - 6, cx + 6), fminf(head - 2, top + h + 8), paper);
    fRR(cx - w / 2.0f, top, w, h, 7, paper);
    for (int i = -1; i <= 1; i++) fCirc(cx + i * 7, top + h / 2.0f, 2, C_INK);
    // It is small to look at but not to tap: 44 pixels each way (the floor for anything tapped), reaching up
    // and away from its head rather than down over it
    sayBox[0] = ri(cx) - TARGET_MIN / 2; sayBox[2] = sayBox[0] + TARGET_MIN - 1;
    sayBox[3] = ri(top) + h + 8; sayBox[1] = sayBox[3] - TARGET_MIN + 1;
    return;
  }
  char l1[48], l2[48] = "";
  strlcpy(l1, sayText, sizeof(l1));
  canvas.setFont(&fonts::Font2);
  if (canvas.textWidth(l1) > 150) {                     // two lines, split at the space nearest the middle
    int n = (int)strlen(l1), best = -1;
    for (int i = 0; i < n; i++) if (l1[i] == ' ' && (best < 0 || abs(i - n / 2) < abs(best - n / 2))) best = i;
    if (best > 0) { strlcpy(l2, l1 + best + 1, sizeof(l2)); l1[best] = 0; }
  }
  int w = canvas.textWidth(l1), w2 = l2[0] ? canvas.textWidth(l2) : 0;
  if (w2 > w) w = w2;
  if (w > 172) { canvas.setFont(&fonts::Font0); w = canvas.textWidth(l1); if (l2[0] && canvas.textWidth(l2) > w) w = canvas.textWidth(l2); }
  int lh = canvas.fontHeight(), h = lh * (l2[0] ? 2 : 1) + 8;
  w += 14;
  float head = petTopY();
  float cx = clampf(pet.x, 26 + w / 2.0f, 214 - w / 2.0f);
  float top = fmaxf(head - 10 - h, 30);
  Col paper = { 250, 250, 252 };
  fTri(clampf(pet.x - 5, cx - w / 2 + 8, cx + w / 2 - 14), top + h - 1, clampf(pet.x + 5, cx - w / 2 + 14, cx + w / 2 - 8), top + h - 1, pet.x, fminf(head - 2, top + h + 8), paper);
  fRR(cx - w / 2.0f, top, w, h, 8, paper);
  sayBox[0] = ri(cx - w / 2.0f) - 6; sayBox[1] = ri(top) - 6; sayBox[2] = ri(cx + w / 2.0f) + 6; sayBox[3] = ri(top + h) + 10;
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(c565(C_INK));
  canvas.drawString(l1, ri(cx), ri(top + 4 + lh / 2.0f));
  if (l2[0]) canvas.drawString(l2, ri(cx), ri(top + 4 + lh * 1.5f));
}
void sfxSong() { beep(523, 120); beep(659, 120); beep(784, 120); beep(659, 120); beep(880, 240); }

// ---- VISITS, part A (data): begin ----
// (v0.11.20) A visit, as the toy keeps and sends it. Nothing here draws a friend's room: that is part B.
//  - The house card. Each sync tells the relay this unit's scene, hat and best hop score (friendSync), and the
//    relay's answer carries a "c" line for each friend that has told it the same. A friend with a card can be
//    visited; one without is on an older version, where a visit would show as a wave, so none is offered.
//  - Going: queueVisit() is called once when the visitor leaves the friend's house. It is a message like any
//    other, of kind MK_VISIT, or MK_VISIT_GIFT + the thing that was left.
//  - One coming in: it flies in on the paper plane like any message, with a little house on it. When it lands
//    the visitor is standing beside the house for eight seconds, there is a knock, the label says who, and the
//    thing it left does what that thing always does.
//  - The mail keeps a "Visit" row with the same little house, and the diary counts visits each way.
void drawFriendCreature(const Friend& f, float cx, float gy, float s);   // (with the Friends screens, further down)
#define VISITOR_MS 8000UL
Friend visitor;                            // who is standing beside the house (a copy: the roster can change while it is there)
unsigned long visitorUntil = 0;            // 0: nobody is

// What a kind is called on a card of mail. A kind this version does not know is a wave, as it always was.
const char* msgLabel(int kind) { return isVisit(kind) ? "Visit" : MSG_LABEL[kind >= 0 && kind < MK_COUNT ? kind : (int)MK_WAVE]; }
// The picture for a visit: a little house with a door (the same size as the other pictures in drawMsgIcon)
void drawVisitIcon(float x, float y) {
  fRect(x + 3, y - 6, 2, 4, { 150, 84, 70 });                             // the chimney
  fTri(x - 7, y, x + 7, y, x, y - 7, { 214, 96, 80 });                    // the roof
  fRect(x - 5, y, 10, 6, { 250, 232, 190 });                              // the wall
  fRect(x - 1, y + 2, 3, 4, { 126, 86, 60 });                             // the door
}

// A whole number from a line of the relay's answer, moving p past it. False: there is none there. (Not sscanf:
// a number too long to hold must come out as a very large one, to be cut down to size, and never as a surprise.)
static bool relayInt(const char*& p, long& v) {
  while (*p == ' ') p++;
  char* end = nullptr;
  v = strtol(p, &end, 10);
  if (end == p) return false;
  p = end;
  return true;
}
// "c <id> <scene> <level> <hat> <best>": the house card of a friend already in the list. Everything is cut down
// to what this version can draw, so a card from a newer version is still a house it can show. A line that is
// short, has letters where a number should be, or names nobody in the list changes nothing.
// (v0.11.22) A sixth number, if there is one, says whether that friend plays tic-tac-toe (0 to 15; 1 or more: it
// does). No sixth number, or something there that is not a number, is 0, and the card is read as it always was.
bool cardLine(const char* l, Friend* list, int n) {
  if (l[0] != 'c' || l[1] != ' ') return false;
  const char* p = l + 2;
  while (*p == ' ') p++;
  char id[8]; size_t len = strcspn(p, " ");
  if (!len || len >= sizeof(id)) return false;
  memcpy(id, p, len); id[len] = 0;
  p += len;
  long v[4];
  for (int i = 0; i < 4; i++) if (!relayInt(p, v[i]) || (*p && *p != ' ' && *p != '\r')) return false;
  long games = 0;
  if (!relayInt(p, games) || (*p && *p != ' ' && *p != '\r')) games = 0;
  for (int i = 0; i < n; i++) {
    if (strcmp(list[i].id, id) != 0) continue;
    Friend& f = list[i];
    f.scene = (uint8_t)(v[0] >= 0 && v[0] < (long)SC_COUNT ? v[0] : (long)SC_DESERT);   // a scene it has no art for: the first one
    f.lv = (uint8_t)(v[1] < 1 ? 1 : (v[1] > 20 ? 20 : v[1]));
    f.hat = (uint8_t)(v[2] >= 0 && v[2] < (long)HAT_END ? v[2] : (long)HAT_NONE);       // a hat it has no art for: none
    f.best = (uint16_t)(v[3] < 0 ? 0 : (v[3] > 9999 ? 9999 : v[3]));
    f.card = 1;
    f.games = (uint8_t)(games < 0 ? 0 : (games > 15 ? 15 : games));
    return true;
  }
  return false;
}
// "p <count>": how many friends are in the meeting place right now. False: not such a line, and here is untouched.
bool hereLine(const char* l, int& here) {
  if (l[0] != 'p' || l[1] != ' ') return false;
  const char* p = l + 2;
  long v = 0;
  if (!relayInt(p, v) || (*p && *p != ' ' && *p != '\r')) return false;
  here = (int)(v < 0 ? 0 : (v > MAX_FRIENDS ? MAX_FRIENDS : v));
  return true;
}
// What this unit says of itself for its own card, added to every sync
String cardFields() {
  return String("&sc=") + String(selfScene() % SC_COUNT) + "&ht=" + String(hatNow()) + "&bs=" + String(selfBest() > 9999 ? 9999 : selfBest());
}

// Leaving a friend's house: the visit goes to that friend as one message. gift: the thing left (a MsgKind), or -1.
// Nothing goes to a friend without a card: its version would show it as a wave.
bool queueVisit(int gift, unsigned long now) {
  if (!friendN || friendSel < 0 || friendSel >= friendN || !friends[friendSel].card) return false;
  int kind = visitKind(gift);
  if (!outboxPut(kind, now)) return false;
  happened(EV_VISIT_OUT, visitGift(kind), friends[friendSel].id); hintDid(H_SEND);
  friendNoteSet("Sending...", 20000);
  sfxPoint();
  playXp(PLAY_OTHER, 0.5f);                              // as for anything sent
  return true;
}

// What a thing does when it gets here: its picture, its sound, and what it does for the creature's needs. Shared by
// a message arriving and by what a visitor leaves. True: it was a song that came with a tune of its own, which has
// been played, and title is that tune's name.
bool msgEffect(int kind, const char* tune, char* title, size_t titleN, unsigned long now) {
  bool written = false;
  if (titleN) title[0] = 0;
  switch (kind) {                                        // the needs first, so a level-up label cannot hide who it is from
    case MK_HEART:
      gainNeed(needLove, 3.0f);
      for (int i = 0; i < 6; i++) spawnFx(FX_HEART, pet.x + random(-12, 13), petTopY(), random(-12, 13), -34, 1.2f, { 236, 64, 100 });
      sfxCatch();
      break;
    case MK_FART:                                        // a green cloud, and a face
      gainNeed(needFun, 2.0f);
      for (int i = 0; i < 9; i++) spawnFx(FX_STINK, pet.x - pet.dir * random(4, 20), petMidY() + random(-6, 10), random(-10, 11), -random(3, 10), 2.2f + random(0, 80) / 100.0f, { 140, 200, 80 });
      grumpyUntil = now + 2500;
      pet.dir = -pet.dir;
      sfxFart();
      break;
    case MK_FLOWERS:
      gainNeed(needLove, 4.0f);
      flowersUntil = now + 30000;
      burst(FX_HEART, pet.x, petTopY(), 3, { 255, 150, 190 });
      sfxCatch();
      break;
    case MK_BALL:                                        // dropped in from the side: fetch
      throwBall(pet.x < 120 ? 196 : 44, 60, pet.x < 120 ? -70 : 70, -20, now);
      sfxCatch();
      break;
    case MK_SNACK:
      dropTreat(false, now);
      sfxCatch();
      break;
    case MK_SONG: {
      gainNeed(needFun, 2.0f);
      unsigned long ms = tune && tune[0] ? playTune(tune, title, titleN) : 0;
      if (!ms) { sfxSong(); ms = 6000; }
      else written = true;
      danceUntil = heardUntil = now + (ms > 3000 ? ms : 3000);
      break;
    }
    default:
      gainNeed(needLove, 2.0f);
      burst(FX_STAR, pet.x, petTopY(), 6, { 255, 226, 110 });
      sfxCatch();
      break;
  }
  return written;
}

float visitorX() { return houseX() - 46; }               // beside the house, on the side the creature walks about on
void sfxKnock() { beep(175, 45); beep(0, 110); beep(175, 45); }
// It comes and it goes in a puff, if the world is what is on the glass (a puff must not turn up in the house or the hop game)
void visitorPuff() {
  if (ui == UI_WORLD && !gameOn) spawnFx(FX_PUFF, visitorX(), groundY(visitorX()) - 16, 0, -10, 0.5f, C_WHITE);
}
// Is the creature out in the world, free to mind its visitor?
bool visitorSeen() { return ui == UI_WORLD && !gameOn && !hideState && !petInside && !petAsleep(); }
// Its eight seconds are up, or another visitor takes its place: it goes
void visitorLeave() {
  if (!visitorUntil) return;
  visitorUntil = 0;
  visitorPuff();
}
// Every loop (from waveTick). While a visitor is there the creature, whenever it is standing still, looks at it
// (after a fart it sulks with its back turned first, as it does to any fart).
void visitorTick(unsigned long now) {
  if (!visitorUntil) return;
  if (now >= visitorUntil) { visitorLeave(); return; }
  if (visitorSeen() && pet.mode == P_IDLE && now >= grumpyUntil) pet.dir = visitorX() >= pet.x ? 1 : -1;
}
// The visitor, standing beside the house. Called from the world's drawing, just before the creature itself is
// drawn, so the creature walks in front of it. It only paints: when it comes and goes is kept by waveTick().
void drawVisitor(unsigned long now) {
  if (!visitorUntil || now >= visitorUntil || gameOn) return;          // (the hop game has the ground to itself)
  float x = visitorX(), gy = groundY(x);
  groundShadow(x, (visitor.pet % PK_COUNT == PK_SQUATCH ? 11.0f : 13.0f) * PET_SCALE, 3.0f);
  drawFriendCreature(visitor, x, gy, PET_SCALE);
}
// waveNow is a visit (see waveArrive): who it was turns up beside the house, there is a knock, the label says who
// came, and the thing it left does what that thing does when it comes as a message of its own. It is one moment
// in the diary and one lot of XP, whatever was left; played again from the envelope it is neither.
void visitArrive(unsigned long now) {
  char who[28], msg[64], title[24];
  friendLabel(waveNow.who, who, sizeof(who));
  int gift = visitGift(waveNow.kind);
  if (!waveNow.again) happened(EV_VISIT_IN, gift, waveNow.who);
  snprintf(msg, sizeof(msg), "%s came to visit!", who);
  visitorLeave();                                        // (one already standing there makes way)
  for (int i = 0; i < friendN; i++) {                    // someone no longer in the group still came: there is just nobody to draw
    if (strcmp(friends[i].id, waveNow.who) != 0) continue;
    visitor = friends[i];
    visitorUntil = now + VISITOR_MS;
    visitorPuff();
    // The visitor looks out over the ground the creature walks about on. If the creature is standing on that
    // spot, or between it and the house, it walks round to the open side (as it walks to a tapped spot), so the
    // two end up face to face and neither hides the other.
    if (visitorSeen() && pet.x > visitorX() - 40) { gotoX = visitorX() - 46; gotoUntil = now + 5000; }
    break;
  }
  sfxKnock();
  if (gift >= 0) msgEffect(gift, "", title, sizeof(title), now);       // (a song left on a visit has no tune written for it: it plays its own)
  else gainNeed(needLove, 2.0f);                         // nothing left: the company is the present
  if (!waveNow.again) playXp(PLAY_OTHER, 1.0f);
  showLabelFor(msg, 4000);
  if (gift != MK_FART) startHop(12);
  if (waveNow.react[0]) say(waveNow.react, 5500);
}
// ---- VISITS, part A (data): end ----

// Something that came in, arriving on screen once the paper plane lands
void waveArrive(unsigned long now) {
  if (isVisit(waveNow.kind)) { visitArrive(now); return; }   // (v0.11.20) a visit is not shown as a wave: the visitor turns up
  char who[28], msg[64], title[24];
  friendLabel(waveNow.who, who, sizeof(who));
  int kind = waveNow.kind < MK_COUNT ? (int)waveNow.kind : (int)MK_WAVE;   // a kind from a newer version shows as a wave
  if (!waveNow.again) happened(EV_MSG_IN, kind, waveNow.who);   // (shown again from the envelope: it is not news twice)
  snprintf(msg, sizeof(msg), "%s %s", who, MSG_GOT[kind]);
  if (msgEffect(kind, waveNow.tune, title, sizeof(title), now)) snprintf(msg, sizeof(msg), "%s: \"%s\"", who, title);   // a song with a tune of its own: its name
  if (!waveNow.again) playXp(PLAY_OTHER, 1.0f);
  showLabelFor(msg, 4000);
  if (kind != MK_FART) startHop(12);
  if (waveNow.react[0]) say(waveNow.react, 5500);       // and what it thinks of it
}
void waveTick(float dt, unsigned long now) {
  visitorTick(now);                                      // (v0.11.20) a visitor beside the house: its eight seconds, and the creature minding it
  if (waveT >= 0) {
    waveT += dt / 1.6f;
    if (waveT >= 1) { waveT = -1; waveArrive(now); }
    return;
  }
  if (!inboxN || now < nextWaveShowAt || ui != UI_WORLD || gameOn || hideState || petInside || petAsleep() || hopT >= 0) return;
  if (ball.on || treat.on || now < eatUntil) return;     // let a ball or a snack already on the way finish first
  waveNow = inbox[0];
  for (int i = 1; i < inboxN; i++) inbox[i - 1] = inbox[i];
  inboxN--;
  waveT = 0;
  nextWaveShowAt = now + 7000;
}

// The little picture for each kind (ledger, Send grid, and riding on the paper plane)
void drawMsgIcon(int kind, float x, float y) {
  if (isVisit(kind)) { drawVisitIcon(x, y); return; }    // (v0.11.20) any visit, whatever it left: a little house
  switch (kind) {
    case MK_WAVE: {                                      // a waving hand
      Col skin = { 255, 206, 150 };
      fRR(x - 4, y - 1, 8, 7, 3, skin);
      for (int i = 0; i < 4; i++) fRR(x - 4 + i * 2.2f, y - 6 + (i == 0 || i == 3 ? 1 : 0), 2, 6, 1, skin);
      fRR(x + 3, y, 3, 2, 1, skin);
      ln(x - 7, y - 5, x - 6, y - 2, { 120, 120, 140 }); ln(x + 7, y - 6, x + 6, y - 3, { 120, 120, 140 });
      break;
    }
    case MK_HEART: drawHeart(x, y - 1, 4, { 236, 64, 100 }); break;
    case MK_FART:
      fCirc(x - 3, y + 1, 3.5f, { 150, 206, 90 }); fCirc(x + 2, y - 2, 4, { 130, 190, 80 }); fCirc(x + 4, y + 2, 3, { 160, 214, 100 });
      dot(x - 6, y - 5, { 110, 160, 70 }); dot(x + 7, y - 6, { 110, 160, 70 });
      break;
    case MK_FLOWERS:
      ln(x, y + 6, x - 3, y - 1, { 70, 150, 84 }); ln(x, y + 6, x, y - 2, { 70, 150, 84 }); ln(x, y + 6, x + 3, y - 1, { 70, 150, 84 });
      fCirc(x - 3, y - 2, 2.2f, { 255, 120, 170 }); fCirc(x + 3, y - 2, 2.2f, { 180, 130, 255 }); fCirc(x, y - 4, 2.2f, { 255, 214, 96 });
      break;
    case MK_BALL:
      fCirc(x, y, 5, { 240, 70, 70 }); ln(x - 5, y, x + 5, y, C_WHITE);
      break;
    case MK_SNACK: drawCookie(x, y, 5); break;
    case MK_SONG: drawNote(x - 3, y + 3, { 96, 140, 240 }); drawNote(x + 3, y + 1, { 96, 140, 240 }); break;
    default: drawStar(x, y, 4, { 255, 214, 96 }); break;
  }
}
void drawBouquet(float x, float y) {                     // held in front of it while flowersUntil lasts
  Col stem = { 70, 150, 84 };
  lnThick(x, y + 9, x - 5, y - 2, stem); lnThick(x, y + 9, x, y - 4, stem); lnThick(x, y + 9, x + 5, y - 2, stem);
  fCirc(x - 5, y - 3, 3.2f, { 255, 120, 170 }); fCirc(x + 5, y - 3, 3.2f, { 180, 130, 255 }); fCirc(x, y - 6, 3.2f, { 255, 214, 96 });
  dot(x - 5, y - 3, C_WHITE); dot(x + 5, y - 3, C_WHITE); dot(x, y - 6, { 230, 120, 60 });
  fTri(x - 4, y + 3, x + 4, y + 3, x, y + 10, { 250, 246, 236 });  // paper wrap
}
void drawWavePlane() {
  if (waveT < 0 || ui != UI_WORLD) return;
  float x = lerpf(-12, pet.x - 10, waveT), y = lerpf(36, petTopY() - 6, waveT) - 26 * sinf(waveT * PI);
  Col paper = { 250, 250, 252 }, fold = { 196, 204, 222 };
  fTri(x - 13, y - 5, x + 13, y, x - 13, y + 6, paper);              // a paper plane, nose first
  fTri(x - 13, y + 2, x + 13, y, x - 5, y + 10, fold);
  // What rides on it: a visit's little house (v0.11.20), a thing's own picture, and nothing for a wave or a kind this version does not know
  int rides = isVisit(waveNow.kind) || waveNow.kind < MK_COUNT ? (int)waveNow.kind : (int)MK_WAVE;
  if (rides != MK_WAVE) drawMsgIcon(rides, x - 21, y + 2);
  for (int i = 1; i <= 4; i++) fRect(x - 16 - i * 6, y + 2 + sinf(waveT * 9 + i) * 2, 2, 2, blend(skyAt(y), C_WHITE, 0.6f));
}
// The envelope in the corner while something is unread. Tap it to open that thread.
#define BADGE_X 186
#define BADGE_Y 52
void drawBadge() {
  int n = unreadCount(nullptr);
  if (!n || ui != UI_WORLD || gameOn) return;
  float bob = sinf(nowS * 3) * 1.2f, y = BADGE_Y + bob;
  fRR(BADGE_X - 11, y - 7, 22, 15, 3, { 250, 246, 236 });
  ln(BADGE_X - 10, y - 6, BADGE_X, y + 1, { 150, 150, 170 }); ln(BADGE_X + 10, y - 6, BADGE_X, y + 1, { 150, 150, 170 });
  fCirc(BADGE_X + 10, y - 7, 6, { 232, 70, 80 });
  char num[12]; snprintf(num, sizeof(num), "%d", n > 9 ? 9 : n);
  canvas.setFont(&fonts::Font0); canvas.setTextDatum(middle_center); canvas.setTextColor(TFT_WHITE);
  canvas.drawString(num, BADGE_X + 10, ri(y - 7));
}
void openThread(unsigned long now) {
  ui = UI_THREAD; uiUntil = now + 60000; threadScroll = 0;
  if (friendN) markRead(friends[friendSel].id);
}
// The badge was tapped. Whatever is unread and has already played (to nobody, most likely) plays again: the plane,
// then the thing itself (v0.11.4; it used to open the thread, which showed a line in a list and no more). Ones still
// waiting their turn just play. All of it then counts as read; the thread is under Menu > Friends as ever.
// If the creature is indoors or asleep there is nobody to play it to, so the thread opens as before.
bool badgeTap(float x, float y, unsigned long now) {
  if (!unreadCount(nullptr) || hypotf(x - BADGE_X, y - BADGE_Y) > 16) return false;
  if (petInside || petAsleep()) {
    for (int i = 0; i < msgLogN; i++) {
      if (!(msgLog[i].flags & MSG_UNREAD)) continue;
      for (int j = 0; j < friendN; j++) if (strcmp(friends[j].id, msgLog[i].who) == 0) { friendSel = j; openThread(now); return true; }
      msgLog[i].flags &= ~MSG_UNREAD;                     // from someone no longer in the group
    }
    msgSave();
    ui = UI_FRIENDS; uiUntil = now + 60000;
    return true;
  }
  bool waiting[MAX_INBOX] = { false };                   // inbox entries already matched to an unread line
  int first = 0, unread = unreadCount(nullptr);
  int room = MAX_INBOX - inboxN;
  for (int i = 0; i < msgLogN; i++) {
    if (!(msgLog[i].flags & MSG_UNREAD)) continue;
    msgLog[i].flags &= ~MSG_UNREAD;
    bool queued = false;                                 // still on its way to the screen: it will play by itself
    for (int j = 0; j < inboxN && !queued; j++)
      if (!waiting[j] && !inbox[j].again && inbox[j].kind == msgLog[i].kind && strcmp(inbox[j].who, msgLog[i].who) == 0) { waiting[j] = true; queued = true; }
    if (queued) continue;
    if (first++ < unread - room && unread > room) continue;   // more than fit: the newest ones play
    if (inboxN >= MAX_INBOX) continue;
    WaveMsg& w = inbox[inboxN++];
    memset(&w, 0, sizeof(w));
    strlcpy(w.who, msgLog[i].who, sizeof(w.who));
    w.kind = msgLog[i].kind; w.again = true;
  }
  msgSave();
  nextWaveShowAt = now;                                  // the first one flies in now
  sfxPoint();
  return true;
}

void drawFriendCreature(const Friend& f, float cx, float gy, float s) {
  float keepDay = dayAmt; Weather keepWx = weather; int keepKind = petKind; uint8_t keepPal = petPal;
  dayAmt = 1; weather = W_CLEAR; petKind = f.pet % PK_COUNT; petPal = f.pal % PAL_COUNT;
  Pose P;
  P.cx = cx; P.gy = gy; P.d = -1; P.sy = 1; P.t = nowS; P.ph = nowS * 10; P.bob = sinf(nowS * 2) * 1.2f; P.f1 = 0; P.f2 = 0;
  P.walking = false; P.sleep = false; P.dance = false; P.blink = millis() < blinkUntil;
  scaleOn(cx, gy, s);
  drawCreature(P);
  scaleOff();
  dayAmt = keepDay; weather = keepWx; petKind = keepKind; petPal = keepPal;
}

// ---------- Friends (v0.11.11: a mailbox, by the round-screen rules) ----------
// Three screens: a friend's page (their creature, their name, Mail and Send), the mail with that friend (large
// cards, newest at the bottom), and the things to send. friendsLayout(screen) lists what can be tapped on the
// one asked for; each screen draws that list and its taps are matched against it.
enum FriendsItem { FR_PREV = 1, FR_NEXT, FR_MAIL, FR_SEND, FR_OK, FR_BACK, FR_HOUSE, FR_MEET, FR_TTT, FR_KIND = 10 };   // FR_KIND + 0..MK_COUNT-1: the things to send
#define THREAD_ROWS 3
#define MAIL_CARD_H 32                                   // a card of mail, and the step from one to the next
#define MAIL_CARD_STEP 35
#define MAIL_CARD_Y0 61
void sendCell(int i, int& x, int& y) {                  // the top left corner of a thing to send: 3, 3, then 1 beside Back
  int row = i / 3, col = i % 3;
  x = row < 2 ? 48 + col * 50 : 73; y = 58 + row * 48;
}
// (v0.11.20) A friend's page has two more buttons, pictures both, one each side of the friend's creature: its house
// (only when that friend has sent its house card) and the meeting place. A fingertip's square each, as far out as
// 90% of the radius lets a square of that size go at that height. They, and the visit itself, are further down.
bool visitOffered(const Friend& f);
bool meetOffered();
void drawHouseButton(const Target& t);
void drawMeetButton(const Target& t);
bool visitLeaving();                                    // the things to send are open at a friend's house, to leave one there
int visitFriend();
void visitLeave(int kind, unsigned long now);
// (v0.11.22) And a third picture button for a friend who can play tic-tac-toe: a little board. The top of the page
// is full (two fingertips and the creature are all that 90% of the radius holds at that height), so it goes in the
// bottom row, left of OK, which gives up a little of its width and moves up two rows to make the room. With no such
// friend the page is laid out exactly as before. The button and the board are further down, with the game.
bool tttButtonShown();
void drawTttButton(const Target& t);
void friendsLayout(int screen) {                        // screen: UI_FRIENDS, UI_THREAD or UI_SEND
  targetsClear();
  if (screen == UI_FRIENDS) {
    bool some = relayUrl[0] && friendN;
    if (some && friendN > 1) { targetAdd(FR_PREV, 20, 80, 44, 44); targetAdd(FR_NEXT, 176, 80, 44, 44); }
    if (some) { targetAdd(FR_MAIL, 28, 128, 88, 44); targetAdd(FR_SEND, 124, 128, 88, 44); }
    if (some && visitOffered(friends[friendSel % friendN])) targetAdd(FR_HOUSE, 52, 36, 44, 44);
    if (some && meetOffered()) targetAdd(FR_MEET, 144, 36, 44, 44);
    if (some && tttButtonShown()) { targetAdd(FR_TTT, 74, 174, 44, 44); targetAdd(FR_OK, 122, 174, 44, 44); }   // the widest pair that fits that low
    else targetAdd(FR_OK, 90, 176, 60, 44);
  } else if (screen == UI_THREAD) {
    targetAdd(FR_BACK, 66, 170, 44, 44);
    targetAdd(FR_SEND, 114, 170, 60, 44);
  } else if (screen == UI_SEND) {
    for (int i = 0; i < MK_COUNT; i++) { int x, y; sendCell(i, x, y); targetAdd(FR_KIND + i, x, y, 44, 44); }
    targetAdd(FR_BACK, 123, 154, 44, 44);
  }
}
const Target* friendsTarget(int id) { for (int i = 0; i < targetN; i++) if (targets[i].id == id) return &targets[i]; return nullptr; }

// The top line of a Friends screen: its title, or, while there is something to say ("Sent!"), that instead.
// The title is shown whole and bold if that fits in the room there is; if not, the mail shows the short form
// bold (who it is matters most there), the other screens the whole of it in the thinner letters.
void friendsTopLine(unsigned long now, const char* title, const char* shorter, int y, int room, bool shortFirst, Col c, Col noteC) {
  if (now < friendNoteUntil) { canvas.setFont(&fonts::Font2); textAt(friendNote, 120, y, noteC); return; }
  static const uint8_t ORDER[2][4] = { { 0, 2, 1, 3 }, { 0, 1, 2, 3 } };   // 0 bold title, 1 bold short, 2 thin title, 3 thin short
  for (int k = 0; k < 4; k++) {
    int tryN = ORDER[shortFirst ? 1 : 0][k];
    const char* t = tryN % 2 ? shorter : title;
    if (tryN < 2) canvas.setFont(&fonts::FreeSansBold9pt7b); else canvas.setFont(&fonts::Font2);
    if (canvas.textWidth(t) <= room) { textAt(t, 120, y, c); return; }
  }
  canvas.setFont(&fonts::Font0); textAt(shorter, 120, y, c);
}
void drawBackPill(const Target& t) {                    // the way back: a grey pill with an arrow head
  fRR(t.x, t.y, t.w, t.h, 16, C_DUSK);
  float cx = t.x + t.w / 2.0f - 1, cy = t.y + t.h / 2.0f;
  fTri(cx - 7, cy, cx + 5, cy - 10, cx + 5, cy + 10, C_INK);
  fTri(cx - 2, cy, cx + 10, cy - 10, cx + 10, cy + 10, C_DUSK);
}
void drawPaperPlane(float px, float py) {
  fTri(px - 10, py - 6, px + 11, py, px - 10, py + 6, C_WHITE);
  fTri(px - 10, py + 1, px + 11, py, px - 4, py + 9, { 196, 204, 222 });
}

void drawFriends(unsigned long now) {
  cardSheet({ 30, 34, 60 });
  friendsLayout(UI_FRIENDS);
  if (!relayUrl[0] || !friendN) {
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    textAt("Friends", 120, 70, C_HONEY);
    canvas.setFont(&fonts::Font2);
    if (!relayUrl[0]) textAt("Coming soon!", 120, 110, C_WHITE);
    else if (!haveWifi) { textAt("Friends need WiFi.", 120, 104, C_WHITE); textAt("Set it up first.", 120, 124, C_WHITE); }
    else { textAt("No friends here yet.", 120, 104, C_WHITE); textAt("They show up once", 120, 124, C_WHITE); textAt("they are online.", 120, 142, C_WHITE); }
  } else {
    const Friend& f = friends[friendSel % friendN];
    const Target* hs = friendsTarget(FR_HOUSE); const Target* mt = friendsTarget(FR_MEET);
    fEll(120, 75, hs || mt ? 23 : 40, 6, C_STAGE);                    // their creature, on a little stage (a narrower one, and
    drawFriendCreature(f, 120, 74, hs || mt ? 1.1f : 1.3f);           // the creature a little smaller, between the two buttons)
    if (hs) drawHouseButton(*hs);                                     // to its house, and to the meeting place (v0.11.20)
    if (mt) drawMeetButton(*mt);
    char who[28], name[17];
    friendLabel(f.id, who, sizeof(who));
    friendShort(f.id, name, sizeof(name));
    fRR(24, 84, 192, 36, 14, C_CREAM);                                 // their name, with the way to the next friend at each end
    if (friendN > 1) {
      fTri(34, 102, 46, 94, 46, 110, C_INK); fTri(206, 102, 194, 94, 194, 110, C_INK);
      for (int i = 0; i < friendN; i++)                                // a dot on the arrow towards anyone else with something unread
        if (i != friendSel && unreadCount(friends[i].id)) fCirc(i < friendSel ? 33 : 207, 92, 4, C_ALERT);
    }
    friendsTopLine(now, who, name, 102, friendN > 1 ? 136 : 170, false, C_INK, { 40, 130, 80 });   // (on cream the note is dark green)
    const Target* m = friendsTarget(FR_MAIL); const Target* sd = friendsTarget(FR_SEND);
    fRR(m->x, m->y, m->w, m->h, 14, C_CREAM);
    { float ix = m->x + 22, iy = m->y + 22;                            // a letter sealed with a heart, as on the menu's tile
      fRR(ix - 14, iy - 12, 28, 24, 7, C_BERRY);
      fRR(ix - 10, iy - 7, 20, 14, 2, C_CREAM);
      fTri(ix - 10, iy - 6, ix + 10, iy - 6, ix, iy + 2, { 224, 216, 198 });
      drawHeart(ix, iy + 1, 2.0f, C_BERRY); }
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    textAt("Mail", m->x + 58, m->y + 22, C_INK);
    int n = unreadCount(f.id);
    if (n) {                                                           // unread from this friend: a count on the corner
      fCirc(m->x + m->w - 5, m->y + 5, 9, C_ALERT);
      char num[8]; snprintf(num, sizeof(num), n > 9 ? "9+" : "%d", n);
      canvas.setFont(&fonts::Font0); canvas.setTextDatum(middle_center); canvas.setTextColor(TFT_WHITE);
      canvas.drawString(num, m->x + m->w - 5, m->y + 5 + slideY);
    }
    fRR(sd->x, sd->y, sd->w, sd->h, 14, C_MINT);
    drawPaperPlane(sd->x + 21, sd->y + 22);
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    textAt("Send", sd->x + 59, sd->y + 22, C_INK);
  }
  const Target* ok = friendsTarget(FR_OK);
  fRR(ok->x, ok->y, ok->w, ok->h, 16, C_DUSK);
  canvas.setFont(&fonts::FreeSansBold9pt7b);
  textAt("OK", ok->x + ok->w / 2, ok->y + ok->h / 2, C_INK);
  const Target* tt = friendsTarget(FR_TTT);                            // to the game board with this friend (v0.11.22)
  if (tt) drawTttButton(*tt);
}

void friendsTap(float x, float y, unsigned long now) {
  uiUntil = now + 60000;
  friendsLayout(UI_FRIENDS);
  switch (targetAt(x, y)) {
    case FR_OK: ui = UI_WORLD; break;
    case FR_PREV: friendSel = (friendSel - 1 + friendN) % friendN; break;
    case FR_NEXT: friendSel = (friendSel + 1) % friendN; break;
    case FR_MAIL: openThread(now); break;
    case FR_SEND: ui = UI_SEND; uiUntil = now + 60000; break;
    case FR_HOUSE: enterVisit(now); break;
    case FR_MEET: enterMeet(now); break;
    case FR_TTT: enterTtt(now); break;
    default: break;
  }
}

// ---------- The mail with one friend: large cards, newest at the bottom ----------
void ageText(uint32_t when, char* out, size_t n) {
  uint32_t e = epochNow();
  if (!when || !e) { snprintf(out, n, " "); return; }
  long s = e > when ? (long)(e - when) : 0;
  if (s < 60) snprintf(out, n, "now");
  else if (s < 3600) snprintf(out, n, "%ldm", s / 60);
  else if (s < 86400) snprintf(out, n, "%ldh", s / 3600);
  else snprintf(out, n, "%ldd", s / 86400);
}
int threadCount(const char* who) {
  int n = 0;
  for (int i = 0; i < msgLogN; i++) if (strcmp(msgLog[i].who, who) == 0) n++;
  return n;
}
void drawThread(unsigned long now) {
  cardSheet({ 30, 34, 60 });
  if (!friendN) { if (ui == UI_THREAD) ui = UI_FRIENDS; return; }   // (it is also drawn while it leaves, when ui has moved on)
  friendsLayout(UI_THREAD);
  const Friend& f = friends[friendSel % friendN];
  if (ui == UI_THREAD && unreadCount(f.id)) markRead(f.id);         // anything that came in while it is open is read
  char who[28], name[17];
  friendLabel(f.id, who, sizeof(who));
  friendShort(f.id, name, sizeof(name));
  friendsTopLine(now, who, name, 44, 111, true, C_HONEY, { 140, 230, 170 });
  int total = threadCount(f.id);
  if (threadScroll > total - THREAD_ROWS) threadScroll = total - THREAD_ROWS;
  if (threadScroll < 0) threadScroll = 0;
  int first = total - THREAD_ROWS - threadScroll;        // the index (within this thread) of the top card
  if (total == 0) {
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    textAt("Nothing yet.", 120, 98, C_WHITE);
    canvas.setFont(&fonts::Font2);
    textAt("Tap Send to say hi!", 120, 120, C_WHITE);
  }
  int k = 0, row = 0;
  for (int i = 0; i < msgLogN && row < THREAD_ROWS; i++) {
    if (strcmp(msgLog[i].who, f.id) != 0) continue;
    if (k++ < first) continue;
    const MsgLog& m = msgLog[i];
    bool mine = m.flags & MSG_MINE;
    bool waiting = mine && (m.flags & MSG_PENDING);      // not with the relay yet
    bool refused = waiting && relayRefusedLogged;        // and the relay said no
    int kind = isVisit(m.kind) || m.kind < MK_COUNT ? (int)m.kind : (int)MK_WAVE;   // (v0.11.20) a visit has a card of its own
    int y = MAIL_CARD_Y0 + (row + (total < THREAD_ROWS ? THREAD_ROWS - total : 0)) * MAIL_CARD_STEP;   // a short thread sits at the bottom
    int x = mine ? 55 : 35, mid = y + MAIL_CARD_H / 2;   // theirs to the left on cream, yours to the right on blue
    fRR(x, y, 150, MAIL_CARD_H, 12, mine ? (waiting ? Col{ 48, 60, 100 } : Col{ 64, 86, 140 }) : C_CREAM);   // darker while it waits to go
    fCirc(x + 18, mid, 13, mine ? (waiting ? Col{ 70, 86, 132 } : Col{ 92, 114, 170 }) : Col{ 232, 226, 210 });   // what it was, twice the size it had in the old rows
    scaleOn(x + 18, mid, 2.0f); drawMsgIcon(kind, x + 18, mid); scaleOff();
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    canvas.setTextDatum(middle_left);
    canvas.setTextColor(c565(mine ? C_WHITE : C_INK));
    canvas.drawString(msgLabel(kind), x + 38, mid + slideY);
    if (visitGift(kind) >= 0) drawMsgIcon(visitGift(kind), x + 98, mid);   // (v0.11.20) what the visitor left, as a picture beside the word
    char age[8]; ageText(m.when, age, sizeof(age));
    if (refused) {                                       // the relay said no: a red "!" (it keeps trying)
      fCirc(x + 134, mid, 8, C_ALERT);
      canvas.setFont(&fonts::FreeSansBold9pt7b);
      textAt("!", x + 134, mid, C_WHITE);
    } else {
      if (waiting) strlcpy(age, "...", sizeof(age));     // on its way
      if (waiting) canvas.setFont(&fonts::FreeSansBold9pt7b); else canvas.setFont(&fonts::Font2);
      canvas.setTextDatum(middle_right);
      canvas.setTextColor(c565(mine ? Col{ 200, 210, 236 } : Col{ 110, 106, 120 }));
      canvas.drawString(age, x + 141, mid + slideY);
    }
    row++;
  }
  if (first > 0) fTri(113, 59, 127, 59, 120, 54, { 180, 186, 210 });            // more above: swipe down
  if (threadScroll > 0) fTri(113, 164, 127, 164, 120, 169, { 180, 186, 210 });  // more below: swipe up
  const Target* bk = friendsTarget(FR_BACK); const Target* sd = friendsTarget(FR_SEND);
  drawBackPill(*bk);
  fRR(sd->x, sd->y, sd->w, sd->h, 16, C_MINT);
  canvas.setFont(&fonts::FreeSansBold9pt7b);
  textAt("Send", sd->x + sd->w / 2, sd->y + sd->h / 2, C_INK);
}
void threadTap(float x, float y, unsigned long now) {
  uiUntil = now + 60000;
  friendsLayout(UI_THREAD);
  int hit = targetAt(x, y);
  if (hit == FR_BACK) ui = UI_FRIENDS;
  else if (hit == FR_SEND) ui = UI_SEND;
}
void threadScrollBy(int lines) {                         // + = older (swipe down), - = newer (swipe up)
  threadScroll += lines;
  if (threadScroll < 0) threadScroll = 0;
}

// ---------- The things to send ----------
void drawSend(unsigned long now) {
  cardSheet({ 30, 34, 60 });
  if (!friendN) { if (ui == UI_SEND) ui = UI_FRIENDS; return; }
  friendsLayout(UI_SEND);
  char name[17], title[32];
  bool leaving = visitLeaving() && visitFriend() >= 0;   // (v0.11.20) opened at a friend's house: the same grid, to leave one of them there
  friendShort(friends[leaving ? visitFriend() : friendSel % friendN].id, name, sizeof(name));
  snprintf(title, sizeof(title), leaving ? "Leave for %s" : "Send to %s", name);
  friendsTopLine(now, title, leaving ? "Leave" : "Send", 44, 111, false, C_HONEY, { 140, 230, 170 });
  for (int k = 0; k < targetN; k++) {
    const Target& t = targets[k];
    if (t.id == FR_BACK) { drawBackPill(t); continue; }
    int i = t.id - FR_KIND;
    bool locked = level < MSG_LEVEL[i];
    fRR(t.x, t.y, t.w, t.h, 11, C_CREAM);
    scaleOn(t.x + 22, t.y + 22, 2.0f); drawMsgIcon(i, t.x + 22, t.y + 22); scaleOff();
    if (locked) {                                        // not earned yet: greyed, with the level that unlocks it
      greyOut(t.x, t.y, t.w, t.h, 10);
      char lv[8]; snprintf(lv, sizeof(lv), "Lv %d", MSG_LEVEL[i]);
      canvas.setFont(&fonts::FreeSansBold9pt7b);
      textAt(lv, t.x + 22, t.y + 22, C_INK);
    }
  }
}
void sendTap(float x, float y, unsigned long now) {
  uiUntil = now + 60000;
  friendsLayout(UI_SEND);
  int hit = targetAt(x, y);
  bool leaving = visitLeaving();                          // (v0.11.20) at a friend's house: what is picked is left there, and Back goes back there
  if (hit == FR_BACK) { if (leaving) visitLeave(-1, now); else ui = UI_THREAD; return; }
  if (hit < FR_KIND || hit >= FR_KIND + (int)MK_COUNT) return;
  int i = hit - FR_KIND;
  if (level < MSG_LEVEL[i]) { char t[32]; snprintf(t, sizeof(t), "Needs level %d", MSG_LEVEL[i]); friendNoteSet(t, 2500); return; }
  if (leaving) { visitLeave(i, now); return; }
  queueWave(i, now);
  openThread(now);
}

// One need on the status card: its picture, and a bar in its own color (the colors of the menu's tiles:
// honey for food, mint for fun, berry for love). How full the bar is says how it is doing.
void drawBar(int y, Icon ic, float value, Col c) {
  drawIcon(ic, 56, y);
  fRR(72, y - 5, 124, 11, 5, { 226, 220, 206 });
  float w = 124 * clamp01(value / 100.0f);
  if (w >= 5) fRR(72, y - 5, w, 11, 5, c);
}

// ---- VISITS, part B (screens): begin ----
// At a friend's house (v0.11.20). The room is the friend's own, drawn by the code that draws this unit's room, from
// the friend's house card: its scene (walls and floor), its level (the furniture), its best hop score (the number on
// the trophy shelf). The friend's creature is at home in its own kind, colors and hat; this unit's creature comes in
// by the door with its own hat on. It is always a bright day there: a card says nothing of the hour or the weather.
// There: stroke or tap the host and it hops with hearts; tap the present to open the things to send and leave one of
// them on the floor (one a visit, with the same level locks as sending); the door, a swipe down, the PWR button or a
// minute left alone goes home. One visit message is handed over when it leaves: queueVisit(what was left, or -1).
// Back at the same house within ten minutes the room is shown and the host can be stroked, but nothing more is
// sent, so nothing can be left either. If the friend's card goes while it is there, it comes home and sends nothing.
// Nothing here needs WiFi, and nothing here is saved.
enum VisitItem { VT_DOOR = 1, VT_GIFT, VT_HOST };
#define VISIT_IDLE_MS   60000UL        // left alone this long at a friend's house, it goes home
#define VISIT_AGAIN_MS  600000UL       // back at the same house sooner than this: no second message
#define VISIT_FLOOR     196            // where the two of them stand (a little further back than in its own room, to leave the front of the floor free)
#define VISIT_SCALE     1.5f           // a little smaller than in its own room (1.7): there are two of them
#define VISIT_HOST_X    82
#define VISIT_SPOT_X    160            // where the visitor stops
#define VISIT_DOOR_X    192            // and where it comes in
#define VISIT_GIFT_X    120            // the thing left on the floor, and before that the button to leave one
#define VISIT_GIFT_Y    203
bool visitOn = false;                  // a visit is under way (also while the things to leave are open over it)
bool visitPicking = false;             // the things to send are open to choose what to leave
bool visitRepeat = false;              // it was here less than ten minutes ago: this time nothing is sent
bool visitGreeted = false;             // the host has said hello
char visitWho[8] = "";                 // whose house, by id: the list can be refreshed, and its order change, during a visit
int visitThing = -1;                    // the MsgKind left on the floor, or -1
float visitX = VISIT_DOOR_X;           // where the visitor is
float visitHop[2] = { -1, -1 };        // 0..1 through a hop, -1 = not hopping: the host, the visitor (their own, so the hop at home is left alone)
struct VisitSeen { char id[8]; unsigned long at; };
VisitSeen visitSeen[MAX_FRIENDS];      // when a visit to each house was last sent (since start-up)
uint16_t visitQueued = 0;              // how many visits have been handed to queueVisit since start-up, and what the last one left
int visitQueuedGift = -2;              // (nothing on the toy reads these two: they are for the desktop rig)

bool visitOffered(const Friend& f) { return VISITS_ON && f.card; }
// The meeting place is offered once the relay has shown it knows of it: a friend has sent a house card (so it is on
// this version too and could turn up there), or the relay has said somebody is there now.
bool meetOffered() {
  if (!MEET_ON || !relayUrl[0]) return false;
  if (netMeetHere > 0) return true;
  for (int i = 0; i < friendN; i++) if (friends[i].card) return true;
  return false;
}
// The friend being visited, as an index into friends[]: -1 when there is no visit, or that friend is no longer in
// the list, or has no card any more
int visitFriend() {
  if (!visitOn) return -1;
  for (int i = 0; i < friendN; i++) if (friends[i].card && strcmp(friends[i].id, visitWho) == 0) return i;
  return -1;
}
bool visitLeaving() { return visitOn && visitPicking; }
bool visitedLately(const char* id, unsigned long now) {
  for (int i = 0; i < MAX_FRIENDS; i++)
    if (visitSeen[i].at && strcmp(visitSeen[i].id, id) == 0) return now - visitSeen[i].at < VISIT_AGAIN_MS;
  return false;
}
void visitNote(const char* id, unsigned long now) {     // a visit to this house has just been sent
  int slot = -1;
  for (int i = 0; i < MAX_FRIENDS && slot < 0; i++) if (visitSeen[i].at && strcmp(visitSeen[i].id, id) == 0) slot = i;   // this house's own line,
  for (int i = 0; i < MAX_FRIENDS && slot < 0; i++) if (!visitSeen[i].at) slot = i;                                       // or an empty one,
  if (slot < 0) { slot = 0; for (int i = 1; i < MAX_FRIENDS; i++) if (now - visitSeen[i].at > now - visitSeen[slot].at) slot = i; }   // or the oldest
  strlcpy(visitSeen[slot].id, id, sizeof(visitSeen[slot].id));
  visitSeen[slot].at = now ? now : 1;                   // (0 means the line is empty)
}
float visitLift(int who) { float t = visitHop[who]; return t < 0 ? 0 : 36 * t * (1 - t); }   // a hop 9 high, as a boop gives
float visitHeadY(int kind, int who) { return VISIT_FLOOR - (kind == PK_SQUATCH ? 40 : 30) * VISIT_SCALE - visitLift(who); }
bool visitNearHost(float x, float y, float r) { return hypotf(x - VISIT_HOST_X, y - (VISIT_FLOOR - 26)) < r; }

void visitLayout() {                                    // what can be tapped at a friend's house
  targetsClear();
  targetAdd(VT_HOST, 59, 134, 46, 46);
  if (visitThing < 0 && !visitRepeat) targetAdd(VT_GIFT, 98, 181, 44, 44);
  targetAdd(VT_DOOR, 169, 104, 44, 66);
}
void enterVisit(unsigned long now) {
  if (!VISITS_ON || !relayUrl[0] || !friendN) return;
  const Friend& f = friends[friendSel % friendN];
  if (!f.card) return;                                  // no card: nothing to draw its room from
  strlcpy(visitWho, f.id, sizeof(visitWho));
  visitOn = true; visitPicking = false; visitGreeted = false; visitThing = -1;
  visitRepeat = visitedLately(visitWho, now);
  visitX = VISIT_DOOR_X; visitHop[0] = visitHop[1] = -1;
  ui = UI_VISIT; uiUntil = now + VISIT_IDLE_MS;
  beep(523, 40); beep(659, 60);                         // the two notes of going into a house
}
// The visit is over, however it ended. The message goes now, unless the friend's card has gone or it was here
// less than ten minutes ago. It is handed over once: visitOn is cleared before anything else can ask again.
void visitEnd(unsigned long now) {
  if (!visitOn) return;
  int i = visitFriend();
  bool send = i >= 0 && !visitRepeat;
  int gift = visitThing;
  visitOn = false; visitPicking = false; visitThing = -1;
  if (!send) return;
  friendSel = i;                                        // queueVisit sends to the friend selected: the one whose house this was
  visitQueued++; visitQueuedGift = gift;
  if (queueVisit(gift, now)) visitNote(visitWho, now);   // (found in review) only a visit that really went into the queue counts as made: with five things already
                                                         // waiting it does not, and the house can be visited again straight away
}
void leaveVisit(unsigned long now) {
  ui = UI_WORLD;
  visitEnd(now);
}
// Called in every loop. It ends a visit that was not left by the door: the friend's card went (the list was
// refreshed), or the screen changed under it (the things to leave closed by themselves, a serial key).
void visitWatch(unsigned long now) {
  if (!visitOn) return;
  bool there = ui == UI_VISIT || (ui == UI_SEND && visitPicking);
  if (visitFriend() < 0) {                              // its card has gone: home, quietly
    if (there) ui = UI_WORLD;
    visitEnd(now);
  } else if (!there) visitEnd(now);
}
// A stroke or a tap on the host: it hops with a heart, and the visitor has the fun a boop in its own room gives
void visitPet(unsigned long now) {
  int i = visitFriend();
  uiUntil = now + VISIT_IDLE_MS;
  if (i < 0) return;
  if (visitHop[0] < 0) visitHop[0] = 0;
  spawnFx(FX_HEART, VISIT_HOST_X + random(-8, 9), visitHeadY(friends[i].pet % PK_COUNT, 0), random(-8, 9), -28, 0.9f, { 236, 64, 100 });
  sfxBoop();
  gainNeed(needFun, 1.5f);
  gainNeed(needLove, 1.0f);
  playXp(PLAY_OTHER, 0.5f);
}
// Back from the things to send: with the one picked (it is left on the floor), or with nothing (kind -1)
void visitLeave(int kind, unsigned long now) {
  visitPicking = false;
  ui = UI_VISIT; uiUntil = now + VISIT_IDLE_MS;
  if (kind < 0 || kind >= MK_COUNT || visitThing >= 0 || visitRepeat) return;
  visitThing = kind;
  if (visitHop[0] < 0) visitHop[0] = 0;                 // the host is pleased
  burst(FX_STAR, VISIT_GIFT_X, VISIT_GIFT_Y - 8, 6, { 255, 226, 110 });
  sfxCatch();
}
void updateVisit(float dt, unsigned long now) {
  (void)now;
  for (int i = 0; i < 2; i++) if (visitHop[i] >= 0) { visitHop[i] += dt / 0.36f; if (visitHop[i] >= 1) visitHop[i] = -1; }
  float d = VISIT_SPOT_X - visitX;
  if (fabsf(d) > 1.0f) visitX += (d > 0 ? 1 : -1) * fminf(fabsf(d), 30 * dt);   // in from the door, at the walk of its own room
  else if (!visitGreeted) {                             // there: the host says hello
    visitGreeted = true;
    int i = visitFriend();
    if (visitHop[0] < 0) visitHop[0] = 0;
    if (i >= 0) spawnFx(FX_HEART, VISIT_HOST_X + 10, visitHeadY(friends[i].pet % PK_COUNT, 0), 6, -26, 0.9f, { 236, 64, 100 });
  }
}
// One of the two creatures in the room: whichever kind and colors are set when it is called, standing at x
void visitCreature(float x, int d, int who, bool walking, bool blink, int hat) {
  Pose P;
  P.cx = x; P.gy = VISIT_FLOOR - visitLift(who); P.d = d; P.sy = 1; P.t = nowS;
  P.ph = nowS * (petKind == PK_SQUATCH ? 7.0f : 10.0f);
  P.walking = walking; P.sleep = false; P.dance = false; P.blink = blink;
  P.bob = walking ? fabsf(sinf(P.ph)) * 3 : sinf(nowS * 2 + who * 1.7f) * 1.2f;
  P.f1 = walking ? fmaxf(0.0f, sinf(P.ph)) * 3 : 0;
  P.f2 = walking ? fmaxf(0.0f, sinf(P.ph + PI)) * 3 : 0;
  fEll(x, VISIT_FLOOR + 1, 16 - visitLift(who) * 0.4f, 3, { 40, 30, 36 });   // its shadow on the floor
  scaleOn(P.cx, P.gy, VISIT_SCALE);
  Anchor A = drawCreature(P);
  drawHat(A, P.d, hat);
  scaleOff();
}
void drawVisit(unsigned long now) {
  visitLayout();
  int fi = visitFriend();
  if (fi < 0) { canvas.fillScreen(0); return; }         // (its card went this moment: the loop takes it home before another picture)
  const Friend& f = friends[fi];
  // Borrowed for this picture and put back before it ends, every one: the room's scene, level and best score, the
  // host's kind and colors, and a plain bright day in place of this unit's own sky and weather. Nothing here asks
  // for a random number, so the world behind goes on exactly as it would have.
  int keepScene = scene, keepLevel = level, keepKind = petKind;
  uint16_t keepBest = bestScore; uint8_t keepPal = petPal;
  float keepDay = dayAmt, keepCloud = cloudAmt; Weather keepWx = weather;
  Col keepTop = skyTop, keepBot = skyBot; bool keepBowl = roomWantsBowl;
  scene = f.scene < SC_COUNT ? (int)f.scene : (int)SC_DESERT;     // (a scene this version does not know is drawn as the first)
  level = f.lv < 1 ? 1 : f.lv;
  bestScore = f.best > 9999 ? 9999 : f.best;
  dayAmt = 1; cloudAmt = 0; weather = W_CLEAR; skyTop = { 60, 140, 235 }; skyBot = { 170, 215, 250 }; roomWantsBowl = false;
  drawRoomShell(1.0f, false, false);
  fTri(191, 115, 191, 129, 201, 122, { 250, 246, 236 });               // on the door, the way out: an arrow head, as on the Back buttons
  petKind = f.pet % PK_COUNT; petPal = f.pal % PAL_COUNT;              // the host, at home, facing its visitor
  visitCreature(VISIT_HOST_X, 1, 0, false, (now + 900) % 4300 < 140, f.hat < HAT_END ? (int)f.hat : (int)HAT_NONE);
  petKind = keepKind; petPal = keepPal;
  scene = keepScene; level = keepLevel; bestScore = keepBest; roomWantsBowl = keepBowl;
  bool walking = fabsf(VISIT_SPOT_X - visitX) > 1.0f;                  // the visitor: this unit's own creature and hat
  visitCreature(visitX, -1, 1, walking, now < blinkUntil, hatNow());
  if (visitThing >= 0) {                                                // what was left, on the floor between them
    fEll(VISIT_GIFT_X, VISIT_GIFT_Y + 15, 17, 3, { 40, 30, 36 });
    scaleOn(VISIT_GIFT_X, VISIT_GIFT_Y, 2.8f); drawMsgIcon(visitThing, VISIT_GIFT_X, VISIT_GIFT_Y); scaleOff();
  } else if (!visitRepeat) {                                           // or the button to leave something: a present on a plate
    float x = VISIT_GIFT_X, y = VISIT_GIFT_Y, b = sinf(nowS * 3) * 1.0f;
    fCirc(x, y + 2, 18, { 40, 30, 36 });
    fCirc(x, y, 18, C_CREAM);
    fRR(x - 9, y - 3 + b, 18, 13, 2, C_BERRY);                          // the box,
    fRR(x - 11, y - 8 + b, 22, 6, 2, { 206, 44, 82 });                  // its lid,
    fRect(x - 2, y - 8 + b, 4, 18, C_HONEY);                            // the ribbon
    fCirc(x - 4, y - 11 + b, 3, C_HONEY); fCirc(x + 4, y - 11 + b, 3, C_HONEY);   // and its bow
  }
  dayAmt = keepDay; cloudAmt = keepCloud; weather = keepWx; skyTop = keepTop; skyBot = keepBot;
}
bool meetOnTarget(int id, float x, float y);           // (is the tap on that button itself? defined with the meeting place)
void visitTap(float x, float y, unsigned long now) {
  uiUntil = now + VISIT_IDLE_MS;
  visitLayout();
  int hit = targetAt(x, y);
  // (found in review) The door stands right behind where its own creature waits, and a tap below a button still counts as
  // on it: a tap on the creature went home. The door is taken only on the door itself, and never through the creature.
  if (hit == VT_DOOR && (!meetOnTarget(VT_DOOR, x, y) || hypotf(x - visitX, y - (VISIT_FLOOR - 26)) < 20)) hit = -1;
  switch (hit) {
    case VT_DOOR: leaveVisit(now); break;
    case VT_GIFT: visitPicking = true; friendNoteUntil = 0; ui = UI_SEND; uiUntil = now + 60000; break;
    case VT_HOST: visitPet(now); break;
    default:
      if (hypotf(x - visitX, y - (VISIT_FLOOR - 26)) < 30 && visitHop[1] < 0) visitHop[1] = 0;   // its own creature: a little hop
      break;
  }
}
// The two buttons on a friend's page. To the friend's house: a little house on a cream tile.
void drawHouseButton(const Target& t) {
  float x = t.x + t.w / 2.0f, y = t.y + t.h / 2.0f;
  fRR(t.x + 2, t.y + 2, t.w - 4, t.h - 4, 11, C_CREAM);
  fRect(x + 6, y - 14, 5, 9, { 150, 96, 70 });                         // chimney
  fTri(x - 16, y - 2, x + 16, y - 2, x, y - 16, C_BERRY);              // roof
  fRR(x - 12, y - 3, 24, 17, 2, C_HONEY);                              // walls
  fRR(x - 4, y + 3, 8, 11, 2, { 120, 78, 50 });                        // door
  fRect(x + 6, y + 1, 4, 4, C_CREAM);                                  // a window
}
// To the meeting place: two little creatures side by side under a heart, on a mint tile, and a dot on its corner
// while the relay says somebody is there now.
void drawMeetButton(const Target& t) {
  float x = t.x + t.w / 2.0f, y = t.y + t.h / 2.0f;
  fRR(t.x + 2, t.y + 2, t.w - 4, t.h - 4, 11, C_MINT);
  static const Col BODY[2] = { { 236, 64, 100 }, { 70, 110, 220 } };
  for (int i = 0; i < 2; i++) {
    float cx = x + (i ? 9 : -9), cy = y + 3;
    fCirc(cx, cy, 8, BODY[i]);
    fRR(cx - 8, cy, 17, 10, 3, BODY[i]);
    fCirc(cx - 3, cy - 1, 2.4f, C_WHITE); fCirc(cx + 3, cy - 1, 2.4f, C_WHITE);       // eyes, looking at each other
    fCirc(cx - 3 + (i ? -1 : 1), cy - 1, 1.2f, C_INK); fCirc(cx + 3 + (i ? -1 : 1), cy - 1, 1.2f, C_INK);
  }
  drawHeart(x, y - 13, 3.2f, C_CREAM);
  if (netMeetHere > 0) { fCirc(t.x + t.w - 8, t.y + 8, 6, C_CREAM); fCirc(t.x + t.w - 8, t.y + 8, 4.5f, C_ALERT); }
}
// ---- VISITS, part B (screens): end ----

// ---- MEETING PLACE, part C: begin ----
// One clearing that the whole friends group shares. Whoever has it open right now is there, a few seconds behind.
// While this screen is up the WiFi stays on and the toy asks the relay every four seconds who is here (POST /meet,
// see docs/visits.md), saying where its own creature stands and the last thing it did. Every other creature is
// drawn in its own kind, colors and hat, walks to wherever its owner sent it, and does once whatever its owner
// tapped. Nothing is saved here, no need changes and no XP is earned: it is a place to be together and be silly.
//
// How the two tasks share it (the same rules as friendSync). The main loop writes what goes out (meetOut...) only
// while no request is running, and hands it over by starting one. The internet task writes what came back
// (netMeet, netMeetN) only while its request runs, then raises wantMeetResults. The main loop reads the answer
// only once the request has finished (netTick). Everything else here belongs to the main loop alone.
//
// What the radio does is decided in netTick, in four small pieces that live here: meetWantsRadio (is there any
// reason to keep it up), meetHandOver (what the next look is to say), meetNetIdle (the radio is up and nothing is
// running: whose turn is it) and meetNetDone (a look has come back). With the place shut and its goodbye said,
// none of them does anything, and the usual visits to the internet go exactly as they always have.
MeetGuest netMeet[MEET_MAX];
volatile int netMeetN = 0;
volatile bool wantMeetResults = false;
volatile int netMeetHere = 0;
volatile bool netMeetJob = false;      // the request that is running, or about to, is a look into the meeting place and not the usual visit
uint8_t meetOutX = 120, meetOutE = 0, meetOutN = 0;    // handed to the internet task with each look: where its creature stands, the last
bool meetOutBye = false;                               // thing it did, how many things it has done; and whether this look is its goodbye

#define MEET_IDLE_MS    180000UL   // it goes home by itself after this long without a touch (by the cards' own clock, uiUntil)
#define MEET_GONE_MS    20000UL    // a creature not heard from for this long is no longer there
#define MEET_FAST_MS    1000UL     // after its own creature does something the next look follows this soon on the one before
#define MEET_REPLY_MAX  1024       // an answer longer than this is not the relay's (six lines come to about 250 letters)
#define MEET_FEET_Y     122        // the row the creatures stand on
#define MEET_SCALE      1.3f       // how much bigger they are drawn than the original art (the world has them at 1.4)
#define MEET_X_MIN      46         // as far to either side as a creature can stand and still be on the round glass, head to tail.
#define MEET_X_MAX      194        // Nobody is ever drawn further out: one who comes or goes does so at these two spots, in a puff.
enum { MEET_LINK_LOOKING, MEET_LINK_OK, MEET_LINK_NONE };   // what is known of the way to the relay
enum MeetItem { MT_BACK = 1, MT_ACT };                     // MT_ACT + 0..3: the four things to do
const uint8_t MEET_ACTS[4] = { MK_WAVE, MK_HEART, MK_FART, MK_SONG };
#define MEET_SIGN_X 44             // in the world: the box of the little signpost that says someone is there (44 by 44,
#define MEET_SIGN_Y 44             // the biggest corner of the sky that is inside 90% of the radius)

// One creature in the place. Number 0 is this toy's own; 1 and up are the others, as the relay last told of them.
struct MeetActor {
  bool used;                       // (the others only) this place in the list is taken
  bool shown;                      // it is on the glass
  bool leaving;                    // it is walking off, and is forgotten when it gets there
  char id[8];
  uint8_t pet, pal, hat, n, emote; // n: how many things it had done when last heard from; emote: the last one played here
  int8_t dir;
  float x, tx;                     // where it is, and where it is walking to
  float headX;                     // where its head was drawn in the last picture (its feet are at x; some heads are well off to one side)
  float hopT, hopH;                // 0..1 through a hop (-1: not hopping), and how high
  unsigned long seenAt;            // when it was last heard from
  unsigned long emoteUntil, danceUntil, shutUntil;   // the picture over its head; dancing; eyes shut
};
MeetActor meetWho[MEET_MAX + 1];
MeetGuest meetLine;                // one line of the relay's answer, as meetParse read it (the internet task's own)
bool meetOpen = false;             // the place is open on this toy
bool meetHeld = false;             // the radio is up with nothing running, kept so for the place
bool meetTold = false;             // the relay has been told this toy is there, so it is owed a goodbye
bool meetByeOwed = false;          // it has left, and the goodbye has not gone yet
uint8_t meetLink = MEET_LINK_LOOKING, meetE = MK_WAVE, meetN = 0, meetFails = 0, meetRadioFails = 0;
unsigned long meetNextAt = 0, meetPollAt = 0, meetStrokeAt = 0, meetDropAt = 0, meetSince = 0;
unsigned long meetSignAt = 0;      // in the world: since when the balloon has been in the sky (0: it is not there)
long meetSaid = -9;                // (for the serial line: the last outcome printed)
void wifiOff();                    // with the rest of the internet code, further down

// ---------- the radio ----------
bool meetCanReach() { return friendsOn() && friendKey[0]; }            // WiFi saved, a relay set, and this unit's key made
bool meetWantsRadio() { return (meetOpen || meetByeOwed) && meetCanReach(); }

// Its own creature did something or was sent somewhere: the friends should see it soon, so the next look is brought
// forward. Never closer than MEET_FAST_MS to the one before, however fast the buttons are tapped.
void meetSoon(unsigned long now) {
  unsigned long at = now + 250;
  if ((long)(at - (meetPollAt + MEET_FAST_MS)) < 0) at = meetPollAt + MEET_FAST_MS;
  if ((long)(meetNextAt - at) > 0) meetNextAt = at;
}

// What the next look says. Called by netTick the moment before it starts one. False: there is nothing to say (the
// place was left before the relay was ever told of it).
bool meetHandOver(unsigned long now) {
  if (!meetOpen && !meetByeOwed) return false;
  meetOutBye = !meetOpen;
  meetOutX = (uint8_t)clampf(meetWho[0].tx, 0, 239);     // where it is walking to, so friends see it go there in one walk
  meetOutE = meetE; meetOutN = meetN;
  if (meetOutBye) meetByeOwed = false;                   // one goodbye, whether or not it arrives (the relay forgets a silent unit in 20 seconds anyway)
  else {
    meetTold = true;
    meetPollAt = now;
    meetNextAt = now + MEET_POLL_MS;
  }
  return true;
}

// The WiFi did not come up for a look, or went away while the radio was being held. No friends can be shown; it
// looks for the WiFi again after 15 seconds, then 30, then every minute (the usual visits keep their own waits).
void meetNoRadio(unsigned long now) {
  meetHeld = false; meetDropAt = 0;
  meetByeOwed = false;                                   // (no way to say it)
  if (!meetOpen) return;
  meetLink = MEET_LINK_NONE;
  for (int i = 1; i <= MEET_MAX; i++) meetWho[i].shown = false;
  meetNextAt = now + (meetRadioFails == 0 ? 15000UL : meetRadioFails == 1 ? 30000UL : 60000UL);
  if (meetRadioFails < 200) meetRadioFails++;
}

void meetPlay(int who, int kind, unsigned long now);
float meetTopY(int who);

// The answer to a look, handed over by the internet task. Only ever called from the main loop.
void meetResults(unsigned long now) {
  if (!meetOpen) return;                                 // it has left since that look went out
  if (netMeetN < 0) {                                    // no answer: nobody is known to be here, so nobody is shown
    meetLink = MEET_LINK_NONE;
    if (meetFails < 200) meetFails++;
    for (int i = 1; i <= MEET_MAX; i++) {
      MeetActor& a = meetWho[i];
      if (a.used && a.shown) { a.shown = false; spawnFx(FX_PUFF, clampf(a.x, 20, 220), MEET_FEET_Y - 12, 0, -8, 0.5f, C_WHITE); }
    }
    // A relay that does not answer is asked less often: after 8 seconds, then 12, then every 16
    unsigned long at = meetPollAt + MEET_POLL_MS * ((meetFails < 3 ? meetFails : 3) + 1);
    if ((long)(at - meetNextAt) > 0) meetNextAt = at;
    return;
  }
  meetLink = MEET_LINK_OK; meetFails = 0; meetRadioFails = 0;
  bool listed[MEET_MAX + 1] = { false };
  for (int g = 0; g < netMeetN && g < MEET_MAX; g++) {
    const MeetGuest& m = netMeet[g];
    unsigned long ago = (unsigned long)m.age * 1000UL;
    if (ago >= MEET_GONE_MS) continue;                   // too long ago to count as here
    int at = 0;
    for (int i = 1; i <= MEET_MAX && !at; i++) if (meetWho[i].used && strcmp(meetWho[i].id, m.id) == 0) at = i;
    float to = clampf(m.x, MEET_X_MIN, MEET_X_MAX);
    if (!at) {                                           // seen for the first time: it turns up at the nearer side and walks over
      for (int i = 1; i <= MEET_MAX && !at; i++) if (!meetWho[i].used) at = i;
      for (int i = 1; i <= MEET_MAX && !at; i++) if (meetWho[i].leaving && !listed[i]) at = i;   // (or the place of one who is walking off)
      if (!at) continue;                                 // (no room: cannot happen while the relay keeps to six)
      MeetActor& a = meetWho[at];
      memset(&a, 0, sizeof(a));
      a.used = true; a.shown = true; a.hopT = -1;
      strlcpy(a.id, m.id, sizeof(a.id));
      a.x = to < 120 ? MEET_X_MIN : MEET_X_MAX;
      a.dir = to < 120 ? 1 : -1;
      spawnFx(FX_PUFF, a.x, MEET_FEET_Y - 12, 0, -8, 0.5f, C_WHITE);
      a.n = m.n;                                         // what it did before it was seen is not played
    }
    MeetActor& a = meetWho[at];
    listed[at] = true;
    if (!a.shown) { a.shown = true; spawnFx(FX_PUFF, clampf(a.x, 20, 220), MEET_FEET_Y - 12, 0, -8, 0.5f, C_WHITE); }   // back after a look that failed
    a.leaving = false;
    a.pet = m.pet; a.pal = m.pal; a.hat = m.hat;
    a.tx = to;
    a.seenAt = now - ago;
    if (m.n != a.n) { a.n = m.n; meetPlay(at, m.emote, now); }       // it has done something new: once
  }
  for (int i = 1; i <= MEET_MAX; i++) {                  // the relay no longer lists it: it has gone, and walks off
    MeetActor& a = meetWho[i];
    if (!a.used || listed[i] || a.leaving) continue;
    if (!a.shown) { a.used = false; continue; }
    a.leaving = true; a.tx = a.x < 120 ? MEET_X_MIN : MEET_X_MAX;
  }
}

// The radio is up for the place and nothing is running. Called by netTick on every loop in which that is so.
// The usual visits come first whenever one has fallen due, on the schedule they always had, so that however long
// the place stays open the weather, the clock, the update check and the waves are never kept waiting by it for
// longer than one look takes. Then the place's own look, when that is due.
// (v0.11.22) The tic-tac-toe board keeps the radio up in the same way, and for it too this is where the radio
// waits between requests. The board has no request of its own: while it is open the quick visit for waves, which
// carries the moves both ways, simply falls due every few seconds (friendResults sets when), and is made here as it
// always was. The lines marked "the board" are all there is of it; with the board shut each of them does nothing.
void meetNetIdle(unsigned long now) {
  if (!meetWantsRadio() && !tttWantsRadio()) { meetHeld = false; wifiOff(); return; }   // shut, and its goodbye said (or never owed), and no board open: radio off, as after any visit
  if (WiFi.status() != WL_CONNECTED) {                   // the WiFi has dropped. It often comes straight back by itself, so it is
    if (!meetDropAt) meetDropAt = now ? now : 1;         // given eight seconds before the radio is switched off and looked for afresh
    if (now - meetDropAt > 8000UL) { wifiOff(); meetNoRadio(now); }
    return;
  }
  meetDropAt = 0;
  if (!meetOpen && meetByeOwed) {                        // it has just left: the goodbye, then off
    if (meetHandOver(now)) { meetHeld = false; netMeetJob = true; netJob = 1; }
    return;
  }                                                      // (the board: with the place shut and nothing owed, on to the usual visits)
  if (fetchNow || now - lastFetchTry >= fetchInterval) { // the 20-minute visit: clock, weather, update check, waves
    fetchNow = false;
    lastFetchTry = now;
    meetHeld = false; wifiStartedAt = now; friendTriedAt = now ? now : 1;
    netSelfSnap(); netJob = 1;
    return;
  }
  if (friendsOn() && !petAsleep() && (long)(now - friendNextAt) >= 0) {    // the quick visit for waves
    netFriendsOnly = true;
    friendNextAt = now + FRIEND_CHECK_S * 1000UL;
    meetHeld = false; wifiStartedAt = now; friendTriedAt = now ? now : 1;
    netSelfSnap(); netJob = 1;
    return;
  }
  if (meetOpen && (long)(now - meetNextAt) >= 0 && meetHandOver(now)) { meetHeld = false; netMeetJob = true; netJob = 1; }   // (the board: the place has no look to make)
}

// A look into the place (or its goodbye) has come back. Called by netTick. None of the usual visits' schedules or
// counts is touched: a look is not a visit.
void meetNetDone(unsigned long now) {
  if (wantMeetResults) { wantMeetResults = false; meetResults(now); }
  // (found in review) A look on the board takes seconds, not no time at all: counted from when one starts, the next would
  // follow almost at once and the radio would never rest. So there is always this much quiet after one comes back.
  if (meetOpen && (long)(meetNextAt - (now + MEET_GAP_MS)) < 0) meetNextAt = now + MEET_GAP_MS;
  if (meetWantsRadio() || tttWantsRadio()) meetHeld = true;   // still open (or a goodbye still owed; or the board was opened meanwhile): the radio stays up
  else wifiOff();
}

// A whole number at p, which is moved past it and past the blanks after it. False when there is no digit there.
// It stops counting at 99999, so no row of digits, however long, overflows anything.
bool meetNumber(const char*& p, long& out) {
  if (*p < '0' || *p > '9') return false;
  long v = 0;
  while (*p >= '0' && *p <= '9') { if (v <= 99999) v = v * 10 + (*p - '0'); p++; }
  while (*p == ' ') p++;
  out = v > 99999 ? 99999 : v;
  return true;
}
// One line of the relay's answer, "m <id> <pet> <pal> <hat> <x> <e> <n> <age>", into meetLine. False for anything
// else. Every value is brought into the range the drawing can use, whatever was sent.
bool meetParse(const char* l) {
  MeetGuest& g = meetLine;
  if (l[0] != 'm' || l[1] != ' ') return false;
  const char* p = l + 2;
  while (*p == ' ') p++;
  size_t n = 0;
  while (isalnum((unsigned char)p[n])) n++;
  if (n < 1 || n >= sizeof(g.id) || p[n] != ' ') return false;       // (an id is six letters and digits)
  memcpy(g.id, p, n); g.id[n] = 0;
  p += n;
  while (*p == ' ') p++;
  long v[7];
  for (int i = 0; i < 7; i++) if (!meetNumber(p, v[i])) return false;
  g.pet = (uint8_t)(v[0] % PK_COUNT);
  g.pal = (uint8_t)(v[1] % PAL_COUNT);
  g.hat = (uint8_t)(v[2] < (long)HAT_END ? v[2] : (long)HAT_NONE);
  g.x = (uint8_t)(v[3] > 239 ? 239 : v[3]);
  g.emote = (uint8_t)(v[4] < (long)MK_COUNT ? v[4] : (long)MK_WAVE);             // a kind from a newer version shows as a wave
  g.n = (uint8_t)(v[5] & 255);
  g.age = (uint16_t)(v[6] > 65535 ? 65535 : v[6]);
  return true;
}

extern const uint8_t rootca_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");   // (the certificate authorities; they are
extern const uint8_t rootca_crt_bundle_end[] asm("_binary_x509_crt_bundle_end");       //  declared with the updates, further down)

// One look into the place: say where this toy's creature is and what it last did, hear who else is there. Runs on
// the internet task, WiFi already up. A fresh connection every time, with the certificate checked like every other
// request, and with waits short enough that a relay that has gone quiet costs one look about 13 seconds at the most.
// It only reads what the main loop handed over before starting it (meetOut...).
bool meetSync() {
  bool bye = meetOutBye;
  int code = -1;
  bool tooLong = false;
  String text;
  if (friendsOn() && friendKey[0]) {
    String body = String("unit=") + unitId + "&key=" + friendKey + "&x=" + String((int)meetOutX) + "&e=" + String((int)meetOutE) + "&n=" + String((int)meetOutN);
    if (bye) body += "&bye=1";
    WiFiClientSecure tls;
    HTTPClient http;
    tls.setCACertBundle(rootca_crt_bundle_start, (size_t)(rootca_crt_bundle_end - rootca_crt_bundle_start));
    tls.setHandshakeTimeout(5);
    http.setConnectTimeout(4000);
    http.setTimeout(4000);
    if (http.begin(tls, String(relayUrl) + "/meet")) {
      http.addHeader("Content-Type", "application/x-www-form-urlencoded");
      code = http.POST(body);
      if (code > 0) {
        if (http.getSize() > MEET_REPLY_MAX) tooLong = true;         // (not read at all)
        else text = http.getString();
      }
      http.end();
    }
  }
  bool ok = code == 200 && !tooLong && text.indexOf("ok") == 0;
  if (bye) { Serial.printf("Meeting place: said goodbye (%d).\n", code); meetSaid = -9; return ok; }
  if (!ok) {
    if (meetSaid != -1 - code) { meetSaid = -1 - code; Serial.printf("Meeting place: no answer (%d).\n", code); }
    netMeetN = -1;
    wantMeetResults = true;
    return false;
  }
  int n = 0;
  const char* s = text.c_str();
  unsigned int len = text.length(), at = 0;
  if (len > MEET_REPLY_MAX) len = MEET_REPLY_MAX;        // (an answer with no length given: only its beginning is looked at)
  while (at < len) {                                     // one line per creature there ("m")
    unsigned int end = at;
    while (end < len && s[end] != '\n') end++;
    char line[64];
    if (n < MEET_MAX && end - at < sizeof(line)) {       // (a line longer than any real one is passed over)
      memcpy(line, s + at, end - at); line[end - at] = 0;
      bool twice = false;
      if (meetParse(line) && strcmp(meetLine.id, unitId) != 0) {     // (its own line, should the relay ever send one, is not a guest)
        for (int i = 0; i < n; i++) if (strcmp(netMeet[i].id, meetLine.id) == 0) twice = true;
        if (!twice) netMeet[n++] = meetLine;
      }
    }
    at = end + 1;
  }
  netMeetN = n;
  wantMeetResults = true;
  if (meetSaid != n) { meetSaid = n; Serial.printf("Meeting place: %d other%s there.\n", n, n == 1 ? "" : "s"); }
  return true;
}

// ---------- coming and going ----------
// The battery is low enough that the toy has begun counting down to switching itself off
bool meetBatteryLow() { return batPresent && !charging && lowBatSince != 0; }

void meetBegin(unsigned long now) {
  meetOpen = true;
  meetByeOwed = false;                                   // (back before the goodbye went: there is nothing to take back)
  meetTold = false;
  meetLink = meetCanReach() ? MEET_LINK_LOOKING : MEET_LINK_NONE;
  meetFails = 0; meetRadioFails = 0;
  meetNextAt = now;                                      // the first look as soon as the radio is up
  meetSince = now;
  meetStrokeAt = 0; meetDropAt = 0;
  memset(meetWho, 0, sizeof(meetWho));
  for (int i = 0; i <= MEET_MAX; i++) meetWho[i].hopT = -1;
  MeetActor& me = meetWho[0];
  me.used = true; me.shown = true;
  me.pet = (uint8_t)petKind; me.pal = petPal; me.hat = (uint8_t)hatNow();
  // Every toy has a spot of its own that it walks to, from the chip's number, so that friends who all come in and
  // touch nothing do not stand on top of each other
  me.tx = MEET_X_MIN + (float)((persHash >> 44) % (uint64_t)(MEET_X_MAX - MEET_X_MIN + 1));
  me.x = me.tx < 120 ? MEET_X_MIN : MEET_X_MAX;          // it comes in at the nearer side
  me.dir = me.tx < 120 ? 1 : -1;
}
// The place is shut on this toy, whichever way it was left. The screen is not touched here.
void meetEnd(unsigned long now) {
  if (!meetOpen) return;
  meetOpen = false;
  meetByeOwed = meetTold && wifiBusy;                    // a goodbye, if the relay was told it was here and the radio is still up to say it
  meetTold = false;
  meetNextAt = now;
  for (int i = 1; i <= MEET_MAX; i++) meetWho[i].used = false;
}
void enterMeet(unsigned long now) {
  if (!MEET_ON || ui == UI_MEET || gameOn || napping || meetBatteryLow()) return;
  ui = UI_MEET; uiUntil = now + MEET_IDLE_MS;            // left alone, the cards' own clock sends it home after three minutes
  stayUp(now);                                           // after bedtime: this keeps it up, as any touch does
  meetBegin(now);
  beep(523, 40); beep(784, 60);
}
// Back to the world. Any way out may call this; one that only changes the screen is noticed by netTick
// (meetWatch), so the goodbye is said and the radio let go whichever way it was left.
void leaveMeet(unsigned long now) {
  if (ui == UI_MEET) ui = UI_WORLD;
  meetEnd(now);
}
void meetWatch(unsigned long now) { if (meetOpen && ui != UI_MEET) meetEnd(now); }

// ---------- the creatures ----------
float meetTopY(int who) { return MEET_FEET_Y - (meetWho[who].pet == PK_SQUATCH ? 36 : 27) * MEET_SCALE; }   // just above its head
float meetHopLift(int who) { const MeetActor& a = meetWho[who]; return a.hopT < 0 ? 0 : a.hopH * 4 * a.hopT * (1 - a.hopT); }
// Which creature is at x, y: 0 for this toy's own, 1 and up for another, -1 for none. The others are asked first,
// so that one standing in front of its own can still be stroked.
int meetAt(float x, float y) {
  int best = -1; float bestD = 19;
  for (int i = MEET_MAX; i >= 0; i--) {
    const MeetActor& a = meetWho[i];
    if (!a.used || !a.shown) continue;
    float d = fabsf(x - a.x);
    if (y < meetTopY(i) - 16 || y > MEET_FEET_Y + 6 || d >= bestD) continue;
    if (i == 0 && best > 0) continue;
    best = i; bestD = d;
  }
  return best;
}

// A creature in the place does one of the things there are to do, here on this glass: the same stars, hearts,
// cloud and dance, and the same sounds, as when that thing arrives from a friend in the world (waveArrive).
void meetPlay(int who, int kind, unsigned long now) {
  MeetActor& a = meetWho[who];
  float x = clampf(a.x, 20, 220), top = meetTopY(who);
  a.emote = (uint8_t)kind; a.emoteUntil = now + 2400;
  switch (kind) {
    case MK_HEART:
      for (int i = 0; i < 6; i++) spawnFx(FX_HEART, x + random(-12, 13), top, random(-12, 13), -34, 1.2f, { 236, 64, 100 });
      sfxCatch();
      break;
    case MK_FART:                                        // a green cloud, a face, and it turns its back
      for (int i = 0; i < 9; i++) spawnFx(FX_STINK, x - a.dir * random(4, 20), MEET_FEET_Y - 14 + random(-6, 10), random(-10, 11), -random(3, 10), 2.2f + random(0, 80) / 100.0f, { 140, 200, 80 });
      a.shutUntil = now + 2500;
      a.dir = (int8_t)-a.dir;
      sfxFart();
      break;
    case MK_FLOWERS:
      burst(FX_HEART, x, top, 3, { 255, 150, 190 });
      sfxCatch();
      break;
    case MK_SONG:
      a.danceUntil = now + 6000;
      sfxSong();
      break;
    default:                                             // a wave, and anything there is no show for here
      burst(FX_STAR, x, top, 6, { 255, 226, 110 });
      sfxCatch();
      break;
  }
  if (kind != MK_FART && kind != MK_SONG && a.hopT < 0) { a.hopT = 0; a.hopH = 12; }
}
// One of the four buttons: its own creature does it at once, and the count goes up so that friends see it too
void meetDo(int kind, unsigned long now) {
  meetPlay(0, kind, now);
  meetE = (uint8_t)kind;
  meetN = (uint8_t)(meetN + 1);                          // (wraps from 255 to 0; friends only ask whether it changed)
  meetSoon(now);
}
// A stroke or a tap on somebody else's creature: a heart, here only
void meetLove(int who, unsigned long now, bool stroke) {
  MeetActor& a = meetWho[who];
  spawnFx(FX_HEART, clampf(a.x, 20, 220) + random(-8, 9), meetTopY(who), random(-8, 9), -30, 1.0f, { 236, 64, 100 });
  if (!stroke) { if (a.hopT < 0) { a.hopT = 0; a.hopH = 7; } sfxBoop(); }
  else if (millis() > soundBusyUntil) sfxPurr();
  (void)now;
}

void updateMeet(float dt, unsigned long now) {
  if (!meetOpen) meetBegin(now);                         // (the screen was set without asking: open it properly all the same)
  // Left alone, it goes home after three minutes. That is the cards' own clock (uiUntil), which enterMeet sets and
  // every touch here sets again; whatever sends a card home when its time is up sends this one home with leaveMeet.
  // There is no second clock for it here.
  if (tp.down) uiUntil = now + MEET_IDLE_MS;
  // It also goes home when the battery is about to give out; for an update that has been told to go in now; and at
  // bedtime, once nobody has touched it for 20 seconds (a touch after bedtime keeps it up ten minutes, as
  // everywhere). An update that is only waiting installs once the toy has been left alone for five minutes, by
  // which time the three minutes have long sent it home.
  bool bedtime = isBedtime() && now > awakeUntil && (long)(now - (uiUntil - MEET_IDLE_MS)) > 20000L;
  // (found in review) And after twenty minutes whatever happens: a finger resting on the glass, or the glass pressed in a
  // pocket, would otherwise hold the place open, and the radio on, until the battery gave out.
  bool longStay = now - meetSince > MEET_STAY_MS;
  if (meetBatteryLow() || (otaState == 1 && otaInstallNow) || bedtime || longStay) { leaveMeet(now); return; }
  meetWho[0].pet = (uint8_t)petKind; meetWho[0].pal = petPal; meetWho[0].hat = (uint8_t)hatNow();   // its own, as it is right now
  for (int i = 0; i <= MEET_MAX; i++) {
    MeetActor& a = meetWho[i];
    if (!a.used) continue;
    float d = a.tx - a.x;
    if (fabsf(d) > 0.5f) {                               // walking: its own at a steady trot, the others quicker the further they have to go
      float speed = a.leaving ? 140.0f : (i ? 50.0f + fabsf(d) * 1.6f : 90.0f);
      a.dir = d > 0 ? 1 : -1;
      a.x += a.dir * fminf(fabsf(d), speed * dt);
    } else if (a.leaving) {                              // it has walked to the side: gone, in a puff
      a.used = false;
      if (a.shown) spawnFx(FX_PUFF, a.x, MEET_FEET_Y - 12, 0, -8, 0.5f, C_WHITE);
    }
    if (a.hopT >= 0) { a.hopT += dt / 0.36f; if (a.hopT >= 1) a.hopT = -1; }
    if (i && !a.leaving && now - a.seenAt > MEET_GONE_MS) {          // not heard from for 20 seconds: it is no longer there
      if (!a.shown) a.used = false;
      else { a.leaving = true; a.tx = a.x < 120 ? MEET_X_MIN : MEET_X_MAX; }
    }
  }
  // Rubbing back and forth on somebody else's creature is petting it, as on its own in the world
  if (tp.down && !tp.longFired && tp.path > RUB_PATH_PX && now - meetStrokeAt > 320) {
    int who = meetAt(tp.x, tp.y);
    if (who > 0 && meetAt(tp.x0, tp.y0) == who) {
      meetStrokeAt = now;
      tp.stroked = true; tp.path = 6;                    // (so that lifting the finger is not a tap or a swipe as well)
      meetLove(who, now, true);
    }
  }
}

// ---------- the picture ----------
static inline float meetLight() { return fmaxf(dayAmt, 0.42f); }       // by night it is moonlit, not black
static inline Col meetLit(Col c) { return lit(c, meetLight()); }

void meetLayout() {
  targetsClear();
  targetAdd(MT_BACK, 98, 14, 44, 44);                    // the way home hangs from the middle of the flags
  for (int i = 0; i < 4; i++) targetAdd(MT_ACT + i, 32 + i * 44, 138, 44, 44);   // the widest row of four that fits, as low as it fits
}
// Is x, y on this target itself (or within the gap that still counts as on it)? targetAt also gives a target the
// taps that land a little under it; here a creature standing there has the first say.
bool meetOnTarget(int id, float x, float y) {
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    if (t.id == id) return x >= t.x - TARGET_GAP && x <= t.x + t.w - 1 + TARGET_GAP && y >= t.y - TARGET_GAP && y <= t.y + t.h - 1 + TARGET_GAP;
  }
  return false;
}

// Any creature, drawn by the world's own artwork: kind, colors and hat as given, standing at cx, gy and facing d.
// The world's creature, its colors, the daylight and the weather are borrowed for the length of the drawing and put
// back exactly (as drawFriendCreature and drawPortrait do). No random number is drawn here. It gives back where the
// middle of its head came to be on the canvas.
float meetCreature(int kind, int pal, int hat, float cx, float gy, int d, float t, bool walking, bool dance, bool shut, float lift) {
  float keepDay = dayAmt; Weather keepWx = weather; int keepKind = petKind; uint8_t keepPal = petPal;
  dayAmt = meetLight(); weather = W_CLEAR; petKind = kind % PK_COUNT; petPal = (uint8_t)(pal % PAL_COUNT);
  Pose P;
  P.cx = cx + (dance ? sinf(t * 4) * 3 : 0); P.gy = gy - lift; P.d = d; P.sy = 1; P.t = t;
  P.ph = t * (petKind == PK_SQUATCH ? 7.0f : 10.0f) * (dance ? 0.8f : 1.0f);
  P.walking = walking; P.sleep = false; P.dance = dance;
  P.blink = shut || fmodf(t * 0.9f, 4.3f) < 0.14f;
  P.bob = dance ? fabsf(sinf(t * 8)) * 5 : walking ? fabsf(sinf(P.ph)) * 3 : sinf(t * 2) * 1.2f;
  bool steps = (walking || dance) && lift < 1;
  P.f1 = steps ? fmaxf(0.0f, sinf(P.ph)) * 3 : 0;
  P.f2 = steps ? fmaxf(0.0f, sinf(P.ph + PI)) * 3 : 0;
  scaleOn(P.cx, P.gy, MEET_SCALE);
  Anchor A = drawCreature(P);
  drawHat(A, d, hat);
  if (dance) {                                           // notes drifting up, as when it dances in the world
    for (int i = 0; i < 2; i++) {
      float p = fmodf(t * 0.5f + i / 2.0f, 1.0f);
      drawNote(A.hx + (i ? 16 : -16) + sinf(p * 6) * 3, A.top - 2 - p * 22, blend({ 96, 140, 240 }, C_WHITE, sinf(p * PI)));
    }
  }
  float head = wX(A.hx);
  scaleOff();
  dayAmt = keepDay; weather = keepWx; petKind = keepKind; petPal = keepPal;
  return head;
}
void meetDrawWho(int who, float gy, unsigned long now) {
  MeetActor& a = meetWho[who];
  float t = nowS + who * 1.37f;                          // each to its own beat, so they do not bob as one
  bool walking = fabsf(a.tx - a.x) > 0.5f;
  float k = 1.0f / (1.0f + meetHopLift(who) / 24.0f);
  float x = clampf(a.x, MEET_X_MIN, MEET_X_MAX);        // (never off the glass, wherever it was told to be)
  fEll(x, gy + 1, 15 * k, 3 * k, meetLit(who ? Col{ 70, 140, 82 } : Col{ 236, 200, 96 }));   // its shadow; a patch of sun under its own
  a.headX = meetCreature(a.pet, a.pal, a.hat, x, gy, a.dir < 0 ? -1 : 1, t, walking, now < a.danceUntil, now < a.shutUntil, meetHopLift(who));
  if (a.pal == PAL_FREE && hash3((int)(nowS * 30), who, 5) < 0.04f)   // Sparkle colors twinkle (without the dice)
    spawnFx(FX_STAR, x + (hash3((int)(nowS * 30), who, 6) - 0.5f) * 30, meetTopY(who) + 4 + hash3((int)(nowS * 30), who, 7) * 24, 0, -10, 0.6f, { 255, 248, 210 });
}
// The picture of what it just did, in a bubble over its head for a couple of seconds
void meetBubble(int who, unsigned long now) {
  const MeetActor& a = meetWho[who];
  if (now >= a.emoteUntil) return;
  float top = meetTopY(who) - meetHopLift(who) - (a.hat ? 12 : 0);           // (clear of its hat)
  float bx = clampf(a.headX, 54, 186), by = fmaxf(top - 13, 57);              // and inside 90% of the radius, wherever it stands
  Col paper = { 250, 250, 252 };
  fCirc(bx + (clampf(a.headX, 30, 210) - bx) * 0.4f, by + 13, 2, paper);
  fEll(bx, by, 13, 11, paper);
  drawMsgIcon(a.emote, bx, by);
}
// What is known of the way to the relay, without words: a WiFi fan whose arcs light one after another while it is
// looking, and the fan greyed with a red bar through it when there is no connection. Nothing when all is well.
void meetLinkIcon(unsigned long now) {
  if (meetLink == MEET_LINK_OK) return;
  const float x = 172, y = 64;
  bool none = meetLink == MEET_LINK_NONE;
  int on = none ? 0 : 1 + (int)((now / 350UL) % 4UL);    // looking: the dot, then one arc more each time
  Col dark = { 40, 44, 76 }, dim = none ? Col{ 150, 152, 170 } : Col{ 96, 100, 122 };
  fCirc(x, y, 15, none ? Col{ 232, 70, 80 } : Col{ 250, 246, 236 });
  fCirc(x, y, 13, dark);
  for (int i = 2; i >= 0; i--) {
    fArc(x, y + 8, 3 + i * 4, 6 + i * 4, 225, 315, i + 2 <= on ? Col{ 250, 246, 236 } : dim);
  }
  fCirc(x, y + 8, 2, on >= 1 ? Col{ 250, 246, 236 } : dim);
  if (none) for (int o = -1; o <= 1; o++) lnThick(x - 8 + o, y + 9, x + 8 + o, y - 9, { 232, 70, 80 });
}

void drawMeet(unsigned long now) {
  meetLayout();
  float k = meetLight();
  // The sky, by day or by night from the clock alone (no weather comes here), with a warm band low down at dawn and dusk
  float dusk = 4 * dayAmt * (1 - dayAmt);
  Col top = blend(blend({ 8, 10, 34 }, { 60, 140, 235 }, dayAmt), { 70, 60, 130 }, dusk * 0.5f);
  Col bot = blend(blend({ 22, 26, 64 }, { 170, 215, 250 }, dayAmt), { 255, 150, 100 }, dusk * 0.6f);
  for (int y = 0; y < 100; y += 5) fRect(0, y, WORLD, 5, blend(top, bot, y / 100.0f));
  if (dayAmt < 0.5f) {                                   // stars, and the moon
    static const uint8_t STAR[9][2] = { { 46, 70 }, { 88, 62 }, { 150, 58 }, { 196, 84 }, { 164, 30 }, { 126, 76 }, { 208, 64 }, { 30, 92 }, { 66, 22 } };
    for (int i = 0; i < 9; i++) dot(STAR[i][0], STAR[i][1], blend(top, { 255, 255, 240 }, 1 - dayAmt * 2));
    fCirc(132, 78, 9, { 236, 236, 214 }); fCirc(136, 75, 8, blend(top, bot, 0.74f));
  } else fCirc(132, 78, 10, blend(bot, { 255, 222, 96 }, clamp01(dayAmt * 2 - 1) * 0.7f + 0.3f));
  // Far trees along the edge of the clearing, then the grass
  Col far = meetLit({ 62, 132, 86 }), grass = meetLit({ 118, 192, 104 }), deep = meetLit({ 98, 174, 94 });
  for (int i = 0; i < 9; i++) fCirc(8 + i * 28, 100 - ((i * 5) % 3) * 3, 17, far);
  fRect(0, 100, WORLD, WORLD - 100, grass);
  fRect(0, 100, WORLD, 2, meetLit({ 150, 214, 120 }));
  fEll(120, 236, 150, 52, deep);
  static const uint8_t TUFT[8][2] = { { 30, 112 }, { 84, 108 }, { 140, 110 }, { 212, 114 }, { 106, 196 }, { 60, 200 }, { 178, 198 }, { 132, 214 } };
  for (int i = 0; i < 8; i++) {
    float x = TUFT[i][0], y = TUFT[i][1];
    if (i % 2) { fCirc(x, y, 2, meetLit(i % 4 == 1 ? Col{ 255, 150, 190 } : Col{ 255, 236, 150 })); dot(x, y, meetLit({ 255, 250, 230 })); }
    else { fTri(x - 3, y, x - 1, y - 5, x, y, far); fTri(x, y, x + 2, y - 6, x + 3, y, far); }
  }
  // The big tree, and the post the flags run to
  Col bark = meetLit({ 112, 76, 50 }), leaf = meetLit({ 54, 140, 84 }), leaf2 = meetLit({ 84, 170, 98 });
  fRR(50, 66, 11, 54, 4, bark);
  fTri(50, 118, 44, 122, 52, 122, bark); fTri(61, 118, 67, 122, 59, 122, bark);
  fCirc(42, 64, 15, leaf); fCirc(72, 62, 15, leaf); fCirc(56, 48, 22, leaf);
  fCirc(50, 42, 11, leaf2); fCirc(68, 54, 8, leaf2);
  fRect(189, 30, 3, 90, bark);
  fCirc(190, 29, 3, meetLit({ 255, 204, 64 }));
  // A string of little flags from the tree to the post, sagging in the middle, where the way home hangs
  static const Col FLAG[5] = { { 236, 64, 100 }, { 255, 194, 77 }, { 96, 196, 120 }, { 96, 200, 255 }, { 250, 246, 236 } };
  Col cord = meetLit({ 60, 50, 60 });
  for (int i = 0; i < 10; i++) {
    float u0 = i / 10.0f, u1 = (i + 1) / 10.0f;
    float x0 = 72 + 118 * u0, x1 = 72 + 118 * u1, y0 = 30 + 28 * u0 * (1 - u0), y1 = 30 + 28 * u1 * (1 - u1);
    ln(x0, y0, x1, y1, cord);
    if (i >= 4 && i <= 5) continue;                      // (room for the sign in the middle)
    fTri(x0 + 2, y0 + 1, x1 - 2, y1 + 1, (x0 + x1) / 2, (y0 + y1) / 2 + 10, meetLit(FLAG[i % 5]));
  }
  // The four things to do, set out on a picnic blanket
  fRR(24, 133, 192, 54, 10, meetLit({ 214, 70, 70 }));
  for (int x = 36; x < 216; x += 24) fRect(x, 134, 8, 52, meetLit({ 236, 150, 140 }));
  for (int y = 142; y < 186; y += 18) fRect(25, y, 190, 6, meetLit({ 236, 150, 140 }));
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    float cx = t.x + t.w / 2.0f, cy = t.y + t.h / 2.0f;
    if (t.id == MT_BACK) {                               // a wooden sign with an arrow: home
      ln(cx - 9, cy - 7, cx - 9, cy - 13, cord); ln(cx + 9, cy - 7, cx + 9, cy - 13, cord);
      fRR(cx - 17, cy - 8, 34, 24, 6, { 96, 62, 40 });
      fRR(cx - 15, cy - 6, 30, 20, 5, { 232, 196, 140 });
      fTri(cx - 10, cy + 4, cx + 1, cy - 4, cx + 1, cy + 12, C_INK);
      fRect(cx, cy + 1, 10, 6, C_INK);
      continue;
    }
    fRR(t.x + 2, t.y + 3, 40, 40, 12, { 120, 40, 48 });   // a plate, and its shadow on the blanket
    fRR(t.x + 2, t.y + 1, 40, 40, 12, C_CREAM);
    scaleOn(cx, cy, 2.0f); drawMsgIcon(MEET_ACTS[t.id - MT_ACT], cx, cy); scaleOff();
  }
  // The creatures: the others first, a little further back, then its own
  static const int8_t BACK[MEET_MAX] = { -4, -1, -5, -2, -6, -3 };
  for (int i = 1; i <= MEET_MAX; i++) if (meetWho[i].used && meetWho[i].shown) meetDrawWho(i, MEET_FEET_Y + BACK[i - 1], now);
  meetDrawWho(0, MEET_FEET_Y + 2, now);
  // A short name under each of the others, for those who can read. The creature is who it is, and many owners
  // cannot read, so names are only there when they are plain: three guests or fewer, a name it or its owner was
  // given (up to seven letters), and no name drawn that would run into another one.
  canvas.setFont(&fonts::Font0);
  char names[MEET_MAX][8]; int nameX[MEET_MAX], nameW[MEET_MAX], nameN = 0, guests = 0;
  for (int i = 1; i <= MEET_MAX; i++) {
    const MeetActor& a = meetWho[i];
    if (!a.used || !a.shown) continue;
    guests++;
    if (a.leaving || nameN >= MEET_MAX) continue;
    char name[17] = "";
    for (int f = 0; f < friendN; f++)                    // (somebody the roster has not told of yet is drawn all the same, without a name)
      if (strcmp(friends[f].id, a.id) == 0) strlcpy(name, friends[f].name[0] ? friends[f].name : friends[f].pname, sizeof(name));
    name[7] = 0;
    if (!name[0]) continue;
    int w = canvas.textWidth(name);
    strlcpy(names[nameN], name, sizeof(names[0]));
    nameW[nameN] = w; nameX[nameN] = ri(clampf(a.x, 26 + w / 2.0f, 213 - w / 2.0f)) - w / 2;
    nameN++;
  }
  for (int i = 0; i < nameN && guests <= 3; i++) {
    bool room = true;
    for (int j = 0; j < nameN; j++) if (j != i && nameX[i] < nameX[j] + nameW[j] + 6 && nameX[j] < nameX[i] + nameW[i] + 6) room = false;
    if (room) textAt(names[i], nameX[i] + nameW[i] / 2, 130, k > 0.6f ? Col{ 30, 70, 44 } : Col{ 214, 236, 214 });
  }
  // Which one is its own, once there is anyone to mix it up with: a little arrow over its head
  bool company = false;
  for (int i = 1; i <= MEET_MAX; i++) if (meetWho[i].used && meetWho[i].shown) company = true;
  if (company && now >= meetWho[0].emoteUntil) {
    float mx = clampf(meetWho[0].headX, 24, 216), my = fmaxf(meetTopY(0) - meetHopLift(0) - (meetWho[0].hat ? 24 : 6), 50);
    fTri(mx - 6, my - 7, mx + 6, my - 7, mx, my + 1, C_INK);
    fTri(mx - 4, my - 6, mx + 4, my - 6, mx, my - 1, C_HONEY);
  }
  for (int i = MEET_MAX; i >= 0; i--) if (meetWho[i].used && meetWho[i].shown) meetBubble(i, now);
  meetLinkIcon(now);
}

void meetTap(float x, float y, unsigned long now) {
  uiUntil = now + MEET_IDLE_MS;
  meetLayout();
  int hit = targetAt(x, y), who = meetAt(x, y);
  if (hit >= 0 && who >= 0 && !meetOnTarget(hit, x, y)) hit = -1;     // under a button, but on a creature: the creature's
  if (hit == MT_BACK && !meetOnTarget(MT_BACK, x, y)) hit = -1;       // (found in review) the way home only on the sign itself: a tap on the sun under it went home
  if (hit == MT_BACK) { leaveMeet(now); return; }
  if (hit >= MT_ACT && hit < MT_ACT + 4) { meetDo(MEET_ACTS[hit - MT_ACT], now); return; }
  if (who > 0) { meetLove(who, now, false); return; }                // somebody else's creature: a heart
  if (who == 0) {                                                      // its own: a little hop
    if (meetWho[0].hopT < 0) { meetWho[0].hopT = 0; meetWho[0].hopH = 9; }
    sfxBoop();
    return;
  }
  if (y < 134) {                                                       // anywhere else in the clearing: come here (as far as the glass goes)
    meetWho[0].tx = clampf(x, MEET_X_MIN, MEET_X_MAX);
    spawnFx(FX_PUFF, meetWho[0].tx, MEET_FEET_Y, 0, -6, 0.5f, C_WHITE);
    meetSoon(now);
  }
}

// ---------- in the world: someone is there ----------
// A little balloon in the corner of the sky, with a face on it and a dot over it for each friend who is in the
// meeting place now (as the last visit to the relay told it). Tap it to go there. It makes no sound, and is not
// there during a game, during hide and seek, while the creature is indoors or asleep, or when the last visit to the
// relay failed (what it said then may no longer be so).
bool meetSignShown() {
  return MEET_ON && netMeetHere > 0 && ui == UI_WORLD && !gameOn && !hideState && !petInside && !petAsleep() && friendFails == 0;
}
void drawMeetSign(unsigned long now) {
  if (!meetSignShown()) { meetSignAt = 0; return; }
  if (!meetSignAt) meetSignAt = now ? now : 1;
  targetsClear();                                        // (the world lists nothing else; this lets the rig hold the balloon to the round-screen rules)
  targetAdd(1, MEET_SIGN_X, MEET_SIGN_Y, TARGET_MIN, TARGET_MIN);
  float x = MEET_SIGN_X + 21.5f, y = MEET_SIGN_Y + 20 + sinf(nowS * 3) * 1.2f;
  Col rim = { 170, 40, 70 }, cord = { 250, 246, 236 };                              // (red, so that it is never taken for the sun)
  ln(x, y + 13, x - 2, y + 17, cord); ln(x - 2, y + 17, x + 1, y + 21, cord);       // its string
  fTri(x - 3, y + 14, x + 3, y + 14, x, y + 10, rim);
  fEll(x, y, 12, 13, rim);
  fEll(x, y, 10.5f, 11.5f, C_BERRY);
  fCirc(x - 5, y - 6, 2.2f, { 255, 150, 176 });                                   // a shine
  fCirc(x - 4, y - 1, 2.2f, C_WHITE); fCirc(x + 4, y - 1, 2.2f, C_WHITE);          // a face
  fCirc(x - 4, y - 1, 1.1f, C_INK); fCirc(x + 4, y - 1, 1.1f, C_INK);
  fRect(x - 3, y + 5, 7, 1, C_WHITE); dot(x - 4, y + 4, C_WHITE); dot(x + 4, y + 4, C_WHITE);
  int n = netMeetHere > 6 ? 6 : netMeetHere;
  for (int i = 0; i < n; i++) {                                                     // how many are there, in an arc over it
    float a = (-90 + (i - (n - 1) / 2.0f) * 24) * PI / 180.0f;
    fCirc(x + cosf(a) * 17, y + sinf(a) * 17.5f, 2.4f, C_INK);
    fCirc(x + cosf(a) * 17, y + sinf(a) * 17.5f, 1.6f, C_HONEY);
  }
}
// (It has to have been there to be seen for a moment: the tap that wakes the creature at night lands on a sky
// with no balloon in it, and must not turn into a trip to the meeting place.)
bool meetSignTap(float x, float y, unsigned long now) {
  if (!meetSignShown() || !meetSignAt || now - meetSignAt < 400) return false;
  if (x < MEET_SIGN_X - TARGET_GAP || x > MEET_SIGN_X + TARGET_MIN - 1 + TARGET_GAP || y < MEET_SIGN_Y - TARGET_GAP || y > MEET_SIGN_Y + TARGET_MIN - 1 + TARGET_GAP) return false;
  enterMeet(now);
  return true;
}
// ---- MEETING PLACE, part C: end ----

// ---- TIC-TAC-TOE, part A (rules and messages): begin ----
// The contract is docs/tictactoe.md. This part is the rules, the messages, what is saved and when the relay is asked.
// Nothing here draws anything: the board on the glass is part B, which calls tttFor, tttTurn, tttLine, tttOffered,
// tttPlay, tttNew and tttWaiting, and says with tttOpen whether the board is up.
TttGame ttt[TTT_MAX];
int tttN = 0;
bool tttOpen = false;              // the board is on the glass. Set and cleared by part B; only read here (see tttWantsRadio)
// (Every function here that takes a game is announced by hand, in the very words of its first line. The Arduino
// build writes an announcement of its own, near the top of the sketch, for any function that has none, and up
// there it does not yet know what a TttGame is. tttFor, tttTurn and tttLine are announced with the type itself.)
// What a toy remembers beside a game, for telling what a move that does not fit is (in memory only; it is not saved).
//   crossed: this toy has just ignored the friend's start because its own stands (both started at once), so the
//            first move of the start that lost may already be on its way here.
//   had:     the kind of the last move taken from the friend, for knowing a late copy of it (0: none).
struct TttNote { uint8_t crossed, had; };
int tttCount(const TttGame& g, int who);
bool tttGoing(const TttGame& g);
uint8_t tttJudge(const TttGame& g);
void tttClear(TttGame& g, uint8_t first);
int tttCoreStart(TttGame& g);
int tttCoreStart(TttGame& g, TttNote& note);
int tttCoreMove(TttGame& g, int square);
int tttCoreGot(TttGame& g, int kind, bool lower);
int tttCoreGot(TttGame& g, TttNote& note, int kind, bool lower);
bool tttSound(const TttGame& g);
void tttChanged(TttGame& g, const TttGame& was);

// ---------- the rules (docs/tictactoe.md, "The rules both toys follow") ----------
// Everything in this first part works on the one game handed to it and on nothing else: no clock, no dice, nothing
// of the toy. So the checks can play two toys against each other, thousands of games, without a toy.
const uint8_t TTT_LINES[8][3] = { { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 }, { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 }, { 0, 4, 8 }, { 2, 4, 6 } };
// How many squares one side has (TTT_MINE or TTT_THEIRS), or with TTT_NONE how many are taken at all
int tttCount(const TttGame& g, int who) {
  int n = 0;
  for (int i = 0; i < 9; i++) if (who == TTT_NONE ? g.sq[i] != TTT_NONE : g.sq[i] == who) n++;
  return n;
}
// A game is going from its start until it is won, lost or drawn. A record that nobody has started, or that was
// called off, has nobody moving first: that is how "no game" is kept.
bool tttGoing(const TttGame& g) { return (g.first == TTT_MINE || g.first == TTT_THEIRS) && g.over == TTT_PLAYING; }
int tttLine(const TttGame& g, int out[3]) {
  for (int l = 0; l < 8; l++) {
    uint8_t a = g.sq[TTT_LINES[l][0]];
    if ((a == TTT_MINE || a == TTT_THEIRS) && g.sq[TTT_LINES[l][1]] == a && g.sq[TTT_LINES[l][2]] == a) {
      if (out) for (int i = 0; i < 3; i++) out[i] = TTT_LINES[l][i];
      return a;
    }
  }
  return 0;
}
// With the same number of squares each, the one who moved first; otherwise the other one; nobody once it is over
int tttTurn(const TttGame& g) {
  if (!tttGoing(g)) return TTT_NONE;
  if (tttCount(g, TTT_MINE) == tttCount(g, TTT_THEIRS)) return g.first;
  return g.first == TTT_MINE ? TTT_THEIRS : TTT_MINE;
}
// What the board says of how it stands: three in a row for either side, or all nine taken
uint8_t tttJudge(const TttGame& g) {
  int who = tttLine(g, nullptr);
  if (who) return who == TTT_MINE ? TTT_WON : TTT_LOST;
  return tttCount(g, TTT_NONE) == 9 ? TTT_DRAW : TTT_PLAYING;
}
// An empty board with this one to move first (TTT_NONE: no game at all). Whose game it is, and its place in the
// queue for room, are not rules and are left alone.
void tttClear(TttGame& g, uint8_t first) {
  memset(g.sq, TTT_NONE, sizeof(g.sq));
  g.first = first; g.over = TTT_PLAYING;
}
// This toy starts a game and moves first. Returns the kind to send: "start over" if one was going, otherwise "new".
int tttCoreStart(TttGame& g) {
  int kind = tttGoing(g) ? MK_TTT_AGAIN : MK_TTT_NEW;
  tttClear(g, TTT_MINE);
  return kind;
}
// The same for a toy that keeps a note beside the game: starting again, it no longer waits for the first move of
// a start it ignored. (What it last took from the friend it still remembers: a late copy of that can yet arrive.)
int tttCoreStart(TttGame& g, TttNote& note) {
  note.crossed = 0;
  return tttCoreStart(g);
}
// This toy takes a square. Returns the kind to send, or 0 when it may not (no game going, not its turn, the square
// taken, no such square), and then nothing has changed.
int tttCoreMove(TttGame& g, int square) {
  if (square < 0 || square > 8 || tttTurn(g) != TTT_MINE || g.sq[square] != TTT_NONE) return 0;
  int kind = tttMoveKind(tttCount(g, TTT_NONE), square);
  g.sq[square] = TTT_MINE;
  g.over = tttJudge(g);
  return kind;
}
// A game message from the friend. lower: this toy's unit number is the lower of the two (when both start at once
// the lower one's start stands). Returns the kind to send back, or 0 for nothing.
//
// One thing here is more than the contract says. By the contract a toy that is told "it is off" only clears its
// game. Played out by the checks (two toys, every order the messages can cross in), that alone can leave two toys
// each waiting for the other for good, with no message lost. The shortest way there, A being the lower unit:
// A starts and takes a square, then starts over; B gets the start and starts over itself; A gets B's "start over"
// and, having an empty board of its own, keeps its own; B gets A's square, which no longer fits, and says "it is
// off"; A clears; B then gets A's "start over" and takes it up. Now B waits for A's first move in a game A no
// longer has. (And if B starts once more before that last step, each ends up waiting for the other's first move.)
// The trouble is always an "it is off" that was sent before its sender took up a newer start, and that then wipes
// that start on one side only. So: a toy told "it is off" while it has a game going says "it is off" back, which
// wipes whatever the other side took up in the meantime, and both are clear. It cannot go back and forth for long:
// an answer is only made by a toy that had a game going, and only a child's start makes one go.
//
// Two more things are told with the note kept beside the game, both about a move that does not fit and yet is no
// sign that the boards have come apart:
//  - Both tapped at once. With no game, the first tap sends the start and the first move together. This toy, the
//    lower unit, keeps its own start and ignores the friend's; the friend's first move is already on its way, and
//    without this it would not fit here, the game would be called off on both toys, and the two children would
//    tap again and have the same thing happen. So after ignoring a "new", one move that does not fit and says no
//    square was taken before it is dropped without a word. The friend, taking up this toy's start, has cleared
//    that move off its own board, so the two are in step.
//  - A late copy. A toy sends its last move again while it waits (see tttAgainTick), and a copy can reach a friend
//    who has the move already and has since started a new game. A move that does not fit, and is the very move
//    last taken from that friend, is such a copy: dropped without a word. (A copy on the board it was made for is
//    told by the repeat test below, and one that fits a new board is taken, as any move made in an old game and
//    landing in a new one is: the next move then puts the two in step or calls the game off.)
int tttCoreGot(TttGame& g, TttNote& note, int kind, bool lower) {
  if (kind == MK_TTT_NEW || kind == MK_TTT_AGAIN) {
    // Did we both start at once? For "new": I move first, they have taken nothing, and it is still going. For
    // "start over": I move first and my board is empty.
    bool both = g.first == TTT_MINE && g.over == TTT_PLAYING &&
                (kind == MK_TTT_NEW ? tttCount(g, TTT_THEIRS) == 0 : tttCount(g, TTT_NONE) == 0);
    note.had = 0;                                        // (nothing sent before their start can still be on its way)
    if (both && lower) {                                 // mine stands: theirs is ignored, and they will take up mine
      // Their first move may be on its way already, and is expected, after a "new" only. A toy sends "new" when
      // it has no game going, so it cannot have had my start yet: it will take mine up, and that move with it.
      // "Start over" does not say as much: the friend may have had my start (an empty board) and started over on
      // purpose, to move first, and then its move stands on its board; dropped here without a word, it would leave
      // the friend waiting on a move this toy never took, and nothing the friend could tap would mend it.
      note.crossed = kind == MK_TTT_NEW;
      return 0;
    }
    note.crossed = 0;
    tttClear(g, TTT_THEIRS);
    return 0;
  }
  if (kind == MK_TTT_VOID) {
    bool was = tttGoing(g);
    note.crossed = 0; note.had = 0;
    tttClear(g, TTT_NONE);
    return was ? MK_TTT_VOID : 0;                        // (see above: said back once, by a toy that had a game going)
  }
  if (kind >= MK_TTT_MOVE && kind < MK_TTT_MOVE + 36) {
    int s = (kind - MK_TTT_MOVE) / 9, q = (kind - MK_TTT_MOVE) % 9;
    // First, is it a repeat? The same message can arrive twice (a toy whose check-in timed out sends its outbox
    // again, and a toy that waits sends its last move again). A move for a square that is already theirs, saying
    // one or two squares fewer than are taken now (modulo 4), is a move this toy already has, before or after its
    // own answer to it: nothing changes.
    // Which of the two it must be is known, and is asked: one fewer if they moved last, two if this toy has
    // answered since. (Asked loosely, "one or two", two toys that start over across each other and then each
    // take the square they took before swallow each other's moves as repeats, and each waits for the other for
    // good: fourteen events with nothing lost and nothing sent twice, which the checks play. Asked this way those
    // moves do not fit, and the game is called off on both toys.)
    if (g.sq[q] == TTT_THEIRS) {
      int n = tttCount(g, TTT_NONE);
      bool theyLast = (n & 1) ? g.first == TTT_THEIRS : g.first == TTT_MINE;   // (the one who moved first made the 1st, 3rd, 5th... move)
      if (((n - s) & 3) == (theyLast ? 1 : 2)) return 0;
    }
    if (tttTurn(g) == TTT_THEIRS && g.sq[q] == TTT_NONE && (tttCount(g, TTT_NONE) & 3) == s) {
      g.sq[q] = TTT_THEIRS;
      g.over = tttJudge(g);
      note.crossed = 0; note.had = (uint8_t)kind;
      return 0;
    }
    if (note.had == kind) return 0;                      // a late copy of the move last taken from them
    // The first move of the start that lost: once. (Only once, and it is not remembered as a move this toy has:
    // should that start of mine never reach the friend, the friend's toy sends its move again, that copy does not
    // fit here, and the VOID it gets is what puts the two right.)
    if (note.crossed && s == 0) { note.crossed = 0; return 0; }
    note.crossed = 0; note.had = 0;
    tttClear(g, TTT_NONE);                               // our two boards have come apart: mine is off, and they are told
    return MK_TTT_VOID;
  }
  return 0;                                              // a game kind this version does not know: dropped quietly
}
// The rules with nothing remembered beside the game (each message judged on the board alone)
int tttCoreGot(TttGame& g, int kind, bool lower) {
  TttNote none = { 0, 0 };
  return tttCoreGot(g, none, kind, lower);
}
// Is this a game kind this version knows what to do with?
bool tttKnown(int kind) { return kind == MK_TTT_NEW || kind == MK_TTT_AGAIN || kind == MK_TTT_VOID || (kind >= MK_TTT_MOVE && kind < MK_TTT_MOVE + 36); }

// ---------- this toy's games ----------
// Game messages go out through the same queue as waves (the outbox), so they travel in "out=" like any message.
// But the mail's list is what remembers a wave that has not gone yet, across a restart, and game messages are not
// in the mail. So they are remembered here until the relay has them (tttOwed, saved with the games): a move made
// away from WiFi and followed by a flat battery still goes out, and the friend's board does not fall behind.
// The first tttQueued of them are in the outbox now, in this order; any others wait for room there. Only an "it
// is off" ever waits: a move or a start for which the outbox has no room is refused instead (the square stays
// empty), and nothing new is taken while one waits, so the order is always kept.
#define TTT_OWED_MAX (MAX_OUTBOX + MAX_FRIENDS)
#define TTT_SAVE_VER 1
#define TTT_POLL_MS  4000UL        // while the board is open the relay is asked this often (counted from when the last asking began)
#define TTT_GAP_MS   2000UL        // and never sooner than this after the last answer came back, so the radio has some quiet
#define TTT_FAST_MS  1000UL        // after a move of its own the next asking follows this soon on the one before
#define TTT_STAY_MS  (20UL * 60000UL)   // the board shuts itself after this long (part B's doing)...
#define TTT_IDLE_MS  180000UL           // ...and after this long without a touch
#define TTT_GRACE_MS 30000UL            // past either of those by this much, the radio is let go whatever the board says
struct TttOwed { char who[7]; uint8_t kind; };
TttOwed tttOwed[TTT_OWED_MAX];
int tttOwedN = 0, tttQueued = 0;
uint32_t tttStamp = 0;             // goes up with everything that happens in any game; a game's own stamp is its last
uint8_t tttFails = 0;              // askings in a row that failed while the board was open
// A start is the one game message a child can send over and over without the friend doing anything, and the relay
// lets a toy send 600 game messages an hour: past that it drops them without a word, and the boards come apart.
// So starts have an allowance here, far below that: twelve in a row, and then one more every ten seconds.
#define TTT_STARTS    12
#define TTT_START_MS  10000UL
uint8_t tttStarts = TTT_STARTS;    // how many starts may be made right now
unsigned long tttStartAt = 0;      // when that count was last added to
// Beside each game, in memory only (a restart forgets it, which costs nothing but a move not sent again):
//   note    what the rules remember for telling a move that does not fit (see TttNote)
//   again   the kind of this toy's last move while it may still be sent again (0: none): see tttAgainTick
//   sends   how many of its three turns to be sent again have come
//   gone    the relay has taken the move itself; at: when
struct TttSide { TttNote note; uint8_t again, sends; bool gone; unsigned long at; };
TttSide tttSide[TTT_MAX];
#define TTT_AGAIN_N 3
const unsigned long TTT_AGAIN_MS[TTT_AGAIN_N] = { 15000UL, 45000UL, 120000UL };   // after the move went: a first time, a second, and a last
bool tttWanted = false;            // the radio was being kept for the board at the last look (tttWatch)
unsigned long tttRadioSince = 0;        // since when the board has been on the glass (0: it is not)

// The radio is kept up for the board, and the relay asked every few seconds, only while all of this holds. The
// board itself is trusted for none of it: a board that forgot to say it had shut, or stayed up past its own
// limits, would otherwise keep the radio on until the battery was flat.
bool tttWantsRadio() {
  if (!TTT_ON || !tttOpen || ui != UI_TTT) return false;                 // the board must really be the screen that is showing
  if (!friendsOn() || !friendKey[0] || petAsleep() || meetBatteryLow()) return false;   // (asleep, nothing is asked: as for waves)
  unsigned long now = millis();
  if (tttRadioSince && now - tttRadioSince > TTT_STAY_MS + TTT_GRACE_MS) return false;
  if (now - lastTouchAt > TTT_IDLE_MS + TTT_GRACE_MS) return false;
  return true;
}
// The next asking, brought forward: something of this toy's is waiting to go, or the board has just opened. Never
// closer than TTT_FAST_MS to the start of the one before, however fast the squares are tapped.
void tttSoon(unsigned long now) {
  unsigned long at = now + 250;
  if (wifiBusy && (long)(at - (wifiStartedAt + TTT_FAST_MS)) < 0) at = wifiStartedAt + TTT_FAST_MS;
  if ((long)(friendNextAt - at) > 0) friendNextAt = at;
}
// An answer has come back and game messages made meanwhile are waiting (and no wave, which goes at once as ever):
// they go straight away, but no closer than TTT_FAST_MS to the start of the asking that has just come back.
unsigned long tttAfterMove(unsigned long now) {
  unsigned long at = wifiStartedAt + TTT_FAST_MS;
  return (long)(at - now) > 0 ? at : now;
}
// When to ask next after an answer, with the board open: TTT_POLL_MS after that asking began, but with some quiet first
unsigned long tttNextAsk(unsigned long now) {
  unsigned long at = wifiStartedAt + TTT_POLL_MS;
  if ((long)(at - (now + TTT_GAP_MS)) < 0) at = now + TTT_GAP_MS;
  return at;
}
// After an asking that failed with the board open: again after 8 seconds, then 12, then every 16 (the meeting
// place's way), where the usual wait would be a minute and more.
unsigned long tttRetryMs() {
  if (tttFails < 200) tttFails++;
  return TTT_POLL_MS * ((tttFails < 3 ? tttFails : 3) + 1UL);
}
void tttAgainTick(unsigned long now);
// Called by netTick on every loop: has the board just opened or shut? (And is a move due to be sent again?)
void tttWatch(unsigned long now) {
  tttAgainTick(now);
  bool up = TTT_ON && tttOpen && ui == UI_TTT;
  if (up && !tttRadioSince) tttRadioSince = now ? now : 1;
  if (!up) tttRadioSince = 0;
  bool want = tttWantsRadio();
  if (want && !tttWanted) {                              // just opened: what the friend did while it was shut, at once
    tttFails = 0;
    tttSoon(now);
  } else if (!want && tttWanted) {                       // just shut: back to the usual wait, unless something is still to go
    tttFails = 0;
    unsigned long usual = now + (friendFails ? friendRetryDelay() : FRIEND_CHECK_S * 1000UL);
    if (!outboxN && (long)(friendNextAt - usual) < 0) friendNextAt = usual;
  }
  tttWanted = want;
}

TttIn netTtt[TTT_IN_MAX];
volatile int netTttN = 0;
char netTttLost[MAX_FRIENDS][8];
volatile int netTttLostN = 0;
void tttSave();
// A unit's name as this part will keep it and send to it: one to six letters or digits (the relay's are six)
bool tttIdOk(const char* id) {
  if (!id) return false;
  int n = 0;
  for (; id[n]; n++) if (n >= 6 || !((id[n] >= '0' && id[n] <= '9') || (id[n] >= 'A' && id[n] <= 'Z') || (id[n] >= 'a' && id[n] <= 'z'))) return false;
  return n >= 1;
}
// How many things in the outbox are waves and visits (and not game messages): what the notes on the Friends screens are about
int outboxWaves() {
  int n = 0;
  for (int i = 0; i < outboxN; i++) if (!isTtt(outbox[i].kind)) n++;
  return n;
}
// Those that wait for room go into the outbox, oldest first, as far as there is room. True: something went in.
bool tttFlush() {
  bool any = false;
  while (tttQueued < tttOwedN && outboxN < MAX_OUTBOX) {
    // (Safe while a request is running, as in outboxPut: that request only sends what was waiting when it began.)
    memset(&outbox[outboxN], 0, sizeof(outbox[0]));
    strlcpy(outbox[outboxN].who, tttOwed[tttQueued].who, sizeof(outbox[0].who));
    outbox[outboxN].kind = tttOwed[tttQueued].kind;
    outboxN = outboxN + 1;
    tttQueued++;
    any = true;
  }
  return any;
}
// Can a move or a start be taken now? Only if it can go into the outbox this moment.
bool tttRoom() { return tttQueued == tttOwedN && tttOwedN < TTT_OWED_MAX && outboxN < MAX_OUTBOX; }
// One game message for a friend. No row in the mail, no XP, no note on the screen. The caller saves.
void tttSend(const char* who, int kind, unsigned long now) {
  if (tttOwedN >= TTT_OWED_MAX) return;                  // (cannot be: a move asks tttRoom first, and "it is off" is owed once a friend)
  memset(&tttOwed[tttOwedN], 0, sizeof(tttOwed[0]));
  strlcpy(tttOwed[tttOwedN].who, who, sizeof(tttOwed[0].who));
  tttOwed[tttOwedN].kind = (uint8_t)kind;
  tttOwedN++;
  if (tttFlush()) { tttSoon(now); friendAskAt = now ? now : 1; }      // it goes within about a second, as a wave goes at once
}
// "It is off" for a friend. It always gets a place (it may have to wait for room in the outbox), because a toy
// that cleared its game without saying so would leave the friend waiting. If the last thing still owed to that
// friend is already an "it is off", a second one straight after it would say no more, and is not sent.
void tttSendVoid(const char* who, unsigned long now) {
  for (int i = tttOwedN - 1; i >= 0; i--) {
    if (strncmp(tttOwed[i].who, who, sizeof(tttOwed[0].who) - 1) != 0) continue;
    if (tttOwed[i].kind == MK_TTT_VOID) return;
    break;
  }
  tttSend(who, MK_TTT_VOID, now);
}
// The relay has taken the first n game messages that were in the outbox: they are no longer owed. If one of them
// is the last move of a game, the count to sending it again begins now.
void tttSent(int n, unsigned long now) {
  if (n > tttQueued) n = tttQueued;
  if (n <= 0) return;
  for (int i = 0; i < n; i++) {
    TttGame* g = tttFor(tttOwed[i].who, false);
    if (!g) continue;
    TttSide& sd = tttSide[g - ttt];
    if (sd.again && sd.again == tttOwed[i].kind && !sd.gone) { sd.gone = true; sd.at = now; }
  }
  for (int i = n; i < tttOwedN; i++) tttOwed[i - n] = tttOwed[i];
  tttOwedN -= n; tttQueued -= n;
  tttSave();
}
// The last move again, while the friend is waited for. An answer from the relay that is lost on its way takes the
// messages in it with it for good, and then each toy waits for the other: this one for the friend's answer, the
// friend for a move it never got. No child would know to start over. So when this toy's move has gone to the
// relay and nothing has come of the friend since, the same move goes again after 15 seconds, after 45, and a last
// time after 2 minutes. A friend that has the move ignores it (the repeat test, or a late copy); one that does
// not takes it, and it fits, because nothing else has changed on that board. The move that ends a game is sent
// again like any other: the friend may never have seen how it ended.
// It rides the next ordinary visit to the relay, whenever that is: nothing is hurried and the radio is not kept
// for it. A turn that falls when the outbox has no room, when a copy is still waiting to go, or when the friend
// is no longer in the list, is let pass. Anything that changes the game ends it: the friend's next move, a start
// by either, a VOID, this toy's own next move (which is then the one sent again). A move of the friend's that is
// only a repeat changes nothing and ends nothing: the friend may be sending again because it lacks this very move.
void tttAgainTick(unsigned long now) {
  for (int i = 0; i < tttN; i++) {
    TttSide& sd = tttSide[i];
    if (!sd.again || !sd.gone || sd.sends >= TTT_AGAIN_N) continue;
    if ((long)(now - (sd.at + TTT_AGAIN_MS[sd.sends])) < 0) continue;
    sd.sends++;                                          // this turn has come, whether or not it can be taken
    bool listed = false;
    for (int f = 0; f < friendN && !listed; f++) listed = strcmp(friends[f].id, ttt[i].id) == 0 && tttOffered(f);
    bool waiting = false;
    for (int o = 0; o < tttOwedN && !waiting; o++) waiting = tttOwed[o].kind == sd.again && strcmp(tttOwed[o].who, ttt[i].id) == 0;
    if (!listed || waiting || !tttRoom()) continue;
    memset(&tttOwed[tttOwedN], 0, sizeof(tttOwed[0]));
    strlcpy(tttOwed[tttOwedN].who, ttt[i].id, sizeof(tttOwed[0].who));
    tttOwed[tttOwedN].kind = sd.again;
    tttOwedN++;
    tttFlush();                                          // (into the outbox, and no more: see above)
    tttSave();
  }
}

// What is saved (the settings store, key "ttt", written when a game or what is owed changes; nothing is written
// until the first game message is sent or comes in):
//   1 byte   TTT_SAVE_VER
//   1 byte   how many games (0 to TTT_MAX), then for each, 24 bytes: the friend's unit (8, zero-filled after the
//            name), nine squares, who moved first, how it stands, the not-looked-at mark, its stamp (4, low byte first)
//   1 byte   how many game messages are still owed (0 to TTT_OWED_MAX), then for each, 8 bytes: who for (7), the kind
// Read back at start-up, it is believed only if every byte of it makes sense (tttLoad); anything else, and the toy
// starts with no games, which costs a game and nothing more.
#define TTT_SAVE_GAME 24
#define TTT_SAVE_MAX (3 + TTT_MAX * TTT_SAVE_GAME + TTT_OWED_MAX * 8)
#define TTT_ROOM 12                // entries the settings store must have to spare before the games may be written (the block is 9 at its largest)
void tttSave() {
  if (noSaves) return;
  if (prefs.freeEntries() < NVS_SPARE + TTT_ROOM) return;                  // nearly full: the games keep to memory, like the diary (the settings that matter more are not squeezed)
  uint8_t buf[TTT_SAVE_MAX];
  size_t n = 0;
  buf[n++] = TTT_SAVE_VER;
  buf[n++] = (uint8_t)tttN;
  for (int i = 0; i < tttN; i++) {
    const TttGame& g = ttt[i];
    memset(buf + n, 0, 8); memcpy(buf + n, g.id, strnlen(g.id, 6)); n += 8;
    memcpy(buf + n, g.sq, 9); n += 9;
    buf[n++] = g.first; buf[n++] = g.over; buf[n++] = g.fresh ? 1 : 0;
    for (int b = 0; b < 4; b++) buf[n++] = (uint8_t)(g.stamp >> (8 * b));
  }
  buf[n++] = (uint8_t)tttOwedN;
  for (int i = 0; i < tttOwedN; i++) {
    memset(buf + n, 0, 7); memcpy(buf + n, tttOwed[i].who, strnlen(tttOwed[i].who, 6)); n += 7;
    buf[n++] = tttOwed[i].kind;
  }
  prefs.putBytes("ttt", buf, n);
}
// A unit's name as it may stand in what is saved: one to "most" letters or digits, then nothing but zeros
static bool tttNameOk(const uint8_t* p, int room, int most) {
  int len = 0;
  while (len < room && p[len]) len++;
  if (len < 1 || len > most) return false;
  for (int i = 0; i < len; i++) if (!((p[i] >= '0' && p[i] <= '9') || (p[i] >= 'A' && p[i] <= 'Z') || (p[i] >= 'a' && p[i] <= 'z'))) return false;
  for (int i = len; i < room; i++) if (p[i]) return false;
  return true;
}
// Is this a board that a game played by the rules could have come to? Squares are squares, the one who moved first
// has as many as the other or one more, how it stands is what the squares say, and "no game" is an empty board.
bool tttSound(const TttGame& g) {
  for (int i = 0; i < 9; i++) if (g.sq[i] > TTT_THEIRS) return false;
  if (g.first > TTT_THEIRS || g.over > TTT_DRAW || g.fresh > 1) return false;
  int mine = tttCount(g, TTT_MINE), theirs = tttCount(g, TTT_THEIRS);
  if (g.first == TTT_NONE) return mine + theirs == 0 && g.over == TTT_PLAYING;
  int ahead = g.first == TTT_MINE ? mine - theirs : theirs - mine;
  if (ahead != 0 && ahead != 1) return false;
  if (g.over != tttJudge(g)) return false;
  // (three in a row for both at once cannot be played; nor can a win by the side that did not move last)
  int lines[3] = { 0, 0, 0 };
  for (int l = 0; l < 8; l++) { uint8_t a = g.sq[TTT_LINES[l][0]]; if (a != TTT_NONE && g.sq[TTT_LINES[l][1]] == a && g.sq[TTT_LINES[l][2]] == a) lines[a]++; }
  if (lines[TTT_MINE] && lines[TTT_THEIRS]) return false;
  bool lastMine = (g.first == TTT_MINE) == (ahead == 1);
  if (lines[TTT_MINE] && !lastMine) return false;
  if (lines[TTT_THEIRS] && lastMine) return false;
  return true;
}
// Start-up: the saved games, if they are there and sound, and what was still owed goes back in the queue. Called
// after outboxFromLedger(), which has put back the waves that were owed.
void tttLoad() {
  tttN = 0; tttOwedN = 0; tttQueued = 0; tttStamp = 0;
  memset(ttt, 0, sizeof(ttt)); memset(tttOwed, 0, sizeof(tttOwed)); memset(tttSide, 0, sizeof(tttSide));
  if (!TTT_ON) return;
  if (!prefs.isKey("ttt")) return;                       // (nothing saved yet: no game has been played on this toy)
  size_t have = prefs.getBytesLength("ttt");
  uint8_t buf[TTT_SAVE_MAX];
  if (have < 3 || have > sizeof(buf) || prefs.getBytes("ttt", buf, have) != have) return;
  if (buf[0] != TTT_SAVE_VER || buf[1] > TTT_MAX) return;
  size_t gamesEnd = 2 + (size_t)buf[1] * TTT_SAVE_GAME;
  if (have < gamesEnd + 1 || buf[gamesEnd] > TTT_OWED_MAX || have != gamesEnd + 1 + (size_t)buf[gamesEnd] * 8) return;
  TttGame got[TTT_MAX]; TttOwed owed[TTT_OWED_MAX];
  memset(got, 0, sizeof(got)); memset(owed, 0, sizeof(owed));
  uint32_t top = 0;
  for (int i = 0; i < buf[1]; i++) {
    const uint8_t* p = buf + 2 + i * TTT_SAVE_GAME;
    if (!tttNameOk(p, 8, 6)) return;
    TttGame& g = got[i];
    memcpy(g.id, p, 6);
    memcpy(g.sq, p + 8, 9);
    g.first = p[17]; g.over = p[18]; g.fresh = p[19];
    g.stamp = (uint32_t)p[20] | ((uint32_t)p[21] << 8) | ((uint32_t)p[22] << 16) | ((uint32_t)p[23] << 24);
    if (!tttSound(g)) return;
    for (int j = 0; j < i; j++) if (strcmp(got[j].id, g.id) == 0) return;           // one game a friend
    if (g.stamp > top) top = g.stamp;
  }
  for (int i = 0; i < buf[gamesEnd]; i++) {
    const uint8_t* p = buf + gamesEnd + 1 + i * 8;
    if (!tttNameOk(p, 7, 6) || !tttKnown(p[7])) return;
    memcpy(owed[i].who, p, 6);
    owed[i].kind = p[7];
  }
  tttN = buf[1]; memcpy(ttt, got, sizeof(ttt));
  tttOwedN = buf[gamesEnd]; memcpy(tttOwed, owed, sizeof(tttOwed));
  tttStamp = top;
  tttFlush();                                            // (like the waves put back just before, they go with the next visit to the relay)
}
// The gift-wrap reset has just emptied the settings store: the games go with it
void tttWipe() {
  tttN = 0; tttOwedN = 0; tttQueued = 0; tttStamp = 0;
  memset(ttt, 0, sizeof(ttt)); memset(tttOwed, 0, sizeof(tttOwed)); memset(tttSide, 0, sizeof(tttSide));
}

bool tttOffered(int friendIdx) {
  return TTT_ON && friendIdx >= 0 && friendIdx < friendN && friends[friendIdx].card && friends[friendIdx].games >= 1;
}
// The game with that friend. make: if there is none, an empty record is started for it (no game yet: nobody moves
// first). With all the places taken the one least recently played in makes room; a record nobody ever started goes
// before any real game, and the game that is on the glass right now never goes.
TttGame* tttFor(const char* id, bool make) {
  if (!id || !id[0]) return nullptr;
  for (int i = 0; i < tttN; i++) if (strcmp(ttt[i].id, id) == 0) return &ttt[i];
  if (!make || !tttIdOk(id)) return nullptr;
  int at = -1;
  if (tttN < TTT_MAX) at = tttN++;
  else {
    const char* shown = (tttOpen && ui == UI_TTT && friendSel >= 0 && friendSel < friendN) ? friends[friendSel].id : "";
    for (int pass = 0; pass < 2 && at < 0; pass++)       // first among the records that hold no game, then among them all
      for (int i = 0; i < tttN; i++) {
        if (strcmp(ttt[i].id, shown) == 0 || (pass == 0 && ttt[i].first != TTT_NONE)) continue;
        if (at < 0 || ttt[i].stamp < ttt[at].stamp) at = i;
      }
    if (at < 0) return nullptr;                          // (cannot be: at most one record is the one on the glass)
  }
  memset(&ttt[at], 0, sizeof(ttt[0]));
  memset(&tttSide[at], 0, sizeof(tttSide[0]));           // (what was remembered beside the game that stood here goes with it)
  strlcpy(ttt[at].id, id, sizeof(ttt[0].id));
  ttt[at].stamp = ++tttStamp;
  return &ttt[at];
}
// When both start at once the lower unit number's start stands. Both toys must come to the same answer, so the
// two names are compared the same way on both, whatever case the relay hands them on in.
bool tttLower(const char* id) {
  const char* a = unitId;
  for (; *a && *id; a++, id++) {
    char x = (*a >= 'a' && *a <= 'z') ? (char)(*a - 32) : *a, y = (*id >= 'a' && *id <= 'z') ? (char)(*id - 32) : *id;
    if (x != y) return x < y;
  }
  return !*a && *id;                                     // (the shorter of two that begin alike; never both of two toys)
}
// Something has happened in a game: it is marked as not looked at yet, moved to the back of the queue for room,
// counted in the diary if it has just ended (once: a game ends once), and saved.
void tttChanged(TttGame& g, const TttGame& was) {
  g.fresh = 1;
  g.stamp = ++tttStamp;
  tttSide[&g - ttt].again = 0;                           // whatever move was being sent again: no longer (tttPlay names the new one)
  if (tttGoing(was) && g.first != TTT_NONE && g.over != TTT_PLAYING) happened(EV_TTT, g.over, g.id);
  tttSave();
}
bool tttPlay(int square, unsigned long now) {
  if (!tttOffered(friendSel) || !tttRoom()) return false;                 // (no room in the outbox: the move is not made)
  TttGame* g = tttFor(friends[friendSel].id, false);
  if (!g) return false;
  TttGame was = *g;
  int kind = tttCoreMove(*g, square);
  if (!kind) return false;
  tttSend(g->id, kind, now);
  tttChanged(*g, was);
  TttSide& sd = tttSide[g - ttt];
  sd.again = (uint8_t)kind; sd.sends = 0; sd.gone = false;                 // sent again, should nothing come of the friend (tttAgainTick)
  return true;
}
bool tttNew(unsigned long now) {
  if (!tttOffered(friendSel) || !tttRoom()) return false;
  unsigned long more = (now - tttStartAt) / TTT_START_MS;                  // the allowance of starts fills up again with time
  if (more) { tttStarts = (uint8_t)(more + tttStarts > TTT_STARTS ? TTT_STARTS : more + tttStarts); tttStartAt += more * TTT_START_MS; }
  if (!tttStarts) return false;                                            // (tapped far faster than any game is played: not this time)
  TttGame* g = tttFor(friends[friendSel].id, true);
  if (!g) return false;
  tttStarts--;
  TttGame was = *g;
  tttSend(g->id, tttCoreStart(*g, tttSide[g - ttt].note), now);
  tttChanged(*g, was);
  return true;
}
// A game message has come in (friendResults hands them over in the order they arrived). One from a unit that is
// not in the friends list, or of a kind this version does not know, is dropped.
void tttArrive(const char* from, int kind, unsigned long now) {
  if (!TTT_ON || !tttIdOk(from) || !tttKnown(kind)) return;
  bool known = false;
  for (int i = 0; i < friendN && !known; i++) known = strcmp(friends[i].id, from) == 0;
  if (!known) return;
  TttGame* g = tttFor(from, kind == MK_TTT_NEW || kind == MK_TTT_AGAIN);
  if (!g) {                                              // no game with them here (never one, or it made room for another)
    if (kind != MK_TTT_VOID) { tttSendVoid(from, now); tttSave(); }      // a move for a game this toy does not have: it does not fit
    return;
  }
  TttGame was = *g;
  int back = tttCoreGot(*g, tttSide[g - ttt].note, kind, tttLower(from));
  if (back) tttSendVoid(from, now);
  if (memcmp(was.sq, g->sq, sizeof(was.sq)) != 0 || was.first != g->first || was.over != g->over) tttChanged(*g, was);
  else if (back) tttSave();
}
// The answer the game messages came in had more of them than there was room to keep (it would take a relay that
// hands over everything at once, and a long absence). Rather than play on with some missing, the game with each
// friend whose message was let go is called off, and the friend told.
void tttLostTrack(const char* from, unsigned long now) {
  if (!TTT_ON || !tttIdOk(from)) return;
  bool known = false;
  for (int i = 0; i < friendN && !known; i++) known = strcmp(friends[i].id, from) == 0;
  if (!known) return;
  TttGame* g = tttFor(from, false);
  tttSendVoid(from, now);
  if (g) memset(&tttSide[g - ttt].note, 0, sizeof(TttNote));
  if (g && g->first != TTT_NONE) { TttGame was = *g; tttClear(*g, TTT_NONE); tttChanged(*g, was); }
  else tttSave();
}
int tttWaiting() {
  int n = 0;
  for (int i = 0; i < tttN; i++) if (ttt[i].fresh && tttTurn(ttt[i]) == TTT_MINE) n++;
  return n;
}
// ---- TIC-TAC-TOE, part A (rules and messages): end ----

// (Between the two parts of tic-tac-toe. Nothing goes here: it keeps the two blocks apart, so that two people can
// work on them at the same time.)

// ---- TIC-TAC-TOE, part B (the board): begin ----
// The board on the glass, the ways to it (a third picture button on a friend's page, and a small picture in the
// world when a game is waiting for this toy's move) and the ways out. The rules, the messages and what is kept are
// part A's: nothing here changes a game except through tttPlay() and tttNew(), and through the "fresh" mark, which
// looking at a game clears.

#define TTT_IDLE_MS   180000UL         // it goes home by itself after this long without a touch (by the cards' own clock, uiUntil)
#define TTT_STAY_MS   (20UL * 60000UL) // and after this long whatever happens (a finger resting on the glass would hold it open, and the radio on)
#define TTT_AGAIN_MS  3000UL           // "start over" during a game: the second tap has to come within this
#define TTT_END_MS    1500UL           // a game has just ended: for this long a tap on a square starts nothing (the last move's second tap would wipe the board before it was seen)
#define TTT_X         54               // the board: three by three squares of a fingertip each, as high up as 90% of the radius lets
#define TTT_Y         34               // nine such squares go, which leaves the two buttons their row underneath
#define TTT_CELL      TARGET_MIN
#define TTT_SIGN_X    98               // in the world: the box of the small picture that says a game is waiting (44 by 44, top middle:
#define TTT_SIGN_Y    16               // between the meeting place's balloon and the envelope, above everything that walks or stands)
enum TttItem { TT_SQ = 1, TT_BACK = TT_SQ + 9, TT_AGAIN };   // TT_SQ + 0..8: the squares, rows from the top, left to right
const Col TTT_BG = { 30, 34, 60 };                           // the night blue of the Friends pages
const Col TTT_BLUE = { 70, 110, 220 }, TTT_SKY = { 206, 222, 250 };   // the friend's squares: a blue rim, a pale blue middle (its own: honey and cream)

char tttWith[8] = "";                  // whose game is on the board, by id: the list can be refreshed, and its order change, while it is open
bool tttFromPage = false;              // it was opened from that friend's page, so the way back leads there
unsigned long tttSince = 0;            // when it was opened
unsigned long tttPopAt = 0;            // a face is popping into a square since then (0: none)
int8_t tttPopSq = -1;                  // and which square
unsigned long tttNoAt = 0;             // "not yet": the board is shaking its head since then (0: it is not)
unsigned long tttArmAt = 0;            // "start over" was tapped once during a game at this time, and waits for its second tap (0: it does not)
unsigned long tttEndAt = 0;            // the game on the board ended, here and now, at this time: the little show runs from it (0: no show)
uint8_t tttSeen[9];                    // the squares as the last look had them: a new face of the friend's is its move arriving
uint8_t tttSeenOver = TTT_PLAYING;     // and how the game stood
unsigned long tttSignAt = 0;           // in the world: since when the small picture has been there (0: it is not)

// (Said ahead of themselves, as everything is here that takes a game: the Arduino IDE writes its own line of this
// kind for any function that has none, and puts it near the top of the sketch, where a TttGame is not yet known.)
static inline int tttSq(const TttGame* g, int q);
static inline int tttEnded(const TttGame* g);
static inline int tttMove(const TttGame* g);
void tttLook(const TttGame* g);

// A game's squares and its end, whatever bytes are in it: anything that is not one of the values there are counts as
// an empty square, or as a game still going
static inline int tttSq(const TttGame* g, int q) {
  if (!g || q < 0 || q > 8) return TTT_NONE;
  return g->sq[q] == TTT_MINE ? TTT_MINE : g->sq[q] == TTT_THEIRS ? TTT_THEIRS : TTT_NONE;
}
static inline int tttEnded(const TttGame* g) {
  return g && (g->over == TTT_WON || g->over == TTT_LOST || g->over == TTT_DRAW) ? (int)g->over : (int)TTT_PLAYING;
}
static inline int tttMove(const TttGame* g) {            // whose move: TTT_MINE, TTT_THEIRS, or TTT_NONE (no game, not begun, over)
  int t = g ? tttTurn(*g) : (int)TTT_NONE;
  return t == TTT_MINE || t == TTT_THEIRS ? t : (int)TTT_NONE;
}
// The friend whose game is on the board, as an index into friends[]: -1 when that friend is no longer in the list,
// or can no longer play
int tttFriend() {
  if (!TTT_ON || !relayUrl[0] || !tttWith[0]) return -1;
  for (int i = 0; i < friendN; i++) if (strcmp(friends[i].id, tttWith) == 0) return tttOffered(i) ? i : -1;
  return -1;
}
void tttLook(const TttGame* g) {                         // the board as it stands is the board that has been seen
  for (int q = 0; q < 9; q++) tttSeen[q] = (uint8_t)tttSq(g, q);
  tttSeenOver = (uint8_t)tttEnded(g);
}

// ---------- the ways in ----------
// The third picture button on a friend's page: only for a friend who can play
bool tttButtonShown() { return TTT_ON && relayUrl[0] && friendN > 0 && tttOffered(friendSel % friendN); }
// The game with the friend whose page is showing is waiting for this toy's move
bool tttButtonMyMove() {
  if (!tttButtonShown()) return false;
  return tttMove(tttFor(friends[friendSel % friendN].id, false)) == TTT_MINE;
}
// A little board: nine squares, a few of them taken. dotted: with the red dot that says "your move".
void tttLittleBoard(float x, float y, float cell, float gap, bool dotted) {
  static const uint8_t TAKEN[9] = { TTT_MINE, TTT_NONE, TTT_THEIRS, TTT_NONE, TTT_MINE, TTT_NONE, TTT_THEIRS, TTT_NONE, TTT_NONE };
  float step = cell + gap, x0 = x - step - cell / 2.0f, y0 = y - step - cell / 2.0f;
  for (int q = 0; q < 9; q++)
    fRR(x0 + (q % 3) * step, y0 + (q / 3) * step, cell, cell, 2, TAKEN[q] == TTT_MINE ? C_HONEY : TAKEN[q] == TTT_THEIRS ? TTT_BLUE : Col{ 196, 190, 204 });
  if (dotted) { float dx = x + step + cell / 2.0f + 1, dy = y - step - cell / 2.0f - 1; fCirc(dx, dy, 6, C_CREAM); fCirc(dx, dy, 4.5f, C_ALERT); }
}
void drawTttButton(const Target& t) {
  float x = t.x + t.w / 2.0f, y = t.y + t.h / 2.0f;
  bool mine = tttButtonMyMove();
  fRR(t.x + 2, t.y + 2, t.w - 4, t.h - 4, 11, C_CREAM);
  tttLittleBoard(x, y + (mine ? sinf(nowS * 5) * 1.5f : 0), 9, 2, mine);     // waiting for its move: the dot, and the board bobs
}

// Whose game the small picture in the world stands for, as an index into friends[]: the one most lately played in
// of those that are waiting for this toy's move and have not been looked at. -1 for none.
int tttSignFriend() {
  int best = -1; uint32_t bestStamp = 0;
  for (int i = 0; i < tttN && i < TTT_MAX; i++) {
    const TttGame& g = ttt[i];
    if (!g.fresh || tttMove(&g) != TTT_MINE || (best >= 0 && g.stamp < bestStamp)) continue;
    for (int f = 0; f < friendN; f++)
      if (strncmp(friends[f].id, g.id, sizeof(g.id)) == 0 && tttOffered(f)) { best = f; bestStamp = g.stamp; break; }
  }
  return best;
}
// A small board bobbing at the top of the sky while a game is waiting for this toy's move. Tap it to go to that
// game. It makes no sound, and is not there during the hop game, during hide and seek, or while the creature is
// indoors or asleep (as the meeting place's balloon is not).
bool tttSignShown() {
  return TTT_ON && ui == UI_WORLD && !gameOn && !hideState && !petInside && !petAsleep() && relayUrl[0] && tttWaiting() > 0 && tttSignFriend() >= 0;
}
// However the board was left (a card opened over it by a serial key, anything that only changed the screen), part A
// must stop asking the relay every few seconds. Every way out that is meant goes through leaveTtt(); this catches
// the rest. It is asked from the world's drawing, which every screen that can come up over the board goes through
// (the menu and the cards are drawn over the world), and from a tap in the world.
static inline void tttShutWatch() { if (tttOpen && ui != UI_TTT) tttOpen = false; }
void drawTttSign(unsigned long now) {
  tttShutWatch();
  if (!tttSignShown()) { tttSignAt = 0; return; }
  if (!tttSignAt) tttSignAt = now ? now : 1;
  if (!meetSignShown()) targetsClear();                  // (the balloon, when it is there, has listed itself just before: both are held to the round-screen rules)
  targetAdd(2, TTT_SIGN_X, TTT_SIGN_Y, TARGET_MIN, TARGET_MIN);
  float x = TTT_SIGN_X + 21.5f, y = TTT_SIGN_Y + 23 + sinf(nowS * 3 + 1) * 1.2f;
  fRR(x - 16, y - 16, 32, 32, 8, C_INK);                 // a dark rim, so that it stands out from any sky
  fRR(x - 14.5f, y - 14.5f, 29, 29, 7, C_CREAM);
  tttLittleBoard(x, y, 7, 2, true);
}
// (It has to have been there to be seen for a moment, as the balloon has: the tap that wakes the creature at night
// lands on a sky with no picture in it.)
bool tttSignTap(float x, float y, unsigned long now) {
  tttShutWatch();
  if (!tttSignShown() || !tttSignAt || now - tttSignAt < 400) return false;
  if (x < TTT_SIGN_X - TARGET_GAP || x > TTT_SIGN_X + TARGET_MIN - 1 + TARGET_GAP || y < TTT_SIGN_Y - TARGET_GAP || y > TTT_SIGN_Y + TARGET_MIN - 1 + TARGET_GAP) return false;
  friendSel = tttSignFriend();
  enterTtt(now);
  return true;
}

// ---------- coming and going ----------
void tttBegin(unsigned long now) {
  tttOpen = true;
  tttSince = now;
  tttPopAt = tttNoAt = tttArmAt = tttEndAt = 0; tttPopSq = -1;
  tttWith[0] = 0;
  if (relayUrl[0] && friendN > 0) strlcpy(tttWith, friends[friendSel % friendN].id, sizeof(tttWith));
  TttGame* g = tttFor(tttWith, false);
  tttLook(g);
  // A game that ended while nobody was looking (the friend's last move came in) is shown ending now
  if (g && g->fresh && tttEnded(g) != TTT_PLAYING) tttSeenOver = TTT_PLAYING;
  if (g) g->fresh = 0;
}
void enterTtt(unsigned long now) {
  if (!TTT_ON || ui == UI_TTT || gameOn || napping || meetBatteryLow()) return;
  if (!tttButtonShown()) return;                         // nobody selected who can play
  friendSel = friendSel % friendN;
  tttFromPage = ui == UI_FRIENDS;
  ui = UI_TTT; uiUntil = now + TTT_IDLE_MS;              // left alone, the cards' own clock sends it home after three minutes
  stayUp(now);                                           // after bedtime: this keeps it up, as any touch does
  tttBegin(now);
  beep(659, 40); beep(784, 60);
}
// Away from the board, by any way out: back to the friend's page if it was opened from there, and home to the world
// if not, or if it was left alone (a page nobody is looking at is no place to wait). The game is kept as it is.
void leaveTtt(unsigned long now) {
  tttOpen = false;
  tttArmAt = 0;
  if (ui != UI_TTT) return;
  bool alone = (long)(now - uiUntil) > 0;
  if (tttFromPage && !alone && tttFriend() >= 0) { ui = UI_FRIENDS; uiUntil = now + 60000; }
  else ui = UI_WORLD;
  tttFromPage = false;
}

// ---------- the end of a game ----------
// All of it kind. A win: confetti, hearts and the happy tune. A loss: a small sigh, and a heart for the one who lost
// (the picture adds a pat on the back). A draw: a shrug, and a few stars for both.
void tttShow(int over, unsigned long now) {
  tttEndAt = now ? now : 1;
  if (over == TTT_WON) {
    confetti(120, 96);
    for (int i = 0; i < 5; i++) spawnFx(FX_HEART, 34 + random(-10, 11), 96, random(-10, 11), -32, 1.2f, { 236, 64, 100 });
    sfxJingle();
  } else if (over == TTT_LOST) {
    spawnFx(FX_HEART, 34, 96, 0, -22, 1.6f, { 236, 64, 100 });
    beep(494, 110); beep(415, 200);
  } else {
    burst(FX_STAR, 34, 100, 3, { 255, 226, 110 }); burst(FX_STAR, 205, 100, 3, { 255, 226, 110 });
    beep(523, 70); beep(587, 70); beep(523, 110);
  }
}

void updateTtt(float dt, unsigned long now) {
  (void)dt;
  if (!tttOpen) tttBegin(now);                           // (the screen was set without asking: open it properly all the same)
  // Left alone, it goes home after three minutes. That is the cards' own clock (uiUntil), which enterTtt sets and
  // every touch here sets again; whatever sends a card home when its time is up sends this one home with leaveTtt.
  if (tp.down) uiUntil = now + TTT_IDLE_MS;
  // It also goes home, and all the way home, when the friend is no longer in the list or can no longer play; when
  // the battery is about to give out; for an update that has been told to go in now; at bedtime, once nobody has
  // touched it for 20 seconds (a touch after bedtime keeps it up ten minutes, as everywhere); and after twenty
  // minutes whatever happens.
  int fi = tttFriend();
  bool bedtime = isBedtime() && now > awakeUntil && (long)(now - (uiUntil - TTT_IDLE_MS)) > 20000L;
  bool longStay = now - tttSince > TTT_STAY_MS;
  if (fi < 0 || meetBatteryLow() || (otaState == 1 && otaInstallNow) || bedtime || longStay) { tttFromPage = false; leaveTtt(now); return; }
  friendSel = fi;                                        // (part A plays "with the friend now selected": that is always the one on the board)
  TttGame* g = tttFor(tttWith, false);
  if (g) g->fresh = 0;                                   // it is being looked at
  for (int q = 0; q < 9; q++) {                          // the friend's move has come in: its face pops into the square
    int is = tttSq(g, q);
    if (is == tttSeen[q]) continue;
    if (is == TTT_THEIRS) { tttPopSq = (int8_t)q; tttPopAt = now ? now : 1; beep(660, 40); beep(880, 50); }
    tttSeen[q] = (uint8_t)is;
  }
  int over = tttEnded(g);
  if (over != tttSeenOver) {
    tttSeenOver = (uint8_t)over;
    if (over != TTT_PLAYING) tttShow(over, now); else tttEndAt = 0;
  }
  if (tttPopAt && now - tttPopAt > 320) { tttPopAt = 0; tttPopSq = -1; }
  if (tttNoAt && now - tttNoAt > 360) tttNoAt = 0;
  if (tttArmAt && now - tttArmAt > TTT_AGAIN_MS) tttArmAt = 0;
}

// ---------- the picture ----------
void tttLayout() {
  targetsClear();
  for (int q = 0; q < 9; q++) targetAdd(TT_SQ + q, TTT_X + (q % 3) * TTT_CELL, TTT_Y + (q / 3) * TTT_CELL, TTT_CELL, TTT_CELL);
  targetAdd(TT_BACK, 66, 170, 44, 44);                   // the lowest row two fingertips fit in side by side, clear of the board
  targetAdd(TT_AGAIN, 130, 170, 44, 44);
}

// A creature's face, by the world's own artwork: its head, enlarged, with the middle of the face at x, y. size is the
// side of the square it sits in. The world's creature, its colors, the daylight and the weather are borrowed for the
// length of the drawing and put back exactly (as drawFriendCreature and meetCreature do); no random number is drawn.
// The whole creature is drawn, facing right, so the rest of it hangs out of the square to the left and below:
// whoever calls this paints over that afterwards (see drawTtt). Nothing of it reaches past the square to the right
// or above.
void tttFace(int kind, int pal, float x, float y, float size, float grow, bool shut) {
  // Where the middle of each kind's face is from the point it stands on, and how much it is enlarged in a 40-pixel square
  static const float FACE[PK_COUNT][3] = { { 11.0f, -21.5f, 1.7f }, { 1.5f, -22.5f, 1.4f }, { 8.5f, -14.2f, 1.05f }, { 4.5f, -23.6f, 1.3f } };
  float keepDay = dayAmt; Weather keepWx = weather; int keepKind = petKind; uint8_t keepPal = petPal;
  dayAmt = 1; weather = W_CLEAR; petKind = (kind < 0 ? 0 : kind) % PK_COUNT; petPal = (uint8_t)((pal < 0 ? 0 : pal) % PAL_COUNT);
  float s = FACE[petKind][2] * size / 40.0f * grow;
  Pose P;
  P.cx = x - FACE[petKind][0] * s; P.gy = y - FACE[petKind][1] * s; P.d = 1; P.sy = 1; P.t = nowS; P.ph = 0; P.bob = 0; P.f1 = 0; P.f2 = 0;
  P.walking = false; P.sleep = false; P.dance = false; P.blink = shut;
  scaleOn(P.cx, P.gy, s);
  drawCreature(P);
  scaleOff();
  dayAmt = keepDay; weather = keepWx; petKind = keepKind; petPal = keepPal;
}
// A tile is a little window with a rim: honey round cream for this toy's own squares, blue round pale blue for the
// friend's, so the two can be told apart even when both creatures are of one kind and color. The rim is drawn from
// straight strips and quarter rings (and not as one rounded box inside another), because its lower half is drawn a
// second time, over the face: that is what cuts the rest of the creature off at the window's edge.
static inline int tttRound(int size) { return size * 9 / 40; }       // how round a tile's corners are
static inline int tttRimW(int size) { return size > 30 ? 3 : 2; }    // and how wide its rim
void tttRim(int x, int y, int size, Col c, bool lowerOnly) {
  int r = tttRound(size), in = tttRimW(size), x1 = x + size - 1, y1 = y + size - 1;
  if (!lowerOnly) {
    fRect(x + r, y, size - 2 * r, in, c);
    fArc(x + r, y + r, r - in, r, 180, 270, c); fArc(x1 - r, y + r, r - in, r, 270, 360, c);
  }
  fRect(x, y + r, in, size - 2 * r, c); fRect(x1 - in + 1, y + r, in, size - 2 * r, c);
  fRect(x + r, y1 - in + 1, size - 2 * r, in, c);
  fArc(x + r, y1 - r, r - in, r, 90, 180, c); fArc(x1 - r, y1 - r, r - in, r, 0, 90, c);
}
// One square, or one piece waiting beside the board: its tile, size across with its top left corner at x, y, and on
// it the face of whoever took it (who: TTT_NONE for an empty one, which is a plain tile of the color given).
// up: how far the face has hopped; grow: 1, or how far it has popped in. After it, the two pixels round the tile
// are the background's again on the left, on the right and underneath; what hangs out further is the caller's.
void tttSquare(int x, int y, int size, int who, int kind, int pal, float up, float grow, bool shut, Col empty) {
  int r = tttRound(size), in = tttRimW(size), x1 = x + size - 1, y1 = y + size - 1;
  if (who != TTT_MINE && who != TTT_THEIRS) { fRR(x, y, size, size, r, empty); return; }
  Col rim = who == TTT_MINE ? C_HONEY : TTT_BLUE;
  fRR(x + in - 1, y + in - 1, size - 2 * in + 2, size - 2 * in + 2, r - in + 1, who == TTT_MINE ? C_CREAM : TTT_SKY);
  tttRim(x, y, size, rim, false);
  tttFace(kind, pal, x + size / 2.0f, y + size / 2.0f - up, size, grow, shut);
  fRect(x - 2, y, 2, size + 2, TTT_BG); fRect(x1 + 1, y, 2, size + 2, TTT_BG); fRect(x - 2, y1 + 1, size + 4, 2, TTT_BG);
  fArc(x + r, y1 - r, r, r + 4, 90, 180, TTT_BG); fArc(x1 - r, y1 - r, r, r + 4, 0, 90, TTT_BG);   // outside the two lower corners
  tttRim(x, y, size, rim, true);
}
// A thick straight line from one point to another (the line through three in a row is made of these)
void tttBar(float x0, float y0, float x1, float y1, float half, Col c) {
  float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
  if (len < 0.5f) return;
  float nx = -dy / len * half, ny = dx / len * half;
  fTri(x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, c);
  fTri(x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, c);
}
// A piece waiting at the side of the board: a tile with a face on it, size across, its middle at cx, cy. What hangs
// out of it (see tttFace) is painted over from clearX to its left edge, and below it.
void tttPiece(bool mine, int kind, int pal, float cx, float cy, int size, bool shut, float clearX) {
  int x = ri(cx - size / 2.0f), y = ri(cy - size / 2.0f);
  tttSquare(x, y, size, mine ? TTT_MINE : TTT_THEIRS, kind, pal, 0, 1, shut, TTT_BG);
  fRect(clearX, y - 2, x - 2 - clearX, size + 44, TTT_BG);
  fRect(clearX, y + size + 2, x + size + 2 - clearX, 42, TTT_BG);
}
void tttBackButton(const Target& t) {                    // the way back: a grey button with an arrow
  float cx = t.x + t.w / 2.0f, cy = t.y + t.h / 2.0f;
  fCirc(cx, cy, 19, C_DUSK);
  fTri(cx - 11, cy, cx, cy - 9, cx, cy + 9, C_INK);
  fRect(cx - 1, cy - 3, 11, 7, C_INK);
}
// Start over: an arrow going round. Tapped once during a game it turns red and bigger and its ring runs out over
// three seconds: tap it again in that time and the game starts over. left: how much of that time there still is, 1 to 0
// (0: it is not waiting). calling: the game is over, so it beats gently to say "again?".
void tttAgainButton(const Target& t, float left, bool calling) {
  float cx = t.x + t.w / 2.0f, cy = t.y + t.h / 2.0f;
  bool armed = left > 0;
  Col face = armed ? C_ALERT : C_CREAM, mark = armed ? C_WHITE : C_INK;
  float r = armed ? 20 : calling ? 18.5f + sinf(nowS * 4) * 1.2f : 19;
  if (armed) {                                           // the ring: the time left, running out clockwise from the top
    float deg = 360 * left;                              // (in two pieces, so that no arc is asked for across the 360 mark)
    fCirc(cx, cy, 21, { 90, 34, 48 });
    if (deg > 90) { fArc(cx, cy, 0, 21, 270, 360, C_WHITE); fArc(cx, cy, 0, 21, 0, deg - 90, C_WHITE); }
    else if (deg > 1) fArc(cx, cy, 0, 21, 270, 270 + deg, C_WHITE);
  }
  fCirc(cx, cy, armed ? 18 : r, face);
  fArc(cx, cy, 7, 11, 0, 270, mark);                                           // the arrow goes round by the bottom and the left
  fTri(cx - 1, cy - 16, cx - 1, cy - 2, cx + 8, cy - 9, mark);                 // to the top, where its head points on round
}

void drawTtt(unsigned long now) {
  tttLayout();
  int fi = tttFriend();
  fRect(0, 0, WORLD, WORLD, TTT_BG);
  if (fi < 0) return;                                    // (the friend went this moment: the loop takes it home before another picture)
  const Friend& f = friends[fi];
  const TttGame* g = tttFor(tttWith, false);
  int turn = tttMove(g), over = tttEnded(g);
  bool show = tttEndAt != 0;                             // the game ended here just now: the little show
  float since = show ? (now - tttEndAt) / 1000.0f : 99.0f;
  // Three in a row: which squares, in order along the line
  int line[3] = { -1, -1, -1 };
  bool lined = false;
  if (g && (over == TTT_WON || over == TTT_LOST)) {
    int who = tttLine(*g, line);
    lined = who == TTT_MINE || who == TTT_THEIRS;
    for (int i = 0; i < 3; i++) if (line[i] < 0 || line[i] > 8) lined = false;
    if (lined) {
      for (int i = 0; i < 2; i++) for (int j = i + 1; j < 3; j++) if (line[j] < line[i]) { int t = line[i]; line[i] = line[j]; line[j] = t; }
      int step = line[1] - line[0];                      // 1 across, 3 down, 4 and 2 the two slanted ones: anything else is no line at all
      bool straight = line[2] - line[1] == step && ((step == 1 && line[0] % 3 == 0) || step == 3 || (step == 4 && line[0] == 0) || (step == 2 && line[0] == 2));
      if (!straight) lined = false;
    }
  }
  // Whose move it is, without a word: that one's piece waits large at its side of the board (its own on the left,
  // bouncing: "put me down"; the friend's on the right, with three dots that light in turn: "thinking"), and the
  // other's is small and still. No game, or the last one over: its own bounces, since a tap starts a new one.
  bool rested = over != TTT_PLAYING && since > 3.0f;     // the game is over and its show is too
  bool myGo = turn == TTT_MINE || (turn == TTT_NONE && over == TTT_PLAYING) || rested;
  bool theirGo = turn == TTT_THEIRS;
  int mySize = 34, theirSize = 26;
  float myUp = 0, theirUp = 0;
  if (theirGo || (over == TTT_LOST && !rested)) { mySize = 26; theirSize = 34; }
  if (over == TTT_DRAW && !rested) { mySize = theirSize = 30; if (since < 1.6f) { myUp = sinf(since * 8) * 2.5f; theirUp = -myUp; } }   // a shrug: one up, one down, and back
  if (over == TTT_WON && since < 2.4f) myUp = fabsf(sinf(since * 9)) * 5;
  else if (myGo && over != TTT_WON) myUp = fabsf(sinf(nowS * 5)) * 4;
  unsigned long no = tttNoAt ? now - tttNoAt : 0;        // "not yet": the board shakes its head, and the friend's piece hops ("it is my go")
  int ox = tttNoAt && no < 360 ? ri(sinf(no * 0.045f) * 3 * (1 - no / 360.0f)) : 0;
  if (tttNoAt && no < 360) theirUp = fabsf(sinf(no * 0.0175f)) * 4;
  const float myX = 33, theirX = 206, sideY = 112;
  // The friend's piece first: what hangs out of it lies under the board, which is painted next
  tttPiece(false, f.pet, f.pal, theirX, sideY - theirUp, theirSize, fmodf(nowS * 0.9f + 2.1f, 4.3f) < 0.14f, 180);
  // The board: nine tiles. Each square is painted whole before its face, the rows from the top and each row from
  // the right, so that what hangs out of a face (to its left and below) is painted over by the squares that follow.
  bool inviting = myGo && over == TTT_PLAYING;
  for (int row = 0; row < 3; row++) for (int col = 2; col >= 0; col--) {
    int q = row * 3 + col, who = tttSq(g, q);
    int x = TTT_X + col * TTT_CELL + ox, y = TTT_Y + row * TTT_CELL;
    fRect(x, y, TTT_CELL, TTT_CELL, TTT_BG);
    // An empty square is a little lighter when a tap on it would do something, and a glint runs over them in turn
    Col empty = inviting ? ((int)(nowS * 4) % 9 == q ? Col{ 112, 122, 176 } : Col{ 78, 86, 134 }) : Col{ 58, 64, 104 };
    float grow = 1, up = 0;
    if (tttPopAt && tttPopSq == q && now - tttPopAt < 320) {           // popping in: from small to a little too big, and back
      float t = (now - tttPopAt) / 320.0f;
      grow = t < 0.6f ? 0.4f + 0.72f * (t / 0.6f) : 1.12f - 0.12f * ((t - 0.6f) / 0.4f);
    }
    if (lined && show && since < 2.4f)                   // the three hop, one after another
      for (int i = 0; i < 3; i++) if (line[i] == q) up = fabsf(sinf(since * 9 - i * 0.7f)) * 5;
    const bool mine = who == TTT_MINE;
    tttSquare(x + 2, y + 2, TTT_CELL - 4, who, mine ? petKind : (int)f.pet, mine ? (int)petPal : (int)f.pal, up, grow, fmodf(nowS * 0.9f + q * 0.7f, 4.3f) < 0.14f, empty);
  }
  fRect(0, TTT_Y - 4, TTT_X + ox, 3 * TTT_CELL + 8, TTT_BG);         // what hung out of the left column,
  fRect(0, TTT_Y + 3 * TTT_CELL, WORLD, 44, TTT_BG);                 // and under the bottom row
  if (lined) {                                           // the line through the three: it runs behind the faces, from window to window
    float cx[3], cy[3];
    for (int i = 0; i < 3; i++) { cx[i] = TTT_X + (line[i] % 3) * TTT_CELL + ox + 21.5f; cy[i] = TTT_Y + (line[i] / 3) * TTT_CELL + 21.5f; }
    float ux = (cx[2] - cx[0]) / 88.0f, uy = (cy[2] - cy[0]) / 88.0f;  // one square's worth of the way along it
    for (int i = 0; i < 2; i++) tttBar(cx[i] + ux * 15, cy[i] + uy * 15, cx[i + 1] - ux * 15, cy[i + 1] - uy * 15, 3, C_BERRY);
      tttBar(cx[0] - ux * 18, cy[0] - uy * 18, cx[0] - ux * 14, cy[0] - uy * 14, 3, C_BERRY);
      tttBar(cx[2] + ux * 14, cy[2] + uy * 14, cx[2] + ux * 18, cy[2] + uy * 18, 3, C_BERRY);
  }
  // Its own piece, on the left
  tttPiece(true, petKind, petPal, myX, sideY - myUp, mySize, now < blinkUntil, 0);
  if (theirGo) {                                         // the friend is thinking: three dots over its piece, lit one after another
    // (found in review) Only when that is true. While this toy's own move has not yet left, or the relay or the WiFi is
    // out of reach, the dots stay dim and still: "it has not got there yet" must not look like "the friend is thinking".
    bool reached = tttOwedN == 0 && tttFails == 0 && friendFails == 0;
    int on = reached ? (int)((now / 400UL) % 4UL) : 0;
    for (int i = 0; i < 3; i++) fCirc(theirX - 8 + i * 8, sideY - theirSize / 2.0f - 8, 2.5f, i < on ? C_CREAM : Col{ 78, 86, 134 });
  }
  if (over == TTT_LOST && show && since < 2.2f) {        // a pat on the back for the one who lost: a hand, twice
    float py = sideY - mySize / 2.0f - 12 + fabsf(sinf(since * 6)) * 5;
    scaleOn(myX + 4, py, 1.8f); drawMsgIcon(MK_WAVE, myX + 4, py); scaleOff();
  }
  if (over == TTT_WON) {                                 // the one who won wears a little crown
    float ty = sideY - myUp - mySize / 2.0f - 3;
    fRect(myX - 8, ty - 3, 16, 5, C_HONEY);
    for (int i = -1; i <= 1; i++) fTri(myX + i * 6 - 3, ty - 2, myX + i * 6 + 3, ty - 2, myX + i * 6, ty - 8, C_HONEY);
  }
  for (int i = 0; i < targetN; i++) {
    const Target& t = targets[i];
    if (t.id == TT_BACK) tttBackButton(t);
    else if (t.id == TT_AGAIN) {
      float left = tttArmAt && now - tttArmAt < TTT_AGAIN_MS ? 1.0f - (now - tttArmAt) / (float)TTT_AGAIN_MS : 0;
      tttAgainButton(t, left, rested);
    }
  }
}

void tttTap(float x, float y, unsigned long now) {
  uiUntil = now + TTT_IDLE_MS;
  tttLayout();
  int hit = targetAt(x, y);
  bool armed = tttArmAt && now - tttArmAt <= TTT_AGAIN_MS;
  if (hit != TT_AGAIN) tttArmAt = 0;                     // a tap anywhere else, and "start over" is no longer waiting
  if (hit == TT_BACK) { leaveTtt(now); return; }
  int fi = tttFriend();
  if (fi < 0) return;                                    // (the friend went this moment: the loop takes it home)
  friendSel = fi;
  TttGame* g = tttFor(tttWith, false);
  int turn = tttMove(g);
  if (hit == TT_AGAIN) {
    // During a game the first tap only asks (the button turns red for three seconds); the second starts over. With
    // no game going there is nothing a stray thumb could wipe, so one tap is enough.
    if (turn != TTT_NONE && !armed) { tttArmAt = now ? now : 1; beep(440, 40); return; }
    tttArmAt = 0;
    if (tttNew(now)) { tttLook(tttFor(tttWith, false)); tttEndAt = 0; tttPopAt = 0; tttPopSq = -1; beep(523, 40); beep(659, 40); beep(784, 60); }
    else tttNoAt = now ? now : 1;                        // it could not be sent: the board shakes its head and stays as it is
    return;
  }
  if (hit < TT_SQ || hit >= TT_SQ + 9) return;
  int q = hit - TT_SQ;
  if (turn == TTT_THEIRS) { tttNoAt = now ? now : 1; return; }       // not this toy's move: "not yet", and no more
  if (turn == TTT_NONE) {                                // no game yet, or the last one is over: a new one, and this is its first move
    if (tttEndAt && now - tttEndAt < TTT_END_MS) return;
    if (!tttNew(now)) { tttNoAt = now ? now : 1; return; }
    g = tttFor(tttWith, false);
    tttLook(g); tttEndAt = 0; tttPopAt = 0; tttPopSq = -1;
  } else if (tttSq(g, q) != TTT_NONE) return;            // its move, but the square is taken: nothing
  if (!tttPlay(q, now)) { tttNoAt = now ? now : 1; return; }   // not allowed, or it could not be sent: nothing changes, and (found in review) the board shakes its head, as it does for a start that could not be sent
  tttSeen[q] = TTT_MINE;
  tttPopSq = (int8_t)q; tttPopAt = now ? now : 1;        // its face pops in
  sfxBoop();
}
// ---- TIC-TAC-TOE, part B (the board): end ----

void batteryText(char* out, size_t n);        // defined further down, with the battery code
void savePowerNote();

// One line of the status card: normal size if it fits, small if it is long
void cardLine(const char* text, int y, Col c) {
  canvas.setFont(&fonts::Font2);
  if (canvas.textWidth(text) > 138) canvas.setFont(&fonts::Font0);
  textAt(text, 120, y, c);
}

// The status card (v0.11.9: a character profile, on a round card laid out by the round-screen rules).
// Page 1 is the creature: its portrait, its name, what it is like, its level with a bar for the way to the next
// one, a bar for each need, and what the next level brings. Page 2 is the toy: days together, battery, XP in
// numbers, version, unit ID. A tap on the card turns to page 2 and a tap there closes it; a sideways swipe turns
// the page either way; a swipe down, PWR, a tap beside the card, or 15 seconds close it.
#define CARD_R 106                 // the round card: inside 90% of the radius (108)
int statusPage = 0;
void openStatus(unsigned long now) { ui = UI_STATUS; statusPage = 0; uiUntil = now + STATUS_OPEN_MS; }
bool onStatusCard(float x, float y) { float dx = x - 120, dy = y - 120; return dx * dx + dy * dy <= (float)CARD_R * CARD_R; }
void statusTurnPage(unsigned long now) { statusPage = 1 - statusPage; uiUntil = now + STATUS_OPEN_MS; }
void statusLayout() { targetsClear(); targetAdd(1, 44, 44, 152, 152); }   // what a tap can land on: the card (its biggest square, for the rig's rules)
void drawStatus() {
  dimWorld(175);
  statusLayout();
  fCirc(120, 120, CARD_R, C_CREAM);
  char line[40];
  if (statusPage == 0) {
    // Its portrait, in a round window
    fCirc(120, 52, 33, C_HONEY);
    fCirc(120, 52, 30, C_STAGE);
    fEll(120, 73, 20, 3.5f, { 74, 82, 128 });
    drawPortrait(120, 73, 1.0f);
    // Its name, in bold if either form fits in bold, else in plain letters: "Biscuit the kitten", then "Biscuit";
    // or, for one with no name yet, "Sam's kitten", then "Your kitten".
    bool fits = false;
    for (int tryN = 0; tryN < 4 && !fits; tryN++) {
      int form = tryN % 2;
      if (petName.length()) {
        if (form == 0) snprintf(line, sizeof(line), "%s the %s", petName.c_str(), PET_NAME[petKind]);
        else snprintf(line, sizeof(line), "%s", petName.c_str());
      } else {
        if (form == 0 && ownerName.length()) snprintf(line, sizeof(line), "%s's %s", ownerName.c_str(), PET_NAME[petKind]);
        else snprintf(line, sizeof(line), "Your %s", PET_NAME[petKind]);
      }
      if (tryN < 2) canvas.setFont(&fonts::FreeSansBold9pt7b);   // (two statements: the two fonts are of different types)
      else canvas.setFont(&fonts::Font2);
      fits = canvas.textWidth(line) <= 186;                 // (at this height the text circle is 190 pixels across)
    }
    if (!fits) canvas.setFont(&fonts::Font0);               // (the smallest print always fits)
    textAt(line, 120, 98, C_INK);
    snprintf(line, sizeof(line), "%s, loves %s", pepWord(), favWord());
    cardLine(line, 113, C_INK);
    // Its level, and a bar for how far along it is to the next one
    snprintf(line, sizeof(line), "Lv %d", level);
    canvas.setFont(&fonts::FreeSansBold9pt7b);
    canvas.setTextDatum(middle_left); canvas.setTextColor(c565(C_INK));
    canvas.drawString(line, 46, 130 + slideY);
    int lx = 46 + canvas.textWidth(line) + 6, lw = 196 - lx;
    float from = level >= 1 ? LEVEL_XP[level - 1] : 0, to = level < LEVEL_N ? LEVEL_XP[level] : 0;
    float part = to > from ? clamp01((xpF - from) / (to - from)) : 1;      // (at the top level the bar is full)
    fRR(lx, 125, lw, 11, 5, { 226, 220, 206 });
    if (lw * part >= 5) fRR(lx, 125, lw * part, 11, 5, C_STAGE);
    // Its needs, each in its own color
    drawBar(147, IC_FOOD, needFood, C_HONEY);
    drawBar(162, IC_FUN, needFun, C_MINT);
    drawBar(177, IC_LOVE, needLove, C_BERRY);
    // What the next level brings, always
    line[0] = 0;
    if (level < LEVEL_N) {
      int nl = level + 1;
      if (REWARD_SHORT[nl][0]) snprintf(line, sizeof(line), "Lv %d: %s", nl, REWARD_SHORT[nl]);
      else snprintf(line, sizeof(line), "Lv %d: a surprise", nl);
    }
    else if (bestScore) snprintf(line, sizeof(line), "Best hop score %d", bestScore);
    if (line[0]) {
      canvas.setFont(&fonts::Font2);
      if (canvas.textWidth(line) > 112) canvas.setFont(&fonts::Font0);   // (down here the circle leaves about 115 pixels for text)
      textAt(line, 120, 191, C_INK);
    }
  } else {
    char batt[20];
    batteryText(batt, sizeof(batt));
    int days = daysTogether();
    if (days) {
      snprintf(line, sizeof(line), "Day %d together", days);
      canvas.setFont(&fonts::FreeSansBold9pt7b);
      if (canvas.textWidth(line) > 140) canvas.setFont(&fonts::Font2);
      textAt(line, 120, 58, C_INK);
    }
    cardLine(batt, 78, C_INK);
    // How long it has been running on the battery, or how long the last stretch lasted (two short lines: one
    // long one ran off the card)
    int mins = -1;
    const char* what = "";
    if (batPresent && !charging && runMin >= 1) { what = "On battery"; mins = (int)runMin; }
    else if (charging && runMin >= 5) { what = "Last time on battery"; mins = (int)runMin; }
    else if (lastRunMin) { what = "Last time on battery"; mins = lastRunMin; }
    if (mins >= 0) {
      cardLine(what, 96, { 96, 92, 110 });
      snprintf(line, sizeof(line), "%dh %02dm", mins / 60, mins % 60);
      cardLine(line, 111, C_INK);
    }
    if (bestScore) { snprintf(line, sizeof(line), "Best hop score %d", bestScore); cardLine(line, 130, C_INK); }
    int next = level < LEVEL_N ? LEVEL_XP[level] : 0;
    if (next) snprintf(line, sizeof(line), "Level %d   %d/%d XP", level, (int)xpF, next);
    else snprintf(line, sizeof(line), "Level %d   %d XP", level, (int)xpF);
    cardLine(line, 148, C_INK);
    cardLine("Version " FW_VERSION, 166, C_INK);
    snprintf(line, sizeof(line), "Unit %s", unitId);
    cardLine(line, 183, C_INK);
  }
  for (int i = 0; i < 2; i++) fCirc(114 + i * 12, 206, 2, i == statusPage ? Col{ 120, 116, 130 } : Col{ 214, 208, 196 });   // page dots
}

// ---------- Cards rise and leave (v0.11.12) ----------
// A card that opens comes up from the bottom of the glass (6 o'clock) and one that closes goes back down, in
// SLIDE_MS. Cards stack: the menu and the status card lie on the world, Character and Friends on those, the mail on
// Friends, the things to send on the mail. Going deeper, the new card rises over the one before; going back, the
// card leaves and uncovers what is under it. The world is drawn in every picture anyway, so it keeps moving.
// Only the pictures change: ui, what a tap does and when a card closes are exactly as they were.
#define SLIDE_MS 150
#define SLIDE_HEAD_MS 30               // the first picture of a slide already shows the card one step along
bool slideOn = false;                  // (v0.11.13) off: a board draws 6 to 12 pictures a second, so a 150 ms slide was one extra
                                       // picture that delayed every card and showed no movement. The checks of the slide switch it on.
uint8_t slideShown = UI_WORLD;         // the screen the last picture showed
uint8_t slideFrom = UI_WORLD;          // while a card moves: the screen it rises over, or the one that is leaving
bool slideRising = false;
unsigned long slideAt = 0;             // when the card set off (0: nothing is moving)
unsigned long slideSeenAt = 0;         // when the cards were last drawn
int slideWas = 0;                      // how far down the moving card was in the last picture (0: at rest)

int cardDepth(int screen) {
  return screen == UI_MENU || screen == UI_STATUS ? 1 : screen == UI_LOOK || screen == UI_FRIENDS ? 2 : screen == UI_THREAD ? 3 : screen == UI_SEND ? 4 : 0;
}
void drawScreen(int screen, unsigned long now) {       // one screen, drawn slideY pixels down
  if (screen == UI_MENU) drawMenu();
  else if (screen == UI_STATUS) drawStatus();
  else if (screen == UI_LOOK) drawLook();
  else if (screen == UI_FRIENDS) drawFriends(now);
  else if (screen == UI_THREAD) drawThread(now);
  else if (screen == UI_SEND) drawSend(now);
  else { drawBadge(); drawNub(); }                     // the world: its envelope and the menu nub
}
// (v0.11.14) Will this picture be a card at rest that covers the whole glass? Asked before the world is drawn, so it
// has to give the answer drawCards below will act on: no while a card is moving, or would start to in this picture.
bool worldHidden(unsigned long now) {
  if (cardDepth(ui) < 2) return false;                 // the world, the menu and the status card show it
  if (ui != slideShown) return !(slideOn && cardDepth(ui) != cardDepth(slideShown) && now - slideSeenAt < 400);
  return !(slideAt && now - slideAt < SLIDE_MS);
}
void drawCards(unsigned long now) {
  if (ui != slideShown) {                              // the screen has changed since the last picture
    int was = cardDepth(slideShown), is = cardDepth(ui);
    slideFrom = slideShown; slideShown = ui; slideRising = is > was;
    slideAt = (slideOn && is != was && now - slideSeenAt < 400) ? now - SLIDE_HEAD_MS : 0;   // (not after a nap, or the house)
  }
  slideSeenAt = now;
  if (slideAt && now - slideAt >= SLIDE_MS) slideAt = 0;
  slideWas = 0;
  if (!slideAt) { drawScreen(ui, now); return; }
  float t = (now - slideAt) / (float)SLIDE_MS;
  if (slideRising) {                                   // quick at first, settling into place
    if (cardDepth(slideFrom)) drawScreen(slideFrom, now);   // the card it rises over (over the world, the envelope and the nub go at once)
    slideY = ri((1 - t) * (1 - t) * (1 - t) * WORLD);
    slideWas = slideY;
    drawScreen(ui, now);
  } else {                                             // slow at first, then away
    drawScreen(ui, now);                               // what it uncovers
    slideY = ri(t * t * WORLD);
    slideWas = slideY;
    drawScreen(slideFrom, now);
  }
  slideY = 0;
}

// (v0.11.12) How long the pictures take, for the bench. For each screen, and for pictures in which a card was moving:
// how many were drawn, the time they took in all, and the slowest (the work of one loop, without the pause that paces
// them to 30 a second). Serial key P prints the figures and starts them over. Nothing else reads them.
// (v0.11.13) And for each of them, where that time went: the loop's marks (see paceMark), added up piece by piece and
// printed as averages in milliseconds. The picture in which the figures are printed or started over is left out.
#define PACE_SLOTS 12                  // the eleven screens, and "a card moving"
struct Pace { uint32_t n, sum, unsent, rows, nOn, sumOn; uint16_t worst; uint64_t part[PP_COUNT]; };   // (nOn, sumOn: the pictures drawn with the WiFi radio on)
Pace pace[PACE_SLOTS];
bool paceSkip = false;                 // this picture is not to be counted
static const char* const SCREEN_NAME[11] = { "the world", "the menu", "the status card", "Character", "inside the house", "Friends", "the mail", "the things to send",
                                              "a friend's house", "the meeting place", "the game board" };
// (v0.11.13) The bench's touch tally: what the touch chip said and what was made of it, counted since P was last
// pressed; and, with serial key 3, every touch printed as it happens. These only count and print: nothing is
// decided by them. A finished touch is exactly one of a tap, a swipe, a long press or petting.
struct TouchTally { uint32_t downs, taps, swipes, holds, rubs, quick, lifts, timeouts, silent, gapMax; };
TouchTally touchTally;
bool touchLogOn = false;               // (off after every restart)
void paceNote(int slot, unsigned long ms) {
  if (slot < 0 || slot >= PACE_SLOTS) return;
  if (pace[slot].sum > 4000000000UL) memset(&pace[slot], 0, sizeof(Pace));       // (weeks of counting: start over before it wraps)
  pace[slot].n++; pace[slot].sum += (uint32_t)ms;
  if (ms > pace[slot].worst) pace[slot].worst = ms > 65535UL ? 65535 : (uint16_t)ms;
  for (int i = 0; i < PP_COUNT; i++) pace[slot].part[i] += paceLap[i];
  if (paceUnsent) pace[slot].unsent++;
  pace[slot].rows += paceRows;
  if (wifiBusy) { pace[slot].nOn++; pace[slot].sumOn += (uint32_t)ms; }   // (v0.11.16) is the board slower with its radio on? (The sketch's own word
                                                                          // for it, from switching the radio on for a visit until wifiOff(): nothing here asks the WiFi library)
}
void paceReset() { memset(pace, 0, sizeof(pace)); memset(&touchTally, 0, sizeof(touchTally)); paceSkip = true; }
void pacePrint() {
  static const char* const PART[PP_COUNT] = { "keys and network", "microphone", "touch", "other sensors", "the world's rules", "scenery", "creature and things", "foreground", "cards", "dimming", "comparing", "stretching", "sending", "the rest" };
  Serial.printf("How long a picture takes (the pause that paces them to 30 a second is not counted). The picture is sent %s%s.%s\n", stripsOn ? "in strips" : "the old way, all at once",
                rowsOn ? ", changed rows only" : stripsOn ? ", the whole picture every time (key 2)" : " (key 1)", hideOn && stillOn ? "" : " The shortcuts behind full cards are off (key 4).");
  for (int i = 0; i < PACE_SLOTS; i++) {
    if (!pace[i].n) continue;
    Serial.printf("  %s: %lu ms on average, %u at most, over %lu pictures", i < PACE_SLOTS - 1 ? SCREEN_NAME[i] : "a card moving", (unsigned long)(pace[i].sum / pace[i].n), (unsigned)pace[i].worst, (unsigned long)pace[i].n);
    if (pace[i].unsent) Serial.printf(rowsOn && rollRows ? " (in %lu of them nothing had changed: only the rows that go every time were sent)" : " (%lu of them not sent again: nothing had changed)", (unsigned long)pace[i].unsent);
    if (rowsOn) Serial.printf("; %lu of the glass's %d rows sent per picture", (unsigned long)(pace[i].rows / pace[i].n), OUT_PX);
    Serial.println();
    { uint32_t off = pace[i].n - pace[i].nOn;             // (v0.11.16) the same pictures, by whether the WiFi radio was on
      if (pace[i].nOn && off) Serial.printf("      with WiFi on: %lu ms over %lu pictures; with it off: %lu ms over %lu\n", (unsigned long)(pace[i].sumOn / pace[i].nOn), (unsigned long)pace[i].nOn,
                                            (unsigned long)((pace[i].sum - pace[i].sumOn) / off), (unsigned long)off);
      else Serial.printf("      WiFi was %s for all of them\n", pace[i].nOn ? "on" : "off"); }
    Serial.print("      of that:");
    for (int k = 0; k < PP_COUNT; k++) {
      unsigned long us = (unsigned long)(pace[i].part[k] / pace[i].n);
      Serial.printf("%s %s %lu.%lu", k ? "," : "", PART[k], us / 1000UL, (us % 1000UL) / 100UL);
    }
    Serial.println();
  }
  const TouchTally& t = touchTally;
  if (t.downs || t.quick) {
    Serial.printf("Touches: %lu fingers down, which made %lu taps, %lu swipes, %lu long presses and %lu pettings; %lu more taps were so quick that only the lift was seen.\n",
                  (unsigned long)t.downs, (unsigned long)t.taps, (unsigned long)t.swipes, (unsigned long)t.holds, (unsigned long)t.rubs, (unsigned long)t.quick);
    Serial.printf("  A finger was taken as gone %lu times on the touch chip's word and %lu times after %d ms without word. %lu readings gave nothing while a finger was down. The longest wait between two readings of a finger was %lu ms.\n",
                  (unsigned long)t.lifts, (unsigned long)t.timeouts, TOUCH_GONE_MS, (unsigned long)t.silent, (unsigned long)t.gapMax);
  }
  paceReset();
  Serial.println("Counting starts over now.");
}

// ---------- Touch gestures ----------
void onTap(float x, float y, unsigned long now) {
  if (ui == UI_MENU) { menuTap(x, y, now); return; }
  if (ui == UI_STATUS) {                                               // on the card: the other page; beside it: close
    if (onStatusCard(x, y) && statusPage == 0) statusTurnPage(now);   // a tap on the card: page 2
    else ui = UI_WORLD;                                              // a tap on page 2, or beside the card: closed
    return;
  }
  if (ui == UI_LOOK) { lookTap(x, y, now); return; }
  if (ui == UI_FRIENDS) { friendsTap(x, y, now); return; }
  if (ui == UI_THREAD) { threadTap(x, y, now); return; }
  if (ui == UI_SEND) { sendTap(x, y, now); return; }
  if (ui == UI_VISIT) { visitTap(x, y, now); return; }
  if (ui == UI_MEET) { meetTap(x, y, now); return; }
  if (ui == UI_TTT) { tttTap(x, y, now); return; }
  if (ui == UI_HOUSE) { houseTap(x, y, now); return; }
  if (gameOn) return;                                                  // the jump already happened on touch-down
  if (nubShown() && y > 204 && fabsf(x - 120) < 30) {                  // the nub: the menu, without the hold
    ui = UI_MENU; menuPage = 0; uiUntil = now + MENU_OPEN_MS;
    return;
  }
  if (saySticky && now < sayUntil) {                                   // a tap puts away what it said on its own
    bool onIt = x >= sayBox[0] && x <= sayBox[2] && y >= sayBox[1] && y <= sayBox[3];
    if (onIt && saySmall(now)) {                                       // on the "...": the line again, for another 45 seconds
      saidAt = now; sayUntil = now + SAY_STICKY_MS;
      return;
    }
    unsay();
    if (onIt) return;                                                  // (a tap right on the bubble does only that)
  }
  if (newTricks) {                                                     // first tap after an over-the-air update
    newTricks = false;
    showLabelFor(otaNotes[0] ? otaNotes : "I learned new tricks!", 5000);
    confetti(pet.x, petTopY());
    sfxJingle();
    return;
  }
  if (badgeTap(x, y, now)) return;                                    // the unread envelope
  if (meetSignTap(x, y, now)) return;                                 // (v0.11.20) the signpost: off to the meeting place
  if (tttSignTap(x, y, now)) return;                                  // (v0.11.22) the little board: to the game that is waiting for its move
  if (hideState) { hideTap(x, y, now); return; }
  if (petInside && overHouse(x, y)) { enterHouse(now); return; }       // it is indoors: look in
  if (overHouse(x, y) && !nearPet(x, y, 22)) { enterHouse(now); return; }   // the house, unless it was right on the creature
  if (nearPet(x, y, 40)) { petTapAt[0] = petTapAt[1]; petTapAt[1] = now; doBoop(now); return; }
  if (greet()) return;
  if (y > groundY(x) - 14 && !petAsleep()) {                           // tapped the ground: come here
    gotoX = clampf(x, 36, 204);
    gotoUntil = now + 7000;
    spawnFx(FX_PUFF, gotoX, groundY(gotoX) - 2, 0, -6, 0.5f, C_WHITE);
    return;
  }
  hintDid(H_SKY);
  if (now - lastInfoTapAt < 3500) showExtra(); else showInfo();        // tapped the sky
  lastInfoTapAt = now;
}

void onSwipe(float dx, float dy, unsigned long held, unsigned long now) {
  if (gameOn) return;
  if (ui == UI_HOUSE) {                                                // indoors: no ball; up = card; down = back out
    uiUntil = now + 60000;
    if (fabsf(dx) > fabsf(dy)) showLabel("The ball is outside!");
    else if (dy < 0) openStatus(now);
    else leaveHouse(now);
    return;
  }
  if (ui == UI_VISIT) {                                                // (v0.11.20) at a friend's house: down = home, as from its own room; nothing else
    uiUntil = now + VISIT_IDLE_MS;
    if (fabsf(dy) > fabsf(dx) && dy > 0) leaveVisit(now);
    return;
  }
  if (ui == UI_MEET) {                                                 // the meeting place: down = home too (it keeps its own time for being left alone)
    if (fabsf(dy) > fabsf(dx) && dy > 0) leaveMeet(now);
    return;
  }
  if (ui == UI_TTT) {                                                  // (v0.11.22) the game board: down = back; nothing else (a finger that slid over
    if (fabsf(dy) > fabsf(dx) && dy > 0) leaveTtt(now);                // a square has not made a move)
    return;
  }
  if (ui == UI_THREAD || ui == UI_SEND) {                              // the thread scrolls; sideways does nothing here
    uiUntil = now + 60000;
    if (ui == UI_THREAD && fabsf(dy) > fabsf(dx)) threadScrollBy(dy > 0 ? 3 : -3);   // down = older, up = newer
    return;
  }
  if (ui == UI_FRIENDS && fabsf(dx) > fabsf(dy)) {                     // Friends screen: next or previous friend
    uiUntil = now + 60000;
    if (friendN > 1) friendSel = (friendSel + (dx < 0 ? 1 : -1) + friendN) % friendN;
    return;
  }
  if (ui == UI_STATUS && fabsf(dx) > fabsf(dy)) { statusTurnPage(now); return; }   // the status card: turn the page
  if (fabsf(dx) > fabsf(dy)) {                                         // sideways: throw the ball
    if (ui == UI_MENU) { uiUntil = now + MENU_OPEN_MS; return; }       // in the menu: nothing (it had two pages to turn until v0.11.8)
    if (ui != UI_WORLD || petAsleep()) return;
    float secs = fmaxf(held / 1000.0f, 0.08f);
    throwBall(tp.x0, tp.y0, clampf(dx / secs * 0.55f, -190, 190), clampf(dy / secs * 0.55f, -170, 60), now);
    happened(EV_BALL); hintDid(H_BALL);
  } else if (dy < 0) {                                                 // up: status card
    if (ui == UI_WORLD) { openStatus(now); hintDid(H_STATUS); }
  } else {                                                             // down: close, or show the time
    if (ui != UI_WORLD) ui = UI_WORLD; else showInfo();
  }
}

void onLongPress(unsigned long now) {
  if (gameOn) { endGame(now); return; }
  if (ui == UI_VISIT) leaveVisit(now);                   // (v0.11.20) the hold opens the menu from anywhere, a friend's house and the meeting
  else if (ui == UI_MEET) leaveMeet(now);                // place included: it goes home the proper way first, then the menu opens over the world
  else if (ui == UI_TTT) leaveTtt(now);                  // (v0.11.22) and from the game board
  ui = (ui == UI_MENU) ? UI_WORLD : UI_MENU;
  menuPage = 0;
  uiUntil = now + MENU_OPEN_MS;
  if (ui == UI_MENU) {                                   // the hold has been found: after three times the nub goes
    hintDid(H_MENU);
    if (everSetUp && menuHolds < NUB_UNTIL_HOLDS) { menuHolds++; if (!noSaves) prefs.putUChar("mholds", menuHolds); }
  }
}

// ---------- Board plumbing: I2C, I/O expander, touch chip, motion sensor ----------
bool i2cRead(uint8_t addr, uint8_t reg, uint8_t* buf, int n) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(true) != 0) return false;
  Wire.requestFrom((uint8_t)addr, (size_t)n);
  int i = 0;
  while (Wire.available() && i < n) buf[i++] = (uint8_t)Wire.read();
  return i == n;
}
bool i2cWrite(uint8_t addr, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission(true) == 0;
}
void exioSet(uint8_t bit, bool high) {
  if (high) exioOut |= (uint8_t)(1 << bit); else exioOut &= (uint8_t)~(1 << bit);
  i2cWrite(EXIO_ADDR, 0x01, exioOut);
}

// The touch part of the SPD2010 chip uses two-byte register addresses
bool tpRead(uint16_t reg, uint8_t* buf, int n) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)reg);
  if (Wire.endTransmission(true) != 0) return false;
  Wire.requestFrom((uint8_t)TOUCH_ADDR, (size_t)n);
  int i = 0;
  while (Wire.available() && i < n) buf[i++] = (uint8_t)Wire.read();
  return i == n;
}
void tpCmd(uint16_t reg, uint8_t a, uint8_t b) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write((uint8_t)(reg >> 8));
  Wire.write((uint8_t)reg);
  Wire.write(a);
  Wire.write(b);
  Wire.endTransmission(true);
  delayMicroseconds(200);
}
void tpClearInt() { tpCmd(0x0200, 0x01, 0x00); }

// Ask the touch chip what is happening. Returns 1 = finger at x,y   -1 = finger lifted at x,y   0 = nothing new.
// This follows the sequence in Waveshare's demo code for this board.
int touchPoll(int& x, int& y) {
  uint8_t s[4];
  if (!tpRead(0x2000, s, 4)) return 0;
  bool ptExist = s[0] & 0x01, gesture = s[0] & 0x02, aux = s[0] & 0x08;
  bool inBios = s[1] & 0x40, inCpu = s[1] & 0x20, cpuRun = s[1] & 0x08;
  int len = (s[3] << 8) | s[2];
  int result = 0;
  if (inBios) {                         // still starting up: tell it to run
    tpClearInt();
    tpCmd(0x0400, 0x01, 0x00);
  } else if (inCpu) {                   // running: switch it to reporting touches
    tpCmd(0x5000, 0x00, 0x00);
    tpCmd(0x4600, 0x00, 0x00);
    tpClearInt();
  } else if (cpuRun && len == 0) {
    tpClearInt();
  } else if (ptExist || gesture) {
    uint8_t d[64];
    if (len > 64) len = 64;
    if (len >= 10 && tpRead(0x0003, d, len) && d[4] <= 0x0A && ptExist) {
      x = ((d[7] & 0xF0) << 4) | d[5];
      y = ((d[7] & 0x0F) << 8) | d[6];
      result = d[8] ? 1 : -1;           // d[8] is the pressure; zero means the finger left
    }
    for (int tries = 0; tries < 4; tries++) {   // finish the conversation so it can report again
      uint8_t h[8];
      if (!tpRead(0xFC02, h, 8)) break;
      int nextLen = h[2] | (h[3] << 8);
      if (h[5] == 0x82) { tpClearInt(); break; }
      if (h[5] == 0x00 && nextLen > 0) { uint8_t rest[32]; tpRead(0x0003, rest, nextLen > 32 ? 32 : nextLen); }
      else break;
    }
  } else if (cpuRun && aux) {
    tpClearInt();
  }
  return result;
}

void updateTouch(unsigned long now) {
  if (!touchOK) return;
  int sx = 0, sy = 0;
  int r = touchPoll(sx, sy);
  float wx = 0, wy = 0;
  if (r != 0) {
    sx = constrain(sx, 0, OUT_PX - 1); sy = constrain(sy, 0, OUT_PX - 1);
    if (TOUCH_FLIP_X) sx = OUT_PX - 1 - sx;
    if (TOUCH_FLIP_Y) sy = OUT_PX - 1 - sy;
    wx = mapXY[sx]; wy = mapXY[sy];                   // screen pixel -> world position
  }
  if (r == 1) {
    friendTrySoon(now, true);
    if (tp.down && now - tp.lastSeen > touchTally.gapMax) touchTally.gapMax = (uint32_t)(now - tp.lastSeen);
    tp.lastSeen = now; lastTouchAt = now;
    if (!tp.down) {
      touchTally.downs++;
      if (touchLogOn) Serial.printf("Touch: finger down at %d,%d (%s)\n", (int)wx, (int)wy, SCREEN_NAME[ui < 11 ? ui : 0]);
      tp.down = true; tp.t0 = now; tp.x0 = wx; tp.y0 = wy; tp.path = 0;
      tp.stroked = false; tp.longFired = false; tp.lastStroke = now;
      tp.onPet = onCreature(wx, wy, 40);
      // Tap, tap, hold on the creature: the secret trick (the two taps came within about a second)
      tp.secret = ui == UI_WORLD && !gameOn && tp.onPet && petTapAt[0] && now - petTapAt[0] < 1400 && now - petTapAt[1] < 800;
      bool wasAsleep = petAsleep();
      logTouches++;
      bool quiet = wasAsleep && (ui == UI_HOUSE || overHouse(wx, wy));   // looking in on it asleep does not wake it
      if (!quiet) {
        stayUp(now);
        if (wasAsleep && isBedtime()) sfxYawn();
      }
      if (gameOn) gameJump();                         // in the game, jump the moment the finger lands
    } else {
      tp.path += hypotf(wx - tp.x, wy - tp.y);
    }
    tp.x = wx; tp.y = wy;
    // Rubbing back and forth on the creature = petting
    if ((ui == UI_WORLD || ui == UI_HOUSE || ui == UI_VISIT) && !gameOn && !hideState && tp.onPet && tp.path > RUB_PATH_PX && onCreature(wx, wy, 60) && now - tp.lastStroke > 320) {
      tp.lastStroke = now; tp.stroked = true; tp.path = 6;
      if (ui == UI_HOUSE) roomPet(now); else if (ui == UI_VISIT) visitPet(now); else doPet(now);   // (at a friend's house it is the friend's creature that is stroked)
    }
    bool still = hypotf(wx - tp.x0, wy - tp.y0) < TAP_STILL_PX;
    if (tp.secret && !tp.longFired && !tp.stroked && now - tp.t0 > 550 && still) {
      tp.longFired = true;                            // (so it does not open the menu as well)
      if (touchLogOn) Serial.println("Touch: tap, tap, hold on the creature: its secret trick");
      doSecret(now);
    }
    if (!tp.longFired && !tp.stroked && now - tp.t0 > HOLD_MS && still) {
      tp.longFired = true;
      if (touchLogOn) Serial.printf("Touch: held still for %lu ms at %d,%d: a long press\n", (unsigned long)(now - tp.t0), (int)tp.x0, (int)tp.y0);
      onLongPress(now);
    }
  } else if (r == -1 && !tp.down) {                   // so quick we only saw the finger leave: a tap
    touchTally.quick++;
    if (touchLogOn) Serial.printf("Touch: a tap at %d,%d so quick that only the lift was seen (%s)\n", (int)wx, (int)wy, SCREEN_NAME[ui < 11 ? ui : 0]);
    friendTrySoon(now, true);
    lastTouchAt = now;
    if (!(petAsleep() && (ui == UI_HOUSE || overHouse(wx, wy)))) stayUp(now);
    if (gameOn) gameJump(); else onTap(wx, wy, now);
    return;
  }
  if (tp.down && r == 0) touchTally.silent++;
  if (tp.down && (r == -1 || now - tp.lastSeen > TOUCH_GONE_MS)) {   // finger is up: decide what it was
    tp.down = false;
    if (r == -1) touchTally.lifts++; else touchTally.timeouts++;
    if (touchLogOn) {
      if (r == -1) Serial.printf("Touch: finger gone after %lu ms (the chip said so): ", (unsigned long)(tp.lastSeen - tp.t0));
      else Serial.printf("Touch: finger gone after %lu ms (no word from the chip for %d ms): ", (unsigned long)(tp.lastSeen - tp.t0), TOUCH_GONE_MS);
    }
    if (tp.longFired || tp.stroked) {
      if (tp.longFired) touchTally.holds++; else touchTally.rubs++;
      if (touchLogOn) Serial.println(tp.longFired ? "the long press, already done" : "petting, already done");
      return;
    }
    // Every touch that gets this far does something (before v0.11 a press of 0.6 to 0.9 s, a tap that slid a few
    // millimetres, and a slow swipe all did nothing):
    float dx = tp.x - tp.x0, dy = tp.y - tp.y0, dist = hypotf(dx, dy);
    unsigned long held = tp.lastSeen - tp.t0;
    bool rubbed = (ui == UI_WORLD || ui == UI_HOUSE || ui == UI_VISIT) && !gameOn && !hideState && tp.onPet && tp.path > RUB_PATH_PX;
    if (dist >= SWIPE_MIN_PX) touchTally.swipes++; else if (rubbed) touchTally.rubs++; else touchTally.taps++;
    if (touchLogOn) {
      if (dist >= SWIPE_MIN_PX) Serial.printf("a swipe of %d,%d from %d,%d\n", (int)dx, (int)dy, (int)tp.x0, (int)tp.y0);
      else if (rubbed) Serial.println("petting");
      else Serial.printf("a tap at %d,%d\n", (int)tp.x0, (int)tp.y0);
    }
    if (dist >= SWIPE_MIN_PX) onSwipe(dx, dy, held, now);          // it ended somewhere else: a swipe, fast or slow
    else if (rubbed) {                                             // a quick little rub on the creature: petting, never a poke
      if (ui == UI_HOUSE) roomPet(now); else if (ui == UI_VISIT) visitPet(now); else doPet(now);
    }
    else onTap(tp.x0, tp.y0, now);                                 // it stayed put, or nearly: a tap where it landed
  }
}

bool imuBegin() {
  uint8_t id = 0;
  if (!i2cRead(IMU_ADDR, 0x00, &id, 1) || id != 0x05) return false;    // QMI8658 answers 0x05
  i2cWrite(IMU_ADDR, 0x02, 0x40);       // CTRL1: address auto-increment
  i2cWrite(IMU_ADDR, 0x03, 0x16);       // CTRL2: accelerometer, +-4 g, about 120 readings a second
  i2cWrite(IMU_ADDR, 0x08, 0x01);       // CTRL7: accelerometer only (the gyro is never used, and costs power)
  return true;
}

// One reading from the motion sensor, in g. False if it did not answer.
bool readAccel(float a[3]) {
  uint8_t b[6];
  if (!i2cRead(IMU_ADDR, 0x35, b, 6)) return false;
  a[0] = (int16_t)(b[0] | (b[1] << 8)) / 8192.0f;
  a[1] = (int16_t)(b[2] | (b[3] << 8)) / 8192.0f;
  a[2] = (int16_t)(b[4] | (b[5] << 8)) / 8192.0f;
  return true;
}
static inline float gDist(const float a[3], const float b[3]) {
  return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

// A shake = three hard jolts inside a second. Any smaller movement counts as someone being there (no nap).
void updateMotion(unsigned long now) {
  if (!imuOK) return;
  float a[3];
  if (!readAccel(a)) return;
  bool seen = accPrev[0] != 0 || accPrev[1] != 0 || accPrev[2] != 0;
  static bool carried = false;                                          // set down after being carried: worth a try for its WiFi
  if (seen && gDist(a, accPrev) > NAP_JOLT_G) { lastMotionAt = now; carried = true; }
  else if (carried && now - lastMotionAt > 60000UL) { carried = false; friendTrySoon(now, false); }
  accPrev[0] = a[0]; accPrev[1] = a[1]; accPrev[2] = a[2];
  float g = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);             // 1.0 when sitting still
  if (fabsf(g - 1.0f) > 0.85f && now - joltAt[2] > 60) {
    joltAt[0] = joltAt[1]; joltAt[1] = joltAt[2]; joltAt[2] = now;
    if (joltAt[0] && now - joltAt[0] < 1000 && now - lastShakeAt > 2500) { lastShakeAt = now; doShake(now); }
  }
}

// ---------- Battery log: what happened, for learning how long a charge lasts ----------
// One line every 10 minutes, plus a line for each event: start-up (with the reason), plugged in, unplugged,
// fell asleep, woke up, clock set, and powered off. Kept in the board's storage across restarts and power-offs.
// Serial key L prints it (paste it into a chat), W wipes it.
#define LOG_EVERY_MIN   10
#define LOG_MAX_BYTES   250000            // about two weeks; then the oldest half is set aside
#define LOG_FILE        "/battlog.csv"
#define LOG_OLD         "/battlog_old.csv"
bool logOK = false, logBootPending = true, logWasAsleep = false, logHadClock = false;
unsigned long nextLogAt = 0, logFastUntil = 0;   // key M: a line every minute for a while, for watching the charger closely

const char* resetWhy() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "power on";
    case ESP_RST_SW:        return "restart (upload or software)";
    case ESP_RST_DEEPSLEEP: return "woke from power-off sleep";
    case ESP_RST_BROWNOUT:  return "BROWNOUT (battery too low)";
    case ESP_RST_PANIC:     return "CRASH";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT:       return "FROZE (watchdog)";
    case ESP_RST_USB:       return "USB reset";
    case ESP_RST_EXT:       return "reset pin";
    default:                return "unknown";
  }
}

void logLine(const char* event, const char* note) {
  if (!logOK) return;
  char when[24] = "-";
  if (timeOK) {
    time_t local = time(nullptr) + utcOffset;
    struct tm t;
    gmtime_r(&local, &t);
    strftime(when, sizeof(when), "%Y-%m-%d %H:%M", &t);
  }
  const char* power = !batPresent ? "usb only" : (charging ? "charging" : "battery");
  char line[200];
  char pct[8] = "";                                      // no percent while charging: the charger props the voltage up
  if (!charging) snprintf(pct, sizeof(pct), "%d", batPct);
  snprintf(line, sizeof(line), "%s,%lu,%s,%.2f,%s,%s,%d,%s,%u,%s\n", when, millis() / 60000UL, event, lastBatV, pct,
           power, (int)runMin, petAsleep() ? "asleep" : "awake", (unsigned)logTouches, note ? note : "");
  logTouches = 0;
  File f = FFat.open(LOG_FILE, FILE_APPEND);
  if (!f) return;
  bool fresh = f.size() == 0;
  if (fresh) f.print("time,minutes_since_start,event,volts,percent,power,battery_minutes,creature,touches,note\n");
  f.print(line);
  bool full = f.size() > LOG_MAX_BYTES;
  f.close();
  if (full) { FFat.remove(LOG_OLD); FFat.rename(LOG_FILE, LOG_OLD); }   // keep the last stretch, drop the one before
}

void logBegin() {
  Serial.println("Opening the battery log (the very first time this can take a little while)...");
  logOK = FFat.begin(true);
  Serial.println(logOK ? "Battery log ready." : "Battery log storage not available; running without it.");
}

// Called every frame from the main loop
void logTick(unsigned long now) {
  if (!logOK) return;
  if (logBootPending) {                    // wait for the first battery reading so the start-up line has a voltage
    if (lastBatV < 0.1f && now < 10000) return;
    logBootPending = false;
    logWasAsleep = petAsleep();
    char note[96];
    if (startNote[0]) snprintf(note, sizeof(note), "v" FW_VERSION "; %s", startNote);   // after an update, say what happened
    else snprintf(note, sizeof(note), "v" FW_VERSION "; %s", resetWhy());
    logLine("start", note);
    nextLogAt = now + LOG_EVERY_MIN * 60000UL;
  }
  if (timeOK && !logHadClock) { logHadClock = true; logLine("clock set", ""); }
  if (petAsleep() != logWasAsleep) { logWasAsleep = petAsleep(); logLine(logWasAsleep ? "fell asleep" : "woke up", ""); }
  if (now >= nextLogAt) { nextLogAt = now + (now < logFastUntil ? 60000UL : LOG_EVERY_MIN * 60000UL); logLine("sample", napping ? "napping" : ""); }
}

void logPrint() {
  if (!logOK) { Serial.println("No battery log on this board."); return; }
  Serial.println("----- battery log: copy from here -----");
  const char* files[2] = { LOG_OLD, LOG_FILE };
  for (int i = 0; i < 2; i++) {
    if (!FFat.exists(files[i])) continue;
    File f = FFat.open(files[i], FILE_READ);
    if (!f) continue;
    while (f.available()) Serial.write(f.read());
    f.close();
  }
  Serial.println("----- end of battery log -----");
}

void logWipe() {
  if (!logOK) return;
  FFat.remove(LOG_FILE); FFat.remove(LOG_OLD);
  Serial.println("Battery log wiped.");
  logLine("log wiped", "");
}

// ---------- Power: battery, backlight, PWR button ----------
void napSettle(unsigned long now);
void powerOff(const char* why) {
  Serial.printf("Powering off: %s\n", why);
  if (napping) napSettle(millis());     // count the nap so far before saving
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);   // a nap's wake-ups must not wake it from power-off
  gpio_hold_dis((gpio_num_t)PIN_BL);
  gpio_hold_dis((gpio_num_t)PIN_PWR_HOLD);
  if (!noSaves) {
    if (visitOn) visitEnd(millis());      // (found in review) switched off at a friend's house: the visit, and the thing left, still go
    logLine("power off", why);
    saveCare();
    savePowerNote();
  }
  ledcWrite(PIN_BL, 0);
  unsigned long start = millis();
  while (digitalRead(PIN_PWR_KEY) == LOW && millis() - start < 6000) delay(20);   // wait for the button to be let go
  digitalWrite(PIN_PWR_HOLD, LOW);      // on battery this cuts the power right here
  delay(400);
  // Still running, so we are on USB. Sleep until the PWR button is pressed.
  esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_PWR_KEY, 0);
  esp_deep_sleep_start();
}

// How full the battery is at a given voltage. There is no gauge chip on this board, so voltage is all we have:
// good to about 10 points on the battery, and meaningless while charging (the charger props the voltage up).
// The table was measured on this board with the 1100 mAh cell (an overnight run to empty, Dec 5-6, 2026):
// each voltage is paired with the share of the run that was still to come. A full battery reads about
// 4.06 V the moment it comes off the charger, so that is 100; the toy switches itself off at 3.30 V.
int lipoPercent(float v) {
  const float volts[12] = { 3.30f, 3.40f, 3.47f, 3.61f, 3.73f, 3.79f, 3.84f, 3.90f, 3.96f, 4.00f, 4.04f, 4.06f };
  const float pct[12]   = { 0,     5,     10,    20,    30,    40,    50,    60,    70,    80,    90,    100 };
  if (v <= volts[0]) return 0;
  for (int i = 1; i < 12; i++) {
    if (v <= volts[i]) return (int)(pct[i - 1] + (pct[i] - pct[i - 1]) * (v - volts[i - 1]) / (volts[i] - volts[i - 1]));
  }
  return 100;
}

// What the status card says about power
void batteryText(char* out, size_t n) {
  if (!batPresent) snprintf(out, n, "USB power");
  else if (charging) snprintf(out, n, "%s", chargedLatch ? "Charged" : "Charging");
  else if (millis() < batSettleUntil) snprintf(out, n, "Battery ...");            // just unplugged: let the reading settle
  else if (batPct <= 5) snprintf(out, n, "Battery empty");
  else snprintf(out, n, "Battery %d%%", ((batPct + 5) / 10) * 10);                // nearest 10: finer would be false precision
}

// Is a computer on the USB port? Certain when true. A plain wall charger does not show up here.
bool usbHostSeen() {
#ifdef SIM_USB_HOST
  return simUsbHost;
#elif defined(ARDUINO_USB_MODE) && defined(ARDUINO_USB_CDC_ON_BOOT) && ARDUINO_USB_MODE == 1 && ARDUINO_USB_CDC_ON_BOOT == 1
  return HWCDC::isPlugged();
#else
  return false;
#endif
}

// Remember the reading and the state, so the next start-up can tell whether it is plugged in
void savePowerNote() {
  prefs.putFloat("runMin", runMin);
  prefs.putFloat("lastV", lastBatV);
  prefs.putBool("plugged", charging);
}

void setCharging(bool on, unsigned long now) {
  if (on == charging) return;
  charging = on;
  prefs.putBool("plugged", on);
  if (on) { happened(EV_CHARGE); friendTrySoon(now, true); }   // (a charger is often at home: worth a try for its WiFi)
  if (!logBootPending) logLine(on ? "plugged in" : "unplugged", "");   // the start-up line already says which
  stateSince = now;
  for (int i = 0; i < 4; i++) vbatHist[i] = vbat;      // judge the trend from this moment, not from before the change
  chargedLatch = false; dropCount = 0;
  if (on) { chargeStartedAt = now; fullSince = 0; }
  else batSettleUntil = now + 60000;                    // unplugged: wait a minute before trusting the percent
}

// Battery voltage every 2 seconds (also called while napping)
void updateBattery(unsigned long now) {
  if (now > nextBatAt) {
    float dtMin = (nextBatAt == 0) ? 0 : (now - (nextBatAt - 2000)) / 60000.0f;
    nextBatAt = now + 2000;
    uint32_t mv = 0;
    for (int i = 0; i < 4; i++) mv += analogReadMilliVolts(PIN_BAT);
    float v = (mv / 4.0f) * 3.0f / 1000.0f / 0.990476f;
    batPresent = v > 2.5f;
    bool first = lastBatV < 0.1f;
    float jump = first ? 0 : v - lastBatV;
    lastBatV = v;
    if (first || fabsf(jump) > 0.12f) vbat = v;                 // a step change: believe it at once
    else vbat = vbat * 0.6f + v * 0.4f;
    if (first) for (int i = 0; i < 4; i++) vbatHist[i] = v;
    if (now > nextBatHistAt) {          // remember a reading per minute to see which way it is heading
      nextBatHistAt = now + 60000;
      for (int i = 0; i < 3; i++) vbatHist[i] = vbatHist[i + 1];
      vbatHist[3] = vbat;
    }
    // Plugged in or not? Voltage alone cannot say: a full battery resting and a battery on the charger read the same.
    // So only believe changes: a computer appearing or leaving, a step up or down, or a steady drift after things settle.
    bool rising  = vbatHist[0] > 2.5f && vbat - vbatHist[0] > 0.06f;
    bool falling = vbatHist[0] > 2.5f && vbat - vbatHist[0] < -0.03f;
    // While napping, and for a few seconds after, the USB link is down even with a computer attached:
    // keep the last answer rather than read that as "unplugged".
    bool hostTrusted = !napping && (!napEnded || now - napEndAt > 10000UL);
    bool host = hostTrusted ? usbHostSeen() : hostWas;
    bool settled = now - stateSince > 180000UL;                  // no second-guessing for 3 minutes after a change
    if (!batPresent) setCharging(true, now);
    else if (host) { hostWas = true; setCharging(true, now); }   // a computer is attached: no guessing needed
    else if (hostWas) { hostWas = false; setCharging(false, now); }   // and now it is gone: unplugged for certain
    else if (first) {
      // Just started, so there is no step to see. Compare with the note saved before the restart:
      // well above the last battery reading = a charger is lifting it; about where a charging reading was = still plugged in.
      float savedV = prefs.getFloat("lastV", 0);
      bool wasPlugged = prefs.getBool("plugged", false);
      if (savedV > 2.5f && (wasPlugged ? v > savedV - 0.08f : v > savedV + 0.12f)) setCharging(true, now);
    }
    else if (jump > 0.12f) setCharging(true, now);
    else if (jump < -0.12f) setCharging(false, now);
    else if (settled && !charging && rising) setCharging(true, now);
    else if (settled && charging && falling) setCharging(false, now);   // unplugged from a wall charger when full: no step, but it sags
    // A battery that has finished charging rests steady, a little under the charging voltage, and carries no load
    // while the charger is there. Pull the plug and it reads a few hundredths of a volt lower at once. So: steady
    // for the last few minutes, not in the middle of charging, and now lower for ten seconds = unplugged.
    float restHigh = fmaxf(vbatHist[0], fmaxf(vbatHist[1], vbatHist[2]));
    float restLow = fminf(vbatHist[0], fminf(vbatHist[1], vbatHist[2]));
    bool resting = restLow > 2.5f && restHigh - restLow <= 0.012f && restHigh < 4.14f;
    if (charging && !host && settled && resting && vbat < restHigh - 0.025f) { if (++dropCount >= 5) setCharging(false, now); }
    else dropCount = 0;
    // "Charged" on the card: after 20 minutes at the top, or once it is resting steady near the top (the board's
    // CHG light has gone out). It stays until the plug is pulled.
    if (!charging || vbat < 4.00f) chargedLatch = false;
    else if (fullSince && now - fullSince > 20UL * 60000UL) chargedLatch = true;
    else if (settled && resting && vbat > 4.05f) chargedLatch = true;
    // A stretch on the battery ends once charging has lasted 3 minutes (a blip does not reset the count)
    if (charging && runMin > 0 && now - chargeStartedAt > 180000UL) {
      if (runMin >= 5) { lastRunMin = (uint16_t)runMin; prefs.putUShort("lastRun", lastRunMin); }
      runMin = 0; prefs.putFloat("runMin", 0);
    }
    if (charging && vbat > 4.15f) { if (!fullSince) fullSince = now; } else fullSince = 0;
    batPct = lipoPercent(vbat);
    if (batPresent && !charging) {                               // time on the battery, kept across restarts
      runMin += dtMin;
    }
    if (batPresent && now > nextRunSaveAt) { nextRunSaveAt = now + 5UL * 60000UL; savePowerNote(); }
    // Empty battery: save and switch off. Once it has seen a healthy battery since power-on, 15 seconds under
    // 3.30 V is enough. If it started up already low it has not, so it waits for 3 steady minutes instead: long
    // enough that one odd reading cannot switch it off, and that a charger quietly lifting the voltage shows.
    if (vbat > 3.50f) batSeenOk = true;
    bool climbing = vbatHist[0] > 2.5f && vbat - vbatHist[0] > 0.03f;
    if (batPresent && !charging && vbat < 3.30f && (batSeenOk || !climbing)) {
      if (!lowBatSince) lowBatSince = now;
      else if (now - lowBatSince > (batSeenOk ? 15000UL : 180000UL))
        powerOff(batSeenOk ? "battery is empty" : "battery is empty (already low at start-up)");
    } else lowBatSince = 0;
    // Never set up, on the battery, and nobody has touched it for 10 minutes: most likely it got switched on
    // by accident inside its gift box. Switch off rather than run the battery flat before it is unwrapped.
    if (!everSetUp && batPresent && !charging && now - lastTouchAt > 600000UL) powerOff("never set up and left alone");
  }
}

void updatePower(unsigned long now) {
  updateBattery(now);
  // Backlight: dim while it sleeps, wake up for a touch
  float target = (petAsleep() && now - lastTouchAt > 12000) ? BRIGHT_SLEEP : BRIGHT_DAY;
  blNow += (target - blNow) * 0.08f;
  ledcWrite(PIN_BL, (uint32_t)(blNow * 10.23f));
  // PWR button: a short press opens the menu (or goes home, or jumps: see pwrTap), a 2-second hold powers off
  bool pressed = digitalRead(PIN_PWR_KEY) == LOW;
  if (!pwrArmed) { if (!pressed && now > 1500) pwrArmed = true; }      // ignore the press that switched it on
  else if (pressed) {
    if (!pwrDownAt) pwrDownAt = now;
    else if (now - pwrDownAt > 2000) powerOff("PWR button");
  } else {
    if (pwrWokeIt) { pwrWokeIt = false; lastTouchAt = now; }           // the press that ended a nap: awake, and that is all
    else if (pwrDownAt && now - pwrDownAt >= 40 && now - pwrDownAt < 900) pwrTap(now);
    pwrDownAt = 0;
  }
}

// ---------- Naps: dark screen, sleeping processor, wakes when moved, touched, or on PWR ----------
// The battery log showed that dimming does little: the processor drawing pictures is the big cost. So when
// nobody is around it stops drawing, switches the backlight off and puts the processor into light sleep,
// waking every NAP_POLL_MS to feel for movement. Light sleep keeps everything in memory, so waking is instant
// and the world carries on where it was. The clock keeps running; the needs drain for the time napped.

// How long since anyone was around: touched, moved, or music heard or playing. Its habit's wiggle does not count:
// a unit whose habit is a wiggle every minute or so never napped by day until v0.11.2.
unsigned long quietFor(unsigned long now) {
  unsigned long last = lastTouchAt;
  if (!travelNap && lastMotionAt > last) last = lastMotionAt;         // (with travel naps on, being carried is not company)
  if (napEnded && napEndAt > last) last = napEndAt;
  if (heardUntil > last) last = heardUntil;
  return (long)(now - last) > 0 ? now - last : 0;
}

bool napWanted(unsigned long now) {
  if (noNaps || !everSetUp || gameOn || ui != UI_WORLD) return false;
  if (netJob != 0 || wifiBusy || otaInstallNow) return false;
  if (otaState == 1 && (!batPresent || charging || batPct >= OTA_MIN_BATTERY)) return false;   // let a waiting update go in first
  if (now < eatUntil || now < dizzyUntil || hopT >= 0 || ball.on || treat.on || hideState) return false;
  if (isBedtime() && !petAsleep()) return false;         // up past bedtime: let it go back to bed first
  if (petAsleep()) return now - asleepSince > NAP_NIGHT_MIN * 60000UL && quietFor(now) > NAP_NIGHT_MIN * 60000UL;
  unsigned long need = NAP_AFTER_MIN * 60000UL;
  // Travel naps: woken by movement, never touched since, and still on the move: it is being carried, not watched
  if (travelNap && napEnded && napEndMoved && (long)(lastTouchAt - napEndAt) < 0 && now - lastMotionAt < 20000UL) need = TRAVEL_RENAP_MIN * 60000UL;
  return quietFor(now) > need;
}

// Count the time napped so far against the needs (the frame loop only counts time it draws)
void napSettle(unsigned long now) {
  float days = (now - napDrainedAt) / 86400000.0f;
  napDrainedAt = now;
  needFood = fmaxf(0.0f, needFood - FOOD_PER_DAY * days);
  needFun  = fmaxf(0.0f, needFun - FUN_PER_DAY * days);
  needLove = fmaxf(0.0f, needLove - LOVE_PER_DAY * days);
}

void napBegin(unsigned long now) {
  napping = true;
  napStartAt = napDrainedAt = now;
  napOddWakes = 0;
  saveCare();
  napTravel = travelNap && imuOK && now - lastMotionAt < 30000UL;      // on the move as it nods off: movement will not wake it
  napMovedAt = now;
  logLine("nap", napTravel ? "travel" : (petAsleep() ? "asleep" : "awake"));
  Serial.printf("Napping (left alone %lu min). Move it, touch it, or press PWR to wake it.\n", quietFor(now) / 60000UL);
  Serial.flush();
  if (!imuOK || !readAccel(napRef)) { napRef[0] = accPrev[0]; napRef[1] = accPrev[1]; napRef[2] = accPrev[2]; }
  accPrev[0] = napRef[0]; accPrev[1] = napRef[1]; accPrev[2] = napRef[2];
  ledcWrite(PIN_BL, 0);
  blNow = 0;                                             // it fades back up after waking
  // Keep the power latch and the dark backlight exactly as they are while the processor sleeps
  gpio_sleep_sel_dis((gpio_num_t)PIN_PWR_HOLD);
  gpio_sleep_sel_dis((gpio_num_t)PIN_BL);
  gpio_sleep_sel_dis((gpio_num_t)PIN_PWR_KEY);
  gpio_sleep_sel_dis((gpio_num_t)PIN_TP_INT);
  gpio_hold_en((gpio_num_t)PIN_PWR_HOLD);
  gpio_hold_en((gpio_num_t)PIN_BL);
  // Wake-ups: a timer to feel for movement, the PWR button, and the touch chip's pin if it is quiet now
  // (if it is already low, the chip would wake us at once, so touch is checked on each timer wake instead)
  esp_sleep_enable_timer_wakeup((uint64_t)NAP_POLL_MS * 1000ULL);
  gpio_wakeup_enable((gpio_num_t)PIN_PWR_KEY, GPIO_INTR_LOW_LEVEL);
  pinMode(PIN_TP_INT, INPUT_PULLUP);
  napTouchWake = touchOK && digitalRead(PIN_TP_INT) == HIGH;
  if (napTouchWake) gpio_wakeup_enable((gpio_num_t)PIN_TP_INT, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
}

void napEnd(unsigned long now, const char* why) {
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  gpio_wakeup_disable((gpio_num_t)PIN_PWR_KEY);
  gpio_wakeup_disable((gpio_num_t)PIN_TP_INT);
  gpio_hold_dis((gpio_num_t)PIN_PWR_HOLD);
  gpio_hold_dis((gpio_num_t)PIN_BL);
  napSettle(now);
  napping = false;
  napEnded = true;
  napEndAt = now;
  lastFrame = now;
  rowsKnown = false;                                     // (v0.11.17) the first picture after a nap goes out whole: nothing is taken
                                                         // for granted about a screen that was left dark, perhaps for hours
  unsigned long mins = (now - napStartAt) / 60000UL;
  char note[40];
  snprintf(note, sizeof(note), "%s; %lu min", why, mins);
  logLine("nap over", note);
  Serial.printf("Woke from a nap: %s, after %lu min.\n", why, mins);
  if (strcmp(why, "PWR") == 0) pwrWokeIt = true;        // that press woke it; it does not open the menu as well
  napEndMoved = strcmp(why, "moved") == 0;
  napTravel = false;
  if (mins >= 10) happened(EV_WOKE);
  friendTrySoon(now, !napEndMoved);                      // it may have been carried home while it napped
  if (!petAsleep()) {                                    // a stretch and a blink, as if it had dozed off too
    startHop(5);
    blinkUntil = now + 450;
    pet.mode = P_IDLE; pet.nextAt = now + 2000;
    sfxYawn();
  }
}

// One look while napping: sleep until the next poll (or a button or touch), then decide whether to wake
void napStep() {
  static bool refusedShown = false;
  int r = esp_light_sleep_start();
  if (r != 0) {                                          // the chip would not sleep: at least do not spin
    if (!refusedShown) {
      refusedShown = true;
      char note[32]; snprintf(note, sizeof(note), "error %d", r);
      Serial.printf("Light sleep refused (%s); napping with the screen off only.\n", note);
      logLine("light sleep refused", note);
    }
    delay(NAP_POLL_MS);
  }
  unsigned long now = millis();
  bool pinWoke = (esp_sleep_get_wakeup_causes() & (1UL << ESP_SLEEP_WAKEUP_GPIO)) != 0;
  const char* why = nullptr;
  if (digitalRead(PIN_PWR_KEY) == LOW) why = "PWR";
  if (!why && pinWoke) {
    int x, y;
    if (touchPoll(x, y) != 0) why = "touch";
    else if (++napOddWakes >= 3 && napTouchWake) {       // the pin is waking us for nothing: fall back to looking
      napTouchWake = false;
      gpio_wakeup_disable((gpio_num_t)PIN_TP_INT);
    }
  }
  if (!why && imuOK) {
    float a[3];
    if (readAccel(a)) {
      if (napTravel) {                                   // a travel nap: movement is expected, and does not wake it
        if (gDist(a, accPrev) > NAP_JOLT_G) napMovedAt = now;
        else if (now - napMovedAt > TRAVEL_STILL_S * 1000UL) {          // set down: from here on it is an ordinary nap
          napTravel = false;
          napRef[0] = a[0]; napRef[1] = a[1]; napRef[2] = a[2];
          logLine("nap", "set down");
        }
      } else if (gDist(a, napRef) > NAP_WAKE_G || gDist(a, accPrev) > NAP_JOLT_G) why = "moved";
      accPrev[0] = a[0]; accPrev[1] = a[1]; accPrev[2] = a[2];
    }
  }
  if (!why && !napTouchWake && touchOK) { int x, y; if (touchPoll(x, y) != 0) why = "touch"; }
  if (now - napDrainedAt >= 60000UL) napSettle(now);    // needs keep draining (a minute at a time: tiny steps get lost to rounding)
  updateBattery(now);                                    // keeps counting time on the battery, and can switch off when empty
  logTick(now);
  if (why) {
    if (strcmp(why, "moved") == 0) lastMotionAt = now;     // at night: the screen comes on, it stays asleep
    else {
      lastTouchAt = now;
      // the touch itself is handled by the frame loop, which knows where it landed (a tap on the house at night is quiet)
    }
    napEnd(now, why);
  }
}

// ---------- Microphone: loud, steady sound = dance ----------
void updateMic(unsigned long now) {
#if USE_MIC
  if (!micOK) return;
  size_t got = mic.readBytes((char*)micBuf, sizeof(micBuf));
  int n = (int)(got / (sizeof(int32_t) * 2));         // stereo frames
  if (n <= 0) return;
  float best = 0;
  for (int ch = 0; ch < 2; ch++) {                    // the mic is on one of the two channels; use the louder
    double mean = 0;
    for (int i = 0; i < n; i++) mean += (micBuf[i * 2 + ch] >> 14);
    mean /= n;
    double sum = 0;
    for (int i = 0; i < n; i++) { double d = (micBuf[i * 2 + ch] >> 14) - mean; sum += d * d; }
    float rms = sqrtf((float)(sum / n));
    if (rms > best) best = rms;
  }
  if (now < soundBusyUntil) best = 0;                 // do not dance to our own beeps
  float target = clamp01((20.0f * log10f(best + 1.0f) - 30.0f) / 55.0f);
  micLevel += (target - micLevel) * (target > micLevel ? 0.5f : 0.15f);

  if (micLevel > MIC_DANCE_LEVEL) {
    if (!loudSince) loudSince = now;
    lastLoud = now;
  } else if (now - lastLoud > 500) {
    loudSince = 0;
  }
  if (loudSince && now - loudSince > 1500) danceUntil = heardUntil = now + 2500;   // steady for 1.5 s, keep going 2.5 s after
#endif
}

// ---------- Getting the picture onto the screen ----------
// The world is 240x240. The screen is 412x412. Each screen pixel shows the nearest world pixel.
void buildMap() {
  sentOK = false; rowsKnown = false;                     // (the same canvas would now look different on the glass)
  for (int i = 0; i < OUT_PX; i++) {
    if (viewZoom) mapXY[i] = (uint8_t)(17 + i / 2);              // exact 2x: world 17..222 is visible
    else          mapXY[i] = (uint8_t)((i * WORLD) / OUT_PX);    // whole world, stretched 1.72x
  }
}

// How the picture goes to the screen (v0.11.13 as a trial; the usual way since v0.11.15): STRIP_ROWS screen rows at
// a time are built in the fast memory, already in the order the screen wants its bytes, and each strip is sent as
// it is. The old way (sendRunOld below; serial key 1) builds the picture in the big, slow memory and hands it over
// in one go, where the screen library copies it out again piece by piece: on a board that took twice as long. The
// window is opened once and each strip carries on where the last one ended, which is how the library itself sends
// a long picture. The picture on the glass is the same, dot for dot. Both ways take any run of screen rows, from
// y0 up to but not including y1, so that the rows trial can use either.
#define STRIP_ROWS 4
alignas(16) uint16_t stripBuf[STRIP_ROWS * OUT_PX];      // 3.3 KB of the fast memory
void sendRunStrips(int y0, int y1) {
  tft->startWrite();
  tft->writeAddrWindow(0, y0, OUT_PX, y1 - y0);
  int prevSy = -1;
  const uint16_t* prevRow = nullptr;                     // (the last row built; in the strip before, when this is a strip's first row)
  for (int dy = y0; dy < y1; ) {
    int rows = y1 - dy < STRIP_ROWS ? y1 - dy : STRIP_ROWS;
    for (int r = 0; r < rows; r++, dy++) {
      uint16_t* row = stripBuf + r * OUT_PX;
      int sy = mapXY[dy];
      if (sy == prevSy) { if (row != prevRow) memcpy(row, prevRow, OUT_PX * 2); }
      else {
        const uint16_t* src = cbuf + sy * WORLD;
        for (int dx = 0; dx < OUT_PX; dx++) {
#if SWAP_RED_BLUE
          uint16_t v = src[mapXY[dx]];
          v = (uint16_t)((v >> 8) | (v << 8));
          v = (uint16_t)((v << 11) | (v & 0x07E0) | (v >> 11));
          row[dx] = (uint16_t)((v >> 8) | (v << 8));
#else
          row[dx] = src[mapXY[dx]];                      // the canvas keeps the high byte first, which is what the screen wants
#endif
        }
      }
      prevSy = sy; prevRow = row;
    }
    paceMark(PP_STRETCH);
    tft->writeBytes((uint8_t*)stripBuf, (uint32_t)rows * OUT_PX * 2);
    paceMark(PP_SEND);
  }
  tft->endWrite();
}
// The old way: the rows are stretched into the big memory and handed to the screen library in one go
void sendRunOld(int y0, int y1) {
  int prevSy = -1;
  uint16_t* prevRow = nullptr;
  for (int dy = y0; dy < y1; dy++) {
    int sy = mapXY[dy];
    uint16_t* row = outBuf + dy * OUT_PX;
    if (sy == prevSy) memcpy(row, prevRow, OUT_PX * 2);
    else {
      const uint16_t* src = cbuf + sy * WORLD;
      for (int dx = 0; dx < OUT_PX; dx++) {
        uint16_t v = src[mapXY[dx]];
        v = (uint16_t)((v >> 8) | (v << 8));          // canvas stores the high byte first
#if SWAP_RED_BLUE
        v = (uint16_t)((v << 11) | (v & 0x07E0) | (v >> 11));
#endif
        row[dx] = v;
      }
    }
    prevSy = sy; prevRow = row;
  }
  paceMark(PP_STRETCH);
  panel->draw16bitRGBBitmap(0, y0, outBuf + (size_t)y0 * OUT_PX, OUT_PX, y1 - y0);
  paceMark(PP_SEND);
}

// (v0.11.14) A sum over the canvas that changes when any dot does, or when two dots change places
uint64_t canvasSum() {
  uint32_t a = 1, b = 0;
  const uint16_t* end = cbuf + WORLD * WORLD;
  for (const uint16_t* p = cbuf; p < end; p++) { a += *p; b += a; }
  return ((uint64_t)b << 32) | a;
}

// (v0.11.15) A sum over one canvas row that changes when any of its dots does, or when dots change places
uint64_t rowSumOf(int sy) {
  uint32_t a = 1, b = 0;
  const uint16_t* p = cbuf + sy * WORLD;
  for (int i = 0; i < WORLD; i++) { a += p[i]; b = (b + p[i]) * 0x9E3779B5u; }
  return ((uint64_t)b << 32) | a;
}
// (v0.11.15, as built since v0.11.17) A sum is kept for every canvas row as it was last sent, and only the screen
// rows whose canvas row adds up differently now are sent, in as few runs as they make. In calm weather that is one
// row in five; in rain it is nearly all of them and nothing is saved. Any whole picture sent another way, and a
// change of the picture style, make the next one go out whole.
// (v0.11.17) Besides those, a band of ROLL_ROWS canvas rows is sent with every picture whether it changed or not.
// The band moves down the picture, so every row of the glass is written again every four seconds: a row the glass
// got wrong (a glitch on the wires) puts itself right, instead of standing there until the picture next changes
// under it. A still picture has rows that do not change for as long as it is up.
void presentFrame() {
  if (!cbuf || !outBuf) return;
  sentOK = false;                                        // (v0.11.14) whoever sends a picture, the one remembered is no longer the one on the glass
  if (!rowsOn) {
    rowsKnown = false;
    if (stripsOn) sendRunStrips(0, OUT_PX); else sendRunOld(0, OUT_PX);
    paceRows = OUT_PX;
    return;
  }
  uint8_t changed[WORLD];
  bool any = false;
  for (int sy = 0; sy < WORLD; sy++) {
    uint64_t sum = rowSumOf(sy);
    changed[sy] = !rowsKnown || sum != rowSum[sy];
    rowSum[sy] = sum;
    if (changed[sy]) any = true;
  }
  rowsKnown = true;
  if (!any) paceUnsent = true;                           // (for the stopwatch: nothing had changed; only the band goes)
  for (int k = 0; k < rollRows; k++) { changed[rollRow] = 1; rollRow = (uint8_t)((rollRow + 1) % WORLD); }
  paceMark(PP_SAME);
  for (int dy = 0; dy < OUT_PX; ) {
    if (!changed[mapXY[dy]]) { dy++; continue; }
    int y0 = dy;
    while (dy < OUT_PX && changed[mapXY[dy]]) dy++;
    if (stripsOn) sendRunStrips(y0, dy); else sendRunOld(y0, dy);
    paceRows += (uint16_t)(dy - y0);
  }
}

// ---------- WiFi, clock, and weather ----------
String urlEncode(const String& in) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (unsigned int i = 0; i < in.length(); i++) {
    char ch = in[i];
    if (isalnum((unsigned char)ch) || ch == '-' || ch == '_' || ch == '.') out += ch;
    else { out += '%'; out += hex[(ch >> 4) & 15]; out += hex[ch & 15]; }
  }
  return out;
}

// (v0.11.19) Every request the toy makes checks the server's certificate: the weather, the place, the relay and
// updates alike. There is no plain HTTP anywhere, and no request that takes a certificate on trust. If a checked
// request fails, that thing is done without until the next visit: there is nothing to fall back to.
bool httpsGetChecked(const String& url, String& body);    // (defined further down, with the update code)

// A place rounded to a tenth of a degree (about 11 km, 7 miles): enough for a forecast, and all that is ever
// kept or sent.
static inline float tenth(float v) { return roundf(v * 10.0f) / 10.0f; }

// Find "key": in json at or after `from`; returns the index of the value, or -1
int jsonValueAt(const String& js, int from, const char* key) {
  String k = String("\"") + key + "\"";
  int i = from;
  while (true) {
    i = js.indexOf(k, i);
    if (i < 0) return -1;
    int j = i + k.length();
    while (j < (int)js.length() && js[j] == ' ') j++;
    if (j < (int)js.length() && js[j] == ':') {
      j++;
      while (j < (int)js.length() && js[j] == ' ') j++;
      return j;
    }
    i += k.length();
  }
}
bool jsonNumber(const String& js, int from, const char* key, float& out) {
  int j = jsonValueAt(js, from, key);
  if (j < 0) return false;
  char c = js[j];
  if (!(c == '-' || (c >= '0' && c <= '9'))) return false;
  out = js.substring(j, j + 24).toFloat();
  return true;
}
bool jsonString(const String& js, int from, const char* key, String& out) {
  int j = jsonValueAt(js, from, key);
  if (j < 0 || js[j] != '"') return false;
  int e = js.indexOf('"', j + 1);
  if (e < 0) return false;
  out = js.substring(j + 1, e);
  return true;
}

// "Match my location": pick the scene from the state or region name
int autoSceneFor(const String& r) {
  const char* desert[] = { "Arizona", "Nevada", "New Mexico", "Utah" };
  const char* nw[]     = { "Washington", "Oregon", "Idaho", "Montana", "Alaska", "British Columbia", "Colorado", "Wyoming" };
  const char* beach[]  = { "California", "Florida", "Hawaii" };
  for (int i = 0; i < 4; i++) if (r == desert[i]) return SC_DESERT;
  for (int i = 0; i < 8; i++) if (r == nw[i]) return SC_NORTHWEST;
  for (int i = 0; i < 3; i++) if (r == beach[i]) return SC_BEACH;
  return SC_CITY;
}

void resolveScene() {
  int want = scene;
  if (sceneSel >= 1 && sceneSel <= SC_COUNT) want = sceneSel - 1;
  else if (region.length()) want = autoSceneFor(region);
  if (want != scene) {
    scene = want;
    pet.x = 120; pet.mode = P_IDLE; pet.nextAt = 0;
    petInside = false; doorAnim = 0;
    snowAmt = 0; wetAmt = 0;
    prefs.putUChar("scene", (uint8_t)scene);
    Serial.printf("Scene -> %s\n", SCENE_NAME[scene]);
  }
}

bool geocodeCity() {
  if (!city.length()) return false;
  String body;
  String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=" + urlEncode(city);
  if (!httpsGetChecked(url, body)) return false;
  int r = body.indexOf("\"results\"");
  if (r < 0) { Serial.println("City not found. Check the spelling in the setup screen."); return false; }
  float la, lo;
  if (!jsonNumber(body, r, "latitude", la) || !jsonNumber(body, r, "longitude", lo)) return false;
  lat = tenth(la); lon = tenth(lo); haveLoc = true;
  String name = city;
  jsonString(body, r, "name", name);
  region = "";
  jsonString(body, r, "admin1", region);
  prefs.putFloat("lat", lat); prefs.putFloat("lon", lon); prefs.putBool("haveLoc", true);
  prefs.putString("region", region);
  Serial.printf("Location: %s, %s (%.1f, %.1f)\n", name.c_str(), region.c_str(), lat, lon);
  wantResolveScene = true;
  return true;
}

// No city typed in: ask the relay roughly where this internet connection is (v0.11.19; see WHERE_URL).
// The answer is "ok", then "p <latitude> <longitude> <region>", already rounded to a tenth of a degree.
// Phone hotspots and VPNs can land in the wrong town. If it cannot be asked, the place it had before stays.
bool locateByInternet() {
  String body;
  if (!httpsGetChecked(WHERE_URL, body)) return false;
  int p = body.indexOf("\np ");
  if (body.indexOf("ok") != 0 || p < 0) return false;
  float la = 0, lo = 0; int used = 0;
  if (sscanf(body.c_str() + p + 3, "%f %f%n", &la, &lo, &used) < 2) return false;
  if (!(la >= -90 && la <= 90 && lo >= -180 && lo <= 180)) return false;
  String rg = body.substring(p + 3 + used);
  int nl = rg.indexOf('\n');
  if (nl >= 0) rg = rg.substring(0, nl);
  rg.trim();
  lat = tenth(la); lon = tenth(lo); haveLoc = true; locatedThisBoot = true;
  placeName = ""; region = rg;
  prefs.putFloat("lat", lat); prefs.putFloat("lon", lon); prefs.putBool("haveLoc", true);
  prefs.putString("region", region);
  Serial.printf("Found roughly where this internet connection is: %s (%.1f, %.1f)\n", region.c_str(), lat, lon);
  wantResolveScene = true;
  return true;
}

// Turn the weather service's code + wind + temperature into one of our ten states.
// Priority: storm > rain > snow > dust > wind > hot > cold > fog > cloudy > clear
Weather pickWeather() {
  int c = wxCode;
  bool storm = (c >= 95);
  bool snow  = (c >= 71 && c <= 77) || c == 85 || c == 86;
  bool rain  = (c >= 51 && c <= 67) || (c >= 80 && c <= 82);
  bool fog   = (c == 45 || c == 48);
  bool windy = (windMph >= 20 || gustMph >= 30);
  if (storm) return W_STORM;
  if (rain)  return W_RAIN;
  if (snow)  return W_SNOW;
  if (windy && scene == SC_DESERT) return W_DUST;
  if (windy) return W_WIND;
  if (tempF >= 100) return W_HOT;
  if (tempF <= 45)  return W_COLD;
  if (fog)   return W_FOG;
  if (c == 2 || c == 3) return W_CLOUDY;
  return W_CLEAR;
}

bool fetchWeather() {
  if (!haveLoc) return false;
  String body;
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(tenth(lat), 1) + "&longitude=" + String(tenth(lon), 1) +
               "&current=temperature_2m,weather_code,wind_speed_10m,wind_gusts_10m"
               "&temperature_unit=fahrenheit&wind_speed_unit=mph&timezone=auto";
  if (!httpsGetChecked(url, body)) return false;
  float v;
  if (jsonNumber(body, 0, "utc_offset_seconds", v)) {
    if (!zoneOK) wantZoneFirst = true;                             // (v0.11.18) its first time zone: see diaryZoneFirst
    utcOffset = (long)v; zoneOK = true; prefs.putLong("utcOff", utcOffset);
  }
  int cur = jsonValueAt(body, 0, "current");
  if (cur < 0) return false;
  float t, code;
  if (!jsonNumber(body, cur, "temperature_2m", t) || !jsonNumber(body, cur, "weather_code", code)) return false;
  tempF = t; wxCode = (int)code;
  if (jsonNumber(body, cur, "wind_speed_10m", v)) windMph = v;
  if (jsonNumber(body, cur, "wind_gusts_10m", v)) gustMph = v;
  haveWx = true;
  Serial.printf("Weather: %.0f F, code %d, wind %.0f mph, gusts %.0f mph\n", tempF, wxCode, windMph, gustMph);
  return true;                         // the main loop puts the new weather on screen
}

void syncClock() {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");     // keep the system clock in UTC; we add the offset ourselves
  unsigned long start = millis();
  while (time(nullptr) < 1700000000 && millis() - start < 5000) delay(100);
  timeOK = time(nullptr) > 1700000000;
  Serial.println(timeOK ? "Clock set." : "Clock not set yet.");
  if (timeOK) wantTimeAway = true;
}

// The clock runs on the chip's own timer during naps, and that timer drifts (a minute or so over a 2-hour nap).
// So once it is more than 2 hours since the last check, ask the internet clock again while WiFi is on.
unsigned long lastClockSyncAt = 0;
volatile long clockFixS = 0; volatile bool wantClockNote = false;
void resyncClock() {
  if (lastClockSyncAt && millis() - lastClockSyncAt < 2UL * 3600000UL) return;
  time_t before = time(nullptr);
  unsigned long t0 = millis();
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED && millis() - t0 < 3000) delay(50);
  if (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) return;
  lastClockSyncAt = millis();
  clockFixS = (long)(time(nullptr) - before) - (long)((millis() - t0) / 1000);
  if (clockFixS > 2 || clockFixS < -2) { wantClockNote = true; Serial.printf("Clock re-synced: it was off by %ld s.\n", -clockFixS); }
}

// (v0.11.21) The clock that came late. At start-up the toy waits five seconds for the internet clock, and until now, if
// the answer took longer than that, it did not look again until its next full visit to the internet: twenty minutes of
// demo mode with the weather already fetched and the relay answering every minute (seen on a real unit, Dec 24). The
// answer usually does arrive a moment later, while the weather is being fetched. So it is looked for again at the end of
// every visit, and a toy that still has no clock asks again on each one-minute visit for waves, for two seconds at most.
bool clockArrived() {
  if (timeOK) return true;
  if (time(nullptr) <= 1700000000) return false;
  timeOK = true; lastClockSyncAt = millis(); wantTimeAway = true;
  Serial.println("Clock set.");
  return true;
}
void clockAskAgain() {
  if (clockArrived()) return;
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  unsigned long start = millis();
  while (time(nullptr) <= 1700000000 && millis() - start < 2000) delay(100);
  clockArrived();
}

void wifiOff() {
  WiFi.disconnect(false);      // keep the saved network
  WiFi.mode(WIFI_OFF);
  wifiBusy = false;
}

// ---------- Over-the-air updates ----------
// Once a day, while WiFi is on for the weather, it reads a small manifest from the project's GitHub repository:
// the newest published version, its file name, size and checksum, and optionally which units it is for.
// A newer version waits until the toy is asleep or has been left alone, then downloads into the spare half of
// the flash, is checked against the checksum, and only then takes over. Both requests check GitHub's
// certificate, so nothing on the owner's WiFi can pass itself off as GitHub. If the new version fails to
// start, the board goes back to the old one and that version is skipped.

// The certificate authorities the board trusts, built into the ESP32 core
extern const uint8_t rootca_crt_bundle_start[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t rootca_crt_bundle_end[] asm("_binary_x509_crt_bundle_end");

#ifdef CONFIG_APP_ROLLBACK_ENABLE
// Tell the core not to approve a freshly installed version the moment it starts. It has to get as far as
// drawing the world first (see loop); if it crashes or hangs before that, the next start is the old version.
extern "C" bool verifyRollbackLater() { return true; }
#endif

// Is version a newer than b? Compares "0.6.10" and "0.6.9" number by number. Returns 1, 0 or -1.
int versionCompare(const char* a, const char* b) {
  for (int i = 0; i < 3; i++) {
    char* end;
    long x = strtol(a, &end, 10); a = end;
    long y = strtol(b, &end, 10); b = end;
    if (x != y) return x > y ? 1 : -1;
    if (*a == '.') a++;
    if (*b == '.') b++;
  }
  return 0;
}

// A secure request that checks the server's certificate. Used for everything to do with updates.
bool httpsGetChecked(const String& url, String& body) {
  WiFiClientSecure tls;
  HTTPClient http;
  tls.setCACertBundle(rootca_crt_bundle_start, (size_t)(rootca_crt_bundle_end - rootca_crt_bundle_start));
  tls.setHandshakeTimeout(8);
  http.setConnectTimeout(6000);
  http.setTimeout(8000);
  if (!http.begin(tls, url)) return false;
  int code = http.GET();
  if (code == 200) body = http.getString();
  Serial.printf("GET %s -> %d (certificate checked)\n", url.c_str(), code);
  if (code < 0) {
    char why[96] = "";
    tls.lastError(why, sizeof(why));
    Serial.printf("  secure connection error: %s (free memory %u)\n", why, (unsigned)ESP.getFreeHeap());
  }
  http.end();
  return code == 200;
}

// Ask GitHub whether a newer version is published for this unit. Runs on the internet task.
void otaCheck() {
  if (!timeOK) { Serial.println("Update check skipped: the clock is not set, so certificates cannot be checked."); return; }
  String body;
  if (!httpsGetChecked(String(OTA_BASE) + "manifest.json", body)) {
    otaNextCheckAt = millis() + 3600000UL;
    Serial.println("Update check failed; trying again in an hour.");
    return;
  }
  otaNextCheckAt = millis() + OTA_CHECK_HOURS * 3600000UL;
  String ver, bin, md5, units, notes;
  float size = 0;
  if (!jsonString(body, 0, "version", ver) || !jsonString(body, 0, "bin", bin) || !jsonString(body, 0, "md5", md5) || !jsonNumber(body, 0, "size", size)) {
    Serial.println("Update check: could not read the manifest.");
    return;
  }
  jsonString(body, 0, "units", units);
  jsonString(body, 0, "notes", notes);
  if (versionCompare(ver.c_str(), FW_VERSION) <= 0) {
    Serial.printf("Up to date: this is v%s and the newest published is v%s.\n", FW_VERSION, ver.c_str());
    return;
  }
  if (units.length() && units.indexOf(unitId) < 0) {
    Serial.printf("v%s is published, but not for this unit (%s) yet.\n", ver.c_str(), unitId);
    return;
  }
  if (ver == otaSkip) {
    Serial.printf("v%s would not start on this unit before, so it is being skipped.\n", ver.c_str());
    return;
  }
  if (size < 100000 || size > 3000000 || md5.length() != 32 || ver.length() > 15 || bin.length() > 39 || bin.indexOf('/') >= 0) {
    Serial.println("Update check: the manifest does not look right; ignoring it.");
    return;
  }
  strlcpy(otaVersion, ver.c_str(), sizeof(otaVersion));
  strlcpy(otaBin, bin.c_str(), sizeof(otaBin));
  strlcpy(otaMd5, md5.c_str(), sizeof(otaMd5));
  strlcpy(otaNotes, notes.c_str(), sizeof(otaNotes));
  otaSize = (long)size;
  otaFails = 0;
  otaState = 1;
  Serial.printf("Update found: v%s (%ld bytes). It installs when the toy is asleep or left alone.\n", otaVersion, otaSize);
}

// The screen while an update installs
void otaScreen(const char* line, int percent) {
  canvas.fillScreen(canvas.color565(16, 20, 40));
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(canvas.color565(255, 194, 77));
  canvas.setFont(&fonts::Font4);
  canvas.drawString("Updating", 120, 84);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::Font2);
  canvas.drawString(line, 120, 116);
  if (percent >= 0) {
    fRR(50, 138, 140, 12, 6, { 60, 66, 100 });
    if (percent >= 4) fRR(50, 138, 140 * percent / 100.0f, 12, 6, { 96, 196, 120 });
  }
  presentFrame();
}

void otaProgress(size_t done, size_t total) {
  static int shown = -1;
  int percent = total ? (int)(done * 100 / total) : 0;
  if (percent / 4 == shown) return;                  // redraw every 4 percent
  shown = percent / 4;
  otaScreen("Learning new tricks", percent);
}

// Download the waiting version and switch to it. Stops everything else for about a minute.
// Returns only if it failed; on success the board restarts into the new version.
void otaInstall() {
  const char* why = nullptr;
  Serial.printf("Installing v%s...\n", otaVersion);
  logLine("update", otaVersion);
  saveCare();
  savePowerNote();
  otaScreen("Learning new tricks", 0);
  WiFi.mode(WIFI_STA);
  WiFi.begin();
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) delay(100);
  if (WiFi.status() != WL_CONNECTED) why = "no WiFi";
  else {
    WiFiClientSecure tls;
    HTTPClient http;
    tls.setCACertBundle(rootca_crt_bundle_start, (size_t)(rootca_crt_bundle_end - rootca_crt_bundle_start));
    tls.setHandshakeTimeout(8);
    http.setConnectTimeout(6000);
    http.setTimeout(10000);
    if (!http.begin(tls, String(OTA_BASE) + otaBin)) why = "could not start the download";
    else {
      int code = http.GET();
      if (code != 200) why = "the download was refused";
      else if (http.getSize() != otaSize) why = "the file is not the size the manifest says";
      else if (!Update.begin((size_t)otaSize)) why = Update.errorString();
      else {
        Update.setMD5(otaMd5);
        Update.onProgress(otaProgress);
        size_t written = Update.writeStream(*http.getStreamPtr());
        if (written != (size_t)otaSize) { why = "the download stopped partway"; Update.abort(); }
        else if (!Update.end()) why = Update.errorString();          // this is where the checksum is checked
      }
      http.end();
    }
  }
  wifiOff();
  if (!why) {
    prefs.putString("otaTry", otaVersion);           // so the next start knows what it was trying to become
    prefs.putString("otaNote", otaNotes);
    logLine("updated", otaVersion);
    Serial.printf("v%s installed. Restarting into it.\n", otaVersion);
    otaScreen("Done. Restarting", 100);
    delay(1500);
    ESP.restart();
  }
  otaFails++;
  Serial.printf("Update to v%s failed: %s (try %d of 3).\n", otaVersion, why, (int)otaFails);
  logLine("update failed", why);
  if (otaFails >= 3) { otaState = 0; otaFails = 0; otaNextCheckAt = millis() + OTA_CHECK_HOURS * 3600000UL; }   // leave it until tomorrow's check
  else otaNextTryAt = millis() + 3600000UL;                                                                     // or try again in an hour
}

// Called every frame: install a waiting update once the moment is right
void otaTick(unsigned long now) {
  if (otaState != 1 || netJob != 0 || wifiBusy || gameOn || ui != UI_WORLD) return;
  if (!otaInstallNow) {
    if (now < otaNextTryAt) return;
    bool leftAlone = now - lastTouchAt > (petAsleep() ? 60000UL : OTA_IDLE_MIN * 60000UL);
    bool enoughPower = !batPresent || charging || batPct >= OTA_MIN_BATTERY;
    if (!leftAlone || !enoughPower) return;
  }
  otaInstallNow = false;
  otaInstall();
  lastFrame = millis();
}

// At start-up: did the last update take?
void otaAfterStart() {
  otaSkip = prefs.getString("otaBad", "");
  String tried = prefs.getString("otaTry", "");
  if (tried.length()) {
    if (tried == FW_VERSION) {                       // yes: this is the new version
      newTricks = true;
      strlcpy(otaNotes, prefs.getString("otaNote", "").c_str(), sizeof(otaNotes));
      prefs.remove("otaFails");
      Serial.printf("Updated over the air to v%s.\n", FW_VERSION);
      snprintf(startNote, sizeof(startNote), "updated over the air");
    } else {                                         // no: the new version did not start, and the board came back to this one
      uint8_t fails = prefs.getUChar("otaFails", 0) + 1;
      Serial.printf("v%s was installed but did not start (%d time%s). Still on v%s.\n", tried.c_str(), (int)fails, fails == 1 ? "" : "s", FW_VERSION);
      snprintf(startNote, sizeof(startNote), "v%s would not start; back on this one", tried.c_str());   // not "CRASH" on this version
      if (fails >= 2) { otaSkip = tried; prefs.putString("otaBad", otaSkip); prefs.remove("otaFails"); }
      else prefs.putUChar("otaFails", fails);
    }
    prefs.remove("otaTry");
    prefs.remove("otaNote");
  }
  const esp_partition_t* part = esp_ota_get_running_partition();
#ifdef CONFIG_APP_ROLLBACK_ENABLE
  esp_ota_img_states_t state;
  if (part && esp_ota_get_state_partition(part, &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY) otaUnconfirmed = true;
  Serial.printf("Running from flash slot %s. Going back after a bad update: available%s.\n", part ? part->label : "?", otaUnconfirmed ? " (this version is on trial)" : "");
#else
  Serial.printf("Running from flash slot %s. Going back after a bad update: not available in this ESP32 core.\n", part ? part->label : "?");
#endif
}

// Called at the end of every frame: a freshly installed version that has drawn 30 pictures has proved itself
void otaConfirmTick() {
#ifdef CONFIG_APP_ROLLBACK_ENABLE
  if (!otaUnconfirmed || ++otaFrames < 30) return;
  otaUnconfirmed = false;
  esp_ota_mark_app_valid_cancel_rollback();
  Serial.println("The new version starts and draws, so it is staying.");
#endif
}

// Serial key T: can this board make secure (HTTPS) connections? Over-the-air updates need them.
// Tries the weather service and GitHub, and says how long each took and how much memory was left.
void httpsTest() {
  const char* names[2] = { "weather service", "GitHub" };
  const char* urls[2] = { "https://api.open-meteo.com/v1/forecast?latitude=40&longitude=-100&current=temperature_2m",
                          "https://raw.githubusercontent.com/Gnar5/companion_tamagotchi/main/README.md" };
  for (int i = 0; i < 2; i++) {
    String body;
    unsigned long t0 = millis();
    bool ok = httpsGetChecked(urls[i], body);            // (v0.11.19) with the certificate checked, as every request is now
    Serial.printf("SECURE TEST %d (%s): %s in %lu ms, %u bytes, free memory %u, task stack left %u\n", i + 1, names[i],
                  ok ? "PASS" : "FAIL", (unsigned long)(millis() - t0), (unsigned)body.length(),
                  (unsigned)ESP.getFreeHeap(), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  }
}

// One visit to the relay: say who this is, hand over the waves going out, collect the waves coming in and the
// group's roster. Runs on the internet task. It only reads the outbox; the main loop leaves the outbox alone
// while a request is running, and picks up the results in applyNetResults.
void friendSync() {
  if (!friendsOn() || !friendKey[0]) return;
  int sending = outboxN;
  String body = String("unit=") + unitId + "&key=" + friendKey + "&name=" + urlEncode(ownerName) +
                "&pet=" + String(selfPet()) + "&pal=" + String(selfPal()) + "&pn=" + urlEncode(petName);
  // How this unit is doing, so a whole set of gifts can be looked after from afar: which version it runs, its
  // battery, its level, why it last restarted, and any update it had to give up on. Nothing about its owner.
  body += String("&v=") + FW_VERSION + "&bt=" + String(batPresent ? batPct : -1) + "&ch=" + String(charging ? 1 : 0) +
          "&lv=" + String(selfLevel()) + "&up=" + String((unsigned long)(millis() / 60000UL)) +
          "&rs=" + urlEncode(String(startNote[0] ? startNote : resetWhy()));
  if (otaSkip.length()) body += "&sk=" + urlEncode(otaSkip);
  body += cardFields();                                  // (v0.11.20) its house card: scene, hat, best hop score
  if (TTT_ON) body += "&gm=1";                           // (v0.11.22) it can play tic-tac-toe
  if (!voiceOn) body += "&tk=0";                         // talking is switched off on this unit: the relay writes nothing for it
  bool songOut = false;
  if (sending) {
    body += "&out=";
    for (int i = 0; i < sending; i++) {
      if (i) body += ",";
      body += outbox[i].who; body += ":"; body += String((int)outbox[i].kind);
      if (outbox[i].kind == MK_SONG) songOut = true;
    }
  }
  // Its voice: ask for more lines when running low (the relay only answers if the voice is switched on there)
  int wi = talkIdleN < 2 ? TALK_LINES - talkIdleN : 0, wp = talkTapN < 2 ? TALK_LINES - talkTapN : 0, wh = humTune[0] ? 0 : 1;
  if (!voiceOn) wi = wp = wh = 0;
  if (wi || wp || wh) body += "&wi=" + String(wi) + "&wp=" + String(wp) + "&wh=" + String(wh);
  if (voiceOn && (wi || wp || wh || songOut)) body += "&ctx=" + urlEncode(talkContext());
  WiFiClientSecure tls;
  HTTPClient http;
  tls.setCACertBundle(rootca_crt_bundle_start, (size_t)(rootca_crt_bundle_end - rootca_crt_bundle_start));
  tls.setHandshakeTimeout(8);
  http.setConnectTimeout(6000);
  http.setTimeout(8000);
  int code = -1;
  String text;
  if (http.begin(tls, String(relayUrl) + "/sync")) {
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    code = http.POST(body);
    if (code > 0) text = http.getString();
    http.end();
  }
  relayStatus = code;
  Serial.printf("Relay -> %d (certificate checked)\n", code);
  if (code != 200 || text.indexOf("ok") != 0) {
    strlcpy(relayWhy, code > 0 ? text.c_str() : "no answer", sizeof(relayWhy));
    char* nl = strchr(relayWhy, '\n'); if (nl) *nl = 0;
    if (code > 0) Serial.printf("  relay says: %s\n", relayWhy);
    netFriendN = -1; netOutSent = 0;
    wantFriendResults = true;
    return;
  }
  relayWhy[0] = 0;
  int fN = 0, wN = 0, tiN = 0, tpN = 0, rN = 0;
  int gN = 0, lostN = 0;                                 // (v0.11.22) game messages, and friends whose game messages did not all fit
  int here = 0;                                          // (v0.11.20) friends in the meeting place: none, unless a "p" line says so
  netHum[0] = 0;
  unsigned int at = 0;
  while (at < text.length()) {                           // one line per friend ("f") and per wave ("w")
    int end = text.indexOf('\n', at);
    if (end < 0) end = text.length();
    String line = text.substring(at, end);
    at = end + 1;
    const char* l = line.c_str();
    char id[8]; int a = 0, b = 0, used = 0; long age = 0;
    if (l[0] == 'f' && fN < MAX_FRIENDS && sscanf(l, "f %7s %d %d %n", id, &a, &b, &used) >= 3) {
      Friend& f = netFriends[fN++];
      strlcpy(f.id, id, sizeof(f.id));
      f.pet = (uint8_t)(a & 15); f.pal = (uint8_t)(b & 15);
      strlcpy(f.name, used > 0 ? l + used : "", sizeof(f.name));
      f.pname[0] = 0;
      f.card = f.scene = f.lv = f.hat = 0; f.best = 0;   // (v0.11.20) no house card until a "c" line brings one
      f.games = 0;                                       // (v0.11.22) and no word that it plays
    } else if (l[0] == 'c' && l[1] == ' ') {             // a friend's house card; like "p", read whether talking is on or off
      cardLine(l, netFriends, fN);
    } else if (l[0] == 'p' && l[1] == ' ') {             // how many friends are in the meeting place
      hereLine(l, here);
    } else if (l[0] == 'n' && l[1] == ' ' && sscanf(l, "n %7s %n", id, &used) >= 1 && used > 0) {   // a friend's creature's own name
      for (int i = 0; i < fN; i++) if (strcmp(netFriends[i].id, id) == 0) strlcpy(netFriends[i].pname, l + used, sizeof(netFriends[i].pname));
    } else if (l[0] == 'w' && sscanf(l, "w %7s %d %ld %n", id, &a, &age, &used) >= 2 && (isTtt(a) || ((a < 0 || a > 255) && isTtt((uint8_t)a)))) {
      // (v0.11.22) A game message. They are kept apart from the waves, with far more room: only six "w" lines of
      // an answer are kept as waves, and a move let go unnoticed would leave two boards that differ. If even this
      // room runs out, who it was from is kept instead, and the game with them is called off (tttLostTrack).
      // (A number that only looks like a game kind once cut down to a byte is nobody's message: it is dropped.)
      if (!isTtt(a)) { }
      else if (gN < TTT_IN_MAX) { strlcpy(netTtt[gN].who, id, sizeof(netTtt[0].who)); netTtt[gN].kind = (uint8_t)a; gN++; }
      else {
        bool have = false;
        for (int i = 0; i < lostN && !have; i++) have = strcmp(netTttLost[i], id) == 0;
        if (!have && lostN < MAX_FRIENDS) strlcpy(netTttLost[lostN++], id, sizeof(netTttLost[0]));
      }
    } else if (l[0] == 'w' && wN < MAX_INBOX && sscanf(l, "w %7s %d %ld %n", id, &a, &age, &used) >= 2) {
      WaveMsg& w = netInbox[wN++];
      strlcpy(w.who, id, sizeof(w.who));
      w.kind = (uint8_t)a;
      w.age = age > 0 ? (uint32_t)age : 0;
      strlcpy(w.tune, used > 0 && voiceOn ? l + used : "", sizeof(w.tune));   // a song's tune, if it came with one (and talking is on)
      w.react[0] = 0;
    } else if (!voiceOn && (l[0] == 't' || l[0] == 'h' || l[0] == 'r')) {            // talking is off here: nothing written for it is kept
    } else if (l[0] == 't' && strlen(l) > 4 && (l[2] == 'i' || l[2] == 'p')) {   // a line to say: "t i ..." now and then, "t p ..." when tapped
      if (l[2] == 'i' && tiN < TALK_LINES) strlcpy(netIdle[tiN++], l + 4, sizeof(netIdle[0]));
      if (l[2] == 'p' && tpN < TALK_LINES) strlcpy(netTap[tpN++], l + 4, sizeof(netTap[0]));
    } else if (l[0] == 'h' && l[1] == ' ') {                                        // a tune to hum
      strlcpy(netHum, l + 2, sizeof(netHum));
    } else if (l[0] == 'r' && rN < MAX_INBOX && sscanf(l, "r %7s %d %n", id, &a, &used) >= 2 && used > 0) {   // what it says about one that came in
      strlcpy(netReact[rN].who, id, sizeof(netReact[0].who));
      netReact[rN].kind = (uint8_t)a;
      strlcpy(netReact[rN].text, l + used, sizeof(netReact[0].text));
      rN++;
    }
  }
  netInboxN = wN;
  netTttN = gN; netTttLostN = lostN;
  netIdleN = tiN; netTapN = tpN; netReactN = rN;
  netOutSent = sending;
  netFriendN = fN;
  netMeetHere = here;                                    // (a sync that failed returned above, and leaves the last count alone)
  wantFriendResults = true;
  Serial.printf("  %d friend%s in the group, %d wave%s in, %d out.%s\n", fN, fN == 1 ? "" : "s", wN, wN == 1 ? "" : "s", sending,
                (tiN || tpN || netHum[0]) ? " New things to say." : "");
}

// Call while WiFi is connected. Returns true if the weather came through.
bool refreshFromInternet() {
  if (netFriendsOnly) { if (!timeOK) clockAskAgain(); friendSync(); return relayStatus == 200; }   // a quick visit just for waves (v0.11.21: and for the clock, if it has none yet)
  if (wantHttpsTest) { wantHttpsTest = false; httpsTest(); }
  if (!timeOK) { syncClock(); if (timeOK) lastClockSyncAt = millis(); }
  else resyncClock();
  if (city.length()) { if (!haveLoc) geocodeCity(); }
  else if (!locatedThisBoot) locateByInternet();      // moves with the toy: new place, new scene and weather
  bool ok = fetchWeather();
  if (otaState == 0 && (otaCheckNow || (long)(millis() - otaNextCheckAt) >= 0)) {   // once a day, or when key U asks
    otaCheckNow = false;
    otaCheck();
    if (otaState == 0) otaInstallNow = false;        // nothing newer: key U has nothing to install
  }
  friendSync();
  clockArrived();                                    // (v0.11.21) it may have come in while the rest was being fetched
  return ok;
}

// Things the internet task learned that change the world. Only ever called from the main loop.
void applyNetResults() {
  if (wantTimeAway) { wantTimeAway = false; applyTimeAway(); }
  if (wantZoneFirst) { wantZoneFirst = false; diaryZoneFirst(); }   // (v0.11.18; after the line above, which puts guessed days right)
  if (wantClockNote) { wantClockNote = false; char n[32]; snprintf(n, sizeof(n), "off by %ld s", -clockFixS); logLine("clock fixed", n); }
  if (wantResolveScene) { wantResolveScene = false; resolveScene(); }
  if (wantFriendResults) { wantFriendResults = false; friendResults(millis()); }
}

// How long to wait after a failure: 30 s, 1 min, 2 min, 5 min, then every 20 minutes
unsigned long retryDelay() {
  const unsigned long steps[4] = { 30000UL, 60000UL, 120000UL, 300000UL };
  return netFails <= 4 ? steps[netFails < 1 ? 0 : netFails - 1] : FETCH_EVERY_MS;
}

// The internet task: waits to be asked, does the slow requests, reports back
void netTask(void* arg) {
  (void)arg;
  for (;;) {
    if (netJob == 1) {
      bool ok = netMeetJob ? meetSync() : refreshFromInternet();   // (v0.11.20) a look into the meeting place, or the usual visit
      netJob = ok ? 2 : 3;
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// Every 20 minutes: switch WiFi on, wait for it, hand the requests to the internet task, switch off.
// Nothing in here waits, so the picture keeps moving the whole time.
// (v0.11.20) While the meeting place is open the radio is not switched off between requests: it stays up, and
// between the usual visits, which fall due and are made exactly as before, the place is looked into every few
// seconds (see "the radio" in the meeting place's code). The lines marked "the meeting place" are all there is of
// it here; with the place shut, and its goodbye said, each of them does nothing.
void netTick(unsigned long now) {
  meetWatch(now);                                // the meeting place: was it left by a way that did not say so?
  tttWatch(now);                                 // the board (v0.11.22): has it just opened, or shut?
  if (!haveWifi) return;
  if (netJob == 1) return;                       // requests are in flight
  if (netJob >= 2) {                             // finished
    bool ok = (netJob == 2);
    netJob = 0; netSelf.fresh = false;           // (the copy made for that request is done with)
    if (netMeetJob) { netMeetJob = false; meetNetDone(now); return; }   // the meeting place: that was a look into it, not a visit
    if (meetWantsRadio() || tttWantsRadio()) meetHeld = true;   // the meeting place is open, or the board: the radio stays up for the next request
    else wifiOff();
    applyNetResults();
    if (netFriendsOnly) {                        // a visit just for waves: the weather schedule is untouched
      netFriendsOnly = false;                    // (friendResults has already set when the next one is)
      if (timeOK && haveWx && demoMode && !userDemo) {   // (v0.11.21) the clock came late and the weather is already here: go live now
        demoMode = false; autoWeather = false; fastClock = false;
        setWeather(pickWeather());
      }
      return;
    }
    if (ok) netFails = 0; else netFails++;
    fetchInterval = ok ? FETCH_EVERY_MS : retryDelay();
    if (!ok) Serial.printf("No weather this time; trying again in %lu s.\n", fetchInterval / 1000);
    if (ok && timeOK && demoMode && !userDemo) { // first good fetch after a rough start: go live
      demoMode = false; autoWeather = false; fastClock = false;
      setWeather(pickWeather());
    } else if (ok && !demoMode) {
      Weather w = pickWeather();
      if (w != weather) setWeather(w);
    }
    return;
  }
  if (!wifiBusy) {
    meetHeld = false; netMeetJob = false;        // (the meeting place: the radio is off, whoever switched it off, and nothing of it is under way)
    if (fetchNow || now - lastFetchTry >= fetchInterval) {
      fetchNow = false;
      lastFetchTry = now;
      WiFi.mode(WIFI_STA);
      WiFi.begin();                              // uses the network saved by the setup screen
      wifiBusy = true; wifiStartedAt = now; friendTriedAt = now ? now : 1;
    } else if (friendsOn() && !petAsleep() && (long)(now - friendNextAt) >= 0) {   // a quick visit for waves
      netFriendsOnly = true;
      friendNextAt = now + FRIEND_CHECK_S * 1000UL;
      WiFi.mode(WIFI_STA);
      WiFi.begin();
      wifiBusy = true; wifiStartedAt = now; friendTriedAt = now ? now : 1;
    } else if (meetWantsRadio() && (long)(now - meetNextAt) >= 0) {                // the meeting place: the radio on for a look into it
      netMeetJob = true;
      WiFi.mode(WIFI_STA);
      WiFi.begin();
      wifiBusy = true; wifiStartedAt = now;
    }
    return;
  }
  if (meetHeld) { meetNetIdle(now); return; }    // the meeting place: the radio is up and nothing is running; whose turn is it?
  if (WiFi.status() == WL_CONNECTED) {
    if (netMeetJob && !meetHandOver(now)) { netMeetJob = false; wifiOff(); return; }   // the meeting place: left while the radio was coming up, and no goodbye is owed
    netSelfSnap(); netJob = 1;                   // hand over to the internet task (with a copy of what it will say about this toy)
  } else if (now - wifiStartedAt > 20000) {
    Serial.println("WiFi did not connect; will retry.");
    wifiOff();
    if (netMeetJob) { netMeetJob = false; meetNoRadio(now); return; }   // the meeting place: no WiFi for its look; none of the waits below is touched
    if (netFriendsOnly) {
      netFriendsOnly = false;
      if (outboxWaves()) friendNoteSet("No WiFi yet", 4000);   // (v0.11.22: a note for waves; a game message waiting is the board's to show)
      friendFails++;                             // not in range: wait longer each time (1, 2, 5, 10, 20 minutes)
      friendNextAt = now + friendRetryDelay();
      if (friendAskAt && (long)(friendAskAt - wifiStartedAt) > 0) friendNextAt = now + 500;   // sent while this try was under way: it gets its own
      friendAskAt = 0;
      return;
    }
    netFails++;
    fetchInterval = retryDelay();
    // No WiFi just now, and the friends visits already know it: a look for them in the next few minutes would find
    // the same (unless it was asked for; and a touch still brings it forward, see friendTrySoon)
    if (friendFails > 0 && !friendAskAt && (long)(friendNextAt - (wifiStartedAt + FRIEND_SOON_MOVED_MS)) < 0) friendNextAt = wifiStartedAt + FRIEND_SOON_MOVED_MS;
  }
}

// ---------- Setup screen (captive portal) ----------
// Its name, as typed on the setup page: plain letters only (the toy's fonts have nothing else), one space between
// words, at most 12 characters
String cleanPetName(const char* in) {
  String out;
  bool space = false;
  for (const char* p = in ? in : ""; *p; p++) {
    char ch = *p;
    if (ch == ' ') { space = out.length() > 0; continue; }
    if (ch < 0x21 || ch > 0x7e || strchr("&<>\"'\\|;:%", ch)) continue;      // (nothing that could upset the setup page or the relay)
    if (out.length() + (space ? 2 : 1) > 12) break;                             // full (no room for a space and a letter either)
    if (space) out += ' ';
    space = false;
    out += ch;
  }
  return out;
}
// Talking switched off: it forgets what it was going to say, and stops mid-sentence
void voiceQuiet() {
  talkIdleN = talkTapN = 0;
  humTune[0] = 0;
  unsay();
}

void buildDropdowns() {
  const char* sceneOpts[] = { "Match my location", "Desert", "Northwest forest", "Beach", "City" };
  String h = "<br/><label for='scene'>Scene</label><br/><select name='scene' id='scene' style='width:100%;padding:8px;font-size:1.1em'>";
  for (int i = 0; i < 5; i++) { h += "<option value='"; h += i; h += "'"; if (i == sceneSel) h += " selected"; h += ">"; h += sceneOpts[i]; h += "</option>"; }
  h += "</select>";
  strlcpy(sceneHtml, h.c_str(), sizeof(sceneHtml));

  const char* petOpts[] = { "Dinosaur", "Sasquatch", "Axolotl", "Kitten" };
  h = "<br/><label for='pet'>Creature</label><br/><select name='pet' id='pet' style='width:100%;padding:8px;font-size:1.1em'>";
  for (int i = 0; i < 4; i++) { h += "<option value='"; h += i; h += "'"; if (i == petKind) h += " selected"; h += ">"; h += petOpts[i]; h += "</option>"; }
  h += "</select>";
  strlcpy(petHtml, h.c_str(), sizeof(petHtml));

  // "Let it talk": ticked = it may ask the relay for things to say (written by an AI service). A box that is not
  // ticked is simply left out of what the page sends, so a hidden field goes with it to say the box was on the page:
  // only then does "no tick" mean "off" (see onParamsSaved).
  h = "<br/><br/><input type='hidden' name='talkbox' value='1'><label for='talk'><input type='checkbox' name='talk' id='talk' value='1' style='width:auto;margin-right:8px'";
  if (voiceOn) h += " checked";
  h += ">Let it talk: it has some lines of its own, and more are written for it by an AI service over the internet. Untick for a quiet one.</label><br/>";
  strlcpy(talkHtml, h.c_str(), sizeof(talkHtml));
}

void drawSetupScreen(const char* line1, const char* line2, const char* line3) {
  canvas.fillScreen(canvas.color565(16, 20, 40));
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(canvas.color565(255, 194, 77));
  canvas.setFont(&fonts::Font4);
  canvas.drawString("Setup", 120, 66);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::Font2);
  canvas.drawString(line1, 120, 102);
  canvas.setTextColor(canvas.color565(120, 220, 200));
  canvas.drawString(line2, 120, 124);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString(line3, 120, 148);
  presentFrame();
  ledcWrite(PIN_BL, (uint32_t)(BRIGHT_DAY * 10.23f));
  blNow = BRIGHT_DAY;
}

// (v0.11.19) The setup page's own WiFi network has a password, so that only someone who can read this toy's screen
// can join it and see the page (which shows the names, city and birthday typed in before). It is made up afresh
// every time the setup page opens, from the chip's random-number source, and is kept nowhere: when the page
// closes it is gone. Nine characters as shown, hyphen included; letters and digits that cannot be mistaken for
// one another (no 0 or o, 1, l or i).
char apPass[12] = "";
void newApPass() {
  static const char ABC[] = "abcdefghjkmnpqrstuvwxyz23456789";      // 31 of them: 8 make about 40 bits
  for (int i = 0; i < 9; i++) apPass[i] = (i == 4) ? '-' : ABC[esp_random() % 31];
  apPass[9] = 0;
}
// The screen while the setup page is open: which network to join, and its password, large
void drawSetupJoin() {
  canvas.fillScreen(canvas.color565(16, 20, 40));
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(canvas.color565(255, 194, 77));
  canvas.setFont(&fonts::Font4);
  canvas.drawString("Setup", 120, 50);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::Font2);
  canvas.drawString("On your phone, join WiFi:", 120, 80);
  canvas.setTextColor(canvas.color565(120, 220, 200));
  canvas.drawString(apName, 120, 100);
  canvas.setTextColor(TFT_WHITE);
  canvas.drawString("Password:", 120, 124);
  canvas.setTextColor(canvas.color565(120, 220, 200));
  canvas.setFont(&fonts::Font4);
  canvas.drawString(apPass, 120, 148);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::Font2);
  canvas.drawString("then follow the page", 120, 178);
  presentFrame();
  ledcWrite(PIN_BL, (uint32_t)(BRIGHT_DAY * 10.23f));
  blNow = BRIGHT_DAY;
}

void onPortalStarted(WiFiManager* m) {
  (void)m;
  drawSetupJoin();
  Serial.printf("Setup screen is up. Join the WiFi network \"%s\" on a phone. Its password is on the toy's screen.\n", apName);
}

void onParamsSaved() {
  String c = pCity.getValue();
  c.trim();
  if (c != city) {
    city = c; haveLoc = false; region = ""; locatedThisBoot = false;
    prefs.putString("city", city); prefs.putBool("haveLoc", false);
  }
  String o = pOwner.getValue();
  o.trim();
  if (o != ownerName) { ownerName = o; prefs.putString("owner", ownerName); }
  parseBirthday(pBday.getValue());
  String pn = cleanPetName(pPetName.getValue());
  bool named = pn != petName && pn.length();
  if (pn != petName) { petName = pn; prefs.putString("pname", petName); }      // a new name changes nothing else
  if (wm.server && wm.server->hasArg("talkbox")) {                              // the tick box (see buildDropdowns)
    bool v = wm.server->hasArg("talk");
    if (v != voiceOn) { voiceOn = v; prefs.putBool("talk", voiceOn); if (!voiceOn) voiceQuiet(); }
  }
  if (wm.server && wm.server->hasArg("scene")) { sceneSel = wm.server->arg("scene").toInt(); prefs.putUChar("sceneSel", (uint8_t)sceneSel); }
  if (wm.server && wm.server->hasArg("pet"))   { petKind = wm.server->arg("pet").toInt() % PK_COUNT; prefs.putUChar("pet", (uint8_t)petKind); }
  paramsChanged = true;
  prefs.putBool("setupDone", true);
  everSetUp = true;
  if (named) happened(EV_NAMED, 0, petName.c_str());
  Serial.printf("Saved: city \"%s\", scene choice %d, creature %s%s%s, talking %s\n", city.length() ? city.c_str() : "(find automatically)", sceneSel, PET_NAME[petKind],
                petName.length() ? " named " : "", petName.c_str(), voiceOn ? "on" : "off");
}

// Opens the setup screen and waits (up to 3 minutes). Returns true if WiFi connected.
bool runPortal(bool force) {
  buildDropdowns();
  pCity.setValue(city.c_str(), 40);
  pOwner.setValue(ownerName.c_str(), 16);
  char bd[8] = "";
  if (bdayMonth) snprintf(bd, sizeof(bd), "%d/%d", bdayMonth, bdayDay);
  pBday.setValue(bd, 6);
  pPetName.setValue(petName.c_str(), 12);
  wm.setConfigPortalTimeout(180);
  wm.setConnectTimeout(20);
  // If a network is already saved, don't sit on the setup screen when it's just out of range
  wm.setEnableConfigPortal(force || !wm.getWiFiIsSaved());
  newApPass();                                           // (v0.11.19) a fresh password for the setup network, shown on the screen
  bool ok = force ? wm.startConfigPortal(apName, apPass) : wm.autoConnect(apName, apPass);
  apPass[0] = 0;
  haveWifi = ok || wm.getWiFiIsSaved();
  return ok;
}

void afterConnect() {
  drawSetupScreen("Connected.", city.length() ? city.c_str() : "Finding where I am", "Getting the weather...");
  // If the weather is slow, the scene starts in demo mode and switches to live when it arrives.
  bool ok = refreshFromInternet();
  applyNetResults();
  resolveScene();
  wifiOff();
  lastFetchTry = millis();
  netFails = ok ? 0 : 1;
  fetchInterval = ok ? FETCH_EVERY_MS : retryDelay();
  demoMode = !(ok && timeOK);
  userDemo = false;
  autoWeather = demoMode; fastClock = demoMode;
  if (!demoMode) setWeather(pickWeather());
}

// ---------- Reset for gift wrapping (serial key G, twice) ----------
// Gets a unit ready to give away. Forgets this house's WiFi, the name, the city, all progress and the battery
// log, so the new owner starts at the Setup screen with a full, happy creature on "Day 1". Keeps the creature,
// its colors and the picture style. Then it switches off; the next press of PWR is the new owner's first start.
void wrapReset() {
  if (netJob == 1) { Serial.println("Busy fetching the weather. Try again in a few seconds."); return; }
  Serial.println("Resetting for gift wrapping...");
  wifiOff();
  uint8_t keepPet = (uint8_t)petKind, keepPal = petPal;
  bool keepZoom = viewZoom;
  prefs.clear();
  diaryWipe();                             // the diary went with it; nothing of it may be written back
  tttWipe();                               // (v0.11.22) and the games of tic-tac-toe
  prefs.putUChar("pet", keepPet);
  prefs.putUChar("pal", keepPal);
  prefs.putBool("zoom", keepZoom);
  prefs.putString("fkey", friendKey);     // the relay knows this unit by its key; keep it for the new owner
  prefs.putFloat("food", 100); prefs.putFloat("fun", 100); prefs.putFloat("love", 100);
  wm.resetSettings();                      // forget the WiFi network
  WiFi.mode(WIFI_OFF);
  if (logOK) { FFat.remove(LOG_FILE); FFat.remove(LOG_OLD); }
  Serial.printf("Done. Unit ID %s, creature: %s (%s). It will start at the Setup screen.\n", unitId, PET_NAME[keepPet], PALS[keepPet][keepPal].name);
  Serial.println("Switching off. Unplug it now; pressing PWR starts it fresh.");
  canvas.fillScreen(canvas.color565(16, 20, 40));
  canvas.setTextDatum(middle_center);
  canvas.setTextColor(canvas.color565(255, 194, 77));
  canvas.setFont(&fonts::Font4);
  canvas.drawString("Ready to wrap", 120, 96);
  canvas.setTextColor(TFT_WHITE);
  canvas.setFont(&fonts::Font2);
  char line[32];
  snprintf(line, sizeof(line), "Unit %s", unitId);
  canvas.drawString(line, 120, 128);
  canvas.drawString("Unplug me now", 120, 150);
  presentFrame();
  ledcWrite(PIN_BL, (uint32_t)(BRIGHT_DAY * 10.23f));
  delay(4000);
  noSaves = true;                          // nothing gets written back on the way out
  powerOff("reset for gift wrapping");
}

// ---------- Buttons and the serial keys ----------
void handleInput(unsigned long now) {
  while (Serial.available()) {
    char ch = Serial.read();
    switch (ch) {
      case 's': setScene(scene + 1); break;
      case 'c': setPet(petKind + 1); break;
      case 'm': danceKey = !danceKey; Serial.printf("Dance %s\n", danceKey ? "on" : "off"); break;
      case 'x': demoMode = !demoMode; userDemo = demoMode; autoWeather = demoMode; fastClock = demoMode; nextWeatherAt = now + 3000;
                if (!demoMode && haveWx) setWeather(pickWeather());
                Serial.printf("Demo mode %s\n", demoMode ? "on" : "off"); break;
      case 'p': wantPortal = true; break;
      case 'r': fetchNow = true; Serial.println("Refreshing weather..."); break;
      case 'w': if (demoMode) { autoWeather = false; setWeather((Weather)((weather + 1) % W_COUNT)); } break;
      case 'd': if (demoMode) dayHour = 12.0f; break;
      case 'n': if (demoMode) dayHour = 0.0f;  break;
      // Stand-ins for touch, handy before the touch screen is proven
      case 'b': doBoop(now); break;
      case 't': doPet(now); break;
      case 'f': dropTreat(false, now); break;
      case 'g': if (gameOn) endGame(now); else startGame(now); break;
      case 'j': gameJump(); break;
      case 'h': hatSel = (uint8_t)((hatSel + 1) % HAT_COUNT); Serial.printf("Hat -> %s\n", HAT_NAME[hatSel]); break;
      case 'H': hatPreview = hatPreview ? hatPreview + 1 : HAT_SANTA; if (hatPreview >= HAT_END) hatPreview = 0;
                Serial.printf("Holiday hat preview -> %s\n", hatPreview ? HAT_NAME[hatPreview] : "off"); break;
      case 'o': petPal = (uint8_t)((petPal + 1) % PAL_COUNT); prefs.putUChar("pal", petPal); Serial.printf("Colors -> %s\n", PALS[petKind][petPal].name); break;
      case 'e': ui = (ui == UI_LOOK) ? UI_WORLD : UI_LOOK; uiUntil = now + 60000; break;
      case 'u': soundOn = !soundOn; prefs.putBool("sound", soundOn); if (soundOn) sfxJingle(); Serial.printf("Sound %s\n", soundOn ? "on" : "off"); break;
      case 'i': if (ui == UI_STATUS) ui = UI_WORLD; else openStatus(now); break;
      case 'k': doShake(now); break;
      case 'l': addXp(10); Serial.printf("XP %d, level %d\n", (int)xpF, level); break;
      case 'q': doTrick(now); break;
      case 'T': if (!haveWifi) Serial.println("The secure connection test needs WiFi set up first.");
                else { wantHttpsTest = true; fetchNow = true; Serial.println("Testing the secure (HTTPS) connection. Results in a few seconds..."); }
                break;
      case 'U': if (!haveWifi) Serial.println("Updates need WiFi set up first.");
                else {
                  otaInstallNow = true;
                  if (otaState == 1) Serial.printf("Installing v%s now.\n", otaVersion);
                  else { otaCheckNow = true; fetchNow = true; Serial.println("Checking GitHub for a newer version. If there is one it installs straight away..."); }
                }
                break;
      case 'G': if (wrapAskAt && now - wrapAskAt < 8000) wrapReset();
                else {
                  wrapAskAt = now;
                  Serial.println("Reset for gift wrapping? This forgets the WiFi, name, city, all progress and the battery log");
                  Serial.println("(the creature and its colors are kept), then switches off. Type G again within 8 seconds to do it.");
                }
                break;
      case 'v': { char bt[20]; batteryText(bt, sizeof(bt));
                  Serial.printf("Battery pin %d mV -> %.2f V now, %.2f V smoothed, %d%%, %s. Card says \"%s\". On battery %d min, last stretch %d min.\n",
                                (int)analogReadMilliVolts(PIN_BAT), lastBatV, vbat, batPct,
                                !batPresent ? "no battery seen" : (charging ? "plugged in" : "on battery"), bt, (int)runMin, (int)lastRunMin); } break;
      case 'L': logPrint(); break;
      case 'M': logFastUntil = now + 3UL * 3600000UL; nextLogAt = now;
                Serial.println("Battery log: a line every minute for the next 3 hours (until a restart)."); break;
      case 'W': logWipe(); break;
      case 'Y': { char line[46];                              // say the next line now (to try the voice)
                  if (popLine(talkIdle, talkIdleN, line, sizeof(line))) say(line, 0);
                  else Serial.println("Nothing to say yet: the voice is off on the relay, or no lines have come in.");
                  Serial.printf("Lines waiting: %d to say, %d for taps, hum %s.\n", talkIdleN, talkTapN, humTune[0] ? "ready" : "none");
                  break; }
      case 'J': if (!humNow(now)) Serial.println("No hum waiting yet (the voice is off on the relay, or it has not come in).");
                Serial.printf("Next hum on its own in %d min (sound %s).\n", now < nextHumAt ? (int)((nextHumAt - now) / 60000UL) : 0, soundOn ? "on" : "off");
                break;
      case 'F': Serial.printf("Friends: relay %s, %s. %d in the roster, %d waves waiting to show, %d to send. Last answer %d %s\n",
                              relayUrl[0] ? relayUrl : "(none set)", friendsOn() ? "on" : "off", friendN, inboxN, outboxN, (int)relayStatus, relayWhy);
                for (int i = 0; i < friendN; i++) Serial.printf("  %s  %s %s (%s)%s%s\n", friends[i].id, friends[i].name[0] ? friends[i].name : "-", PET_NAME[friends[i].pet % PK_COUNT], PALS[friends[i].pet % PK_COUNT][friends[i].pal % PAL_COUNT].name, friends[i].pname[0] ? " named " : "", friends[i].pname);
                if (friendsOn()) friendNextAt = now;
                break;
      case 'D': diaryPrint(); break;                         // the diary so far
      case 'V': travelNap = !travelNap; prefs.putBool("tnap", travelNap);
                Serial.println(travelNap ? "Travel nap on: untouched for 10 minutes it naps even while carried; a touch or PWR wakes it." : "Travel nap off.");
                logLine("travel nap", travelNap ? "on" : "off");
                break;
      case 'A': hintDone = 0; hintSeen = 0; menuHolds = 0; hintNextAt = 0; memset(hintLastAt, 0, sizeof(hintLastAt));
                prefs.putUShort("hdone", 0); prefs.putULong("hseen", 0); prefs.putUChar("mholds", 0);
                Serial.println("Hints start over.");
                break;
      case 'K': { char line[46];                              // one of its own lines now
                  if (ownLine(OWN_IDLE, line, sizeof(line))) say(line, 0);
                  else Serial.println("No line of its own fits just now (or talking is off, or today's allowance is used up)."); }
                break;
      case 'N': noNaps = !noNaps; Serial.printf("Naps %s.\n", noNaps ? "off until the next restart" : "back on"); break;
      case 'P': pacePrint(); break;                          // how long the pictures take, screen by screen, and where the time goes
      case '4': hideOn = !hideOn; stillOn = hideOn; paceReset();   // (v0.11.14) to compare with P: the shortcuts behind a card that covers the glass
                Serial.printf("Behind a card that covers the glass the world is %s. Counting starts over now.\n", hideOn ? "not painted, and an unchanged picture is not sent again (as built)" : "painted and every picture is sent, as before v0.11.14 (key 4 or a restart goes back)"); break;
      case '3': touchLogOn = !touchLogOn;                    // (v0.11.13) every touch printed as it happens
                Serial.println(touchLogOn ? "Touch log on: every touch is printed as the toy sees it, in world dots (0 to 239 across and down). Key 3 again, or a restart, switches it off." : "Touch log off."); break;
      case '6': polish = (uint8_t)((polish + 1) % 4); paceReset();   // (v0.11.16) the world's polish, a step at a time, to compare on the glass
                Serial.printf("World polish: step %d of 3 (%s). Counting starts over now.\n", (int)polish,
                              polish == 0 ? "off: the world as it was" : polish == 1 ? "grounded: shadows, the ground's depth, a glow round sun and moon"
                              : polish == 2 ? "and depth: far ranges, small things on the ground, clouds with an underside" : "and life: birds, fireflies, butterflies, smoke, a shooting star; as built"); break;
      case '1': case '2': case '5':                          // (v0.11.13, 15, 17) for the bench: 1 the picture the old way, all at once; 2 in strips,
                stripsOn = ch != '1'; rowsOn = ch == '5';    //   the whole picture every time; 5 in strips, only the rows that changed, as it is from the start
                rowsKnown = false; paceReset();
                Serial.printf("The picture is now sent %s. Counting starts over now.\n",
                              rowsOn ? "in strips, changed rows only (the usual way)" : stripsOn ? "in strips, the whole picture every time (key 5 or a restart goes back)" : "the old way, all at once (key 5 or a restart goes back)"); break;
      case 'z': viewZoom = !viewZoom; prefs.putBool("zoom", viewZoom); buildMap();
                Serial.printf("Picture: %s\n", viewZoom ? "exact 2x, edges cropped" : "whole world, stretched"); break;
    }
  }
  // BOOT button (a pinhole once it is in its case): tap = time (demo: next weather), hold 6 s = setup screen.
  // Decided on release. Anything in between does nothing, so a slip of the pin cannot change the creature.
  bool btn = digitalRead(PIN_BTN);
  if (!btn && btnWas) btnDownAt = now;
  if (btn && !btnWas) {
    unsigned long held = now - btnDownAt;
    if (held > 5500) wantPortal = true;
    else if (held > 30 && held < 1500) {
      if (demoMode) { autoWeather = false; setWeather((Weather)((weather + 1) % W_COUNT)); }
      else showInfo();
    }
  }
  btnWas = btn;
}

// ---------- Start-up ----------
void fatal(const char* why) {              // cannot run: say why over USB, forever
  while (true) { Serial.println(why); delay(2000); }
}

void setup() {
  pinMode(PIN_PWR_HOLD, OUTPUT);
  digitalWrite(PIN_PWR_HOLD, HIGH);        // first thing: keep the power on when started from the battery
  pinMode(PIN_PWR_KEY, INPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  Serial.begin(115200);

  // I/O expander first: the screen and touch reset lines hang off it
  Wire.begin(I2C_SDA, I2C_SCL, 400000);
  i2cWrite(EXIO_ADDR, 0x01, exioOut);      // all outputs high
  i2cWrite(EXIO_ADDR, 0x03, 0x00);         // all pins are outputs
  exioSet(1, false); exioSet(0, false);    // pulse both reset lines
  delay(60);
  exioSet(1, true); exioSet(0, true);
  delay(60);

  ledcAttach(PIN_BL, 20000, 10);           // backlight off until there is a picture
  ledcWrite(PIN_BL, 0);
  analogReadResolution(12);

  if (!panel->begin(SPI_HZ)) Serial.println("Screen did not start.");
  if (PANEL_INVERT) panel->invertDisplay(true);

  canvas.setColorDepth(16);
  canvas.setPsram(true);
  cbuf = (uint16_t*)canvas.createSprite(WORLD, WORLD);
  outBuf = (uint16_t*)ps_malloc((size_t)OUT_PX * OUT_PX * 2);
  if (!cbuf || !outBuf) fatal("Not enough memory. In Tools, set PSRAM to \"OPI PSRAM\".");
  prefs.begin("world", false);
  viewZoom = prefs.getBool("zoom", VIEW_ZOOM);
  buildMap();
  stripsOn = STRIPS_DEFAULT;               // (v0.11.13) what the bench keys 1, 2 and 5 switched never outlasts a restart
  rowsOn = ROWS_DEFAULT; rowsKnown = false; rollRows = ROLL_ROWS; rollRow = 0;
  polish = POLISH_DEFAULT;                 // (v0.11.16) nor does a polish step chosen from the bench
  touchLogOn = false;                      // nor does the touch log
  hideOn = stillOn = true; sentOK = false; drawOff = false;   // (v0.11.14) and the shortcuts behind full cards are on
  canvas.fillScreen(TFT_BLACK);
  presentFrame();

  scene = prefs.getUChar("scene", SC_DESERT) % SC_COUNT;
  petKind = prefs.getUChar("pet", PK_AXOLOTL) % PK_COUNT;
  petPal = prefs.getUChar("pal", 0) % PAL_COUNT;
  sceneSel = prefs.getUChar("sceneSel", 0);
  city = prefs.getString("city", "");
  ownerName = prefs.getString("owner", "");
  petName = prefs.getString("pname", "");
  voiceOn = prefs.getBool("talk", true);
  region = prefs.getString("region", "");
  lat = prefs.getFloat("lat", 0); lon = prefs.getFloat("lon", 0);
  haveLoc = prefs.getBool("haveLoc", false);
  if (haveLoc && (lat != tenth(lat) || lon != tenth(lon))) {      // (v0.11.19) a place kept from before to four decimals is rounded
    lat = tenth(lat); lon = tenth(lon);                            // to a tenth of a degree, once, where it is kept as well
    prefs.putFloat("lat", lat); prefs.putFloat("lon", lon);
  }
  utcOffset = prefs.getLong("utcOff", 0);
  zoneOK = prefs.isKey("utcOff");          // (v0.11.18) false on a new unit and after the gift-wrap reset, until the first weather report
  needFood = prefs.getFloat("food", 82); needFun = prefs.getFloat("fun", 82); needLove = prefs.getFloat("love", 82);
  xpF = prefs.getFloat("xp", 0);
  level = levelFor(xpF);
  hatSel = prefs.getUChar("hat", HAT_NONE) % HAT_COUNT;
  noHat = prefs.getBool("nohat", false);
  msgLoad();
  outboxFromLedger();
  tttLoad();                               // (v0.11.22) the games of tic-tac-toe, and any moves still owed
  soundOn = prefs.getBool("sound", false);
  bestScore = prefs.getUShort("best", 0);
  runMin = prefs.getFloat("runMin", 0);
  lastRunMin = prefs.getUShort("lastRun", 0);
  bornEpoch = prefs.getULong("born", 0);
  kindSettled = prefs.getBool("klock", false);
  lastSeenEpoch = prefs.getULong("seen", 0);
  playXpToday = prefs.getFloat("pxp", 0);
  playFirsts = prefs.getUChar("pfirst", 0);
  lastDayOfYear = prefs.getShort("pday", -1);
  everSetUp = prefs.getBool("setupDone", false);
  diaryLoad();
  hintsLoad();
  travelNap = prefs.getBool("tnap", TRAVEL_NAP_DEFAULT);
  bdayMonth = prefs.getUChar("bdM", 0); bdayDay = prefs.getUChar("bdD", 0);
  makePersonality();
  uint64_t chip = ESP.getEfuseMac();       // the unit ID is the last three bytes of the chip's address, as usually written
  snprintf(unitId, sizeof(unitId), "%02X%02X%02X", (unsigned)((chip >> 24) & 0xFF), (unsigned)((chip >> 32) & 0xFF), (unsigned)((chip >> 40) & 0xFF));
  snprintf(apName, sizeof(apName), AP_NAME "-%s", unitId);
  otaAfterStart();
  if (newTricks) { int va = 0, vb = 0, vc = 0; sscanf(FW_VERSION, "%d.%d.%d", &va, &vb, &vc); happened(EV_UPDATE, (va << 16) | ((vb & 0xFF) << 8) | (vc & 0xFF)); }
  strlcpy(friendKey, prefs.getString("fkey", "").c_str(), sizeof(friendKey));
  if (strlen(friendKey) != 16) {                         // its own secret for the relay, made up once and kept
    snprintf(friendKey, sizeof(friendKey), "%08lx%08lx", (unsigned long)esp_random(), (unsigned long)esp_random());
    prefs.putString("fkey", friendKey);
  }

#if USE_MIC
  mic.setPins(MIC_SCK, MIC_WS, -1, MIC_SD);
  micOK = mic.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO);
  Serial.println(micOK ? "Mic started." : "Mic failed to start; running without it.");
#endif
  spk.setPins(SPK_BCK, SPK_WS, SPK_DOUT);
  spkOK = spk.begin(I2S_MODE_STD, SPK_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
  if (spkOK) {
    noteQ = xQueueCreate(24, sizeof(Note));
    xTaskCreatePinnedToCore(soundTask, "sound", 4096, nullptr, 1, nullptr, 0);
  }
  Serial.println(spkOK ? "Speaker started." : "Speaker failed to start; running silent.");
  xTaskCreatePinnedToCore(netTask, "internet", 16384, nullptr, 1, nullptr, 0);   // room for secure connections

  touchOK = true;                          // the touch chip takes a second or two to wake; the loop keeps asking
  imuOK = imuBegin();
  Serial.println(imuOK ? "Motion sensor started." : "Motion sensor not found; shake is off.");

  randomSeed(esp_random());
  for (int i = 0; i < 28; i++) { starX[i] = random(20, 220); starY[i] = random(12, 135); }
  scatterParticles();

  // WiFi: connect with the saved network, or put up the setup screen
  new (&pScene) WiFiManagerParameter(sceneHtml);
  new (&pPet) WiFiManagerParameter(petHtml);
  new (&pTalk) WiFiManagerParameter(talkHtml);
  wm.addParameter(&pCity);
  wm.addParameter(&pOwner);
  wm.addParameter(&pBday);
  wm.addParameter(&pScene);
  wm.addParameter(&pPet);
  wm.addParameter(&pPetName);
  wm.addParameter(&pTalk);
  wm.setTitle("Companion Setup");
  wm.setAPCallback(onPortalStarted);
  wm.setSaveParamsCallback(onParamsSaved);
  drawSetupScreen("Looking for WiFi...", "", "");
  logBegin();
  bool connected = runPortal(false);
  if (!connected && !prefs.getBool("setupDone", false)) connected = runPortal(true);   // never set up: show setup even if an old network is saved
  if (connected) afterConnect();
  else { demoMode = true; autoWeather = true; fastClock = true; Serial.println("No WiFi: running in demo mode."); }

  unsigned long now = millis();
  lastFrame = now;
  nextBlinkAt = now + 2000;
  nextWeatherAt = now + 15000;
  pet.nextAt = now + 1500;
  nextBubbleAt = now + 8000;
  nextJoyAt = now + 20000;
  nextQuirkAt = now + 30000;
  nextSayAt = now + random(2, 7) * 60000UL;   // its first line a few minutes in (if the voice is on)
  nextHumAt = now + random(5, 16) * 60000UL;
  nextSaveAt = now + 15UL * 60UL * 1000UL;
  nextChargeSnackAt = now + 20000;
  lastTouchAt = now;
  Serial.printf("Companion world v" FW_VERSION " ready. Scene: %s, creature: %s, mode: %s\n", SCENE_NAME[scene], PET_NAME[petKind], demoMode ? "demo" : "live");
  const char* habits[5] = { "hops", "spins", "looks around", "wiggles", "blows kisses" };
  Serial.printf("Unit ID %s. This one is %s, loves %s, and %s now and then. Level %d.\n", unitId, pepWord(), favWord(), habits[quirk], level);
#ifdef ESP_ARDUINO_VERSION_STR
  Serial.printf("Built with ESP32 core %s.\n", ESP_ARDUINO_VERSION_STR);
#endif
  Serial.println("Keys: s c m x p r (demo: w d n) | b t f g j h H o e u i k l q v z | L battery log, W wipe it, M log every minute for 3 h | N no naps | V travel naps | F friends | Y say a line | K say one of its own | J hum | D diary | A hints again | T secure test | U update now | G G gift-wrap reset");
}

void loop() {
  if (napping) { napStep(); return; }
  unsigned long now = millis();
  memset(paceLap, 0, sizeof(paceLap)); paceDimUs = 0; paceUnsent = false; paceRows = 0; paceLast = (uint32_t)micros();   // (v0.11.13) the stopwatch's marks start here
  float dt = (now - lastFrame) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  lastFrame = now;
  nowS = now / 1000.0f;

  handleInput(now);
  if (wantPortal) {                              // asked for by the menu, key 'p', or a 6-second BOOT hold
    wantPortal = false;
    saveCare();
    if (runPortal(true) || paramsChanged) {
      paramsChanged = false;
      if (WiFi.status() == WL_CONNECTED) afterConnect();
      else { resolveScene(); fetchNow = true; }
    }
    lastFrame = millis();
    return;
  }
  netTick(now);
  paceMark(PP_NET);
  updateMic(now);
  paceMark(PP_MIC);
  updateTouch(now);
  paceMark(PP_TOUCH);
  updateMotion(now);
  updatePower(now);
  otaTick(now);
  paceMark(PP_SENSE);
  if (ui != UI_WORLD && now > uiUntil) {               // cards close by themselves
    if (ui == UI_VISIT) leaveVisit(now);                 // (v0.11.20) left alone at a friend's house or in the meeting place: it goes home
    else if (ui == UI_MEET) leaveMeet(now);              // the proper way (the visit is sent; the place is told it has left)
    else if (ui == UI_TTT) leaveTtt(now);                // (v0.11.22) and from the game board, all the way home
    else ui = UI_WORLD;
  }
  visitWatch(now);                                       // and a visit that ended any other way (its card went, a card opened over it closed) is wound up, once

  if (demoMode || !timeOK) {
    if (autoWeather && now > nextWeatherAt) {
      setWeather((Weather)((weather + 1) % W_COUNT));
      nextWeatherAt = now + 15000;
    }
    // Demo clock: 24 h in 120 s
    dayHour += dt * (24.0f / 120.0f);
    if (dayHour >= 24.0f) dayHour -= 24.0f;
  } else {
    // Real local time
    time_t local = time(nullptr) + utcOffset;
    dayHour = (local % 86400L) / 3600.0f;
  }

  updateSky(dt);
  if (gameOn) updateGame(dt, now);
  else { updatePet(dt, now); updateHop(dt); }
  updateToys(dt, now);
  careTick(dt, now);
  updateBuddy(dt, now);
  hideTick(now);
  if (ui == UI_HOUSE) updateRoom(dt, now);
  if (ui == UI_VISIT) updateVisit(dt, now);
  if (ui == UI_MEET) updateMeet(dt, now);
  if (ui == UI_TTT) updateTtt(dt, now);
  waveTick(dt, now);
  talkTick(now);
  diaryTick(now);
  hintTick(now);
  logTick(now);
  paceMark(PP_RULES);

  bool hidden = false;                                   // (v0.11.14) is this picture a card that covers the whole glass?
  if (ui == UI_HOUSE) { drawRoom(now); updateFx(dt); paceMark(PP_SCENE); }
  else if (ui == UI_VISIT) { drawVisit(now); updateFx(dt); paceMark(PP_SCENE); }
  else if (ui == UI_MEET) { drawMeet(now); updateFx(dt); paceMark(PP_SCENE); }
  else if (ui == UI_TTT) { drawTtt(now); updateFx(dt); paceMark(PP_SCENE); }
  else {
  hidden = hideOn && worldHidden(now);
  drawOff = hidden;                                      // then the world is worked out but not painted
  drawSky(now);
  sceneBack();
  drawClouds(dt);
  drawSkyLife();
  drawLightning(now);
  drawGround();
  sceneProps();
  paceMark(PP_SCENE);
  drawObstacles();
  drawTreat();
  drawVisitor(now);                                      // (v0.11.20, visits part A) a friend who came by, standing beside the house
  drawPet(now);
  drawBuddy();
  drawWavePlane();
  drawSay(now);
  drawBall();
  drawGroundLife();
  paceMark(PP_ACTORS);
  sceneFront();
  drawParticles(dt);
  updateFx(dt);
  drawOff = false;
  paceMark(PP_FRONT);
  drawGameHud(now);
  drawMeetSign(now);                                     // (v0.11.20) someone is in the meeting place: a little signpost in the sky
  drawTttSign(now);                                      // (v0.11.22) a game is waiting for its move: a little board at the top of the sky
  drawCards(now);
  }
  drawLabel(now);
  paceMark(PP_CARDS);
  { uint32_t d = paceDimUs < paceLap[PP_CARDS] ? paceDimUs : paceLap[PP_CARDS];        // the dimming, which has its own stopwatch,
    paceLap[PP_CARDS] -= d; paceLap[PP_DIM] += d; }                                    // is taken out of the cards' time
  if (hidden && stillOn && !rowsOn) {                    // (v0.11.14) a card that covers the glass, unchanged since it was sent, is not sent again
                                                         // (with the rows trial on, every screen gets that from the row sums)
    uint64_t sum = canvasSum();
    bool same = sentOK && sum == sentSum;
    paceMark(PP_SAME);
    if (same) paceUnsent = true;
    else { presentFrame(); sentSum = sum; sentOK = true; }
  } else presentFrame();
  otaConfirmTick();
  if (petAsleep() != (asleepSince != 0)) {
    asleepSince = petAsleep() ? now : 0;
    if (timeOK && !demoMode) {                           // (a real night, not a two-minute demo one)
      if (asleepSince && isBedtime()) happened(EV_BED);
      else if (!asleepSince && !isBedtime()) happened(EV_MORNING);
    }
  }
  if (napWanted(now)) { napBegin(now); return; }

  // About 30 pictures a second; 10 while it sleeps, to save the battery
  paceMark(PP_AFTER);
  unsigned long budget = (petAsleep() && now - lastTouchAt > 12000 && !slideAt) ? 100 : 33;
  unsigned long spent = millis() - now;
  if (paceSkip) paceSkip = false;
  else paceNote(ui != UI_HOUSE && ui != UI_VISIT && ui != UI_MEET && ui != UI_TTT && slideWas ? PACE_SLOTS - 1 : (int)ui, spent);   // (those four draw no cards, so nothing slides in them)
  if (spent < budget) delay(budget - spent);
}
