"""An object cut out of a generated sheet, shrunk to its in-game size, in Pookie's style.

    sips -s format png sheet.jpg --out sheet.png   # the PNG reader only takes PNG
    python3 tools/pookie/prop.py sheet.png assets/props/bowl.png <x0> <y0> <x1> <y1> <width>

<x0 y0 x1 y1>: box around the object, its top-left corner on the background;
<width>: width in pixels of the PNG, drawn ×2 by the build ("scale" of props in the manifest).
The silhouette gets Pookie's 1-px dark brown outline; a zoomed preview is written next to
the output as <name>.zoom.png, to look at and delete.
"""
import sys
from collections import Counter
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from draw import PALETTE  # noqa: E402
from png import sprites, write_png  # noqa: E402

OUTLINE = (*PALETTE["O"], 255)
CLEAR = (0, 0, 0, 0)
dist = lambda a, b: sum((p - q) ** 2 for p, q in zip(a, b))


def cut(rows, x0, y0, x1, y1, width):
    block = (x1 - x0) / width
    height = round((y1 - y0) / block)
    bg = rows[y0 + 2][x0 + 2][:3]
    grid = []
    for gy in range(height):
        line = []
        for gx in range(width):
            # Median of the block's centre: JPEG and AI blur live at the cell edges.
            cx, cy, r = x0 + (gx + 0.5) * block, y0 + (gy + 0.5) * block, block / 4
            samples = sorted((rows[int(y)][int(x)][:3] for y in (cy - r, cy, cy + r) for x in (cx - r, cx, cx + r)),
                             key=sum)
            p = samples[len(samples) // 2]
            line.append(None if dist(p, bg) < 900 else p)
        grid.append(line)
    return grid


def quantize(grid, most=12):
    colors = Counter(p for line in grid for p in line if p)
    pal = []
    for c, _ in colors.most_common():
        if all(dist(c, q) > 300 for q in pal):
            pal.append(c)
    pal = pal[:most]
    return [[p and min(pal, key=lambda q: dist(p, q)) for p in line] for line in grid]


def outline(grid):
    """The silhouette's border becomes Pookie's outline, one pixel thick: the sheet's own
    outline, blurred by the shrink, would otherwise leave a second dark ring inside."""
    h, w = len(grid), len(grid[0])
    at = lambda x, y: grid[y][x] if 0 <= x < w and 0 <= y < h else None
    n4 = ((1, 0), (-1, 0), (0, 1), (0, -1))
    border = {(x, y) for y in range(h) for x in range(w) if grid[y][x] and any(at(x + a, y + b) is None for a, b in n4)}
    dark = lambda p: p and sum(p) < 260
    out = [[(*p, 255) if p else CLEAR for p in line] for line in grid]
    for y in range(h):
        for x in range(w):
            if (x, y) in border:
                out[y][x] = OUTLINE
            elif dark(grid[y][x]) and any((x + a, y + b) in border for a, b in n4):
                fill = [at(x + a, y + b) for a, b in n4 if at(x + a, y + b) and not dark(at(x + a, y + b))
                        and (x + a, y + b) not in border]
                if fill:
                    out[y][x] = (*max(set(fill), key=fill.count), 255)
    return out


def trim(px):
    ys = [y for y, line in enumerate(px) if any(p[3] for p in line)]
    xs = [x for x in range(len(px[0])) if any(line[x][3] for line in px)]
    return [line[xs[0]:xs[-1] + 1] for line in px[ys[0]:ys[-1] + 1]]


def main(src, out, x0, y0, x1, y1, width):
    _, _, rows = sprites.read_png(Path(src))
    px = trim(outline(quantize(cut(rows, int(x0), int(y0), int(x1), int(y1), int(width)))))
    out = Path(out)
    write_png(out, px)
    z, bg = 10, (250, 240, 220, 255)
    write_png(out.with_suffix(".zoom.png"), [[p if p[3] else bg for p in line for _ in range(z)]
                                             for line in px for _ in range(z)])
    print(f"{out.name} : {len(px[0])}×{len(px)}, affiché {2 * len(px[0])}×{2 * len(px)}")


if __name__ == "__main__":
    main(*sys.argv[1:])
