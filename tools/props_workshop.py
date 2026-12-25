"""Writes data/models/props_workshop.txt: Lazarus' workshop (src/RenderWorkshop.cpp shows it behind the paddock and the
garage), its tools, and what the workshop's people wear on their heads and faces and hold in their hands.

    python tools/props_workshop.py      (seconds, no Blender)

The room is built where it stands: the lift's middle is the origin, x to the right, the back wall at z = BACK, the
camera on the +z side. Everything that is put into it faces -z like every prop and is turned by the renderer.
"""
import math
import random
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from props_details import FONT, M, MODELS, rect, tint   # noqa: E402

FONT.setdefault("Z", [[(0, 6), (4, 6), (0, 0), (4, 0)]])
FILE = "props_workshop.txt"
LEFT, RIGHT, BACK, FRONT, HIGH = -9.0, 4.7, -3.8, 5.5, 4.3
STEEL, DARK, CHROME, RUBBER = "#6c7076", "#2a2b2e", "#c4c8cc", "#1a1a1c"
ALL = []


def model(note, head=""):
    def wrap(f):
        def make():
            m = M(f.__name__, FILE, note, head)
            f(m)
            return m
        ALL.append(make)
        return f
    return wrap


def bolt(m, x, y, z, r=0.018, **k):
    m.part("disc", x, y, z, r=r, h=0.014, seg=6, color="#8c9096", mat="metal", **k)


def ring_spanner(m, x, y, z, long, color="#a8acb0", **k):
    """A spanner lying in the x-y plane, its ring up."""
    with m.at(x, y, z, **k):
        m.slab(long * 0.11, long * 0.76, 0.012, y=0, color=color, mat="metal")
        m.part("ring", 0, long * 0.42, 0, pitch=90, r=long * 0.1, thick=0.014, seg=10, color=color, mat="metal")
        for s in (-1, 1):
            m.slab(long * 0.07, long * 0.18, 0.014, x=s * long * 0.075, y=-long * 0.44, roll=s * 12, color=color, mat="metal")


# ---------------------------------------------------------------------------------------------------- the room


@model("Lazarus' workshop: a concrete floor in slabs, blockwork painted green below and cream above, a window band onto\n"
       "the evening, a roller door, pipes, the neon sign")
