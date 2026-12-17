#!/usr/bin/env python3
"""Tiles frames dumped by the rig into one labelled picture, each as the round glass shows it.

  python3 sheet.py out/sheet.png status_card menu_friends ...
  python3 sheet.py out/sheet.png --title "v0.11.5: main menu" --cols 3 "menu_grid=Main menu" "menu_gear=Settings"
  python3 sheet.py out/sheet.png --zones status_card          # also draws the safe zones (90% and 83% of the radius)
  python3 sheet.py out/sheet.png --dir /tmp/pics a b c        # frames from another folder (default: out/)

Each frame is 240x240 from the canvas. It is stretched to 412x412 the way the firmware does it (each screen
dot shows the nearest canvas dot, so 172 of every 240 columns come out two dots wide and 68 one dot wide;
that unevenness is what roughens small text on the board) and cut to the circle. "name=Label" gives a tile a
label other than its file name. Needs Pillow.
"""
import sys
from PIL import Image, ImageDraw, ImageFont

WORLD, GLASS = 240, 412


def glass(im):
    """A 240x240 frame as the 412x412 round screen shows it."""
    src = im.convert("RGB").load()
    out = Image.new("RGB", (GLASS, GLASS), (12, 12, 14))
    dst = out.load()
    m = [(i * WORLD) // GLASS for i in range(GLASS)]          # the firmware's own mapping (mapXY)
    r = GLASS / 2.0
    for y in range(GLASS):
        for x in range(GLASS):
            if (x + 0.5 - r) ** 2 + (y + 0.5 - r) ** 2 <= r * r:
                dst[x, y] = src[m[x], m[y]]
    return out


def font(size):
    for path in ("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Helvetica.ttc"):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            pass
    return ImageFont.load_default()


def main(argv):
    out_path, args = argv[1], argv[2:]
    folder, title, cols, zones, names = "out", None, 4, False, []
    while args:
        a = args.pop(0)
        if a == "--dir": folder = args.pop(0)
        elif a == "--title": title = args.pop(0)
        elif a == "--cols": cols = int(args.pop(0))
        elif a == "--zones": zones = True
        else: names.append(a)
    cols = min(cols, max(1, len(names)))
    rows = (len(names) + cols - 1) // cols
    pad, label_h, top = 14, 30, (46 if title else 0)
    cell = GLASS + pad
    sheet = Image.new("RGB", (cols * cell + pad, top + rows * (cell + label_h) + pad), (24, 24, 26))
    d = ImageDraw.Draw(sheet)
    if title:
        d.text((pad, 10), title, fill=(255, 255, 255), font=font(24))
    f = font(17)
    for i, n in enumerate(names):
        name, _, label = n.partition("=")
        tile = glass(Image.open("%s/%s.ppm" % (folder, name)))
        if zones:
            z = ImageDraw.Draw(tile)
            for frac, col in ((0.90, (255, 194, 77)), (0.83, (96, 196, 120))):
                rr = GLASS / 2.0 * frac
                z.ellipse((GLASS / 2 - rr, GLASS / 2 - rr, GLASS / 2 + rr, GLASS / 2 + rr), outline=col)
        x, y = pad + (i % cols) * cell, top + pad + (i // cols) * (cell + label_h)
        sheet.paste(tile, (x, y))
        d.text((x + 4, y + GLASS + 5), label or name, fill=(230, 230, 230), font=f)
    sheet.save(out_path)


if __name__ == "__main__":
    main(sys.argv)
