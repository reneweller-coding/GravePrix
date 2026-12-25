"""Writes the last twenty props that were still built from plain boxes into data/models/*.txt, each in its old place:
the scrap pile, both cranes, the engine on its pallet, the hedge one drives through, the freight on the apron, the
petrol pump, the underground's furniture, the newsstand, the bus stop, the ticket booth and the grandstand.

    python tools/props_details.py [NAME ...]      (all of them without a name; seconds, no Blender)

Every model is a function that adds parts to an M. A group (`with m.at( x, y, z, rot, pitch, roll )`) moves and turns
whatever is built inside it; the angles are written the way the Forge applies them (roll, then pitch, then rot).
"""
import math
import os
import random
import re
import sys
from contextlib import contextmanager

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODELS = os.path.join(ROOT, "data", "models")
D = math.pi / 180


def mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)] for i in range(3)]


def app(a, v):
    return [sum(a[i][k] * v[k] for k in range(3)) for i in range(3)]


def turn(rot=0.0, pitch=0.0, roll=0.0):
    """@return the Forge's turning (Xf::turn) as a matrix"""
    ca, sa = math.cos(-rot * D), math.sin(-rot * D)
    cb, sb = math.cos(pitch * D), math.sin(pitch * D)
    cc, sc = math.cos(roll * D), math.sin(roll * D)
    return mul([[ca, 0, sa], [0, 1, 0], [-sa, 0, ca]], mul([[1, 0, 0], [0, cb, -sb], [0, sb, cb]], [[cc, -sc, 0], [sc, cc, 0], [0, 0, 1]]))


def angles(r):
    """@return (rot, pitch, roll) in degrees of a turning"""
    b = math.asin(max(-1.0, min(1.0, -r[1][2])))
    if abs(math.cos(b)) > 1e-4:
        return -math.atan2(r[0][2], r[2][2]) / D, b / D, math.atan2(r[1][0], r[1][1]) / D
    return -math.atan2(-r[2][0], r[0][0]) / D, b / D, 0.0


def num(v):
    return "%.4g" % (0.0 if abs(v) < 5e-5 else v)


def tint(c, k):
    """@return a colour, lighter or darker"""
    return "#%02x%02x%02x" % tuple(max(0, min(255, int(round(int(c[i:i + 2], 16) * k)))) for i in (1, 3, 5))


def rect(w, d, x=0.0, z=0.0):
    return [(x - w / 2, z - d / 2), (x + w / 2, z - d / 2), (x + w / 2, z + d / 2), (x - w / 2, z + d / 2)]


# Letters on a grid 4 wide and 6 high, as strokes.
FONT = {
    "A": [[(0, 0), (0, 4), (2, 6), (4, 4), (4, 0)], [(0, 2.4), (4, 2.4)]],
    "B": [[(0, 0), (0, 6), (3, 6), (4, 5), (3, 3.2), (0, 3.2)], [(3, 3.2), (4, 1.8), (3, 0), (0, 0)]],
    "C": [[(4, 5), (3, 6), (1, 6), (0, 5), (0, 1), (1, 0), (3, 0), (4, 1)]],
    "D": [[(0, 0), (0, 6), (2.6, 6), (4, 4.5), (4, 1.5), (2.6, 0), (0, 0)]],
    "E": [[(4, 6), (0, 6), (0, 0), (4, 0)], [(0, 3), (3, 3)]],
    "G": [[(4, 5), (3, 6), (1, 6), (0, 5), (0, 1), (1, 0), (3, 0), (4, 1), (4, 3), (2.4, 3)]],
    "I": [[(0, 0), (0, 6)]],
    "K": [[(0, 0), (0, 6)], [(4, 6), (0, 2.6)], [(1.4, 3.8), (4, 0)]],
    "L": [[(0, 6), (0, 0), (4, 0)]],
    "N": [[(0, 0), (0, 6), (4, 0), (4, 6)]],
    "O": [[(1, 0), (0, 1), (0, 5), (1, 6), (3, 6), (4, 5), (4, 1), (3, 0), (1, 0)]],
    "P": [[(0, 0), (0, 6), (3, 6), (4, 5), (4, 4), (3, 3), (0, 3)]],
    "R": [[(0, 0), (0, 6), (3, 6), (4, 5), (4, 4), (3, 3), (0, 3)], [(2, 3), (4, 0)]],
    "S": [[(4, 5), (3, 6), (1, 6), (0, 5), (0, 4), (1, 3), (3, 3), (4, 2), (4, 1), (3, 0), (1, 0), (0, 1)]],
    "T": [[(0, 6), (4, 6)], [(2, 6), (2, 0)]],
    "U": [[(0, 6), (0, 1), (1, 0), (3, 0), (4, 1), (4, 6)]],
    "V": [[(0, 6), (2, 0), (4, 6)]],
    "W": [[(0, 6), (1, 0), (2, 4), (3, 0), (4, 6)]],
    "X": [[(0, 0), (4, 6)], [(0, 6), (4, 0)]],
}


class M:
    def __init__(self, name, file, note, head=""):
        self.name, self.file, self.note, self.head = name, file, note, head
        self.lines = []
        self.m, self.o = turn(), [0.0, 0.0, 0.0]

    @contextmanager
    def at(self, x=0.0, y=0.0, z=0.0, rot=0.0, pitch=0.0, roll=0.0):
        m, o = self.m, self.o
        self.o = [o[i] + v for i, v in enumerate(app(m, (x, y, z)))]
        self.m = mul(m, turn(rot, pitch, roll))
        yield self
        self.m, self.o = m, o

    def part(self, kind, x=0.0, y=0.0, z=0.0, rot=0.0, pitch=0.0, roll=0.0, note="", **k):
        p = [self.o[i] + v for i, v in enumerate(app(self.m, (x, y, z)))]
        a = angles(mul(self.m, turn(rot, pitch, roll)))
        out = ["  part " + kind]
        for key, v in k.items():
            if v is None:
                continue
            if key in ("pts", "prof"):
                v = '"' + ";".join(",".join(num(q) for q in t) for t in v) + '"'
            elif not isinstance(v, str):
                v = num(v)
            out.append("%s=%s" % (key.rstrip("_"), v))
        for key, v in zip(("x", "y", "z", "rot", "pitch", "roll"), p + list(a)):
            if num(v) not in ("0", "-0"):
                out.append("%s=%s" % (key, num(v)))
        self.lines.append(" ".join(out) + ("   # " + note if note else ""))

    # --- the usual pieces ---

    def box(self, w, h, d, x=0.0, y=0.0, z=0.0, color="#808080", **k):
        self.part("box", x, y, z, w=w, h=h, d=d, color=color, **k)

    def slab(self, w, h, d, x=0.0, y=0.0, z=0.0, color="#808080", **k):
        """A plain box without worked edges (twelve triangles)."""
        self.part("box", x, y, z, w=w, h=h, d=d, round=0, color=color, **k)

    def block(self, w, h, d, x=0.0, y=0.0, z=0.0, corner=0.05, edge=0.02, color="#808080", **k):
        """A cabinet standing on y: round corners, a worked edge on top."""
        self.part("loft", x, y, z, pts=rect(w, d), prof=[(0, 0), (0, h - edge), (-edge * 0.4, h - edge * 0.4), (-edge, h)], corner=corner, color=color, **k)

    def front(self, pts, z0, z1, x=0.0, y=0.0, edge=0.0, **k):
        """An outline (x, y) seen from the road, from z0 (nearer the road) back to z1."""
        lev = [(-edge, -z1), (0, -z1 + edge), (0, -z0 - edge), (-edge, -z0)] if edge > 0 else [(0, -z1), (0, -z0)]
        self.part("loft", x, y, 0, pitch=-90, pts=pts, prof=lev, **k)

    def side(self, pts, x0, x1, y=0.0, z=0.0, edge=0.0, **k):
        """An outline (z, y) seen from the side, from x0 to x1."""
        lev = [(-edge, x0), (0, x0 + edge), (0, x1 - edge), (-edge, x1)] if edge > 0 else [(0, x0), (0, x1)]
        self.part("loft", 0, y, z, rot=90, pitch=-90, pts=pts, prof=lev, **k)

    def tube(self, pts, r, color, n=1, seg=None, r2=None, **k):
        self.part("tube", pts=pts, r=r, r2=r2, n=n, seg=seg, color=color, **k)

    def text(self, s, x, y, z, h, color, face="front", bold=0.075, emit=None):
        """Letters of strokes round (x, y, z): face front (-z), back (+z), left (-x), right (+x) or top (read from the road)."""
        u = h / 6.0
        wide = sum((0 if c == "I" else 4 if c != " " else 2) + 1.7 for c in s) - 1.7
        at = -wide * u / 2
        for c in s:
            for line in FONT.get(c, []):
                pts = []
                for a, b in line:
                    q, v = at + a * u, b * u - h / 2
                    pts.append({"front": (x - q, y + v, z), "back": (x + q, y + v, z), "left": (x, y + v, z + q),
                                "right": (x, y + v, z - q), "top": (x - q, y, z + v)}[face])
                self.tube(pts, h * bold, color, seg=4, round=0, emit=emit)
            at += ((0 if c == "I" else 4 if c != " " else 2) + 1.7) * u

    def pallet(self, w, d, r, boards=13):
        for i in range(boards):
            self.slab(w / boards * 0.72, 0.022, d, x=-w / 2 + (i + 0.5) * w / boards, y=0.133, color=tint("#6a5a44", r.uniform(0.86, 1.12)))
        for z in (-d / 2 + 0.05, 0, d / 2 - 0.05):
            self.slab(w, 0.022, 0.1, y=0.111, z=z, color="#554836")
            self.slab(w, 0.022, 0.1, y=0.011, z=z, color="#4a3f30")
            for x in (-w / 2 + 0.065, 0, w / 2 - 0.065):
                self.slab(0.13, 0.078, 0.1, x=x, y=0.061, z=z, color="#42382a")

    def write(self):
        path = os.path.join(MODELS, self.file)
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        nl = "\r\n" if "\r\n" in text else "\n"
        block = nl.join(["# " + n for n in self.note.split("\n")] + ["model " + self.name + (" " + self.head if self.head else "")] + self.lines) + nl
        # The old one goes with the comment above it.
        pat = re.compile(r"(?:^#[^\r\n]*\r?\n)*^model " + re.escape(self.name) + r"(?: [^\r\n]*)?\r?\n(?:[ \t]+[^\r\n]*\r?\n)+", re.M)
        text, n = pat.subn(lambda _: block, text)
        if n != 1:
            raise SystemExit("%s: found %d times in %s" % (self.name, n, self.file))
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        print("%-16s %4d parts  %s" % (self.name, len(self.lines), self.file))


# --- the scrapyard -----------------------------------------------------------------------------------------------------

def scrap_pile():
    m = M("scrap_pile", "props_junkyard.txt", "a heap of junk ~9 m across: rusty cars flung on a mound of dirt and swarf, tyres, doors, a fridge, a bathtub,\n"
          "a washing machine, drums")
    r = random.Random(11)
    m.part("rock", rx=3.75, ry=0.85, rz=3.6, rough=0.42, cuts=0, freq=3.6, split=3, seed=21, color="#3a3029", col2="#4a3c30")
    m.part("rock", 0.4, 0.3, 0.2, rx=2.9, ry=1.1, rz=2.75, rough=0.4, cuts=0, freq=3.2, split=3, seed=22, color="#443a31", col2="#57402e")
    for k in range(64):   # sheet, bars, bits of bodywork, thicker towards the foot
        a, q = r.uniform(0, 6.28), 4.25 * r.uniform(0.35, 1.0) ** 0.7
        h = 0.08 + 1.15 * max(0.0, 1 - (q / 4.0) ** 1.6)
        c = r.choice(("#7a4a2c", "#6a4028", "#8a5a38", "#5c5e60", "#7c8084", "#4a4a4c", "#7a2a20", "#33506a", "#8a8668"))
        w = r.uniform(0.25, 0.85)
        if k % 3 == 0:
            m.slab(w * 1.7, 0.05, 0.06, x=math.cos(a) * q, y=h, z=math.sin(a) * q, rot=r.uniform(0, 180), roll=r.uniform(-30, 30), color=c)
        else:
            m.slab(w, 0.02, w * r.uniform(0.4, 0.9), x=math.cos(a) * q, y=h, z=math.sin(a) * q, rot=r.uniform(0, 180), roll=r.uniform(-28, 28), pitch=r.uniform(-28, 28), color=c)
    m.part("shell", -1.7, 0.95, 0.4, rot=30, roll=9, pitch=11, of="shell_flat", color="#8a7a5a", sy=0.92, dent=0.09, rust=0.42, glass=0, lights=0, seed=3)
    m.part("shell", 1.9, 1.05, -1.7, rot=-58, roll=-28, pitch=-8, of="shell_hatch", color="#3f5f74", dent=0.08, rust=0.4, glass=0, lights=0, seed=8)
    m.part("shell", 0.5, 1.15, 1.9, rot=100, roll=6, pitch=-10, of="shell_flat", color="#7a2e22", sy=0.55, dent=0.1, rust=0.45, glass=0, lights=0, seed=14)
    m.part("shell", -2.5, 0.62, -2.2, rot=160, roll=38, pitch=5, of="shell_flat", color="#4c6440", sy=0.8, dent=0.1, rust=0.5, glass=0, lights=0, seed=19)
    for x, y, z, roll, rot in ((1.2, 1.12, 3.2, 72, 157), (3.2, 0.75, 1.9, 12, 152), (4.0, 0.42, -0.4, 74, 166), (0.2, 1.35, -0.7, 38, 36), (-3.9, 0.35, 0.3, 16, 20),
                               (0.6, 0.62, -3.2, 28, 127), (-1.4, 0.72, 3.0, 62, 60)):
        m.part("tyre", x, y, z, roll=roll, rot=rot, r=0.35, w=0.22, seg=16, wear=0.6, color=r.choice(("#222224", "#2a2a2a", "#1c1c1e")))
    # a fridge, its door open
    with m.at(0.95, 1.25, 0.1, rot=24, roll=18, pitch=-14):
        m.block(0.72, 1.5, 0.66, corner=0.06, edge=0.03, color="#d8d4c8", mat="paint")
        m.slab(0.6, 1.0, 0.02, y=0.6, z=-0.335, color="#8a9290")
        for y in (0.35, 0.62, 0.9):
            m.slab(0.56, 0.015, 0.03, y=y, z=-0.35, color="#c8ccc8")
        with m.at(-0.36, 0.06, -0.36, rot=68):
            m.block(0.7, 1.05, 0.07, x=0.35, corner=0.03, color="#e2dece", mat="paint")
            m.tube([(0.62, 0.35, -0.05), (0.62, 0.38, -0.09), (0.62, 0.66, -0.09), (0.62, 0.69, -0.05)], 0.012, "#b0b4b4", seg=5)
        m.part("bag", 0.12, 1.1, -0.335, w=0.3, h=0.4, d=0.012, full=0.4, seg=8, creases=0.5, color="#8a4a28")
    # a bathtub on its feet, brown water in it
    with m.at(-0.3, 0.95, -1.9, rot=40, roll=-9, pitch=-10):
        egg = [(math.cos(a * D) * 0.8 * (1.0 if math.cos(a * D) < 0 else 0.92), math.sin(a * D) * 0.38) for a in range(0, 360, 30)]
        m.part("loft", pts=egg, prof=[(-0.2, 0), (-0.06, 0.1), (0.0, 0.5), (0.05, 0.53), (0.05, 0.56), (-0.02, 0.56), (-0.06, 0.44)], crease=60, color="#e6e2d6", mat="paint")
        m.part("loft", pts=egg, prof=[(-0.07, 0.4), (-0.07, 0.45)], color="#4a4030", mat="glass")
        m.tube([(-0.72, 0.5, 0), (-0.72, 0.72, 0), (-0.6, 0.74, 0)], 0.022, "#b8bcc0", n=2, seg=6, mat="metal")
    # a washing machine
    with m.at(2.9, 0.8, 0.75, rot=-30, roll=-12, pitch=18):
        m.block(0.6, 0.84, 0.58, corner=0.03, color="#cfd2ce", mat="paint")
        m.part("ring", 0, 0.42, -0.3, pitch=90, r=0.17, thick=0.025, seg=14, color="#8a8e90", mat="metal")
        m.part("disc", 0, 0.42, -0.295, pitch=90, r=0.15, h=0.02, seg=14, color="#20262a", mat="glass")
        m.slab(0.56, 0.1, 0.01, y=0.76, z=-0.293, color="#7a8288")
    # drums
    for x, y, z, rot, pitch, roll, c in ((3.75, 0.02, -1.3, 0, 0, 0, "#2f5484"), (3.5, 0.02, -0.62, 40, 4, 3, "#8a2f20"), (-3.7, 0.33, 1.5, 30, 0, 84, "#6e6e3e")):
        m.part("lathe", x, y, z, rot=rot, pitch=pitch, roll=roll, color=c, mat="paint",
               pts=[(0, 0), (0.29, 0), (0.29, 0.28), (0.306, 0.3), (0.29, 0.32), (0.29, 0.58), (0.306, 0.6), (0.29, 0.62), (0.29, 0.86), (0.3, 0.88), (0.28, 0.88), (0.27, 0.84), (0, 0.84)])
    # loose doors, sheets, an exhaust pipe, a bumper, hubcaps
    door = [(-0.55, -0.42), (0.5, -0.42), (0.56, 0.1), (0.3, 0.46), (-0.5, 0.46), (-0.58, 0.1)]
    for x, y, z, rot, roll, pitch, c in ((3.6, 0.52, 0.35, 21, -8, -14, "#8a5a30"), (-1.0, 0.98, -0.6, 144, -24, -8, "#a8a294"), (-3.2, 0.55, 2.2, 200, 14, 8, "#2f5a66")):
        with m.at(x, y, z, rot=rot, roll=roll, pitch=pitch):
            m.part("loft", pts=door, prof=[(-0.02, -0.03), (0, 0), (-0.03, 0.03)], corner=0.08, color=c, mat="paint")
            m.part("loft", pts=[(-0.42, 0.12), (0.46, 0.12), (0.26, 0.4), (-0.42, 0.4)], prof=[(0, 0.03), (0, 0.036)], corner=0.05, color="#191c20")
            m.slab(0.16, 0.02, 0.03, x=-0.36, y=0.04, z=-0.02, color="#b8bcc0")
    for x, y, z, rot, pitch in ((-0.2, 1.0, 3.1, 14, 12), (2.6, 1.0, -0.3, 70, -20), (-3.2, 0.62, -0.6, 115, 14)):
        m.part("loft", x, y, z, rot=rot, pitch=pitch, pts=[(-0.7, -0.4), (0.62, -0.45), (0.74, 0.3), (0.1, 0.44), (-0.66, 0.36)], prof=[(0, 0), (0, 0.015)], color=r.choice(("#7a4a2a", "#6a5040", "#707472")))
    m.tube([(-1.2, 0.95, 3.4), (-0.2, 1.1, 3.3), (0.4, 1.0, 3.5), (1.4, 0.75, 3.6)], 0.035, "#6a4632", n=3, seg=6)
    m.part("lathe", 0.1, 1.08, 3.4, roll=90, rot=8, pts=[(0, -0.32), (0.1, -0.3), (0.12, -0.26), (0.12, 0.26), (0.1, 0.3), (0, 0.32)], sx=0.7, seg=10, color="#7a5238")
    m.tube([(2.2, 0.62, -3.6), (2.6, 0.66, -3.5), (3.5, 0.5, -2.9), (3.7, 0.46, -2.6)], 0.06, "#b4b8bc", n=2, seg=6, mat="metal")
    for x, y, z, p in ((-0.9, 1.5, 0.9, 40), (3.0, 0.72, 2.6, 14)):
        m.part("lathe", x, y, z, pitch=p, pts=[(0, 0.03), (0.06, 0.028), (0.1, 0.012), (0.2, 0.02), (0.22, 0)], seg=14, color="#c0c4c8", mat="metal")
    for i in range(9):
        a, q = r.uniform(0, 6.28), r.uniform(3.4, 4.4)
        m.part("rock", math.cos(a) * q, 0.12, math.sin(a) * q, r=r.uniform(0.1, 0.24), cuts=4, split=1, seed=30 + i, color=r.choice(("#5a4a3c", "#6a5040", "#4a4a48")))
    return m


