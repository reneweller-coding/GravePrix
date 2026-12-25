"""What the landmarks are built with (tools/props_marks.py): the Forge's parts with frames, groups that move, lattice
masts, railings, roofs, windows, and a few things most of them need."""
import math
import os
import random
import sys
from contextlib import contextmanager

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from props_details import FONT, M, app, num, rect, tint   # noqa: E402

FONT.setdefault(":", [[(2, 1), (2, 1.6)], [(2, 4), (2, 4.6)]])
FONT.setdefault(".", [[(1.8, 0), (2.2, 0)]])
FONT.setdefault("!", [[(2, 6), (2, 2)], [(2, 0.5), (2, 0)]])
FONT.setdefault("-", [[(1, 3), (3, 3)]])
FONT.setdefault("$", [[(4, 5), (0, 5), (0, 3), (4, 3), (4, 1), (0, 1)], [(2, 6), (2, 0)]])
FONT.setdefault("Z", [[(0, 6), (4, 6), (0, 0), (4, 0)]])
FONT.setdefault("F", [[(4, 6), (0, 6), (0, 0)], [(0, 3), (3, 3)]])
FONT.setdefault("H", [[(0, 0), (0, 6)], [(4, 0), (4, 6)], [(0, 3), (4, 3)]])
FONT.setdefault("J", [[(4, 6), (4, 1), (3, 0), (1, 0), (0, 1)]])
FONT.setdefault("M", [[(0, 0), (0, 6), (2, 3), (4, 6), (4, 0)]])
FONT.setdefault("Q", [[(1, 0), (0, 1), (0, 5), (1, 6), (3, 6), (4, 5), (4, 1), (3, 0), (1, 0)], [(2.6, 1.6), (4, 0)]])
FONT.setdefault("Y", [[(0, 6), (2, 3), (4, 6)], [(2, 3), (2, 0)]])
FONT.setdefault("&", [[(4, 0), (1, 4.4), (1.4, 5.8), (2.6, 5.8), (2.8, 4.6), (0.4, 2.2), (0.4, 0.8), (1.4, 0), (2.8, 0.4), (4, 2.2)]])
FONT.setdefault("0", FONT["O"])
FONT.setdefault("1", [[(1, 5), (2, 6), (2, 0)]])
FONT.setdefault("2", [[(0, 5), (1, 6), (3, 6), (4, 5), (4, 4), (0, 0), (4, 0)]])
FONT.setdefault("3", [[(0, 6), (4, 6), (2, 3.6), (4, 2.2), (4, 1), (3, 0), (1, 0), (0, 1)]])
FONT.setdefault("4", [[(3, 0), (3, 6), (0, 2), (4, 2)]])
FONT.setdefault("5", [[(4, 6), (0, 6), (0, 3.4), (3, 3.4), (4, 2.6), (4, 1), (3, 0), (0, 0)]])
FONT.setdefault("8", [[(1, 3), (0, 4), (0, 5), (1, 6), (3, 6), (4, 5), (4, 4), (3, 3), (1, 3), (0, 2), (0, 1), (1, 0), (3, 0), (4, 1), (4, 2), (3, 3)]])
FONT.setdefault("9", [[(4, 3), (1, 3), (0, 4), (0, 5), (1, 6), (3, 6), (4, 5), (4, 2), (3, 0), (1, 0)]])
FONT.setdefault("7", [[(0, 6), (4, 6), (1.4, 0)]])
FONT.setdefault("6", [[(3.6, 6), (1, 4), (0, 2), (0, 1), (1, 0), (3, 0), (4, 1), (4, 2.4), (3, 3.2), (0.4, 2.8)]])

STEEL, DARK, CHROME, RUBBER, WOOD, BONE = "#6c7076", "#2a2b2e", "#c4c8cc", "#1a1a1c", "#6a4e34", "#d8d0b8"
WARM, COLD = "#ffd89a", "#dfe8ff"
FILES = {}    # venue: [functions]
SCENES = {}   # venue: [lines]
TRACKS = {}   # track: [landmarks]
OWN = {}      # track: (its motif's model or None, what it has painted on the road)


