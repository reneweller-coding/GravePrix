"""The docks' landmarks: a submarine on the quay, the final store of glowing drums, the dry dock with its ship, the
lighthouse; and the gantry crane that carries containers to and fro."""
from common import *

V = "docks"
CONC, WET, HULL = "#5c5e60", "#3a3e42", "#6a2a22"
BOX = ("#a83a24", "#2a5a8a", "#3a7a4a", "#c8a030", "#8a8c8c", "#7a3a6a")


def container(m, x, y, z, color, rot=0.0, L=6.0, door=True):
    with m.at(x, y, z, rot=rot):
        m.slab(L, 2.5, 2.4, y=1.25, color=color)
        n = int(L / 0.6)
        for k in range(n):
            m.slab(0.2, 2.2, 2.5, x=-L / 2 + (k + 0.5) * L / n, y=1.25, color=tint(color, 0.88))
        for q in (0.06, 2.44):
            m.slab(L + 0.06, 0.14, 2.52, y=q, color=tint(color, 0.7))


@model(V, "a submarine on the quay, 33 x 13 m: she missed the sea, a mourning band round her tower, the periscope still looks about", "lamp=1")
def mark_submarine(m):
    m.floor(32, 12.4, z=6.4, color=CONC, h=0.06)
    with m.at(0, 0.7, 7.0, rot=4, roll=-3, pitch=-5):
        p = [(0.0, -13.6), (0.7, -13.2), (1.4, -12.0), (1.95, -9.6), (2.1, -6.0), (2.1, 5.0), (1.7, 9.0), (0.8, 12.6), (0.2, 14.0), (0, 14.0)]
        m.turned(p, y=1.7, color="#2c3238", seg=22, pitch=90, rot=90, mat="paint")
        m.turned([(a * 1.006, b) for a, b in p[1:-2]], y=1.62, color="#5a2620", seg=22, pitch=90, rot=90, sy=0.995)
        m.slab(20, 0.16, 1.7, x=0.4, y=3.8, color="#22272c")
        for k in range(22):
            m.slab(0.1, 0.05, 1.5, x=-8.8 + 0.88 * k, y=3.9, color="#3a4046")
        m.block(5.0, 2.7, 1.7, x=1.6, y=3.8, corner=0.8, edge=0.12, color="#2c3238", mat="paint")
        m.block(5.06, 0.5, 1.76, x=1.6, y=5.3, corner=0.82, color="#111113")
        m.part("loft", 1.6, 4.55, -0.9, pitch=-90, pts=[(-0.36, 0.6), (-0.7, 0.2), (-0.36, -0.7), (0.36, -0.7), (0.7, 0.2), (0.36, 0.6)], prof=[(0, 0), (0, 0.04)], color="#e8e4d8")
        for s in (-1, 1):
            m.part("plate", 2.2, 5.6, 1.7 * s, pts=[(-0.7, -1.0 * s), (0.7, -1.0 * s), (0.5, 0.9 * s), (-0.3, 0.9 * s)][::s], thick=0.14, color="#22272c")
            m.part("plate", -11.8, 1.8, 1.7 * s, pts=[(-1.3, -1.2 * s), (1.2, -1.2 * s), (0.6, 1.4 * s), (-0.9, 1.4 * s)][::s], thick=0.18, color="#22272c")
        m.part("fin", -12.2, 1.6, 0, h=2.6, root=2.6, tip=1.5, sweep=-0.6, thick=0.22, color="#22272c", rot=-90)
        m.move("scope", at=(2.4, 0, 0), axis="y", turn=[(0, 0), (3, 120), (4.5, 120), (7, -60), (9, -60), (11, 0)])
        with m.group("scope"):
            m.bar((2.4, 6.4, 0), (2.4, 8.8, 0), 0.12, "#8c9498", seg=8)
            m.slab(0.34, 0.34, 0.6, x=2.4, y=8.8, z=-0.14, color="#8c9498")
            m.disc(0.14, 0.06, x=2.4, y=8.8, z=-0.45, pitch=90, color="#ff4030", seg=10, emit=0.9)
        m.bar((0.4, 6.4, 0.3), (0.4, 9.4, 0.3), 0.05, "#8c9498")
        m.railing([(5.0, 3.9, -0.8), (9.6, 3.75, -0.6)], 0.8, "#8c9498", every=1.1, r=0.025)
        for z in (-0.7, 0.7):
            for a in range(3):
                m.disc(0.3, 0.1, x=11.4, y=1.7 + 0.6 * (a - 1), z=z, roll=90, pitch=0, color="#111113", seg=10)
        m.vent("steam", 1.0, 6.6, 0, rate=2, r=0.6)
        m.vent("spray", 6.6, 1.2, -2.1, dir=(0.4, 0.6, -2.4), rate=10, r=0.2)
        m.vent("spray", -3.4, 1.8, -2.1, dir=(-0.2, 0.8, -2.0), rate=8, r=0.16)
        # the propeller
        m.move("prop", at=(-14.2, 1.7, 0), axis="x", speed=30)
        with m.group("prop"):
            for a in range(5):
                with m.at(-14.2, 1.7, 0, pitch=72 * a):
                    m.part("loft", 0, 0, 0, roll=18, pitch=-90, pts=[(-0.12, 0.1), (0.12, 0.1), (0.34, 0.9), (0.1, 1.5), (-0.26, 1.2)], prof=[(0, -0.04), (0, 0.04)], color="#c8a040", mat="metal")
    m.part("loft", 1, 0.06, 3.2, pts=[(-9, -1.6), (6, -2.0), (9, 0.2), (4, 2.0), (-7, 1.6)], prof=[(0, 0), (0, 0.03)], color="#1c2a34", mat="water", corner=1.2)
    for x, z in ((-9, 4.8), (-3, 4.6), (4, 4.9), (9, 5.4)):   # props under her
        m.bar((x - 0.6, 0, z - 0.6), (x, 1.6, z + 0.7), 0.16, "#6a4a30")
    m.board(("NO PARKING", "FOR SUBMARINES"), 9.6, 1.9, 1.6, 0.52, lean=40, legs=1, back="#e8e0d0", color="#a8281e")
    for x in (-13.6, -5.0, 14.4):
        m.lamppost(x, 1.2, 4.6)
    m.light(1.6, 5.2, 4.0)