def crane(name, file, note, car):
    m = M(name, file, note)
    YEL, DARK = "#dc9e1e", "#2a2a28"
    for s in (-1, 1):   # the tracks: a frame, rollers, shoes all round
        x = 1.65 * s
        m.side([(2.5, 0.55), (2.65, 0.2), (3.05, 0.02), (7.95, 0.02), (8.35, 0.2), (8.5, 0.55), (8.35, 0.9), (7.95, 1.08), (3.05, 1.08), (2.65, 0.9)], x - 0.42, x + 0.42, color="#1f1e1b", crease=50)
        m.side([(3.0, 0.42), (8.0, 0.42), (8.0, 0.72), (3.0, 0.72)], x - 0.47, x + 0.47, corner=0.1, color="#8a6418")
        for z in (3.05, 7.95):
            m.part("disc", x, 0.55, z, roll=90, r=0.4, h=0.96, seg=14, color="#3a3934")
            m.part("disc", x, 0.55, z, roll=90, r=0.14, h=1.02, seg=8, color="#6a6860")
        for k in range(5):
            m.part("disc", x, 0.28, 3.9 + k * 0.8, roll=90, r=0.17, h=0.98, seg=8, color="#45443e")
        for k in range(17):
            m.slab(1.0, 0.05, 0.2, x=x, y=1.1, z=3.05 + k * 4.9 / 16, color="#35332d")
        for z, y, p in ((2.62, 0.92, -52), (2.47, 0.55, -90), (2.62, 0.18, -128), (8.38, 0.92, 52), (8.53, 0.55, 90), (8.38, 0.18, 128)):
            m.slab(1.0, 0.05, 0.22, x=x, y=y, z=z, pitch=p, color="#35332d")
    m.box(2.5, 0.42, 3.2, y=0.78, z=5.5, color="#4a4840")
    m.part("lathe", 0, 0.98, 5.5, pts=[(1.25, 0), (1.25, 0.1), (1.1, 0.14), (1.1, 0.24), (1.2, 0.28), (1.2, 0.34)], seg=24, color="#3a3934")
    # the house: machinery behind, louvres, seams, a rail on the roof, the counterweight with its stripes
    m.block(3.3, 1.55, 4.3, y=1.3, z=6.1, corner=0.12, edge=0.07, color=YEL, mat="paint")
    m.box(3.5, 0.16, 5.0, y=1.32, z=5.9, color="#8a6418")
    m.part("loft", 0, 1.24, 0, pts=[(-1.72, 8.0), (1.72, 8.0), (1.6, 8.75), (1.0, 9.05), (-1.0, 9.05), (-1.6, 8.75)], prof=[(-0.05, 0), (0, 0.06), (0, 1.24), (-0.08, 1.34)], color=DARK)
    for k in range(6):
        m.front([(-0.12, 0), (0.12, 0), (0.42, 0.5), (0.18, 0.5)], 9.04, 9.07, x=-1.0 + k * 0.36, y=1.6, color="#d8a020" if k % 2 == 0 else "#1a1a18")
    for s in (-1, 1):
        for k in range(6):
            m.slab(0.03, 0.05, 1.1, x=1.665 * s, y=1.7 + k * 0.14, z=7.1, roll=-24 * s, color="#4a3a10")
        m.slab(0.02, 1.2, 0.02, x=1.655 * s, y=2.05, z=6.2, color="#7a5a14")
        m.slab(0.02, 1.2, 0.02, x=1.655 * s, y=2.05, z=5.1, color="#7a5a14")
        m.tube([(1.5 * s, 2.86, 5.0), (1.5 * s, 3.4, 5.0), (1.5 * s, 3.4, 8.0), (1.5 * s, 2.86, 8.0)], 0.025, "#c8c4b4", seg=5)
        m.tube([(1.5 * s, 2.86, 6.5), (1.5 * s, 3.4, 6.5)], 0.025, "#c8c4b4", seg=5)
    for z in (6.3, 6.9, 7.5):
        m.slab(1.7, 0.03, 0.4, x=-0.1, y=2.87, z=z, color="#3a3a36")
        for k in range(4):
            m.slab(1.6, 0.03, 0.04, x=-0.1, y=2.9, z=z - 0.15 + k * 0.1, color="#6a6a62")
    m.tube([(1.05, 2.8, 7.7), (1.05, 3.75, 7.7), (1.05, 3.95, 7.9)], 0.09, "#4a4a48", n=2, seg=10, mat="metal")
    m.part("lathe", 1.1, 2.84, 5.7, pts=[(0, 0), (0.24, 0), (0.24, 0.3), (0.3, 0.32), (0.3, 0.4), (0.12, 0.48), (0, 0.48)], seg=14, color="#2c2c2a")
    # the cab: glass all round between dark posts, a light on top
    m.side([(2.7, 0.0), (4.6, 0.0), (4.6, 1.95), (3.1, 1.95), (2.7, 1.1)], -1.72, -0.42, y=1.42, edge=0.04, color="#d8981c", mat="paint")
    m.side([(2.84, 0.62), (4.42, 0.62), (4.42, 1.72), (3.2, 1.72), (2.84, 1.06)], -1.74, -0.4, y=1.42, color="#1a242c", mat="glass")
    m.slab(1.12, 0.92, 0.02, x=-1.07, y=2.95, z=2.885, pitch=25, color="#22303a", mat="glass")
    m.slab(1.12, 0.55, 0.02, x=-1.07, y=2.1, z=2.69, color="#22303a", mat="glass")
    m.slab(1.34, 0.1, 0.06, x=-1.07, y=2.44, z=2.7, color="#d8981c")
    m.slab(0.06, 1.12, 0.05, x=-1.72, y=2.7, z=3.7, color="#c08818")
    m.box(1.4, 0.07, 1.62, x=-1.07, y=3.4, z=3.86, color="#c08a1a")
    m.part("lathe", -1.07, 3.42, 4.2, pts=[(0.09, 0), (0.09, 0.05), (0.075, 0.15), (0.05, 0.2), (0, 0.21)], seg=10, color="#ff9a20", emit=0.7)
    m.tube([(-1.8, 1.4, 4.9), (-1.8, 2.5, 4.9)], 0.02, "#c8c4b4", seg=5)
    m.tube([(-1.8, 1.4, 5.3), (-1.8, 2.5, 5.3)], 0.02, "#c8c4b4", seg=5)
    # the boom: four chords, a zigzag on every side, thin at both ends
    A, B = (0.35, 2.6, 4.2), (0.0, 11.9, -7.6)
    length = math.dist(A, B)
    f = [(B[i] - A[i]) / length for i in range(3)]
    side = (1.0, 0.0, 0.0)
    up = (0.0, -f[2] / math.hypot(f[1], f[2]), f[1] / math.hypot(f[1], f[2]))
    half = lambda t: (0.16 + 0.34 * min(1.0, t / 0.16)) if t < 0.5 else (0.17 + 0.33 * min(1.0, (1 - t) / 0.2))

    def on(t, a, b):
        h = half(t)
        return tuple(A[i] + f[i] * length * t + side[i] * a * h + up[i] * b * h for i in range(3))

    for a in (-1, 1):
        for b in (-1, 1):
            m.tube([on(t, a, b) for t in (0, 0.16, 0.5, 0.8, 1)], 0.055, YEL, seg=6, mat="paint")
    n = 18
    for face in range(4):
        pts = []
        for k in range(n + 1):
            q = 1 if k % 2 else -1
            pts.append(on(0.02 + 0.96 * k / n, *((q, 1), (q, -1), (1, q), (-1, q))[face]))
        m.tube(pts, 0.028, "#c08818", seg=4, round=0)
    m.part("disc", 0, B[1], B[2], roll=90, r=0.46, h=0.1, seg=18, color="#3a3a36", mat="metal")
    m.part("disc", 0, B[1], B[2], roll=90, r=0.14, h=0.5, seg=10, color="#6a6a62")
    m.tube([(-0.17, B[1], B[2]), (0.17, B[1], B[2])], 0.06, "#c08818", seg=6)
    # the gantry behind the cab and the stays to the boom's head
    top = (0.0, 5.9, 7.0)
    for s in (-1, 1):
        m.tube([(1.2 * s, 2.8, 5.4), (0.3 * s, top[1], top[2])], 0.07, YEL, seg=6)
        m.tube([(1.2 * s, 2.8, 8.0), (0.3 * s, top[1], top[2])], 0.06, YEL, seg=6)
        m.tube([(0.3 * s, top[1], top[2]), on(0.97, s, 1)], 0.022, "#8a8a86", seg=4, round=0)
    m.tube([(-0.4, top[1], top[2]), (0.4, top[1], top[2])], 0.07, "#8a6418", seg=6)
    m.tube([(0.5, 2.9, 6.4), on(0.55, 0, 1.25), (0.0, B[1] + 0.44, B[2] + 0.1)], 0.014, "#1c1c1c", seg=4, round=0)
    # rope, block, chains, the magnet
    for x in (-0.07, 0.07):
        m.tube([(x, B[1] - 0.05, -7.95), (x, 5.35, -7.8)], 0.016, "#1a1a1a", seg=4, round=0)
    m.part("loft", 0, 5.1, -7.8, pts=rect(0.24, 0.42), prof=[(-0.06, -0.3), (0, -0.2), (0, 0.2), (-0.06, 0.3)], corner=0.08, color="#c8a020", mat="paint")
    m.tube([(0, 4.82, -7.8), (0, 4.66, -7.8), (0.08, 4.58, -7.8), (0.0, 4.5, -7.8), (-0.07, 4.56, -7.8)], 0.03, "#3a3a38", n=2, seg=6)
    for k in range(3):
        a = k * 2.0944 + 0.5
        m.tube([(0, 4.54, -7.8), (math.cos(a) * 0.85, 3.96, -7.8 + math.sin(a) * 0.85)], 0.024, "#55554f", seg=5, round=0)
    m.part("lathe", 0, 3.4, -7.8, pts=[(0, 0), (1.12, 0), (1.16, 0.04), (1.16, 0.3), (1.08, 0.38), (0.72, 0.42), (0.66, 0.52), (0.24, 0.55), (0.2, 0.62), (0, 0.62)], seg=28, color="#2c2c2e", mat="metal")
    m.part("ring", 0, 3.6, -7.8, r=1.16, thick=0.05, seg=28, color="#e0a020")
    for k in range(8):
        a = k * math.pi / 4
        m.slab(0.34, 0.04, 0.08, x=math.cos(a) * 0.88, y=3.82, z=-7.8 + math.sin(a) * 0.88, rot=a / D, color="#4a4a48")
    m.tube([(0.25, 3.98, -7.8), (0.5, 4.6, -7.75), (0.32, 6.4, -7.7), (0.1, 9.0, -7.75), (0.1, B[1] - 0.3, B[2])], 0.02, "#141414", n=3, seg=4, round=0)
    if car:   # its catch: a car, the roof pulled to the magnet
        m.part("shell", 0, 2.02, -7.8, rot=70, roll=6, pitch=-4, of="shell_sedan", color="#3a5e80", dent=0.05, rust=0.3, glass=0, lights=0, seed=6)
    return m


def crane_magnet():
    return crane("crane_magnet", "props_junkyard.txt", "a crawler crane with a lattice boom, a car on its magnet", True)


