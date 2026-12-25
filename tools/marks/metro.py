"""The metro's landmarks: a steam engine that took a wrong turning, the great clock, the tunnel borer, two trains that
met."""
from common import *

V = "metro"
TILE, STEEL = "#8a9088", "#5a6066"


def rails(m, x0, x1, z, y=0.12):
    for s in (-0.72, 0.72):
        m.slab(abs(x1 - x0), 0.14, 0.1, x=(x0 + x1) / 2, y=y + 0.12, z=z + s, color="#8c9094", mat="metal")
    n = int(abs(x1 - x0) / 0.9)
    for k in range(n):
        m.slab(0.34, 0.14, 2.3, x=min(x0, x1) + (k + 0.5) * abs(x1 - x0) / n, y=y, z=z, color="#4a3a2c")


def drive(m, x, z, r, color="#a8281e", spokes=8):
    """A driving wheel, seen from the south."""
    m.part("ring", x, r + 0.3, z, pitch=90, r=r - 0.06, thick=0.1, seg=20, color="#2a2a2c")
    m.part("ring", x, r + 0.3, z, pitch=90, r=r - 0.2, thick=0.07, seg=20, color=color)
    m.disc(0.2, 0.3, x=x, y=r + 0.3, z=z, pitch=90, color=color, seg=10)
    for a in range(spokes):
        t = math.radians(360 * a / spokes)
        m.bar((x, r + 0.3, z), (x + math.cos(t) * (r - 0.2), r + 0.3 + math.sin(t) * (r - 0.2), z), 0.05, color, seg=4)


