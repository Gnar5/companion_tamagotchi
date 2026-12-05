# Companion Tamagotchi

A small creature that lives on a round touch screen. It roams a landscape, the sky shows the real weather and time of day, and it has slow-draining needs (Food, Fun, Love) that nobody has to babysit. Nothing dies.

Runs on the **Waveshare ESP32-S3-Touch-LCD-1.46** (412x412 round touch screen, mic, speaker, motion sensor, battery charging, all on one board). Nothing to wire.

## Status

- Current firmware: `firmware/companion_world_v0.5_ws146/` (reports itself as v0.5.3 on Serial)
- Known-running fallback: `firmware/fallback/companion_world_v0.4_ws146/` (v0.4.3)
- Screen, touch, mic, WiFi setup, automatic location and battery charging have been confirmed on a real board.
- Each new version is tested on a desktop stand-in before it is flashed, so the newest changes may not be proven on hardware yet. The header of each sketch says what changed.

## What it does

- Four scenes (desert, northwest forest, beach, city) and four creatures (dinosaur, sasquatch, axolotl, kitten), each with four color combos
- Ten weather states drawn as the actual sky, with real local time and weather from Open-Meteo (no account or API key)
- Touch: tap to boop, rub to pet, tap the ground to call it over, swipe to throw a ball, swipe up for the status card, hold for the menu
- Needs, moods, XP and levels, unlockable hats, holiday hats by the calendar
- A one-tap hop game
- Dances to loud, steady music
- Sleeps from 10 pm to 6 am with the screen dimmed; a touch keeps it up 10 minutes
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

The screen shows "Setup". On a phone, join the WiFi network `Companion-Setup` and a page opens: pick the home WiFi, type a city (or leave it blank to find it automatically), a name, a scene and a creature. WiFi details are stored on the device, never in the code. With no setup within 3 minutes it runs in demo mode (2-minute days, cycling weather).

## Controls

| Do this | It does this |
|---|---|
| Tap the creature | Boop. Five fast pokes makes it grumpy for a bit. |
| Rub the creature | Petting: hearts, fills Love |
| Tap the ground | It walks to that spot |
| Tap the sky | Time and temperature; tap again for the day count |
| Swipe left or right | Throws a ball |
| Swipe up | Status card: Food, Fun, Love, level, battery |
| Swipe down | Closes a card, or shows the time |
| Hold 1 second | Menu: Snack, Play / Character, Sound, Setup |
| Shake the toy | It gets dizzy |
| PWR button, hold 2 s | Saves and powers off |
| BOOT button | Tap = time. Hold 6 s = setup screen. |

## Serial keys

Type a letter and press Enter:

```
s scene   c creature   m dance   x demo on/off   p setup   r refresh weather
w next weather (demo)  d noon (demo)  n midnight (demo)
b boop  t pet  f snack  g game  j jump  h hat  u sound  i status  k shake  l +10 XP
o next color combo   e Character screen   H try on the holiday hats
v print the battery reading
z swap the picture style (whole world stretched / exact 2x with the edges cropped)
```

## Things to tune

The top of the sketch has one-line settings: mic dance level, creature and home size, bedtime hours, screen brightness, and how fast the needs drain. If the picture is wrong on a new board, the same block has switches for inverted colors, swapped red and blue, mirrored touch, and screen speed.

## Notes

- The battery percent is an estimate from voltage. The board has no fuel-gauge chip.
- Weather requests skip certificate checking, since only public weather data is fetched.
- No license has been chosen yet.