def piece_crane():
    return crane("piece_crane", "props_setpieces.txt", "the crane over the road, its magnet empty (what it drops is a prop of its own)", False)


def engine_block():
    m = M("engine_block", "props_junkyard.txt", "a V8 on a pallet: ribbed covers, headers, an air filter, belts, a puddle under it")
    r = random.Random(4)
    m.part("loft", 0.1, 0.002, 0.15, pts=[(math.cos(a * D) * 0.95 * r.uniform(0.75, 1.05), math.sin(a * D) * 0.9 * r.uniform(0.75, 1.05)) for a in range(0, 360, 30)], prof=[(0, 0), (-0.02, 0.008)], corner=0.12, color="#15130f")
    m.pallet(1.4, 1.6, r, 8)
    m.part("loft", 0, 0.145, 0.05, pts=rect(0.4, 1.0), prof=[(-0.05, 0), (0, 0.05), (0, 0.17), (0.05, 0.2)], corner=0.06, color="#2c2c2a")            # the sump
    m.part("loft", 0, 0.345, 0.05, pts=rect(0.5, 1.1), prof=[(-0.02, 0), (0.0, 0.05), (0.04, 0.14), (0.04, 0.3), (-0.06, 0.38)], corner=0.03, color="#54534e")
    for s in (-1, 1):
        with m.at(0.24 * s, 0.68, 0.05, roll=-42 * s):
            m.box(0.3, 0.26, 1.1, y=0.0, color="#5e5d58")
            m.box(0.32, 0.05, 1.12, y=0.14, color="#8a887e")
            m.part("loft", 0, 0.165, 0, pts=rect(0.28, 1.06), prof=[(0, 0), (0, 0.06), (-0.04, 0.12)], corner=0.05, color="#a42c1c", mat="paint")
            for k in range(5):
                m.slab(0.035, 0.02, 0.9, x=-0.08 + k * 0.04, y=0.29, color="#c8c0b0")
            m.part("disc", 0, 0.31, -0.4, r=0.035, h=0.05, seg=8, color="#c8ccd0", mat="metal")
            for k in range(4):   # plugs and their leads
                m.tube([(0.16 * s, 0.05, -0.38 + k * 0.25), (0.24 * s, 0.1, -0.38 + k * 0.25), (0.2 * s, 0.26, -0.3 + k * 0.22), (0.0, 0.3, -0.1 + k * 0.1)], 0.011, "#1a1a1a", n=2, seg=4, round=0)
        for k in range(4):   # the header
            z = -0.33 + k * 0.25
            m.tube([(0.42 * s, 0.62, z), (0.56 * s, 0.6, z), (0.6 * s, 0.48, z + 0.05), (0.58 * s, 0.36, 0.45)], 0.036, tint("#7a4428", r.uniform(0.85, 1.2)), n=2, seg=7)
        m.tube([(0.58 * s, 0.37, 0.4), (0.58 * s, 0.32, 0.62), (0.56 * s, 0.3, 0.8)], 0.055, "#6a3c24", n=2, seg=8)
    m.box(0.26, 0.12, 0.8, y=0.86, z=0.05, color="#8c8a82")
    for k in range(4):
        for s in (-1, 1):
            m.tube([(0.02 * s, 0.9, -0.24 + k * 0.2), (0.12 * s, 0.93, -0.24 + k * 0.2), (0.2 * s, 0.8, -0.24 + k * 0.2)], 0.035, "#98968e", n=2, seg=6)
    m.part("lathe", 0, 0.92, 0.0, pts=[(0, 0), (0.1, 0), (0.1, 0.08), (0.24, 0.1), (0.26, 0.12), (0.26, 0.2), (0.24, 0.23), (0.05, 0.25), (0.03, 0.28), (0, 0.28)], seg=20, color="#b8bcc0", mat="metal")
    m.part("lathe", 0, 1.04, 0.0, pts=[(0.262, 0), (0.262, 0.06)], seg=24, ribs=20, rib=0.03, color="#c07a2a")
    # the front: pulleys, a belt, the fan
    for x, y, q in ((0, 0.46, 0.13), (0, 0.74, 0.1), (-0.25, 0.62, 0.075), (0.26, 0.66, 0.08)):
        m.part("lathe", x, y, -0.53, pitch=-90, pts=[(0, 0), (q, 0), (q, 0.015), (q - 0.02, 0.03), (q, 0.045), (q, 0.06), (0, 0.06)], seg=14, color="#4a4a48", mat="metal")
    m.tube([(0.12, 0.42, -0.56), (0.33, 0.62, -0.56), (0.3, 0.73, -0.56), (0.05, 0.84, -0.56), (-0.05, 0.84, -0.56), (-0.31, 0.68, -0.56), (-0.32, 0.58, -0.56), (-0.12, 0.4, -0.56), (0, 0.32, -0.56), (0.12, 0.42, -0.56)],
           0.012, "#161616", n=2, seg=4, round=0)
    for k in range(5):
        a = k * 72
        m.slab(0.3, 0.012, 0.09, x=math.cos(a * D) * 0.17, y=0.74 + math.sin(a * D) * 0.17, z=-0.64, roll=a, pitch=0, color="#8a8e90")
    m.part("disc", 0, 0.74, -0.64, pitch=90, r=0.06, h=0.05, seg=10, color="#3a3a38")
    m.part("lathe", 0.16, 0.2, -0.3, roll=70, pts=[(0, 0), (0.055, 0), (0.055, 0.14), (0.04, 0.16), (0, 0.16)], seg=10, color="#d0a020", mat="paint")
    m.tube([(-0.3, 0.16, -0.6), (0, 0.17, -0.68), (0.35, 0.16, -0.62), (0.62, 0.17, -0.3), (0.64, 0.16, 0.2)], 0.014, "#8a8a86", n=3, seg=5, note="a chain")
    return m


# --- under a car -------------------------------------------------------------------------------------------------------
def _belly():
    m = M("_belly", "gear.txt", "what shows when a car lies on its roof: the floor (y = 0) and what hangs under it, for a car 1.8 x 4.4 m")
    dark, steel, rust, oil = "#23211f", "#55565a", "#6b4430", "#17150f"
    m.part("loft", 0, 0.0, 0, roll=180, pts=[(-0.62, -2.0), (0.62, -2.0), (0.8, -1.7), (0.8, 1.75), (0.66, 2.0), (-0.66, 2.0), (-0.8, 1.75), (-0.8, -1.7)],
           prof=[(-0.03, -0.05), (0, 0), (0.02, 0.02)], corner=0.08, color=dark, note="the floor pan")
    for x in (-0.62, 0.62):
        m.box(0.13, 0.05, 2.5, x=x, y=-0.045, z=0.1, color="#302d29")
    for z in (-0.65, -0.1, 0.45, 1.0):
        m.slab(1.15, 0.03, 0.09, y=-0.03, z=z, color="#2d2a27")
    # the engine's sump, the gearbox, the shaft and the back axle with its differential
    m.part("loft", 0, 0.0, -1.35, roll=180, pts=rect(0.46, 0.82), prof=[(0, 0), (0, 0.1), (0.05, 0.15)], corner=0.07, color="#3b3a38", mat="metal")
    for k in range(6):
        m.slab(0.36, 0.02, 0.025, y=-0.16, z=-1.62 + k * 0.1, color="#4a4946")
    m.part("disc", 0.12, -0.17, -1.05, r=0.022, h=0.02, seg=6, color="#8a8c90", mat="metal")
    m.part("lathe", 0, -0.05, -0.95, pitch=90, pts=[(0, 0), (0.2, 0), (0.18, 0.12), (0.12, 0.34), (0.1, 0.5), (0.055, 0.52), (0, 0.52)], seg=14, color=steel, mat="metal")
    m.tube([(0, -0.07, -0.45), (0, -0.07, 1.2)], 0.042, "#77787c", seg=8, mat="metal")
    m.part("lathe", 0, -0.07, 1.36, pitch=90, pts=[(0, -0.19), (0.06, -0.19), (0.15, -0.09), (0.18, 0), (0.15, 0.09), (0.05, 0.16), (0, 0.16)], seg=14, color="#48474a", mat="metal")
    m.tube([(-0.78, -0.07, 1.36), (0.78, -0.07, 1.36)], 0.05, "#3d3b3a", seg=8, mat="metal")
    for s in (-1, 1):
        # leaf springs behind, wishbones and struts in front
        for k in range(3):
            m.tube([(0.55 * s, -0.1 - 0.018 * k, 0.86 + 0.12 * k), (0.55 * s, -0.14 - 0.018 * k, 1.36), (0.55 * s, -0.1 - 0.018 * k, 1.86 - 0.12 * k)], 0.013, "#5b5a57", n=3, seg=4)
        m.tube([(0.24 * s, -0.05, -1.62), (0.72 * s, -0.07, -1.36), (0.24 * s, -0.05, -1.08)], 0.03, "#4b4a4c", n=1, seg=6, mat="metal")
        m.part("lathe", 0.72 * s, -0.07, -1.36, roll=90, pts=[(0, -0.07), (0.1, -0.07), (0.11, 0.05), (0, 0.05)], seg=12, color="#6f6f73", mat="metal")
        m.tube([(0.34 * s, -0.04, 0.92), (0.68 * s, -0.06, 1.3)], 0.022, "#8c5a2a", seg=6)
    m.tube([(-0.66, -0.06, -1.52), (0.66, -0.06, -1.52)], 0.017, "#7e7f82", seg=6, mat="metal", note="the steering's rod")
    # the exhaust, crooked and rusty, from the engine to the tail
    m.tube([(0.2, -0.05, -1.2), (0.34, -0.09, -0.9), (0.36, -0.1, -0.2), (0.36, -0.1, 0.3)], 0.036, rust, n=3, seg=8)
    m.part("lathe", 0.36, -0.12, 0.28, pitch=90, pts=[(0, 0), (0.06, 0.0), (0.1, 0.03), (0.105, 0.4), (0.06, 0.44), (0, 0.44)], seg=12, sx=1.35, color="#84583c")
    m.tube([(0.36, -0.1, 0.7), (0.4, -0.13, 1.1), (0.36, -0.2, 1.36), (0.42, -0.1, 1.7), (0.44, -0.08, 2.14)], 0.034, rust, n=3, seg=8)
    m.part("loft", -0.2, 0.0, 1.76, roll=180, pts=rect(0.78, 0.34), prof=[(0.02, 0), (0, 0.03), (0, 0.13), (0.04, 0.17)], corner=0.07, color="#34383a", note="the tank")
    for z in (1.68, 1.84):
        m.slab(0.8, 0.012, 0.035, x=-0.2, y=-0.18, z=z, color="#7a7b7e")
    m.part("loft", 0.05, -0.021, -1.3, roll=180, pts=[(math.cos(a * D) * 0.42, math.sin(a * D) * 0.6) for a in range(0, 360, 40)], prof=[(0, 0), (0.02, 0.006)], corner=0.1, color=oil, mat="paint", note="it has always leaked")
    return m


# --- the hedge ---------------------------------------------------------------------------------------------------------

LEAF, LEAF2, TWIG = "#2e4c24", "#5c8a3e", "#4a3520"   # as the clipped hedges along the road (Renderer)


def brk_hedge():
    m = M("brk_hedge", "breaks.txt", "a clipped hedge, as those along the road: leaves round a dark core, the stems showing at the foot")
    r = random.Random(5)
    m.slab(2.6, 0.05, 0.84, y=0.025, color="#2a2018")
    m.part("leaves", 0, 0.95, 0, w=2.56, h=1.66, d=0.62, n=540, size=0.2, flat=0.7, slim=0.5, seed=12, color=LEAF, col2=LEAF2)
    for k, x in enumerate((-0.95, -0.2, 0.62)):
        m.part("leaves", x, 1.74, (0.03, -0.05, 0.02)[k], rx=0.46, ry=0.13, rz=0.34, n=56, size=0.2, flat=0.6, slim=0.5, core=0, seed=60 + k, color=LEAF, col2=LEAF2)
    for k in range(6):
        x = -1.1 + k * 0.44
        m.tube([(x, 0.0, r.uniform(-0.1, 0.1)), (x + r.uniform(-0.06, 0.06), 0.24, r.uniform(-0.12, 0.12))], 0.026, TWIG, seg=5, round=0)
    return m


def brk_hedge_rest():
    m = M("brk_hedge_rest", "breaks.txt", "what is left of it: stumps, torn twigs with their leaves, clods")
    r = random.Random(6)
    m.part("rock", 0, 0, 0, rx=1.25, ry=0.06, rz=0.42, rough=0.5, cuts=0, freq=4.0, split=2, seed=4, color="#2e2419")
    for s in (-1, 1):   # both ends still stand a little
        m.part("leaves", 1.16 * s, 0.2, 0, rx=0.16, ry=0.24, rz=0.3, n=46, size=0.17, flat=0.6, slim=0.5, seed=20 + s, color=LEAF, col2=LEAF2)
    for k in range(5):
        x = -0.85 + k * 0.42
        a = r.uniform(-0.12, 0.12)
        m.tube([(x, 0, a), (x + r.uniform(-0.05, 0.05), r.uniform(0.09, 0.2), a + r.uniform(-0.06, 0.06))], 0.028, TWIG, seg=5, r2=0.018)
    for k in range(6):   # twigs lying about, a tuft at the end of each
        x, z, a, n = r.uniform(-1.0, 1.0), r.uniform(-0.75, 0.75), r.uniform(0, 6.28), r.uniform(0.4, 0.8)
        e = (x + math.cos(a) * n, z + math.sin(a) * n)
        m.tube([(x, 0.05, z), ((x + e[0]) / 2 + 0.05, 0.1, (z + e[1]) / 2 - 0.04), (e[0], 0.05, e[1])], 0.018, TWIG, n=2, seg=4, r2=0.01, round=0)
        m.part("leaves", e[0], 0.07, e[1], rx=0.2, ry=0.07, rz=0.17, n=15, size=0.17, flat=0.3, slim=0.5, core=0, seed=31 + k, color=tint(LEAF, r.uniform(0.9, 1.15)), col2=LEAF2)
    m.part("leaves", 0, 0.03, 0, rx=1.2, ry=0.02, rz=0.8, n=44, size=0.12, flat=0.1, slim=0.5, core=0, seed=44, color=LEAF, col2=LEAF2)
    return m


def chk_leaf():
    m = M("chk_leaf", "breaks.txt", "a torn tuft of hedge: a twig and its leaves (it flies about: few facets)")
    m.tube([(-0.42, 0.06, 0.05), (-0.1, 0.12, 0.0), (0.38, 0.1, -0.06)], 0.022, TWIG, n=2, seg=4, r2=0.01, round=0)
    m.part("leaves", 0.12, 0.14, 0, rx=0.34, ry=0.12, rz=0.22, n=34, size=0.2, flat=0.4, slim=0.5, core=0, seed=9, color=LEAF, col2=LEAF2)
    return m


# --- the freight, the pump ---------------------------------------------------------------------------------------------

