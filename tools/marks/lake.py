"""The lake's landmarks: a whale's bones in the ice, the ice palace, the icebreaker that stopped, the bus that is
fetched out of its hole."""
from common import *

V = "lake"
ICE, DEEP, SNOW = "#a8c8d8", "#3a6078", "#e4ecf2"


def hole(m, x, z, rx, rz, color=DEEP, seg=18, seed=1):
    r = random.Random(seed)
    o = [(math.cos(k * 2 * math.pi / seg) * rx * r.uniform(0.88, 1.08), math.sin(k * 2 * math.pi / seg) * rz * r.uniform(0.88, 1.08)) for k in range(seg)]
    m.part("loft", x, 0.02, z, pts=[(a * 1.12, b * 1.12) for a, b in o], prof=[(0, 0), (0, 0.05)], color="#d4e6f0")
    m.part("loft", x, 0.06, z, pts=o, prof=[(0, 0), (0, 0.04)], color=color, mat="water")


def floe(m, x, z, s=1.0, rot=0.0, roll=0.0, pitch=0.0, y=0.1):
    m.part("loft", x, y, z, pts=[(-1.0 * s, -0.6 * s), (0.3 * s, -0.9 * s), (1.1 * s, -0.1 * s), (0.6 * s, 0.8 * s), (-0.7 * s, 0.7 * s)], prof=[(-0.05, 0), (0, 0.1), (-0.04, 0.4)], rot=rot, roll=roll, pitch=pitch, color=ICE, col2=SNOW)


@model(V, "a whale's bones that stick out of the ice, 27 m long: ribs like a church, a skull with lamps in it, men who fish for the rest", "lamp=1")
def mark_whale(m):
    Z, B = 7.6, "#dcd6c4"
    hole(m, 0, Z, 13.2, 6.2, color="#5a8aa4", seg=24)
    spine = [(-12.4 + 1.24 * k, 1.0 + 2.0 * math.sin(math.pi * min(1, (k + 2) / 20)), Z + 0.7 * math.sin(k * 0.34)) for k in range(18)]
    for k, (x, y, z) in enumerate(spine):   # the back's bones
        s = 0.4 + 0.5 * math.sin(math.pi * (k + 2) / 21)
        m.disc(0.55 * s, 0.7, x=x, y=y, z=z, roll=90, color=B, seg=10)
        with m.at(x, y, z):
            m.part("loft", 0, 0, -0.07, pitch=-90, pts=[(-0.14 * s, 0), (0.14 * s, 0), (0.3 * s, 1.5 * s), (0.05 * s, 1.6 * s)], prof=[(0, 0), (0, 0.14)], color=B)
            for q in (-1, 1):
                m.bar((0, 0, 0), (0.1, 0.05, 1.3 * s * q), 0.12 * s, B, r2=0.05)
    for k in range(9):   # the ribs
        x, y, z = spine[5 + k]
        w = 3.2 * math.sin(math.pi * (k + 2.4) / 12.4) + 0.6
        for s in (-1, 1):
            if (k, s) == (3, -1):   # one broke off and lies about
                m.tube([(x, 0.3, z - 5.0), (x + 1.4, 0.7, z - 5.6), (x + 3.0, 0.3, z - 5.4)], 0.2, B, n=3, seg=7, r2=0.1)
                continue
            m.tube([(x, y, z), (x + 0.2, y + 0.5, z + w * 0.55 * s), (x + 0.4, y - 0.7, z + w * 1.05 * s), (x + 0.5, 0.0, z + w * 0.8 * s)], 0.22, B, n=5, seg=8, r2=0.12)
    # the skull: a long beak of two jaws, sockets that glow
    with m.at(11.0, 0.9, Z + 0.2, rot=5, roll=6):
        m.part("loft", 0, 0.7, 0, pts=[(-2.4, -1.7), (-0.6, -2.1), (0.6, -1.2), (4.2, -0.35), (4.5, 0), (4.2, 0.35), (0.6, 1.2), (-0.6, 2.1), (-2.4, 1.7)], prof=[(-0.4, -0.3), (0, 0.1), (-0.25, 0.7), (-0.9, 1.0)], color=B, corner=0.3)
        for s in (-1, 1):
            m.tube([(-1.6, -0.2, 1.9 * s), (1.0, -0.5, 1.7 * s), (4.6, -0.3, 0.2 * s)], 0.24, B, n=5, seg=8, r2=0.14)
            m.ball(0.34, -0.5, 1.0, 1.75 * s, color="#80ffe0", seg=9, emit=0.95)
            m.disc(0.55, 0.1, x=-0.5, y=1.05, z=1.7 * s, pitch=70 * -s, color="#2a2a26", seg=12)
        m.vent("glow", 0, 0.6, -3.0, r=8.0, color="#80ffe0")
    for x, z, s, a in ((-10.6, 12.6, 1.2, 20), (5.2, 13.2, 1.5, 70), (-5.6, 1.6, 1.1, 140), (12.4, 2.2, 1.4, 200), (-13.2, 5.0, 1.0, 10)):
        floe(m, x, z, s, a, roll=8)
    # the fishers: a tent, rods, a sign with the size of the last catch
    m.part("cone", -9.4, 1.2, 2.6, r=1.5, len=2.4, pitch=90, seg=6, color="#c84a2a")
    m.slab(0.8, 1.2, 0.05, x=-9.4, y=0.6, z=1.42, color="#1c1410")
    m.vent("glow", -9.4, 0.7, 0.8, r=5.0, color="#ffc070")
    for x in (-6.8, -4.6):
        m.bar((x, 0.7, 1.0), (x + 0.4, 2.4, 3.6), 0.04, "#6a4a2c")
        m.bar((x + 0.4, 2.4, 3.6), (x + 0.4, 0.1, 4.2), 0.012, "#e4ecf2", seg=3)
        m.box(0.5, 0.45, 0.5, x=x - 0.1, y=0.24, z=0.8, color="#3a5a7a")
    m.board("IT GOT AWAY", 5.4, 1.5, 1.4, 0.7, lean=40, legs=1, back="#6a4a2c", color="#f0ece0")
    for x in (-12.4, 1.4):
        m.lamppost(x, 1.2, 4.0)