def shop_room(m):
    r = random.Random(7)
    # The floor: slabs with joints, older and newer ones.
    m.slab(RIGHT - LEFT, 0.1, FRONT - BACK, x=(LEFT + RIGHT) / 2, y=-0.075, z=(FRONT + BACK) / 2, color="#24221f")
    nx, nz = 6, 4
    w, d = (RIGHT - LEFT) / nx, (FRONT - BACK) / nz
    for i in range(nx):
        for k in range(nz):
            m.slab(w - 0.018, 0.05, d - 0.018, x=LEFT + (i + 0.5) * w, y=-0.025, z=BACK + (k + 0.5) * d,
                   color=tint("#6a6760", r.uniform(0.86, 1.08)), noise=0.03)
    # Worn yellow lines round the lift, oil, a drain.
    for x0, z0, x1, z1 in ((-2.75, 1.85, 2.75, 1.85), (-2.75, -1.75, 2.75, -1.75), (-2.75, -1.75, -2.75, 1.85), (2.75, -1.75, 2.75, 1.85)):
        n = 7
        for i in range(n):
            if r.random() < 0.12:
                continue
            a, b = (i + 0.04) / n, (i + 0.96) / n
            cx, cz = x0 + (x1 - x0) * (a + b) / 2, z0 + (z1 - z0) * (a + b) / 2
            lw, ld = abs(x1 - x0) * (b - a) or 0.09, abs(z1 - z0) * (b - a) or 0.09
            m.slab(lw, 0.004, ld, x=cx, y=0.002, z=cz, color=tint("#b89428", r.uniform(0.72, 1.0)), noise=0.1)
    for cx, cz, rad in ((-1.7, 2.6, 0.5), (0.8, 0.9, 0.34), (-4.4, 0.6, 0.62), (1.9, 2.3, 0.26), (-0.4, -1.3, 0.4), (3.4, 0.4, 0.3)):
        pts = [(math.cos(a / 13 * math.tau) * rad * r.uniform(0.7, 1.15), math.sin(a / 13 * math.tau) * rad * r.uniform(0.55, 0.9)) for a in range(13)]
        m.part("loft", cx, 0.0, cz, pts=pts, prof=[(0, 0), (-0.02, 0.003)], corner=0.1, color="#47433c", mat="glass")
    m.slab(0.5, 0.006, 0.5, x=-3.4, y=0.003, z=2.3, color=DARK)
    for i in range(7):
        m.slab(0.03, 0.012, 0.46, x=-3.61 + i * 0.07, y=0.006, z=2.3, color=STEEL, mat="metal")

    # The walls: blocks in courses, mortar behind.
    def wall(span, place, open_=()):
        rows, h = 14, HIGH / 14
        n = max(1, round(span / 0.62))
        bw = span / n
        for k in range(rows):
            y = (k + 0.5) * h
            for i in range(-1, n + 1):
                a = i * bw + (bw / 2 if k % 2 else 0.0)
                b = a + bw
                a, b = max(0.0, a), min(span, b)
                if b - a < 0.05:
                    continue
                if any(a < x1 - 0.02 and b > x0 + 0.02 and y - h / 2 < y1 - 0.02 and y + h / 2 > y0 + 0.02 for x0, x1, y0, y1 in open_):
                    # Cut to what is left beside the opening.
                    for x0, x1, y0, y1 in open_:
                        if not (y - h / 2 < y1 - 0.02 and y + h / 2 > y0 + 0.02):
                            continue
                        if a < x0 < b:
                            b = x0
                        elif a < x1 < b:
                            a = x1
                        elif a >= x0 - 0.01 and b <= x1 + 0.01:
                            a = b = 0
                    if b - a < 0.05:
                        continue
                base = "#31503f" if k < 5 else "#9a9078"
                place((a + b) / 2, y, b - a - 0.012, h - 0.012, tint(base, r.uniform(0.86, 1.07) * (0.9 if k == 0 else 1.0)))

    door = (LEFT + 1.2, LEFT + 4.6)            # the roller door
    win = (-1.95, 1.55, 2.15, 3.44)            # the window band
    m.slab(RIGHT - LEFT, HIGH, 0.1, x=(LEFT + RIGHT) / 2, y=HIGH / 2, z=BACK - 0.16, color="#4a463e")
    wall(RIGHT - LEFT, lambda x, y, w_, h_, c: m.slab(w_, h_, 0.1, x=LEFT + x, y=y, z=BACK - 0.05, color=c, noise=0.05),
         ((door[0] - LEFT, door[1] - LEFT, 0, 3.01), (win[0] - LEFT, win[1] - LEFT, win[2], win[3])))
    m.slab(0.1, HIGH, FRONT - BACK, x=RIGHT + 0.16, y=HIGH / 2, z=(FRONT + BACK) / 2, color="#4a463e")
    wall(FRONT - BACK, lambda z, y, w_, h_, c: m.slab(0.1, h_, w_, x=RIGHT + 0.05, y=y, z=BACK + z, color=c, noise=0.05))
    m.slab(RIGHT - LEFT, 0.05, 0.03, x=(LEFT + RIGHT) / 2, y=5 * HIGH / 14, z=BACK + 0.012, color="#1f2a24")
    m.slab(0.03, 0.05, FRONT - BACK, x=RIGHT - 0.012, y=5 * HIGH / 14, z=(FRONT + BACK) / 2, color="#1f2a24")
    # Pilasters and the steel girder on them.
    for x in (-3.9, -2.45, 2.15):
        m.box(0.34, HIGH, 0.2, x=x, y=HIGH / 2, z=BACK + 0.09, color="#5a564c")
        m.box(0.4, 1.0, 0.24, x=x, y=0.5, z=BACK + 0.1, color="#b89428")
        for i in range(3):
            m.slab(0.41, 0.12, 0.25, x=x, y=0.2 + i * 0.32, z=BACK + 0.1, roll=20, color="#1b1b1b")
    for y in (3.86, 4.12):
        m.slab(RIGHT - LEFT, 0.03, 0.26, x=(LEFT + RIGHT) / 2, y=y, z=BACK + 0.32, color="#7a3a26")
    m.slab(RIGHT - LEFT, 0.26, 0.03, x=(LEFT + RIGHT) / 2, y=3.99, z=BACK + 0.32, color="#6a3222")
    # The window band: steel frames, the evening outside, one pane broken and boarded up.
    x0, x1, y0, y1 = win
    cols, rows = 7, 3
    pw, ph = (x1 - x0) / cols, (y1 - y0) / rows
    for i in range(cols):
        for k in range(rows):
            x, y = x0 + (i + 0.5) * pw, y0 + (k + 0.5) * ph
            if (i, k) == (5, 0):
                m.slab(pw, ph, 0.03, x=x, y=y, z=BACK - 0.05, color="#7a6242")
                continue
            sky = ("#d88a52", "#8a6a86", "#4a5684")[k]
            m.slab(pw, ph, 0.02, x=x, y=y, z=BACK - 0.08, color=tint(sky, r.uniform(0.88, 1.08)), emit=0.42, noise=0.02)
    for i in range(cols + 1):
        m.slab(0.05 if i in (0, cols) else 0.03, y1 - y0, 0.06, x=x0 + i * pw, y=(y0 + y1) / 2, z=BACK - 0.03, color="#26302c")
    for k in range(rows + 1):
        m.slab(x1 - x0, 0.05 if k in (0, rows) else 0.03, 0.06, x=(x0 + x1) / 2, y=y0 + k * ph, z=BACK - 0.03, color="#26302c")
    m.box(x1 - x0 + 0.3, 0.07, 0.22, x=(x0 + x1) / 2, y=y0 - 0.04, z=BACK + 0.08, color="#6e6a60")
    # The roller door: curved slats in their rails, the drum above.
    n = 18
    for i in range(n):
        m.part("box", (door[0] + door[1]) / 2, 0.09 + i * 2.92 / n, BACK - 0.03, w=door[1] - door[0], h=2.92 / n - 0.012, d=0.05,
               round=0.02, color=tint("#5a6a74", r.uniform(0.9, 1.06)), mat="metal")
    m.slab(door[1] - door[0], 0.1, 0.08, x=(door[0] + door[1]) / 2, y=0.05, z=BACK - 0.02, color=DARK)
    for x in door:
        m.box(0.14, 3.05, 0.16, x=x, y=1.52, z=BACK + 0.02, color="#b89428")
    m.part("disc", (door[0] + door[1]) / 2, 3.2, BACK + 0.12, roll=90, r=0.19, h=door[1] - door[0] + 0.2, seg=14, color="#4e5a62")
    # Pipes and the switch box.
    m.tube([(-2.2, 0.0, BACK + 0.08), (-2.2, 3.6, BACK + 0.08), (-2.0, 3.72, BACK + 0.08), (1.85, 3.72, BACK + 0.08), (1.95, 3.6, BACK + 0.08), (1.95, 0.0, BACK + 0.08)], 0.035, "#8a5a3a", n=3, seg=8, mat="metal")
    m.tube([(2.45, 1.6, BACK + 0.07), (2.45, 4.2, BACK + 0.07)], 0.018, "#3a3c40", seg=6)
    m.box(0.36, 0.5, 0.14, x=2.52, y=1.45, z=BACK + 0.07, color="#7c8488", mat="metal")
    m.part("disc", 2.44, 1.5, BACK + 0.15, pitch=90, r=0.035, h=0.05, seg=10, color="#c02818")
    m.part("disc", 2.6, 1.5, BACK + 0.15, pitch=90, r=0.03, h=0.04, seg=10, color="#40c050", emit=0.7)
    # The neon sign: a black board, the name in tubes, a wrench under it.
    m.box(1.72, 0.66, 0.06, x=3.27, y=2.98, z=BACK + 0.06, color="#121214")
    m.text("LAZARUS", 3.27, 3.05, BACK + 0.13, 0.235, "#ff3a2a", face="back", bold=0.06, emit=1)
    m.tube([(2.6, 2.79, BACK + 0.13), (3.94, 2.79, BACK + 0.13)], 0.012, "#40d8ff", seg=6, emit=1)
    # A clock that stopped, last year's calendar from Graves & Sons, notes.
    with m.at(3.0, 2.32, BACK + 0.05):
        m.part("disc", pitch=90, r=0.19, h=0.05, seg=20, color="#1c1c1e")
        m.part("disc", 0, 0, 0.01, pitch=90, r=0.165, h=0.05, seg=20, color="#d8d2bc")
        m.slab(0.014, 0.1, 0.008, x=-0.02, y=0.045, z=0.04, roll=24, color="#141414")
        m.slab(0.01, 0.14, 0.008, x=0.045, y=0.05, z=0.04, roll=-40, color="#141414")
    with m.at(3.62, 2.14, BACK + 0.02):
        m.slab(0.42, 0.62, 0.012, color="#cfc8b0")
        m.slab(0.38, 0.3, 0.014, y=0.13, z=0.002, color="#2a3444")
        m.front([(-0.05, 0.02), (0.05, 0.02), (0.07, 0.14), (0.03, 0.26), (-0.03, 0.26), (-0.07, 0.14)], -0.012, -0.004, color="#7a4a2a")
        for k in range(3):
            for i in range(6):
                m.slab(0.035, 0.03, 0.013, x=-0.15 + i * 0.06, y=-0.09 - k * 0.07, z=0.002, color="#a02a1c" if (i, k) == (5, 1) else "#5a564a")
    for x, y, c in ((4.2, 2.36, "#d8d0a8"), (4.28, 2.06, "#c8b8a0"), (4.1, 2.02, "#b8c4c8")):
        m.slab(0.17, 0.22, 0.01, x=x, y=y, z=BACK + 0.012, roll=r.uniform(-8, 8), color=c)


# ---------------------------------------------------------------------------------------------------- the lift


@model("the lift's piston in the floor")
def shop_lift(m):
    m.part("disc", y=0.006, r=0.62, h=0.03, seg=28, color="#4a4c50", mat="metal")
    m.part("lathe", pts=[(0.34, 0.0), (0.34, 0.06), (0.29, 0.09), (0.2, 0.09)], seg=28, color="#b89428")
    for i in range(10):
        a = i * math.tau / 10
        bolt(m, math.cos(a) * 0.52, 0.024, math.sin(a) * 0.52)
    m.part("lathe", pts=[(0.17, 0.02), (0.17, 0.62), (0.21, 0.64), (0.21, 0.68)], seg=24, color="#d0d4d8", mat="metal")


