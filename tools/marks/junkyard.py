"""The junkyard's landmarks: a robot made of cars, the blast furnace, the tower of school buses, the shredder; and the
magnet crane that never stops sorting."""
from common import *

V = "junkyard"
DIRT, RUST, YEL = "#5a4e40", "#7a4426", "#c8981e"
PAINTS = ("#a83a2c", "#3a5a8a", "#c8a030", "#4a6a4a", "#8a8c8c", "#6a3a5a", "#c86a2a", "#d8d0bc")
SHELLS = ("shell_hatch", "shell_sedan", "shell_van", "shell_wagon", "shell_flat")


def wreck(m, x, y, z, k=0, rot=0.0, pitch=0.0, roll=0.0, s=1.0, keep=0.16, squash=1.0, **q):
    m.part("shell", x, y, z, of=SHELLS[k % 5], keep=keep, color=PAINTS[(k * 3 + 1) % 8], seed=k + 2, dent=0.09, rust=0.25, glass=0, lights=0, rot=rot, pitch=pitch, roll=roll, sx=s, sy=s * squash, sz=s, **q)


def cube(m, x, y, z, k=0, s=1.1):
    """A car after the press."""
    r = random.Random(k * 7 + 1)
    c = PAINTS[k % 8]
    with m.at(x, y, z, rot=r.uniform(-16, 16)):
        m.box(s, s * 0.94, s, color=c)
        for q in range(9):   # its folds
            a, b = r.uniform(-0.42, 0.42) * s, r.uniform(-0.4, 0.4) * s
            f, g = (s * r.uniform(0.2, 0.6), s * r.uniform(0.06, 0.2)) if q % 2 else (s * r.uniform(0.08, 0.2), s * r.uniform(0.2, 0.5))
            col = r.choice((tint(c, 0.6), tint(c, 1.2), RUST, "#2a2c30", "#a8acb0"))
            if q % 3 == 0:
                m.box(f, g, 0.12, x=a, y=b, z=-s / 2, roll=r.uniform(-14, 14), color=col)
            elif q % 3 == 1:
                m.box(f, 0.12, g, x=a, y=s * 0.47, z=b, rot=r.uniform(-20, 20), color=col)
            else:
                m.box(0.12, g, f, x=s / 2 * r.choice((-1, 1)), y=b, z=a, color=col)