def cargo_pod():
    m = M("cargo_pod", "props_airport.txt", "an air freight container: riveted aluminium, a slanted corner, a tarpaulin door under straps, Graves' air mail")
    AL, RIM, BLUE = "#aeb4ba", "#d0d4d8", "#24507e"
    m.box(3.06, 0.06, 2.06, y=0.05, color="#7c8084", mat="metal")
    for x in (-1.1, -0.37, 0.37, 1.1):
        m.slab(0.16, 0.04, 2.0, x=x, y=0.02, color="#4a4e52")
    body = [(-1.46, 0), (0.98, 0), (1.46, 0.52), (1.46, 1.5), (-1.46, 1.5)]
    m.front(body, -0.96, 0.96, y=0.08, color=AL, mat="metal", crease=20)
    for z in (-0.97, 0.97):   # the frame round both long sides
        loop = [(a, b + 0.08, z) for a, b in body]
        for a, b in zip(loop, loop[1:] + loop[:1]):
            m.tube([a, b], 0.035, RIM, seg=4, mat="metal")
    for a, b in body:
        m.tube([(a, b + 0.08, -0.97), (a, b + 0.08, 0.97)], 0.035, RIM, seg=4, mat="metal")
    for x in (-0.98, -0.49, 0.0, 0.49, 0.98):   # the roof seen from above: ribs, a patch, footprints of the last flight
        m.slab(0.05, 0.03, 1.86, x=x, y=1.59, color="#c4c8cc")
    m.slab(2.86, 0.026, 0.05, y=1.59, color="#c4c8cc")
    m.slab(0.42, 0.012, 0.3, x=-0.72, y=1.59, z=0.45, rot=8, color="#8a9096")
    m.slab(0.62, 0.012, 0.4, x=0.75, y=1.592, z=-0.42, rot=-5, color="#e8e0c8")
    m.text("GRAVES", 0.75, 1.602, -0.42, 0.13, "#7a1a14", face="top")
    m.slab(2.9, 0.34, 0.012, y=1.24, z=0.965, color=BLUE)   # the stripe and the name on the back
    m.text("GRAVES AIR", -0.1, 1.24, 0.975, 0.2, "#f0ece0", face="back")
    for x in (-0.98, -0.49, 0.0, 0.49):
        m.slab(0.04, 0.92, 0.03, x=x, y=0.6, z=0.965, color="#c4c8cc")
    for s, x in ((-1, -1.47), (1, 1.47)):
        m.slab(0.012, 0.34, 1.86, x=x, y=1.24, color=BLUE)
        m.slab(0.03, 0.9 if s > 0 else 1.4, 0.04, x=x, y=1.12 if s > 0 else 0.86, z=0.0, color="#c4c8cc")
    m.text("RIP", -1.482, 1.24, 0.5, 0.2, "#f0ece0", face="left")
    m.text("RIP", 1.482, 1.24, 0.5, 0.2, "#f0ece0", face="right")
    # the door on the road's side: a tarpaulin bulging between straps
    m.front([(-1.3, 0.08), (0.9, 0.08), (1.3, 0.55), (1.3, 1.4), (-1.3, 1.4)], -1.0, -0.95, y=0.08, edge=0.02, color=BLUE, crease=20)
    for x in (-0.98, -0.33, 0.33):
        m.part("sphere", x, 0.8, -0.985, rx=0.3, ry=0.6, rz=0.055, seg=10, color=tint(BLUE, 1.12))
    for x in (-1.05, -0.65, 0.0, 0.65, 1.05):
        m.slab(0.05, 1.3, 0.012, x=x, y=0.82, z=-1.045, color="#d8b030")
    for y in (0.45, 0.85, 1.25):
        m.slab(2.5, 0.05, 0.014, x=0.0 if y > 0.7 else -0.12, y=y, z=-1.05, color="#d8b030")
        m.box(0.09, 0.07, 0.03, x=0.32, y=y, z=-1.06, color="#8a8e92")
    m.slab(0.34, 0.24, 0.012, x=-0.36, y=1.05, z=-1.062, roll=4, color="#efe8d8")
    m.slab(0.24, 0.03, 0.012, x=-0.36, y=1.1, z=-1.07, roll=4, color="#a01a14")
    m.slab(0.2, 0.02, 0.012, x=-0.36, y=1.03, z=-1.07, roll=4, color="#3a3a3a")
    return m


COFFIN = [(-0.27, -0.97), (0.27, -0.97), (0.38, -0.45), (0.26, 0.97), (-0.26, 0.97), (-0.38, -0.45)]
CROSS = [(-0.02, -0.16), (0.02, -0.16), (0.02, -0.07), (0.08, -0.07), (0.08, -0.03), (0.02, -0.03), (0.02, 0.14), (-0.02, 0.14), (-0.02, -0.03), (-0.08, -0.03), (-0.08, -0.07), (-0.02, -0.07)]


def coffin(m, x, y, z, rot, color, cross=True, handles=(-1, 1)):
    with m.at(x, y, z, rot=rot):
        m.part("loft", pts=COFFIN, prof=[(0.02, 0), (0.02, 0.04), (-0.03, 0.07), (-0.02, 0.2), (0, 0.36), (0.02, 0.38)], crease=20, color=color)
        m.part("loft", pts=COFFIN, prof=[(0.035, 0.38), (0.035, 0.41), (-0.02, 0.44), (-0.06, 0.47), (-0.16, 0.53)], crease=20, color=tint(color, 1.12))
        for s in handles:
            for hz, hx in ((-0.55, 0.36), (0.0, 0.335), (0.5, 0.28)):
                m.tube([(hx * s, 0.27, hz - 0.09), ((hx + 0.035) * s, 0.22, hz - 0.05), ((hx + 0.035) * s, 0.22, hz + 0.05), (hx * s, 0.27, hz + 0.09)], 0.011, "#c8a040", n=2, seg=5, mat="metal")
        if cross:
            m.part("plate", 0, 0.538, -0.4, pts=CROSS, thick=0.014, round=0, color="#c8a040", mat="metal")


def coffin_pallet():
    m = M("coffin_pallet", "props_airport.txt", "six coffins strapped onto a pallet, air freight papers on one")
    r = random.Random(9)
    m.pallet(2.6, 2.4, r)
    wood = ("#5a3420", "#6e4628", "#3a2018", "#7a5230", "#4e2e1c", "#64402a")
    for i, x in enumerate((-0.85, 0.0, 0.85)):
        coffin(m, x, 0.145, 0.02, (-3, 0, 3)[i], wood[i], cross=False, handles=(-1,) if i == 0 else (1,) if i == 2 else ())
        coffin(m, x + (0.02, -0.03, 0.03)[i], 0.665, (-0.03, 0.04, 0.0)[i], (2, 178, -4)[i], wood[i + 3], handles=(-1,) if i == 0 else (1,) if i == 2 else ())
    for z, c in ((-0.55, "#d8a020"), (0.45, "#d8a020")):   # the straps, a ratchet on each
        q = 1.27 if z < 0 else 1.2
        m.part("band", 0, 0, z, w=0.06, side="0,0,1", n=1, color=c,
               pts=[(-1.32, 0.13, 0), (-q, 0.6, 0), (-q + 0.02, 1.06, 0), (-1.02, 1.215, 0), (0, 1.225, 0), (1.02, 1.215, 0), (q - 0.02, 1.06, 0), (q, 0.6, 0), (1.32, 0.13, 0)])
        for s in (-1, 1):   # seen from the side too: straps are thin boxes there
            m.slab(0.012, 0.95, 0.06, x=(q + 0.015) * s, y=0.6, z=z, roll=3 * s, color=c)
            m.slab(0.1, 0.012, 0.16, x=1.14 * s, y=1.17, z=z, roll=-32 * s, color="#2a2a2c")
        m.box(0.1, 0.05, 0.12, x=0.42, y=1.245, z=z, color="#8a8e92", mat="metal")
    m.slab(0.3, 0.008, 0.22, x=-0.82, y=1.206, z=0.18, rot=12, color="#efe8d8")
    m.slab(0.2, 0.008, 0.03, x=-0.82, y=1.211, z=0.12, rot=12, color="#a01a14")
    m.slab(0.3, 0.2, 0.01, x=0.0, y=0.4, z=-1.0, color="#efe8d8")
    m.slab(0.2, 0.05, 0.01, x=0.0, y=0.43, z=-1.008, color="#b01818")
    return m


def gas_pump():
    m = M("gas_pump", "props_desert.txt", "an old petrol pump on its island: round shoulders, a dial, a lit globe, the hose; a bucket, a bollard, oil on the concrete")
    RED, CHROME = "#b8281c", "#c8ccd0"
    m.part("loft", pts=rect(2.1, 1.1), prof=[(0, 0), (0, 0.17), (-0.04, 0.21), (-0.06, 0.22)], corner=0.5, color="#9a968c")
    for x in (-0.42, 0.0, 0.42):   # the kerb's paint
        for z in (-0.553, 0.553):
            m.slab(0.2, 0.16, 0.012, x=x, y=0.1, z=z, color="#d8a820")
    m.part("loft", 0.45, 0.22, 0.2, pts=[(math.cos(a * D) * (0.3 + 0.08 * math.sin(a * 0.07)), math.sin(a * D) * 0.2) for a in range(0, 360, 30)], prof=[(0, 0), (0, 0.004)], color="#2a2620")
    with m.at(0.15, 0.22, 0):
        m.block(0.72, 0.1, 0.56, corner=0.08, color="#2a2a2c")
        m.part("loft", 0, 0.1, 0, pts=rect(0.64, 0.48), prof=[(0, 0), (0, 0.72), (-0.02, 0.74), (-0.02, 0.78), (0, 0.8), (0, 1.32), (-0.03, 1.42), (-0.1, 1.5), (-0.17, 1.53)], corner=0.1, crease=40, color=RED, mat="paint")
        for y in (0.84, 0.88, 0.92):
            m.part("loft", 0, y, 0, pts=rect(0.655, 0.495), prof=[(0, 0), (0, 0.018)], corner=0.1, color=CHROME, mat="metal")
        for z in (-0.245, 0.245):   # a dial on both sides, the figures' windows, a badge
            s = 1 if z > 0 else -1
            m.part("lathe", 0, 1.22, z, pitch=90 * s, pts=[(0.2, 0), (0.2, 0.02), (0.18, 0.035), (0.165, 0.02), (0, 0.02)], seg=22, color=CHROME, mat="metal")
            m.part("disc", 0, 1.22, z + 0.02 * s, pitch=90, r=0.165, h=0.012, seg=22, color="#efe8d4", emit=0.25)
            for k in range(8):
                a = k * 45 * D
                m.slab(0.03, 0.008, 0.004, x=math.cos(a) * 0.135, y=1.22 + math.sin(a) * 0.135, z=z + 0.028 * s, roll=a / D, color="#1a1a1a")
            m.tube([(0, 1.22, z + 0.032 * s), (0.08, 1.31, z + 0.032 * s)], 0.007, "#b01818", seg=4)
            m.slab(0.34, 0.1, 0.012, y=0.68, z=z, color="#141414")
            for k in range(4):
                m.slab(0.055, 0.07, 0.006, x=-0.12 + k * 0.08, y=0.68, z=z + 0.008 * s, color="#e8e4d4")
            m.part("loft", 0, 0.42, z - 0.004 * s, pitch=-90, pts=[(-0.1, 0.1), (0.1, 0.1), (0.1, 0.0), (0, -0.12), (-0.1, 0.0)], prof=[(0, -0.01), (0, 0.01)], color="#e8c030")
        m.part("lathe", 0, 1.6, 0, pts=[(0.1, 0), (0.1, 0.05), (0.13, 0.06), (0.13, 0.09)], seg=16, color=CHROME, mat="metal")
        m.part("lathe", 0, 1.88, 0, pitch=90, pts=[(0, -0.1), (0.14, -0.095), (0.2, -0.07), (0.22, -0.03), (0.22, 0.03), (0.2, 0.07), (0.14, 0.095), (0, 0.1)], seg=22, color="#f4f0e4", emit=0.4)
        m.part("ring", 0, 1.88, 0, pitch=90, r=0.222, thick=0.022, seg=22, color=RED)
        for s in (-1, 1):   # the brand: a black drop
            m.part("loft", 0, 1.87, 0.104 * s, pitch=-90, pts=[(0, 0.13), (0.035, 0.05), (0.07, -0.02), (0.075, -0.06), (0.05, -0.1), (0, -0.115), (-0.05, -0.1), (-0.075, -0.06), (-0.07, -0.02), (-0.035, 0.05)],
                   prof=[(0, -0.004), (0, 0.004)], color="#16161a")
        # the nozzle in its holster, the hose hanging in a bow
        m.box(0.07, 0.24, 0.14, x=0.345, y=0.98, z=-0.05, color="#3a3a3c")
        m.tube([(0.4, 0.86, -0.06), (0.41, 1.02, -0.06), (0.42, 1.1, -0.1), (0.42, 1.06, -0.24)], 0.022, CHROME, n=2, seg=7, mat="metal")
        m.tube([(0.4, 0.98, -0.02), (0.44, 0.94, 0.0), (0.44, 0.84, -0.02)], 0.012, "#2a2a2a", n=2, seg=5)
        m.tube([(0.4, 0.87, -0.06), (0.43, 0.6, -0.12), (0.5, 0.2, -0.2), (0.56, 0.08, -0.05), (0.52, 0.25, 0.12), (0.4, 0.6, 0.16), (0.33, 0.8, 0.14)], 0.02, "#151515", n=4, seg=7)
    m.part("lathe", -0.85, 0.22, 0, pts=[(0, 0), (0.1, 0), (0.1, 0.82), (0.08, 0.9), (0.03, 0.94), (0, 0.94)], seg=14, color="#e0b820")
    for y in (0.45, 0.75):
        m.part("lathe", -0.85, 0.22 + y, 0, pts=[(0.102, 0), (0.102, 0.12)], seg=14, color="#1a1a1a")
    m.part("lathe", -0.45, 0.22, 0.22, pts=[(0, 0), (0.09, 0), (0.12, 0.22), (0.13, 0.23), (0.115, 0.22), (0.1, 0.17), (0, 0.17)], seg=14, color="#5a7a8a")
    m.tube([(-0.57, 0.43, 0.22), (-0.55, 0.56, 0.22), (-0.45, 0.6, 0.22), (-0.35, 0.56, 0.22), (-0.33, 0.43, 0.22)], 0.007, "#8a8e92", n=2, seg=4, round=0)
    m.tube([(-0.5, 0.42, 0.2), (-0.38, 0.86, 0.3)], 0.012, "#a8814f", seg=5)
    m.slab(0.22, 0.03, 0.05, x=-0.375, y=0.87, z=0.303, rot=30, roll=15, color="#2a2a2c")
    return m


# --- the underground ---------------------------------------------------------------------------------------------------

