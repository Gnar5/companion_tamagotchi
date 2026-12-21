#!/usr/bin/env python3
"""Turns what test/assets.cpp draws into the art pack under integration/assets/.

    test/assets.sh            builds the exporter, runs it, then runs this

The exporter (the toy's real drawing code, compiled for the desktop) leaves 240x240 pictures in
test/out/assets_raw: whole pictures as one file, see-through ones as a pair drawn on black (.k) and on
white (.w). This script works out what is see-through from each pair, cuts the picture down to what was
drawn, and writes PNG files, a list of them with their sizes and anchor points (manifest.json), and a few
overview sheets. It draws nothing itself. Needs Pillow and numpy.
"""
import json, shutil, sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
RAW = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "test/out/assets_raw"
OUT = ROOT / "integration/assets"

# Where each home stands in its scene's "things" layer (left, top, right, bottom on the 240 canvas), cut out
# as a picture of its own. Chosen by eye from the layers; the homes do not move.
HOME_BOX = {"desert": (150, 118, 208, 178), "northwest": (150, 122, 208, 182),
            "beach": (150, 122, 208, 190), "city": (156, 104, 206, 182)}
HOME_NAME = {"desert": "adobe_house", "northwest": "cabin", "beach": "beach_hut", "city": "brownstone"}


def load(path):
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.int16)


def see_through(k, w):
    """k: drawn on black, w: drawn on white. Returns RGBA (uint8)."""
    diff = (w - k).max(axis=2)                      # 0 where solid, 255 where nothing was drawn
    alpha = np.clip(255 - diff, 0, 255)
    rgb = np.zeros_like(k)
    part = alpha > 0
    a = alpha[part].astype(np.float32)[:, None] / 255.0
    rgb[part] = np.clip(np.rint(k[part] / a), 0, 255)   # undo the darkening of part-see-through paint
    return np.dstack([rgb, alpha]).astype(np.uint8)


def save(img, rel):
    path = OUT / (rel + ".png")
    path.parent.mkdir(parents=True, exist_ok=True)
    Image.fromarray(img).save(path)
    return rel + ".png"