scene(V, "mark_lak_whale", "mark 1", "box 29 15", "near 2", "tall 5", "put mark_whale x=0 z=0", "put fig_tramp x=-7 z=0.8 rot=20", "put fig_angler x=-4.6 z=0.6 rot=-10", track="lak_eisangeln")


@model(V, "the ice palace, 25 x 17 m: towers of ice lit from inside, a throne for the winner, a swan on wheels, skaters round a pole", "lamp=1")
def mark_icepalace(m):
    A, B_, C = "#9ccce4", "#c4e4f4", "#74b0d0"
    m.floor(25, 16.4, z=8.6, color="#d4e4ee", h=0.08, corner=3.0)
    Z = 11.8

    def tower(x, z, r, h, color, seg=12, cone=True):
        m.turned([(r * 1.1, 0), (r, 0.5), (r * 0.94, h), (r * 1.22, h + 0.35), (r * 1.22, h + 0.9), (r * 0.9, h + 0.9)], x, 0, z, color=color, seg=seg)
        for q in range(seg):
            a = 2 * math.pi * q / seg
            if q % 2:
                m.slab(r * 0.38, 0.5, r * 0.3, x=x + r * 1.1 * math.cos(a), y=h + 1.1, z=z + r * 1.1 * math.sin(a), rot=-math.degrees(a) + 90, color=B_)
        if cone:
            m.turned([(r * 0.95, h + 0.9), (r * 0.35, h + 2.6), (0, h + 4.6)], x, 0, z, color=B_, seg=8)
        for y in range(1, int(h / 1.6) + 1):
            m.slab(r * 0.36, 0.8, 0.12, x=x, y=1.6 * y, z=z - r * 0.99, color="#ffd8a0" if y % 2 else "#80f0ff", emit=0.85)

    for x, z, r, h, c in ((-9.4, Z, 1.6, 4.6, C), (9.4, Z, 1.6, 4.6, C), (-5.4, Z + 1.4, 1.5, 6.6, A), (5.4, Z + 1.4, 1.5, 6.6, A), (0, Z + 2.0, 2.1, 8.6, C)):
        tower(x, z, r, h, c)
    for s in (-1, 1):   # walls of blocks
        for y in range(3):
            for k in range(4):
                m.box(1.5, 1.0, 1.1, x=(3.0 + 1.55 * k + 0.4 * (y % 2)) * s, y=0.5 + 1.02 * y, z=Z + 0.2, color=(A, B_, C)[(k + y) % 3])
    m.part("loft", 0, 0, Z - 1.6, pitch=-90, pts=[(-2.4, 0), (-2.4, 2.4), (-1.4, 4.2), (0, 5.0), (1.4, 4.2), (2.4, 2.4), (2.4, 0), (1.5, 0), (1.5, 2.2), (0.9, 3.3), (0, 3.8), (-0.9, 3.3), (-1.5, 2.2), (-1.5, 0)], prof=[(0, 0), (0, 1.1)], color=B_)
    m.slab(2.9, 3.4, 0.1, y=1.7, z=Z - 0.3, color="#5ad0ff", emit=0.7)
    m.vent("glow", 0, 2.0, Z - 3.6, r=13.0, color="#70d8ff")
    m.vent("glow", 0, 7.0, Z - 1.0, r=9.0, color="#ffd0a0")
    # the throne on its steps, before it the rink with figures on a turning disc
    m.move("rink", at=(0, 0, 4.6), axis="y", speed=26)
    m.disc(4.4, 0.1, y=0.12, z=4.6, color="#8cc4dc", seg=36)
    m.part("loft", 0, 0.14, 4.6, pts=[(4.6 * math.cos(k * 0.2244), 4.6 * math.sin(k * 0.2244)) for k in range(28)], prof=[(0, 0), (0, 0.3), (-0.3, 0.35), (-0.3, 0)], color=SNOW)
    with m.group("rink"):
        m.turned([(0.6, 0.15), (0.3, 0.6), (0.22, 3.0), (0, 3.2)], z=4.6, color=C, seg=10)
        m.ball(0.42, 0, 3.4, 4.6, color="#ff70b0", seg=10, emit=0.9)
        for k in range(5):
            a = math.radians(72 * k)
            x, z = 3.0 * math.cos(a), 4.6 + 3.0 * math.sin(a)
            with m.at(x, 0.16, z, rot=-math.degrees(a) + 180):   # skeletons of ice that hold on to it
                m.part("shell", 0, 1.25, 0, of="skull_bone", keep=0.3, sx=1.5, sy=1.5, sz=1.5)
                m.turned([(0.05, 0), (0.42, 0.1), (0.2, 0.9), (0.26, 1.2), (0, 1.3)], color=("#a8344a", "#2a4a8a", "#3a7a5a", "#7a4a8a", "#c8a030")[k], seg=10)
                for s in (-1, 1):
                    m.bar((0.2 * s, 1.1, 0), (0.75 * s, 1.3 if s > 0 else 0.9, 0.1), 0.06, "#dcd6c4", seg=5)
    for s in (-1, 1):   # two swans of ice as sofas, icicles, garlands
        with m.at(8.6 * s, 0.1, 4.6, rot=-24 * s):
            m.part("loft", pts=[(0, -1.6), (0.9, -0.8), (1.0, 0.9), (0.3, 1.8), (-0.3, 1.8), (-1.0, 0.9), (-0.9, -0.8)], prof=[(-0.3, 0), (0, 0.5), (0.05, 1.0), (-0.2, 1.05), (-0.3, 0.5)], color=B_, corner=0.3)
            m.tube([(0, 0.7, -1.4), (0, 1.9, -1.9), (0, 2.7, -1.4), (0, 2.6, -2.1)], 0.2, B_, n=5, seg=9, r2=0.13)
            m.part("cone", 0, 2.5, -2.4, r=0.1, len=0.4, seg=6, color="#ff9a40")
        m.lamppost(11.8 * s, 1.2, 4.2, light=COLD)
        m.lamppost(5.4 * s, 9.6, 3.6, light=COLD)
    m.bulbs([(-11.8, 4.2, 1.2), (-5.4, 3.7, 9.4), (0, 5.4, Z - 1.8), (5.4, 3.7, 9.4), (11.8, 4.2, 1.2)], 0.8, color="#ff80b0")
    m.board("MELTS IN MARCH", -7.6, 1.4, 1.0, 0.6, lean=40, legs=1, back="#2a5a7a", color="#f0f8ff")


