# Desktop test rig

This compiles the real sketch on a computer against fake hardware and checks how it behaves, so a new version is tested before it is flashed. It needs Linux (or WSL), `g++` and nothing else. Python with Pillow is only needed for the picture sheets.

```
./run.sh                 # all behavior checks, about 40 minutes (the battery checks and the hours away from WiFi are the slow part)
./run.sh "home:"         # only checks whose name contains this
./run.sh soak            # 40 simulated minutes of random poking
./run.sh pictures        # save frames to out/ to look at
./run.sh "pictures: v0.11"   # the screens v0.11.0 and v0.11.1 changed (status card pages, a waiting message, a long note, hints, the nub, its own lines)
./run.sh "v0.11.1"           # only the checks that came with v0.11.1
./run.sh "pictures: world"   # the four scenes at noon, dusk and night at each step of the world's polish (POLISH=3 for one step), and in four kinds of weather
SOAK_DEMO=1 SOAK_SEED=2 ./run.sh soak     # the soak in demo mode, with another seed
SOAK_NAPS=1 SOAK_MIN=600 ./run.sh soak    # a long soak that leaves it alone now and then, so it naps
SOAK_SLIDES=1 ./run.sh soak               # the soak with cards rising and leaving (off on a unit since v0.11.13)
SOAK_WHOLE=1 ./run.sh soak                # the soak with every picture sent whole from the start, as before v0.11.17 (keys 1, 2 and 5 come up in any soak)
SKETCH=/path/to/other.ino ./run.sh        # test a different copy of the sketch
```

Everything is built with the address and undefined-behavior checkers on, so bad memory use stops the run.

It is built in the C++ dialect the board's compiler uses (`gnu++2b`), so what that compiler warns about by default shows up here as well. The GitHub build has to show no compiler warnings, so **a warning inside the sketch stops the run before any check** (the compiler's output is kept in `out/build.log`). Warnings in the checks themselves are shown and do not stop it.

A full run can be split over two cores: `GROUP_MOD=2 GROUP_REM=0 ./out/tests` beside `GROUP_MOD=2 GROUP_REM=1 ./out/tests` (after one `./run.sh` has built it) runs every second group each; the two totals add up to the full run.

## What is here

| File | What it is |
|---|---|
| `fake/Arduino.h` | The fake board: clock, pins, battery voltage, buttons, touch chip, motion sensor, mic, speaker, settings storage, the FAT storage area, WiFi, the setup portal, HTTP, and a small software renderer standing in for the canvas. The `sim::` values at the top are what tests steer. |
| `fake/*.h`, `fake/*.hpp` | One-line stubs so the sketch's `#include` lines resolve to the fake board. |
| `tests.cpp` | The checks, a random soak, and the picture dumps. It includes the sketch directly, so tests can read and set the sketch's own variables. |
| `run.sh` | Builds and runs. |
| `visits_data.inc`, `visits_screens.inc`, `meet.inc`, `visits_review.inc` | The checks for visits and the meeting place (v0.11.20), one file per part of the work plus one for what the independent review found. `tests.cpp` includes them just above its list of groups. Groups are named `visits: ...` and `meet: ...`; the pictures are `pictures: visits` and `pictures: meet`. |
| `ttt_data.inc`, `ttt_screens.inc`, `ttt_review.inc` | The checks for tic-tac-toe (v0.11.22): the rules and messages (every game there is, two toys against each other with messages crossing, doubled and lost, a search of every order of events), the board's screen, and what the independent review found. Groups are named `ttt: …`. |
| `upgrade.sh`, `upgrade_seed.inc` | Does an update keep what a unit has? Builds the published v0.11.18 from the repository's history, lives three days with it (setup, play, messages, a diary), then starts the current sketch on that stored state and runs the `upgrade:` checks in `tests.cpp`: which stored settings changed, every stored file byte for byte, no second setup. About five minutes. It cannot see the chip's own WiFi storage, which an update does not write to. |
| `assets.cpp`, `assets.sh` | Not checks: saves the toy's art as pictures for the iOS app (`integration/assets/`), drawn by the sketch's own code. `./assets.sh` builds, runs and writes the PNGs. Run it when art in the sketch changes. |
| `fake/real_fonts.h` | The firmware's five fonts, letter by letter, generated from the real library. See `fonts/README.md`. |
| `fonts/` | How `real_fonts.h` is made, and the proof that the rig's text matches the library's (`fonts/verify.sh`). Not needed to run the checks. |
| `sheet.py` | Tiles dumped frames into one labelled picture, each stretched to 412x412 the way the firmware stretches it and cut to the round glass: `python3 sheet.py out/sheet.png --title "..." sleep_desert "status_card=Status card" ...` (`--zones` draws the safe zones) |

## How it works