def metro_kiosk():
    m = M("metro_kiosk", "props_metro.txt", "the kiosk 'Zum letzten Zug': tiled walls, a lit hatch with its counter and coffee, papers in the racks, an awning, its sign", "lamp=1")
    r = random.Random(3)
    GREEN, CREAM, RED = "#2c5a50", "#d8d0b8", "#b8342a"
    m.box(4.5, 0.14, 2.5, y=0.07, color="#4a4c4e")
    m.block(4.4, 2.36, 2.4, y=0.14, corner=0.14, edge=0.03, color=GREEN, mat="paint")
    for y in (0.62, 2.3):   # a cream band below and above, all round
        m.part("loft", 0, y, 0, pts=rect(4.43, 2.43), prof=[(0, 0), (0, 0.06)], corner=0.15, color=CREAM)
    for s in (-1, 1):   # posters on the ends
        m.slab(0.02, 0.98, 0.7, x=2.21 * s, y=1.45, z=0.35, color="#e2dac4")
        m.slab(0.02, 0.4, 0.5, x=2.217 * s, y=1.58, z=0.35, color=("#a02820", "#204a78")[s > 0])
        m.slab(0.02, 0.06, 0.5, x=2.217 * s, y=1.22, z=0.35, color="#202020")
        m.slab(0.02, 0.05, 0.36, x=2.217 * s, y=1.12, z=0.35, color="#4a4a4a")
    m.box(0.9, 1.94, 0.04, x=1.3, y=1.12, z=1.2, color="#24302e")   # the back door
    m.part("sphere", 0.98, 1.1, 1.23, r=0.03, seg=6, color="#c8a040")
    # the hatch: a frame, the light inside, shelves with packets, somebody's coffee
    m.slab(3.5, 1.14, 0.05, y=1.66, z=-1.2, color="#1c2422")
    m.slab(3.36, 1.0, 0.05, y=1.66, z=-1.21, color="#ffdf90", emit=0.55)
    for x in (-1.12, 0.0, 1.12):
        m.slab(0.05, 1.04, 0.07, x=x, y=1.66, z=-1.22, color="#1c2422")
    for y in (1.62, 1.88):
        m.slab(3.3, 0.02, 0.1, y=y, z=-1.24, color="#8a6a42")
        for k in range(22):
            h = r.uniform(0.09, 0.19)
            m.slab(r.uniform(0.06, 0.11), h, 0.05, x=-1.58 + k * 0.15, y=y + 0.01 + h / 2, z=-1.25, color=r.choice(("#a83a2c", "#2c5a8a", "#d8b040", "#3a7a48", "#e0d8c8", "#7a3a6a", "#d87a30")))
    m.box(3.9, 0.07, 0.56, y=1.09, z=-1.42, color="#8a6640")
    m.slab(3.86, 0.1, 0.04, y=1.01, z=-1.68, color="#5e432a")
    m.part("lathe", 1.25, 1.125, -1.4, pts=[(0, 0), (0.1, 0), (0.1, 0.2), (0.08, 0.26), (0.02, 0.28), (0, 0.3)], seg=12, color="#c0c4c8", mat="metal")   # the coffee urn
    m.tube([(1.25, 1.18, -1.5), (1.25, 1.18, -1.56), (1.25, 1.14, -1.57)], 0.012, "#2a2a2a", n=1, seg=5)
    for x, z in ((0.95, -1.5), (0.84, -1.42), (-0.2, -1.52)):
        m.part("lathe", x, 1.125, z, pts=[(0, 0), (0.032, 0), (0.042, 0.09), (0.036, 0.09), (0.03, 0.06), (0, 0.06)], seg=8, color="#efe8dc")
    m.box(0.34, 0.2, 0.28, x=0.35, y=1.22, z=-1.36, color="#3a4044")   # the till
    m.slab(0.26, 0.1, 0.01, x=0.35, y=1.36, z=-1.44, pitch=25, color="#60d8a0", emit=0.6)
    m.part("lathe", -1.35, 1.125, -1.42, pts=[(0, 0), (0.09, 0), (0.09, 0.16), (0.05, 0.2), (0.05, 0.23), (0, 0.23)], seg=10, color="#d86a8a", mat="glass")   # sweets
    # papers below the counter, leaning in two racks
    for k in range(9):
        x = -1.72 + k * 0.43
        c = r.choice(("#e8e0cc", "#d8e0d8", "#e0c8b8", "#c8d4e0", "#e8d890"))
        with m.at(x, 0.56, -1.36, pitch=16):
            m.slab(0.34, 0.46, 0.015, color=c)
            m.slab(0.3, 0.08, 0.018, y=0.16, color=r.choice(("#a01a14", "#1a1a1a", "#1a3a7a")))
            m.slab(0.26, 0.15, 0.018, y=0.01, color=r.choice(("#6a6a68", "#8a5a3a", "#4a6a7a")))
            m.slab(0.24, 0.02, 0.018, y=-0.12, color="#5a5a58")
            m.slab(0.24, 0.02, 0.018, y=-0.17, color="#5a5a58")
        if k < 8:
            m.slab(0.02, 0.5, 0.05, x=x + 0.215, y=0.55, z=-1.38, pitch=16, color="#2a2c2e")
    m.slab(3.86, 0.05, 0.12, y=0.31, z=-1.36, color="#2a2c2e")
    # the roof as the camera sees it: felt with seams, a red edge, the flue, the cooler; an awning over the counter
    m.block(4.8, 0.16, 2.8, y=2.5, corner=0.18, edge=0.03, color=RED, mat="paint")
    m.part("loft", 0, 2.655, 0.02, pts=rect(4.5, 2.5), prof=[(0, 0), (-0.02, 0.02)], corner=0.12, color="#5a5450")
    for x in (-1.5, -0.5, 0.5, 1.5):
        m.slab(0.05, 0.02, 2.44, x=x, y=2.68, z=0.02, color="#6a625c")
    m.box(0.9, 0.42, 0.62, x=1.35, y=2.88, z=0.55, color="#a8aca8")
    m.part("disc", 1.35, 3.1, 0.55, r=0.22, h=0.03, seg=16, color="#2a2c2e")
    for a in (0, 60, 120):
        m.slab(0.42, 0.015, 0.05, x=1.35, y=3.12, z=0.55, rot=a, color="#7a7e80")
    m.tube([(-1.7, 2.62, 0.7), (-1.7, 3.1, 0.7)], 0.07, "#7a7e80", seg=9)
    m.part("lathe", -1.7, 3.08, 0.7, pts=[(0.13, 0), (0.13, 0.03), (0.02, 0.1), (0, 0.1)], seg=10, color="#8a8e90")
    for k in range(10):
        x = -1.98 + k * 0.44
        c = RED if k % 2 == 0 else CREAM
        m.slab(0.44, 0.025, 0.72, x=x, y=2.33, z=-1.66, pitch=-20, color=c)
        m.part("loft", x, 2.2, -2.0, pitch=-90, pts=[(-0.22, 0.02), (0.22, 0.02), (0.2, -0.08), (0.1, -0.14), (-0.1, -0.14), (-0.2, -0.08)], prof=[(0, -0.01), (0, 0.01)], color=c)
    m.box(2.5, 0.52, 0.1, y=2.98, z=-1.2, color="#16181c")
    m.slab(2.44, 0.03, 0.03, y=3.25, z=-1.25, color="#ffb040", emit=0.8)
    m.slab(2.44, 0.03, 0.03, y=2.71, z=-1.25, color="#ffb040", emit=0.8)
    m.text("KIOSK", 0, 2.98, -1.27, 0.32, "#ffc860", emit=0.95)
    m.part("lathe", 2.55, 0, -1.2, pts=[(0, 0), (0.17, 0), (0.2, 0.62), (0.22, 0.64), (0.18, 0.64), (0.16, 0.5), (0, 0.5)], seg=14, color="#4a5450")   # a bin
    m.part("light", 0, 2.12, -1.5, r=0.08, color="#ffdf90")
    return m


def metro_gates():
    m = M("metro_gates", "props_metro.txt", "the ticket gates: five steel cabinets, a turnstile between every two, red and green lamps")
    STEEL = "#a4aaae"
    m.slab(5.3, 0.012, 1.7, y=0.006, color="#55585a")
    for z in (-0.82, 0.82):
        m.slab(5.3, 0.016, 0.08, y=0.008, z=z, color="#c8a020")
    for i in range(5):
        x = -2.4 + i * 1.2
        go = i in (1, 3)
        with m.at(x):
            m.part("loft", pts=rect(0.27, 1.22), prof=[(0, 0), (0, 0.08)], corner=0.13, color="#2c2e30")
            m.part("loft", 0, 0.08, 0, pts=rect(0.3, 1.3), prof=[(0, 0), (0, 0.78), (0.015, 0.8), (0.015, 0.86), (0, 0.88), (-0.03, 0.91)], corner=0.145, color=STEEL, mat="metal")
            m.part("loft", 0, 0.985, 0, pts=rect(0.22, 1.1), prof=[(0, 0), (-0.01, 0.012)], corner=0.1, color="#17191c", mat="glass")
            m.slab(0.13, 0.012, 0.13, y=1.0, z=-0.42, rot=45, color="#30d050" if go else "#e03020", emit=0.85)
            m.part("disc", 0, 1.0, -0.14, r=0.06, h=0.012, seg=14, color="#5ab0e8", emit=0.5)
            m.slab(0.11, 0.014, 0.02, y=1.0, z=0.14, color="#0a0a0a")
            m.slab(0.13, 0.012, 0.13, y=1.0, z=0.42, rot=45, color="#e03020" if go else "#30d050", emit=0.85)
            for s in (-1, 1):   # panel seams, a lamp on the nose
                m.slab(0.006, 0.6, 0.5, x=0.151 * s, y=0.48, z=-0.28, color="#8e9498")
                m.slab(0.006, 0.6, 0.5, x=0.151 * s, y=0.48, z=0.28, color="#8e9498")
            m.slab(0.1, 0.1, 0.012, y=0.68, z=-0.653, color="#30d050" if go else "#e03020", emit=0.7)
            if i < 4:   # the turnstile: a hub and three arms
                m.part("lathe", 0.15, 0.76, 0, roll=-90, pts=[(0, 0), (0.09, 0), (0.09, 0.05), (0.06, 0.1), (0, 0.12)], seg=12, color="#6a6e72", mat="metal")
                for a in ((0.86, 0.06, 0.0), (0.42, -0.42, 0.42), (0.42, -0.42, -0.42)):
                    m.tube([(0.2, 0.76, 0), (0.2 + a[0], 0.76 + a[1] * 0.9, a[2] * 0.9)], 0.02, "#d0d4d8", seg=7, mat="metal")
    return m


def ticket_machine():
    m = M("ticket_machine", "props_metro.txt", "tickets, one way only: a slanted screen, keys, a slot for notes, a tray, its name in lights", "lamp=1")
    Y = "#c49a24"
    m.block(0.98, 0.1, 0.66, corner=0.05, color="#232528")
    m.part("loft", 0, 0.1, 0, pts=rect(1.0, 0.7), prof=[(0, 0), (0, 1.7), (-0.02, 1.74)], corner=0.07, color=Y, mat="paint")
    m.part("loft", 0, 1.8, 0, pts=rect(1.06, 0.76), prof=[(-0.03, 0), (0, 0.03), (0, 0.24), (-0.04, 0.29)], corner=0.08, color="#24272b")
    m.text("TICKETS", 0, 1.95, -0.39, 0.13, "#ffe08a", emit=0.9, bold=0.09)
    m.text("TICKETS", 0, 1.95, 0.39, 0.13, "#ffe08a", face="back", emit=0.9, bold=0.09)
    for x in (-0.3, 0.0, 0.3):
        m.slab(0.22, 0.02, 0.42, x=x, y=2.1, z=0.02, color="#3a3e43")
    m.front(rect(0.86, 1.3, 0, 1.07), -0.365, -0.34, edge=0.01, corner=0.04, color="#2c2f33")
    with m.at(-0.1, 1.42, -0.37, pitch=12):
        m.slab(0.6, 0.44, 0.03, color="#101214")
        m.slab(0.54, 0.38, 0.034, color="#3aa8e0", emit=0.7)
        m.slab(0.54, 0.07, 0.038, y=0.155, color="#d8f0ff", emit=0.9)
        for k in range(3):
            m.slab(0.22, 0.05, 0.038, x=0.13, y=0.06 - k * 0.09, color="#e8c040", emit=0.8)
            m.slab(0.18, 0.05, 0.038, x=-0.13, y=0.06 - k * 0.09, color="#d8f0ff", emit=0.7)
    for i in range(4):   # the keys
        for k in range(3):
            m.slab(0.034, 0.03, 0.022, x=-0.31 + k * 0.045, y=1.09 - i * 0.045, z=-0.37, color="#d8dcdc")
    m.slab(0.2, 0.03, 0.02, x=0.24, y=1.08, z=-0.37, color="#30d070", emit=0.8)
    m.slab(0.16, 0.012, 0.024, x=0.24, y=1.03, z=-0.37, color="#050505")
    m.slab(0.05, 0.09, 0.02, x=0.02, y=1.03, z=-0.37, color="#8a8e92")
    m.slab(0.008, 0.05, 0.024, x=0.02, y=1.03, z=-0.37, color="#050505")
    m.front(rect(0.5, 0.2, 0, 0.7), -0.38, -0.34, edge=0.01, corner=0.03, color="#8c9094", mat="metal")
    m.slab(0.42, 0.13, 0.02, y=0.7, z=-0.378, color="#0c0c0e")
    m.slab(0.1, 0.004, 0.06, x=0.08, y=0.65, z=-0.4, rot=20, color="#f0e8c8")
    m.slab(0.7, 0.16, 0.012, y=0.32, z=-0.352, color="#1a1c1e")
    for k in range(5):
        m.slab(0.66, 0.012, 0.02, y=0.26 + k * 0.03, z=-0.355, color="#5a5e62")
    for s in (-1, 1):   # stickers and scratches
        m.slab(0.012, 0.3, 0.42, x=0.502 * s, y=1.3, z=0.02, color="#24272b")
        m.slab(0.014, 0.05, 0.34, x=0.504 * s, y=1.36, z=0.02, color="#e8e0c8")
        m.slab(0.014, 0.05, 0.26, x=0.504 * s, y=1.26, z=0.02, color="#e8e0c8")
    m.part("light", 0, 1.4, -0.48, r=0.004, color="#50c8ff")
    return m


def vending():
    m = M("vending", "props_metro.txt", "a vending machine, cold drinks and colder snacks: a lit window full of bottles, its keys, the flap, a cooler on top", "lamp=1")
    r = random.Random(12)
    RED = "#a02630"
    m.block(1.06, 0.08, 0.86, corner=0.06, color="#1c1e20")
    m.part("loft", 0, 0.08, 0, pts=rect(1.1, 0.9), prof=[(0, 0), (0, 1.86), (-0.02, 1.9), (-0.05, 1.92)], corner=0.08, color=RED, mat="paint")
    m.front(rect(0.76, 1.32, 0.12, 1.24), -0.475, -0.44, edge=0.012, corner=0.04, color="#c4c8cc", mat="metal")
    m.slab(0.68, 1.24, 0.02, x=0.12, y=1.24, z=-0.472, color="#cfe4f4", emit=0.45)
    cols = ("#c83428", "#2f9a4a", "#e0b030", "#3a62c4", "#d87028", "#8a3a9a", "#e8e4d8")
    for i in range(5):
        y = 0.66 + i * 0.245
        m.slab(0.68, 0.02, 0.06, x=0.12, y=y - 0.012, z=-0.49, color="#8a9298")
        c = r.choice(cols)
        for k in range(6):
            x = -0.165 + k * 0.114
            if r.random() < 0.12:
                continue
            c = r.choice(cols) if k % 2 == 0 else c
            if i < 2:   # cans and packets below, bottles above
                m.slab(0.085, 0.16, 0.04, x=x, y=y + 0.082, z=-0.495, color=c)
                m.slab(0.085, 0.04, 0.044, x=x, y=y + 0.1, z=-0.495, color="#f0ece0")
            else:
                m.part("lathe", x, y, -0.495, pts=[(0, 0), (0.036, 0), (0.036, 0.11), (0.014, 0.155), (0.014, 0.185), (0, 0.185)], seg=6, color=c)
    m.front(rect(0.2, 1.3, -0.39, 1.24), -0.468, -0.44, edge=0.01, corner=0.03, color="#26282c")
    m.slab(0.14, 0.08, 0.02, x=-0.39, y=1.74, z=-0.47, color="#60e8a0", emit=0.7)
    for i in range(4):
        for k in range(3):
            m.slab(0.034, 0.034, 0.02, x=-0.435 + k * 0.045, y=1.6 - i * 0.05, z=-0.47, color="#d8dcdc")
    m.slab(0.1, 0.13, 0.02, x=-0.39, y=1.28, z=-0.47, color="#9a9ea2")
    m.slab(0.01, 0.06, 0.026, x=-0.39, y=1.28, z=-0.47, color="#050505")
    m.slab(0.13, 0.09, 0.02, x=-0.39, y=1.0, z=-0.47, color="#0c0c0e")
    m.front(rect(0.72, 0.24, 0.1, 0.34), -0.475, -0.44, edge=0.012, corner=0.03, color="#26282c")
    m.slab(0.62, 0.15, 0.02, x=0.1, y=0.34, z=-0.478, pitch=-8, color="#0c0c0e")
    m.slab(0.98, 0.13, 0.02, y=1.945, z=-0.45, color="#fff0d0", emit=0.5)
    m.text("COLD", 0, 1.945, -0.468, 0.09, "#a02630", bold=0.1)
    for s in (-1, 1):   # a wave of white down the sides
        m.part("loft", 0.548 * s, 1.05, 0, rot=90, pitch=-90, pts=[(-0.4, -0.5), (-0.05, -0.2), (0.4, 0.1), (0.4, 0.42), (0.0, 0.12), (-0.4, -0.18)], prof=[(0, -0.006), (0, 0.006)], color="#efe8dc")
    m.block(0.8, 0.05, 0.62, y=1.995, corner=0.04, color="#6a1a20")
    for k in range(6):
        m.slab(0.7, 0.02, 0.04, y=2.05, z=-0.22 + k * 0.088, color="#2a2c2e")
    m.part("light", 0, 1.3, -0.6, r=0.004, color="#cfe8ff")
    return m