scene(V, "mark_lak_palace", "mark 1", "box 26 17", "near 2", "tall 13", "put mark_icepalace x=0 z=0", "put crowd_small x=6.4 z=1.0", track="lak_spiegelglatt")


@model(V, "an icebreaker stuck in the lake, 33 x 13 m: she broke all the ice but this; her crew plays on deck, her siren lamp turns", "lamp=1")
def mark_icebreaker(m):
    Z = 7.4
    hole(m, 0, Z, 16.2, 5.4, seg=26)
    for k in range(16):   # broken floes pushed up along her sides
        a = math.radians(22.5 * k + 6)
        floe(m, 14.6 * math.cos(a), Z + 4.9 * math.sin(a), 1.0 + 0.5 * (k % 3) / 2, k * 53, roll=(k * 29 % 40) - 20, pitch=(k * 13 % 30) - 15, y=0.05)
    hull = [(14.0, 0), (11.0, 2.1), (6.4, 3.0), (-10.6, 3.0), (-12.6, 2.2), (-12.8, 0), (-12.6, -2.2), (-10.6, -3.0), (6.4, -3.0), (11.0, -2.1)]
    with m.at(0, 0, Z, roll=3, pitch=-3):
        m.part("loft", 0, 0, 0, pts=hull, prof=[(-0.5, -0.4), (-0.1, 1.0), (0.12, 2.5), (0.18, 2.9), (0, 2.9), (0, 2.4)], color="#b8301e", mat="paint")
        m.part("loft", 0, 1.9, 0, pts=hull, prof=[(0.09, 0), (0.12, 0.3)], color="#f0ece0")
        m.part("loft", 0, 2.35, 0, pts=hull, prof=[(-0.12, 0), (-0.12, 0.06)], color="#5a6a5a")
        m.slab(7.6, 2.4, 4.6, x=-3.6, y=3.6, color="#f0ece0")
        m.slab(5.6, 2.2, 4.2, x=-2.8, y=5.9, color="#f0ece0")
        m.slab(2.8, 1.5, 6.4, x=-1.2, y=7.6, color="#f0ece0")
        m.slab(3.0, 0.16, 6.7, x=-1.2, y=8.4, color="#b8301e")
        m.slab(0.1, 0.8, 5.8, x=0.24, y=7.8, color="#ffe0a0", emit=0.75)
        for k in range(5):
            m.slab(0.8, 0.7, 0.08, x=-6.4 + 1.4 * k, y=3.9, z=-2.33, color="#ffe0a0" if k % 2 else "#2a3a44", **({"emit": 0.75} if k % 2 else {}))
        for k in range(4):
            m.slab(0.7, 0.7, 0.08, x=-4.8 + 1.3 * k, y=6.1, z=-2.13, color="#ffe0a0" if k != 1 else "#2a3a44", **({"emit": 0.75} if k != 1 else {}))
        for k in range(5):
            m.slab(0.7, 0.7, 0.08, x=-2.2 + 0.56 * k, y=7.8, z=-3.23, color="#1e2a32")
        m.turned([(0.95, 7.0), (0.85, 9.4), (0.7, 9.4), (0.8, 7.2)], -5.2, 0, 0, color="#1e1e20", seg=16)
        m.turned([(0.97, 7.9), (0.93, 8.6)], -5.2, 0, 0, color="#e0b820", seg=16)
        m.vent("smoke", -5.2, 9.6, 0, rate=3, r=0.9, alpha=0.5, color="#3a3a3a")
        m.bar((-1.0, 8.4, 0), (-1.0, 11.6, 0), 0.12, "#e0b820")
        m.bar((-1.0, 10.4, -1.4), (-1.0, 10.4, 1.4), 0.06, "#e0b820")
        m.move("radar", at=(-1.0, 9.6, 0), axis="y", speed=110)
        with m.group("radar"):
            m.slab(1.8, 0.3, 0.14, x=-1.0, y=9.7, color="#f0ece0")
            m.part("sphere", -0.7, 9.3, 0, r=0.2, seg=7, color="#ff5030", emit=0.95)
            m.vent("glow", 5.0, 3.0, 0, r=7.0, color="#ff5030")
        m.disc(2.5, 0.08, x=-9.8, y=2.5, color="#3a6a4a", seg=24)   # the landing pad: they skate on it now
        m.part("ring", -9.8, 2.6, 0, r=2.1, thick=0.06, seg=24, color="#f0ece0")
        m.bar((4.0, 2.4, 0), (4.0, 5.4, 0), 0.2, "#e0b820")   # her crane, with a net of beer
        m.bar((4.0, 5.2, 0), (8.6, 6.8, -1.2), 0.13, "#e0b820")
        m.bar((8.6, 6.8, -1.2), (8.6, 4.8, -1.2), 0.02, "#141414", seg=3)
        m.part("sphere", 8.6, 4.4, -1.2, r=0.5, seg=8, color="#6a5a3a")
        m.railing([(6.4, 2.9, -2.8), (11.0, 2.9, -1.95), (13.6, 2.9, 0), (11.0, 2.9, 1.95), (6.4, 2.9, 2.8)], 0.8, "#f0ece0", every=1.6, r=0.035)
        for s in (-1, 1):
            m.turned([(0.55, -1.0), (0.6, 0), (0.3, 0.9), (0, 1.1)], -7.2, 5.0, 2.6 * s, color="#ff8a30", seg=10, pitch=90, rot=90)
        m.text("STUBBORN", 7.4, 1.45, -3.05, 0.8, "#f0ece0", emit=0.3)
        m.bulbs([(-12.4, 3.4, 0), (-1.0, 11.4, 0), (13.4, 3.4, 0)], 1.0)
        m.light(-3.4, 3.4, -4.6)
    # the captain's idea: a saw, a kettle, a sign
    m.board("BACK IN SPRING", -8.6, 1.4, 0.9, 0.62, lean=40, legs=1, back="#e0b820", color="#1a1a1a")
    m.stairs(1.0, 7, 0.32, 0.34, x=2.4, y=0.1, z=1.8, color="#c8ccd0")
    for x in (-14.0, 6.6, 14.6):
        m.lamppost(x, 1.0, 3.8)