@model("what stands on the piston and carries the car: two rails, their crossbars, four rubber pads (its top at y = 0)")
def shop_lift_top(m):
    for x in (-0.46, 0.46):
        m.box(0.17, 0.1, 2.7, x=x, y=-0.09, color="#b8301e")
        for z in (-1.15, 1.15):
            m.part("disc", x, -0.022, z, r=0.085, h=0.045, seg=12, color=RUBBER)
            m.slab(0.175, 0.105, 0.16, x=x, y=-0.09, z=z * 1.14, color="#d8b030")
    for z in (-0.42, 0.42):
        m.box(1.0, 0.09, 0.15, y=-0.1, z=z, color="#9a2818")
    m.part("disc", y=-0.13, r=0.3, h=0.05, seg=16, color=STEEL, mat="metal")


# ---------------------------------------------------------------------------------------------------- the furniture


@model("the workbench under its pegboard: a vice, a lamp, drawers, jars, the radio")
def shop_bench(m):
    r = random.Random(3)
    for i in range(5):
        m.box(2.6, 0.06, 0.148, y=0.9, z=-0.3 + i * 0.15, color=tint("#7a5a38", r.uniform(0.85, 1.1)), round=0.006)
    for x in (-1.22, 1.22):
        for z in (-0.3, 0.3):
            m.box(0.08, 0.87, 0.08, x=x, y=0.435, z=z, color="#3c4a44")
    m.slab(2.4, 0.03, 0.56, y=0.22, color="#4a4238")
    m.block(0.62, 0.6, 0.6, x=0.86, y=0.26, color="#8a2c1e")
    for k in range(3):
        m.box(0.56, 0.17, 0.03, x=0.86, y=0.37 + k * 0.19, z=-0.31, color=tint("#a8382a", 1 - k * 0.04))
        m.tube([(0.72, 0.4 + k * 0.19, -0.34), (1.0, 0.4 + k * 0.19, -0.34)], 0.012, CHROME, seg=6, mat="metal")
    for x, c in ((-0.9, "#2c5a7a"), (-0.45, "#b89428"), (0.1, "#5a5e62")):
        m.part("lathe", x, 0.235, 0.05, pts=[(0.0, 0.0), (0.13, 0.0), (0.135, 0.02), (0.135, 0.28), (0.12, 0.3), (0.0, 0.3)], seg=14, color=c, mat="metal")
    # The vice.
    with m.at(-0.95, 0.93, -0.28):
        m.block(0.17, 0.12, 0.2, color="#3a5a72")
        m.box(0.2, 0.09, 0.07, y=0.16, z=-0.06, color="#3a5a72")
        m.box(0.2, 0.09, 0.05, y=0.16, z=-0.16, color="#30495c")
        m.part("gun", y=0.09, z=-0.22, r=0.017, len=0.16, seg=8, color=CHROME, mat="metal")
        m.tube([(-0.12, 0.06, -0.3), (0.12, 0.12, -0.3)], 0.009, CHROME, seg=6, mat="metal")
    # The lamp on its arm: what it lights is the renderer's business.
    m.part("disc", 0.55, 0.945, 0.2, r=0.08, h=0.025, seg=12, color=DARK)
    m.tube([(0.55, 0.95, 0.2), (0.48, 1.25, 0.22), (0.3, 1.42, 0.02)], 0.012, DARK, seg=6)
    m.part("cone", 0.26, 1.38, -0.02, pitch=62, r=0.1, r2=0.03, len=0.16, seg=12, color="#2c5a44")
    m.part("sphere", 0.245, 1.34, -0.05, r=0.035, seg=8, color="#ffe0a0", emit=1)
    # The radio, a mug, jars of screws, rags, a box of spark plugs.
    with m.at(-0.42, 0.93, 0.16, rot=8):
        m.block(0.34, 0.2, 0.14, color="#6a3a22", corner=0.03)
        m.part("disc", -0.08, 0.1, -0.072, pitch=90, r=0.062, h=0.01, seg=14, color="#c8b890")
        m.slab(0.13, 0.05, 0.01, x=0.075, y=0.13, z=-0.072, color="#e8c070", emit=0.6)
        m.tube([(0.14, 0.2, 0.03), (0.24, 0.5, 0.03)], 0.004, CHROME, seg=4, mat="metal")
    m.part("lathe", -0.12, 0.93, -0.15, pts=[(0.0, 0.0), (0.04, 0.0), (0.042, 0.09), (0.036, 0.09), (0.034, 0.02), (0.0, 0.02)], seg=12, color="#d8d2c0")
    for i, c in enumerate(("#8a8c90", "#a07840", "#5a5c60")):
        m.part("lathe", 0.86 + i * 0.13, 0.93, 0.2, pts=[(0.0, 0.0), (0.048, 0.0), (0.048, 0.1), (0.04, 0.12), (0.04, 0.135), (0.0, 0.135)], seg=10, color=c, mat="glass")
        m.part("disc", 0.86 + i * 0.13, 1.07, 0.2, r=0.045, h=0.02, seg=10, color="#b02a1c")
    m.part("bag", 0.95, 0.93, -0.12, w=0.26, h=0.05, d=0.2, full=0.5, color="#a83a2c", rot=20)
    for i in range(4):
        m.part("gun", 0.1 + i * 0.05, 0.945, -0.2, rot=10, r=0.009, len=0.07, seg=6, color="#d8d8d0" if i % 2 else CHROME)
    # The pegboard and what hangs on it, the outline of what does not.
    m.box(2.6, 1.0, 0.035, y=1.72, z=0.37, color="#8a7450")
    m.slab(2.66, 0.05, 0.05, y=2.23, z=0.365, color="#4a3c28")
    for i in range(7):
        ring_spanner(m, -1.16 + i * 0.105, 1.86 + i * 0.012, 0.335, 0.4 - i * 0.03)
    with m.at(-0.22, 1.86, 0.33):   # a hammer
        m.slab(0.03, 0.34, 0.03, y=-0.05, color="#8a6a40")
        m.box(0.16, 0.06, 0.055, y=0.14, color=STEEL, mat="metal")
    with m.at(0.02, 1.86, 0.335):   # a saw
        m.tube([(-0.02, 0.16, 0), (0.12, 0.16, 0), (0.12, -0.14, 0), (-0.02, -0.14, 0)], 0.008, "#b02a1c", seg=5)
        m.slab(0.012, 0.3, 0.004, x=-0.02, color=CHROME, mat="metal")
        m.box(0.04, 0.1, 0.03, x=0.0, y=-0.2, color="#b02a1c")
    for i, c in enumerate(("#b02a1c", "#d8a020", "#2c5a7a", "#b02a1c")):   # screwdrivers
        with m.at(0.3 + i * 0.075, 1.9, 0.335):
            m.part("disc", 0, 0.08, 0, r=0.017, h=0.1, seg=8, color=c)
            m.part("disc", 0, -0.06, 0, r=0.005, h=0.2, seg=5, color=CHROME, mat="metal")
    for i in range(2):   # pliers
        with m.at(0.68 + i * 0.13, 1.88, 0.335):
            for s in (-1, 1):
                m.tube([(s * 0.006, 0.1, 0), (s * 0.018, 0.0, 0), (s * 0.03, -0.14, 0)], 0.009, "#2c5a7a" if i else "#c04020", seg=5)
    m.part("ring", 1.08, 1.92, 0.34, pitch=90, r=0.12, thick=0.03, seg=18, color="#1c1c1e")   # a fan belt and a cable
    m.part("ring", 1.1, 1.9, 0.33, pitch=90, r=0.085, thick=0.018, seg=16, color="#d87020")
    m.front([(-0.06, -0.1), (0.06, -0.1), (0.1, 0.12), (0.05, 0.16), (-0.05, 0.16), (-0.1, 0.12)], 0.349, 0.351, x=-0.62, y=1.42, color="#5a4a30")   # the coffin-shaped gap
    for i in range(5):
        m.part("disc", 0.2 + i * 0.13, 1.4, 0.31, pitch=90, r=0.035 + 0.004 * i, h=0.05, seg=12, color=CHROME, mat="metal")