def main():
    if not (RAW / "list.tsv").exists():
        sys.exit(f"nothing to work from in {RAW}: run test/assets.sh")
    for sub in OUT.iterdir() if OUT.exists() else []:   # everything here is made by this script, except the README
        if sub.name != "README.md":
            shutil.rmtree(sub) if sub.is_dir() else sub.unlink()
    facts = json.loads((RAW / "facts.json").read_text())
    sprites, frames, ground, problems, empty = [], [], {}, [], []
    for line in (RAW / "list.tsv").read_text().splitlines():
        kind, name, *rest = line.split("\t")
        if kind == "ground":
            if rest:
                ground[name] = [float(v) for v in rest]
            continue
        points, numbers = {}, {}
        for item in rest:
            key, val = item.split("=")
            if "," in val:
                points[key] = [float(v) for v in val.split(",")]
            else:
                numbers[key] = float(val)
        if kind == "frame":
            img = np.asarray(Image.open(RAW / (name + ".ppm")).convert("RGB"))
            frames.append({"file": save(img, name), "size": [240, 240]})
            continue
        rgba = see_through(load(RAW / (name + ".k.ppm")), load(RAW / (name + ".w.ppm")))
        ys, xs = np.nonzero(rgba[:, :, 3])
        if len(xs) == 0:
            empty.append(name)
            continue
        layer = name.startswith("scenes/")              # the layers of a scene stay whole, so they stack as they are
        x0, y0, x1, y1 = (0, 0, 239, 239) if layer else (int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max()))
        if not layer and (x0 == 0 or y0 == 0 or x1 == 239 or y1 == 239):
            problems.append(f"{name}: reaches the edge of the canvas, so part of it may be cut off")
        entry = {"file": save(rgba[y0:y1 + 1, x0:x1 + 1], name), "size": [x1 - x0 + 1, y1 - y0 + 1], "canvas_xy": [x0, y0]}
        if points:
            entry["points"] = {k: [round(v[0] - x0, 2), round(v[1] - y0, 2)] for k, v in points.items()}
        if numbers:
            entry.update({k: (int(v) if float(v).is_integer() else round(v, 3)) for k, v in numbers.items()})
        if rgba[:, :, 3].min() == 0 and ((rgba[:, :, 3] > 0) & (rgba[:, :, 3] < 255)).any():
            entry["has_soft_shadow"] = True
        sprites.append(entry)
        if layer and name.endswith("/4_things"):         # the home, cut out of the layer it is drawn in
            _, sc, when, _ = name.split("/")
            bx0, by0, bx1, by1 = HOME_BOX[sc]
            cut = rgba[by0:by1 + 1, bx0:bx1 + 1]
            e2 = {"file": save(cut, f"homes/{HOME_NAME[sc]}_{when}"), "size": [bx1 - bx0 + 1, by1 - by0 + 1], "canvas_xy": [bx0, by0], "scene": sc}
            e2["points"] = {k: [round(v[0] - bx0, 2), round(v[1] - by0, 2)] for k, v in points.items()}
            e2.update({k: round(v, 3) for k, v in numbers.items()})
            sprites.append(e2)

    # a creature facing left must be the mirror of it facing right, or the app cannot simply flip it
    mirror = {}
    for kind in facts["creatures"]:
        for col in kind["colors"]:
            d = OUT / "creatures" / kind["name"] / col["folder"]
            r, l = Image.open(d / "idle.png"), Image.open(d / "idle_left.png")
            same = r.size == l.size and np.array_equal(np.asarray(r)[:, ::-1], np.asarray(l))
            mirror.setdefault(kind["name"], []).append(bool(same))
    facts["facing_left_is_exact_mirror"] = {k: all(v) for k, v in mirror.items()}
    # the colors must have come through: a creature's body and the interface's cream are never black
    first_color = lambda c: next(v for v in c.values() if isinstance(v, list))
    if any(sum(first_color(c)) == 0 for k in facts["creatures"] for c in k["colors"]) or sum(facts["interface_colors"]["cream"]) == 0:
        problems.append("facts.json: colors came out as zeros")

    manifest = {"about": "Made by integration/tools/make_assets.py from the firmware's own drawing code. Do not edit by hand.",
                "facts": facts, "ground_y_every_8_px": ground,
                "sprites": sorted(sprites, key=lambda e: e["file"]), "frames": sorted(frames, key=lambda e: e["file"])}
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=1) + "\n")
    sheets()
    n_png = sum(1 for _ in OUT.rglob("*.png"))
    size = sum(p.stat().st_size for p in OUT.rglob("*") if p.is_file())
    print(f"{len(sprites)} see-through pictures, {len(frames)} whole pictures, {n_png} PNG files, {size / 1e6:.1f} MB")
    print("facing left is an exact mirror:", facts["facing_left_is_exact_mirror"])
    if empty:
        print("drew nothing (left out):", ", ".join(empty))
    for p in problems:
        print("CHECK:", p)
    return 1 if problems else 0