- **Every start-up runs in its own process**, so the sketch really starts from scratch each time. Settings, the storage area, the saved WiFi network and the wall clock are carried between start-ups in a temporary folder. A test is a list of start-ups; `gapNext` is how long the unit stays switched off before the next one.
- **Time is simulated.** `delay()` moves the clock, so ten minutes of running takes a few seconds.
- **Losing power or going to deep sleep** throws `SimHalt`; a test sees `halted` and the reason.
- **Light sleep (naps)** moves the clock by the timer wake-up, or wakes at once for a pressed PWR button or a finger if those wake-ups are on. `sim::holdPwr`, `sim::holdBl`, `sim::wakeTouch`, `sim::sleptMs` show what the sketch set up; `sim::accelX` tilts the board; `sim::tpIntStuck` holds the touch pin low with nothing to report. Deep sleep with a nap's wake-ups still set is reported as a halt reason, so that mistake fails checks.
- **The internet task is not a real task.** `netMirror()` in `tests.cpp` does what `netTask()` does in the sketch. If `netTask()` changes, change `netMirror()` to match.
- **Text is drawn with the real fonts.** The canvas draws the same letters, with the same widths, as the five LovyanGFX fonts the firmware uses (`fake/real_fonts.h`, dumped from the library itself; `fonts/` has the dump, the comparison with the real library, and what is and is not covered). So `textWidth()` gives the board's answer, the sketch picks the same font and the same line breaks as on the board, and a picture shows whether text fits. Everything that is not text (circles, rounded boxes, arcs) is still the rig's own approximation. Every piece of text a frame draws is also recorded (`sim::texts`: what it said, its font, the box the library lays it out in, and the box of the dots it really lit), so a check can ask what was on the screen and where: `drawNow()`, then `drew("...")`, `textInside(left, right)` or `textOnRound()`. `sim::oddLetters` counts letters the fonts do not have.
- **Its own lines, the hints and the menu nub are switched off after each start-up** (`boot()` does it), so that checks about other things are not interrupted by a speech bubble or a label. A check that is about them calls `theirOwn()` to switch them back on. The soak runs with all of them on.
- **The screen is told things in order, and the rig checks the order.** The fake screen follows what the real driver is asked to do: a write is started, a window is opened, the dots go into it (in one go, or strip after strip), and the write is ended. Dots with no window open, more dots than the window holds, a window left before it is full, columns not in fours (this screen's rule) and half a dot each count in `sim::glassFaults` (`sim::glassWhy` says what the first one was); the soak checks that it stayed at zero. A whole 412x412 picture adds one to `sim::frames`, and `sim::gwCalls` says in how many sends it went. A window that is less than the whole glass adds one to `sim::bands` and its rows to `sim::bandRows`, and `sim::narrow` counts windows that are not the full width. With `sim::glassOn = true` every dot is also kept in `sim::glass` as the glass would show it, so a check can compare whole pictures; it is off by default because it slows long runs.
- **The glass is watched.** With `watchGlass` on, `run()` compares the glass with the canvas after every loop in which anything went to the screen, and counts the loops and dots that differ (`watchBadLoops`, `watchBadDots`, `watchFirst`). The soak runs with it on from start to finish (v0.11.15), so a row left unsent that should have gone shows whatever led to it: strips, the old way, or changed rows only.
- **Part pictures.** Since v0.11.17 a picture is as a rule only the screen rows that changed, plus a band of two canvas rows that moves down the picture. A check that asks "is it drawing?" uses `sentAll()`, which counts whole pictures and part pictures. Checks that are about whole pictures (how one is cut into strips, what one costs, v0.11.14's shortcut for an unchanged one) call `wholePictures()` after start-up, which is serial key 2's way. Checks that count rows exactly set `rollRows = 0`; the band has a group of its own, which spoils the rig's glass and watches it put itself right.
- **How much is painted.** `sim::dotsPainted` counts every dot the drawing library writes to the canvas. The checks for v0.11.14 use it to show that under a card that covers the glass none of the world is painted, and they run the same minutes of use twice from the very same start (a copy of the process takes one course, the process itself the other) to show that the picture and the world's state after every loop are the same with the world painted or not.
- **The microsecond clock** (`micros()`) is the millisecond clock times a thousand, 32 bits wide as on the board. `sim::usPerCall` moves it on by that much at every reading, which is how the stopwatch's checks give each piece of the loop a known time; `sim::micWaitMs` makes the microphone slow to answer, for one piece that really takes time.
- **The settings store can run short or fail**: `sim::nvsFree` is what it says it has free (on the board that count includes a spare page of 126), and `sim::nvsFailBytes` makes writing a block fail.
- **The setup page is faked**: `sim::portalOwner`, `sim::portalPetName`, `sim::portalPet` and the rest are what the person "types", `sim::portalTalk` is the "Let it talk" tick box, and `sim::portalTalkBox = false` is a page with no such box at all.
- The sketch's `usbHostSeen()` reads `simUsbHost` when `SIM_USB_HOST` is defined, which is how tests plug a computer in.
- **Updates are faked end to end**: the manifest and the firmware file are whatever `sim::otaManifest`, `sim::otaBinSize`, `sim::otaMd5` and `sim::otaDeliver` say, `sim::certOk` is whether GitHub's certificate checks out, and a restart throws `SimHalt`. `sim::pendingVerify` makes a start-up count as a freshly installed version on trial.

## What it cannot tell you

That the sketch compiles in the Arduino IDE with the real libraries, how anything looks on the real glass (the pictures show the right letters in the right places, stretched as the firmware stretches them, but not the glass itself: its brightness, its dot size, the rim of the case, or how small text reads at arm's length), what the real touch chip, buttons, mic, speaker or battery do, frame rate, or whether secure connections work from the board. Those are only proven on hardware.

## Adding a check

Write a `static void t_something()` that calls `boot()` or `bootLive(hour)`, drives the board (`tap`, `swipe`, `rub`, `holdAt`, `key`, `pwrPress`, `bootPress`, `run(ms)`, or the `sim::` values), and uses `CHECK(condition, "what should be true")`. Add it to the `tests` list at the bottom. After changing the sketch, break the new behavior on purpose once and confirm a check fails.