def seats(m, gone=None):
    """The platform's bench: four moulded seats on a steel beam."""
    ORANGE = "#b8662a"
    m.box(2.6, 0.07, 0.09, y=0.4, z=0.04, color="#3a3e42", mat="metal")
    for s in (-1, 1):
        m.tube([(0.86 * s, 0.02, -0.24), (0.86 * s, 0.05, -0.2), (0.86 * s, 0.3, 0.02), (0.86 * s, 0.4, 0.04)], 0.032, "#33363a", n=2, seg=7)
        m.tube([(0.86 * s, 0.02, 0.3), (0.86 * s, 0.05, 0.26), (0.86 * s, 0.3, 0.06), (0.86 * s, 0.4, 0.04)], 0.032, "#33363a", n=2, seg=7)
        m.part("disc", 0.86 * s, 0.012, -0.25, r=0.05, h=0.024, seg=8, color="#26282a")
        m.part("disc", 0.86 * s, 0.012, 0.31, r=0.05, h=0.024, seg=8, color="#26282a")
    for k in range(4):
        x = -0.975 + k * 0.65
        c = tint(ORANGE, (1.0, 1.06, 0.94, 1.03)[k])
        with m.at(x, 0.45, 0):
            m.part("loft", 0, 0, -0.02, pitch=-4, pts=rect(0.58, 0.46), prof=[(-0.03, 0), (0, 0.02), (0, 0.045), (-0.015, 0.055), (-0.05, 0.04)], corner=0.12, color=c, mat="paint")
            m.part("loft", 0, 0.24, 0.235, pitch=-74, pts=rect(0.56, 0.42), prof=[(-0.05, -0.02), (-0.015, -0.03), (0, -0.02), (0, 0.01), (-0.03, 0.03)], corner=0.13, color=c, mat="paint")
            m.tube([(0, -0.03, 0.05), (0, 0.0, 0.2), (0, 0.16, 0.26)], 0.024, "#33363a", n=2, seg=6)
            if k < 3:
                m.tube([(0.325, 0.0, 0.1), (0.325, 0.2, 0.1), (0.325, 0.22, 0.06), (0.325, 0.22, -0.16)], 0.016, "#5a5e62", n=2, seg=5)


def metro_bench():
    m = M("metro_bench", "props_metro.txt", "the platform's bench: four moulded seats on a beam")
    seats(m)
    m.slab(0.24, 0.006, 0.3, x=0.98, y=0.508, z=-0.02, rot=14, color="#d8d4c8")   # yesterday's paper
    m.slab(0.18, 0.006, 0.04, x=0.99, y=0.512, z=-0.11, rot=14, color="#2a2a2a")
    return m


def metro_waiting():
    m = M("metro_waiting", "props_metro.txt", "somebody who has waited a little too long for the train, still reading the paper; his hat, his suitcase")
    seats(m)
    B, B2 = "#ddd4bc", "#cfc4a8"
    with m.at(-0.325, 0, 0):
        hip, neck = (0, 0.6, 0.06), (0, 1.17, 0.1)
        spine = [hip, (0, 0.76, 0.12), (0, 0.95, 0.15), (0, 1.08, 0.13), neck]
        m.tube(spine, 0.02, B2, n=3, seg=6)
        for k in range(9):
            t = k / 8.0
            y = 0.64 + 0.52 * t
            z = 0.07 + 0.08 * math.sin(math.pi * min(1.0, t * 1.15) * 0.75)
            m.part("lathe", 0, y, z, pts=[(0.024, -0.017), (0.036, -0.012), (0.036, 0.012), (0.024, 0.017)], seg=6, color=B)
        for k in range(6):   # ribs, round to the breastbone
            y, w = 1.1 - k * 0.055, 0.125 + 0.03 * math.sin((k + 1) / 7.0 * math.pi)
            for s in (-1, 1):
                m.tube([(0.02 * s, y, 0.14), (w * 0.85 * s, y - 0.005, 0.1), (w * s, y - 0.03, 0.02), (w * 0.7 * s, y - 0.055, -0.05), (0.025 * s, y - 0.045, -0.07)], 0.011, B, n=2, seg=4, round=0)
        m.tube([(0, 1.09, -0.055), (0, 0.8, -0.075)], 0.018, B, seg=5)
        m.part("ring", 0, 0.58, 0.05, pitch=20, r=0.1, thick=0.028, tall=0.045, seg=12, color=B)
        for s in (-1, 1):
            m.part("sphere", 0.1 * s, 0.61, 0.07, rx=0.03, ry=0.075, rz=0.06, seg=8, color=B2)
            m.tube([(0.02 * s, 1.12, -0.03), (0.1 * s, 1.15, 0.0), (0.17 * s, 1.13, 0.06)], 0.013, B, n=2, seg=5)
            m.part("sphere", 0.175 * s, 1.11, 0.06, r=0.032, seg=8, color=B)
            m.tube([(0.18 * s, 1.1, 0.06), (0.25 * s, 0.83, 0.02)], 0.017, B, seg=6)
            m.part("sphere", 0.25 * s, 0.82, 0.02, r=0.028, seg=8, color=B2)
            for q in (-0.012, 0.012):
                m.tube([(0.25 * s, 0.82 + q, 0.02), (0.2 * s, 0.86 + q, -0.27)], 0.011, B, seg=5)
            for q in range(3):
                m.tube([(0.2 * s, 0.87 - q * 0.018, -0.27), (0.185 * s, 0.88 - q * 0.018, -0.35), (0.16 * s, 0.875 - q * 0.018, -0.36)], 0.008, B, seg=4, round=0)
            m.part("sphere", 0.1 * s, 0.56, 0.02, r=0.036, seg=8, color=B2)
            m.tube([(0.1 * s, 0.56, 0.02), (0.13 * s, 0.56, -0.38)], 0.02, B, seg=6)
            m.part("sphere", 0.13 * s, 0.55, -0.4, r=0.034, seg=8, color=B2)
            m.tube([(0.13 * s, 0.55, -0.4), (0.13 * s, 0.1, -0.4)], 0.018, B, seg=6, r2=0.014)
            m.tube([(0.16 * s, 0.52, -0.39), (0.155 * s, 0.1, -0.39)], 0.008, B, seg=4, round=0)
            m.part("loft", 0.14 * s, 0.0, -0.46, pts=[(-0.04, 0.11), (0.04, 0.11), (0.05, -0.08), (0.03, -0.15), (-0.03, -0.15), (-0.045, -0.08)], prof=[(0, 0), (0, 0.025), (-0.02, 0.06), (-0.03, 0.075)], corner=0.02, color="#2a2220", mat="paint")   # his shoes
        m.part("shell", 0, 1.4, 0.06, pitch=-14, of="skull_bone")
        m.part("lathe", 0, 1.485, 0.075, pitch=-14, pts=[(0.0, 0.0), (0.215, 0), (0.22, 0.012), (0.135, 0.022), (0.13, 0.08), (0.115, 0.13), (0.06, 0.155), (0, 0.158)], seg=18, color="#2a2a30")
        m.part("lathe", 0, 1.485, 0.075, pitch=-14, pts=[(0.139, 0.02), (0.137, 0.055)], seg=18, color="#6a1a1a")
        m.part("loft", 0, 0.98, -0.088, pitch=-86, pts=[(-0.012, 0.14), (0.012, 0.14), (0.03, -0.12), (0, -0.17), (-0.03, -0.12)], prof=[(0, 0), (0, 0.008)], color="#7a1a1a")   # the tie
        for s in (-1, 1):   # the paper, held open
            with m.at(0, 0.9, -0.38, rot=-14 * s, pitch=16):
                m.slab(0.3, 0.42, 0.008, x=0.15 * s, y=0.02, color="#dcd6c4")
                m.slab(0.24, 0.05, 0.011, x=0.15 * s, y=0.17, color="#262626")
                m.slab(0.13, 0.13, 0.011, x=0.1 * s, y=0.05, color="#7a7870")
                for k in range(4):
                    m.slab(0.24, 0.014, 0.011, x=0.15 * s, y=-0.06 - k * 0.03, color="#8a867a")
    # the suitcase, a sticker from every line
    with m.at(0.72, 0, -0.28, rot=-12):
        m.part("loft", 0, 0.02, 0, pts=rect(0.56, 0.17), prof=[(-0.02, 0), (0, 0.02), (0, 0.37), (-0.02, 0.39)], corner=0.04, color="#6a4424", mat="paint")
        for x in (-0.18, 0.18):
            m.slab(0.04, 0.4, 0.182, x=x, y=0.215, color="#3e2614")
        m.tube([(-0.07, 0.41, 0), (-0.06, 0.45, 0), (0.06, 0.45, 0), (0.07, 0.41, 0)], 0.012, "#2a1a10", n=2, seg=5)
        m.slab(0.11, 0.08, 0.176, x=-0.03, y=0.27, roll=8, color="#d8c890")
        m.slab(0.09, 0.09, 0.176, x=0.06, y=0.14, roll=-14, color="#3a6a8a")
    return m


def metro_rubble():
    m = M("metro_rubble", "props_metro.txt", "a piece of the ceiling that came down: broken slabs with their reinforcement, tiles still on some, dust")
    r = random.Random(17)
    m.part("rock", 0, 0, 0, rx=1.7, ry=0.3, rz=1.55, rough=0.42, cuts=0, freq=3.4, split=3, seed=5, color="#565550")

    def slab(x, y, z, w, d, h, rot, pitch, roll, c, tiles=False, bars=0):
        n = 7
        pts = []
        for k in range(n):
            a = (k + r.uniform(-0.25, 0.25)) / n * 2 * math.pi
            q = r.uniform(0.82, 1.0) / max(abs(math.cos(a)), abs(math.sin(a)))
            pts.append((math.cos(a) * q * w / 2, math.sin(a) * q * d / 2))
        with m.at(x, y, z, rot=rot, pitch=pitch, roll=roll):
            m.part("loft", pts=pts, prof=[(-0.07, -h / 2), (0.0, -h * 0.2), (-0.03, h * 0.25), (-0.01, h / 2 - 0.02), (-0.03, h / 2)], crease=20, color=c)
            if tiles:   # the platform's white tiles, some gone
                for i in range(-2, 3):
                    for k in range(-2, 3):
                        px, pz = i * 0.17, k * 0.17
                        if abs(px) < w * 0.33 and abs(pz) < d * 0.33 and r.random() < 0.8:
                            m.slab(0.155, 0.016, 0.155, x=px, y=h / 2 + 0.006, z=pz, color=tint("#a9ada6", r.uniform(0.86, 1.04)))
            for k in range(bars):
                a = r.uniform(-0.5, 0.5) + (math.pi if k % 2 else 0)
                e = (math.cos(a) * w * 0.42, math.sin(a) * d * 0.42)
                q = r.uniform(0.3, 0.6)
                m.tube([(e[0] * 0.6, 0, e[1] * 0.6), (e[0] * 1.15, 0.01, e[1] * 1.15), (e[0] * (1.15 + q * 0.5), r.uniform(0.05, 0.25), e[1] * (1.15 + q)), (e[0] * (1.15 + q), r.uniform(0.15, 0.5), e[1] * (1.2 + q) + r.uniform(-0.1, 0.1))],
                       0.014, "#7e4326", n=3, seg=5)

    slab(-0.15, 0.78, 0.5, 1.75, 1.45, 0.32, 20, -34, 8, "#6c6d67", tiles=True, bars=3)
    slab(0.72, 0.6, -0.4, 1.55, 1.3, 0.34, 75, 20, -30, "#61625c", bars=3)
    slab(-0.92, 0.52, -0.5, 1.45, 1.2, 0.34, 130, -26, 20, "#686962", tiles=True, bars=2)
    slab(1.1, 0.42, 0.7, 1.15, 1.0, 0.3, 40, 32, 16, "#5b5c56", bars=2)
    slab(-1.15, 0.34, 0.7, 1.05, 0.85, 0.28, 200, 14, -20, "#62635d", tiles=True)
    slab(0.05, 1.3, 0.0, 1.25, 1.0, 0.3, 310, 14, 24, "#70716b", bars=3)
    slab(0.1, 0.34, -1.15, 1.0, 0.8, 0.28, 15, -24, -10, "#61625c", tiles=True)
    for k in range(13):
        a, q = r.uniform(0, 6.28), r.uniform(1.0, 1.75)
        s = r.uniform(0.09, 0.22)
        m.part("rock", math.cos(a) * q, s * 0.4, math.sin(a) * q, r=s, cuts=7, rough=0.06, split=1, seed=40 + k, color=tint("#686962", r.uniform(0.8, 1.12)))
    for k in range(8):
        a, q = r.uniform(0, 6.28), r.uniform(0.9, 1.7)
        m.slab(0.15, 0.016, 0.15, x=math.cos(a) * q, y=0.12, z=math.sin(a) * q, rot=r.uniform(0, 90), roll=r.uniform(-20, 20), color="#a5a9a2")
    # a lamp that hung there, its tube out
    with m.at(0.95, 0.5, -1.15, rot=-28, pitch=8, roll=-12):
        m.slab(1.1, 0.05, 0.16, color="#8e9292")
        m.tube([(-0.5, -0.04, 0), (0.5, -0.04, 0)], 0.018, "#e8ecec", seg=6)
    m.tube([(0.3, 1.45, 0.1), (0.6, 1.55, 0.3), (0.95, 1.1, 0.6), (1.35, 0.6, 0.95), (1.6, 0.12, 1.1)], 0.013, "#141414", n=3, seg=4, round=0)
    return m


# --- the pavement and the fair -----------------------------------------------------------------------------------------

