"""The room (day or night) from a generated picture, in the game's frame, at half size.

    python3 tools/pookie/room.py room-day.png assets/backgrounds/day.png
    python3 tools/pookie/room.py room-night.png assets/backgrounds/night.png

Made for the two 848×1264 pictures of the same room (window, frame, hanging plant, wooden
floor, a dog in the middle). The coordinates below are theirs: a new picture needs new ones.
- the dog is painted over with the same rows a little to the left (flat wall, horizontal planks);
- a band of empty wall goes, so the portrait picture fits the near-square background
  without cutting the window;
- the baseboard lands a bit above the game's floor line, so Pookie stands on the planks.
Output: 120×124, drawn ×2 by the build ("scale" of backgrounds in the manifest).
"""
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from png import sprites, write_png  # noqa: E402

OUT_W, OUT_H = 120, 124
DOG = (315, 720, 565, 1005)   # x0, y0, x1, y1 of the dog and its shadow
PATCH_DX = -300               # where the replacement is taken from
CUT = (470, 733)              # rows of empty wall removed
BASEBOARD = 885               # top of the baseboard in the picture
BASEBOARD_OUT = 88            # ...and in the output: the game's floor line is at 99
dist = lambda a, b: sum((p - q) ** 2 for p, q in zip(a, b))


def main(src, out):
    w, _, rows = sprites.read_png(Path(src))
    rows = [[p[:3] for p in r] for r in rows]
    x0, y0, x1, y1 = DOG
    for y in range(y0, y1):
        rows[y][x0:x1] = rows[y][x0 + PATCH_DX:x1 + PATCH_DX]
    rows = rows[:CUT[0]] + rows[CUT[1]:]
    baseboard = BASEBOARD - (CUT[1] - CUT[0])

    block = w / OUT_W
    top = baseboard - BASEBOARD_OUT * block
    assert top >= 0 and top + OUT_H * block <= len(rows), "recadrage hors de l'image"
    grid = []
    for gy in range(OUT_H):
        line = []
        for gx in range(OUT_W):
            cx, cy, r = (gx + 0.5) * block, top + (gy + 0.5) * block, block / 4
            samples = sorted((rows[int(y)][int(x)] for y in (cy - r, cy, cy + r) for x in (cx - r, cx, cx + r)),
                             key=sum)
            line.append(samples[len(samples) // 2])
        grid.append(line)

    # 24 to 32 colours: past that the screen's RGB565 bands and the RLE gives up. Close
    # shades (the wall's gradient) merge first, so rare colours like the leaves keep a slot;
    # a dark picture has closer colours, hence a merge distance that shrinks until it fits.
    counts = Counter(p for line in grid for p in line).most_common()
    merge = 700
    while True:
        pal = []
        for c, _ in counts:
            if all(dist(c, q) > merge for q in pal):
                pal.append(c)
        if len(pal) >= 24 or merge < 50:
            break
        merge = merge * 2 // 3
    pal = pal[:32]
    write_png(Path(out), [[(*min(pal, key=lambda q: dist(p, q)), 255) for p in line] for line in grid])
    print(f"{Path(out).name} : {OUT_W}×{OUT_H}, {len(pal)} couleurs")


if __name__ == "__main__":
    main(*sys.argv[1:])