def sheet(name, rows, zoom=2, bg=(92, 96, 118), cell_pad=6, label=True):
    """rows: lists of (file relative to OUT, caption). One overview picture, enlarged without smoothing."""
    cells = [[(Image.open(OUT / f).convert("RGBA"), cap) for f, cap in row] for row in rows]
    cw = max(im.width for row in cells for im, _ in row) * zoom + cell_pad * 2
    rh = [max(im.height for im, _ in row) * zoom + cell_pad * 2 + (12 if label else 0) for row in cells]
    W, H = cw * max(len(r) for r in cells), sum(rh)
    out = Image.new("RGB", (W, H), bg)
    draw = ImageDraw.Draw(out)
    y = 0
    for row, h in zip(cells, rh):
        for i, (im, cap) in enumerate(row):
            big = im.resize((im.width * zoom, im.height * zoom), Image.NEAREST)
            x = i * cw + (cw - big.width) // 2
            out.paste(big, (x, y + h - (12 if label else 0) - cell_pad - big.height), big)
            if label:
                draw.text((i * cw + 4, y + h - 12), cap[: cw // 6], fill=(236, 236, 244))
        y += h
    path = OUT / "_sheets" / (name + ".png")
    path.parent.mkdir(parents=True, exist_ok=True)
    out.save(path)


def sheets():
    facts = json.loads((RAW / "facts.json").read_text())
    kinds = facts["creatures"]
    sheet("creatures_colors", [[(f"creatures/{k['name']}/{c['folder']}/idle.png", f"{k['name']} {c['name']}") for c in k["colors"]] for k in kinds], zoom=3)
    poses = ["idle", "blink", "walk_1", "walk_2", "dance_1", "dance_2", "eat", "glum", "sleep", "idle_left"]
    sheet("creatures_poses", [[(f"creatures/{k['name']}/classic/{p}.png", p) for p in poses] for k in kinds], zoom=3)
    moods = ["sunglasses", "rain_umbrella", "snow_scarf", "cold", "hot", "grumpy", "dizzy", "flowers", "wants_food", "wants_play", "wants_love", "sigh", "low_battery"]
    sheet("creatures_moods", [[(f"creatures/{k['name']}/moods/{m}.png", m) for m in moods] for k in kinds], zoom=3)
    hats = [h["file"] for h in facts["hats"]]
    sheet("hats", [[(f"hats/2x/{h}.png", h) for h in hats]] + [[(f"creatures/{k['name']}/hats/{h}.png", h) for h in hats] for k in kinds], zoom=3)
    gifts = [g["file"] for g in facts["gifts"]]
    items = ["bouquet", "paper_plane", "cookie", "heart", "star", "note", "lightning_snack", "ball"]
    needs = ["food", "play", "love", "sigh", "battery"]
    buds = ["beetle", "snail", "crab", "pigeon"]
    sheet("gifts_items_icons", [[(f"gifts/6x/{g}.png", g) for g in gifts], [(f"items/6x/{i}.png", i) for i in items],
                                [(f"icons/needs/6x/{n}.png", n) for n in needs] + [(f"buddies/6x/{b}.png", b) for b in buds] + [(f"buddies/6x/{b}_asleep.png", b + " asleep") for b in buds]], zoom=1)
    parts = sorted(p.relative_to(OUT).as_posix() for p in (OUT / "interface/parts").glob("*.png"))
    sheet("interface_parts", [[(p, Path(p).stem) for p in parts[:6]], [(p, Path(p).stem) for p in parts[6:]]], zoom=3)
    screens = sorted(p.relative_to(OUT).as_posix() for p in (OUT / "interface/screens").glob("*.png"))
    half = (len(screens) + 1) // 2
    sheet("interface_screens", [[(p, Path(p).stem) for p in screens[:half]], [(p, Path(p).stem) for p in screens[half:]]], zoom=1)
    sc = facts["scenes"]
    sheet("scenes_backdrops", [[(f"scenes/{s}/{w}/backdrop.png", f"{s} {w}") for w in ("noon", "dusk", "night")] for s in sc], zoom=1)
    sheet("scenes_layers_noon", [[(f"scenes/{s}/noon/{l}.png", f"{s} {l}") for l in ("1_sky", "2_far", "3_ground", "4_things", "5_front") if (OUT / f"scenes/{s}/noon/{l}.png").exists()] for s in sc], zoom=1)
    wx = sorted(p.relative_to(OUT).as_posix() for p in OUT.glob("scenes/*/weather/*.png"))
    sheet("scenes_weather", [[(p, p.split("/")[1] + " " + Path(p).stem) for p in wx[:6]], [(p, p.split("/")[1] + " " + Path(p).stem) for p in wx[6:]]], zoom=1)
    homes = sorted(p.relative_to(OUT).as_posix() for p in (OUT / "homes").glob("*.png"))
    sheet("homes", [[(p, Path(p).stem) for p in homes[:6]], [(p, Path(p).stem) for p in homes[6:]]], zoom=3)
    rooms = sorted(p.relative_to(OUT).as_posix() for p in OUT.glob("rooms/*/*.png"))
    per = [[(p, Path(p).stem) for p in rooms if p.split("/")[1] == s] for s in sc]
    sheet("rooms", per, zoom=1)
    big = [[(f"creatures_3x/{k['name']}/classic/{p}.png", p) for p in ("idle", "walk_1", "glum", "sleep")] for k in kinds]
    sheet("creatures_3x", big, zoom=1)


if __name__ == "__main__":
    sys.exit(main())