@model(V, "a steam engine in the metro, 32 x 12 m: her wheels turn, her rods go, she steams on the spot; the wagon behind her is a sleeper", "lamp=1")
def mark_steamloco(m):
    Z = 6.6
    m.floor(32, 11.4, z=6.2, color="#4a4844", h=0.05)
    rails(m, -15.6, 15.6, Z)
    X, G = 4.0, "#1e2a24"
    # the boiler, from the smoke box (+x) to the cab
    m.turned([(1.18, -5.4), (1.18, 3.4), (1.28, 3.45), (1.28, 5.4), (1.1, 5.6), (0.5, 5.75), (0, 5.78)], X, 2.9, Z, color=G, seg=24, pitch=90, rot=-90, mat="paint")
    for q in (-4.2, -2.2, -0.2, 1.8, 3.4):
        m.turned([(1.2, q), (1.24, q + 0.02), (1.24, q + 0.16), (1.2, q + 0.18)], X, 2.9, Z, color="#c8a040", seg=24, pitch=90, rot=-90)
    m.turned([(0.4, 3.8), (0.34, 5.0), (0.62, 5.4), (0.56, 5.45), (0.3, 5.2)], X + 4.5, 0, Z, color="#1a1a1c", seg=14)
    m.turned([(0.66, 3.9), (0.6, 4.5), (0.3, 4.75), (0, 4.8)], X + 1.6, 0, Z, color="#c8a040", seg=14, mat="metal")
    m.turned([(0.6, 3.9), (0.55, 4.4), (0.3, 4.6), (0, 4.65)], X - 1.6, 0, Z, color=G, seg=14)
    m.turned([(0.14, 4.0), (0.22, 4.5), (0.1, 4.8), (0, 4.8)], X - 3.4, 0, Z, color="#c8a040", seg=10)
    m.vent("smoke", X + 4.5, 5.6, Z, dir=(-0.4, 3.0, 0), rate=9, r=1.0, color="#4a4a4c", alpha=0.6)
    m.vent("steam", X + 4.4, 0.7, Z - 1.5, dir=(0.6, 0.4, -3.4), rate=9, r=0.5, when="0:1.2:2.4")
    m.vent("steam", X - 3.4, 4.8, Z, dir=(0, 4, 0), rate=10, r=0.4, when="5:6.4:9")
    m.block(2.9, 3.0, 2.9, x=X - 6.6, y=1.5, z=Z, corner=0.1, color=G, mat="paint")
    m.part("loft", X - 6.6, 4.5, Z, pts=rect(3.6, 3.4), prof=[(0, 0), (0, 0.12), (-0.8, 0.5)], color="#1a1a1c")
    m.slab(1.4, 1.1, 0.06, x=X - 6.6, y=3.6, z=Z - 1.46, color="#ff9a40", emit=0.85)
    m.vent("glow", X - 6.6, 2.4, Z - 3.0, r=8.0, color="#ff9040")
    m.slab(12.6, 0.3, 2.8, x=X - 0.6, y=1.72, z=Z, color="#a8281e")
    m.slab(12.6, 0.08, 0.7, x=X - 0.6, y=2.0, z=Z - 1.5, color=G)
    for k, x in enumerate((X - 4.2, X - 1.6, X + 1.0)):
        nm = "wheel%d" % k
        m.move(nm, at=(x, 1.25, Z - 1.2), axis="z", speed=-190)
        with m.group(nm):
            drive(m, x, Z - 1.2, 0.95)
    for x in (X + 3.2, X + 4.8):
        nm = "pony%d" % int(x)
        m.move(nm, at=(x, 0.8, Z - 1.2), axis="z", speed=-360)
        with m.group(nm):
            drive(m, x, Z - 1.2, 0.5, spokes=5)
    # the coupling rod goes round with the wheels
    m.move("rod", path=[(0.45 * math.cos(-q * math.pi / 6), 0.45 * math.sin(-q * math.pi / 6), 0) for q in range(12)], v=2 * math.pi * 0.45 * 190 / 360, flat=1)
    m.block(1.6, 1.0, 0.8, x=X + 4.0, y=1.0, z=Z - 1.6, corner=0.2, color="#1a1a1c")
    m.move("piston", dir=(1, 0, 0), nod=0.45, period=360 / 190)
    with m.group("piston"):
        m.bar((X + 0.6, 1.3, Z - 1.6), (X + 3.8, 1.5, Z - 1.6), 0.07, "#c8ccd0", mat="metal")
        m.bar((X - 4.2, 1.25, Z - 1.5), (X + 1.0, 1.25, Z - 1.5), 0.08, "#c8ccd0", mat="metal")
    for s in (-1, 1):   # her lamps and the cow catcher; a wreath
        m.disc(0.24, 0.2, x=X + 6.0, y=2.0, z=Z + 0.9 * s, roll=90, color="#fff0c0", seg=12, emit=0.95)
    m.disc(0.34, 0.3, x=X + 5.8, y=4.3, z=Z, roll=90, color="#fff0c0", seg=12, emit=0.95)
    m.vent("glow", X + 8.6, 1.2, Z, r=10.0, color="#ffe8b0")
    m.part("loft", X + 6.6, 0.3, Z, pts=[(-0.5, -1.3), (0.9, 0), (-0.5, 1.3)], prof=[(0, 0), (-0.6, 1.0)], color="#a8281e")
    m.part("ring", X + 5.84, 2.9, Z, roll=90, r=0.8, thick=0.14, seg=16, color="#2f6a32")
    # the tender, a wagon of coffins as berths
    m.block(4.2, 1.6, 2.7, x=-6.0, y=1.0, z=Z, corner=0.1, color=G, mat="paint")
    m.part("rock", -6.0, 2.2, Z, rx=1.9, ry=0.9, rz=1.2, rough=0.14, cuts=0, split=3, seed=3, color="#1a1a1c", col2="#2a2a2c")
    m.slab(6.6, 0.3, 2.6, x=-12.0, y=1.2, z=Z, color="#5a4030")
    for x in (-14.2, -9.8, -7.4, -4.8):
        for q in (-0.5, 0.5):
            m.disc(0.42, 0.14, x=x + q, y=0.72, z=Z - 1.2, pitch=90, color="#2a2a2c", seg=14)
    for k in range(4):
        for y in range(2):
            m.coffin(-14.4 + 1.5 * k, 1.35 + 0.62 * y, Z, s=0.92, color=("#7a4a28", "#4a2a18", "#a8743c")[(k + y) % 3], open_=0)
    # what she drove through: bricks, a sign, buffers
    r = random.Random(5)
    for k in range(18):
        m.box(0.6, 0.3, 0.3, x=X + 7.4 + r.uniform(0, 3.6), y=0.16 + 0.24 * r.random(), z=Z + r.uniform(-4, 4), rot=r.uniform(0, 180), roll=r.uniform(-20, 20), color=r.choice(("#8a4a34", "#7a4030", TILE)))
    m.board("WRONG PLATFORM", -4.6, 1.4, 1.6, 0.7, lean=40, legs=1, back="#1c3a6a", color="#f0ece0")
    for x in (-13.6, 0.8, 13.6):
        m.lamppost(x, 1.2, 4.0)


