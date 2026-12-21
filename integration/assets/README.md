# Art pack for the iOS app

The toy's art as PNG files, for the app to show a Companion that looks like the one on the key ring.
Made Dec 21, 2026 from firmware v0.11.18.

**The toy has no image files.** Every creature, hat, house and icon is drawn by code, shape by shape, on
every picture. So this pack is not a copy of some source art: it is that drawing code, run on a desktop
against the test rig's stand-in for the screen, with the results saved. Nothing in it was drawn by hand or
touched up.

**These files are for the app only.** The firmware does not load them and will not.

| | |
|---|---|
| Pictures | 701 PNG files, 1.6 MB: 604 with a see-through background, 84 whole pictures, 13 overview sheets |
| List of them | [manifest.json](manifest.json): every file, its size, where it sat on the canvas, its anchor points, plus names and colors |
| To look at first | [_sheets/](_sheets/): 13 overview sheets, enlarged, with names under each picture |
| To make it again | `test/assets.sh` (needs g++, python3, Pillow, numpy). About a minute. |

## What is in it

| Folder | Count | What |
|---|---|---|
| `creatures/<kind>/<colors>/` | 200 | 4 creatures x 5 color sets x 10 pictures: `idle`, `blink`, `walk_1`, `walk_2`, `dance_1`, `dance_2`, `eat`, `glum`, `sleep`, `idle_left` |
| `creatures/<kind>/moods/` | 52 | In the first color set: sunglasses, umbrella, scarf, cold, hot, grumpy, dizzy, holding flowers, and five thought bubbles (food, play, love, sigh, low battery) |
| `creatures/<kind>/hats/` | 48 | Each creature wearing each of the 12 hats |
| `creatures_3x/<kind>/<colors>/` | 120 | Six poses drawn three times larger (see "Sizes") |
| `hats/1x`, `2x`, `6x` | 36 | The 12 hats alone: 4 earned by level, 8 worn on holidays |
| `gifts/1x`, `2x`, `6x` | 21 | The seven things friends send: wave, heart, fart, flowers, ball, snack, song |
| `items/…` | 24 | Bouquet, paper plane, cookie, heart, star, note, lightning snack, ball |
| `icons/needs/…` | 15 | Food, play, love, sigh, battery |
| `buddies/…` | 24 | The level 7 buddy of each scene, awake and asleep: beetle, snail, crab, pigeon |
| `scenes/<scene>/<noon, dusk, night>/` | 78 | Each of the 4 scenes at 3 times of day: its layers (sky, far, ground, things, and a front layer in the northwest and the city), the layers together (`backdrop`), and the toy's own picture (`as_on_the_toy`) |
| `scenes/<scene>/weather/` | 11 | The toy's picture in cloud, dust, heat, snow, cold, fog, rain, wind and storm |
| `homes/` | 12 | The four homes cut out of their scenes, at noon, dusk and night |
| `rooms/<scene>/` | 25 | Inside each home, day and evening: with the creature, empty and furnished, empty and bare |
| `interface/parts/` | 10 | Menu tiles, cog, back button, need bars, the three-dot nub |
| `interface/screens/` | 12 | Whole screens: menu, settings, character (colors, hats), status (2), friend, mail, send, speech, label, mail badge |

Names in the pictures (`Sam`, unit `C3B2A1`) are the test rig's made-up ones.

## Sizes

- **The canvas is 240 x 240.** The toy draws everything on it, then stretches it 1.72 times onto a round
  412 x 412 screen, 36 mm across. Every picture here is in canvas dots. Whole pictures are the full square;
  the toy shows the circle inside it (the corners are never seen).
- **Creatures** are drawn at 1.4 times their original art (`creature_scale` in the manifest). A standing
  creature is between 40 x 48 and 76 x 37 dots.
- **`1x`** is the size the toy draws the thing in the world. **`2x`** is the size on the Send screen.
  **`6x`** and **`creatures_3x`** are not stretched pictures: the same code drew the same shapes larger, so
  curves are rounder. The toy never shows those sizes. Thin lines (whiskers, mouths) stay one or two dots
  wide however large the shape, so they look finer there than on the toy.
- **To show a picture larger, repeat its dots; do not smooth it.** Whole-number sizes (2, 3, 4 times) with
  no interpolation keep the look. Smoothing turns it into a blurry copy of something that was never blurry.

## Colors

- The screen has 16-bit color (5 bits red, 6 green, 5 blue). The PNGs hold what the screen shows, widened to
  8 bits so that white is 255. So a color in a PNG is close to, but not equal to, the color in the code:
  Cream is (250, 246, 236) in the code and (255, 247, 239) in a picture.
- `manifest.json` has the code's colors: every creature's color set by role (body, belly, eye and so on),
  and the ten interface colors. Use those for anything the app draws itself (backgrounds, buttons, text).
- **Light.** The toy dims its scenery by the time of day and keeps the creature at least 45% lit. Creatures,
  hats and items here are in plain daylight. Scene layers and homes come at noon, dusk and night.
- **Weather tints the creature.** `hot` blends it toward red, `cold` and `snow_scarf` toward blue. Those
  three mood pictures carry the tint; the rest do not.

## The look

