"""Step 1: "pixel art" image (AI or upscaled) -> real pixel grid, 40×40, at most 14 colours.

    sips -s format png ref.jpg --out ref.png   # the PNG reader only takes PNG
    python3 tools/pookie/pixelize.py ref.png out.png zoom.png <x0> <y0> <x1> <y1> <block>

<x0 y0 x1 y1>: box around the dog in the source; <block>: size of one source "pixel".
The background colour is sampled just inside the box's top-left corner.
"""
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from png import sprites, write_png  # noqa: E402

src, out, zoom = sys.argv[1:4]
x0, y0, x1, y1 = map(int, sys.argv[4:8])
block = float(sys.argv[8])
w, h, rows = sprites.read_png(Path(src))
bg = rows[y0 + 2][x0 + 2][:3]
dist = lambda a, b: sum((p - q) ** 2 for p, q in zip(a, b))

gw, gh = int((x1 - x0) / block), int((y1 - y0) / block)
grid = []
for gy in range(gh):
    line = []
    for gx in range(gw):
        # centre half of the block: avoids JPEG blur at the cell edges
        cx, cy = x0 + (gx + 0.5) * block, y0 + (gy + 0.5) * block
        r = block / 4
        samples = [rows[int(y)][int(x)][:3] for y in (cy - r, cy, cy + r) for x in (cx - r, cx, cx + r)]
        samples.sort(key=sum)
        p = samples[len(samples) // 2]
        line.append(None if dist(p, bg) < 900 else p)
    grid.append(line)

# Palette: greedy merge of close colours, keep at most 14.
colors = Counter(p for l in grid for p in l if p)
pal = []
for c, _ in colors.most_common():
    if all(dist(c, q) > 500 for q in pal):
        pal.append(c)
pal = pal[:14]
grid = [[None if p is None else min(pal, key=lambda q: dist(p, q)) for p in l] for l in grid]
print(f"grille {gw}×{gh}, {len(pal)} couleurs")

S = 40
canvas = [[(0, 0, 0, 0)] * S for _ in range(S)]
ox, oy = (S - gw) // 2, S - 2 - gh
for y, l in enumerate(grid):
    for x, p in enumerate(l):
        if p and 0 <= ox + x < S and 0 <= oy + y < S:
            canvas[oy + y][ox + x] = (*p, 255)
write_png(Path(out), canvas)
Z, bgc = 10, (250, 240, 220, 255)
write_png(Path(zoom), [[bgc if p[3] == 0 else p for p in r for _ in range(Z)] for r in canvas for _ in range(Z)])