@model("a red tool trolley, one drawer open, tools on top")
def shop_trolley(m):
    m.block(0.72, 0.78, 0.46, y=0.12, color="#b02418", corner=0.03, mat="paint")
    for k in range(5):
        out = 0.16 if k == 3 else 0.0
        y = 0.19 + k * 0.142
        m.box(0.64, 0.12, 0.03 + out, y=y, z=-0.24 - out / 2, color=tint("#c42a1c", 0.95 + 0.02 * k), mat="paint", round=0.006)
        m.slab(0.56, 0.018, 0.02, y=y + 0.042, z=-0.262 - out, color=CHROME, mat="metal")
    for x in (-0.28, 0.28):
        for z in (-0.16, 0.16):
            m.part("disc", x, 0.06, z, roll=90, r=0.06, h=0.04, seg=12, color=RUBBER)
    m.tube([(0.36, 0.72, -0.18), (0.44, 0.74, -0.18), (0.44, 0.74, 0.18), (0.36, 0.72, 0.18)], 0.014, CHROME, seg=6, mat="metal")
    m.slab(0.66, 0.01, 0.4, y=0.905, color=RUBBER)
    ring_spanner(m, -0.16, 0.92, 0.02, 0.34, pitch=90, rot=30)
    ring_spanner(m, 0.02, 0.92, -0.06, 0.26, pitch=90, rot=-14)
    with m.at(0.2, 0.93, 0.05, rot=50):   # an air wrench
        m.part("gun", r=0.032, len=0.18, y=0.02, seg=10, color="#d8a020")
        m.box(0.04, 0.035, 0.13, x=0.05, z=0.05, rot=70, y=0.012, color=DARK)
    m.part("lathe", 0.26, 0.91, -0.12, pts=[(0.0, 0.0), (0.035, 0.0), (0.035, 0.12), (0.012, 0.16), (0.006, 0.2), (0.0, 0.2)], seg=10, color="#c8a020")


@model("steel shelves with oil, filters, cartons, headlamps, a skull in a jar")
def shop_shelf(m):
    r = random.Random(11)
    for x in (-0.95, 0.95):
        for z in (-0.2, 0.2):
            m.slab(0.05, 2.3, 0.05, x=x, y=1.15, z=z, color="#4c5c68", mat="metal")
    for k in range(4):
        m.box(1.96, 0.035, 0.46, y=0.16 + k * 0.62, color="#5a6a76", mat="metal")
    for k in range(4):
        x, y = -0.88, 0.18 + k * 0.62
        while x < 0.8:
            kind = r.choice(("can", "can", "box", "filter", "bottle", "lamp"))
            if k == 2 and -0.1 < x < 0.12:
                # What Lazarus could not raise.
                m.part("lathe", x + 0.12, y, -0.05, pts=[(0.0, 0.0), (0.11, 0.0), (0.115, 0.02), (0.115, 0.26), (0.0, 0.28)], seg=14, color="#7ab88a", mat="glass", emit=0.25)
                m.part("disc", x + 0.12, y + 0.29, -0.05, r=0.1, h=0.03, seg=14, color=DARK)
                m.part("sphere", x + 0.12, y + 0.14, -0.12, rx=0.055, ry=0.062, rz=0.05, seg=10, color="#e8e0c8")
                for s in (-1, 1):
                    m.part("sphere", x + 0.12 + s * 0.022, y + 0.145, -0.168, r=0.014, seg=6, color="#141414")
                x += 0.27
            elif kind == "can":
                c = r.choice(("#b02a1c", "#2c5a7a", "#d8a020", "#3a6a44", "#c8c0a8"))
                m.block(0.2, 0.27, 0.13, x=x + 0.1, y=y, z=-0.05, color=c, corner=0.02, mat="paint")
                m.slab(0.13, 0.1, 0.008, x=x + 0.1, y=y + 0.13, z=-0.118, color="#e0d8c0")
                m.part("disc", x + 0.15, y + 0.285, -0.05, r=0.022, h=0.03, seg=8, color=DARK)
                x += 0.24
            elif kind == "box":
                w, h = r.uniform(0.24, 0.36), r.uniform(0.16, 0.3)
                m.box(w, h, 0.32, x=x + w / 2, y=y + h / 2, color=tint("#9a7a50", r.uniform(0.85, 1.1)), round=0.006)
                m.slab(w, 0.012, 0.05, x=x + w / 2, y=y + h, z=0, color="#b89a68")
                x += w + 0.04
            elif kind == "filter":
                for q in range(2):
                    m.part("disc", x + 0.08, y + 0.05 + q * 0.1, -0.05, r=0.07, h=0.09, seg=14, color=r.choice(("#d87020", "#e0d8c0", "#2c5a7a")))
                x += 0.18
            elif kind == "bottle":
                for q in range(2):
                    m.part("lathe", x + 0.05 + q * 0.11, y, -0.06 + q * 0.05, pts=[(0.0, 0.0), (0.045, 0.0), (0.045, 0.17), (0.018, 0.22), (0.018, 0.25), (0.0, 0.25)], seg=10, color=r.choice(("#1c1c1e", "#3a6a44", "#5a3a22")), mat="glass")
                x += 0.23
            else:
                m.part("disc", x + 0.11, y + 0.11, -0.06, pitch=80, r=0.105, h=0.09, seg=18, color=CHROME, mat="metal")
                m.part("disc", x + 0.11, y + 0.112, -0.11, pitch=80, r=0.088, h=0.02, seg=18, color="#dce8ec", mat="glass")
                x += 0.25


