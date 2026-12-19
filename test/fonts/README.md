# Real fonts for the rig

The firmware draws text with five fonts that come with LovyanGFX: `Font0`, `Font2`, `Font4`, `FreeSansBold9pt7b` and `FreeSansBold12pt7b`. The rig's canvas (`../fake/Arduino.h`) draws the same letters, with the same widths, from `../fake/real_fonts.h`.

| File | What it is |
|---|---|
| `../fake/real_fonts.h` | Generated. For each font: its height, and for every letter its advance and the dots it lights. About 44 KB. |
| `library.cpp` | The real library, compiled for the desktop. `glyphs` dumps every letter of the five fonts; `corpus FILE` draws lines of text and reports width, height, where the dots landed and a hash of the whole canvas. |
| `make_header.py` | Turns the dump into `real_fonts.h`. |
| `rig.cpp` | The rig's canvas drawing the same lines and printing the same report. |
| `corpus.py` | The lines to draw: every quoted string in the sketch, every letter alone and beside others, in all five fonts, with each way of anchoring text the sketch uses, at positions that include the edges. |
| `verify.sh` | Fetches the library, builds both programs and compares. `./verify.sh regen` rewrites the header first. |

The ordinary rig (`../run.sh`) needs none of this: it only reads `real_fonts.h`.

## What matches, and what does not

- **Plain text (letters 32 to 126):** the width `textWidth()` returns, the height `fontHeight()` returns, and every dot `drawString()` lights are the same as the library's, with text anchored at the top left, the middle, the middle left or the middle right (the four the sketch uses). On Dec 17: 7,615 lines, 0 differences.
- **Letters the fonts do not have** (accents, anything not plain ASCII): the rig draws one stand-in, the box the library draws for "é". The library's own result varies by font and letter. `sim::oddLetters` counts them, so a check can make sure none reach the screen.
- **Not covered:** text sizes other than 1, a background color behind text, and the other anchors. The sketch uses none of them. If it starts to, extend `drawString()` in `Arduino.h` and the corpus.
- **Everything that is not text** (circles, rounded boxes, arcs) is still the rig's own approximation of the library.

## When to run it again

- When the Firmware workflow lists a different LovyanGFX version (it prints the library list in "Install the ESP32 core and libraries"): set `LGFX_TAG` in `verify.sh`, run `./verify.sh regen`, and commit the header if it changed.
- When the sketch starts using another font: add it to the lists in `library.cpp` and `rig.cpp`, then `./verify.sh regen`.

The glyph shapes are LovyanGFX's (FreeBSD licence). It carries Font0 from the Adafruit GLCD font, Font2 and Font4 from Bodmer's TFT_eSPI, and FreeSansBold from GNU FreeFont by way of Adafruit GFX.
