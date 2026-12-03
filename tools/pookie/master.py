"""Step 2: pixelized reference -> master.txt (palette letters, mirrored to face right).

    python3 tools/pookie/master.py pixelized.png > tools/pookie/master.txt

MAP lists the colours pixelize.py found in the reference; a new reference needs a new MAP.
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from png import sprites  # noqa: E402

MAP = {  # source colour -> palette letter
    (16, 17, 28): "O", (44, 48, 56): "O",
    (146, 93, 65): "N", (165, 109, 75): "N",
    (190, 131, 78): "D", (206, 145, 86): "D",
    (212, 160, 105): "M", (231, 180, 103): "M",
    (239, 204, 138): "L",
    (237, 240, 239): "W", (241, 231, 204): "W", (235, 215, 174): "w",
    (186, 187, 191): "g", (162, 169, 166): "g",
}
w, h, rows = sprites.read_png(Path(sys.argv[1]))
g = [["." if p[3] < 128 else MAP[p[:3]] for p in r] for r in rows]
g = [list(reversed(r)) for r in g]          # face right
g = [["."] * 40] + g[:-1]                   # feet: lowest outline on y = 38
FUR = "NDML"
for _ in range(2):  # drop lone fur pixels: JPEG/AI noise
    out = [r[:] for r in g]
    for y in range(1, 39):
        for x in range(1, 39):
            c = g[y][x]
            if c not in FUR:
                continue
            n = [g[y - 1][x], g[y + 1][x], g[y][x - 1], g[y][x + 1]]
            best = max(set(n), key=n.count)
            if n.count(best) >= 3 and best in FUR and best != c:
                out[y][x] = best
    g = out
for i, r in enumerate(g):
    print(f"{i:2} " + "".join(r))
