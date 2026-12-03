"""Pookie's sprite sheets, animated from one master drawing (master.txt, 40×40, facing right).

    python3 tools/pookie/draw.py [preview.png]    # writes assets/pookie/*.png

Regions of the master (head, tail, legs) are moved per frame and face details are swapped,
so every frame is made of the same pixels and the animation does not wobble.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from png import write_png  # noqa: E402

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent

PALETTE = {
    "O": (66, 40, 30),     # outline: dark brown, black looks harsh on the light room
    "E": (20, 17, 24),     # eyes, nose, mouth
    "N": (156, 101, 70),   # deep shade
    "D": (198, 138, 82),   # shade
    "M": (222, 170, 104),  # fur
    "L": (239, 204, 138),  # light fur
    "W": (239, 236, 225),  # tail tip
    "w": (232, 212, 172),  # tail tip shade
    "g": (174, 178, 178),  # tail tip deep shade
    "P": (232, 96, 120),   # tongue
    "p": (168, 52, 76),    # tongue shade
    "R": (222, 40, 57),    # collar
    "r": (150, 24, 40),    # collar shade
    "G": (255, 211, 66),   # tag
    "B": (255, 121, 189),  # bow
    "b": (200, 64, 140),   # bow shade
}
S = 40

# Master landmarks (see master.txt).
EYE_L = [(26, 12), (27, 12), (25, 13), (26, 13), (26, 14)]
EYE_R = [(32, 12), (33, 12), (32, 13), (33, 13), (32, 14)]
MOUTH = (28, 17)  # left end of the 4-px mouth line
HEAD = lambda x, y: 18 <= x and y <= 19 and not (x <= 19 and y >= 15)
TAIL = lambda x, y: x <= 17 and y <= 17
LEG_BACK_NEAR = lambda x, y: y >= 30 and x <= 10
LEG_BACK_FAR = lambda x, y: y >= 30 and 11 <= x <= 17
LEG_FRONT_NEAR = lambda x, y: y >= 31 and 18 <= x <= 26
LEG_FRONT_FAR = lambda x, y: y >= 31 and x >= 27


def load(path):
    rows = [l[3:].ljust(S, ".") for l in Path(path).read_text().splitlines() if l.strip()]
    assert len(rows) == S, len(rows)
    return [list(r[:S]) for r in rows]


class Frame:
    def __init__(self, master):
        self.m = master
        self.px = [[None] * S for _ in range(S)]
        self.collar = [[None] * S for _ in range(S)]
        self.bow = [[None] * S for _ in range(S)]

    def put(self, x, y, c, layer=None):
        layer = layer or self.px
        if 0 <= x < S and 0 <= y < S:
            layer[y][x] = c

    def get(self, x, y):
        return self.px[y][x] if 0 <= x < S and 0 <= y < S else None

    def region(self, pred, dx=0, dy=0, recolor=None):
        if max(abs(dx), abs(dy)) <= 2 and (dx or dy):
            steps = max(abs(dx), abs(dy))
            for i in range(steps):
                self._paint(pred, dx * i // steps, dy * i // steps, recolor)
        self._paint(pred, dx, dy, recolor)

    def _paint(self, pred, dx, dy, recolor):
        for y in range(S):
            for x in range(S):
                c = self.m[y][x]
                if c != "." and pred(x, y):
                    self.put(x + dx, y + dy, recolor.get(c, c) if recolor else c)

    def edge(self):
        """Outlines edges left open by moved parts (fur touching the background)."""
        add = []
        for y in range(S):
            for x in range(S):
                if self.px[y][x] is None:
                    n = [self.get(x + dx, y + dy) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))]
                    if any(c not in (None, "O") for c in n):
                        add.append((x, y))
        for x, y in add:
            self.put(x, y, "O")


def compose(master, head=(0, 0), tail=(0, 0), legs=None, eyes="open", tongue=False, drop_legs=False,
            body_dy=0, faceless=False, collar=True):
    """legs: (back_near, back_far, front_near, front_far) as (dx, dy) each."""
    f = Frame(master)
    legs = legs or ((0, 0),) * 4
    in_head, in_tail = HEAD, TAIL
    leg_preds = (LEG_BACK_NEAR, LEG_BACK_FAR, LEG_FRONT_NEAR, LEG_FRONT_FAR)
    is_leg = lambda x, y: any(p(x, y) for p in leg_preds)
    body = lambda x, y: not in_head(x, y) and not in_tail(x, y) and not is_leg(x, y)

    hide = {"L": "M", "N": "D", "O": "O"} if faceless else None
    # Far legs behind, then body, near legs, tail and head on top.
    if not drop_legs:
        for p, (dx, dy) in ((leg_preds[1], legs[1]), (leg_preds[3], legs[3])):
            f.region(p, dx, dy + body_dy)
    f.region(body, 0, body_dy, hide)
    if not drop_legs:
        for p, (dx, dy) in ((leg_preds[0], legs[0]), (leg_preds[2], legs[2])):
            f.region(p, dx, dy + body_dy)
    hx, hy = head[0], head[1] + body_dy
    if faceless:
        f.region(in_head, hx, hy, hide)
        f.region(in_tail, 9 + tail[0], 9 + tail[1] + body_dy)
    else:
        f.region(in_tail, tail[0], tail[1] + body_dy)
        f.region(in_head, hx, hy, hide)

    if faceless:
        # Back of the head: fill everything inside the head outline with fur, rim in shade.
        for y in range(S):
            for x in range(S):
                if in_head(x, y) and master[y][x] != "." and (y > 7 or master[y][x] != "O"):
                    inside = all(master[y + dy][x + dx] != "." for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                    # Only the face features (dark pixels inside the head) go; the fur texture stays.
                    if inside and master[y][x] == "E" and f.get(x + hx, y + hy) == "E":
                        if not TAIL(x + hx - 9, y + hy - 9) or master[y + hy - 9][x + hx - 9] == ".":
                            f.put(x + hx, y + hy, "D" if y < 12 else "M")
    elif eyes != "open":
        for x, y in EYE_L + EYE_R:
            f.put(x + hx, y + hy, "M" if master[y][x] == "E" else master[y][x])
        if eyes == "closed":
            marks = [(25, 13), (26, 13), (27, 13), (32, 13), (33, 13)]
        else:  # happy: ^ ^
            marks = [(26, 12), (25, 13), (27, 13), (33, 12), (32, 13), (34, 13)]
        for x, y in marks:
            f.put(x + hx, y + hy, "E")
    if tongue and not faceless:
        mx, my = MOUTH[0] + hx, MOUTH[1] + hy
        for x, y, c in ((1, 1, "P"), (2, 1, "P"), (1, 2, "P"), (2, 2, "p"), (0, 1, "O"), (3, 1, "O"),
                        (0, 2, "O"), (3, 2, "O"), (1, 3, "O"), (2, 3, "O")):
            f.put(mx + x, my + y, c)

    if drop_legs:
        for x in range(S):
            for y in range(S):
                if y > 29 + body_dy:
                    f.px[y][x] = None
    f.edge()

    if collar and not faceless:
        for x in range(23, 35):
            f.put(x + hx, 20 + hy, "R", f.collar)
            f.put(x + hx, 21 + hy, "r", f.collar)
        for x, y in ((29, 21), (30, 21), (29, 22), (30, 22)):
            f.put(x + hx, y + hy, "G", f.collar)
    bow = ["BB.BB", "BbBbB", "BB.BB"]
    bx, by = (26, 3) if not faceless else (25, 4)
    for y, row in enumerate(bow):
        for x, c in enumerate(row):
            if c != ".":
                f.put(bx + x + hx, by + y + hy, c, f.bow)
    for y in range(S):  # outline the bow so it reads on the fur
        for x in range(S):
            if f.bow[y][x] is None and any(
                    0 <= x + dx < S and 0 <= y + dy < S and f.bow[y + dy][x + dx] in ("B", "b")
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                f.bow[y][x] = "O"
    return f


def anims(m):
    c = lambda **k: compose(m, **k)
    step_a = ((-1, -1), (1, 0), (1, -1), (-1, 0))
    step_b = ((1, 0), (-1, -1), (-1, 0), (1, -1))
    lift = ((0, 0), (0, 0), (1, -4), (1, -3))
    return {
        "idle": [c(), c(head=(0, 1), tail=(0, 1)), c(head=(0, 1), tail=(-1, 1)), c(eyes="closed")],
        "walk": [c(legs=step_a, tail=(-1, 0)), c(head=(0, 1), tail=(0, 1)),
                 c(legs=step_b, tail=(1, 0)), c(head=(0, 1), tail=(0, 1))],
        "eat": [c(head=(1, 13), eyes="closed", tail=(-1, 0)), c(head=(1, 14), eyes="closed", tail=(1, 0)),
                c(head=(1, 13), eyes="closed", tail=(-1, 0)), c(head=(1, 14), eyes="closed", tail=(1, 0))],
        "play": [c(tongue=True, legs=lift, tail=(-2, 0)), c(tongue=True, head=(0, 1), tail=(1, 0)),
                 c(tongue=True, legs=lift, tail=(-2, 0)), c(tongue=True, head=(0, 1), tail=(1, 0))],
        "happy": [c(eyes="happy", tongue=True, tail=(-2, 0)), c(eyes="happy", tongue=True),
                  c(eyes="happy", tongue=True, tail=(1, 0)), c(eyes="happy", tongue=True)],
        "sulk": [c(faceless=True, collar=False, head=(0, 1)),
                 c(faceless=True, collar=False, head=(0, 2), tail=(1, 0))],
        "sleep": [c(eyes="closed", drop_legs=True, body_dy=8, head=(0, 1)),
                  c(eyes="closed", drop_legs=True, body_dy=8, head=(0, 1), tail=(0, 1))],
        "brushed": [c(eyes="happy", tongue=True, tail=(-1, 0)), c(eyes="happy", tongue=True, head=(0, 1)),
                    c(eyes="happy", tongue=True, tail=(1, 0))],
        "reunion": [c(tongue=True, legs=lift, head=(0, -1), tail=(-2, 0)), c(tongue=True, tail=(1, 0)),
                    c(eyes="happy", tongue=True, legs=lift, head=(0, -1), tail=(-2, 0))],
    }


def rgba(c):
    return (0, 0, 0, 0) if c is None else (*PALETTE[c], 255)


def sheet(frames, layer):
    return [[rgba(getattr(f, layer)[y][x]) for f in frames for x in range(S)] for y in range(S)]


def main(preview=None):
    out = ROOT / "assets" / "pookie"
    all_anims = anims(load(HERE / "master.txt"))
    for name, frames in all_anims.items():
        write_png(out / f"{name}.png", sheet(frames, "px"))
        if name != "sulk":
            write_png(out / f"{name}.collar.png", sheet(frames, "collar"))
        write_png(out / f"{name}.bow.png", sheet(frames, "bow"))
    if preview:
        z, bg, sep = 4, (250, 240, 220, 255), (180, 180, 180, 255)
        rows = []
        for name, frames in all_anims.items():
            for acc in (False, True):
                strip = []
                for y in range(S):
                    line = []
                    for i in range(4):
                        for x in range(S):
                            c = None
                            if i < len(frames):
                                f = frames[i]
                                c = f.px[y][x]
                                if acc:
                                    if name != "sulk" and f.collar[y][x]:
                                        c = f.collar[y][x]
                                    if f.bow[y][x]:
                                        c = f.bow[y][x]
                            line += [bg if c is None else rgba(c)] * z
                        line += [sep] * 2
                    strip += [line] * z
                rows += strip + [[sep] * len(strip[0])] * 2
        write_png(Path(preview), rows)


if __name__ == "__main__":
    main(*sys.argv[1:])
