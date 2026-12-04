"""Pookie's sprite sheets, animated from one master drawing (master.txt, 60×60, facing right).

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
    "e": (246, 246, 240),  # eye highlight
    "N": (146, 92, 66),    # fur, darkest to lightest
    "n": (173, 111, 74),
    "D": (198, 140, 84),
    "d": (210, 152, 92),
    "M": (223, 170, 100),
    "m": (232, 184, 110),
    "L": (239, 204, 138),
    "l": (244, 216, 164),
    "k": (224, 142, 126),  # inner ear
    "W": (238, 240, 238),  # tail tip
    "w": (232, 218, 196),
    "g": (180, 184, 186),
    "P": (232, 96, 120),   # tongue
    "p": (168, 52, 76),
    "R": (222, 40, 57),    # collar
    "r": (150, 24, 40),
    "G": (255, 211, 66),   # tag
    "B": (255, 121, 189),  # bow
    "b": (200, 64, 140),
}
S = 60       # frame size, drawn ×2 by the build ("scale" in assets/manifest.json)
FEET_Y = 58  # lowest row of the paws: the game's anchor

# Master landmarks (see master.txt).
EYES = [(37, 19, 40, 22), (47, 19, 50, 22)]  # boxes: x0, y0, x1, y1
MOUTH = (42, 27)  # left end of the mouth line, under the nose
HEAD = lambda x, y: 27 <= x and y <= 29 and not (x <= 29 and y >= 23)
TAIL = lambda x, y: x <= 26 and y <= 26
TAIL_ON_BACK = (4, 5)  # back view: the tail curls on top of the back, against the head
FACE = lambda x, y: 34 <= x <= 54 and 16 <= y <= 29  # muzzle and cheeks: plain fur from the back
LEG_BACK_NEAR = lambda x, y: y >= 46 and x <= 15
LEG_BACK_FAR = lambda x, y: y >= 46 and 16 <= x <= 26
LEG_FRONT_NEAR = lambda x, y: y >= 46 and 27 <= x <= (38 if y >= 54 else 37)  # the paw splays out
LEG_FRONT_FAR = lambda x, y: y >= 46 and x >= 38 and not LEG_FRONT_NEAR(x, y)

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

    def region(self, pred, dx=0, dy=0, recolor=None, smear=True):
        self._paint(pred, dx, dy, recolor)
        if not (smear and max(abs(dx), abs(dy)) <= 2 and (dx or dy)):
            return
        # A small move opens a seam between the part and the body: fill it with the fur
        # the part had on its way, but only inside the seam, so the outer edge stays put.
        # Legs skip this: they have no seam and it would stripe them.
        steps = max(abs(dx), abs(dy))
        gap = {}
        for i in range(steps):
            ox, oy = dx * i // steps, dy * i // steps
            for y in range(S):
                for x in range(S):
                    c = self.m[y][x]
                    if c not in ".O" and pred(x, y) and self.get(x + ox, y + oy) is None:
                        gap.setdefault((x + ox, y + oy), recolor.get(c, c) if recolor else c)
        ux, uy = (dx > 0) - (dx < 0), (dy > 0) - (dy < 0)
        hit = lambda x, y, sx, sy: any(self.get(x + sx * k, y + sy * k) for k in range(1, steps + 1))
        fill = [(x, y) for (x, y) in gap if hit(x, y, ux, uy) and hit(x, y, -ux, -uy)]
        for x, y in fill:
            self.put(x, y, gap[x, y])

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


def compose(master, head=(0, 0), tail=(0, 0), legs=None, eyes="open", tongue=False, faceless=False,
            collar=True, bark=False):
    """legs: (back_near, back_far, front_near, front_far) as (dx, dy) each."""
    f = Frame(master)
    legs = legs or ((0, 0),) * 4
    in_head, in_tail = HEAD, TAIL
    leg_preds = (LEG_BACK_NEAR, LEG_BACK_FAR, LEG_FRONT_NEAR, LEG_FRONT_FAR)
    is_leg = lambda x, y: any(p(x, y) for p in leg_preds)
    body = lambda x, y: not in_head(x, y) and not in_tail(x, y) and not is_leg(x, y)

    hide = {"L": "M", "l": "m", "N": "D", "n": "d", "k": "n"} if faceless else None
    # Far legs behind, then body, near legs, tail and head on top.
    for p, (dx, dy) in ((leg_preds[1], legs[1]), (leg_preds[3], legs[3])):
        f.region(p, dx, dy, smear=False)
    f.region(body, 0, 0, hide)
    for p, (dx, dy) in ((leg_preds[0], legs[0]), (leg_preds[2], legs[2])):
        f.region(p, dx, dy, smear=False)
    hx, hy = head
    if faceless:
        f.region(in_head, hx, hy, hide)
        tx, ty = TAIL_ON_BACK
        f.region(in_tail, tx + tail[0], ty + tail[1])
    else:
        f.region(in_tail, tail[0], tail[1])
        f.region(in_head, hx, hy, hide)

    if faceless:
        # Back of the head: the face area becomes plain fur, unless the tail now covers it.
        tx, ty = TAIL_ON_BACK
        for y in range(S):
            for x in range(S):
                if in_head(x, y) and FACE(x, y) and master[y][x] not in ".O" and f.get(x + hx, y + hy) == hide.get(master[y][x], master[y][x]):
                    sy, sx = y + hy - ty, x + hx - tx
                    if not TAIL(sx, sy) or master[sy][sx] == ".":
                        f.put(x + hx, y + hy, "m" if master[y][x] in "Ll" else "M")
    elif eyes != "open":
        for x0, y0, x1, y1 in EYES:
            for y in range(y0, y1 + 1):
                for x in range(x0, x1 + 1):
                    if master[y][x] in "Ee":
                        f.put(x + hx, y + hy, "d")
            if eyes == "closed":  # a smile-shaped lid
                marks = [(x0, y0 + 1), (x0 + 1, y0 + 2), (x0 + 2, y0 + 2), (x1, y0 + 1)]
            else:  # happy: ∩
                marks = [(x0 + 1, y0), (x0 + 2, y0), (x0, y0 + 1), (x1, y0 + 1), (x0, y0 + 2), (x1, y0 + 2)]
            for x, y in marks:
                f.put(x + hx, y + hy, "E")
    if bark and not faceless:  # mouth wide open under the nose
        mx, my = MOUTH[0] + hx, MOUTH[1] + hy
        rows = ["EEEEEE", "EppppE", "EpPPpE", ".EEEE."]
        for y, row in enumerate(rows):
            for x, c in enumerate(row):
                if c != ".":
                    f.put(mx - 1 + x, my + y, c)
    if tongue and not faceless:
        mx, my = MOUTH[0] + hx, MOUTH[1] + hy
        for x, y, c in ((0, 1, "O"), (1, 1, "P"), (2, 1, "P"), (3, 1, "P"), (4, 1, "O"),
                        (0, 2, "O"), (1, 2, "P"), (2, 2, "p"), (3, 2, "P"), (4, 2, "O"),
                        (1, 3, "O"), (2, 3, "P"), (3, 3, "O"), (2, 4, "O")):
            f.put(mx + x, my + y, c)

    f.edge()

    if collar and not faceless:
        put_collar(f, 36, 53, 28, 44, hx, hy)
    put_bow(f, *((39, 6) if not faceless else (38, 7)), hx, hy)
    return f


def put_collar(f, x0, x1, y, tag_x, dx, dy):
    for x in range(x0, x1 + 1):
        f.put(x + dx, y + dy, "R", f.collar)
        f.put(x + dx, y + 1 + dy, "r", f.collar)
    for x, ty in ((tag_x, 1), (tag_x + 1, 1), (tag_x, 2), (tag_x + 1, 2), (tag_x, 3), (tag_x + 1, 3)):
        f.put(x + dx, y + ty + dy, "G", f.collar)


def put_bow(f, bx, by, dx, dy):
    bow = ["BB...BB", "BbB.BbB", "BbbBbbB", "BbB.BbB", "BB...BB"]
    for y, row in enumerate(bow):
        for x, c in enumerate(row):
            if c != ".":
                f.put(bx + x + dx, by + y + dy, c, f.bow)
    for y in range(S):  # outline the bow so it reads on the fur
        for x in range(S):
            if f.bow[y][x] is None and any(
                    0 <= x + ox < S and 0 <= y + oy < S and f.bow[y + oy][x + ox] in ("B", "b")
                    for ox, oy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                f.bow[y][x] = "O"


# Tired model (tired.txt, from another reference): ears flat, head hanging, eyes shut.
TIRED_HEAD = lambda x, y: x >= 33 and y <= 46
TIRED_TAIL = lambda x, y: x <= 24 and y <= 30


def tired(m, head=0, tail=0):
    """A slow sigh: the head sinks a little, the tail droops."""
    f = Frame(m)
    f.region(lambda x, y: not TIRED_HEAD(x, y) and not TIRED_TAIL(x, y))
    f.region(TIRED_TAIL, 0, tail)
    f.region(TIRED_HEAD, 0, head)
    f.edge()
    put_collar(f, 31, 41, 46, 37, 0, head)
    put_bow(f, 37, 20, 0, head)
    return f


# Other poses, each its own model from a reference (pixelize.py + master.py): these
# shapes can't be had by moving parts of the master.
def pose(m, lift=None, collar=None, bow=None):
    """lift: (pred, dy) moves part of the pose; collar: (x0, x1, y, tag_x); bow: (x, y)."""
    f = Frame(m)
    pred, dy = lift or ((lambda x, y: False), 0)
    f.region(lambda x, y: not pred(x, y))
    f.region(pred, 0, dy)
    f.edge()
    if collar:
        put_collar(f, *collar, 0, 0)
    if bow:
        put_bow(f, *bow, 0, 0)
    return f


def sleep(m):
    """Curled up, no collar to see; the back rises with each breath."""
    back = lambda x, y: y <= 44
    return [pose(m, bow=(40, 29)), pose(m, lift=(back, -1), bow=(40, 28))]


def yawn(m, y):
    """Closes his eyes and stretches his neck, yawns wide, back to standing."""
    c = lambda **k: compose(m, **k)
    wide = pose(y, collar=(37, 53, 36, 45), bow=(42, 9))
    return [c(eyes="closed", head=(0, -1)), wide, wide, c(eyes="closed")]


def anims(m):
    c = lambda **k: compose(m, **k)
    step_a = ((-2, -1), (1, 0), (2, -2), (-1, 0))
    step_b = ((1, 0), (-2, -1), (-1, 0), (2, -2))
    lift = ((0, 0), (0, 0), (1, -6), (1, -5))
    brace = ((0, 0), (0, 0), (1, 0), (2, 0))  # front paws planted forward
    return {
        "idle": [c(), c(head=(0, 1), tail=(0, 1)), c(head=(0, 1), tail=(-1, 1)), c(eyes="closed")],
        "walk": [c(legs=step_a, tail=(-1, 0)), c(head=(0, 1), tail=(0, 1)),
                 c(legs=step_b, tail=(2, 0)), c(head=(0, 1), tail=(0, 1))],
        "eat": [c(head=(2, 19), eyes="closed", tail=(-1, 0)), c(head=(2, 20), eyes="closed", tail=(2, 0)),
                c(head=(2, 19), eyes="closed", tail=(-1, 0)), c(head=(2, 20), eyes="closed", tail=(2, 0))],
        "play": [c(tongue=True, legs=lift, tail=(-3, 0)), c(tongue=True, head=(0, 1), tail=(2, 0)),
                 c(tongue=True, legs=lift, tail=(-3, 0)), c(tongue=True, head=(0, 1), tail=(2, 0))],
        "happy": [c(eyes="happy", tongue=True, tail=(-3, 0)), c(eyes="happy", tongue=True),
                  c(eyes="happy", tongue=True, tail=(2, 0)), c(eyes="happy", tongue=True)],
        "sulk": [c(faceless=True, collar=False, head=(0, 1)),
                 c(faceless=True, collar=False, head=(0, 2), tail=(2, 0))],
        "brushed": [c(eyes="happy", tongue=True, tail=(-1, 0)), c(eyes="happy", tongue=True, head=(0, 1)),
                    c(eyes="happy", tongue=True, tail=(2, 0))],
        "bark": [c(head=(0, -1), tail=(-1, 0)), c(head=(1, -2), bark=True, tail=(-2, 0), legs=brace),
                 c(head=(0, -1), tail=(1, 0)), c(head=(1, -2), bark=True, tail=(2, 0), legs=brace)],
        "reunion": [c(tongue=True, legs=lift, head=(0, -1), tail=(-3, 0)), c(tongue=True, tail=(2, 0)),
                    c(eyes="happy", tongue=True, legs=lift, head=(0, -1), tail=(-3, 0))],
    }


def rgba(c):
    return (0, 0, 0, 0) if c is None else (*PALETTE[c], 255)


def sheet(frames, layer):
    return [[rgba(getattr(f, layer)[y][x]) for f in frames for x in range(S)] for y in range(S)]


def main(preview=None):
    out = ROOT / "assets" / "pookie"
    all_anims = anims(load(HERE / "master.txt"))
    t = load(HERE / "tired.txt")
    all_anims["tired"] = [tired(t), tired(t, head=1), tired(t, head=1, tail=1), tired(t, tail=1)]
    all_anims["sleep"] = sleep(load(HERE / "sleep.txt"))
    all_anims["yawn"] = yawn(load(HERE / "master.txt"), load(HERE / "yawn.txt"))
    for name, frames in all_anims.items():
        write_png(out / f"{name}.png", sheet(frames, "px"))
        collar = out / f"{name}.collar.png"
        if any(c for f in frames for row in f.collar for c in row):
            write_png(collar, sheet(frames, "collar"))
        else:  # no collar to see in that pose: no layer, the game draws nothing
            collar.unlink(missing_ok=True)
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