@model(V, "a robot built of old cars, 11 m high, on a hill of scrap: it waves, looks about and has a heart that glows", "lamp=1")
def mark_robot(m):
    Z = 8.0
    m.part("rock", 0, -0.3, Z, rx=7.0, ry=2.0, rz=5.4, rough=0.24, cuts=0, split=4, seed=3, color="#6a5a48", col2=RUST)
    for k in range(9):
        a = math.radians(40 * k)
        wreck(m, 5.6 * math.cos(a), 0.5, Z + 4.4 * math.sin(a), k, rot=k * 70, roll=(k * 31 % 24) - 12, pitch=(k * 17 % 20) - 10, keep=0.12)
    Y0 = 1.4
    for s in (-1, 1):   # feet of whole cars, legs of springs and axles
        wreck(m, 1.7 * s, Y0 + 0.0, Z - 0.6, 0 if s < 0 else 4, rot=4 * s)
        m.turned([(0.55, Y0 + 1.2), (0.62, Y0 + 1.6), (0.4, Y0 + 1.8), (0.4, Y0 + 2.6), (0.66, Y0 + 2.8), (0.66, Y0 + 3.2), (0.42, Y0 + 3.4), (0.42, Y0 + 4.2), (0, Y0 + 4.2)], 1.4 * s, 0, Z, color="#8a6a4a", seg=12, mat="metal")
        m.part("tyre", 1.4 * s, Y0 + 3.0, Z, r=0.85, w=0.42, seg=16, wear=0.2, color="#1c1c1e")
    m.block(3.8, 1.0, 1.9, y=Y0 + 4.0, z=Z, corner=0.2, color="#4a4e52", mat="metal")
    # the body: a lorry's cab with its grille, a heart behind it
    m.block(4.6, 3.4, 2.9, y=Y0 + 5.0, z=Z, corner=0.3, edge=0.25, color="#a83a2c", mat="paint")
    m.slab(2.7, 1.7, 0.1, y=Y0 + 6.5, z=Z - 1.47, color="#1a1c1e")
    m.part("loft", 0, Y0 + 6.5, Z - 1.6, pitch=-90, pts=[(0, -0.62), (0.62, 0.05), (0.56, 0.46), (0.26, 0.56), (0, 0.3), (-0.26, 0.56), (-0.56, 0.46), (-0.62, 0.05)], prof=[(0, 0), (0, 0.07)], color="#ff5a3a", emit=0.95)
    for k in range(7):
        m.slab(0.1, 1.7, 0.12, x=-1.2 + 0.4 * k, y=Y0 + 6.5, z=Z - 1.66, color=CHROME)
    m.slab(4.8, 0.4, 0.4, y=Y0 + 5.3, z=Z - 1.6, color=CHROME)
    for s in (-1, 1):
        m.disc(0.32, 0.16, x=1.8 * s, y=Y0 + 6.4, z=Z - 1.5, pitch=90, color="#fff0c0", seg=14, emit=0.9)
        m.bar((1.5 * s, Y0 + 8.4, Z + 1.0), (1.5 * s, Y0 + 9.8, Z + 1.3), 0.17, CHROME, seg=8)
        m.vent("smoke", 1.5 * s, Y0 + 10, Z + 1.3, rate=2.4, r=0.5, alpha=0.5, color="#4a4844")
    m.vent("glow", 0, Y0 + 6.5, Z - 3.0, r=9.0, color="#ff7a50")
    # the head: a small car's front, eyes of headlamps, a tyre for a collar
    m.part("tyre", 0, Y0 + 8.5, Z, r=1.0, w=0.4, seg=18, wear=0.2, color="#1c1c1e")
    m.move("head", at=(0, Y0 + 8.8, Z), axis="y", turn=[(0, -36), (2, -36), (3.4, 30), (6, 30), (7, 0), (8, 0), (9, -36)])
    with m.group("head"):
        m.block(2.5, 1.9, 2.1, y=Y0 + 8.8, z=Z, corner=0.35, edge=0.3, color="#3a6a9a", mat="paint")
        for s in (-1, 1):
            m.disc(0.46, 0.3, x=0.62 * s, y=Y0 + 9.9, z=Z - 1.08, pitch=78, color=CHROME, seg=18, mat="metal")
            m.disc(0.36, 0.32, x=0.62 * s, y=Y0 + 9.92, z=Z - 1.12, pitch=78, color="#ffe060", seg=16, emit=0.95)
            m.bar((0.5 * s, Y0 + 10.6, Z), (1.1 * s, Y0 + 11.7, Z), 0.05, CHROME)
            m.ball(0.16, 1.1 * s, Y0 + 11.7, Z, color="#ff4a2a", seg=7, emit=0.9)
        m.slab(1.7, 0.36, 0.12, y=Y0 + 9.12, z=Z - 1.08, color=CHROME)
        for k in range(6):
            m.slab(0.05, 0.36, 0.14, x=-0.7 + 0.28 * k, y=Y0 + 9.12, z=Z - 1.1, color="#1a1a1a")
    # its arms: one waves, the other holds a steering wheel
    m.move("arm", at=(2.7, Y0 + 7.7, Z), axis="z", turn=[(0, 20), (0.7, -14), (1.4, 20), (2.1, -14), (2.8, 20), (5, 20), (5.6, 20)])
    with m.group("arm"):
        m.ball(0.75, 2.7, Y0 + 7.7, Z, color="#5a5e62", seg=12, mat="metal")
        m.tube([(2.7, Y0 + 7.7, Z), (4.6, Y0 + 8.4, Z - 0.2), (5.2, Y0 + 10.6, Z - 0.5)], 0.42, "#8a8c8c", n=1, seg=9, r2=0.34)
        m.ball(0.5, 4.6, Y0 + 8.4, Z - 0.2, color="#3a3c40", seg=10)
        wreck(m, 5.3, Y0 + 10.4, Z - 0.6, 0, rot=0, pitch=74, s=0.62, keep=0.12)
    m.ball(0.75, -2.7, Y0 + 7.7, Z, color="#5a5e62", seg=12, mat="metal")
    m.tube([(-2.7, Y0 + 7.7, Z), (-4.2, Y0 + 6.2, Z - 0.6), (-3.6, Y0 + 5.4, Z - 2.2)], 0.42, "#8a8c8c", n=1, seg=9, r2=0.34)
    m.part("ring", -3.4, Y0 + 5.4, Z - 2.7, pitch=64, r=0.95, thick=0.1, seg=20, color="#1a1a1a")
    m.board("NOW HIRING", 5.6, 1.6, 1.4, 0.7, lean=40, legs=1, back="#c8a030", color="#1a1a1a")
    m.lamppost(-6.6, 1.6, 4.0)


