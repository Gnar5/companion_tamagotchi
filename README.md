# Companion Tamagotchi

**A tiny creature that lives in a world the size of a watch face.**

It wanders a little landscape on a round touch screen. When it rains outside your window, it rains in there too, and out comes a tiny umbrella. The sun and moon cross its sky on your clock. Poke it and it hops. Rub it and hearts float up. Play music and it dances. Leave it alone for a few days and it sulks, but it never dies and it never nags.

It runs on one board, the **Waveshare ESP32-S3-Touch-LCD-1.46**: a 412x412 round touch screen, mic, speaker, motion sensor and battery charging, with nothing to wire.

## The story so far

### Where it started: a face

The first sketch was two big eyes on a round screen with three moods and a ring of weather around the edge. It worked, and it was a little boring. A face can only look at you.

### The turn: a world, not a face

So the eyes went, and a small creature in a landscape took their place. The weather stopped being an icon and became the sky. The clock became the sun and the moon. Mood stopped being an expression and became what the creature does.

| Version | What happened |
|---|---|
| World v0.1 | One desert, one creature. A sky that runs from dawn to night, ten kinds of weather, and a creature that walks, idles, blinks and goes home to sleep. |
| World v0.2 | Four scenes and four creatures: dinosaur, sasquatch, axolotl, kitten. It started dancing to music. |
| World v0.3 | It went online. Set it up from a phone, and it shows your real time and real weather. Leave the city blank and it works out where it is, so it follows you when you travel. |

All of that ran on a hand-wired rig: a Seeed XIAO ESP32S3, a 240x240 round screen and a separate microphone, eleven jumper wires per unit.

### The jump: one board, and touch

Then the whole thing moved to a single board with a bigger screen and a touch panel, and touch changed what the toy could be.