scene(V, "mark_mtr_steamloco", "mark 1", "box 33 12", "near 2", "tall 6", "put mark_steamloco x=0 z=0", "put fig_worker x=2.4 z=2.6 rot=200", track="mtr_endstation")


@model(V, "the great station clock, 19 x 15 m, 9 m high: four faces, a cuckoo that is a reaper, boards of trains that never come", "lamp=1")
def mark_clock(m):
    Z = 7.6
    m.round_floor(7.6, z=Z, color="#6a6e6a", h=0.08)
    for x, z, a in ring(16, 6.6):
        m.slab(1.2, 0.03, 0.5, x=x, y=0.12, z=Z + z, rot=a, color="#a8842c")
    m.turned([(2.6, 0), (2.6, 0.5), (2.0, 0.8), (1.5, 1.2), (1.2, 4.0), (1.7, 4.5), (2.1, 4.7), (2.1, 5.0), (0, 5.0)], z=Z, color="#2f4a3c", seg=20, ribs=16, rib=0.03, mat="paint")
    # its head leans back, tired of the view: so the face looks at the sky, and at you
    F = -2.24
    with m.at(0, 4.9, Z, pitch=42):
        m.slab(4.4, 4.4, 3.2, y=2.3, z=-0.6, color="#2f4a3c")
        for x in (-2.2, 2.2):
            for z in (-2.2, 1.0):
                m.bar((x, 0.0, z), (x, 4.6, z), 0.22, "#c8a040", mat="metal")
                m.ball(0.3, x, 4.8, z, color="#c8a040", seg=8)
        m.part("loft", 0, 4.5, -0.6, pts=rect(5.0, 3.8), prof=[(0, 0), (0, 0.2), (-0.8, 0.8), (-1.6, 1.4)], color="#4a6a58")
        m.disc(1.9, 0.1, y=2.3, z=F, pitch=90, color="#e8dcc0", seg=30, emit=0.3)
        m.part("ring", 0, 2.3, F - 0.04, pitch=90, r=1.92, thick=0.12, seg=30, color="#c8a040")
        for k in range(12):
            a = math.radians(30 * k)
            m.slab(0.14, 0.46 if k % 3 == 0 else 0.26, 0.05, x=1.5 * math.sin(a), y=2.3 + 1.5 * math.cos(a), z=F - 0.07, roll=-30 * k, color="#1a1a1a")
        m.move("minute", at=(0, 2.3, F), axis="z", speed=-60)
        m.move("hour", at=(0, 2.3, F), axis="z", speed=-5)
        with m.group("minute"):
            m.part("loft", 0, 2.3, F - 0.14, pitch=-90, pts=[(-0.09, -0.3), (0.09, -0.3), (0.07, 1.4), (0, 1.55), (-0.07, 1.4)], prof=[(0, 0), (0, 0.04)], color="#1a1a1a")
        with m.group("hour"):
            m.part("loft", 0, 2.3, F - 0.1, pitch=-90, pts=[(-0.12, -0.2), (0.12, -0.2), (0.15, 0.8), (0, 1.05), (-0.15, 0.8)], prof=[(0, 0), (0, 0.04)], color="#a8281e")
    # a door in the stem: a reaper comes out as the cuckoo
    m.move("bird", dir=(0, 0.1, -1), slide=[(0, 0), (6, 0), (6.5, 2.4), (8.5, 2.4), (9, 0), (10, 0)])
    m.slab(1.5, 2.3, 0.08, y=2.3, z=Z - 1.5, color="#17181a")
    with m.group("bird"):
        m.part("shell", 0, 1.1, Z - 0.6, of="fig_reaper", keep=0.4, sx=0.9, sy=0.9, sz=0.9, rot=0)
    m.vent("glow", 0, 5.0, Z - 5.0, r=12.0, color="#6a6048")
    for s in (-1, 1):   # the departure boards
        with m.at(6.9 * s, 0, 5.2, rot=-20 * s):
            for q in (-2.0, 2.0):
                m.bar((q, 0, 0), (q, 4.0, 0), 0.12, "#5a6066")
            m.slab(4.8, 2.7, 0.4, y=3.4, pitch=24, color="#101216")
            with m.at(0, 3.4, -0.24, pitch=24):
                for k, q in enumerate(("STYX   13", "NOWHERE 4", "HOME   -", "HADES   7") if s < 0 else ("LATE", "LATER", "NEVER", "ON TIME")):
                    m.text(q, 0, 0.96 - 0.64 * k, -0.02, 0.44, "#ff5a3a" if (k == 3) == (s > 0) else "#ffc050", emit=0.95)
    for k in range(6):   # the waiting: cases, benches, cobwebs
        a = math.radians(200 + 28 * k)
        x, z = 5.4 * math.cos(a), Z + 5.4 * math.sin(a)
        if k in (1, 4):
            m.bench(x, z, rot=180)
        else:
            m.block(0.9, 0.7, 0.4, x=x, y=0.1, z=z, rot=30 * k, corner=0.08, color=("#6a3a2a", "#2a4a6a", "#5a5a30")[k % 3])
    m.light(0, 4.2, Z - 4.6, "#6a6048")