@model("an engine crane, a V8 hanging in its chain")
def shop_hoist(m):
    c = "#d8a020"
    for x in (-0.42, 0.42):
        m.box(0.09, 0.09, 1.7, x=x * 0.95, y=0.12, z=-0.3, color=c)
        for z in (-1.1, 0.5):
            m.part("disc", x * 0.95, 0.05, z, roll=90, r=0.05, h=0.05, seg=10, color=RUBBER)
    m.box(0.95, 0.09, 0.1, y=0.12, z=0.5, color=c)
    m.box(0.11, 1.75, 0.11, y=0.98, z=0.5, color=c)
    m.part("bar", from_=None, to='"0,2.2,-0.95"', r=0.05, seg=4, color=c, **{"from": '"0,1.78,0.58"'})
    m.part("bar", to='"0,1.92,-0.08"', r=0.035, seg=8, color=STEEL, mat="metal", **{"from": '"0,0.95,0.42"'})
    m.part("bar", to='"0,1.3,0.27"', r=0.055, seg=10, color="#b02a1c", **{"from": '"0,0.8,0.46"'})
    for i in range(7):
        m.part("ring", 0, 2.12 - i * 0.075, -0.93, pitch=90 if i % 2 else 0, roll=0 if i % 2 else 90, r=0.026, thick=0.012, seg=8, color=STEEL, mat="metal")
    # The engine.
    with m.at(0, 1.18, -0.93, rot=24):
        for s in (-1, 1):
            m.tube([(0, 0.44, 0), (s * 0.13, 0.25, -s * 0.2)], 0.008, STEEL, seg=5, mat="metal")
        m.box(0.34, 0.34, 0.62, color="#4a4c4e", mat="metal")
        m.box(0.24, 0.16, 0.56, y=-0.22, color="#3a3230")
        for s in (-1, 1):
            with m.at(s * 0.17, 0.13, 0, roll=-s * 42):
                m.box(0.18, 0.16, 0.58, color="#5a5c5e", mat="metal")
                m.box(0.16, 0.07, 0.54, y=0.11, color="#b02a1c", mat="paint")
            for k in range(4):
                z = -0.21 + k * 0.14
                m.tube([(s * 0.26, 0.06, z), (s * 0.36, 0.0, z), (s * 0.36, -0.16, z * 0.6), (s * 0.3, -0.26, 0.1)], 0.021, "#8a5a3a", n=2, seg=6, mat="metal")
        m.box(0.2, 0.06, 0.3, y=0.22, color="#8a8c90", mat="metal")
        m.part("disc", 0, 0.3, 0, r=0.14, h=0.09, seg=18, color=CHROME, mat="metal")
        m.part("disc", 0, -0.08, -0.34, pitch=90, r=0.1, h=0.04, seg=16, color=STEEL, mat="metal")
        m.part("disc", 0.1, 0.12, -0.34, pitch=90, r=0.06, h=0.04, seg=14, color=STEEL, mat="metal")
        for i in range(5):
            m.part("fin", 0, 0.05, -0.38, roll=i * 72, h=0.17, root=0.05, tip=0.07, thick=0.01, sweep=0, color="#d8a020")


@model("the welding bottles on their cart, hoses and torch hung over them")
def shop_bottles(m):
    m.box(0.62, 0.05, 0.36, y=0.12, color="#3c4a54")
    for x in (-0.3, 0.3):
        m.part("disc", x, 0.12, 0.16, roll=90, r=0.12, h=0.06, seg=16, color=RUBBER)
    m.tube([(-0.26, 0.12, 0.16), (-0.26, 1.35, 0.18), (0.26, 1.35, 0.18), (0.26, 0.12, 0.16)], 0.018, "#3c4a54", seg=6)
    for x, c, top in ((-0.15, "#7a2436", 1.18), (0.15, "#2a5a8a", 1.36)):
        m.part("lathe", x, 0.145, -0.02, pts=[(0.0, 0.0), (0.115, 0.0), (0.12, 0.02), (0.12, top - 0.16), (0.09, top - 0.05), (0.035, top), (0.035, top + 0.06), (0.0, top + 0.06)], seg=18, color=c, mat="paint")
        m.part("disc", x, top + 0.24, -0.02, r=0.028, h=0.05, seg=8, color="#c8a040", mat="metal")
        for s in (-1, 1):
            m.part("disc", x + s * 0.045, top + 0.25, -0.07, pitch=90, r=0.035, h=0.02, seg=12, color="#e0dcc8")
        m.part("ring", x, 0.8, -0.02, r=0.125, thick=0.012, seg=18, color=STEEL, mat="metal")
    m.tube([(-0.15, 1.4, -0.06), (-0.3, 1.0, -0.2), (-0.12, 0.62, -0.22), (0.12, 0.9, -0.2), (0.24, 1.3, -0.05), (0.3, 1.36, 0.16)], 0.012, "#b02a1c", n=5, seg=6)
    m.tube([(0.15, 1.56, -0.06), (0.32, 1.1, -0.2), (0.12, 0.54, -0.23), (-0.14, 0.86, -0.2), (0.2, 1.24, -0.08), (0.28, 1.36, 0.16)], 0.012, "#2a6a4a", n=5, seg=6)


@model("a hanging lamp with an enamel shade (its cable's end at y = 1.2)")
def shop_lamp(m):
    m.tube([(0, 0.2, 0), (0, 1.2, 0)], 0.008, "#141414", seg=5)
    m.part("lathe", pts=[(0.04, 0.24), (0.06, 0.2), (0.09, 0.12), (0.25, 0.02), (0.27, 0.0), (0.262, 0.0), (0.24, 0.015), (0.08, 0.1), (0.0, 0.12)], seg=22, color="#2c5a44", mat="paint")
    m.part("lathe", pts=[(0.255, 0.002), (0.235, 0.012), (0.08, 0.095), (0.0, 0.11)], seg=22, color="#fff0c8", emit=0.75)
    m.part("sphere", y=0.045, r=0.045, seg=10, color="#fff4d8", emit=1)


@model("the fence's goods: an open crate with rockets in straw, a closed one, a case of watches")
def shop_goods(m):
    r = random.Random(5)
    for x, z, w, h, d, open_ in ((0.0, 0.1, 0.95, 0.52, 0.6, True), (0.92, 0.15, 0.7, 0.66, 0.55, False)):
        for s in (-1, 1):
            for k in range(4):
                m.slab(w, h / 4 - 0.012, 0.025, x=x, y=(k + 0.5) * h / 4, z=z + s * d / 2, color=tint("#7a6242", r.uniform(0.82, 1.1)))
                m.slab(0.025, h / 4 - 0.012, d, x=x + s * w / 2, y=(k + 0.5) * h / 4, z=z, color=tint("#7a6242", r.uniform(0.82, 1.1)))
            for q in (-1, 1):
                m.slab(0.07, h, 0.02, x=x + q * (w / 2 - 0.05), y=h / 2, z=z + s * (d / 2 + 0.02), color="#5a4630")
        if open_:
            m.part("rock", x, h - 0.1, z, rx=w * 0.46, ry=0.09, rz=d * 0.44, r=0.4, rough=0.3, cuts=0, color="#c8a850")
            for i in range(4):
                with m.at(x - 0.27 + i * 0.18, h + 0.02, z, rot=r.uniform(-12, 12)):
                    m.part("gun", r=0.05, len=0.42, seg=10, color="#3c5a3c")
                    m.part("cone", 0, 0, -0.27, r=0.05, r2=0.006, len=0.13, seg=10, color="#b02a1c")
            m.slab(w, 0.03, d, x=x - 0.16, y=0.36, z=z - d / 2 - 0.26, pitch=62, color="#6e5638")
        else:
            m.box(w + 0.03, 0.04, d + 0.03, x=x, y=h + 0.02, z=z, color="#6e5638")
            m.front([(-0.09, 0), (0.09, 0), (0.0, 0.17)], z * 0 + 0.0, 0.004, x=x, y=0.24, color="#b02a1c")
    with m.at(0.95, 0.7, 0.12, rot=-14):
        m.box(0.5, 0.06, 0.32, y=0.03, color="#2a1c16")
        m.box(0.5, 0.32, 0.04, y=0.2, z=0.17, pitch=-14, color="#2a1c16")
        m.slab(0.44, 0.012, 0.26, y=0.062, color="#7a1c28")
        for i in range(4):
            m.part("disc", -0.16 + i * 0.105, 0.075, 0.02, r=0.032, h=0.016, seg=12, color="#d8b050", mat="metal")
            m.part("disc", -0.16 + i * 0.105, 0.083, 0.02, r=0.025, h=0.006, seg=12, color="#ece6d0")