| Version | What happened |
|---|---|
| v0.4 | The big one. Booping, petting, calling it over, throwing a ball. Needs, moods, XP, levels and hats. A hop game. Sounds. A personality for every unit, decided by its chip: how lively it is, the weather it loves, and one habit of its own. |
| v0.4.1 to v0.4.3 | First night on real hardware. Internet requests moved to the background so the picture never freezes, bedtime became 10 pm to 6 am, and the menu got big enough to read at arm's length. |
| v0.5 | A bigger creature and proper houses: an adobe house, a log cabin, a beach hut on stilts, a brownstone. A Character screen for picking the creature, its colors and its hat on the device. Holiday hats that turn up by the calendar, from New Year to Christmas. |
| v0.5.1 to v0.5.3 | Honesty about the battery. The board has no fuel gauge, so the percent comes from voltage: shown in steps of 10, hidden while charging, with a counter for time on battery. |
| v0.5.4 | A battery log. It keeps a diary in its own storage: a line every 10 minutes, plus every start-up, plug-in, bedtime and power-off. First real result: about 9 hours on a charge, mostly asleep overnight. |
| v0.5.5 | It moved indoors. At bedtime it walks into its house, the lights go out and the Zzz drifts up from the roof; in a storm it shelters inside and peeks out of the door. Needs now run down in about a week. Playing earns XP as well as care, with a bonus for the first pet, fetch, dance, game and snack of each day. The PWR button does a random trick. A reset gets a unit ready to give away. |
| v0.6.0 | Updates over WiFi. Once a day it asks this repository whether a newer version is published. It installs by itself while asleep or left alone, checks the download, and goes back to the old version if the new one fails to start. GitHub builds every version, and a release is one small file edit (see [`ota/`](ota/)). |
| v0.6.1 | No changes. The first version delivered over the air, to prove that updates work. |
| v0.6.2 | A test version that failed on purpose when installed over the air, released to one unit. The board went back to the previous version by itself and then skipped the bad one, as designed. Not for flashing. |
| v0.6.3 | Battery percent recalibrated from a full logged run (a full battery now reads 100%, not 90%). "Charged" stays on once charging finishes. Unplugging a full unit from a wall charger is noticed sooner. Serial key `M` logs the battery every minute for 3 hours. |
| v0.6.4 | Naps. Left alone and still for 10 minutes (2 minutes once it is asleep at night), the screen goes dark and the processor sleeps, waking four times a second to feel for movement. Pick it up, touch it or press PWR and it wakes with a stretch. About 20 hours on a charge instead of about 10. |
| v0.7.0 | Tap the house to go inside: a room for each scene with a window showing the real weather, and furniture that arrives with levels. At night it is asleep in bed and can be petted without waking it. Levels now run to 20, with rewards so far through level 8: hats, furniture, a flip trick, a little buddy that follows it around, and Sparkle colors. Sunglasses on sunny days. Hide and seek. A secret tap-tap-hold trick. Birthdays: the owner's, from the setup page, and the creature's yearly gotcha day. |
| v0.7.1 | Needs run down faster (yellow in about 10 hours, empty in about 4 days), with XP adjusted to keep about 3 months to level 20. Hat arrows stop at the ends. A real-looking food bowl. The clock re-syncs after long naps. |
| v0.7.2 | The room bowl moved under the window, where it is easier to tap; the plant moved by the door. |
| v0.8.0 | Friend waves: Menu > Friends, pick a friend, Wave or Love; waves arrive as a paper plane, through a small relay ([`relay/`](relay/)) at `companion-relay.crosscutanalytics.com`. A "No hat" choice on the Character screen. |
| v0.8.1 | Checks for waves every minute while awake (was 5 minutes). |
| v0.8.2 | Fix: a wave tapped right after opening Friends (while it was checking in) was dropped. |
| v0.9.0 | Message threads: Menu > Friends > Chat shows everything sent and received with that friend; Send has wave, love and fart, then flowers, a ball, a snack and a song as levels unlock. Each arrives with its own effect; an envelope badge shows unread ones. |
| v0.9.1 | Personalities spread out properly (units were coming out nearly the same): a third each Mellow, Steady and Peppy, seven favorite weathers that suit the scene, five habits. The battery log says "updated over the air" or "vX would not start" at start-up. |
| v0.10.0 | Its voice: where switched on at the relay, Claude writes short lines it says in a speech bubble now and then and sometimes when booped, what it thinks of each message from a friend, a tune for every song sent, and tunes to hum. Key Y says the next line. |
| v0.10.1 | What it says on its own stays up (with a chime) until you tap; the dance trick has its own music; first hum 5-15 min in, then every 45-120 min; every line printed to serial; key J hums now. Relay: keeps the last 50 lines per unit, shows the model what it said recently so it doesn't repeat, owner's name at most once a batch, a more natural voice. |
| v0.10.2 | Fix: an update's note was cut off at 31 letters; long labels now wrap to two lines on the round screen. |
| v0.11.0 | Every touch does something: a slightly long press or a tap that slid a little is a tap, a slow swipe is a swipe, and a quick rub is petting (it used to count as a poke). The status card always shows what the next level brings, with the battery time, version and unit ID on a second page. A message that has not reached the relay shows "..." and goes out again after a restart. Away from home WiFi it tries the relay less and less often instead of every minute. A name for the creature and a "Let it talk" tick box on the setup page. Each check-in tells the relay its version, battery, level and last restart. Relay: units are added without deploying, and much stricter checks on what the voice may say (nothing needy, nothing that pries). |
| v0.11.1 | A diary: from the day it is set up it writes down what happens to it (the first time for everything, how often, a line for each day, and dated moments such as levels, best scores and a friend's first message), ready for a scrapbook to open in January with Christmas already in it. Nothing shows it yet; serial key D prints it. Its voice is told what just happened to it and how many days it has been around. Lines of its own: 181 handwritten ones, each said only when it fits (what just happened, a special day, the weather, the time of day, its mood, its kind, its personality), never twice in a week, for when the relay has nothing for it to say (its lines for a special day, and for the weeks around Christmas, take turns with the relay's, which is kept off Santa on purpose); with "Let it talk" unticked it stays silent. Hints for a new owner, one at a time, and a small nub at the bottom of the screen that opens the menu until the hold has been used three times. Away from home it looks for its WiFi within 5 minutes while in use and within 10 of being moved (the waits had reached 20). A nap that copes with being carried is in, switched off until it is proven on a keyring (serial key V). |
| v0.11.2 | Naps fixed for one personality in five: a creature whose habit is to wiggle now and then counted its own wiggle as company and never napped by day, so it ran flat in under 9 hours. Only music it hears or plays now keeps it up. |
| v0.11.3 | The setup network carries the unit's ID (`Companion-Setup-D0C258`), shown on the setup screen, so that units opened together are not mixed up. |
| v0.11.4 | Tapping the envelope plays the missed messages again (the paper plane, then the thing itself) instead of opening the thread, which only showed a list. They then count as read; the thread is under Menu > Friends. If the creature is indoors or asleep the thread opens as before. |
| v0.11.5 | The first piece of the visual redesign, and two changes to how it behaves. What it says on its own shrinks to three dots after 45 seconds: tap the dots to read the line again, tap anywhere else to put them away. A short press of PWR in the world now opens the menu (it used to do a trick); on any other screen it still goes home, in the hop game it still jumps, and the press that wakes it from a nap only wakes it. Tricks are its own idea now: happy, and touched in the last five minutes, it does one by itself every three to six minutes. Under the hood: round-screen layout rules as shared code (content inside 90% of the radius, text inside 83%, tap targets at least 44 canvas pixels), which every redrawn screen will use. The desktop rig now draws text with the real fonts. |
| v0.11.6 | Which creature it is can be changed on the Character screen for the first week after setup. After that it is who it is: the screen shows its kind greyed with the note "Change it in Setup", and only the Setup page can change it. Colors and hats stay free. A unit updated from an earlier version counts its week from the day it was set up; the gift-wrap reset gives the new owner a week of their own. |
| v0.11.7 | Once its kind is settled the Character screen no longer shows it at all (v0.11.6 showed it greyed with a note); the Setup page is where it can still be changed. The colors row and the hat row share the room: half as tall again, with bigger letters. |
| v0.11.8 | A new menu: one page of four illustrated tiles (Snack, Play, Friends, Style) with a small cog under them for the settings (Sound, Setup, Back). Unread messages show as a count on the corner of the Friends tile. It is the first screen laid out by the round-screen rules: every label inside 83% of the radius, every tile and button at least 44 canvas pixels and inside 90%, and the picture and the touch areas come from one list. A weather or time label no longer sits on top of the menu. |
| v0.11.9 | The status card is a character profile on a round card: its portrait in a round window, its name, what it is like, its level with a bar for the way to the next one, a bar for each need in its own color (honey for food, mint for fun, berry for love), and what the next level brings. A tap turns to the second page (days together, battery, best score, XP in numbers, version, unit ID) and a tap there closes it; a sideways swipe turns the page either way. Laid out by the round-screen rules, and no label sits on top of it. |
| v0.11.10 | The Character screen shows what there is to choose: a swatch for each color combo in its own colors, and a wardrobe of hats. What is not earned yet is greyed with the level that unlocks it (Sparkle colors at level 8, the hats at levels 2 to 5). Two tabs under a live preview, with the one in use ringed in honey; everything tapped is 44 canvas pixels or more. For the first week the colors tab also has a cell that turns it into the next kind of creature. |
| v0.11.11 | Friends is a mailbox. A friend's page shows their creature, their name between two arrows, and two big buttons, Mail and Send (unread mail is a count on Mail). The mail is three large cards at a time, newest at the bottom: theirs in cream on the left, yours in blue on the right, each with a big picture of what was sent; one still waiting to go is darker with "...", one the relay refused has a red "!". The things to send are seven pictures in 44-pixel cells, the ones not earned yet greyed with their level. The way back is an arrow, and what it has to say ("Sent!", "No WiFi yet") shows on the top line. With this, all eight screens keep to the round-screen rules. |
| v0.11.12 | Cards rise and leave. The menu, the status card, Character, Friends, the mail and the things to send come up from the bottom of the glass in about 150 ms and go back down the same way. Cards lie on each other: one opened from another rises over it, and going back uncovers it. The world keeps moving behind, and dims as the menu or the status card comes up. Only the pictures in between change: what a tap does and when a card closes are as before. Serial key `P` prints how long the pictures take, screen by screen. |
| v0.11.13 | Quicker pictures. Measured on a board, v0.11.12 drew 12 pictures a second in the world and 6 to 8 on the cards, not the 30 its pacing aims for, and a touch is only looked for once per picture. So cards appear at once again (a 150 ms slide was a single extra picture that showed no movement; the slide's code stays, switched off), and the dimming behind the menu and the status card is worked out from three short tables instead of dot by dot, with the same result. For the bench: serial key `P` also says where a picture's time goes, piece by piece, and keys `2` and `1` switch to sending the picture to the screen in strips and back (a trial; a restart always begins the usual way). `P` also tallies touches (what the touch chip said and what was made of it), and key `3` prints every touch as it happens. |
| v0.11.14 | Less work behind a card that covers the glass. Under Character, Friends, the mail and the things to send, the world is still worked out in every picture (its clouds drift, its rain falls) but is no longer painted, and a picture that is the same as the one last sent is not sent to the screen again. Nothing looks different: in the desktop rig the same minutes of use run both ways give the same picture and the same state after every loop. Serial key `4` switches both shortcuts off and on, to compare with `P`. |
| v0.11.15 | The picture goes to the screen in strips as a matter of course. On a board that halved the time a picture takes (the world from 111 ms to 53, about 9 pictures a second to 19), and the glass shows the same. A tap is acted on sooner: a finger the touch chip has said nothing about is taken as gone after 90 ms, not 150 (on a board the chip reported the lift for about one touch in four, and never went silent in the middle of one). A tap anywhere in the strip under the menu's four tiles opens the settings; the gear there is small, and a near miss used to close the menu. For the bench: serial key `5` sends only the screen rows that changed since they were last sent (a trial; in the rig that is about one row in five in calm weather and nearly all of them in rain), key `1` sends the picture the old way, all at once, and key `2` or a restart goes back to strips. |
| v0.11.18 | The diary's first day. The time zone comes with the weather report, after the clock is set. A unit that has never had one (new, or after the gift-wrap reset) counted its days from Greenwich until the report was in: for the seconds the requests take or, when the weather service does not answer, until a later visit. West of Greenwich in the evening Greenwich is already on tomorrow, so the first moments were filed under tomorrow's date and the rest of the evening under today's: two lines, the later day first. Now, when its first time zone arrives, a line filed under Greenwich's day is moved to the unit's own day, the day list is put in order (two lines for one day become one) and written at once. East of Greenwich, where those moments fall under yesterday, the line is left alone. A day whose date is a guess is not touched, nor is anything when a known time zone changes. A day list that an earlier version left out of order is put in order at start-up. Dated moments always had their real times. Nothing about the layout of what is saved changes. |
| v0.11.19 | **Privacy and security fixes** (not published yet: staged on development units first). Every request the toy makes now checks the server's certificate, the weather and the place included; there is no plain HTTP and no fallback to it. With no city typed in, the rough place comes from the relay (`GET /where`) and not from a lookup service over plain HTTP. A place is kept and sent to a tenth of a degree (about 11 km) and no finer; one kept from before is rounded at the first start. The setup page's own WiFi network has a password, new every time the page opens, shown on the toy's screen and kept nowhere. What goes to the relay for the voice names a friend by its creature, never by its owner. Relay: no owner's name goes to the AI model with another unit's request, and a friend whose owner switched talking off is not described at all. Settings, progress, the diary and the saved WiFi are untouched by the update (`test/upgrade.sh` starts this version on a state made by the published v0.11.18). |
| v0.11.17 | Only the screen rows that changed are sent, as a matter of course (a trial behind serial key 5 in v0.11.15): on a board the world went from 53 ms a picture to 28, the 30 a second its pacing aims for, and the glass showed the same. With every picture a band of two rows that moves down the picture is sent whether it changed or not, so every row of the glass is written again every four seconds and a row the glass got wrong puts itself right. The first picture after a nap goes out whole. Serial key 2 sends the whole picture every time, key 1 the old way all at once; key 5 or a restart goes back. A tap that lands a little under a button is that button's: a thumb reaching for the lowest buttons covers the rim, and one board read three taps of four at the gear 23 to 33 rows under its middle. Straight below a button, within 24 rows (3.7 mm), on nothing else; a tap on a button or in its 4-row margin is never moved. Under the menu's lower tiles that makes the first 24 rows the tile's and the rest of the strip the gear's. It looks the same. |
| v0.11.16 | The world, polished, in three steps on top of the artwork that was there. Grounded: a shadow under the creature (smaller when it hops, none indoors), its buddy, the ball, its home and the cactus, tree, palm or lamp; shadows follow the slope, lean away from the sun, are strongest at noon and faint at night; the ground is a shade deeper toward the viewer and has a lit edge; the sun and the moon have a glow. Depth: mesas, a second mountain range, deeper water and a sail, more of the town, each pale with distance; pebbles, grass, flowers, wet sand, shells and pavement seams on the ground (hidden under snow); clouds have an underside. Life: birds by day, butterflies, fireflies and a shooting star after dark, an aeroplane's light over the city, smoke from the cabin in snow. Nothing is stored and no random number is drawn for any of it; in the desktop rig the same minutes of use with and without it leave the world in the same state after every loop. Serial key `6` goes round the steps (0 is the world as it was) to compare on the glass, and `P` now says for each screen how its pictures went with WiFi on and with it off. |

### Where it is now

- Current firmware: `firmware/companion_world_v0.5_ws146/` (v0.11.18, released Dec 19 to the four test boards only: 774924, D0C258, 7743A0, 7743E0). Decided Dec 19: the gifts ship on the newest version. v0.11.4 (commit `4cb1d2d`), the earlier gift baseline, stays published and unchanged, to go back to by cable.
- Known-running fallback: `firmware/fallback/companion_world_v0.4_ws146/` (v0.4.3)
- Screen, touch, mic, WiFi setup, automatic location, battery charging, over-the-air updates (including going back after a bad one), naps, the house, hide and seek, and friend waves between two boards are confirmed on real hardware.
- Dec 12, on the two test boards: distinct personalities per unit (Steady/rain and Mellow/fog), and the voice working end to end (Claude Haiku lines via the relay, refills, humming). v0.10.1 and v0.10.2 updated over the air to both.
- Published but not yet checked on a board: message threads and the things to send beyond a wave (v0.9.0), lines that stay up until tapped and the dance-trick music (v0.10.1), and everything in v0.11.0 and v0.11.1.
- The relay is live at `companion-relay.crosscutanalytics.com` (Cloudflare Worker + D1). Two units are in its group and have the voice on: 774924 and D0C258. It keeps the last 50 lines each unit said, for review.
- Dec 13: the relay code here is ahead of the one that is live. It adds each unit's check-in report, settings kept in the database, and the stricter checks on the voice, and keeps 300 entries per unit. The database already has the new columns (added Dec 13 with the old relay still running, which it did not notice). It goes live at the next `npx wrangler deploy`; firmware v0.11.0 and v0.11.1 work with either (the relay that is live ignores the parts of a check-in it does not know).
- Each new version is tested on a desktop stand-in before it is flashed, so the newest changes may not be proven on hardware yet. The header of each sketch says what changed. The stand-in is in [`test/`](test/): the real sketch compiled against fake hardware, with behavior checks and a random soak.

## Where it's going

### Before the gifts go out (Dec 22)

Decided Dec 13: the keychain use comes first, every gift is in one friend group, and the voice is on for every gift (each owner can switch it off on the setup page).

- **v0.11.0 (Dec 13, the two test boards):** the fixes in the table above.
- **v0.11.1 (Dec 13, the two test boards):** the hints, the diary, its own lines, recent happenings passed to the voice, and the travel nap (switched off), as in the table above.
- **v0.11.2 (Dec 16, the two test boards):** the nap fix for creatures whose habit is a wiggle, found in D0C258's battery log (it never napped by day).
- **v0.11.3 (Dec 16, the two test boards):** the setup network named for each unit.
- **Dec 14 to 19:** bench checks on the boards, and fixes only. The travel nap is switched on for the gifts only if it proves itself in a pocket; otherwise it ships off and is switched on later. **Dec 19 to 20:** freeze.
- **The voice:** read 200 logged lines, including the ones the relay turned down, and tune the prompt and the lists.
- **Battery:** a pocket test (carried for an hour or two with the battery log on), and a day's log with the voice on.
- **The rest of the hardware:** about 6 more boards and 2 battery packs, and the cases (a keychain-style shell with room for the battery).
- **Before wrapping:** add each unit's ID to the relay's group and to the update list, then a gift-wrap reset on each unit (key G twice), and maybe a small quick-start card.

### After Christmas

Three tracks: reliability (hardware, battery, networking, firmware), design (the menus and cards should feel like the world does) and delight (personality, things to discover, progression).

- **Levels 9 to 20** are being redrawn around things to do and discover rather than things to wear. The pace is decided in January, and nothing is promised by a date.
- **A living world, not an arcade.** A scrapbook of memories, a pond, the odd nighttime event, treasure found while exploring and kept on a shelf in the house.
- **More from the sensors.** Tilt and face-down tricks, and dancing on the beat.

## What it does

- Four scenes (desert, northwest forest, beach, city) and four creatures (dinosaur, sasquatch, axolotl, kitten), each with four color combos, plus a fifth (Sparkle) at level 8
- Ten weather states drawn as the actual sky, with real local time and weather from Open-Meteo (no account or API key)
- Touch: tap to boop, rub to pet, tap the ground to call it over, swipe to throw a ball, swipe up for the status card, hold for the menu
- Needs that run down over about 4 days, moods, XP and levels to 20 (about 3 months), unlockable hats and furniture, holiday hats by the calendar
- XP from care and from play: petting, fetch, dancing, snacks, the game and tricks, with a first-of-the-day bonus for each
- A one-tap hop game, and hide and seek (tap where it peeks out)
- A room inside its house, with furniture that comes with levels and a bowl for snacks
- Sunglasses on sunny days; a little buddy that follows it around from level 7
- Friend messages between companions in different homes: a thread with each friend, and things to send (wave, love, fart, flowers, a ball to chase, a snack, a song), each with its own arrival
- A voice: short lines in a speech bubble. Where the relay has the voice switched on they are written by Claude, about its day, with tunes for songs and humming. With no WiFi, or nothing from the relay, it has handwritten lines of its own that fit the moment, and on special days a few of those are said either way. Each owner can untick "Let it talk" on the setup page, and then it does not speak at all
- A diary it keeps from its first day (nothing shows it yet), and hints that teach a new owner the touches one at a time
- A name of its own, from the setup page, that can be changed later without losing anything
- Party hat and confetti on the owner's birthday and on its yearly gotcha day
- Dances to loud, steady music
- Does a trick of its own every few minutes (a spin, a jump, a little dance, blown kisses, a party popper, and a flip from level 6) when it is happy and someone has touched it lately
- Sleeps inside its house from 10 pm to 6 am; tap the house to see it asleep in bed, tap anywhere else to bring it out for 10 minutes
- Naps when left alone and still for 10 minutes: dark screen, sleeping processor, wakes when moved, touched or on PWR
- Shelters indoors in a storm and peeks out of the door
- Updates itself over WiFi from this repository, so a finished unit never needs a cable again
- Battery level from voltage, shown in steps of 10, with a time-on-battery counter

## Hardware

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-1.46 | ESP32-S3R8, 8 MB PSRAM, 16 MB flash, onboard antenna |
| 3.7 V LiPo with a JST 1.25 mm plug | Optional. Check + and - against the marks by the battery socket before plugging in; polarity varies between vendors. |

The board gets warm while charging a low battery. Keep the battery from resting against the back of the board.

## Arduino IDE setup

**Board settings (Tools menu)**

| Setting | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| Flash Size | 16MB (128Mb) |
| PSRAM | OPI PSRAM |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| USB CDC On Boot | Enabled |
| USB DFU On Boot | Disabled |
| USB Firmware MSC On Boot | Disabled |
| Upload Mode | UART0 / Hardware CDC |
| USB Mode | Hardware CDC and JTAG |

**Libraries (Tools > Manage Libraries)**

- GFX Library for Arduino, by Moon On Our Nation (drives the screen)
- LovyanGFX, by lovyan03 (only used to draw the picture in memory)
- WiFiManager, by tzapu

Open the `.ino` from its folder, pick the port, upload. Serial Monitor runs at 115200.

If an upload will not start, unplug the battery, hold BOOT while plugging in USB, then upload. This board has no RESET button.

## First run

The screen shows "Setup". On a phone, join the WiFi network the screen names, `Companion-Setup-` plus the unit's ID (for example `Companion-Setup-D0C258`, so that boxes opened side by side are not mixed up), with the password the screen shows under it (v0.11.19: eight letters and digits, new every time the setup page opens), and a page opens: pick the home WiFi, type a city (or leave it blank to find it automatically), a name, a birthday (optional), a scene and a creature, a name for the creature (optional), and leave "Let it talk" ticked or untick it. WiFi details are stored on the device, never in the code. Holding BOOT for 6 seconds brings the page back later; changing the creature's name or the tick box there changes nothing else. With no setup within 3 minutes it runs in demo mode (2-minute days, cycling weather).

## Controls

| Do this | It does this |
|---|---|
| Tap the creature | Boop. Five fast pokes makes it grumpy for a bit. |
| Tap the three dots above its head | Shows again what it said (a line it says on its own shrinks to three dots after 45 seconds). A tap anywhere else puts them away. |
| Tap, tap, hold the creature | A secret trick |
| Tap the house | Go inside. Tap the bowl for a snack; tap the door or swipe down to come back out. |
| Rub the creature | Petting: hearts, fills Love. A quick little rub counts too. |
| Tap the ground | It walks to that spot |
| Tap the sky | Time and temperature; tap again for the day count |
| Swipe left or right | Throws a ball |
| Swipe up | Status card: its portrait, name, level with a bar to the next one, Food, Fun and Love, and what the next level brings. Tap the card (or swipe sideways) for its second page: days together, battery, time on battery, XP, version and unit ID. A tap there, a swipe down or PWR closes it; left alone it closes after 15 seconds. |
| Swipe down | Closes a card, or shows the time |
| Hold 1 second | Menu: four tiles (Snack, Play, Friends, Style) and a cog for the settings (Sound, Setup). A tap beside them closes it; left alone it closes after 20 seconds. |
| Tap the nub (three dots at the bottom) | Opens the menu too. The nub is there until the hold has been used three times. |
| Menu > Friends | Pick a friend (arrows or swipe). **Mail** opens your mail with them, three cards at a time (swipe down for older, up for newer); **Send** opens the things to send: wave, love, fart, then flowers (level 2), ball (3), snack (4), song (5). A message still waiting to go out shows "..." on its card (and a red "!" if the relay refused this unit). The arrow goes back; OK or PWR goes home. |
| Tap the envelope | Plays the missed messages again (the paper plane, then the thing itself); they then count as read. |
| Shake the toy | It gets dizzy |
| Pick it up or move it | Wakes it from a nap |
| PWR button, tap | Opens the menu. On any other screen it goes home; in the hop game it jumps; the press that wakes it from a nap only wakes it. |
| PWR button, hold 2 s | Saves and powers off |
| BOOT button | Tap = time. Hold 6 s = setup screen. |

## Serial keys

Type a letter and press Enter:

```
s scene   c creature   m dance   x demo on/off   p setup   r refresh weather
w next weather (demo)  d noon (demo)  n midnight (demo)
b boop  t pet  f snack  g game  j jump  h hat  u sound  i status  k shake  l +10 XP  q trick
o next color combo   e Character screen   H try on the holiday hats
v print the battery reading
L print the battery log (CSV)   W wipe the battery log
z swap the picture style (whole world stretched / exact 2x with the edges cropped)
T test the secure (HTTPS) connection
M battery log every minute for the next 3 hours
N no naps until the next restart (a nap drops the Serial Monitor; wake it before typing)
F friends: the relay, the roster, messages waiting; and check the relay now
Y say the next line now (its voice; only if the relay sends lines)
K say one of its own lines now (if one fits and it has not used up the day's allowance)
J hum now (if a hum has come in)
D print the diary
A start the hints over (and bring the menu nub back)
V travel naps on/off: when on, it naps 10 minutes after the last touch even while it is being carried
P how long the pictures take: milliseconds for each screen, under each where that time goes, piece by piece, and how it went with WiFi on and off; a tally of touches; then starts counting over
1 send the picture to the screen the old way, all at once, to compare with P   2 in strips, the whole picture every time
5 in strips, and only the screen rows that changed since they were last sent, as it is from the start (so does a restart)
6 the world's polish, a step at a time: 0 the world as it was, 1 grounded, 2 and depth, 3 and life (as built; so does a restart)
3 touch log on or off: every touch printed as the toy sees it (off after a restart)
4 the shortcuts behind full-screen cards off or on (on after a restart), to compare with P
U check for an over-the-air update now, and install it if there is one
G reset for giving the unit away (type it twice): forgets the WiFi, name, city, progress and log
```

## Things to tune

The top of the sketch has one-line settings: mic dance level, creature and home size, bedtime hours, screen brightness, how fast the needs drain, how long before a nap and how much movement wakes it, and what counts as a tap, a swipe and a hold (`TAP_STILL_PX`, `SWIPE_MIN_PX`, `HOLD_MS`). The XP for each level and what each level brings are in `LEVEL_XP` and `REWARD`. Friend waves need `RELAY_URL` (the relay's address; empty = friends off); `FRIEND_CHECK_S` is how often it checks for waves while awake (60 seconds). If the picture is wrong on a new board, the same block has switches for inverted colors, swapped red and blue, mirrored touch, and screen speed.

## Friends (the relay)

Companions in different homes reach each other through a small Cloudflare Worker in [`relay/`](relay/) (its README has the deploy steps, the settings and what each list checks). Each companion checks in every minute while it is awake and in reach of its WiFi, never while asleep or napping; out of reach it tries after 1, 2, 5 and 10 minutes, then every 20, and at once when Friends is opened or something is sent. Once the waits are that long it also looks again within 5 minutes while someone is using it (a touch, the charger going in), and within 10 of being set down or picked up, so that coming home does not mean waiting out the 20 (v0.11.1).

- **Who is let in:** the unit IDs in the relay's group. To add a companion, add its unit ID (printed at start-up, and on the second page of the status card) to the `group` setting in the relay's database, which needs no deploy, and to `units` in `ota/release.json` so it gets updates too.
- **What passes between homes:** only the kind of message, the owner's first name and the creature's name from the setup page, and the creature. Nothing free-form.
- **What each check-in tells the relay** (v0.11): the firmware version, battery percent and whether it is charging, the level, minutes since it started, why it last restarted, and any update it gave up on. This is how a set of gifts is looked after from afar.
- **Its voice** (v0.10): for units that have it, the relay asks Claude (Haiku) for short lines and tunes, given the creature's kind and name, personality, mood, weather, time of day, scene, level and season, plus the owner's first name, and (v0.11.1) how many days it has been around and the last few things that happened to it, in fixed wordings such as "had a snack" or "got a heart from Biscuit" (up to five, from the last three hours; from v0.11.19 a friend is named there by its creature, never by its owner, and the relay takes owners' names out of anything an older firmware sends). Every line is checked before it is sent: plain letters, short, no words a kids' toy should never say, nothing needy or guilt-tripping, no questions about the person or their home, no dares. Each unit is allowed 40 model calls a day. The key is a Worker secret (`npx wrangler secret put ANTHROPIC_API_KEY`), never in the firmware or this repo.

## Notes

- The battery percent is an estimate from voltage. The board has no fuel-gauge chip.
- Every request checks the server's certificate (v0.11.19): the weather, the place, the relay and updates. Before that version the weather and place requests did not, and could fall back to plain HTTP. Certificates' dates are not compared with the clock (the framework's default), so a unit whose clock is not set yet can still connect; the chain and the server's name are checked.
- What leaves the toy: its city or rough location to the weather service (Open-Meteo, to a tenth of a degree; with no city typed in, the relay is asked roughly where the internet connection is and answers to a tenth of a degree, keeping nothing. Before v0.11.19 a lookup service was asked over plain HTTP), a daily check of this repository for updates, and the relay check-ins described above. With "Let it talk" ticked, a check-in that asks for lines also says what the creature was just doing, in the fixed wordings described under Friends (whether or not the relay has the voice switched on for that unit); unticked, none of that is sent. The diary stays on the device. Sound from the microphone is only ever measured on the device, to notice music and voices; none of it is stored or sent anywhere.
- No license has been chosen yet.
