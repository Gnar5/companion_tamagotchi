import sys
from PIL import Image, ImageDraw
names = sys.argv[2:]
cols = 4
rows = (len(names) + cols - 1) // cols
S = 300
sheet = Image.new("RGB", (cols * S, rows * (S + 16)), (24, 24, 24))
d = ImageDraw.Draw(sheet)
for i, n in enumerate(names):
    im = Image.open("out/%s.ppm" % n).resize((S, S), Image.NEAREST)
    x, y = (i % cols) * S, (i // cols) * (S + 16)
    sheet.paste(im, (x, y + 16))
    d.text((x + 4, y + 2), n, fill=(255, 255, 255))
sheet.save(sys.argv[1])
