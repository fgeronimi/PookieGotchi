"""Step 2: pixelized reference -> master.txt (palette letters, mirrored to face right).

    python3 tools/pookie/master.py pixelized.png [--facing-right] > tools/pookie/master.txt

--facing-right: the reference already faces right, don't mirror it.

Each colour goes to the nearest fur, tail-tip or outline colour of draw.py's palette.
The silhouette gets a clean 1-px outline; dark pixels inside it (eyes, nose, creases) are
left as outline and must be retouched by hand (E for the face, N for creases).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from draw import FEET_Y, PALETTE, S  # noqa: E402
from png import sprites  # noqa: E402

LETTERS = "ONnDdMmLlWwgPp"  # P, p: an open mouth
FUR = "NnDdMmLl"
dist = lambda a, b: sum((p - q) ** 2 for p, q in zip(a, b))


def letter(c):
    if sum(c) < 260:
        return "O"
    return min(LETTERS, key=lambda k: dist(c, PALETTE[k]))


w, h, rows = sprites.read_png(Path(sys.argv[1]))
assert (w, h) == (S, S), f"{w}×{h}, attendu {S}×{S}"
mirror = "--facing-right" not in sys.argv
g = [[letter(p[:3]) if p[3] >= 128 else "." for p in (reversed(r) if mirror else r)] for r in rows]

# Feet on FEET_Y, body centred.
ys = [y for y in range(S) if any(c != "." for c in g[y])]
xs = [x for x in range(S) if any(g[y][x] != "." for y in range(S))]
dy, dx = FEET_Y - ys[-1], S // 2 - (xs[0] + xs[-1] + 1) // 2
g = [[g[y - dy][x - dx] if 0 <= y - dy < S and 0 <= x - dx < S else "." for x in range(S)] for y in range(S)]

at = lambda x, y: g[y][x] if 0 <= x < S and 0 <= y < S else "."
N4 = ((1, 0), (-1, 0), (0, 1), (0, -1))
for _ in range(2):  # lone fur pixels: JPEG/AI noise
    out = [r[:] for r in g]
    for y in range(S):
        for x in range(S):
            if g[y][x] in FUR:
                n = [at(x + a, y + b) for a, b in N4]
                best = max(set(n), key=n.count)
                if n.count(best) >= 3 and best in FUR and best != g[y][x]:
                    out[y][x] = best
    g = out

# Outline: exactly the silhouette's border pixels, nothing thicker.
border = lambda x, y: g[y][x] != "." and any(at(x + a, y + b) == "." for a, b in N4)
g = [["O" if border(x, y) else ("N" if g[y][x] == "O" and any(at(x + a, y + b) == "O" and border(x + a, y + b) for a, b in N4) else g[y][x])
      for x in range(S)] for y in range(S)]
for i, r in enumerate(g):
    print(f"{i:2} " + "".join(r))