- Flat shapes with hard edges: circles, ellipses, rounded boxes, triangles, lines. No outlines, no
  gradients inside a shape, no smoothing at the edges. The sky is the one gradient, in bands 4 dots tall.
- Shadows are the only see-through paint (`has_soft_shadow` in the manifest marks the pictures that have
  one). Creature pictures have no shadow: on the toy it is painted on the ground under them.
- Interface: Midnight cards, Cream tiles and buttons, Ink text, one accent per job (Honey food, Mint play,
  Berry love). Corners are rounded by 8 to 16 dots.
- The screen is round. Nothing to see or tap lies outside 90% of the radius, no text outside 83%, and
  anything tapped is at least 44 dots (6.8 mm) on its short side. The app's screens are not round and
  need not follow this; a picture of the toy in the app should.
- **Text.** The toy uses five small fonts from its graphics library: `FreeSansBold9pt7b` and
  `FreeSansBold12pt7b` (GNU FreeSans Bold) for names and buttons, and the library's built-in `Font2`,
  `Font4` and `Font0` for running text, big numbers and tiny counts. They are bitmap fonts made for a
  small screen. I would not copy them into the app: use a rounded, heavy system face for headings and
  check any font's licence before shipping it. The whole-screen pictures show how text sits.

## Anchor points

Each see-through picture is cut down to what was drawn. `manifest.json` keeps where it came from:

```json
{ "file": "creatures/kitten/classic/idle.png", "size": [55, 51], "canvas_xy": [88, 141],
  "points": { "feet": [32.0, 49.0], "hat": [37.6, -1.4], "neck": [32.0, 23.8],
              "mouth": [54.4, 21.0], "eyes": [39.0, 17.5] },
  "scale": 1.4, "facing": 1, "neck_half_width": 12.6, "eye_half_gap": 5.6 }
```

- `points` are in the picture's own dots, from its top left. They can lie outside it.
- `feet`: where it stands. Put this on the ground. `hat`: where a hat sits; a hat picture has a `hat`
  point too, so lay one on the other. `mouth`: where food and flowers go. `eyes`: between the eyes.
- `canvas_xy`: where the picture's top left was on the 240 canvas.
- Scene layers are not cut down: all are 240 x 240 and stack as they are, in number order.
  `4_things` carries the home's doorstep, door and roof points.
- `ground_y_every_8_px`: how high the ground is across each scene, for standing a creature on it.

## What to know before relying on it

- **Edges may differ from the real screen by a dot.** The drawing code is the toy's, but on the desktop the
  library that fills circles, ellipses and rounded corners is the test rig's stand-in for the toy's graphics
  library. Colors, positions, sizes and text (the real fonts) are the same; the exact dots along a curved
  edge can differ. Nobody has compared these pictures dot for dot with a real screen.
- **Left is not a perfect mirror of right.** Flipping a right-facing picture is off by a dot here and
  there (7 to 195 dots out of a couple of thousand), from rounding. `idle_left` is included for comparison. Flipping is
  fine for the app; it will not match the toy dot for dot.
- **A hat placed by its anchor lands within one dot.** I rebuilt all 48 hat-and-creature pictures from the
  parts: 14 matched the picture drawn in one go exactly, 34 were a dot off along an edge. The 48 ready-made
  pictures in `creatures/<kind>/hats/` are the ones drawn in one go.
- **Poses are single moments.** The toy does not have frames: it moves a creature a little on every
  picture (a slow bob at rest, feet lifting on a sine wave). `walk_1` and `walk_2` are the two ends of a
  step, `idle` the middle. For smooth movement the app should move the picture, as the toy does.
- **The homes are cut from the layer they are drawn in,** so a neighbor comes along: the cabin has a tree
  at its right edge, the beach hut has the line of surf.
- **Moving weather is only in the whole pictures.** Rain, snow, clouds, fog, dust, lightning, birds and
  the cabin's smoke are moving paint, not objects, so there is no separate picture of them.
- **Furniture is not separate.** A room comes bare (level 1) or furnished (level 8). Rug, lamp, wall art,
  plant, trophy shelf and buddy arrive at levels 2 to 7, one each.
- **Not in the pack:** the hop game's obstacles, the WiFi setup screens, hiding and peeking, going in and
  out of the door, the "Zzz" over the roof, tricks. Ask and I will add them.
- **There is no collectible artwork yet.** Finds, places and the scrapbook are v0.12 work that has not
  been drawn. The trophy on the shelf is the only collectible on the toy today. They will be added here
  when they exist.
- Holiday hats are worn by the calendar, not chosen: Santa until Dec 26, New Year from Dec 30, and so on.

## How it is made, and who changes it

`test/assets.cpp` includes the real sketch, the same way the checks do, sets the creature, scene and time,
and calls the sketch's own drawing functions. Each see-through picture is drawn twice, on black and on
white; `integration/tools/make_assets.py` compares the two to find what is see-through, cuts the picture to
size, and writes the PNGs, the manifest and the sheets.

Do not edit these files by hand: the next run replaces them. If the app needs a pose, a size or a piece
that is missing, ask for it (a pull request to this README, or a note to the product owner) and it gets added
to the exporter. That keeps one source for the art, and both products looking like the same toy.