def newsstand():
    m = M("newsstand", "props_downtown.txt", "a news-stand: panelled walls, magazines on the slope below its hatch, a striped awning, NEWS in lights,\n"
          "bundles of The Grim Reader and its headline board")
    r = random.Random(8)
    GREEN, GOLD = "#28493a", "#c8a040"
    m.box(3.0, 0.12, 2.0, y=0.06, color="#4a4a4a")
    m.block(2.9, 2.2, 1.9, y=0.12, corner=0.08, color=GREEN, mat="paint")
    for s in (-1, 1):   # panels and a poster on either end, a door behind
        for z in (-0.45, 0.45):
            m.box(0.03, 1.5, 0.72, x=1.455 * s, y=1.2, z=z, color=tint(GREEN, 1.25))
        m.slab(0.02, 0.9, 0.56, x=1.476 * s, y=1.35, z=0.45, color="#e8e0cc")
        m.slab(0.022, 0.36, 0.44, x=1.48 * s, y=1.48, z=0.45, color="#8a1a14")
        m.slab(0.022, 0.05, 0.4, x=1.48 * s, y=1.18, z=0.45, color="#2a2a2a")
        m.slab(0.022, 0.05, 0.3, x=1.48 * s, y=1.08, z=0.45, color="#5a5a5a")
    m.box(0.8, 1.85, 0.04, x=-0.5, y=1.06, z=0.96, color=tint(GREEN, 0.75))
    m.part("sphere", -0.2, 1.05, 0.99, r=0.03, seg=6, color=GOLD)
    m.box(1.1, 1.4, 0.03, x=0.75, y=1.2, z=0.955, color=tint(GREEN, 1.25))
    # the hatch with its light, magazines hanging in it, sweets and cigarettes
    m.slab(2.5, 1.06, 0.04, y=1.6, z=-0.95, color="#16201c")
    m.slab(2.38, 0.94, 0.04, y=1.6, z=-0.96, color="#fff0d0", emit=0.4)
    cover = ("#c83c34", "#345cae", "#e0b83c", "#3a8a54", "#d87a3a", "#7a3a8a", "#e8e4d8", "#1f1f22")
    for k in range(9):
        c = r.choice(cover)
        m.slab(0.2, 0.27, 0.012, x=-1.05 + k * 0.262, y=1.88, z=-0.99, roll=r.uniform(-3, 3), color=c)
        m.slab(0.17, 0.05, 0.016, x=-1.05 + k * 0.262, y=1.97, z=-0.99, color="#f0ece0" if c != "#e8e4d8" else "#a01a14")
    m.tube([(-1.2, 2.035, -0.99), (1.2, 2.035, -0.99)], 0.008, "#8a8e92", seg=4, round=0)
    m.part("sphere", 0.55, 1.56, -0.97, r=0.11, rz=0.06, seg=10, color="#c89a78")   # the man inside: a head, a cap, a coat
    m.part("dome", 0.55, 1.6, -0.97, r=0.125, ry=0.08, rz=0.08, seg=10, color="#3a4a5a")
    m.part("sphere", 0.55, 1.24, -0.95, rx=0.24, ry=0.24, rz=0.08, seg=10, color="#4a4238")
    m.box(2.7, 0.06, 0.4, y=1.1, z=-1.1, color="#7a5636")
    with m.at(0, 0.74, -1.32, pitch=34):   # the slope: three rows of covers
        m.box(2.7, 0.86, 0.04, z=0.03, color="#1f3a2e")
        for i in range(3):
            m.slab(2.66, 0.035, 0.05, y=-0.38 + i * 0.27, z=-0.01, color="#7a5636")
            for k in range(11):
                c = r.choice(cover)
                x, y = -1.21 + k * 0.242, -0.25 + i * 0.27
                m.slab(0.19, 0.24, 0.02, x=x, y=y, z=-0.005 - 0.004 * (k % 2), color=c)
                m.slab(0.16, 0.045, 0.024, x=x, y=y + 0.08, z=-0.006 - 0.004 * (k % 2), color="#f0ece0" if c != "#e8e4d8" else "#a01a14")
                m.slab(0.11, 0.09, 0.024, x=x, y=y - 0.03, z=-0.006 - 0.004 * (k % 2), color=tint(r.choice(cover), 0.7))
    m.slab(2.7, 0.5, 0.05, y=0.34, z=-1.05, color=tint(GREEN, 0.8))
    # the roof from above: standing seams, a rim, a lamp's box; the awning, the sign
    m.block(3.2, 0.12, 2.24, y=2.32, z=0.0, corner=0.06, edge=0.03, color=tint(GREEN, 0.72))
    m.side([(-1.08, 0), (1.08, 0), (0.2, 0.28), (-0.2, 0.28)], -1.55, 1.55, y=2.44, color=tint(GREEN, 0.95), mat="paint")
    for k in range(9):
        x = -1.44 + k * 0.36
        for s in (-1, 1):
            m.slab(0.03, 0.03, 0.92, x=x, y=2.59, z=0.64 * s, pitch=17.6 * s, color=tint(GREEN, 1.3))
    m.box(3.14, 0.05, 0.44, y=2.735, color=tint(GREEN, 1.15))
    for k in range(8):
        x = -1.4 + k * 0.4
        c = "#8e1c24" if k % 2 == 0 else "#e6dcc4"
        m.slab(0.4, 0.025, 0.86, x=x, y=2.2, z=-1.48, pitch=-20, color=c)
        m.part("loft", x, 2.05, -1.885, pitch=-90, pts=[(-0.2, 0.02), (0.2, 0.02), (0.18, -0.08), (0.09, -0.13), (-0.09, -0.13), (-0.18, -0.08)], prof=[(0, -0.01), (0, 0.01)], color=c)
    for s in (-1, 1):
        m.tube([(1.5 * s, 1.75, -0.96), (1.5 * s, 2.02, -1.82)], 0.016, "#8a8e92", seg=5)
    m.box(1.7, 0.44, 0.1, y=2.76, z=-0.98, color="#17191c")
    m.text("NEWS", 0, 2.76, -1.05, 0.28, "#ffd050", emit=0.95, bold=0.09)
    m.slab(1.66, 0.025, 0.03, y=2.965, z=-1.03, color="#ffd050", emit=0.7)
    m.slab(1.66, 0.025, 0.03, y=2.555, z=-1.03, color="#ffd050", emit=0.7)
    # the headline board, the bundles
    with m.at(1.95, 0, -1.4, rot=-20):
        for s in (-1, 1):
            with m.at(0, 0.5, 0.13 * s, pitch=-13 * s):
                m.box(0.66, 1.02, 0.03, color="#5a3e26")
                m.slab(0.58, 0.9, 0.034, color="#efe9da")
                m.slab(0.5, 0.2, 0.038, y=0.3, color="#161616")
                m.slab(0.5, 0.07, 0.038, y=0.12, color="#b01a14")
                m.slab(0.42, 0.07, 0.038, y=0.0, color="#b01a14")
                m.slab(0.5, 0.2, 0.038, y=-0.2, color="#8a8478")
    for x, y, z, rot in ((-1.85, 0, -1.1, 4), (-1.82, 0.27, -1.08, -9), (-1.86, 0.54, -1.1, 14), (-1.3, 0, -1.55, 28)):
        with m.at(x, y, z, rot=rot):
            for k in range(4):
                m.slab(0.46 + 0.02 * (k % 2), 0.062, 0.34 + 0.015 * ((k + 1) % 2), y=0.034 + k * 0.065, x=r.uniform(-0.01, 0.01), color=tint("#d6d0be", r.uniform(0.88, 1.06)))
            m.slab(0.4, 0.004, 0.07, y=0.267, z=-0.1, color="#1a1a1a")
            m.slab(0.18, 0.004, 0.13, x=-0.1, y=0.267, z=0.05, color="#6a665c")
            m.slab(0.02, 0.268, 0.365, y=0.136, color="#8a6a3a")
            m.slab(0.49, 0.268, 0.02, y=0.136, color="#8a6a3a")
    return m


def bus_stop():
    m = M("bus_stop", "props_downtown.txt", "a bus shelter: glass between steel posts under a curved roof, a slatted bench, Graves' advertisement in its lit frame,\n"
          "the stop's sign, a timetable, a bin", "")
    r = random.Random(2)
    STEEL, GLASS = "#2c2e32", "#6d8c9a"
    m.part("loft", pts=rect(4.5, 2.1), prof=[(0, 0), (0, 0.1), (-0.03, 0.12)], corner=0.1, color="#66666a")
    for x in (-1.5, -0.75, 0, 0.75, 1.5):
        m.slab(0.02, 0.004, 2.0, x=x, y=0.121, color="#4e4e52")
    m.slab(4.4, 0.006, 0.12, y=0.122, z=-0.86, color="#c8a828")
    for x in (-2.0, 2.0):
        for z in (0.75, -0.6):
            m.box(0.08, 2.45, 0.08, x=x, y=1.33, z=z, color=STEEL)
            m.box(0.18, 0.03, 0.18, x=x, y=0.135, z=z, color="#3e4044")
    # the back: three panes in frames, a broken one, white dots so that no bird dies
    for k in range(3):
        x = -1.31 + k * 1.31
        m.slab(1.22, 1.78, 0.02, x=x, y=1.3, z=0.75, color=GLASS, mat="glass")
        for q in range(9):
            m.slab(0.05, 0.05, 0.026, x=x - 0.52 + q * 0.13, y=1.5, z=0.75, rot=0, color="#dfe6e8")
        if k < 2:
            m.box(0.05, 1.95, 0.06, x=x + 0.655, y=1.27, z=0.75, color=STEEL)
    for a in range(0, 360, 40):
        m.tube([(0.2, 1.05, 0.736), (0.2 + math.cos(a * D) * r.uniform(0.2, 0.4), 1.05 + math.sin(a * D) * r.uniform(0.2, 0.4), 0.736)], 0.004, "#e8f0f2", seg=3, round=0)
    m.box(4.0, 0.06, 0.06, y=0.36, z=0.75, color=STEEL)
    m.box(4.0, 0.06, 0.06, y=2.24, z=0.75, color=STEEL)
    m.slab(0.02, 1.78, 1.2, x=-2.0, y=1.3, z=0.08, color=GLASS, mat="glass")
    for y in (0.36, 2.24):
        m.box(0.06, 0.06, 1.3, x=-2.0, y=y, z=0.08, color=STEEL)
    m.slab(0.44, 0.62, 0.03, x=-1.45, y=1.62, z=0.725, color="#f0ece0")   # the timetable: one bus, long gone
    m.slab(0.38, 0.09, 0.034, x=-1.45, y=1.86, z=0.722, color="#1a3a6a")
    for k in range(7):
        m.slab(0.36, 0.015, 0.034, x=-1.45, y=1.76 - k * 0.055, z=0.722, color="#8a8a86")
    # the roof: a shallow arch, glass between ribs, a gutter
    arc = lambda t, h: (-0.9 + 2.0 * t, 2.46 + h + 0.26 * math.sin(math.pi * (0.08 + 0.84 * t)))
    m.side([arc(t / 8.0, 0.05) for t in range(9)] + [arc(1.0, 0.0), arc(0.5, -0.02), arc(0.0, 0.0)], -2.15, 2.15, color="#52707e", mat="glass", crease=40)
    for x in (-2.18, -1.09, 0.0, 1.09, 2.18):
        m.tube([(x, arc(t / 8.0, 0.045)[1], arc(t / 8.0, 0)[0]) for t in range(9)], 0.04, STEEL, seg=5)
    for t, y in ((0.0, 0.03), (1.0, 0.03)):
        m.box(4.42, 0.09, 0.09, y=arc(t, y)[1], z=arc(t, 0)[0], color=STEEL)
    m.part("leaves", 0.7, 2.79, 0.3, rx=0.5, ry=0.015, rz=0.35, n=22, size=0.11, flat=0.1, core=0, seed=3, color="#7a5a2a", col2="#a07a34")
    m.slab(3.6, 0.03, 0.05, y=2.42, z=-0.1, color="#f4f0e0", emit=0.7)   # a strip light under it
    # the bench
    for z in (0.32, 0.43, 0.54):
        m.box(2.5, 0.035, 0.09, x=-0.1, y=0.56, z=z, color=tint("#7a5434", r.uniform(0.9, 1.12)))
    for x in (-1.2, -0.1, 1.0):
        m.tube([(x, 0.12, 0.44), (x, 0.52, 0.44)], 0.03, "#5a5e62", seg=7)
        m.slab(0.05, 0.03, 0.34, x=x, y=0.53, z=0.43, color="#5a5e62")
    # the lit frame at the end: a coffin, ONE WAY
    m.side(rect(1.36, 1.94, 0.08, 1.2), 1.96, 2.14, edge=0.02, corner=0.06, color=STEEL)
    for x, face in ((2.148, "right"), (1.952, "left")):
        s = 1 if face == "right" else -1
        m.side(rect(1.2, 1.76, 0.08, 1.2), x - 0.006, x + 0.006, color="#f0e8d4", emit=0.6)
        m.part("loft", x + 0.01 * s, 1.24, 0.08, rot=90, pitch=-90, pts=[(-0.17, 0.4), (0.17, 0.4), (0.25, 0.14), (0.17, -0.42), (-0.17, -0.42), (-0.25, 0.14)], prof=[(0, -0.006), (0, 0.006)], color="#4a2a18")
        m.slab(0.014, 0.3, 0.04, x=x + 0.012 * s, y=1.32, z=0.08, color="#c8a040")
        m.slab(0.014, 0.04, 0.18, x=x + 0.012 * s, y=1.38, z=0.08, color="#c8a040")
        m.text("GRAVES", x + 0.012 * s, 1.9, 0.08, 0.17, "#8a1a14", face=face, bold=0.09)
        m.slab(0.014, 0.05, 0.8, x=x + 0.012 * s, y=0.6, z=0.08, color="#1a1a1a")
        m.slab(0.014, 0.04, 0.5, x=x + 0.012 * s, y=0.5, z=0.08, color="#5a5a5a")
    # the stop's sign on its pole, a bin
    m.tube([(-1.5, 0.12, -0.92), (-1.5, 2.98, -0.92)], 0.035, "#7a7e82", seg=8)
    m.part("lathe", -1.5, 2.72, -0.92, pitch=90, pts=[(0, -0.02), (0.28, -0.02), (0.3, -0.01), (0.3, 0.01), (0.28, 0.02), (0, 0.02)], seg=24, color="#e0b820")
    for s in (-1, 1):
        z = -0.92 + 0.024 * s
        m.slab(0.3, 0.17, 0.008, x=-1.5, y=2.74, z=z, color="#1a3a6a")
        for k in range(3):
            m.slab(0.075, 0.07, 0.01, x=-1.6 + k * 0.1, y=2.765, z=z, color="#e8e4d4")
        for x in (-1.6, -1.41):
            m.part("disc", x, 2.65, z, pitch=90, r=0.035, h=0.01, seg=10, color="#1a3a6a")
    m.slab(0.3, 0.4, 0.02, x=-1.5, y=1.6, z=-0.965, color="#f0ece0")
    m.slab(0.26, 0.07, 0.024, x=-1.5, y=1.74, z=-0.965, color="#1a3a6a")
    m.part("lathe", 1.6, 0.12, -0.7, pts=[(0, 0), (0.17, 0), (0.19, 0.03), (0.19, 0.6), (0.2, 0.62), (0.2, 0.7), (0.16, 0.72), (0.16, 0.6), (0, 0.6)], seg=16, color="#3a5a44", mat="paint")
    return m