# ---------------------------------------------------------------------------------------------------- the people's things
#
# hats: the origin on the crown over the head's middle, +z where the face looks. faces: the origin on the tip of the
# nose. held things: the origin in the fist, +y along them.


def goggles(m, y, z, r=0.03, glass="#3a5a5c", strap="#2a1c14", half=0.082):
    m.tube([(-half, y, z - 0.09), (-half * 0.86, y, z - 0.035), (-0.034, y, z), (0.034, y, z), (half * 0.86, y, z - 0.035), (half, y, z - 0.09)], 0.012, strap, n=2, seg=5)
    for s in (-1, 1):
        m.part("disc", s * 0.034, y, z + 0.012, pitch=90, rot=s * 14, r=r, h=0.022, seg=14, color="#8a7040", mat="metal")
        m.part("disc", s * 0.034, y, z + 0.024, pitch=90, rot=s * 14, r=r * 0.8, h=0.008, seg=14, color=glass, mat="glass")


def leather_helmet(m, color="#5a3a22"):
    """On the crown."""
    m.part("dome", 0, -0.1, -0.012, rx=0.096, ry=0.112, rz=0.118, r=0.1, seg=16, color=color)
    m.part("lathe", 0, -0.1, -0.012, pts=[(0.098, -0.012), (0.102, 0.0), (0.098, 0.012)], sx=1, seg=16, color=tint(color, 0.7))
    m.tube([(0, 0.013, -0.012), (0, -0.02, 0.07), (0, -0.09, 0.104)], 0.006, tint(color, 0.7), n=2, seg=5)
    for s in (-1, 1):
        m.part("sphere", s * 0.09, -0.15, -0.02, rx=0.014, ry=0.055, rz=0.045, r=0.05, seg=10, color=tint(color, 0.92))


@model("Lazarus' yellow moustache, his monocle, a spanner behind one ear, a pencil behind the other")
def wear_lazarus(m):
    for s in (-1, 1):
        m.tube([(s * 0.004, -0.021, 0.006), (s * 0.03, -0.031, 0.004), (s * 0.062, -0.027, -0.01), (s * 0.088, -0.006, -0.022), (s * 0.09, 0.014, -0.022)], 0.014, "#d8a420", n=3, seg=7, r2=0.004)
        m.part("sphere", s * 0.028, -0.026, 0.0, rx=0.034, ry=0.012, rz=0.014, r=0.03, seg=8, color="#e0ae2c")
        m.part("sphere", s * 0.032, 0.062, -0.012, rx=0.018, ry=0.005, rz=0.008, r=0.02, seg=6, color="#c89a28")
    m.part("ring", 0.034, 0.036, -0.004, pitch=90, r=0.023, thick=0.007, seg=16, color="#c8a040", mat="metal")
    m.part("disc", 0.034, 0.036, -0.006, pitch=90, r=0.021, h=0.003, seg=16, color="#b8d0d8", mat="glass")
    ring_spanner(m, 0.094, 0.075, -0.085, 0.17, roll=-22, rot=80)
    m.part("gun", -0.092, 0.05, -0.07, pitch=24, r=0.005, len=0.15, seg=6, color="#e0b030")


@model("Gertie's welder's cap")
def wear_gertie_hat(m):
    m.part("dome", 0, -0.075, -0.01, rx=0.122, ry=0.115, rz=0.14, r=0.12, seg=18, color="#a81e18", mat="paint")
    m.part("loft", 0, -0.078, 0.005, pts=[(math.cos(a / 18 * math.tau) * 0.138, math.sin(a / 18 * math.tau) * 0.17 + 0.012) for a in range(18)], prof=[(0, 0), (0, 0.012), (-0.012, 0.018)], color="#8a1812", mat="paint")
    m.tube([(0, 0.044, -0.03), (0, 0.03, 0.06), (0, -0.04, 0.125)], 0.01, "#8a1812", n=3, seg=6)


@model("Gertie's cigarette, soot on her cheeks")
def wear_gertie(m):
    m.tube([(0.018, -0.045, -0.014), (0.036, -0.054, 0.05)], 0.0055, "#ece8dc", seg=6)
    m.part("sphere", 0.0365, -0.0543, 0.053, r=0.007, seg=6, color="#ff7a30", emit=1)


@model("Otto's goggles, up on his forehead, and his ears")
def wear_otto(m):
    goggles(m, 0.094, -0.022, glass="#2c6a6c")
    for s in (-1, 1):
        m.part("sphere", s * 0.108, 0.008, -0.1, rot=s * 24, rx=0.01, ry=0.036, rz=0.026, r=0.03, seg=10, color="#d8946c")


@model("Dr. Weld's bun")
def wear_viola_hat(m):
    m.part("sphere", 0, 0.0, -0.05, rx=0.055, ry=0.045, rz=0.055, r=0.05, seg=14, color="#4a4a50")
    m.part("ring", 0, -0.022, -0.05, r=0.05, thick=0.018, seg=16, color="#26262a")


@model("Dr. Weld's spectacles and her surgical mask")
def wear_viola(m):
    for s in (-1, 1):
        m.part("ring", s * 0.032, 0.03, 0.0, pitch=90, r=0.022, thick=0.004, seg=16, color="#1c1c1e")
        m.tube([(s * 0.054, 0.034, 0.0), (s * 0.08, 0.03, -0.09)], 0.0025, "#1c1c1e", seg=4)
        m.tube([(s * 0.05, -0.02, -0.012), (s * 0.082, 0.02, -0.09)], 0.002, "#d8ece8", seg=4)
    m.tube([(-0.01, 0.034, 0.004), (0.01, 0.034, 0.004)], 0.003, "#1c1c1e", seg=4)
    m.part("sphere", 0, -0.034, -0.03, rx=0.055, ry=0.043, rz=0.044, r=0.05, seg=16, color="#7ac4b8")
    for k in range(3):
        m.tube([(-0.044, -0.022 - k * 0.013, 0.0), (0, -0.024 - k * 0.013, 0.0155), (0.044, -0.022 - k * 0.013, 0.0)], 0.0018, "#5aa89c", n=3, seg=4)


@model("Pia's feathers")
def wear_pia_hat(m):
    for x, y, z, roll, pitch, c in ((0.06, 0.0, -0.03, -38, -20, "#3a3c44"), (0.075, -0.03, -0.05, -62, -28, "#565a66"), (0.05, 0.01, -0.06, -24, -42, "#2a2c32"), (-0.07, -0.02, -0.04, 50, -26, "#4a4c56")):
        with m.at(x, y, z, roll=roll, pitch=pitch):
            m.front([(-0.004, 0.0), (0.004, 0.0), (0.02, 0.07), (0.015, 0.14), (0.0, 0.19), (-0.014, 0.13), (-0.017, 0.06)], -0.002, 0.002, color=c)
            m.tube([(0, 0, 0), (0, 0.18, 0)], 0.0028, "#d8d4c8", seg=4)