scene(V, "mark_mtr_clock", "mark 1", "box 19 15", "near 2", "tall 11", "put mark_clock x=0 z=0", "put crowd_small x=3 z=1.4 rot=190", track="mtr_umsteigen")


@model(V, "the tunnel borer, 29 x 13 m: a head of 8 m with a painted grin turns in the rock, a belt spills stones, it has eaten a kiosk", "lamp=1")
def mark_borer(m):
    X, Z, R = 4.6, 7.0, 4.0
    m.floor(28, 12.4, z=6.6, color="#4c4640", h=0.05, corner=1.5)
    rock = random.Random(2)
    for k in range(6):   # the rock it bites, open to the south
        a = math.radians(20 + 32 * k)
        m.part("rock", X + 6.4 + rock.uniform(-0.4, 0.8), 1.0 + 3.6 * math.sin(a) * 0.9, Z + 1.0 + 4.0 * math.cos(a) * 0.8 + 1.0, rx=2.8, ry=2.2, rz=2.2, rough=0.24, cuts=5, split=2, seed=k, color="#5c5448", col2="#443e36")
    m.turned([(R, -3.0), (R, 0), (R - 0.3, 0.3), (R - 0.3, -3.0)], X, R + 0.2, Z, color="#e0a020", seg=32, pitch=90, rot=-90, mat="paint")
    for q in range(10):
        a = math.radians(36 * q)
        m.slab(3.0, 0.16, 0.5, x=X - 1.5, y=R + 0.2 + R * math.sin(a), z=Z + R * math.cos(a), pitch=-math.degrees(a) + 90, color="#1a1a1a")
    m.turned([(R - 0.35, 0), (R - 0.6, 1.4), (R - 1.4, 2.6), (0, 3.0)], X, R + 0.2, Z, color="#3a3c40", seg=26, pitch=90, rot=-90)
    # its head, turned a little to the south so that one sees the grin
    m.move("head", at=(X + 2.2, R + 0.2, Z - 0.5), axis=(0.707, 0, -0.707), speed=34)
    with m.group("head"):
        with m.at(X + 2.2, R + 0.2, Z - 0.5, rot=-45, pitch=0):
            m.disc(R - 0.1, 0.5, pitch=90, color="#b8bcc0", seg=36, mat="metal")
            for a in range(6):
                with m.at(roll=60 * a):
                    m.slab(0.7, R - 0.6, 0.3, y=(R - 0.4) / 2, z=-0.36, color="#d8381e")
                    for q in range(4):
                        m.disc(0.3, 0.2, x=0, y=0.9 + 0.82 * q, z=-0.6, roll=90, pitch=0, color="#2a2c30", seg=10)
                    m.part("cone", 0.8, 2.6, -0.5, r=0.22, len=0.6, seg=5, color="#e8ecf0")
            m.disc(1.0, 0.5, z=-0.3, pitch=90, color="#e0a020", seg=20)
            for s in (-1, 1):
                m.disc(0.24, 0.1, x=0.36 * s, y=0.24, z=-0.6, pitch=90, color="#ffffff", seg=10, emit=0.6)
                m.disc(0.11, 0.1, x=0.36 * s, y=0.24, z=-0.66, pitch=90, color="#1a1a1a", seg=8)
            m.tube([(-0.5, -0.2, -0.6), (0, -0.55, -0.62), (0.5, -0.2, -0.6)], 0.06, "#1a1a1a", n=5, seg=4)
    m.vent("spark", X + 2.4, 2.0, Z - 2.0, dir=(-0.6, 3.0, -2.4), rate=22, wide=2.4)
    m.vent("smoke", X + 3.0, 3.0, Z - 1.0, rate=4, r=1.4, wide=2.6, color="#7a6e60", alpha=0.45)
    # the body behind it: jacks, a train of machines with a belt over them
    for q in range(8):
        a = math.radians(45 * q + 22)
        m.bar((X - 3.0, R + 0.2 + 3.0 * math.sin(a), Z + 3.0 * math.cos(a)), (X - 5.0, R + 0.2 + 2.6 * math.sin(a), Z + 2.6 * math.cos(a)), 0.16, "#c8ccd0", seg=6, mat="metal")
    m.turned([(2.9, -6.4), (2.9, -4.8), (0, -4.8)], X, R + 0.2, Z, color=STEEL, seg=24, pitch=90, rot=-90)
    for k in range(3):
        m.block(3.4, 2.4, 3.4, x=-4.0 - 3.8 * k, y=0.9, z=Z, corner=0.12, color=("#e0a020", "#5a6a72", "#e0a020")[k], mat="paint")
        for q in range(3):
            m.slab(0.7, 0.7, 0.06, x=-5.0 - 3.8 * k + q, y=2.3, z=Z - 1.73, color="#ffe0a0" if (q + k) % 2 else "#1c2428", **({"emit": 0.8} if (q + k) % 2 else {}))
        for q in (-1.0, 1.0):
            m.disc(0.42, 0.2, x=-4.0 - 3.8 * k + q, y=0.5, z=Z - 1.3, pitch=90, color="#2a2a2c", seg=12)
    m.slab(13.0, 0.2, 1.3, x=-7.0, y=4.3, z=Z, roll=3, color="#26262a")
    for x in (-2.6, -6.4, -10.2, -13.0):
        m.bar((x, 3.0, Z), (x, 4.2, Z), 0.1, STEEL)
    for k in range(6):
        nm = "stone%d" % k
        m.move(nm, dir=(-1, -0.05, 0), slide=[(0, 0), (6, 12.6), (6.6, 13.4)], phase=k / 6, show=[(0, 6.2)])
        with m.group(nm):
            m.part("rock", -0.8, 4.7, Z, rx=0.4, ry=0.32, rz=0.4, rough=0.2, cuts=5, split=1, seed=k, color="#6c6254")
    m.part("rock", -13.2, -0.1, Z - 1.4, rx=1.6, ry=1.4, rz=2.2, rough=0.15, cuts=0, split=3, seed=9, color="#5c5448")
    m.slab(1.8, 0.1, 1.4, x=8.6, y=0.9, z=2.6, roll=24, color="#c83a2a")   # what is left of a kiosk
    m.box(0.9, 0.9, 0.9, x=9.4, y=0.5, z=3.4, rot=20, color="#e8e0c8")
    m.board("NEWS", 8.4, 1.3, 1.9, 0.5, lean=30, back="#c83a2a", rot=14)
    m.board("SORRY WRONG STREET", -4.8, 1.4, 1.6, 0.62, lean=40, legs=1, back="#e0a020", color="#1a1a1a")
    for x in (-12.6, 1.0, 12.6):
        m.lamppost(x, 1.0, 4.2)
    m.light(X + 1.0, 4.0, Z - 6.0)