scene(V, "mark_dock_submarine", "mark 1", "box 33 13", "near 4.4", "tall 9", "put mark_submarine x=0 z=0", "put fig_worker x=6 z=2.4 rot=170", "put crowd_small x=-9 z=1.2 rot=180", track="dock_overboard")


@model(V, "the final store, 27 x 17 m: drums that glow, a pit of green water, a fan sign, two men who wear less than they should", "lamp=1")
def mark_drums(m):
    r = random.Random(11)
    m.floor(27, 16.4, z=8.4, color="#55585a", h=0.06)
    # the pit with drums in it
    m.part("loft", -5.6, 0, 6.6, pts=rect(12, 7.6), prof=[(0, 0), (0, 0.7), (-0.3, 0.75), (-0.5, 0.75), (-0.5, 0.2)], color="#8a8678")
    m.slab(11, 0.1, 6.6, x=-5.6, y=0.42, z=6.6, color="#3ac030", emit=0.22)
    for k in range(9):
        m.vent("bubble", -10 + 1.1 * k, 0.5, 4.4 + 0.55 * (k * 3 % 8), rate=1.6, r=0.35, color="#b0ff80")
    m.vent("glow", -5.6, 1.2, 6.6, r=15.0, color="#38a030")
    m.vent("steam", -5.6, 0.6, 6.6, rate=4, r=1.5, wide=4.0, color="#90d880", alpha=0.35)

    def drum(x, y, z, c="#e0b820", rot=0.0, lie=0.0, leak=False):
        with m.at(x, y, z, rot=rot):
            with m.at(0, 0.32 if lie else 0, 0, roll=lie):
                m.turned([(0.33, 0), (0.31, 0.32), (0.34, 0.36), (0.31, 0.64), (0.33, 0.98), (0, 0.96)], color=c, seg=10)
                m.slab(0.4, 0.4, 0.02, y=0.5, z=-0.33, color="#141414")
                m.part("disc", 0, 0.5, -0.35, pitch=90, r=0.14, h=0.02, seg=6, color="#e0b820")
                if leak:
                    m.disc(0.2, 0.02, y=0.98, color="#80ff60", emit=0.9, seg=9)

    for k in range(12):
        drum(-10.4 + r.uniform(0, 9.6), 0.2 + r.uniform(0, 0.2), 3.9 + r.uniform(0, 5.4), rot=r.uniform(0, 360), lie=r.choice((0, 80, 96)), leak=k % 3 == 0)
    for a in range(6):   # racks of them, three high
        for b in range(2):
            for y in range(3):
                if (a + b + y) % 7 != 5:
                    drum(3.2 + 0.86 * a, 0.12 + 1.12 * y, 11.4 + 0.95 * b, leak=(a * 3 + y) % 5 == 0)
    for y in range(3):
        m.slab(5.6, 0.1, 2.0, x=5.3, y=0.08 + 1.12 * y, z=11.9, color="#7a6a4a")
    for x in (2.6, 8.0):
        for z in (10.9, 12.9):
            m.bar((x, 0, z), (x, 3.5, z), 0.07, "#4a5a6a")
    # the hall with a giant sign on its roof
    m.slab(9.0, 4.2, 5.0, x=-6.0, y=2.1, z=13.4, color="#7a7c78")
    m.slab(9.4, 0.3, 5.4, x=-6.0, y=4.3, z=13.4, color="#4a4c4a")
    m.slab(3.4, 3.0, 0.1, x=-8.0, y=1.5, z=10.86, color="#2a2c2c")
    m.pane(2.0, 1.2, -4.0, 2.4, 10.86)
    m.disc(2.0, 0.12, x=-6.0, y=4.55, z=13.4, color="#e0b820", seg=30)
    for a in range(3):
        o = [(math.cos(math.radians(120 * a - 30 + q)) * rr, math.sin(math.radians(120 * a - 30 + q)) * rr) for rr, qs in ((1.75, (0, 20, 40, 60)), (0.5, (60, 30, 0))) for q in qs]
        m.part("loft", -6.0, 4.62, 13.4, pts=o, prof=[(0, 0), (0, 0.06)], color="#141414")
    m.disc(0.3, 0.08, x=-6.0, y=4.64, z=13.4, color="#141414", seg=12)
    # a crane arm that dunks one drum, over and over
    m.move("dunk", dir=(0, 1, 0), slide=[(0, 0), (2, 0), (5, 2.6), (7, 2.6), (9, 0), (10, 0)])
    m.bar((1.4, 0, 7.6), (1.4, 5.6, 7.6), 0.18, "#e0a020")
    m.bar((1.4, 5.5, 7.6), (-4.4, 5.9, 6.4), 0.14, "#e0a020")
    with m.group("dunk"):
        m.bar((-4.0, 5.6, 6.5), (-4.0, 1.6, 6.5), 0.03, "#141414", seg=3)
        drum(-4.0, 0.55, 6.5, leak=True)
        m.vent("glow", -4.0, 0.9, 6.5, r=5.0, color="#80ff60")
    # what has grown here: a fish with legs, a cat with two tails? a plant that glows
    for x, z in ((1.6, 3.2), (11.6, 4.4), (12.2, 9.0)):
        m.part("leaves", x, 0.5, z, r=0.7, size=0.5, n=26, slim=0.3, color="#60c040", col2="#9aff60")
        m.ball(0.26, x, 1.2, z, color="#c0ff80", seg=8, emit=0.8)
    m.board(("SAFE FOR", "24 000 YEARS"), 6.6, 2.0, 2.4, 0.62, lean=38, legs=1, back="#e0b820", color="#141414")
    for x in (-12.6, 0.4, 12.6):
        m.lamppost(x, 1.0, 4.4, light="#c8ffb0")