@model("Sister Perpetua's racing helmet over the veil")
def wear_perpetua_hat(m):
    # The veil first: black, down the back and over the shoulders.
    m.part("dome", 0, -0.13, -0.062, rx=0.112, ry=0.135, rz=0.112, r=0.1, seg=16, color="#121216")
    m.part("loft", 0, -0.42, -0.055, pts=[(0.1, 0.055), (0.13, 0.0), (0.12, -0.06), (0.06, -0.1), (-0.06, -0.1), (-0.12, -0.06), (-0.13, 0.0), (-0.1, 0.055)],
           prof=[(0.06, 0.0), (0.035, 0.1), (0.0, 0.2), (-0.01, 0.3)], corner=0.03, color="#141418")
    with m.at(0, 0.024, 0.006):
        leather_helmet(m)
        goggles(m, -0.075, 0.108, glass="#5a6a70")


@model("Sister Perpetua's wimple")
def wear_perpetua(m):
    m.part("ring", 0, 0.012, -0.045, pitch=90, r=0.079, thick=0.028, seg=22, color="#ece8e0")
    m.part("lathe", 0, -0.235, -0.085, pts=[(0.0, 0.0), (0.168, 0.0), (0.172, 0.012), (0.13, 0.07), (0.088, 0.13), (0.076, 0.17), (0.0, 0.17)], seg=22, color="#ece8e0")


@model("Crowbar Colin's green woollen hat")
def wear_colin_hat(m):
    m.part("dome", 0, -0.09, -0.012, rx=0.104, ry=0.125, rz=0.122, r=0.11, seg=18, color="#24402c")
    m.part("lathe", 0, -0.092, -0.012, pts=[(0.106, -0.026), (0.114, -0.02), (0.114, 0.018), (0.106, 0.024)], seg=22, ribs=22, rib=0.05, color="#2e5038")


@model("Professor Fizzwick's bow tie, soot round his eyes, and what the last experiment left of his hair")
def wear_fizz(m):
    for s in (-1, 1):
        m.part("sphere", s * 0.032, 0.034, -0.026, rx=0.024, ry=0.02, rz=0.012, r=0.02, seg=10, color="#1c1814")
        m.part("sphere", s * 0.032, 0.034, -0.0165, rx=0.011, ry=0.0085, rz=0.006, r=0.01, seg=8, color="#f0ece0")
        m.part("sphere", s * 0.032, 0.034, -0.011, r=0.0042, seg=6, color="#141414")
        m.front([(0, -0.006), (s * 0.05, -0.024), (s * 0.05, 0.024), (0, 0.006)][::s], -0.012, 0.0, x=0, y=-0.13, color="#6a1424")
    m.part("sphere", 0, -0.13, -0.004, r=0.011, seg=8, color="#8a1c30")


@model("Professor Fizzwick's hair, straight up")
def wear_fizz_hat(m):
    r = random.Random(9)
    for i in range(34):
        a = i * 2.39996
        q = math.sqrt((i + 0.5) / 34)
        x, z = math.cos(a) * 0.082 * q, math.sin(a) * 0.098 * q - 0.02
        y = -0.03 - 0.075 * q * q
        h = r.uniform(0.09, 0.17) * (1 - 0.35 * q)
        m.tube([(x * 0.9, y - 0.02, z * 0.9), (x * 1.25, y + h * 0.45, z * 1.2 - 0.004), (x * 1.6 + r.uniform(-0.02, 0.02), y + h, z * 1.45 + r.uniform(-0.02, 0.02))],
               0.019, tint("#dcd8d0", r.uniform(0.84, 1.06)), n=2, seg=5, r2=0.002)


@model("Stamps McForge's moustache and his watchmaker's glass")
def wear_stamps(m):
    for s in (-1, 1):
        m.tube([(s * 0.004, -0.026, 0.0), (s * 0.02, -0.03, -0.002), (s * 0.042, -0.026, -0.014)], 0.0045, "#17130f", n=2, seg=5, r2=0.001)
    m.part("disc", 0.033, 0.034, 0.0, pitch=90, r=0.019, h=0.036, seg=14, color="#1c1c1e")
    m.part("disc", 0.033, 0.034, 0.019, pitch=90, r=0.014, h=0.004, seg=14, color="#c8dce4", mat="glass")
    m.tube([(0.052, 0.034, -0.005), (0.085, 0.045, -0.08)], 0.002, "#8a8c90", seg=4)


@model("Blind Bart's aviator cap")
def wear_bart_hat(m):
    with m.at(0, 0.0, 0.0):
        leather_helmet(m, "#4a3424")
        goggles(m, -0.062, 0.106, glass="#5a6a70")


@model("Blind Bart's beard and his glasses, thick as bottles")
def wear_bart(m):
    r = random.Random(4)
    m.part("rock", 0, -0.075, -0.048, r=0.06, rx=0.07, ry=0.058, rz=0.048, rough=0.32, cuts=0, freq=5, color="#7c7872")
    for i in range(9):
        a = (i - 4) / 4.0
        m.tube([(a * 0.052, -0.09, -0.02 - abs(a) * 0.03), (a * 0.06, -0.14 + abs(a) * 0.02, -0.02 - abs(a) * 0.03)], 0.014, tint("#8a867e", r.uniform(0.86, 1.1)), seg=5, r2=0.002)
    for s in (-1, 1):
        m.tube([(s * 0.004, -0.023, 0.0), (s * 0.036, -0.036, -0.008)], 0.011, "#8a867e", seg=6, r2=0.003)
        m.part("ring", s * 0.035, 0.034, 0.004, pitch=90, r=0.029, thick=0.01, seg=18, color="#17130f")
        m.part("disc", s * 0.035, 0.034, 0.002, pitch=90, r=0.027, h=0.012, seg=18, color="#e8ecec", mat="glass")
        m.part("disc", s * 0.031, 0.034, 0.0095, pitch=90, r=0.011, h=0.002, seg=12, color="#3a2a1c")


@model("Valkyrie Val's winged helmet")
def wear_val_hat(m):
    m.part("dome", 0, -0.115, -0.01, rx=0.098, ry=0.125, rz=0.118, r=0.1, seg=18, color="#b4bac0", mat="metal")
    m.part("lathe", 0, -0.115, -0.01, pts=[(0.1, -0.012), (0.108, 0.0), (0.1, 0.012)], seg=20, color="#d8b050", mat="metal")
    m.part("cone", 0, 0.035, -0.01, pitch=90, r=0.02, r2=0.004, len=0.06, seg=10, color="#d8b050", mat="metal")
    for s in (-1, 1):
        for k in range(4):
            with m.at(s * (0.1 + k * 0.004), -0.09 + k * 0.012, -0.0 - k * 0.016, roll=-s * (10 + k * 9), pitch=-8 - k * 9):
                m.side([(0.018, 0.0), (0.024, 0.11 - k * 0.012), (0.0, 0.2 - k * 0.028), (-0.02, 0.1), (-0.018, 0.0)], -0.004, 0.004, color=tint("#f0ece0", 1 - 0.06 * k))