scene(V, "mark_lak_icebreaker", "mark 1", "box 34 14", "near 2", "tall 11", "put mark_icebreaker x=0 z=0", "put penguin x=9 z=0.6 rot=190", "put penguin x=10.4 z=1.0 rot=160", track="lak_seerunde")


@model(V, "a crane that hauls a bus out of the ice, lets it slip and starts again, 25 x 15 m; the driver waits on a floe, a queue at the stop", "lamp=1")
def mark_icebus(m):
    T = 16.0
    Z = 6.6
    hole(m, 3.6, Z, 6.8, 4.4, seg=20)
    for x, z, s, a in ((-2.4, 3.0, 1.1, 30), (9.8, 4.0, 1.3, 80), (8.6, 10.4, 1.2, 150), (-1.6, 10.6, 1.4, 210), (4.6, 1.8, 1.0, 270)):
        floe(m, x, z, s, a, roll=7)
    rise = [(0, -2.2), (1.4, -2.2), (7.4, 1.0), (9.4, 1.0), (10.0, -2.2), (T, -2.2)]
    m.move("bus", dir=(0, 1, 0), slide=rise)
    m.move("rock", on="bus", at=(3.6, 1.0, Z), axis="x", swing=4, period=3.2)
    with m.group("rock"):
        with m.at(3.6, 0.7, Z, rot=90, pitch=-17):
            m.part("shell", 0, 0, 0, of="shell_bus", keep=0.5, color="#c8382a", dent=0.05, rust=0.12, lights=1, seed=6)
        for z in (-0.9, 0.9):
            m.bar((0.6, 3.0, Z + z), (1.6, 6.2, Z), 0.04, "#141414", seg=3)
            m.bar((6.0, 4.4, Z + z), (1.6, 6.2, Z), 0.04, "#141414", seg=3)
        m.bar((1.6, 6.2, Z), (1.6, 10.2, Z), 0.05, "#141414", seg=3)
        m.vent("spray", 1.0, 1.4, Z - 1.6, dir=(-0.2, -0.6, -0.8), rate=14, r=0.3, wide=1.6)
        m.vent("spray", 5.4, 1.8, Z - 1.6, dir=(0.2, -0.6, -0.8), rate=14, r=0.3, wide=1.6)
        m.vent("glow", 3.0, 0.8, Z - 3.4, r=7.0, color="#ffd890")
    m.vent("spray", 3.6, 0.2, Z, dir=(0, 7.0, 0), rate=60, r=0.8, wide=4.6, when="9.9:10.5:16")
    m.vent("bubble", 3.6, 0.1, Z, rate=7, r=0.4, wide=4.0)
    # the crane: caterpillars on planks, its jib over the hole
    X = -7.6
    for z in (-1.4, 1.4):
        m.block(5.4, 1.0, 1.0, x=X, y=0.25, z=Z + 0.6 + z, corner=0.4, color="#232322")
    for k in range(5):
        m.slab(0.8, 0.18, 5.6, x=X - 2.4 + 1.2 * k, y=0.12, z=Z + 0.6, color="#7a6248")
    m.block(4.4, 2.2, 2.9, x=X - 0.6, y=1.4, z=Z + 0.6, corner=0.2, edge=0.12, color="#d86a1e", mat="paint")
    m.block(1.6, 1.8, 1.2, x=X + 1.4, y=1.5, z=Z - 1.0, corner=0.12, color="#22303a", mat="glass")
    m.slab(1.6, 1.4, 2.8, x=X - 2.8, y=2.4, z=Z + 0.6, color="#3a3a3c")
    m.lattice((X + 1.2, 3.0, Z + 0.4), (1.7, 11.0, Z), 0.5, "#d86a1e", n=9, r=0.09, thin=0.05, w2=0.28)
    m.bar((X - 1.8, 3.6, Z + 0.6), (1.7, 11.0, Z), 0.035, "#141414", seg=3)
    m.part("sphere", 1.7, 11.4, Z, r=0.2, seg=7, color="#ff4a2a", emit=0.95)
    m.vent("smoke", X - 1.8, 3.8, Z + 1.4, rate=4, r=0.6, alpha=0.6, color="#2e2c2a")
    # the bus stop, still open
    m.slab(4.6, 0.12, 2.0, x=-8.4, y=2.5, z=1.6, pitch=8, color="#3a6a8a")
    for x in (-10.4, -6.4):
        m.bar((x, 0, 2.2), (x, 2.6, 2.2), 0.06, "#c8ccd0")
    m.slab(4.2, 1.6, 0.05, x=-8.4, y=1.3, z=2.3, color="#a8d0e0", mat="glass")
    m.bench(-8.4, 1.8, rot=180)
    m.bar((-5.0, 0, 1.2), (-5.0, 2.7, 1.2), 0.05, "#c8ccd0")
    m.disc(0.5, 0.08, x=-5.0, y=2.9, z=1.2, pitch=60, color="#e0c020", seg=18)
    m.text("BUS", -5.0, 2.95, 1.08, 0.3, "#1a5a2a")
    m.board("LINE 13 DELAYED", 6.4, 1.3, 0.4, 0.6, lean=40, legs=1, back="#e0c020", color="#1a1a1a")
    for x in (-11.4, 0.0, 11.6):
        m.lamppost(x, 1.0, 4.0)


scene(V, "mark_lak_bus", "mark 1", "box 26 14", "near 2", "tall 12", "put mark_icebus x=0 z=0", "put fig_worker x=-3 z=5 rot=80", "put crowd_small x=-8.4 z=0.4 rot=180", track="lak_tauwetter")