scene(V, "mark_dock_drums", "mark 1", "box 28 17", "near 4.4", "tall 6", "put mark_drums x=0 z=0", "put fig_worker x=1 z=9.6 rot=70", "put fig_tramp x=9 z=7 rot=-80", track="dock_storage")


@model(V, "a dry dock, 36 x 19 m, a rusty freighter in it on her blocks; sparks at her side, a gallows of cranes, she is called Unsinkable", "lamp=1")
def mark_drydock(m):
    m.floor(36, 18.4, z=9.4, color=CONC, h=0.06)
    # the dock's walls: steps of stone about a dark floor
    for k, (w, d) in enumerate(((34, 14.4), (32.6, 13.0), (31.2, 11.6))):
        m.part("loft", 0, 0, 10.4, pts=rect(w, d), prof=[(0, 0), (0, 1.6 - 0.5 * k), (-0.55, 1.6 - 0.5 * k), (-0.7, 1.1 - 0.5 * k)], color=("#68665f", "#5c5a55", "#504e4a")[k])
    m.slab(30, 0.06, 10.6, y=0.1, z=10.4, color="#232527")
    for k in range(7):
        m.slab(0.9, 0.7, 2.6, x=-10 + 3.3 * k, y=0.45, z=10.4, color="#5a4630")
    # the ship
    X, Z = 0.0, 10.4
    hull = [(-14.0, 0), (-11.0, -2.0), (-7.4, -2.9), (10.6, -2.9), (12.4, -2.2), (12.8, 0), (12.4, 2.2), (10.6, 2.9), (-7.4, 2.9), (-11.0, 2.0)]
    m.part("loft", X, 0.8, Z, pts=hull, prof=[(-1.2, 0), (-0.4, 0.5), (-0.1, 1.4), (0, 2.2)], color=HULL)
    m.part("loft", X, 3.0, Z, pts=hull, prof=[(0.02, 0), (0.08, 1.7), (0.12, 2.0), (-0.1, 2.0), (-0.1, 1.5)], color="#2c343c")
    m.part("loft", X, 4.4, Z, pts=hull, prof=[(-0.2, 0), (-0.2, 0.06)], color="#6a4a34")
    m.part("loft", X, 2.95, Z, pts=hull, prof=[(0.05, 0), (0.05, 0.12)], color="#e0dcd0")
    r = random.Random(3)
    for k in range(22):   # rust runs down her side, patches of red lead
        x = r.uniform(-7, 10.4)
        m.slab(r.uniform(0.15, 0.5), r.uniform(0.5, 1.6), 0.05, x=x, y=r.uniform(3.4, 4.2), z=Z - 3.0, color="#8a4a24")
    for x in (-3.6, 2.4, 6.0):
        m.slab(1.6, 1.0, 0.05, x=x, y=2.0, z=Z - 2.9, color="#c85a34")
    m.text("UNSINKABLE II", -2.0, 4.15, Z - 3.06, 0.72, "#e8e4d8", emit=0.3)
    for k in range(3):   # hatches, derricks; the house aft, a crooked funnel
        m.slab(3.0, 0.5, 3.4, x=-7.4 + 4.4 * k, y=4.7, z=Z, color="#4a5a4a")
        m.slab(3.2, 0.1, 3.6, x=-7.4 + 4.4 * k, y=4.98, z=Z, color="#5a6a58")
    for x in (-5.2, -0.8):
        m.bar((x, 4.4, Z), (x, 9.6, Z), 0.16, "#c8a030")
        for s in (-1, 1):
            m.bar((x, 5.4, Z), (x + 2.8 * s, 8.6, Z - 0.6 * s), 0.08, "#c8a030")
            m.bar((x, 9.5, Z), (x + 2.8 * s, 8.6, Z - 0.6 * s), 0.02, "#141414", seg=3)
    m.slab(4.0, 3.0, 5.0, x=8.8, y=5.9, z=Z, color="#d8d4c8")
    m.slab(3.0, 2.0, 5.6, x=8.4, y=8.4, z=Z, color="#d8d4c8")
    m.slab(3.4, 0.16, 6.2, x=8.4, y=9.45, z=Z, color="#6a6c68")
    for k in range(4):
        m.pane(0.7, 0.7, 7.4 + 0.94 * k, 6.2, Z - 2.53)
    for k in range(4):
        m.pane(0.6, 0.8, 7.3 + 0.74 * k, 8.7, Z - 2.83)
    m.turned([(0.8, 9.4), (0.72, 12.0), (0.6, 12.0), (0.66, 9.6)], 9.6, 0, Z, color="#1c1c1e", seg=16, roll=0)
    m.turned([(0.84, 10.6), (0.8, 11.3)], 9.6, 0, Z, color="#a8281e", seg=16)
    m.vent("smoke", 9.6, 12.2, Z, rate=2, r=0.9, alpha=0.4)
    # the hole in her bow, plugged with a mattress and a lot of planks; the anchor
    m.part("cushion", -8.6, 2.4, Z - 2.62, w=2.2, d=0.7, h=1.4, color="#c8c0a8")
    for k in range(3):
        m.slab(2.8, 0.24, 0.1, x=-8.6, y=2.5 + 0.5 * k, z=Z - 2.95, roll=(-12, 8, -4)[k], color="#9a7a4c")
    # men at work: stagings with sparks
    for x in (-3.6, 4.6):
        m.slab(4.0, 0.1, 0.9, x=x, y=1.7, z=Z - 3.7, color="#9a7a4c")
        for s in (-1.9, 1.9):
            m.bar((x + s, 0.1, Z - 3.7), (x + s, 5.4, Z - 3.7), 0.05, "#a8acb0", seg=4)
        m.vent("spark", x + 0.6, 2.4, Z - 3.1, rate=16, wide=0.1, dir=(0, 0.6, -1.5), when="0:1.3:3.1" if x < 0 else "1.2:2.8:4.0")
        m.vent("glow", x + 0.6, 2.4, Z - 3.6, r=7.0, color="#a8d0ff", when="0:1.3:3.1" if x < 0 else "1.2:2.8:4.0")
    # the travelling crane beside the dock
    m.move("jib", at=(-14.6, 0, 15.6), axis="y", turn=[(0, 20), (6, 100), (9, 100), (15, 20), (18, 20)])
    m.lattice((-14.6, 0.1, 15.6), (-14.6, 9.0, 15.6), 0.8, "#4a6a8a", n=8, r=0.09, thin=0.05)
    with m.group("jib"):
        m.block(1.9, 1.6, 2.4, x=-14.6, y=9.0, z=15.8, corner=0.1, color="#4a6a8a")
        m.lattice((-14.6, 9.6, 15.0), (-14.6, 11.6, 7.4), 0.36, "#4a6a8a", n=9, r=0.06, thin=0.035)
        m.bar((-14.6, 11.6, 7.4), (-14.6, 6.8, 7.4), 0.03, "#141414", seg=3)
        m.slab(1.2, 0.9, 1.2, x=-14.6, y=6.4, z=7.4, color="#6a6e70")
        m.part("sphere", -14.6, 11.9, 7.4, r=0.16, seg=6, color="#ff4a2a", emit=0.95)
    m.board("SHIP SHAPE BY FRIDAY", 7.0, 1.4, 1.2, 0.55, lean=42, legs=1, back="#1c3a5a", color="#f0ece0")
    for x in (-16.0, -4, 14.8):
        m.lamppost(x, 1.4, 4.8)
    for x in (-2.0, 6.6):
        m.light(x, 4.0, Z - 5.4, "#94784e")