def v(p):
    return ",".join(num(q) for q in p)


class K(M):
    def __init__(self, name, note, head=""):
        super().__init__(name, None, note, head)
        self.g = None

    @contextmanager
    def group(self, name):
        """Everything built inside belongs to that moving group."""
        g, self.g = self.g, name
        yield self
        self.g = g

    def part(self, kind, x=0.0, y=0.0, z=0.0, rot=0.0, pitch=0.0, roll=0.0, note="", **k):
        if self.g and "group" not in k:
            k["group"] = self.g
        super().part(kind, x, y, z, rot, pitch, roll, note, **k)

    def _point(self, p):
        return [self.o[i] + q for i, q in enumerate(app(self.m, p))]

    def move(self, name, at=None, dir=None, axis=None, path=None, **k):
        """How a group moves (src/Motion.h); points and directions in the current frame."""
        out = ["  move " + name]
        if at is not None or axis is not None:
            out.append("at=" + v(self._point(at or (0, 0, 0))))
        if axis is not None:
            a = {"x": (1, 0, 0), "y": (0, 1, 0), "z": (0, 0, 1)}.get(axis, axis)
            out.append("axis=" + v(app(self.m, a)))
        if dir is not None:
            out.append("dir=" + v(app(self.m, dir)))
        if path is not None:
            out.append('path="' + ";".join(v(self._point(p)) for p in path) + '"')
        for key, q in k.items():
            if key in ("turn", "slide", "run", "show"):
                q = '"' + ",".join("%s:%s" % (num(a), num(b)) for a, b in q) + '"'
            elif not isinstance(q, str):
                q = num(q)
            out.append("%s=%s" % (key, q))
        self.lines.append(" ".join(out))

    def vent(self, kind, x, y, z, dir=None, when=None, **k):
        if dir is not None:
            k["dir"] = v(app(self.m, dir))
        if when is not None:
            k["when"] = when if isinstance(when, str) else "%g:%g:%g" % when
        self.part("vent", x, y, z, kind_=kind, **k)

    def board(self, words, x, y, z, h, color="#1c1c1c", back="#e0b020", w=None, lean=0.0, emit=0, legs=0.0, rot=0.0, leg="#4a4c48"):
        """A board with writing on it, leaning back by `lean` degrees so that one reads it from above; legs: how high it stands."""
        lines = words if isinstance(words, (list, tuple)) else [words]
        w = w or max(len(q) for q in lines) * h * 0.93 + h * 0.7
        with self.at(x, y, z, rot=rot):
            for s in (-1, 1) if legs else ():
                self.bar((s * w * 0.4, -y, 0.12), (s * w * 0.4, 0.1, 0.12), 0.06, leg)
            with self.at(pitch=lean):
                self.slab(w, h * (1.35 * len(lines) + 0.35), 0.12, color=back)
                for k, q in enumerate(lines):
                    self.text(q, 0, (len(lines) / 2 - 0.5 - k) * h * 1.35, -0.09, h, color, **({"emit": emit} if emit else {}))

    def light(self, x, y, z, color=WARM, r=0.16):
        self.part("light", x, y, z, r=r, color=color)

    def bar(self, a, b, r, color, seg=6, **k):
        self.tube([a, b], r, color, seg=seg, round=0, **k)

    def disc(self, r, h, x=0.0, y=0.0, z=0.0, color="#808080", seg=20, **k):
        self.part("disc", x, y, z, r=r, h=h, seg=seg, color=color, **k)

    def cyl(self, r, h, x=0.0, y=0.0, z=0.0, color="#808080", seg=20, r2=None, **k):
        """A standing cylinder from y up."""
        r2 = r if r2 is None else r2
        self.part("lathe", x, y, z, pts=[(0, 0), (r, 0), (r2, h), (0, h)], seg=seg, color=color, **k)

    def turned(self, pts, x=0.0, y=0.0, z=0.0, color="#808080", seg=20, **k):
        self.part("lathe", x, y, z, pts=pts, seg=seg, color=color, **k)

    def ball(self, r, x=0.0, y=0.0, z=0.0, color="#808080", seg=14, **k):
        self.part("sphere", x, y, z, r=r, seg=seg, color=color, **k)

    def floor(self, w, d, x=0.0, z=0.0, color="#6a6660", h=0.08, corner=0.0, **k):
        self.part("loft", x, 0, z, pts=rect(w, d), prof=[(0, 0), (0, h * 0.6), (-0.06, h)], corner=corner, color=color, **k)

    def round_floor(self, r, x=0.0, z=0.0, color="#6a6660", h=0.08, seg=36, **k):
        self.part("lathe", x, 0, z, pts=[(r, 0), (r, h * 0.6), (r - 0.06, h), (0, h)], seg=seg, color=color, **k)

    def water(self, w, d, x=0.0, y=0.05, z=0.0, color="#123038", **k):
        self.part("box", x, y, z, w=w, h=0.02, d=d, round=0, color=color, mat="water", **k)

    def lattice(self, a, b, w, color, n=8, r=0.05, thin=0.028, w2=None):
        """A square beam of four chords and zigzags from a to b, w half as wide (w2 at its far end)."""
        w2 = w if w2 is None else w2
        long = math.dist(a, b)
        f = [(b[i] - a[i]) / long for i in range(3)]
        ref = (0, 1, 0) if abs(f[1]) < 0.9 else (1, 0, 0)
        s = [ref[1] * f[2] - ref[2] * f[1], ref[2] * f[0] - ref[0] * f[2], ref[0] * f[1] - ref[1] * f[0]]
        q = math.sqrt(sum(c * c for c in s))
        s = [c / q for c in s]
        u = [f[1] * s[2] - f[2] * s[1], f[2] * s[0] - f[0] * s[2], f[0] * s[1] - f[1] * s[0]]

        def on(t, i, j):
            h = w + (w2 - w) * t
            return tuple(a[c] + f[c] * long * t + s[c] * i * h + u[c] * j * h for c in range(3))

        for i in (-1, 1):
            for j in (-1, 1):
                self.tube([on(0, i, j), on(1, i, j)], r, color, seg=4, round=0)
        for side in range(4):
            pts = []
            for k in range(n + 1):
                q = 1 if k % 2 else -1
                pts.append(on(k / n, *((q, 1), (q, -1), (1, q), (-1, q))[side]))
            self.tube(pts, thin, color, seg=4, round=0)

    def railing(self, pts, h=1.0, color="#8a8e92", every=1.6, r=0.03):
        for up in (h, h * 0.5):
            self.tube([(x, y + up, z) for x, y, z in pts], r, color, seg=4, round=0)
        for a, b in zip(pts, pts[1:]):
            n = max(1, int(math.dist(a, b) / every))
            for k in range(n + 1):
                p = [a[i] + (b[i] - a[i]) * k / n for i in range(3)]
                self.bar(p, (p[0], p[1] + h, p[2]), r, color, seg=4)

    def stairs(self, w, steps, rise, run, x=0.0, y=0.0, z=0.0, rot=0.0, color="#8a8680"):
        """Steps going up away from the road."""
        with self.at(x, y, z, rot):
            for k in range(steps):
                self.slab(w, rise * (k + 1), run, y=rise * (k + 1) / 2, z=run * (k + 0.5), color=tint(color, 0.94 + 0.03 * (k % 3)))

    def pane(self, w, h, x, y, z, rot=0, shop=None):
        self.part("window", x, y, z, rot=rot, w=w, h=h, shop=shop)

    def bulbs(self, pts, step, color="#ffd890", r=0.1, emit=0.95):
        """Light bulbs along a line."""
        for a, b in zip(pts, pts[1:]):
            n = max(1, int(round(math.dist(a, b) / step)))
            for k in range(n):
                self.part("sphere", *[a[i] + (b[i] - a[i]) * (k + 0.5) / n for i in range(3)], r=r, seg=5, color=color, emit=emit)

    def gable(self, w, d, eave, ridge, x=0.0, y=0.0, z=0.0, rot=0.0, wall="#8a8070", roof="#5a3a30", over=0.5, thick=0.18, along="x"):
        """A house: walls up to the eaves, a pitched roof whose ridge runs along x (or z)."""
        with self.at(x, y, z, rot + (90 if along == "z" else 0)):
            if along == "z":
                w, d = d, w
            self.slab(w, eave, d, y=eave / 2, color=wall)
            self.side([(-d / 2, eave), (d / 2, eave), (0, ridge)], -w / 2, w / 2, color=wall)
            slope = math.atan2(ridge - eave, d / 2)
            long = math.hypot(ridge - eave, d / 2) + over
            for s in (-1, 1):
                with self.at(0, ridge + thick * 0.4, 0, pitch=s * slope / math.pi * 180):
                    self.slab(w + 2 * over, thick, long, z=s * long / 2, color=roof)
                    for k in range(1, int(long / 0.55)):
                        self.slab(w + 2 * over, 0.05, 0.06, y=thick / 2 + 0.02, z=s * (k * 0.55), color=tint(roof, 0.78))
            self.bar((-w / 2 - over, ridge + thick * 0.7, 0), (w / 2 + over, ridge + thick * 0.7, 0), 0.13, tint(roof, 0.8))

    def tree(self, x, z, h=5.0, r=1.7, color="#3f5a2c", dark="#2c4220", y=0.0, seed=0):
        rnd = random.Random(int(x * 13 + z * 7) + seed)
        self.tube([(x, y, z), (x + 0.1, y + h * 0.35, z), (x, y + h * 0.62, z)], 0.16, "#4e3c2a", seg=6, r2=0.09)
        for k in range(4):
            a = k * 1.7 + rnd.random()
            q = 0.0 if k == 0 else r * 0.55
            self.part("leaves", x + math.cos(a) * q, y + h * (0.86 if k == 0 else 0.66), z + math.sin(a) * q, r=r * (0.8 if k == 0 else 0.62), size=0.34, n=70, color=tint(color, rnd.uniform(0.9, 1.12)), col2=dark)

    def lamppost(self, x, z, h=5.0, color="#2c2e32", light=WARM, arm=0.0, rot=0.0):
        """A lamp that shines at night (the model needs lamp=1)."""
        with self.at(x, 0, z, rot):
            self.turned([(0.18, 0), (0.18, 0.2), (0.08, 0.35), (0.06, h), (0, h)], color=color, seg=8)
            if arm:
                self.tube([(0, h - 0.1, 0), (0, h + 0.15, -arm * 0.5), (0, h, -arm)], 0.05, color, seg=5)
            self.turned([(0, 0.0), (0.24, 0.03), (0.2, 0.3), (0.06, 0.42), (0, 0.42)], 0, h - 0.1, -arm, color=light, seg=8, emit=0.95)
            self.light(0, h - 0.25, -arm, light)

    def bench(self, x, z, rot=0, color="#6a4a30", w=1.7):
        with self.at(x, 0, z, rot):
            for k in range(3):
                self.slab(w, 0.05, 0.14, y=0.45, z=-0.16 + k * 0.16, color=color)
            for k in range(2):
                self.slab(w, 0.14, 0.05, y=0.68 + k * 0.2, z=0.24, color=color)
            for s in (-1, 1):
                self.slab(0.06, 0.9, 0.5, x=s * w * 0.42, y=0.42, z=0.05, color="#2c2e30")

    def coffin(self, x=0.0, y=0.0, z=0.0, s=1.0, color="#5a3a24", trim="#c8a040", lid=True, rot=0.0, pitch=0.0, roll=0.0, lining="#8a1a22", open_=0.0):
        """A coffin, its head at +z, 2.2 m long at s = 1."""
        o = [(-0.24, -1.1), (0.24, -1.1), (0.42, 0.45), (0.26, 1.1), (-0.26, 1.1), (-0.42, 0.45)]
        o = [(a * s, b * s) for a, b in o]
        with self.at(x, y, z, rot, pitch, roll):
            self.part("loft", pts=o, prof=[(-0.05 * s, 0), (0, 0.04 * s), (0, 0.42 * s), (-0.03 * s, 0.44 * s)], color=color, mat="paint")
            self.part("loft", pts=o, prof=[(0.02 * s, 0.34 * s), (0.035 * s, 0.37 * s), (0.02 * s, 0.4 * s)], color=trim, mat="metal")
            if not lid:
                self.part("loft", pts=o, prof=[(-0.05 * s, 0.4 * s), (-0.05 * s, 0.448 * s)], color=lining)
            if lid or open_:
                with self.at(-0.44 * s if open_ else 0, 0.45 * s if open_ else 0, 0, roll=open_):
                    q = [(a + (0.44 * s if open_ else 0), b) for a, b in o]
                    self.part("loft", 0, 0 if open_ else 0.45 * s, 0, pts=q, prof=[(0.02 * s, 0), (0.02 * s, 0.05 * s), (-0.12 * s, 0.14 * s), (-0.14 * s, 0.14 * s)], color=tint(color, 1.12), mat="paint")
                    cx = 0.44 * s if open_ else 0
                    self.slab(0.05 * s, 0.03 * s, 1.0 * s, x=cx, y=(0.16 if open_ else 0.61) * s, z=0.1 * s, color=trim, mat="metal")
                    self.slab(0.34 * s, 0.03 * s, 0.05 * s, x=cx, y=(0.16 if open_ else 0.61) * s, z=0.3 * s, color=trim, mat="metal")
            for q in (-1, 1):
                for b in (-0.55, 0.15, 0.7):
                    w = 0.36 if b < 0 else 0.42 if b < 0.5 else 0.36
                    self.bar((q * (w + 0.04) * s, 0.25 * s, (b - 0.13) * s), (q * (w + 0.04) * s, 0.25 * s, (b + 0.13) * s), 0.022 * s, trim, seg=3)

    def tophat(self, x, y, z, s=1.0, color="#1a1a1c", band="#8a1a1a"):
        self.turned([(0, 0), (0.24 * s, 0.0), (0.24 * s, 0.025 * s), (0.15 * s, 0.03 * s), (0.14 * s, 0.2 * s), (0.17 * s, 0.34 * s), (0, 0.35 * s)], x, y, z, color=color, seg=14)
        self.turned([(0.155 * s, 0.035 * s), (0.152 * s, 0.09 * s)], x, y, z, color=band, seg=14)

    def graves(self, x=0.0, y=0.0, z=0.0, s=1.0, color="#c89a30", mat="metal", cane=True, rot=0.0):
        """Old Graves cast in metal: top hat, tail coat, a cane; 1.9 m tall at s = 1."""
        dark = tint(color, 0.72)
        with self.at(x, y, z, rot):
            for q in (-1, 1):
                self.tube([(0.13 * q * s, 0, 0), (0.12 * q * s, 0.45 * s, 0), (0.09 * q * s, 0.9 * s, 0)], 0.085 * s, dark, seg=8, mat=mat)
                self.part("sphere", 0.14 * q * s, 0.05 * s, -0.08 * s, r=0.09 * s, rx=0.08 * s, ry=0.06 * s, rz=0.17 * s, seg=8, color=dark, mat=mat)
            self.turned([(0.3 * s, 0.42 * s), (0.27 * s, 0.7 * s), (0.2 * s, 0.98 * s), (0.25 * s, 1.3 * s), (0.2 * s, 1.44 * s), (0.08 * s, 1.52 * s), (0, 1.53 * s)], color=color, seg=14, sx=1.0, mat=mat)
            self.slab(0.1 * s, 0.4 * s, 0.05 * s, y=1.2 * s, z=-0.24 * s, pitch=8, color=tint(color, 1.25), mat=mat)
            self.ball(0.125 * s, 0, 1.63 * s, 0, color=tint(color, 1.12), mat=mat)
            self.tophat(0, 1.71 * s, 0, s, color, dark)
            arm = 0.07 * s
            self.tube([(0.24 * s, 1.38 * s, 0), (0.4 * s, 1.1 * s, -0.05 * s), (0.36 * s, 0.86 * s, -0.24 * s)], arm, color, seg=7, mat=mat)
            self.tube([(-0.24 * s, 1.38 * s, 0), (-0.46 * s, 1.3 * s, -0.14 * s), (-0.56 * s, 1.52 * s, -0.4 * s)], arm, color, seg=7, mat=mat)
            if cane:
                self.bar((0.36 * s, 0.88 * s, -0.26 * s), (0.42 * s, 0, -0.34 * s), 0.03 * s, dark, mat=mat)
                self.ball(0.05 * s, 0.36 * s, 0.9 * s, -0.26 * s, color=tint(color, 1.2), seg=8, mat=mat)

    def limb(self, a, b, c, s=1.0, color=BONE, foot=False, r=0.034):
        """An arm or a leg of bones: from a over the joint b to c, a hand (or a foot) at its end."""
        for p, q in ((a, b), (b, c)):
            self.bar(p, q, r * s, color, seg=6)
        self.ball(r * 1.55 * s, *b, color=color, seg=7)
        if foot:
            self.part("sphere", c[0], c[1] + 0.02 * s, c[2] - 0.07 * s, r=0.06 * s, rx=0.055 * s, ry=0.045 * s, rz=0.14 * s, seg=7, color=color)
        else:
            self.part("sphere", *c, r=0.06 * s, rx=0.06 * s, ry=0.07 * s, rz=0.05 * s, seg=7, color=color)

    def skull(self, x=0.0, y=0.0, z=0.0, s=1.0, rot=0.0, pitch=0.0, roll=0.0, color=BONE, eyes=None, jaw=0.0):
        """A skull, 0.3 m high at s = 1, looking to -z; jaw: how far it drops (metres at s = 1)."""
        with self.at(x, y, z, rot, pitch, roll):
            self.part("sphere", 0, 0.03 * s, 0.02 * s, r=0.14 * s, rx=0.125 * s, ry=0.13 * s, rz=0.15 * s, seg=14, color=color)
            self.part("loft", 0, -0.1 * s, -0.045 * s, pts=rect(0.15 * s, 0.13 * s), prof=[(0.015 * s, 0), (0, 0.03 * s), (0.0, 0.1 * s)], corner=0.03 * s, color=tint(color, 0.95))
            self.part("loft", 0, (-0.155 - jaw) * s, -0.04 * s, pts=rect(0.13 * s, 0.13 * s), prof=[(0.02 * s, 0), (0, 0.02 * s), (0, 0.05 * s)], corner=0.03 * s, color=tint(color, 0.88))
            for k in range(-2, 3):
                self.slab(0.018 * s, 0.05 * s, 0.012 * s, x=0.026 * k * s, y=-0.1 * s, z=-0.112 * s, color="#f2ecd8")
            for q in (-1, 1):
                self.part("sphere", 0.05 * q * s, 0.02 * s, -0.112 * s, r=0.036 * s, rx=0.036 * s, ry=0.04 * s, rz=0.022 * s, seg=8, color=eyes or "#14100e", emit=0.95 if eyes else None)
            self.part("cone", 0, -0.03 * s, -0.112 * s, r=0.018 * s, len=0.02 * s, seg=3, color="#14100e")

    def skeleton(self, x=0.0, y=0.0, z=0.0, s=1.0, rot=0.0, hip=(0, 0.92, 0), neck=(0, 1.44, 0), arms=(None, None), legs=(None, None), look=(0, 0, 0), color=BONE, eyes=None, head=True, jaw=0.0):
        """A skeleton, 1.8 m tall at s = 1, looking to -z. arms, legs: for the left (-x) and the right (+x) the joint and
        the end, points at s = 1; None: hanging, standing; False: none (it moves: limb() in a group). look: rot, pitch, roll."""
        def p(q):
            return tuple(c * s for c in q)
        with self.at(x, y, z, rot):
            self.part("sphere", *p(hip), r=0.15 * s, rx=0.165 * s, ry=0.085 * s, rz=0.1 * s, seg=10, color=color)
            self.bar(p(hip), p((neck[0], neck[1] + 0.06, neck[2])), 0.034 * s, color, seg=6)
            d = [neck[i] - hip[i] for i in range(3)]
            lean, side = math.atan2(-d[2], d[1]) * 180 / math.pi, math.atan2(-d[0], d[1]) * 180 / math.pi
            for t, r in ((0.42, 0.125), (0.56, 0.155), (0.7, 0.165), (0.84, 0.14)):
                with self.at(*p([hip[i] + d[i] * t for i in range(3)]), pitch=-lean, roll=side):
                    self.part("ring", r=r * s, thick=0.02 * s, seg=12, color=color)
            for q, arm, leg in zip((-1, 1), arms, legs):
                a = (neck[0] + 0.2 * q, neck[1] - 0.06, neck[2])
                self.bar(p((neck[0], neck[1] - 0.03, neck[2])), p(a), 0.026 * s, color, seg=5)
                if arm is not False:
                    e, h = arm or ((a[0] + 0.06 * q, a[1] - 0.3, a[2] + 0.02), (a[0] + 0.07 * q, a[1] - 0.58, a[2] - 0.06))
                    self.limb(p(a), p(e), p(h), s, color)
                b = (hip[0] + 0.09 * q, hip[1] - 0.04, hip[2])
                if leg is not False:
                    e, h = leg or ((b[0] + 0.02 * q, hip[1] * 0.5, b[2] - 0.03), (b[0] + 0.03 * q, 0.03, b[2]))
                    self.limb(p(b), p(e), p(h), s, color, foot=True, r=0.04)
            if head:
                self.skull(*p((neck[0], neck[1] + 0.21, neck[2] - 0.02)), s, look[0], look[1], look[2], color, eyes, jaw)

    def coat(self, x, y, z, s=1.0, color="#1c1c20", trim="#8a1a22", low=0.42):
        """A tail coat round a standing skeleton."""
        self.turned([(0.27 * s, low * s), (0.24 * s, 0.72 * s), (0.19 * s, 0.98 * s), (0.22 * s, 1.24 * s), (0.19 * s, 1.4 * s), (0.07 * s, 1.48 * s)], x, y, z, color=color, seg=14)
        self.slab(0.09 * s, 0.34 * s, 0.04 * s, x=x, y=y + 1.24 * s, z=z - 0.2 * s, pitch=6, color="#e8e2d4")
        self.slab(0.12 * s, 0.05 * s, 0.05 * s, x=x, y=y + 1.42 * s, z=z - 0.19 * s, color=trim)

    def mound(self, r, h, x=0.0, z=0.0, color="#4a3a2a", col2=None, seed=1, rough=0.3):
        """A heap of earth, sand, snow."""
        self.part("rock", x, 0, z, rx=r, ry=h, rz=r * 0.9, rough=rough, cuts=0, freq=3.0, split=3, seed=seed, color=color, col2=col2 or tint(color, 1.2))

    def text_block(self):
        return ["# " + n for n in self.note.split("\n")] + ["model " + self.name + (" " + self.head if self.head else "")] + self.lines


def model(venue, note, head=""):
    """Declares a model of a venue: the function is given an empty one and fills it."""
    def wrap(f):
        def make():
            m = K(f.__name__, note, head)
            f(m)
            return m
        make.__name__ = f.__name__
        FILES.setdefault(venue, []).append(make)
        return f
    return wrap


def own(track, say, model=None):
    """What a track has painted on its road, and its motif."""
    OWN[track] = (model, say)


def scene(venue, name, *lines, track=None, file=None):
    """A scene of a venue; track: whose landmark it is; file: the makers' file when it is not the venue's."""
    SCENES.setdefault(file or venue, []).append(["scene " + name, "  venue " + venue] + ["  " + q for q in lines])
    if track:
        TRACKS.setdefault(track, []).append(name)


def ring(n, r, a0=0.0, sweep=360.0):
    """@return n places on a circle: x, z, degrees"""
    return [(math.cos((a0 + sweep * k / n) * math.pi / 180) * r, math.sin((a0 + sweep * k / n) * math.pi / 180) * r, a0 + sweep * k / n) for k in range(n)]