scene(V, "mark_junk_robot", "mark 1", "box 17 15", "near 3.4", "tall 13", "put mark_robot x=0 z=0", "put fig_worker x=3 z=1.6 rot=150", track="junk_squeeze")


@model(V, "a blast furnace, 27 x 18 m, 14 m high: it pours glowing iron into a ladle, a lift carries cars to its mouth", "lamp=1")
def mark_furnace(m):
    m.floor(27, 17.4, z=8.9, color="#4a4238", h=0.05, corner=1.5)
    X, Z = 1.0, 11.4
    m.turned([(3.0, 0), (3.0, 1.2), (2.7, 1.5), (3.1, 3.6), (3.4, 5.2), (2.5, 9.6), (1.8, 11.2), (1.8, 12.4), (1.4, 12.4), (1.4, 11.8)], X, 0, Z, color="#6a4a38", seg=26, mat="metal")
    for y, r in ((2.4, 3.02), (4.6, 3.46), (7.0, 3.12), (9.2, 2.66)):
        m.turned([(r, y), (r + 0.14, y + 0.05), (r + 0.14, y + 0.4), (r, y + 0.45)], X, 0, Z, color="#3a3230", seg=26)
    m.disc(1.4, 0.05, x=X, y=11.7, z=Z, color="#ff8a30", seg=18, emit=0.95)
    m.vent("fire", X, 12.0, Z, rate=14, r=1.0, wide=0.8)
    m.vent("smoke", X, 13.4, Z, dir=(0.6, 2.0, 0), rate=4, r=1.8, wide=0.8, color="#4a4640", alpha=0.6)
    m.vent("glow", X, 11.0, Z - 2, r=10.0, color="#ff9040")
    m.tube([(X - 1.9, 11.4, Z + 0.4), (X - 3.8, 12.6, Z + 0.4), (X - 5.6, 10.6, Z + 0.4), (X - 5.6, 1.0, Z + 0.4)], 0.55, "#7a5a44", n=4, seg=10, mat="metal")
    for k in range(3):   # the stoves beside it
        x = -7.6 - 2.3 * k
        m.turned([(1.0, 0), (1.0, 6.6), (0.7, 7.5), (0, 7.8)], x, 0, 13.4, color=("#7a6a5a", "#6a5a4e")[k % 2], seg=16, mat="metal")
        for y in (2.0, 4.4):
            m.turned([(1.04, y), (1.04, y + 0.2)], x, 0, 13.4, color="#3a3230", seg=16)
    m.tube([(-12.4, 7.4, 13.4), (-5.0, 7.4, 13.4)], 0.3, "#7a5a44", seg=8)
    # the tap: a runner of iron, the ladle, sparks
    m.move("pour", dir=(0, -1, 0), slide=[(0, 0), (12, 0)])
    m.part("loft", X, 0, 6.6, pts=[(-0.7, -3.0), (0.7, -3.0), (0.7, 2.6), (-0.7, 2.6)], prof=[(0, 0), (0, 1.5), (-0.2, 1.5), (-0.2, 1.3)], color="#3a3230")
    m.slab(0.95, 0.1, 5.4, x=X, y=1.36, z=6.4, color="#ffa030", emit=0.95)
    m.slab(1.2, 1.4, 0.3, x=X, y=1.8, z=8.6, color="#ffb040", emit=0.95)
    m.bar((X, 1.4, 3.7), (X, 0.9, 3.2), 0.36, "#ffb040", seg=8, emit=0.95)
    m.turned([(1.0, 0.1), (1.3, 1.1), (1.4, 1.1), (1.1, 0.0)], X, 0, 2.6, color="#2a2624", seg=18)
    m.disc(1.2, 0.05, x=X, y=0.95, z=2.6, color="#ffa840", seg=16, emit=0.95)
    m.vent("spark", X, 1.4, 2.8, dir=(0, 4.5, -1.0), rate=24, wide=0.6)
    m.vent("glow", X, 1.4, 3.4, r=12.0, color="#ff9030")
    m.vent("steam", X, 1.6, 4.6, rate=3, r=1.0, wide=1.4, alpha=0.35)
    # the skip hoist: rails up the side, a car goes up and comes back as nothing
    a, b = (12.4, 0.8, 6.0), (X + 2.0, 12.6, Z - 0.4)
    for s in (-0.7, 0.7):
        m.bar((a[0], a[1], a[2] + s), (b[0], b[1], b[2] + s), 0.12, "#8a8c8c")
    for k in range(12):
        f = (k + 0.5) / 12
        p = [a[i] + (b[i] - a[i]) * f for i in range(3)]
        m.bar((p[0], p[1], p[2] - 0.7), (p[0], p[1], p[2] + 0.7), 0.06, "#8a8c8c", seg=4)
        if k % 3 == 2:
            for s in (-0.7, 0.7):
                m.bar((p[0], 0, p[2] + s), (p[0], p[1], p[2] + s), 0.1, "#5a4a3c", seg=5)
    L = math.dist(a, b)
    m.move("skip", dir=tuple((b[i] - a[i]) / L for i in range(3)), slide=[(0, 0.2), (2, 0.2), (8, L), (10, L), (14, 0.2)], show=[(0, 8.6)])
    with m.group("skip"):
        ang = math.degrees(math.atan2(b[1] - a[1], a[0] - b[0]))
        with m.at(a[0], a[1] + 0.35, a[2], roll=-ang):
            m.slab(3.6, 0.14, 1.7, y=0, color="#3a3c40")
            m.part("shell", 0, 0.1, 0, of="shell_hatch", keep=0.4, color="#c86a2a", dent=0.08, rust=0.2, glass=0, rot=90)
    for k in range(7):   # pigs of iron, cubes, a heap of coke
        m.slab(0.5, 0.3, 1.4, x=-5.2 + 0.7 * k, y=0.2, z=3.4, color="#4a4c50" if k < 5 else "#ff7a30", **({} if k < 5 else {"emit": 0.7}))
    for k in range(6):
        cube(m, -11.6 + 1.4 * (k % 3), 0.5 + 1.1 * (k // 3), 3.2, k)
    m.part("rock", -10.0, -0.1, 8.4, rx=2.8, ry=1.7, rz=2.0, rough=0.12, cuts=0, split=3, seed=5, color="#1e1c1c", col2="#2a2626")
    m.board("HOT DEALS", 8.4, 1.6, 1.6, 0.8, lean=40, legs=1, back="#a83020", color="#ffe0a0")
    for x in (-12.6, 5.6):
        m.lamppost(x, 1.2, 4.4)


scene(V, "mark_junk_furnace", "mark 1", "box 28 18", "near 3.4", "tall 13", "put mark_furnace x=0 z=0", "put fig_worker x=4 z=3 rot=80", track="junk_writeoff")


@model(V, "seven school buses piled crosswise, 11 m high, the top one rocking; the last stop's sign, a lonely satchel", "lamp=1")
def mark_buses(m):
    Z = 7.4
    m.part("rock", 0, -0.3, Z, rx=8.4, ry=0.9, rz=6.4, rough=0.12, cuts=0, split=4, seed=6, color=DIRT, col2="#6a5a48")
    y = 0.4
    r = random.Random(8)
    for k in range(4):   # layers of two, then one, then the one that rocks
        n = 2 if k < 3 else 1
        rot = 90 * (k % 2) + (-6, 5, -4, 3)[k]
        for q in range(n):
            off = (q - 0.5) * 4.6 * (1 - 0.18 * k) if n == 2 else 0
            a = math.radians(rot)
            args = dict(of="shell_bus", keep=0.22, color=("#d8a020", "#c8941c", "#d8a428")[(k + q) % 3], rust=0.16 + 0.1 * k * 0.3, dent=0.06, glass=1 if (k + q) % 2 else 0, seed=3 + k * 2 + q, rot=rot, lights=0)
            if k == 3:
                m.move("top", at=(0, y + 0.1, Z), axis="z", swing=5, period=3.6)
                with m.group("top"):
                    m.part("shell", 0, y, Z, **{**args, "lights": 1})
                    m.text("LAST STOP", 0, y + 2.6, Z - 1.6, 0.5, "#c83020")
            else:
                m.part("shell", off * math.cos(a), y, Z + off * math.sin(a), roll=(q * 2 - 1) * 1.2, **args)
        y += 2.55
    for k in range(8):   # the rest of the school run about it
        a = math.radians(45 * k + 10)
        x, z = 7.6 * math.cos(a), Z + 5.6 * math.sin(a)
        m.part("tyre", x, 0.2 + 0.24 * (k % 2), z, r=0.55, w=0.32, seg=14, wear=0.3, color="#1c1c1e")
        if k % 2:
            m.part("tyre", x + 0.1, 0.5, z, r=0.55, w=0.32, seg=14, wear=0.3, color="#1c1c1e")
    m.bar((-6.4, 0, 1.4), (-6.4, 2.8, 1.4), 0.07, "#c8ccd0")
    m.disc(0.8, 0.08, x=-6.4, y=3.0, z=1.35, pitch=60, color="#c82a20", seg=8)
    m.text("STOP", -6.4, 3.0, 1.2, 0.42, "#f4f0e8")
    m.bench(-4.4, 1.6, rot=180)
    m.block(0.5, 0.56, 0.3, x=-4.0, y=0.5, z=1.5, corner=0.08, color="#c8382a")
    m.board("CLASS OF 1987", 4.4, 1.4, 1.2, 0.62, lean=40, legs=1, back="#2a5a3a", color="#f0ece0")
    m.lamppost(7.4, 1.6, 4.4)
    m.light(0, 3.4, 1.6)


scene(V, "mark_junk_buses", "mark 1", "box 18 14", "near 3.4", "tall 12", "put mark_buses x=0 z=0", track="junk_tetanus")


@model(V, "the shredder, 30 x 14 m: a belt carries cars up to it, two rollers with teeth eat them, crumbs fall on a glittering heap", "lamp=1")
def mark_shredder(m):
    Z = 8.0
    m.floor(30, 13, z=7.2, color=DIRT, h=0.05, corner=1.5)
    a, b = (13.4, 0.9, Z), (1.8, 7.2, Z)
    L, ang = math.dist(a, b), math.degrees(math.atan2(b[1] - a[1], a[0] - b[0]))
    with m.at((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, Z, roll=-ang):
        m.slab(L, 0.3, 3.0, color="#26262a")
        for s in (-1, 1):
            m.slab(L, 0.7, 0.2, y=0.2, z=1.6 * s, color=YEL)
        for k in range(12):
            m.slab(0.12, 0.08, 2.9, x=-L / 2 + (k + 0.5) * L / 12, y=0.18, color="#4a4a4e")
    for x in (11.0, 7.6, 4.4):
        y = a[1] + (b[1] - a[1]) * (a[0] - x) / (a[0] - b[0])
        for s in (-1.4, 1.4):
            m.bar((x, 0, Z + s), (x, y - 0.2, Z + s), 0.14, "#5a5e62")
        m.bar((x, y * 0.4, Z - 1.4), (x, y * 0.4, Z + 1.4), 0.08, "#5a5e62")
    d = tuple((b[i] - a[i]) / L for i in range(3))
    for k in range(3):   # the cars on the belt, one after the other
        nm = "car%d" % k
        T = 13.5
        m.move(nm, dir=d, slide=[(0, 0.6), (11.0, L + 0.6), (12.0, L + 2.0), (T, L + 2.0)], phase=k / 3, show=[(0, 12.0)])
        with m.group(nm):
            with m.at(a[0], a[1] + 0.2, Z, roll=-ang):
                m.part("shell", 0, 0, 0, of=SHELLS[k], keep=0.2, color=PAINTS[k * 2], seed=k + 3, dent=0.07, rust=0.2, glass=0, rot=90 + 6 * k)
    # the mouth: a hopper, two toothed rollers against each other
    m.part("loft", -1.2, 5.2, Z, pts=rect(5.4, 5.0), prof=[(-0.5, 0), (0, 1.2), (0.4, 2.2), (0.2, 2.2), (-0.3, 1.0)], color=YEL, mat="paint")
    for s in (-1, 1):
        n = "roll%d" % (s + 1)
        m.move(n, at=(-1.2 + 0.95 * s, 6.2, Z), axis="z", speed=80 * s)
        with m.group(n):
            m.turned([(0.7, -2.2), (0.7, 2.2), (0, 2.2)], -1.2 + 0.95 * s, 6.2, Z, color="#6a6e72", seg=14, pitch=90, mat="metal")
            for q in range(6):
                for t in range(6):
                    with m.at(-1.2 + 0.95 * s, 6.2, Z - 1.85 + 0.74 * q, roll=60 * t + 30 * (q % 2) + (15 if s > 0 else 0)):
                        m.part("cone", 0, 0.62, 0, r=0.2, len=0.5, pitch=90, seg=4, color="#c8ccd0")
    m.vent("spark", -1.2, 7.0, Z, dir=(0, 3.6, -0.6), rate=20, wide=1.4)
    m.vent("smoke", -1.2, 7.4, Z, rate=3, r=1.1, wide=1.2, color="#5a5048", alpha=0.5)
    m.vent("glow", -1.2, 6.8, Z - 2, r=7.0, color="#ffb060")
    m.block(5.8, 5.2, 4.6, x=-1.2, y=0.05, z=Z, corner=0.15, color="#4a5a5a", mat="paint")
    for x in (-3.4, -1.2, 1.0):
        m.slab(1.4, 2.6, 0.1, x=x, y=2.2, z=Z - 2.34, color="#38464a")
    m.text("CHOP SHOP", -1.2, 4.3, Z - 2.42, 0.7, "#ffd060", emit=0.8)
    for k in range(7):   # grinning teeth painted on the hopper
        m.part("loft", -3.2 + 0.66 * k, 6.6, Z - 2.75, pitch=-76, pts=[(-0.3, 0.45), (0.3, 0.45), (0, -0.35)], prof=[(0, 0), (0, 0.04)], color="#f4f0e4")
    # the other belt and the heap
    m.move("crumb", dir=(-1, -0.3, 0), slide=[(0, 0), (1, 0.6), (1.01, 0)])
    m.bar((-4.0, 3.0, Z), (-8.8, 4.6, Z), 0.3, "#26262a")
    m.slab(5.4, 0.2, 1.4, x=-6.4, y=4.0, z=Z, roll=-18, color="#26262a")
    m.bar((-8.0, 0, Z), (-8.0, 4.2, Z), 0.16, "#5a5e62")
    m.part("rock", -10.8, -0.1, Z, rx=3.8, ry=3.0, rz=3.4, rough=0.14, cuts=0, split=4, seed=6, color="#54565a", col2=RUST)
    r = random.Random(4)
    for k in range(46):
        q, t = r.uniform(0.2, 3.2), r.uniform(0, 6.28)
        m.box(0.36, 0.1, 0.24, x=-10.8 + q * math.cos(t), y=2.95 - 0.83 * q, z=Z + 0.9 * q * math.sin(t), rot=r.uniform(0, 180), roll=r.uniform(-50, 50), color=r.choice(PAINTS))
    m.vent("spark", -9.4, 4.4, Z, dir=(-1.6, 0.6, 0), rate=6)
    m.board("PLEASE EMPTY GLOVE BOX", 7.6, 1.4, 1.4, 0.55, lean=40, legs=1, back=YEL, color="#1a1a1a")
    for x in (-13.6, 2.6, 13.8):
        m.lamppost(x, 1.2, 4.4)
    m.light(-1.2, 3.4, Z - 4.4)


scene(V, "mark_junk_shredder", "mark 1", "box 31 14", "near 3.4", "tall 9", "put mark_shredder x=0 z=0", "put fig_worker x=4 z=3.4 rot=200", track="junk_scrappage")


@model(V, "a magnet crane, 24 x 15 m: it turns from the heap to the press, drops a wreck, turns back for the next", "lamp=1")
def move_magnet(m):
    X, Z, H = 0.0, 9.4, 7.0
    T = 16.0
    m.floor(23, 14, z=7.8, color=DIRT, h=0.04, corner=2.0)
    for s in (-1, 1):
        m.block(1.0, 1.0, 5.2, x=X + 1.6 * s, y=0.05, z=Z, corner=0.4, color="#232322")
    m.block(3.0, 0.6, 3.2, x=X, y=1.0, z=Z, color="#4a4c50")
    m.move("slew", at=(X, 0, Z), axis="y", turn=[(0, 55), (3, 55), (6.5, -55), (10, -55), (13.5, 55), (T, 55)])
    m.move("rope", on="slew", dir=(0, 1, 0), slide=[(0, -4.0), (1, -4.0), (3, 0), (6.5, 0), (7.6, -1.4), (8.4, -1.4), (9.4, 0), (13.5, 0), (15, -4.0), (T, -4.0)])
    m.move("load", on="rope", dir=(0, 1, 0), slide=[(0, 0), (8.0, 0), (8.5, -4.2), (T, -4.2)], show=[(0.4, 8.7)])
    with m.group("slew"):
        m.block(3.4, 2.2, 4.4, x=X, y=1.6, z=Z + 0.9, corner=0.2, edge=0.12, color=YEL, mat="paint")
        m.block(1.4, 2.0, 1.6, x=X + 1.0, y=1.7, z=Z - 1.7, corner=0.12, color="#22303a", mat="glass")
        m.slab(1.5, 0.1, 1.7, x=X + 1.0, y=3.75, z=Z - 1.7, color=YEL)
        m.slab(3.2, 1.6, 0.9, x=X, y=2.6, z=Z + 3.4, color="#3a3a3c")
        m.lattice((X - 0.6, 3.2, Z - 0.8), (X - 0.6, H + 3.4, Z - 7.4), 0.44, YEL, n=9, r=0.08, thin=0.045, w2=0.26)
        m.bar((X - 0.6, 3.8, Z + 2.4), (X - 0.6, H + 3.4, Z - 7.4), 0.03, "#141414", seg=3)
        m.part("sphere", X - 0.6, H + 3.8, Z - 7.4, r=0.16, seg=6, color="#ff4a2a", emit=0.95)
        m.vent("smoke", X - 1.2, 4.0, Z + 1.8, rate=3, r=0.5, alpha=0.5, color="#3a3834")
    with m.group("rope"):
        m.bar((X - 0.6, H + 3.2, Z - 7.4), (X - 0.6, 5.7, Z - 7.4), 0.04, "#141414", seg=3)
        for x, z, a in ring(3, 0.8):
            m.bar((X - 0.6, 6.4, Z - 7.4), (X - 0.6 + x, 5.5, Z - 7.4 + z), 0.03, "#141414", seg=3)
        m.disc(1.25, 0.4, x=X - 0.6, y=5.4, z=Z - 7.4, color="#3a3c42", seg=20)
        m.disc(1.0, 0.1, x=X - 0.6, y=5.64, z=Z - 7.4, color="#a83020", seg=18)
        m.vent("spark", X - 0.6, 5.0, Z - 7.4, rate=8, wide=0.9, dir=(0, 0.4, 0), when="0:1:16")
    with m.group("load"):
        m.part("shell", X - 0.6, 3.75, Z - 7.4, of="shell_sedan", keep=0.3, color="#3a6a9a", dent=0.08, rust=0.2, glass=0, rot=20, seed=5)
    # the heap it takes from, the press it feeds, the cubes
    for k in range(9):
        wreck(m, -7.6 + (k % 3) * 1.9 - 1.0, 0.1 + 0.95 * (k // 3) * 1.0, 5.0 + 1.2 * ((k * 2) % 3), k, rot=k * 47, roll=(k * 23 % 26) - 13, keep=0.12)
    m.block(5.4, 1.7, 3.6, x=7.0, y=0.05, z=4.6, corner=0.12, color="#4a6a5a", mat="paint")
    m.slab(4.4, 0.1, 2.6, x=7.0, y=1.78, z=4.6, color="#17181a")
    m.move("lid", at=(4.6, 1.8, 4.6), axis="z", turn=[(0, 78), (9.4, 78), (10.4, 0), (12.4, 0), (13.4, 78), (T, 78)])
    with m.group("lid"):
        m.slab(4.8, 0.36, 3.2, x=7.0, y=1.95, z=4.6, color="#c83a24")
        for q in (-1, 1):
            m.slab(4.6, 0.2, 0.2, x=7.0, y=2.2, z=4.6 + q, color=YEL)
    m.vent("steam", 7.0, 1.9, 4.6, rate=6, r=0.8, wide=1.5, when="10.2:12.2:16", alpha=0.6)
    for k in range(7):
        cube(m, 5.4 + 1.35 * (k % 4), 0.6 + 1.15 * (k // 4), 9.4, k + 1)
    m.lamppost(-10.6, 1.4, 4.2)
    m.lamppost(10.6, 1.4, 4.2)


scene(V, "move_junk_magnet", "extra 1", "box 24 15", "near 3.4", "tall 10", "put move_magnet x=0 z=0")