scene(V, "mark_dock_drydock", "mark 1", "box 37 19", "near 4.4", "tall 12", "put mark_drydock x=0 z=0", "put fig_worker x=-3 z=5 rot=200", track="dock_keelhaul")


@model(V, "the lighthouse on its rock, 20 x 18 m, 16 m high: its beam goes round, the keeper's cottage, boats that trusted it", "lamp=1")
def mark_lighthouse(m):
    Z = 11.0
    m.part("loft", 0, 0, 8.8, pts=[(math.cos(k * 0.4488) * 9.8, math.sin(k * 0.4488) * 8.4) for k in range(14)], prof=[(0, 0), (0, 0.06)], color="#1c2c38", mat="water", corner=1.0)
    m.part("rock", 0, -0.3, Z, rx=6.4, ry=2.4, rz=5.0, rough=0.2, cuts=6, split=3, seed=5, color="#4a4c4c", col2="#3a3c3c", top="#5c6050")
    r = random.Random(5)
    for k in range(12):
        a = r.uniform(0, 6.28)
        m.part("rock", 7.6 * math.cos(a), -0.1, 9 + 6.4 * math.sin(a), rx=r.uniform(0.5, 1.1), ry=r.uniform(0.5, 1.0), rz=r.uniform(0.5, 1.0), rough=0.3, cuts=4, split=1, seed=k, color="#4a4c4c")
    for k in range(6):   # red and white bands
        y0, y1 = 1.7 + 1.9 * k, 1.7 + 1.9 * (k + 1)
        q = lambda y: 2.0 - 0.075 * (y - 1.7)
        m.turned([(q(y0), y0), (q(y1), y1)], z=Z, color=("#e8e4d8", "#b8281e")[k % 2], seg=24)
    m.slab(1.0, 1.9, 0.2, y=2.7, z=Z - 1.98, color="#3a4a5a")
    for k in range(3):
        m.slab(0.5, 0.8, 0.1, y=5.6 + 2.7 * k, z=Z - 1.82 + 0.2 * k, color="#ffd890", emit=0.8)
    m.disc(2.0, 0.24, y=13.2, z=Z, color="#2a2c30", seg=24)
    m.tube([(1.9 * math.cos(k * 0.349), 14.2, Z + 1.9 * math.sin(k * 0.349)) for k in range(19)], 0.04, "#2a2c30", n=1, seg=4, round=0)
    for x, z, a in ring(12, 1.9):
        m.bar((x, 13.3, Z + z), (x, 14.2, Z + z), 0.035, "#2a2c30", seg=3)
    m.disc(0.95, 1.5, y=14.1, z=Z, color="#fff0c0", seg=16, emit=0.6)
    for x, z, a in ring(8, 1.0):
        m.bar((x, 13.3, Z + z), (x, 14.9, Z + z), 0.04, "#2a2c30", seg=3)
    m.turned([(1.35, 14.8), (1.2, 15.1), (0.3, 15.9), (0.16, 16.3), (0, 16.3)], z=Z, color="#b8281e", seg=18)
    m.move("beam", at=(0, 14.1, Z), axis="y", speed=54)
    with m.group("beam"):
        for s in (-1, 1):
            m.vent("glow", 0, 1.0, Z - 14 * s, r=9.0, color="#a89468")
            m.slab(0.5, 0.9, 0.5, y=14.1, z=Z - 0.95 * s, color="#ffffff", emit=0.95)
    # the cottage, a jetty, boats on the rocks
    with m.at(4.6, 1.2, Z - 1.6, rot=-18):
        m.gable(3.4, 2.6, 2.0, 3.4, wall="#d8d0bc", roof="#4a4640", over=0.25)
        m.pane(0.7, 0.7, -0.9, 1.2, -1.36)
        m.pane(0.7, 0.7, 0.9, 1.2, -1.36)
        m.slab(0.8, 1.6, 0.08, y=0.8, z=-1.34, color="#3a5a7a")
        m.block(0.5, 1.0, 0.5, x=1.0, y=3.0, z=0.3, color="#7a4a3a")
        m.vent("smoke", 1.0, 4.1, 0.3, rate=1.8, r=0.5, alpha=0.4)
    for k in range(7):
        m.slab(1.5, 0.1, 0.5, x=-1.8, y=0.6, z=1.4 + 0.6 * k, color=("#7a6248", "#6c5640")[k % 2])
    for z in (1.6, 3.4, 5.2):
        for s in (-0.7, 0.7):
            m.bar((-1.8 + s, -0.1, z), (-1.8 + s, 1.1, z), 0.08, "#5a4632")
    for x, z, rot, roll, c in ((-6.4, 5.6, 40, 28, "#c8a030"), (6.0, 4.4, -50, -34, "#2a6a8a"), (-7.0, 11.6, 110, 40, "#a83a2a")):
        with m.at(x, 0.4, z, rot=rot, roll=roll):
            m.part("loft", pts=[(0, -2.4), (0.8, -1.1), (0.9, 1.4), (0.6, 1.9), (-0.6, 1.9), (-0.9, 1.4), (-0.8, -1.1)], prof=[(-0.4, -0.4), (0, 0.4), (-0.08, 0.42), (-0.14, 0.1)], color=c)
            m.slab(1.0, 0.9, 0.9, y=0.6, z=0.7, color="#e0dcd0")
            m.bar((0, 0.2, -0.3), (0, 2.6, -0.3), 0.05, "#7a6248")
    m.board("THIS WAY", -5.6, 1.4, 2.0, 0.7, lean=36, legs=1, back="#e8e4d8", color="#b8281e")
    m.light(4.6, 2.8, Z - 5.0, "#8a7048")
    for k in range(3):
        m.vent("spray", (-5, 3, 7)[k], 0.3, (4, 2.8, 8)[k], dir=(0, 2.6, 0), rate=3, r=0.5, wide=1.2, alpha=0.6)