@model("Val's braids")
def wear_val(m):
    for s in (-1, 1):
        pts = [(s * 0.076, 0.0, -0.1), (s * 0.098, -0.07, -0.085), (s * 0.108, -0.16, -0.06), (s * 0.1, -0.26, -0.02), (s * 0.094, -0.36, 0.0)]
        for k in range(8):
            t = k / 7 * 3.999
            i, f = int(t), t - int(t)
            q = [pts[i][a] + (pts[i + 1][a] - pts[i][a]) * f for a in range(3)]
            m.part("sphere", q[0], q[1], q[2], roll=(18 if k % 2 else -18), rx=0.021 - k * 0.0008, ry=0.03, rz=0.02, r=0.02, seg=8, color=tint("#b8481c", 1.06 if k % 2 else 0.9))
        m.part("disc", s * 0.094, -0.385, 0.0, r=0.012, h=0.016, seg=8, color="#d8b050", mat="metal")


@model("Ruth's scar")
def wear_ruth(m):
    m.tube([(0.03, 0.07, -0.014), (0.036, 0.034, -0.012), (0.042, 0.004, -0.02)], 0.002, "#a04a3a", n=2, seg=4)


@model("a spanner")
def hold_spanner(m):
    m.slab(0.026, 0.24, 0.01, y=0.08, color=CHROME, mat="metal")
    m.part("ring", 0, 0.225, 0, pitch=90, r=0.026, thick=0.013, seg=12, color=CHROME, mat="metal")
    for s in (-1, 1):
        m.slab(0.016, 0.05, 0.012, x=s * 0.02, y=-0.055, roll=s * 12, color=CHROME, mat="metal")


@model("a cutting torch, its flame")
def hold_torch(m):
    m.part("disc", y=0.02, r=0.016, h=0.17, seg=8, color="#c8a040", mat="metal")
    m.tube([(0, 0.1, 0), (0, 0.24, 0), (0.0, 0.3, 0.035)], 0.007, "#c8a040", n=3, seg=6, mat="metal")
    m.part("sphere", 0, 0.325, 0.05, rx=0.007, ry=0.022, rz=0.007, r=0.01, seg=8, color="#80c8ff", emit=1)
    m.tube([(0, -0.07, 0), (0.05, -0.2, 0.02), (0.02, -0.42, 0.08)], 0.008, "#1c1c1e", n=3, seg=5)


@model("a telephone receiver")
def hold_phone(m):
    m.tube([(0, -0.07, 0.0), (0, 0.0, -0.018), (0, 0.09, -0.018), (0, 0.16, 0.0)], 0.013, "#17171a", n=3, seg=8)
    for y in (-0.075, 0.165):
        m.part("disc", 0, y, 0.012, pitch=90, r=0.026, h=0.024, seg=14, color="#17171a")
    m.tube([(0, 0.18, 0.0), (0.03, 0.3, -0.03), (0.0, 0.42, -0.1)], 0.004, "#17171a", n=3, seg=4)   # the cable, cut


@model("a crowbar")
def hold_crowbar(m):
    m.tube([(0, -0.22, 0), (0, 0.42, 0), (0.0, 0.49, 0.02), (0.0, 0.5, 0.07), (0.0, 0.46, 0.1)], 0.013, "#8a2a1c", n=3, seg=6, mat="metal")


@model("the Professor's flask of something green")
def hold_flask(m):
    m.part("lathe", y=-0.05, pts=[(0.0, 0.0), (0.05, 0.004), (0.07, 0.035), (0.072, 0.06)], seg=18, color="#48e050", emit=0.75)
    m.part("lathe", y=-0.05, pts=[(0.073, 0.058), (0.06, 0.1), (0.022, 0.125), (0.02, 0.2), (0.026, 0.205)], seg=18, color="#b8d8cc", mat="glass")
    for x, y, r_ in ((0.012, 0.2, 0.01), (-0.008, 0.235, 0.014), (0.014, 0.275, 0.009)):
        m.part("sphere", x, y, 0, r=r_, seg=6, color="#a0f0a0", emit=0.4)


@model("Stamps McForge's great rubber stamp")
def hold_stamp(m):
    m.part("lathe", y=-0.09, pts=[(0.0, 0.0), (0.02, 0.0), (0.026, 0.02), (0.016, 0.08), (0.022, 0.17), (0.02, 0.18)], seg=12, color="#2a1810", mat="paint")
    m.part("disc", y=0.115, r=0.075, h=0.045, seg=20, color="#8a1c18", mat="paint")
    m.part("disc", y=0.143, r=0.068, h=0.016, seg=20, color="#1c1c1e")


@model("one of Pia's pigeons, sitting on her hand")
def hold_pigeon(m):
    m.part("sphere", 0, 0.075, -0.01, pitch=24, rx=0.048, ry=0.05, rz=0.085, r=0.06, seg=12, color="#7c828e")
    m.part("sphere", 0, 0.15, 0.052, rx=0.027, ry=0.032, rz=0.028, r=0.03, seg=10, color="#4a5a64")
    m.part("sphere", 0, 0.115, 0.045, rx=0.032, ry=0.032, rz=0.028, r=0.03, seg=10, color="#4a7a68", mat="glass")
    m.part("cone", 0, 0.146, 0.088, rot=180, r=0.008, r2=0.001, len=0.022, seg=6, color="#3a3434")
    for s in (-1, 1):
        m.part("sphere", s * 0.024, 0.158, 0.062, r=0.0055, seg=6, color="#e07020")
        m.part("sphere", s * 0.043, 0.08, -0.03, pitch=22, rx=0.014, ry=0.038, rz=0.082, r=0.05, seg=10, color="#5c626e")
        m.tube([(s * 0.016, 0.04, 0.01), (s * 0.018, 0.0, 0.015)], 0.004, "#c05a4a", seg=4)
    m.box(0.05, 0.012, 0.1, y=0.045, z=-0.115, pitch=-20, color="#3c4048")


@model("Ruth's rifle, held upright")
def hold_rifle(m):
    m.side([(0.0, -0.5), (0.0, -0.12), (0.03, 0.0), (0.03, 0.32), (-0.01, 0.32), (-0.015, -0.02), (-0.055, -0.16), (-0.1, -0.5)], -0.018, 0.018, edge=0.004, color="#5a341c")
    m.part("disc", 0, 0.33, 0.035, r=0.011, h=0.86, seg=8, color="#2a2c30", mat="metal")
    m.box(0.03, 0.2, 0.05, y=0.02, z=0.02, color="#2a2c30", mat="metal")
    m.part("disc", 0, 0.08, 0.075, r=0.017, h=0.26, seg=10, color="#17181a", mat="metal")
    m.tube([(0.018, 0.02, 0.02), (0.05, 0.01, 0.0)], 0.006, CHROME, seg=5, mat="metal")


def main():
    text = ["# Lazarus' workshop and its people's things (docs/DESIGN.md \"The workshop\").", "# Written by tools/props_workshop.py."]
    for f in ALL:
        m = f()
        text += [""] + ["# " + n for n in m.note.split("\n")] + ["model " + m.name + (" " + m.head if m.head else "")] + m.lines
    with open(os.path.join(MODELS, FILE), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(text) + "\n")
    print(FILE, len(ALL), "models,", sum(len(f().lines) for f in ALL), "parts")


if __name__ == "__main__":
    main()