scene(V, "mark_mtr_borer", "mark 1", "box 30 13", "near 2", "tall 9", "put mark_borer x=0 z=0", "put fig_worker x=-1 z=1.6 rot=70", track="mtr_geisterlinie")


@model(V, "two trains that met, 34 x 13 m: one climbed upon the other, sparks at the joint, doors that still open and close", "lamp=1")
def mark_trains(m):
    Z = 6.8
    m.floor(34, 12.4, z=6.6, color="#4a4844", h=0.05)
    rails(m, -16.4, 16.4, Z)

    def coach(name, color, stripe, L=9.4, lit=True, head=0):
        m.slab(L, 0.4, 2.5, y=0.75, color="#2a2c2e")
        for q in (-0.34, 0.34):
            for w in (-0.6, 0.6):
                m.disc(0.42, 2.0, x=q * L + w, y=0.42, pitch=90, color="#2a2a2c", seg=12)
        m.block(L, 2.4, 2.7, y=0.9, corner=0.12, edge=0.22, color=color, mat="paint")
        m.slab(L + 0.02, 0.4, 2.74, y=1.4, color=stripe)
        n = 6
        for k in range(n):
            x = -L / 2 + (k + 0.5) * L / n
            if k in (1, 4):
                m.slab(1.1, 1.8, 0.04, x=x, y=1.95, z=-1.37, color="#1a1e22")
            else:
                m.slab(1.1, 0.8, 0.04, x=x, y=2.4, z=-1.37, color="#ffe4a8" if lit and (k + head) % 3 else "#1c262c", **({"emit": 0.8} if lit and (k + head) % 3 else {}))
        for k in range(3):   # fans and boxes on the roof
            m.block(1.4, 0.24, 1.2, x=-L / 3 + k * L / 3, y=3.28, corner=0.1, color="#8c9094")
        if head:
            s = head
            m.slab(0.05, 1.0, 2.0, x=(L / 2 + 0.01) * s, y=2.5, color="#1c262c")
            for q in (-0.9, 0.9):
                m.disc(0.18, 0.06, x=(L / 2 + 0.03) * s, y=1.4, z=q, roll=90, color="#fff4c8", seg=10, emit=0.95)

    # the lower train: yellow, from the west, its nose crushed
    with m.at(-9.6, 0.24, Z):
        coach("a", "#d8a828", "#2a2a2c", lit=True, head=0)
    with m.at(0.2, 0.24, Z - 0.3, rot=4, roll=-2):
        coach("b", "#d8a828", "#2a2a2c", lit=False, head=1)
    # the upper one: blue, from the east, it climbed on to the roof
    with m.at(4.6, 3.3, Z + 0.1, rot=-6, roll=-13):
        coach("c", "#3a6a9a", "#e8e4d8", lit=True, head=-1)
    with m.at(12.4, 0.3, Z + 1.0, rot=16, roll=-4):
        coach("d", "#3a6a9a", "#e8e4d8", L=7.6, lit=True, head=0)
    m.move("door", dir=(1, 0, 0), slide=[(0, 0), (1.2, 0.9), (3, 0.9), (4.2, 0), (6, 0)])   # a door that will not give up
    with m.group("door"):
        for x in (-12.7, -8.0):
            m.slab(0.56, 1.8, 0.08, x=x, y=2.19, z=Z - 1.42, color="#e8b838")
    m.vent("spark", 0.6, 3.8, Z - 1.5, dir=(0.4, 2.4, -2.2), rate=26, wide=0.6, when="0:0.5:1.7")
    m.vent("spark", 8.6, 1.4, Z - 0.8, dir=(0.2, 2.8, -2.0), rate=24, wide=0.5, when="1:1.4:2.9")
    m.vent("glow", 0.6, 3.0, Z - 3.0, r=9.0, color="#a8d4ff", when="0:0.5:1.7")
    m.vent("glow", 8.6, 1.4, Z - 2.6, r=8.0, color="#a8d4ff", when="1:1.4:2.9")
    m.vent("smoke", 3.4, 3.6, Z, rate=4, r=1.1, wide=1.6, color="#3a3a3c", alpha=0.55)
    r = random.Random(7)
    for k in range(20):   # panels, glass, a seat, straps
        m.box(r.uniform(0.3, 1.2), 0.06, r.uniform(0.2, 0.8), x=r.uniform(-3, 10), y=0.1 + 0.1 * r.random(), z=r.uniform(2.0, 4.6), rot=r.uniform(0, 180), roll=r.uniform(-14, 14), color=r.choice(("#d8a828", "#3a6a9a", "#c8ccd0", "#a8d4e4", "#2a2c2e")))
    m.slab(1.2, 0.2, 0.7, x=6.4, y=0.45, z=2.6, rot=24, color="#a8281e")
    m.slab(1.2, 0.8, 0.16, x=6.5, y=0.85, z=2.95, rot=24, color="#a8281e")
    m.board("MIND THE GAP", -7.0, 1.4, 1.6, 0.75, lean=40, legs=1, back="#1c3a6a", color="#f0ece0")
    for k in range(5):
        m.turned([(0.24, 0), (0.24, 0.04), (0.05, 0.6), (0, 0.6)], -1.6 + 2.2 * k, 0.05, 1.0, color="#e06a20", seg=8)
    for x in (-15.4, -1.6, 12.4):
        m.lamppost(x, 1.0, 4.2)


scene(V, "mark_mtr_trains", "mark 1", "box 35 13", "near 2", "tall 9", "put mark_trains x=0 z=0", "put fig_worker x=3 z=2.4 rot=170", track="mtr_feierabend")