scene(V, "mark_dock_lighthouse", "mark 1", "box 21 18", "near 4.4", "tall 16", "put mark_lighthouse x=0 z=0", track="dock_sailorsgrave")


@model(V, "the gantry crane, 30 x 17 m: it takes a container from one stack to the other, thinks again, and takes it back", "lamp=1")
def move_gantry(m):
    m.floor(30, 16.4, z=8.6, color="#4e5254", h=0.05)
    Y = "#d8a020"
    H = 10.4
    r = random.Random(7)
    for a in range(2):
        for b in range(2):
            for y in range(3 - (a + b) % 2):
                container(m, -10.6 + 0.0, 0.06 + 2.52 * y, 5.2 + 3.0 * b + 3.0 * a * 0, BOX[(a * 2 + b * 3 + y) % 6]) if a == 0 else container(m, 10.6, 0.06 + 2.52 * y, 5.2 + 3.0 * b, BOX[(1 + b * 2 + y) % 6])
    for z in (3.0, 14.4):
        for x in (-6.0, 6.0):
            m.bar((x, 0.4, z), (x * 0.86, H, z), 0.26, Y, seg=8, mat="paint")
            m.block(1.6, 0.7, 0.8, x=x, y=0.05, z=z, color="#2a2c2e")
        m.bar((-5.6, 4.4, z), (5.6, 4.4, z), 0.14, Y)
    for z in (6.6, 9.4):
        m.slab(28, 0.7, 0.4, y=H + 0.3, z=z, color=Y)
        for k in range(14):
            m.slab(0.1, 0.6, 0.44, x=-13 + 2 * k, y=H + 0.3, z=z, color=tint(Y, 0.8))
    for x in (-5.2, 5.2):
        m.slab(0.5, 0.7, 12.2, x=x, y=H - 0.3, z=8.7, color=Y)
    for x in (-13.8, 13.8):
        m.slab(0.4, 0.7, 3.2, x=x, y=H + 0.3, z=8.0, color=Y)
        m.part("sphere", x, H + 0.9, 8.0, r=0.2, seg=6, color="#ff4a2a", emit=0.95)
    T = 24.0
    m.move("trolley", dir=(1, 0, 0), slide=[(0, -10.6), (3, -10.6), (9, 10.6), (15, 10.6), (21, -10.6), (T, -10.6)])
    m.move("hoist", on="trolley", dir=(0, 1, 0), slide=[(0, -4.6), (1, -4.6), (3, 0), (9, 0), (11, -4.6), (13, -4.6), (15, 0), (21, 0), (23, -4.6), (T, -4.6)])
    with m.group("trolley"):
        m.slab(3.0, 0.5, 3.6, y=H + 0.9, z=8.0, color="#3a3e42")
        m.block(1.4, 1.5, 1.4, x=1.6, y=H - 1.2, z=6.0, corner=0.1, color="#c8ccc8")
        m.slab(1.44, 0.6, 1.44, x=1.6, y=H - 0.3, z=6.0, color="#1a242a", mat="glass")
        m.vent("glow", 0, 1.0, 5.6, r=7.0, color="#ffe0a8")
    with m.group("hoist"):
        for s in (-1, 1):
            for q in (-0.7, 0.7):
                m.bar((1.0 * s, H + 0.8, 8.0 + q), (1.0 * s, 9.0, 8.0 + q), 0.03, "#141414", seg=3)
        m.slab(6.0, 0.26, 2.3, y=9.0, z=8.0, color="#c83a24")
        container(m, 0, 6.38, 8.0, "#e06a20")
    for x in (-13.6, 13.6):
        m.lamppost(x, 1.6, 4.8)
    m.light(-9, 6.0, 3.0)
    m.light(9, 6.0, 3.0)


scene(V, "move_dock_gantry", "extra 1", "box 31 17", "near 4.4", "tall 12", "put move_gantry x=0 z=0")
