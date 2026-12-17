#!/usr/bin/env python3
# Writes the lines both programs draw: "font datum x y text". Every quoted string in the sketch (so every
# label, title, hint and handwritten line), every letter alone and beside every other in turn, a few
# names with letters the fonts lack, at positions that include the edges of the canvas.
import re, sys, random
random.seed(7)
src = open(sys.argv[1], encoding="utf-8").read()
texts = set()
for m in re.finditer(r'"((?:[^"\\\n]|\\.)*)"', src):
    t = m.group(1)
    t = re.sub(r'\\(.)', lambda k: {"n": " ", "t": " ", '"': '"', "\\": "\\"}.get(k.group(1), k.group(1)), t)
    t = re.sub(r'%[-0-9.]*[a-zA-Z]+', '12', t)          # what a format would leave behind, roughly
    if 1 <= len(t) <= 60 and all(32 <= ord(c) < 127 for c in t): texts.add(t)
texts = sorted(texts)
letters = [chr(c) for c in range(32, 127)]
for a in letters: texts.append(a)
for i, a in enumerate(letters):
    for k in (1, 7, 13, 29, 41, 53): texts.append(a + letters[(i * k + k) % 95] + a)
texts += ["jam", "Jj", "fj(j)", "/j", "_y_", "  two  spaces  ", " lead", "trail ", "WWWWWWWWWWWW", "iiiiiiiiiiii",
          "Jos\u00e9", "Zo\u00eb's Bj\u00f6rn", "\u00e9", "na\u00efve caf\u00e9", "x\x7fy", "\u732b"]
n = 0
for t in texts:
    for f in range(5):
        d = (n + f) % 4
        x, y = random.choice([(120, 120), (120, 120), (121, 97), (60, 181), (3, 5), (236, 232), (0, 0), (200, 12)])
        print(f, d, x, y, t); n += 1
