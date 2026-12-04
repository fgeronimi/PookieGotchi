"""Ball and bone, drawn by hand: at 12-20 px, shrinking a generated picture leaves lumps.

    python3 tools/pookie/small_props.py    # writes assets/props/ball.png and bone.png

Drawn ×2 by the build like the other props ("scale" of props in the manifest).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from draw import PALETTE, ROOT  # noqa: E402
from png import write_png  # noqa: E402

COLORS = {
    "O": PALETTE["O"],
    "R": (226, 86, 92),    # ball
    "r": (246, 150, 140),  # ball highlight
    "d": (176, 58, 72),    # ball shade
    "W": (246, 232, 204),  # ball stripe
    "Y": (246, 198, 72),   # gold
    "y": (255, 238, 150),  # gold highlight
    "G": (204, 142, 44),   # gold shade
}

BALL = """
....OOOO....
..OOrrRROO..
.OrrRRRRRRO.
.OrRRRRRRRO.
ORRRRRRRRRRO
ORRRRRRRRRdO
OWWRRRRRRWWO
ORWWWWWWWWdO
.ORRRRRRRdO.
.ORRRRRRddO.
..OOddddOO..
....OOOO....
"""

BONE = """
..OO............OO..
.OyyO..........OyyO.
OyyYYO........OyYYGO
OyYYYyOOOOOOOOyYYYGO
.OYYYYyyyyyyyYYYYGO.
.OYYYYYYYYYYYYYYGGO.
OyYYYGOOOOOOOOGYYGGO
OyYYGO........OGYGGO
.OGGO..........OGGO.
..OO............OO..
"""


def image(art):
    rows = [line for line in art.strip().splitlines()]
    assert len({len(r) for r in rows}) == 1, [len(r) for r in rows]
    return [[(0, 0, 0, 0) if c == "." else (*COLORS[c], 255) for c in r] for r in rows]


def main():
    out = ROOT / "assets" / "props"
    write_png(out / "ball.png", image(BALL))
    write_png(out / "bone.png", image(BONE))


if __name__ == "__main__":
    main()
