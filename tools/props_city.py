"""Writes the houses of the inner city into data/models/props_downtown.txt: walls whose windows have rooms behind them
(part window, docs/DESIGN.md "Rooms behind the windows") and, because the race looks down on them, roofs with something
going on: water tanks, washing lines, a garden, a pool, a car park, signs.

    python tools/props_city.py [NAME ...]      (all of them without a name; seconds, no Blender)

The front, towards the road, is -z. A new house is put behind the last one of the file.
"""
import math
import os
import random
import re
import sys

from props_details import FONT, M, MODELS, tint

FONT.update({
    "F": [[(4, 6), (0, 6), (0, 0)], [(0, 3), (3, 3)]],
    "H": [[(0, 0), (0, 6)], [(4, 0), (4, 6)], [(0, 3), (4, 3)]],
    "M": [[(0, 0), (0, 6), (2, 2.6), (4, 6), (4, 0)]],
    "Y": [[(0, 6), (2, 3), (4, 6)], [(2, 3), (2, 0)]],
})
FILE = "props_downtown.txt"
TAR, STEEL, GREY = "#2b2a2c", "#8a8e92", "#6a6c70"


class House(M):
    """An M with the pieces a house is made of."""

    def __init__(self, name, note, w, d, h, wall, trim):
        super().__init__(name, FILE, note)
        self.w, self.d, self.h, self.wall, self.trim = w, d, h, wall, trim
        self.r = random.Random(name)

    def shell(self, roof=TAR, parapet=0.9, band=()):
        """The walls, a roof laid between parapets, ledges round it at the heights of band."""
        w, d, h = self.w, self.d, self.h
        self.slab(w, h, d, y=h / 2, color=self.wall)
        self.slab(w - 0.5, 0.06, d - 0.5, y=h + 0.03, color=roof)
        for s in (-1, 1):
            self.slab(w, parapet, 0.28, y=h + parapet / 2, z=s * (d / 2 - 0.14), color=tint(self.wall, 1.12))
            self.slab(0.28, parapet, d - 0.56, x=s * (w / 2 - 0.14), y=h + parapet / 2, color=tint(self.wall, 1.12))
            self.slab(w + 0.16, 0.12, 0.42, y=h + parapet, z=s * (d / 2 - 0.14), color=self.trim)
            self.slab(0.42, 0.12, d + 0.16, x=s * (w / 2 - 0.14), y=h + parapet, color=self.trim)
        for y in band:
            self.slab(w + 0.3, 0.32, d + 0.3, y=y, color=self.trim)
        # seams and patches in the roofing, a gully with its stain
        for k in range(int(w // 3)):
            self.slab(0.05, 0.02, d - 0.8, x=-w / 2 + 1.5 + k * 3, y=h + 0.065, color=tint(roof, 1.3))
        for k in range(4):
            self.slab(self.r.uniform(1, 2.4), 0.02, self.r.uniform(0.8, 2), x=self.r.uniform(-w * 0.38, w * 0.38), y=h + 0.07, z=self.r.uniform(-d * 0.36, d * 0.36), rot=self.r.uniform(-8, 8), color=tint(roof, self.r.choice((0.7, 1.45))))

    def pane(self, w, h, x, y, z, rot=0, shop=None):
        self.part("window", x, y, z, rot=rot, w=w, h=h, shop=shop)

    def windows(self, y0, floors, step, cols, ww, wh, sides=4, sill=None, side_cols=None):
        """Rows of windows on the front, the back and (sides=4) the flanks."""
        w, d = self.w, self.d
        for f in range(floors):
            y = y0 + f * step
            for s, rot in ((-1, 0), (1, 180)):
                for c in range(cols):
                    x = (c - (cols - 1) / 2) * w / cols
                    self.pane(ww, wh, x, y, s * (d / 2 + 0.03), rot)
                    if sill:
                        self.slab(ww + 0.3, 0.1, 0.24, x=x, y=y - wh / 2 - 0.05, z=s * (d / 2 + 0.1), color=sill)
            if sides == 4:
                n = side_cols or max(2, round(cols * d / w))
                for s, rot in ((-1, -90), (1, 90)):
                    for c in range(n):
                        self.pane(ww, wh, s * (w / 2 + 0.03), y, (c - (n - 1) / 2) * d / n, rot)

    # --- what stands on roofs ---

    def tank(self, x, z, r=1.5):
        """A wooden water tank on a steel frame, its pointed lid, a ladder."""
        y = self.h
        for a in range(4):
            sx, sz = (-1, 1)[a & 1], (-1, 1)[a >> 1]
            self.tube([(x + sx * r * 0.72, y, z + sz * r * 0.72), (x + sx * r * 0.6, y + 2.2, z + sz * r * 0.6)], 0.09, "#4a3a34", seg=5)
        for a, b in (((-1, -1), (1, -1)), ((1, -1), (1, 1)), ((1, 1), (-1, 1)), ((-1, 1), (-1, -1))):
            self.tube([(x + a[0] * r * 0.7, y + 0.3, z + a[1] * r * 0.7), (x + b[0] * r * 0.62, y + 2.0, z + b[1] * r * 0.62)], 0.04, "#4a3a34", seg=4)
        self.part("lathe", x, y + 2.2, z, pts=[(0, 0), (r, 0), (r, 0.12), (r * 0.97, 0.14), (r * 0.99, 2.3), (r * 0.98, 2.34), (r * 1.08, 2.36), (r * 1.06, 2.44), (0.1, 3.4), (0, 3.4)], seg=16, color="#7a5638")
        for k in (0.5, 1.15, 1.8):
            self.part("ring", x, y + 2.2 + k, z, r=r * 1.0, thick=0.035, seg=16, color="#3a3230")
        self.tube([(x + r + 0.12, y, z), (x + r + 0.12, y + 4.6, z)], 0.03, STEEL, seg=4)

    def aircon(self, x, z, rot=0, s=1.0):
        with self.at(x, self.h, z, rot=rot):
            self.block(1.7 * s, 1.05 * s, 1.4 * s, y=0.12, corner=0.06, color="#9a9c9a")
            self.part("disc", 0, 1.19 * s, 0, r=0.52 * s, h=0.05, seg=14, color="#1c1d1f")
            for a in range(4):
                self.slab(0.9 * s, 0.03, 0.16 * s, y=1.23 * s, rot=a * 45, color="#5a5c5e")
            self.slab(1.5 * s, 0.5 * s, 0.03, y=0.6 * s, z=-0.71 * s, color="#3a3c3e")

    def duct(self, pts, r=0.35, color="#a4a8aa"):
        self.tube([(x, self.h + y, z) for x, y, z in pts], r, color, seg=8, round=0.4, mat="metal")

    def stairhouse(self, x, z, w=3.4, d=3.0, rot=0):
        with self.at(x, self.h, z, rot=rot):
            self.slab(w, 2.6, d, y=1.3, color=tint(self.wall, 0.86))
            self.slab(w + 0.4, 0.16, d + 0.4, y=2.66, color=self.trim)
            self.slab(1.0, 2.0, 0.08, y=1.0, x=-0.5, z=-d / 2 - 0.03, color="#3a2a22")
            self.pane(0.7, 0.6, 0.8, 1.6, -d / 2 - 0.03)
            self.slab(0.7, 0.2, 0.3, x=-0.5, y=2.25, z=-d / 2 - 0.15, color="#ffd8a0", emit=1.0)
            self.flood(w / 2 + 0.3, d / 2 - 0.4, 0.0)

    def flood(self, x, z, y=None, color="#ffcf90"):
        """A work lamp on a pole, a light for the roof about it."""
        y = self.h if y is None else y
        self.tube([(x, y, z), (x, y + 3.0, z)], 0.045, "#4a4c50", seg=5)
        self.part("lathe", x, y + 2.8, z, pts=[(0.34, 0), (0.2, 0.22), (0, 0.26)], seg=8, color="#3a3c40")
        self.part("ball", x, y + 2.78, z, r=0.26, ry=0.14, seg=6, color=color, emit=1.0)

    def skylight(self, x, z, w=2.4, d=1.4, color="#ffd49a"):
        with self.at(x, self.h, z):
            self.slab(w + 0.2, 0.35, d + 0.2, y=0.18, color=GREY)
            for s in (-1, 1):
                self.slab(w, 0.05, d * 0.58, y=0.55, z=s * d * 0.26, pitch=s * 32, color=color, emit=0.42)
                for k in range(4):
                    self.slab(0.06, 0.07, d * 0.6, x=-w / 2 + k * w / 3, y=0.57, z=s * d * 0.26, pitch=s * 32, color="#4a4c50")

    def dish(self, x, z, rot, r=0.55):
        with self.at(x, self.h, z, rot=rot):
            self.tube([(0, 0, 0), (0, 0.9, 0)], 0.05, STEEL, seg=5)
            self.part("lathe", 0, 1.0, 0, pitch=-55, pts=[(0, 0), (r * 0.55, 0.05), (r, 0.2), (r * 0.98, 0.24), (r * 0.5, 0.1), (0, 0.05)], seg=14, color="#c8cac8")
            self.tube([(0, 1.0, 0), (0, 1.5, -0.42)], 0.02, STEEL, seg=4)

    def aerial(self, x, z, h=2.6, rot=0):
        with self.at(x, self.h, z, rot=rot):
            self.tube([(0, 0, 0), (0, h, 0)], 0.035, STEEL, seg=4)
            self.tube([(-0.9, h * 0.94, 0), (0.9, h * 0.94, 0)], 0.022, STEEL, seg=4)
            for k in range(6):
                self.tube([(-0.8 + k * 0.32, h * 0.94, -0.42 + k * 0.03), (-0.8 + k * 0.32, h * 0.94, 0.42 - k * 0.03)], 0.014, STEEL, seg=4)

    def laundry(self, x0, z0, x1, z1):
        """A washing line between two posts, shirts and sheets on it."""
        y = self.h
        for x, z in ((x0, z0), (x1, z1)):
            self.tube([(x, y, z), (x, y + 2.0, z)], 0.05, "#6a5a48", seg=5)
        self.tube([(x0, y + 1.95, z0), ((x0 + x1) / 2, y + 1.8, (z0 + z1) / 2), (x1, y + 1.95, z1)], 0.014, "#c8c4b8", seg=4)
        n = max(3, int(math.hypot(x1 - x0, z1 - z0) / 0.8))
        rot = -math.degrees(math.atan2(z1 - z0, x1 - x0))
        for k in range(n):
            t = (k + 0.5) / n
            sheet = self.r.random() < 0.35
            c = self.r.choice(("#e8e4dc", "#c83a3a", "#3a6ac8", "#e0b040", "#e8e4dc", "#4a9a6a", "#d86a9a", "#2a2a30"))
            self.slab(0.62 if sheet else 0.45, 1.15 if sheet else 0.62, 0.03, x=x0 + (x1 - x0) * t, y=y + 1.82 - (0.57 if sheet else 0.31), z=z0 + (z1 - z0) * t, rot=-rot, pitch=self.r.uniform(-16, 16), color=c)

    def sign(self, words, y, z, h, color, wide, back="#1a1a1e", mat=None):
        """Letters of neon on a scaffold on the roof's front edge, seen from the road, struts behind."""
        n = max(3, int(wide / 2.5))
        for k in range(n + 1):
            x = -wide / 2 + k * wide / n
            self.tube([(x, self.h, z), (x, y + h * 0.62, z)], 0.06, "#4a4c50", seg=4)
            self.tube([(x, self.h, z + 1.7), (x, y + h * 0.3, z)], 0.05, "#4a4c50", seg=4)
        for yy in (y - h * 0.62, y + h * 0.62):
            self.tube([(-wide / 2, yy, z), (wide / 2, yy, z)], 0.05, "#4a4c50", seg=4)
        k = len(self.lines)
        self.text(words, 0, y, z - 0.16, h, color, bold=0.07, emit=1.0)
        if mat:
            self.lines[k:] = [re.sub(r"emit=\S+", "mat=" + mat, q) for q in self.lines[k:]]

    def tubes(self, y, color, mat="neon", out=0.12, r=0.06):
        """A neon line round the house."""
        w, d = self.w / 2 + out, self.d / 2 + out
        self.tube([(-w, y, -d), (w, y, -d), (w, y, d), (-w, y, d), (-w, y, -d)], r, color, seg=4, round=0, mat=mat)

    def bulbs(self, pts, step, color="#ffd890", r=0.11):
        for (x0, y0, z0), (x1, y1, z1) in zip(pts, pts[1:]):
            n = max(1, round(math.dist((x0, y0, z0), (x1, y1, z1)) / step))
            for k in range(n):
                t = k / n
                self.part("ball", x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, z0 + (z1 - z0) * t, r=r, seg=4, color=color, mat="chase")

    def tub(self, x, z, s=1.0, kind=0):
        """A plant in a tub: a round bush, a cypress or grass."""
        y = self.h
        self.part("lathe", x, y, z, pts=[(0, 0), (0.32 * s, 0), (0.42 * s, 0.5 * s), (0.36 * s, 0.5 * s), (0, 0.44 * s)], seg=10, color=self.r.choice(("#8a4a2c", "#5a5e62", "#a8a49a")))
        green = self.r.choice(("#3f6a34", "#4c7a3a", "#35603a"))
        if kind == 0:
            self.part("rock", x, y + 0.95 * s, z, r=0.62 * s, rough=0.35, cuts=0, freq=4.0, split=1, seed=self.r.randrange(99), color=green, col2=tint(green, 1.4))
        elif kind == 1:
            self.part("lathe", x, y + 0.4 * s, z, pts=[(0.05, 0), (0.42 * s, 0.35 * s), (0.36 * s, 1.1 * s), (0.18 * s, 2.0 * s), (0, 2.5 * s)], seg=9, color=green)
        else:
            for k in range(7):
                a = k * 0.9
                self.part("tube", pts=[(x, y + 0.4 * s, z), (x + math.cos(a) * 0.25 * s, y + 1.1 * s, z + math.sin(a) * 0.25 * s), (x + math.cos(a) * 0.7 * s, y + 1.2 * s, z + math.sin(a) * 0.7 * s)], r=0.05 * s, r2=0.01, seg=4, color=green)

    def lounger(self, x, z, rot, color="#e8e4dc"):
        with self.at(x, self.h, z, rot=rot):
            self.slab(0.62, 0.1, 1.2, y=0.34, z=0.2, color=color)
            self.slab(0.62, 0.1, 0.75, y=0.56, z=-0.66, pitch=38, color=color)
            for s in (-1, 1):
                self.slab(0.06, 0.32, 1.1, x=0.27 * s, y=0.16, z=0.2, color="#7a5a3a")

    def parasol(self, x, z, color, r=1.3):
        y = self.h
        self.tube([(x, y, z), (x, y + 2.2, z)], 0.04, "#c8c4b8", seg=5)
        self.part("lathe", x, y + 1.95, z, pts=[(r, 0), (r * 0.55, 0.28), (0, 0.45)], seg=8, color=color)
        self.part("lathe", x, y + 1.9, z, pts=[(0, 0.42), (r * 0.55, 0.25), (r * 0.98, 0)], seg=8, color=tint(color, 0.6))

    def write(self):
        path = os.path.join(MODELS, self.file)
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        if not re.search(r"^model " + self.name + r"\b", text, re.M):
            nl = "\r\n" if "\r\n" in text else "\n"
            with open(path, "a", encoding="utf-8", newline="") as f:
                f.write(nl + "# new" + nl + "model " + self.name + nl + "  part box" + nl)
        super().write()


def building_a():
    m = House("building_a", "a brick tenement ~20 x 16 x 18 m: a shop under its awning, rooms behind the windows, a fire escape; on the roof the water\n"
              "tank, washing, a pigeon loft, the door to the stairs", 20, 16, 18, "#5e3428", "#7a6a5a")
    r = m.r
    m.shell(band=(4.2,))
    m.windows(6.0, 5, 2.6, 6, 1.3, 1.6, sill="#8a7a68")
    m.pane(8.2, 2.7, -4.6, 1.75, -8.08, shop=1)
    m.pane(4.4, 2.7, 3.2, 1.75, -8.08, shop=1)
    m.slab(1.3, 2.5, 0.1, x=7.6, y=1.25, z=-8.06, color="#2a1a14")
    m.slab(0.8, 0.9, 0.04, x=7.6, y=1.8, z=-8.13, color="#ffcf90", emit=0.5)
    for k in range(10):   # the awning, a stripe at a time
        m.slab(1.5, 0.08, 1.9, x=-8.2 + k * 1.5, y=3.5, z=-8.9, pitch=-16, color="#a02430" if k % 2 else "#e8e0d0")
        m.part("loft", -8.2 + k * 1.5, 3.02, -9.8, pitch=-90, pts=[(-0.75, 0.22), (-0.5, 0.0), (0, -0.1), (0.5, 0.0), (0.75, 0.22)], prof=[(0, 0), (0, 0.04)], color="#8a1c28" if k % 2 else "#d8d0c0")
    m.slab(9.4, 1.1, 0.14, x=-1.4, y=4.75, z=-8.2, color="#1c1418")
    k = len(m.lines)
    m.text("LAST CALL", -1.4, 4.75, -8.33, 0.72, "#ff4aa4", bold=0.085, emit=1.0)
    m.lines[k:] = [q.replace("emit=1", "mat=neon") for q in m.lines[k:]]
    for f in range(4):   # the fire escape on the flank: landings, rails, stairs
        y = 4.65 + f * 2.6
        m.slab(1.4, 0.06, 3.4, x=10.7, y=y, z=-3, color="#2a2a2c")
        m.tube([(11.35, y, -4.7), (11.35, y + 0.95, -4.7), (11.35, y + 0.95, -1.3), (11.35, y, -1.3)], 0.03, "#2a2a2c", seg=4)
        if f < 3:
            m.slab(0.6, 0.06, 3.5, x=10.75, y=y + 1.3, z=-3, pitch=48, rot=0 if f % 2 else 180, color="#343436")
    m.tank(-6.6, 3.9, 1.7)
    m.stairhouse(6.6, 4.6)
    m.laundry(-1.8, 5.8, 3.6, 5.8)
    m.laundry(-1.8, 4.2, 3.6, 4.2)
    m.skylight(-0.5, -1.2)
    m.skylight(3.6, -1.2)
    for x, z in ((-7.6, -4.6), (-5.2, -4.6)):
        m.aircon(x, z, r.choice((0, 90)))
    # the pigeon loft, with its tenants
    with m.at(7.4, m.h, -3.6, rot=-12):
        m.slab(2.6, 1.7, 1.6, y=1.1, color="#7a6248")
        m.slab(3.0, 0.1, 2.1, y=2.05, pitch=9, color="#4a5a5e")
        for i in range(5):
            for j in range(3):
                m.slab(0.34, 0.34, 0.04, x=-1.0 + i * 0.5, y=0.7 + j * 0.45, z=-0.81, color="#1a1410")
        for i in range(6):
            m.part("ball", r.uniform(-1.3, 1.3), 2.22, r.uniform(-0.8, 0.8), rx=0.09, ry=0.09, rz=0.16, seg=5, color=r.choice(("#8a8e96", "#c8c8c8", "#5a5e66")))
    m.aerial(1.8, 1.6, 3.0, 25)
    m.aerial(-3.6, 6.6, 2.2, -40)
    m.dish(8.6, 0.6, 30)
    m.dish(-8.8, -1.4, -20, 0.45)
    m.duct([(-3.0, 0.0, -5.6), (-3.0, 1.2, -5.6), (-3.0, 1.2, -6.6)], 0.22)
    m.flood(-4.0, 3.2)
    m.flood(5.4, -4.6, color="#ffb870")
    for x in (-8.7, -8.2, -7.7):   # chimneys
        m.part("lathe", x, m.h + 1.5, 7.0, pts=[(0.2, 0), (0.17, 0.5), (0.2, 0.55), (0.12, 0.55), (0.1, 0.2)], seg=8, color="#9a5a3a")
    m.slab(1.8, 1.5, 0.8, x=-8.2, y=m.h + 0.75, z=7.0, color=tint(m.wall, 1.15))
    return m


def building_b():
    m = House("building_b", "offices ~20 x 14 x 26 m: bands of windows, a lit hall; on the roof the machinery, ducts from fan to fan, and an advertisement\n"
              "in neon letters on its scaffold", 20, 14, 26, "#565a60", "#3a3e44")
    m.slab(20.5, 4, 14.5, y=2, color="#2c3036")
    m.shell(roof="#33363a", parapet=0.7)
    m.pane(17.6, 3.0, 0, 1.85, -7.29, shop=1)
    for f in range(7):
        y = 6.1 + f * 2.95
        for s, rot in ((-1, 0), (1, 180)):
            for c in range(5):
                m.pane(3.7, 1.45, -7.8 + c * 3.9, y, s * 7.03, rot)
        for s, rot in ((-1, -90), (1, 90)):
            for c in range(3):
                m.pane(3.9, 1.45, s * 10.03, y, -4.2 + c * 4.2, rot)
        m.slab(20.24, 0.12, 14.24, y=y + 0.95, color="#74787e")
    m.sign("REST INN PEACE", 30.0, -5.6, 2.1, "#35d8ff", 18.4, mat="neon")
    # the machine house with louvres, the cooling towers, ducts between them
    with m.at(-5.4, m.h, 2.6):
        m.block(6.0, 2.6, 5.0, corner=0.05, color="#7a7e82")
        for k in range(7):
            m.slab(4.6, 0.08, 0.2, y=0.5 + k * 0.26, z=2.55, pitch=30, color="#4a4e52")
        m.slab(6.3, 0.14, 5.3, y=2.65, color="#5a5e62")
        m.aerials = None
    for x in (1.4, 4.6, 7.8):
        with m.at(x, m.h, 3.9):
            m.part("lathe", pts=[(1.2, 0), (1.2, 0.35), (1.05, 1.3), (1.25, 2.0), (1.15, 2.0), (0.95, 1.4), (0, 1.35)], seg=16, color="#9aa0a4", mat="metal")
            for a in range(3):
                m.slab(1.9, 0.05, 0.26, y=1.72, rot=a * 60 + 14, color="#33363a")
            m.part("disc", 0, 1.78, 0, r=0.2, h=0.12, seg=8, color="#33363a")
    m.duct([(-2.4, 1.0, 2.6), (0.0, 1.0, 2.6), (0.0, 1.0, 0.2), (8.2, 1.0, 0.2), (8.2, 0.0, 0.2)], 0.42)
    m.duct([(-2.4, 0.5, 4.2), (-0.6, 0.5, 4.2), (-0.6, 0.5, -1.4), (-8.6, 0.5, -1.4), (-8.6, 0.0, -1.4)], 0.28)
    m.aircon(3.0, -2.0, 0, 1.2)
    m.aircon(6.0, -2.0, 0, 1.2)
    m.flood(-1.4, 0.8, color="#d8e8ff")
    m.flood(9.0, 1.6, color="#d8e8ff")
    m.flood(-8.8, -1.0, color="#d8e8ff")
    m.dish(-8.2, 5.4, 20, 1.0)
    m.dish(-1.2, 5.8, -30, 0.7)
    with m.at(-5.4, m.h + 2.7, 2.6):   # the mast
        m.tube([(0, 0, 0), (0, 6.0, 0)], 0.09, "#b8bcc0", seg=6, r2=0.03)
        for a in range(3):
            m.tube([(0, 4.2, 0), (2.2 * math.cos(a * 2.1), 0, 2.0 * math.sin(a * 2.1))], 0.015, STEEL, seg=4, round=0)
        for y in (3.0, 6.0):
            m.part("ball", 0, y, 0, r=0.16, seg=6, color="#ff2a1c", emit=1.0)
    m.stairhouse(7.4, -4.4, 2.6, 2.2, 180)
    return m


def building_tall():
    m = House("building_tall", "a glass tower ~26 x 20 x 32 m: a room behind every pane, a crown of light, a set-back top with its garden and the mast, a cradle for\n"
              "the window cleaners", 26, 20, 32, "#1a2834", "#3a4450")
    m.shell(roof="#3a3e44", parapet=1.1)
    m.slab(26.6, 5, 20.6, y=2.5, color="#23272d")
    m.pane(20.0, 3.8, 0, 2.2, -10.34, shop=1)
    for f in range(9):
        y = 7.1 + f * 2.8
        m.slab(26.3, 0.3, 20.3, y=y - 1.4, color="#4a5866")
        for s, rot in ((-1, 0), (1, 180)):
            for c in range(5):
                m.pane(4.9, 2.4, -10.2 + c * 5.1, y, s * 10.03, rot)
        for s, rot in ((-1, -90), (1, 90)):
            for c in range(4):
                m.pane(4.7, 2.4, s * 13.03, y, -7.4 + c * 4.93, rot)
    for x in (-12.75, -7.65, -2.55, 2.55, 7.65, 12.75):
        for s in (-1, 1):
            m.slab(0.26, 26, 0.24, x=x, y=18.4, z=s * 10.1, color="#5a6876")
    m.tubes(33.3, "#5ae0ff", out=0.18, r=0.1)
    # the set-back top: a glass storey, a deck of planks before it
    with m.at(0, 32, 2.6):
        m.slab(17, 3.6, 10, y=1.8, color="#22303c")
        for s, rot in ((-1, 0), (1, 180)):
            for c in range(4):
                m.pane(3.8, 2.7, -6.2 + c * 4.13, 1.75, s * 5.03, rot)
        for s, rot in ((-1, -90), (1, 90)):
            for c in range(2):
                m.pane(4.4, 2.7, s * 8.53, 1.75, -2.4 + c * 4.8, rot)
        m.slab(17.8, 0.3, 10.8, y=3.75, color="#5a6876")
        m.slab(16.4, 0.05, 9.4, y=3.94, color="#2e3238")
        m.part("lathe", 4.4, 3.95, 0, pts=[(0, 0), (3.6, 0), (3.6, 0.2), (3.4, 0.22), (0, 0.22)], seg=28, color="#4a4e54")   # where helicopters land
        m.part("ring", 4.4, 4.19, 0, r=3.0, thick=0.09, seg=28, color="#ffd24a", emit=0.35)
        m.text("H", 4.4, 4.2, 0, 2.6, "#e8e4dc", face="top", bold=0.07)
        for a in range(8):
            m.part("ball", 4.4 + 3.5 * math.cos(a * math.pi / 4), 4.25, 3.5 * math.sin(a * math.pi / 4), r=0.11, seg=5, color="#5aff8a", emit=1.0)
        m.tube([(-5.2, 3.9, 0), (-5.2, 8.5, 0), (-5.2, 13.5, 0)], 0.22, "#b8bcc0", seg=6, r2=0.04)
        for y in (6.4, 9.2, 12.0):
            m.part("ring", -5.2, y, 0, r=0.7 - y * 0.03, thick=0.05, seg=10, color="#b8bcc0")
        for y in (8.4, 13.5):
            m.part("ball", -5.2, y, 0, r=0.24, seg=6, color="#ff2a1c", emit=1.0)
    for k in range(22):
        m.slab(0.7, 0.05, 4.6, x=-7.9 + k * 0.75, y=32.1, z=-5.2, color=tint("#7a5a3c", m.r.uniform(0.85, 1.15)))
    for x in (-8.6, -5.4, 5.4, 8.6):
        m.tub(x, -3.4, 1.1, 1)
    for x in (-10.8, 10.8):
        for z in (-7.4, -3.0, 1.4, 5.8):
            m.tub(x, z, 1.25, m.r.choice((0, 0, 2)))
    for x in (-9.8, 9.8):
        for z in (-8.4, 8.0):
            m.flood(x, z)
    for x, rot in ((-3.4, 8), (-1.8, -4), (1.6, 5), (3.2, -10)):
        m.lounger(x, -5.6, 180 + rot, m.r.choice(("#e8e4dc", "#d85a4a", "#4a8ac0")))
    m.parasol(0, -5.4, "#d85a4a", 1.4)
    # the cradle over the edge
    with m.at(9.6, 33.0, 9.0):
        m.block(1.6, 1.0, 1.6, y=-0.9, corner=0.06, color="#c8862a")
        for s in (-1, 1):
            m.tube([(1.2 * s, 0.1, 0), (1.2 * s, 0.9, 0.2), (1.2 * s, 0.9, 1.9), (1.2 * s, -4.6, 1.9)], 0.05, "#c8862a", seg=5)
        m.slab(3.4, 0.08, 0.8, y=-5.6, z=1.9, color="#a8acb0")
        for y in (-5.1, -4.6):
            m.tube([(-1.7, y, 1.5), (1.7, y, 1.5), (1.7, y, 2.3), (-1.7, y, 2.3), (-1.7, y, 1.5)], 0.03, "#c8862a", seg=4, round=0)
    return m


def building_cinema():
    m = House("building_cinema", "the Orpheum, a picture house ~24 x 18 x 12 m: a marquee with running lights over glass doors, an upright sign, its name on the roof",
              24, 18, 12, "#6a2a34", "#c8a060")
    m.shell(roof="#3a2a30", parapet=1.0, band=(10.4,))
    m.windows(8.0, 1, 3, 5, 1.6, 2.0, sides=2, sill="#c8a060")
    for x in (-6.8, 0.0, 6.8):
        m.pane(5.4, 2.9, x, 1.7, -9.06, shop=1)
    for x in (-10.6, -3.4, 3.4, 10.6):
        m.part("lathe", x, 0, -9.0, pts=[(0.6, 0), (0.6, 0.4), (0.44, 0.5), (0.4, 5.2), (0.6, 5.5)], seg=12, color="#c8a060")
        for y in (6.6, 8.6):
            m.slab(0.7, 1.8, 0.3, x=x, y=y, z=-9.1, color="#8a4a48")
    # the marquee
    hull = [(-9.6, 0), (-7.4, 3.6), (7.4, 3.6), (9.6, 0)]
    m.part("loft", 0, 3.9, -9.0, pts=[(x, -z) for x, z in hull], prof=[(0, 0), (0, 1.7)], color="#e8dcc0")
    m.part("loft", 0, 5.6, -9.0, pts=[(x * 1.03, -z * 1.05) for x, z in hull], prof=[(0, 0), (0, 0.16)], color="#a02430")
    m.slab(14.4, 1.15, 0.05, y=4.75, z=-12.63, color="#fff0d0", emit=0.62)
    m.text("OPEN CASKET", 0, 4.75, -12.7, 0.72, "#a01c24", bold=0.09)
    rim = [(-9.9, 0.1, 0.1), (-7.6, 0.1, -3.85), (7.6, 0.1, -3.85), (9.9, 0.1, 0.1)]
    for y in (3.85, 5.75):
        m.bulbs([(x, y, -9.0 + z) for x, _, z in rim], 0.62)
    for i in range(7):   # lights in its soffit
        m.slab(1.2, 0.04, 0.7, x=-6 + i * 2, y=3.87, z=-10.6, color="#fff0c8", emit=0.8)
    # the upright sign
    with m.at(0, 0, 0):
        m.slab(0.7, 7.6, 2.4, x=9.0, y=11.2, z=-10.3, color="#2a1a40")
        for i, c in enumerate("ORPHEUM"):
            for s, face in ((1, "right"), (-1, "left")):
                m.text(c, 9.0 + 0.42 * s, 14.2 - i * 1.0, -10.3, 0.78, "#ffb040", face=face, bold=0.1, emit=1.0)
        m.bulbs([(9.0, 7.3, -11.6), (9.0, 15.1, -11.6), (9.0, 15.1, -9.1)], 0.5)
    m.text("ORPHEUM", 0, 12.2, -4.0, 3.3, "#ffb040", face="top", bold=0.06, emit=0.6)
    # the vault over the hall, fans, the stage house
    m.part("loft", 0, 12.05, 4.4, rot=90, pitch=-90, pts=[(math.cos(a * math.pi / 10) * 3.6, math.sin(a * math.pi / 10) * 1.5) for a in range(11)], prof=[(0, -8.6), (0, 8.6)], color="#54424a")
    for k in range(9):
        m.part("loft", 0, 12.05, 4.4, rot=90, pitch=-90, pts=[(math.cos(a * math.pi / 10) * 3.66, math.sin(a * math.pi / 10) * 1.56) for a in range(11)], prof=[(0, -8.6 + k * 2.1), (0, -8.45 + k * 2.1)], color="#6a565e")
    m.flood(-11.0, -1.4, color="#ff90b0")
    m.flood(11.0, 7.6, color="#ff90b0")
    m.aircon(-10.2, 0.4, 0, 0.9)
    m.aircon(-10.2, 2.6, 0, 0.9)
    m.duct([(10.2, 0, 1.0), (10.2, 0.9, 1.0), (10.2, 0.9, 6.0), (8.4, 0.9, 6.0)], 0.34)
    m.stairhouse(-9.4, 6.6, 2.8, 2.6)
    return m


def building_garden():
    m = House("building_garden", "flats ~18 x 16 x 14 m with a garden on the roof: grass, a deck under strings of lights, beds, a glasshouse, somebody's bath", 18, 16, 14, "#8a7a62", "#4a5a52")
    r = m.r
    m.shell(roof="#4a4038", parapet=1.0, band=(3.9,))
    m.windows(5.7, 4, 2.55, 5, 1.6, 1.5, sill="#6a7a70")
    m.pane(5.0, 2.6, -5.6, 1.6, -8.05, shop=1)
    m.pane(5.0, 2.6, 5.6, 1.6, -8.05, shop=1)
    m.slab(2.2, 2.8, 0.1, y=1.4, z=-8.05, color="#2a3a34")
    m.slab(1.4, 1.5, 0.04, y=1.8, z=-8.12, color="#ffd8a0", emit=0.5)
    for f in range(3):   # balconies with things on them
        for x in (-7.2, 0, 7.2):
            y = 4.75 + (f + (x == 0) * 0) * 2.55
            m.slab(2.6, 0.14, 1.3, x=x, y=y, z=-8.65, color="#5a5a52")
            m.tube([(x - 1.25, y, -8.1), (x - 1.25, y + 0.95, -8.1), (x - 1.25, y + 0.95, -9.25), (x + 1.25, y + 0.95, -9.25), (x + 1.25, y + 0.95, -8.1)], 0.035, "#2a3a34", seg=4, round=0)
            for k in range(7):
                m.slab(0.03, 0.9, 0.03, x=x - 1.25 + k * 0.416, y=y + 0.47, z=-9.25, color="#2a3a34")
            m.part("rock", x + r.uniform(-0.8, 0.8), y + 0.95, -9.1, r=0.34, rough=0.4, cuts=0, split=1, seed=r.randrange(99), color="#4a7a3a", col2="#c84a6a")
    y = m.h
    m.slab(9.6, 0.24, 7.4, x=-3.4, y=y + 0.12, z=-3.2, color="#4a7038")   # the lawn, with a path of slabs
    for k in range(6):
        m.slab(0.8, 0.05, 0.7, x=-7.2 + k * 1.5, y=y + 0.27, z=-2.6 + 0.4 * math.sin(k), rot=r.uniform(-14, 14), color="#a8a498")
    for k in range(26):
        m.part("rock", -3.4 + r.uniform(-4.4, 4.4), y + 0.26, -3.2 + r.choice((-3.3, 3.3, r.uniform(-3, 3))), r=r.uniform(0.12, 0.26), rough=0.4, cuts=0, split=1, seed=k, color=r.choice(("#5a8a40", "#c85a7a", "#e0c050", "#8a5ac0", "#5a8a40")))
    for k in range(14):   # the deck
        m.slab(0.42, 0.1, 5.6, x=2.6 + k * 0.44, y=y + 0.1, z=-4.2, color=tint("#8a6a48", r.uniform(0.85, 1.15)))
    posts = [(2.4, -6.8), (8.3, -6.8), (8.3, -1.5), (2.4, -1.5)]
    for x, z in posts:
        m.tube([(x, y, z), (x, y + 2.7, z)], 0.07, "#5a4430", seg=5)
    for (x0, z0), (x1, z1) in (((2.4, -6.8), (8.3, -1.5)), ((8.3, -6.8), (2.4, -1.5)), ((2.4, -6.8), (8.3, -6.8)), ((2.4, -1.5), (8.3, -1.5))):
        n = 9
        pts = [(x0 + (x1 - x0) * k / n, y + 2.65 - 0.5 * math.sin(math.pi * k / n), z0 + (z1 - z0) * k / n) for k in range(n + 1)]
        m.tube(pts[::3], 0.012, "#1a1a1a", seg=3, round=0)
        for p in pts[1:-1]:
            m.part("ball", *p, r=0.1, seg=4, color="#ffd890", emit=0.95)
    m.part("lathe", 5.4, y + 0.15, -4.2, pts=[(0, 0), (0.1, 0), (0.08, 0.7), (0.8, 0.72), (0.8, 0.78), (0, 0.78)], seg=12, color="#a88a60")
    for a in range(4):
        m.slab(0.5, 0.5, 0.5, x=5.4 + 1.2 * math.cos(a * 1.57 + 0.4), y=y + 0.4, z=-4.2 + 1.2 * math.sin(a * 1.57 + 0.4), rot=a * 40, color=r.choice(("#c84a3a", "#3a7a8a", "#d8b040")))
    # the glasshouse, lit
    with m.at(-5.6, y, 4.4):
        m.slab(5.0, 0.5, 3.4, y=0.25, color="#8a4a34")
        for s in (-1, 1):
            m.slab(4.9, 1.3, 0.05, y=1.15, z=1.65 * s, color="#6f9c78", emit=0.16)
            m.slab(4.9, 0.05, 2.0, y=2.25, z=0.84 * s, pitch=26 * s, color="#7aa884", emit=0.18)
            m.slab(0.05, 1.3, 3.3, x=2.45 * s, y=1.15, color="#6f9c78", emit=0.16)
            for k in range(6):
                m.slab(0.07, 0.07, 2.05, x=-2.45 + k * 0.98, y=2.28, z=0.84 * s, pitch=26 * s, color="#e8ece8")
                m.slab(0.07, 1.3, 0.07, x=-2.45 + k * 0.98, y=1.15, z=1.66 * s, color="#e8ece8")
        m.slab(5.0, 0.08, 0.1, y=2.72, color="#e8ece8")
    # raised beds
    for k in range(3):
        with m.at(0.4 + k * 1.5, y, 4.6):
            m.slab(1.1, 0.5, 3.6, y=0.25, color="#6a4a30")
            m.slab(0.95, 0.06, 3.45, y=0.5, color="#33261c")
            for j in range(6):
                m.part("rock", r.uniform(-0.2, 0.2), 0.68, -1.45 + j * 0.58, r=0.27, rough=0.4, cuts=0, split=1, seed=j + k * 7, color=("#4c8a3a", "#7aa040", "#3a7048")[k], col2=("#d84a30", "#7aa040", "#8a4aa0")[k])
    # a bath under the sky
    m.part("lathe", 7.0, y, 4.8, pts=[(0, 0), (1.25, 0), (1.35, 0.8), (1.2, 0.84), (1.1, 0.74), (0, 0.74)], seg=18, color="#7a5638")
    m.part("disc", 7.0, y + 0.78, 4.8, r=1.1, h=0.03, seg=18, color="#1c8494", emit=0.34)
    m.tub(8.0, 1.4, 1.2, 1)
    m.tub(6.0, 1.4, 1.2, 1)
    m.tub(-8.0, 1.4, 1.1, 2)
    m.tub(-0.6, 1.2, 1.3, 0)
    m.tub(-7.6, -6.7, 1.0, 0)
    m.lounger(-2.6, -5.0, 200)
    m.lounger(-1.4, -4.8, 170, "#c84a3a")
    m.parasol(-2.0, -5.6, "#e8b848", 1.2)
    return m


def building_parking():
    m = House("building_parking", "a car park ~26 x 18 x 9 m: open storeys with their light, cars on the top deck between painted bays, the ramp, lamps", 26, 18, 9, "#7a7c7e", "#d8b030")
    r = m.r
    for f in range(4):
        y = f * 3.0
        m.slab(26, 0.45, 18, y=y + 0.05 if f else 0.2, color="#8a8c8c" if f < 3 else "#74767a")
        if f == 3:
            break
        for x in (-12.6, -6.3, 0, 6.3, 12.6):
            for z in (-8.6, 8.6):
                m.slab(0.7, 3.0, 0.7, x=x, y=y + 1.5, z=z, color="#6a6c6e")
        m.slab(24.6, 2.5, 0.2, y=y + 1.6, z=0, color="#4a4c4e")   # what one sees inside: a wall, tubes of light
        for z in (-4.5, 4.5):
            for x in (-9, -3, 3, 9):
                m.slab(2.4, 0.08, 0.16, x=x, y=y + 2.72, z=z, color="#e8f4ff", emit=0.9)
        for s in (-1, 1):
            m.slab(26, 0.95, 0.24, y=y + (0.75 if f else 0.5), z=8.95 * s, color="#9a9c9a")
            m.slab(0.24, 0.95, 18, x=12.95 * s, y=y + (0.75 if f else 0.5), color="#9a9c9a")
    y = 9.28
    for s in (-1, 1):
        m.slab(26, 0.9, 0.28, y=y + 0.4, z=8.9 * s, color="#a0a2a0")
        m.slab(0.28, 0.9, 18, x=12.9 * s, y=y + 0.4, color="#a0a2a0")
        m.slab(26.1, 0.14, 0.34, y=y + 0.9, z=8.9 * s, color="#d8b030")
    for k in range(10):   # the bays
        for s in (-1, 1):
            m.slab(0.12, 0.02, 5.0, x=-11.8 + k * 2.6, y=y + 0.01, z=6.0 * s, color="#d8d4c8")
    m.slab(23.5, 0.02, 0.12, y=y + 0.01, z=0, color="#d8b030")
    for x, rot in ((-6, 0), (4, 180)):   # which way round
        with m.at(x, y + 0.02, 1.6 if rot else -1.6, rot=90 + rot):
            m.part("loft", pts=[(-0.14, 1.4), (0.14, 1.4), (0.14, -0.3), (0.5, -0.3), (0, -1.3), (-0.5, -0.3), (-0.14, -0.3)], prof=[(0, 0), (0, 0.015)], color="#e8e4dc")
    shells = ("shell_flat", "shell_hatch", "shell_flat", "shell_hatch")
    paints = ("#a83a2c", "#3a5a8a", "#c8c4b8", "#4a6a4a", "#c89a3a", "#2c2e32", "#7a4a7a")
    for k, (bay, s) in enumerate(((0, -1), (1, -1), (3, -1), (6, -1), (7, -1), (1, 1), (4, 1), (5, 1), (8, 1))):
        m.part("shell", -10.5 + bay * 2.6, y, 6.0 * s, rot=0 if s < 0 else 180, of=shells[k % 4], color=paints[k % 7], seed=k + 3, lights=0)
    # the ramp's head, the lift, the lamps
    m.slab(3.0, 0.5, 6.0, x=10.6, y=y - 0.06, z=4.6, pitch=0, color="#232426")
    for s in (-1, 1):
        m.slab(0.2, 0.9, 6.0, x=10.6 + 1.6 * s, y=y + 0.4, z=4.6, color="#d8b030" if s < 0 else "#a0a2a0")
    m.slab(3.4, 3.4, 3.4, x=11.0, y=y + 1.7, z=-6.9, color="#5a5e66")
    m.slab(3.7, 0.2, 3.7, x=11.0, y=y + 3.45, z=-6.9, color="#d8b030")
    m.pane(1.6, 2.2, 9.27, y + 1.2, -6.9, rot=-90)
    for x in (-8.0, 0.0, 6.4):
        m.tube([(x, y, 0), (x, y + 4.2, 0)], 0.08, "#4a4c50", seg=6)
        for s in (-1, 1):
            m.tube([(x, y + 4.1, 0), (x, y + 4.3, 1.1 * s)], 0.05, "#4a4c50", seg=5)
            m.slab(0.34, 0.1, 0.7, x=x, y=y + 4.28, z=1.3 * s, color="#fff0d0", emit=1.0)
    m.slab(2.4, 2.4, 0.4, x=-10.6, y=7.0, z=-9.3, color="#1c3a8a")
    m.text("P", -10.6, 7.0, -9.56, 1.7, "#f4f6ff", bold=0.12, emit=1.0)
    return m


def building_hotel():
    m = House("building_hotel", "a hotel ~18 x 15 x 21 m: an upright sign in neon, a canopy with running lights, and on the roof a pool lit from below", 18, 15, 21, "#3f5a62", "#d8c8a0")
    r = m.r
    m.shell(roof="#8a7a68", parapet=1.0, band=(4.3,))
    m.windows(6.2, 6, 2.5, 6, 1.45, 1.55, sill="#c8b890")
    m.pane(6.6, 3.0, -4.6, 1.9, -7.55, shop=1)
    m.pane(6.6, 3.0, 4.6, 1.9, -7.55, shop=1)
    m.slab(2.2, 2.9, 0.1, y=1.45, z=-7.54, color="#ffdca0", emit=0.55)
    m.slab(4.6, 0.35, 3.2, y=3.7, z=-9.1, color="#8a1c28")   # the canopy
    m.bulbs([(-2.3, 3.7, -7.6), (-2.3, 3.7, -10.75), (2.3, 3.7, -10.75), (2.3, 3.7, -7.6)], 0.5)
    for s in (-1, 1):
        m.tube([(2.1 * s, 0, -10.5), (2.1 * s, 3.6, -10.5)], 0.07, "#d8b868", seg=6, mat="metal")
    m.slab(0.6, 11.0, 2.2, x=-8.2, y=14.6, z=-8.7, color="#1c1420")
    for i, c in enumerate("HOTEL"):
        for s, face in ((1, "right"), (-1, "left")):
            m.text(c, -8.2 + 0.36 * s, 18.6 - i * 2.0, -8.7, 1.4, "#ff3a5a", face=face, bold=0.085, emit=1.0)
    k = len(m.lines)
    m.tube([(-8.2, 9.0, -9.9), (-8.2, 20.2, -9.9), (-8.2, 20.2, -7.7)], 0.08, "#ffd24a", seg=4, round=0, mat="neon")
    y = m.h
    # the pool: a coping, water that glows, lane lines, steps
    m.slab(9.4, 0.5, 5.4, x=2.6, y=y + 0.25, z=2.8, color="#d8d0c0")
    m.slab(8.4, 0.05, 4.4, x=2.6, y=y + 0.52, z=2.8, color="#1488a8", emit=0.34)
    for k in range(3):
        m.slab(8.0, 0.02, 0.09, x=2.6, y=y + 0.56, z=1.7 + k * 1.1, color="#1a7a9a", emit=0.35)
    for z in (4.2, 4.7):
        m.tube([(6.5, y + 0.4, z), (6.5, y + 1.3, z), (7.1, y + 1.3, z), (7.1, y + 0.4, z)], 0.04, "#d8dce0", seg=5, mat="metal")
    m.part("ring", 0.6, y + 0.62, 3.4, r=0.42, thick=0.13, seg=12, color="#ff7aa8")
    m.part("ring", 4.4, y + 0.62, 2.2, r=0.42, thick=0.13, seg=12, color="#ffe04a")
    for k in range(6):
        m.lounger(-1.4 + k * 1.6, -1.4, 180, r.choice(("#e8e4dc", "#e8e4dc", "#e87a4a", "#4aa0b8")))
    for x, c in ((-0.6, "#e87a4a"), (2.6, "#e8e4dc"), (5.8, "#4aa0b8")):
        m.parasol(x, -2.2, c)
    # the bar, a lit counter under a thatched roof
    with m.at(-6.2, y, 3.4):
        for sx in (-1, 1):
            for sz in (-1, 1):
                m.tube([(1.3 * sx, 0, 1.1 * sz), (1.3 * sx, 2.3, 1.1 * sz)], 0.07, "#6a4a30", seg=5)
        m.part("lathe", 0, 2.1, 0, pts=[(2.3, 0), (1.3, 0.9), (0, 1.7)], seg=10, color="#a88a54")
        m.slab(2.4, 1.0, 0.5, y=0.5, z=-1.2, color="#5a3a28")
        m.slab(2.3, 0.5, 0.04, y=0.5, z=-1.47, color="#ffb04a", emit=0.8)
    m.stairhouse(-6.4, -4.4, 3.0, 2.4)
    for x in (0.4, 2.4, 4.4, 6.4):
        m.tub(x, -5.6, 1.1, 1)
    m.tub(-8.0, 6.2, 1.3, 2)
    m.tub(8.0, 6.2, 1.3, 2)
    m.tub(-3.0, 6.2, 1.2, 2)
    m.aircon(-6.9, -0.6)
    return m


ALL = (building_a, building_b, building_tall, building_cinema, building_garden, building_parking, building_hotel)

if __name__ == "__main__":
    want = sys.argv[1:]
    for f in ALL:
        if not want or f.__name__ in want:
            f().write()