def ticket_booth():
    m = M("ticket_booth", "props_fairground.txt", "the fair's ticket booth: striped panels, a brass grille over the counter, a tent for a roof with a string of bulbs, a pennant")
    RED, CREAM, GOLD, BLUE = "#c0282a", "#ece2cc", "#d0a040", "#285ab0"
    m.part("loft", pts=rect(2.4, 2.0), prof=[(0, 0), (0, 0.16), (-0.04, 0.2)], corner=0.12, color="#5a4632")
    m.block(2.1, 2.44, 1.7, y=0.18, corner=0.08, color=CREAM)
    for k in range(5):   # stripes, turned mouldings between
        x = -0.84 + k * 0.42
        for z in (-0.86, 0.86):
            m.slab(0.21, 1.4 if (z > 0 or abs(x) > 0.7) else 0.42, 0.03, x=x, y=1.84 if (z > 0 or abs(x) > 0.7) else 2.33, z=z, color=RED)
    for k in range(4):
        z = -0.63 + k * 0.42
        for x in (-1.06, 1.06):
            m.slab(0.03, 1.4, 0.21, x=x, y=1.84, z=z, color=RED)
    m.part("loft", 0, 0.2, 0, pts=rect(2.16, 1.76), prof=[(0, 0), (0, 0.84), (0.03, 0.88), (0.03, 0.93), (0, 0.95)], corner=0.09, color=BLUE, mat="paint")   # the wainscot
    for x in (-0.7, 0.0, 0.7):
        for z in (-0.89, 0.89):
            m.part("loft", x, 0.62, z, pitch=-90, pts=[(0, 0.27), (0.24, 0), (0, -0.27), (-0.24, 0)], prof=[(-0.02, -0.015), (0, 0), (-0.02, 0.015)], color=GOLD)
    for x in (-1.09, 1.09):
        for z in (-0.44, 0.44):
            m.part("loft", x, 0.62, z, rot=90, pitch=-90, pts=[(0, 0.27), (0.24, 0), (0, -0.27), (-0.24, 0)], prof=[(-0.02, -0.015), (0, 0), (-0.02, 0.015)], color=GOLD)
        for z in (-0.86, 0.86):
            m.part("lathe", x * 0.985, 1.15, z, pts=[(0.05, 0), (0.05, 0.08), (0.03, 0.12), (0.045, 0.6), (0.03, 1.1), (0.05, 1.16), (0.05, 1.3)], seg=8, color=GOLD, mat="paint")
    # the window: light, a grille, a mouth for the money, the counter
    m.slab(1.34, 1.0, 0.05, y=1.66, z=-0.86, color="#6a4a24")
    m.slab(1.2, 0.86, 0.05, y=1.66, z=-0.87, color="#ffdc94", emit=0.55)
    m.part("sphere", 0, 1.72, -0.89, r=0.13, rz=0.05, seg=10, color="#c89a78")   # somebody sells them
    m.part("dome", 0, 1.78, -0.89, r=0.14, ry=0.1, rz=0.07, seg=10, color="#8a1a1a")
    m.part("sphere", 0, 1.4, -0.88, rx=0.26, ry=0.22, rz=0.05, seg=10, color="#2a3a6a")
    for k in range(9):
        x = -0.54 + k * 0.135
        m.tube([(x, 1.5 if abs(x) < 0.2 else 1.24, -0.93), (x, 2.08, -0.93)], 0.011, GOLD, seg=5, round=0, mat="metal")
    m.tube([(-0.6, 1.94, -0.93), (0.6, 1.94, -0.93)], 0.013, GOLD, seg=5, round=0, mat="metal")
    m.tube([(-0.21, 1.24, -0.93), (-0.21, 1.42, -0.93), (-0.12, 1.5, -0.93), (0.12, 1.5, -0.93), (0.21, 1.42, -0.93), (0.21, 1.24, -0.93)], 0.014, GOLD, n=2, seg=5, round=0, mat="metal")
    m.box(1.5, 0.06, 0.36, y=1.19, z=-1.02, color="#7a5230")
    for s in (-1, 1):
        m.side([(-1.14, 1.16), (-0.88, 1.16), (-0.88, 0.92)], 0.6 * s - 0.03, 0.6 * s + 0.03, color=GOLD)
    m.part("lathe", 0.42, 1.22, -1.05, pitch=0, pts=[(0, 0), (0.07, 0), (0.07, 0.03), (0.03, 0.03), (0.03, 0.05), (0.07, 0.05), (0.07, 0.08), (0, 0.08)], seg=12, color="#e8843a")   # a roll of tickets
    m.slab(0.05, 0.004, 0.2, x=0.42, y=1.222, z=-1.12, color="#e8843a")
    # the sign, standing on the roof's edge where one sees it from above
    with m.at(0, 3.06, -1.36, pitch=16):
        m.part("loft", pitch=-90, pts=[(-1.0, -0.22), (1.0, -0.22), (1.0, 0.18), (0.5, 0.27), (0, 0.33), (-0.5, 0.27), (-1.0, 0.18)], prof=[(-0.01, -0.04), (0, -0.03), (0, 0.03), (-0.01, 0.04)], color="#7a1418", mat="paint")
        m.text("TICKETS", 0, 0.0, -0.055, 0.26, "#ffd860", emit=0.95, bold=0.09)
        for k in range(11):
            x = -0.9 + k * 0.18
            for y in (-0.18, 0.285 - 0.15 * abs(x)):
                m.part("sphere", x, y, -0.045, r=0.022, seg=6, color="#fff0b0", emit=0.9)
    for s in (-1, 1):
        m.tube([(0.8 * s, 2.62, -1.2), (0.8 * s, 3.0, -1.33)], 0.025, GOLD, seg=5, round=0)
    # the roof: twelve gores, a scalloped hem, bulbs, a ball and the pennant
    m.part("lathe", 0, 2.6, 0, pts=[(0, 0), (1.3, 0), (1.34, 0.02), (1.34, 0.05), (1.28, 0.06)], seg=24, color=GOLD)
    m.part("canvas", 0, 3.235, 0, r=1.56, r2=0.1, h=1.05, gores=12, sag=0.12, hem=0.16, color=RED, col2=CREAM)
    for k in range(12):
        a = k * 30 * D
        m.part("sphere", math.cos(a) * 1.58, 2.72, math.sin(a) * 1.58, r=0.04, seg=6, color=("#fff0b0", "#ff8a5a", "#8ad0ff")[k % 3], emit=0.85)
    m.part("lathe", 0, 3.74, 0, pts=[(0.12, 0), (0.12, 0.05), (0.05, 0.08), (0.09, 0.14), (0.1, 0.19), (0.07, 0.25), (0.025, 0.28), (0.02, 0.76), (0, 0.78)], seg=12, color=GOLD, mat="metal")
    m.part("loft", 0, 4.2, 0, pitch=-90, pts=[(0.02, 0.0), (0.6, 0.13), (0.02, 0.27)], prof=[(0, -0.008), (0, 0.008)], color="#ffd030")
    return m


def grandstand():
    m = M("grandstand", "props_common.txt", "28 m stand, steps rising away from the road: three blocks of seats with aisles between them, a crowd of fans and mourners\n"
          "(part crowd: they cheer in the shader), a cantilevered sheet roof with floodlights and the sponsor's name on it, steel and cladding behind,\n"
          "the flags on top", "lamp=1")
    r = random.Random(28)
    CON, STEEL = "#7d7972", "#3a3b40"
    blocks = ((-9.3, 8.6, 16), (0.0, 8.2, 15), (9.3, 8.6, 16))
    seat = (("#7a1a1c", "#8a2022"), ("#2a2b31", "#34353c"))
    for i in range(7):
        y, z = 0.6 + 0.62 * i, -4.4 + 1.2 * i
        c = tint(CON, 1.0 if i % 2 else 1.07)
        m.slab(28, 0.62 if i else 0.6, 1.22 if i < 6 else 1.6, y=y - (0.31 if i else 0.3), z=z + (0 if i < 6 else 0.19), color=c)
        m.slab(28, 0.03, 0.05, y=y - 0.012, z=z - 0.6, color="#a8a49a")   # the step's worn edge
        for k, (x, w, n) in enumerate(blocks):
            m.part("crowd", x, y, z, n=n, w=w, d=0.16, seated=0.75, fill=0.88 if i < 5 else 0.6, seed=11 + i * 3 + k)
            m.slab(w, 0.05, 0.36, x=x, y=y + 0.4, z=z + 0.34, color=seat[i % 2][0])
            m.slab(w - 0.3, 0.36, 0.05, x=x, y=y + 0.2, z=z + 0.4, color="#24252a")
            for q in range(n):
                if r.random() < 0.03:
                    continue   # one that was thrown
                m.slab(w / n * 0.84, 0.3, 0.035, x=x - w / 2 + (q + 0.5) * w / n, y=y + 0.62, z=z + 0.545, pitch=9, color=seat[i % 2][1] if r.random() > 0.1 else "#b8b0a0")
        for x in (-4.55, 4.55):   # the aisles: half steps with a yellow edge
            if i:
                m.slab(0.86, 0.31, 0.4, x=x, y=y - 0.465, z=z - 0.79, color="#8a867e")
                m.slab(0.86, 0.012, 0.06, x=x, y=y - 0.304, z=z - 0.96, color="#d0a420")
            m.slab(0.86, 0.012, 0.06, x=x, y=y + 0.007, z=z - 0.57, color="#d0a420")
    for x in (-4.55, 4.55):
        m.tube([(x, 0.6, -4.6), (x, 1.55, -4.6), (x, 1.55 + 0.62 * 6.2, -4.6 + 1.2 * 6.2)], 0.028, "#c8c4b8", seg=5)
        for i in (2, 4, 6):
            m.tube([(x, 0.6 + 0.62 * i, -4.6 + 1.2 * i), (x, 1.55 + 0.62 * i, -4.6 + 1.2 * i)], 0.022, "#c8c4b8", seg=5, round=0)
    # the parapet with its boards, a rail on top
    m.box(28.4, 1.05, 0.22, y=0.525, z=-5.15, color="#5e5a54")
    m.box(28.4, 0.06, 0.32, y=1.07, z=-5.15, color="#78746c")
    m.tube([(-14.1, 1.42, -5.12), (14.1, 1.42, -5.12)], 0.028, "#b8b4aa", seg=5)
    for k in range(13):
        m.tube([(-14.1 + k * 2.35, 1.08, -5.12), (-14.1 + k * 2.35, 1.42, -5.12)], 0.022, "#b8b4aa", seg=5, round=0)
    boards = (("#7a1414", "#efe9da", "GRAVES"), ("#efe9da", "#121214", "COLD"), ("#121214", "#d8b040", "RIP"), ("#d8b040", "#121214", "GRAVES AIR"), ("#7a1414", "#efe9da", "LAST ONE"), ("#efe9da", "#7a1414", "ROT"), ("#121214", "#efe9da", "NEWS"))
    for k, (c, ink, word) in enumerate(boards):
        x = -12 + k * 4
        m.box(3.5, 0.72, 0.05, x=x, y=0.6, z=-5.28, color=c)
        m.text(word, x, 0.6, -5.315, 0.34, ink, bold=0.085)
    # the ends: a stepped wall in panels, a rail up the slope
    for s in (-1, 1):
        m.side([(-5.0, 0), (4.4, 0), (4.4, 6.3), (3.0, 5.6), (-5.0, 1.0)], 14.0 * s - 0.13, 14.0 * s + 0.13, color="#625e57", crease=20)
        for z in (-3.0, -1.0, 1.0, 3.0):
            h = 1.0 + (z + 5.0) * 0.575 - 0.12
            m.slab(0.04, h, 0.05, x=14.14 * s, y=h / 2, z=z, color="#4a4741")
        m.tube([(14.0 * s, 1.95, -4.95), (14.0 * s, 6.5, 2.95), (14.0 * s, 7.2, 4.3)], 0.03, "#b8b4aa", seg=5)
        for z in (-4.95, -3.0, -1.0, 1.0, 2.95):
            y = 1.0 + (z + 5.0) * 0.575
            m.tube([(14.0 * s, y, z), (14.0 * s, y + 0.95, z)], 0.024, "#b8b4aa", seg=5, round=0)
    # behind: a concrete foot with doors, cladding in ribs above it, columns, braces, downpipes
    m.slab(28.2, 2.5, 0.3, y=1.25, z=4.25, color="#5a5650")
    m.slab(28.2, 3.95, 0.12, y=4.45, z=4.3, color="#4a4e54")
    for k in range(56):
        m.slab(0.16, 3.9, 0.05, x=-13.86 + k * 0.504, y=4.45, z=4.375, color="#5a5f66" if (k // 14) % 2 == 0 else "#6a2020")
    m.slab(28.3, 0.16, 0.24, y=2.5, z=4.36, color="#2e2f33")
    m.slab(28.3, 0.16, 0.24, y=6.42, z=4.3, color="#2e2f33")
    for x in (-7.7, 0.0, 7.7):
        m.slab(2.0, 2.1, 0.06, x=x, y=1.05, z=4.4, color="#131416")
        m.slab(2.2, 0.12, 0.12, x=x, y=2.16, z=4.42, color="#8a867e")
        m.slab(0.7, 0.2, 0.05, x=x, y=2.34, z=4.44, color="#40d070", emit=0.7)
        for q in (-1, 1):
            m.slab(0.94, 2.0, 0.04, x=x + 1.4 * q, y=1.0, z=4.46, rot=14 * q, color="#6a2222")
    cols = (-13.8, -10.8, -4.6, 4.6, 10.8, 13.8)
    for x in cols:
        m.box(0.24, 7.7, 0.28, x=x, y=3.85, z=4.52, color=STEEL)
        # the roof's cantilever: a top and a bottom chord, posts and diagonals between them
        m.tube([(x, 7.7, 4.45), (x, 7.4, 0.75)], 0.07, STEEL, seg=5)
        m.tube([(x, 6.5, 4.5), (x, 7.34, 0.8)], 0.055, STEEL, seg=5)
        m.tube([(x, 7.62, 3.7), (x, 6.86, 3.0), (x, 7.52, 2.4), (x, 7.08, 1.9), (x, 7.44, 1.4)], 0.035, STEEL, seg=4, round=0)
    for a, b in zip(cols, cols[1:]):
        if b - a > 6.5:
            continue
        m.tube([(a, 2.7, 4.6), (b, 6.3, 4.6)], 0.04, "#55575d", seg=5, round=0)
        m.tube([(b, 2.7, 4.6), (a, 6.3, 4.6)], 0.04, "#55575d", seg=5, round=0)
    for x in (-12.3, 12.3):
        m.tube([(x, 0.1, 4.55), (x, 7.5, 4.55)], 0.06, "#7a7e82", seg=6)
    # the roof as one sees it from above: sheet in two colours, its ribs, a gutter, the edge
    with m.at(0, 7.75, 2.5, pitch=-5):
        m.slab(29, 0.2, 3.8, color="#2a2a2e")
        for k in range(8):
            c = "#7a1616" if k % 2 == 0 else "#bdb49e"
            x = -12.25 + k * 3.5
            m.slab(3.48, 0.05, 3.72, x=x, y=0.115, color=c)
            for q in range(6):
                m.slab(0.07, 0.045, 3.72, x=x - 1.45 + q * 0.58, y=0.152, color=tint(c, 1.16))
        m.box(29.2, 0.26, 0.12, y=0.02, z=-1.92, color="#8a8478")
        m.box(29.2, 0.14, 0.2, y=0.06, z=1.95, color="#55575d")
    for x in (-11.4, -3.8, 3.8, 11.4):   # floodlights under the edge
        with m.at(x, 7.2, 0.72, pitch=-28):
            m.box(1.7, 0.4, 0.22, color="#26272b")
            for q in (-0.52, 0.0, 0.52):
                m.slab(0.44, 0.3, 0.02, x=q, z=-0.12, color="#fff4dc", emit=0.9)
        m.tube([(x, 7.46, 0.85), (x, 7.22, 0.78)], 0.03, STEEL, seg=5, round=0)
    m.part("light", 0, 7, 0.4, r=0.15, color="#fff0d8")
    m.part("banner", 0, 7.99, 2.5, pitch=-5, w=22.4, h=2.8, ad="sponsor")
    for x, c in ((-13.6, "#8a1818"), (-4.6, "#e6dcc2"), (4.6, "#18181a"), (13.6, "#d8a830")):
        m.tube([(x, 7.7, 4.2), (x, 10.95, 4.2)], 0.045, "#8a8c90", seg=6)
        m.part("sphere", x, 10.98, 4.2, r=0.08, seg=8, color="#d0a840")
        s = 1 if x < 0 else -1
        m.slab(1.4, 0.9, 0.03, x=x + 0.75 * s, y=10.4, z=4.2, color=c, group="flag", pole="%g,4.2" % x, flutter=0.8)
    return m


ALL = (_belly, scrap_pile, crane_magnet, piece_crane, engine_block, brk_hedge, brk_hedge_rest, chk_leaf, cargo_pod, coffin_pallet, gas_pump, metro_kiosk, metro_gates, ticket_machine, vending,
       metro_bench, metro_waiting, metro_rubble, newsstand, bus_stop, ticket_booth, grandstand)


def main():
    want = sys.argv[1:]
    for f in ALL:
        if not want or f.__name__ in want:
            f().write()


if __name__ == "__main__":
    main()
