"""The other eight centrepieces of the arenas (tools/marks/arenas.py)."""
from arenas import *


@model(V, "the wake, 26 x 17 m: a long table under a chandelier, guests of bones who drink to somebody, a cake with a lid", "lamp=1")
def arena_wake(m):
    G, R = "#c8a040", "#6a1420"
    m.floor(26, 16.4, z=8.4, color="#3a3640", corner=1.0)
    for x in range(-12, 13, 2):   # chequers
        for z in range(1, 16, 2):
            if (x // 2 + z // 2) % 2:
                m.slab(1.96, 0.02, 1.96, x=x, y=0.09, z=z + 0.4, color="#6a6672")
    m.part("loft", 0, 0.1, 8.0, pts=rect(23.0, 7.6), prof=[(0, 0), (0, 0.03)], corner=0.4, color=R)
    # the table
    m.part("loft", 0, 0.12, 8.0, pts=rect(19.0, 2.9), prof=[(-0.1, 0), (0, 0.9), (0.06, 1.12), (0, 1.2)], corner=0.3, color="#ece6d8")
    m.slab(19.2, 0.03, 0.7, y=1.34, z=8.0, color=R)
    # the guests
    r = random.Random(5)
    for side in (-1, 1):
        for k in range(8):
            x = -8.4 + k * 2.4
            z = 8.0 - side * 2.35
            a = 180 if side > 0 else 0
            with m.at(x, 0.12, z, rot=a):
                m.slab(0.95, 0.1, 0.9, y=0.72, color=R)   # a chair with a pointed back
                for q in (-1, 1):
                    m.bar((q * 0.4, 0, 0.4), (q * 0.4, 2.3, 0.5), 0.05, "#2a1c14")
                    m.bar((q * 0.4, 0, -0.4), (q * 0.4, 0.72, -0.4), 0.05, "#2a1c14")
                m.part("loft", 0, 1.0, 0.46, pitch=-90, pts=[(-0.4, 0), (0.4, 0), (0.4, 1.0), (0, 1.5), (-0.4, 1.0)], prof=[(0, 0), (0, 0.08)], color="#2a1c14")
                if (side, k) == (1, 5):   # one has left
                    continue
                toast = k % 3 == (0 if side > 0 else 1)
                m.skeleton(0, 0.52, 0, 1.3, hip=(0, 0.26, 0), neck=(0, 0.82, 0.04), arms=(None if k % 2 else ((-0.36, 0.5, -0.12), (-0.24, 0.5, -0.5)), False if toast else ((0.36, 0.5, -0.12), (0.2, 0.5, -0.5))),
                           legs=(((-0.13, 0.26, -0.42), (-0.13, -0.32, -0.44)), ((0.13, 0.26, -0.42), (0.13, -0.32, -0.44))), look=(r.uniform(-35, 35), 0, r.uniform(-12, 12)), jaw=0.05 if toast else 0.0)
                if k % 4 == 1:
                    m.tophat(0, 0.52 + 1.22 * 1.3, 0, 1.35)
                if toast:
                    n = "toast%d%d" % (side > 0, k)
                    with m.group(n):
                        m.limb((0.26, 1.51, 0.05), (0.5, 1.42, -0.4), (0.4, 1.9, -0.66), 1.3)
                        m.turned([(0, 0), (0.1, 0), (0.03, 0.05), (0.03, 0.2), (0.13, 0.3), (0.14, 0.46), (0, 0.4)], 0.4, 1.86, -0.72, color=G, seg=10, mat="metal")
                    m.move(n, at=(0.26, 1.51, 0.05), axis="x", swing=14, period=2.2 + 0.2 * k, phase=0.13 * k)
    for k in range(16):   # plates, bottles, bones
        x = -8.9 + k * 1.18
        for z in (7.0, 9.0):
            m.turned([(0, 0), (0.2, 0), (0.32, 0.05), (0.2, 0.03), (0, 0.03)], x, 1.33, z, color="#f4f0e4", seg=12)
        if k % 3 == 0:
            m.turned([(0, 0), (0.12, 0), (0.12, 0.42), (0.05, 0.56), (0.05, 0.74), (0, 0.74)], x + 0.5, 1.34, 7.6, color="#1c4a2c", seg=9, mat="glass")
    for x in (-6.8, 6.8):   # candlesticks
        m.turned([(0, 0), (0.3, 0), (0.1, 0.12), (0.07, 0.7), (0.14, 0.78), (0, 0.8)], x, 1.35, 8.0, color=G, seg=10, mat="metal")
        for q in (-1, 0, 1):
            m.tube([(x, 1.9, 8.0), (x + q * 0.35, 1.95, 8.0), (x + q * 0.5, 2.2, 8.0)], 0.04, G, seg=5)
            m.cyl(0.06, 0.4, x + q * 0.5, 2.2, 8.0, color="#f0ead8", seg=7)
            m.part("cone", x + q * 0.5, 2.72, 8.0, pitch=90, r=0.06, len=0.24, seg=6, color="#ffb040", emit=0.95)
        m.light(x, 2.9, 7.2, "#ffc070", r=0.03)
    # the cake: four storeys, a coffin on top whose lid opens
    for k, (rr, h) in enumerate(((1.35, 0.6), (1.05, 0.55), (0.78, 0.5))):
        y = 1.34 + (0, 0.6, 1.15)[k]
        m.cyl(rr, h, 0, y, 8.0, color="#f4eee4", seg=26)
        for q in range(18):
            a = q * math.pi / 9
            m.ball(0.09, math.cos(a) * rr, y + h, 8.0 + math.sin(a) * rr, color="#2a2028" if k % 2 else "#a02a3a", seg=6)
    m.cyl(0.8, 0.05, 0, 2.98, 8.0, color="#f4eee4", seg=20)
    m.coffin(0, 3.02, 8.0, 0.72, rot=90, color="#2a1c14", lid=False)
    m.skull(0.45, 3.3, 8.0, 1.2, rot=0, pitch=-60)
    with m.group("lid"):
        o = [(-0.24, -1.1), (0.24, -1.1), (0.42, 0.45), (0.26, 1.1), (-0.26, 1.1), (-0.42, 0.45)]
        with m.at(0, 3.35, 8.0, rot=90):
            m.part("loft", pts=[(a * 0.72, b * 0.72) for a, b in o], prof=[(0.02, 0), (0.02, 0.04), (-0.08, 0.1)], color="#3a2618", mat="paint")
            m.slab(0.04, 0.03, 0.7, y=0.11, z=0.07, color=G)
            m.slab(0.24, 0.03, 0.04, y=0.11, z=0.2, color=G)
    m.move("lid", at=(0, 3.35, 8.32), axis="x", turn=[(0, 0), (3, 0), (3.3, 62), (5, 58), (5.6, 66), (6.0, 0), (9, 0)])
    # the chandelier on its own frame, swinging
    for s in (-1, 1):
        m.bar((s * 11.6, 0, 13.6), (s * 11.6, 7.6, 13.6), 0.2, "#2a2630", seg=8)
        m.bar((s * 11.6, 7.4, 13.6), (s * 8.4, 8.4, 11.6), 0.13, "#2a2630")
    m.tube([(-11.6, 7.6, 13.6), (-6, 8.6, 11.2), (0, 8.9, 10.6), (6, 8.6, 11.2), (11.6, 7.6, 13.6)], 0.16, "#2a2630", n=3, seg=8)
    with m.group("chandelier"):
        m.bar((0, 8.8, 10.6), (0, 6.6, 10.6), 0.05, G)
        m.turned([(0, 0), (0.3, 0.1), (0.4, 0.4), (0.15, 0.8), (0, 0.9)], 0, 5.9, 10.6, color=G, seg=12, mat="metal")
        for rr, y, n in ((2.0, 6.0, 10), (1.2, 6.7, 7)):
            m.part("ring", 0, y, 10.6, r=rr, thick=0.07, seg=28, color=G)
            for q in range(n):
                a = q * 2 * math.pi / n
                m.bar((0, 6.5, 10.6), (math.cos(a) * rr, y, 10.6 + math.sin(a) * rr), 0.03, G, seg=4)
                m.cyl(0.07, 0.3, math.cos(a) * rr, y, 10.6 + math.sin(a) * rr, color="#f0ead8", seg=6)
                m.part("cone", math.cos(a) * rr, y + 0.42, 10.6 + math.sin(a) * rr, pitch=90, r=0.07, len=0.26, seg=6, color="#ffc050", emit=0.95)
    m.move("chandelier", at=(0, 8.8, 10.6), axis="z", swing=9, period=4.4)
    m.light(0, 5.6, 8.6, "#ffc870", r=0.03)
    m.board("DEARLY DEPARTED - DINNER IS SERVED", 0, 1.1, 1.0, 0.44, lean=42, legs=1, back="#1c1a22", color=G, w=13.4)


centre("est_wake", "estate", "arena_wake", "27 17.4", 9, scale=1.35)


@model(V, "the dodgems of judgement day, 24 x 16 m: little cars that go round, sparks on the net, a judge with a gavel, scales", "lamp=1")
def arena_dodgems(m):
    R, C, G = "#b8242a", "#f2e6c8", "#e0b030"
    m.floor(23.4, 14.4, z=8.4, color="#4a3a5a", h=0.3, corner=1.4)
    m.part("loft", 0, 0.3, 8.4, pts=rect(21.4, 12.4), prof=[(0, 0), (0, 0.04)], corner=1.0, color="#3a4a5a", mat="metal")
    for k in range(-5, 6):
        m.slab(0.05, 0.02, 12.2, x=k * 1.9, y=0.35, z=8.4, color="#5a6a7a")
    for a, b in (((-11.0, 1.8), (11.0, 1.8)), ((-11.0, 15.0), (11.0, 15.0)), ((-11.4, 2.4), (-11.4, 14.4)), ((11.4, 2.4), (11.4, 14.4))):
        m.bar((a[0], 0.6, a[1]), (b[0], 0.6, b[1]), 0.28, "#1c1c1e", seg=8)
        m.bar((a[0], 0.95, a[1]), (b[0], 0.95, b[1]), 0.1, G, seg=6)
    # the cars, each on its own way, a stiff driver in it
    ways = (circle(-6.0, 8.4, 3.6, 20, 0.36), list(reversed(circle(5.6, 8.2, 3.9, 22, 0.36))), oval(0, 8.4, 18.0, 10.4, y=0.36), [(-3, 0.36, 4.6), (1.5, 0.36, 6.8), (4.2, 0.36, 10.8), (1.0, 0.36, 12.2), (-2.0, 0.36, 9.4), (-5.6, 0.36, 6.2)])
    paint = ("#d83030", "#30a0d8", "#e8c030", "#50b050", "#d860b0", "#f0f0e8", "#8050c0")
    for i in range(7):
        w = ways[i % 4]
        n = "car%d" % i
        m.move(n, path=w, v=2.6 + 0.35 * (i % 3), first=way(w) * (0.0 if i < 4 else 0.5), flat=1)
        with m.group(n):
            c = paint[i]
            m.part("loft", 0, 0.02, 0, pts=[(-0.62, 1.0), (-0.72, 0), (-0.55, -0.95), (0, -1.2), (0.55, -0.95), (0.72, 0), (0.62, 1.0)], prof=[(-0.06, 0), (0.06, 0.1), (0.06, 0.28), (-0.06, 0.34)], corner=0.2, color="#18181a")
            m.part("loft", 0, 0.3, 0, pts=[(-0.55, 0.9), (-0.62, 0), (-0.45, -0.8), (0, -1.0), (0.45, -0.8), (0.62, 0), (0.55, 0.9)], prof=[(0, 0), (0, 0.24), (-0.12, 0.4)], corner=0.2, color=c, mat="paint")
            m.slab(0.8, 0.5, 0.14, y=0.85, z=0.62, color=tint(c, 0.7))
            for q in (-1, 1):
                m.ball(0.1, q * 0.3, 0.56, -0.86, color="#fff4c0", seg=7, emit=0.95)
            m.bar((0, 0.6, 0.86), (0, 4.2, 1.0), 0.035, "#c8ccd0", seg=5)
            m.skeleton(0, 0.42, 0.18, 0.95, hip=(0, 0.2, 0), neck=(0, 0.72, 0.04), arms=(((-0.34, 0.5, -0.16), (-0.12, 0.52, -0.46)), ((0.34, 0.5, -0.16), (0.12, 0.52, -0.46))), legs=(False, False), look=(0, 0, 6 * (i % 3 - 1)))
            m.part("ring", 0, 0.94, -0.3, pitch=60, r=0.16, thick=0.03, seg=10, color="#18181a")
    # the net on its posts: one sees through it from above
    for x in (-10.9, 10.9):
        for z in (2.0, 8.4, 14.8):
            m.bar((x, 0.3, z), (x, 4.4, z), 0.14, G, seg=8)
    for z in (2.0, 14.8):
        m.slab(22.6, 0.7, 0.2, y=4.5, z=z, color=R)
        m.bulbs([(-11.2, 4.5, z - 0.16), (11.2, 4.5, z - 0.16)], 0.56, "#ffe090", 0.1)
    for x in (-11.2, 11.2):
        m.slab(0.2, 0.7, 13.0, x=x, y=4.5, z=8.4, color=R)
    for k in range(1, 12):
        m.bar((-11.0 + k * 1.83, 4.3, 2.0), (-11.0 + k * 1.83, 4.3, 14.8), 0.014, "#c8ccd0", seg=3)
    for k in range(1, 7):
        m.bar((-11.0, 4.3, 2.0 + k * 1.83), (11.0, 4.3, 2.0 + k * 1.83), 0.014, "#c8ccd0", seg=3)
    for x, z, a in ((-6, 5, 1.0), (5, 11, 2.3), (1, 7, 3.4)):
        m.vent("spark", x, 4.2, z, dir=(0, -2.4, 0), r=0.2, rate=22, when=(a, a + 0.35, 4.2))
    m.light(-5.5, 4.0, 7.0, "#ffd080", r=0.03)
    m.light(5.5, 4.0, 7.0, "#d0a0ff", r=0.03)
    # the bench: a judge in a wig, a gavel that never stops, scales with a car and a feather
    with m.at(0, 0, 15.9):
        m.block(5.0, 4.6, 1.8, corner=0.15, color="#4a2a1a")
        m.block(5.6, 0.3, 2.2, y=4.6, corner=0.15, color="#6a3c22")
        m.slab(4.2, 1.2, 0.05, y=2.6, z=-0.93, color="#6a3c22")
        m.text("GUILTY", 0, 2.6, -1.0, 0.8, "#ffd060", emit=0.8)
        m.skeleton(0, 4.5, 0.2, 2.0, hip=(0, 0.1, 0), neck=(0, 0.8, 0), arms=(((-0.5, 0.6, -0.1), (-0.4, 0.3, -0.5)), False), legs=(False, False), jaw=0.05, eyes="#ff5030")
        m.turned([(0.56, 0.1), (0.5, 0.9), (0.4, 1.5), (0.16, 1.68)], 0, 4.5, 0.2, color="#1c1a20", seg=14)
        for q in range(9):   # the wig
            a = math.radians(-20 + q * 27.5)
            m.ball(0.17, math.cos(a) * 0.3, 6.62 + math.sin(a) * 0.24, 0.24, color="#f0ece0", seg=7)
        with m.group("gavel"):
            m.limb((0.42, 5.98, 0.2), (1.0, 5.7, -0.2), (1.1, 6.2, -0.7), 2.0)
            m.bar((1.1, 6.2, -0.7), (1.1, 6.6, -1.4), 0.06, "#8a5a30")
            m.bar((0.8, 6.62, -1.42), (1.4, 6.62, -1.42), 0.2, "#6a3c22", seg=10)
        m.move("gavel", at=(1.0, 5.7, -0.2), axis="x", turn=[(0, 0), (0.7, 14), (1.0, -56), (1.15, -48), (1.4, -56), (2.0, 0), (2.8, 0)])
    m.move("scale", at=(6.0, 6.0, 15.6), axis="z", swing=11, period=5)
    m.bar((6.0, 0.3, 15.6), (6.0, 6.2, 15.6), 0.12, G)
    with m.group("scale"):
        m.bar((3.9, 6.0, 15.6), (8.1, 6.0, 15.6), 0.08, G)
        for s, q in ((-1, 0), (1, 1)):
            x = 6.0 + s * 2.0
            for a in range(3):
                m.bar((x, 6.0, 15.6), (x + math.cos(a * 2.1) * 0.7, 4.3, 15.6 + math.sin(a * 2.1) * 0.7), 0.02, G, seg=3)
            m.turned([(0, 0), (0.6, 0.05), (0.85, 0.2), (0.6, 0.1), (0, 0.06)], x, 4.2, 15.6, color=G, seg=16, mat="metal")
            if q:
                m.part("shell", x, 4.3, 15.6, rot=30, of="shell_hatch", color="#c83a2a", sx=0.3, sy=0.3, sz=0.3, keep=0.3)
            else:
                m.part("loft", x, 4.35, 15.6, rot=40, pts=[(0, -0.6), (0.16, 0), (0.05, 0.5), (-0.05, 0.5), (-0.16, 0)], prof=[(0, 0), (0, 0.03)], color="#f4f4f0")
    m.board("NO BUMPING. NO MERCY.", -5.6, 1.2, 0.8, 0.44, lean=40, legs=1, back=R, color="#ffe8b0", w=8.6)


centre("fair_bumper", "fairground", "arena_dodgems", "24 18", 7, scale=1.1)


@model(V, "the hole in the ice, 22 x 17 m: a pike as long as a bus that comes up for whoever fishes there", "lamp=1")
def arena_pike(m):
    DEEP, ICE, SN = "#1c4a62", "#a8d0e4", "#eef4f8"
    r = random.Random(4)
    o = [(math.cos(k * math.pi / 11) * 6.4 * r.uniform(0.86, 1.08), math.sin(k * math.pi / 11) * 5.0 * r.uniform(0.86, 1.08)) for k in range(22)]
    Z = 8.6
    m.part("loft", 0, 0.02, Z, pts=[(a * 1.22, b * 1.25) for a, b in o], prof=[(0, 0), (-0.3, 0.32)], color=SN)
    m.part("loft", 0, 0.1, Z, pts=[(a * 1.07, b * 1.08) for a, b in o], prof=[(0, 0), (0, 0.27)], color=ICE)
    m.part("loft", 0, 0.34, Z, pts=o, prof=[(0, 0), (0, 0.05)], color=DEEP, mat="paint")
    for x, z, s, a in ((-3.6, 6.4, 0.9, 20), (4.0, 10.6, 1.1, 70), (3.0, 5.6, 0.7, 140), (-2.6, 11.4, 0.8, 200)):
        n = "floe%d" % int(a)
        with m.group(n):
            m.part("loft", x, 0.3, z, pts=[(-1.0 * s, -0.6 * s), (0.3 * s, -0.9 * s), (1.1 * s, -0.1 * s), (0.6 * s, 0.8 * s), (-0.7 * s, 0.7 * s)], prof=[(-0.05, 0), (0, 0.1), (-0.04, 0.3)], rot=a, color=ICE)
        m.move(n, at=(x, 0.4, z), axis="z", swing=6, period=2.4 + 0.3 * s, phase=0.01 * a)
    # the pike: up it comes, jaws open, and down again
    with m.group("pike"):
        with m.at(0, 0.4, Z + 0.6, pitch=62):
            B, L_ = "#5a7a3a", "#d8d8a8"
            m.part("loft", 0, 0, 1.6, pts=[(-0.7, -2.6), (0.7, -2.6), (1.15, -0.6), (1.1, 1.8), (0.5, 4.4), (-0.5, 4.4), (-1.1, 1.8), (-1.15, -0.6)], prof=[(-0.45, -0.95), (0, -0.3), (0, 0.3), (-0.4, 0.95)], corner=0.4, color=B, col2=L_, mat="paint")
            for q in range(14):   # its spots
                m.disc(0.16, 0.04, x=r.uniform(-0.6, 0.6), y=0.94, z=r.uniform(-0.6, 5.0), color="#c8d088", seg=8)
            for up, sgn in ((26, 1), (-24, -1)):   # the jaws
                with m.at(0, 0.1 * sgn, -0.9, pitch=up):
                    m.part("loft", 0, 0.12 * sgn, 0, pts=[(-0.85, 0.2), (-0.7, -1.4), (-0.42, -2.9), (0.42, -2.9), (0.7, -1.4), (0.85, 0.2)], prof=[(0, -0.14), (0.02, 0.1), (-0.14, 0.24)] if sgn > 0 else [(-0.14, -0.24), (0.02, -0.1), (0, 0.14)], corner=0.2, color=B, mat="paint")
                    m.part("loft", 0, -0.05 * sgn, 0, pts=[(-0.7, 0.2), (-0.56, -1.3), (-0.3, -2.7), (0.3, -2.7), (0.56, -1.3), (0.7, 0.2)], prof=[(0, -0.03), (0, 0.03)], color="#c85a5a")
                    for q in range(8):
                        for s in (-1, 1):
                            z = -0.2 - q * 0.36
                            m.part("cone", s * (0.74 - 0.045 * q), -0.2 * sgn, z, pitch=-90 * sgn, r=0.075, len=0.42, seg=4, color="#f8f4e4")
            for s in (-1, 1):
                m.ball(0.24, s * 0.72, 0.66, -1.0, color="#f0c020", seg=10, emit=0.4)
                m.ball(0.12, s * 0.8, 0.72, -1.16, color="#101010", seg=8)
                m.part("loft", s * 1.0, -0.4, 1.0, roll=-s * 40, pts=[(0, -0.4), (s * 1.3, 0.5), (s * 1.1, 1.0), (0, 0.5)], prof=[(0, 0), (0, 0.06)], color="#a85a2a")
    m.move("pike", dir=(0, 0.88, -0.47), slide=[(0, -9), (3.6, -9), (4.3, 0.4), (4.9, 0.9), (5.4, 0.2), (6.4, -9), (11, -9)], show=[(3.5, 6.4)])
    m.vent("spray", 0, 0.5, Z - 1.4, dir=(0, 5.5, -0.8), r=0.5, rate=50, when=(3.6, 4.5, 11))
    m.vent("spray", 0, 0.5, Z - 0.4, dir=(0, 4.0, 0.4), r=0.6, rate=50, when=(6.0, 6.7, 11))
    m.vent("bubble", 0.4, 0.45, Z, r=0.7, rate=12, when=(1.6, 3.6, 11))
    # those who fish: a stool, a rod that bends when it bites; an empty stool, boots
    with m.at(-6.9, 0.3, 3.6, rot=200):
        m.cyl(0.36, 0.55, color="#6a4a2c", seg=12)
        m.skeleton(0, 0.3, 0, 1.5, hip=(0, 0.2, 0), neck=(0, 0.72, -0.04), arms=(((-0.36, 0.46, -0.2), (-0.08, 0.46, -0.44)), ((0.36, 0.46, -0.2), (0.08, 0.5, -0.5))), legs=(((-0.16, 0.24, -0.42), (-0.16, -0.18, -0.46)), ((0.16, 0.24, -0.42), (0.16, -0.18, -0.46))))
        m.turned([(0.22, 0), (0.25, 0.1), (0.2, 0.34), (0, 0.4)], 0, 1.72, 0, color="#a02a2a", seg=12)
        m.ball(0.1, 0, 2.16, 0, color="#f0ece0", seg=7)
        with m.group("rod"):
            m.tube([(0, 1.0, -0.7), (0, 1.9, -2.0), (0, 2.1, -3.4)], 0.04, "#8a6a3a", n=3, seg=5, r2=0.015)
            m.bar((0, 2.1, -3.4), (0, 0.1, -4.4), 0.012, "#e8f0f4", seg=3)
        m.move("rod", at=(0, 1.0, -0.7), axis="x", turn=[(0, 0), (2.6, 0), (2.9, -10), (3.2, 3), (3.6, -16), (4.3, 12), (7, 0), (11, 0)])
    m.cyl(0.36, 0.55, 6.6, 0.3, 3.4, color="#6a4a2c", seg=12)
    for q in (-1, 1):   # the boots of the one before
        m.turned([(0.2, 0), (0.2, 0.5), (0.24, 0.55), (0.16, 0.55), (0, 0.4)], 6.6 + q * 0.3, 0.3, 2.6, color="#2a5a3a", seg=10)
        m.part("sphere", 6.6 + q * 0.3, 0.42, 2.38, r=0.2, rx=0.17, ry=0.14, rz=0.3, seg=9, color="#2a5a3a")
    m.vent("steam", 6.6, 0.8, 2.6, r=0.3, rate=2)
    m.board(("LAST CATCH:", "THE ANGLER"), 0.6, 1.6, 0.9, 0.62, lean=40, legs=1, back="#6a4a2c", color="#f0ece0")
    for x, z in ((-9.6, 2.6), (9.4, 6.0), (8.4, 12.6)):
        m.part("fir", x, 0, z, h=3.4, r=1.2, snow=0.8, sag=0.3, color="#2f4a34")
    for x in (-10.0, 10.0):
        m.lamppost(x, 1.2, 4.4)


centre("lak_loch", "lake", "arena_pike", "22 17", 6, "put penguin x=6.4 z=2.2 rot=20 scale=1.5", "put penguin x=8.2 z=2.8 rot=-15 scale=1.5", "put penguin x=-6.6 z=2.0 rot=30 scale=1.5", scale=1.5)


@model(V, "the turntable, 24 x 16 m: a carriage that has been going round since the timetable was lost", "lamp=1")
def arena_turntable(m):
    I, Y, R = "#3a3e42", "#e0b020", "#a8321e"
    Z = 8.2
    m.turned([(7.9, 0), (7.9, 0.4), (7.5, 0.45), (7.3, 0.1), (0, 0.1)], 0, 0.02, Z, color="#4a4844", seg=48)
    m.part("ring", 0, 0.18, Z, r=6.4, thick=0.09, seg=48, color="#8a8e92", mat="metal")
    for k in range(6):   # tracks leading to it, of which none leads away
        a = math.radians(k * 60 + 30)
        with m.at(math.cos(a) * 9.6, 0, Z + math.sin(a) * 9.6, rot=-math.degrees(a) + 90):
            for s in (-1, 1):
                m.slab(0.1, 0.16, 3.2, x=s * 0.72, y=0.2, color="#9a8a7a", mat="metal")
            for q in range(5):
                m.slab(2.3, 0.12, 0.26, y=0.08, z=-1.3 + q * 0.65, color="#4a3a2c")
    m.move("table", at=(0, 0, Z), axis="y", turn=[(0, 0), (9, 172), (12, 180), (21, 352), (24, 360)])
    with m.group("table"):
        m.slab(3.0, 0.24, 14.6, y=0.42, z=Z, color=I)
        for s in (-1, 1):
            m.slab(0.1, 0.12, 14.6, x=s * 0.72, y=0.6, z=Z, color="#b0a898", mat="metal")
            m.slab(0.6, 0.06, 14.6, x=s * 1.9, y=0.56, z=Z, color="#6a5238")
            m.railing([(s * 2.2, 0.56, Z - 7.2), (s * 2.2, 0.56, Z + 7.2)], 0.9, Y, every=1.6)
        # the carriage
        with m.at(0, 0.66, Z):
            m.part("loft", 0, 0.5, 0, pts=rect(2.6, 12.4), prof=[(0, 0), (0, 1.75), (-0.16, 2.25), (-0.5, 2.6), (-0.9, 2.72)], corner=0.4, color=R, mat="paint")
            m.part("loft", 0, 1.02, 0, pts=rect(2.64, 12.44), prof=[(0, 0), (0, 0.16)], corner=0.4, color="#e8dcc0")
            m.part("loft", 0, 2.7, 0, pts=rect(1.7, 10.8), prof=[(0, 0), (0, 0.18), (-0.2, 0.3)], corner=0.4, color="#8a8680")
            for s in (-1, 1):
                for k in range(8):
                    m.slab(0.05, 0.75, 1.0, x=s * 1.31, y=1.85, z=-5.0 + k * 1.43, color="#ffd890" if k % 3 else "#2a2c30", emit=0.7 if k % 3 else None)
                for z in (-3.8, 3.8):
                    for q in (-0.8, 0.8):
                        m.disc(0.4, 0.14, x=s * 0.76, y=0.32, z=z + q, roll=90, color="#2a2624", seg=14)
            for e in (-1, 1):
                m.slab(1.7, 0.8, 0.06, y=1.9, z=e * 6.22, color="#1c242c", mat="glass")
                for q in (-0.8, 0.8):
                    m.ball(0.17, q, 1.0, e * 6.22, color="#fff0c0", seg=9, emit=0.95)
                m.bar((0, 0.7, e * 6.2), (0, 0.7, e * 6.7), 0.16, I)
            m.text("LINE 13", -1.36, 0.92 + 0.45, 0, 0.42, "#e8dcc0", face="left")
            m.text("LINE 13", 1.36, 0.92 + 0.45, 0, 0.42, "#e8dcc0", face="right")
            # one who rides on the roof
            m.skeleton(0, 2.9, 1.6, 1.4, hip=(0, 0.16, 0), neck=(0, 0.68, 0.04), arms=(None, ((0.5, 0.8, 0), (0.6, 1.1, 0))), legs=(((-0.22, 0.34, -0.34), (-0.2, 0.02, -0.62)), ((0.22, 0.34, -0.34), (0.2, 0.02, -0.62))))
            m.turned([(0.2, 0), (0.2, 0.12), (0.26, 0.14), (0.24, 0.26), (0, 0.28)], 0, 4.2, 1.66, color="#1c2f5a", seg=12)
    # the signal box with its levers, the clock without hands
    m.gable(3.6, 3.0, 3.0, 4.2, x=-10.0, z=13.4, wall="#8a4a38", roof="#3a3c40", over=0.3)
    m.pane(2.8, 1.2, -10.0, 2.0, 11.88)
    m.light(-10.0, 2.4, 11.2, WARM, r=0.03)
    for k in range(5):
        m.bar((-11.2 + k * 0.45, 0, 10.6), (-11.1 + k * 0.45 + 0.1 * (k % 2), 1.3, 10.6 - 0.3 * (k % 2)), 0.045, "#c8ccd0")
        m.ball(0.07, -11.1 + k * 0.45 + 0.1 * (k % 2), 1.32, 10.6 - 0.3 * (k % 2), color=("#c82a20", "#2a6ac8")[k % 2], seg=7)
    m.bar((10.2, 0, 13.0), (10.2, 4.2, 13.0), 0.12, I)
    m.disc(0.95, 0.24, x=10.2, y=4.6, z=12.9, pitch=70, color=I, seg=24)
    m.disc(0.82, 0.04, x=10.2, y=4.68, z=12.76, pitch=70, color="#f6f0dc", seg=24, emit=0.6)
    m.light(10.2, 4.6, 12.0, COLD, r=0.03)
    m.board(("NEXT DEPARTURE:", "NEVER"), 9.0, 1.6, 0.8, 0.5, lean=40, legs=1, back="#1c3468", color="#f4f0e4")
    m.part("shell", -8.8, 0.02, 1.6, rot=40, of="rat_body", sx=1.8, sy=1.8, sz=1.8)
    m.part("shell", -9.8, 0.02, 2.4, rot=80, of="rat_body", sx=1.8, sy=1.8, sz=1.8)


centre("mtr_abstellgleis", "metro", "arena_turntable", "24 17.4", 5)


@model(V, "the deep freeze, 20 x 15 m: a chest freezer the size of a house, a mammoth among the peas", "lamp=1")
def arena_freezer(m):
    W, B, ICE, SN = "#e8ecf0", "#3a6a9a", "#a8d8ee", "#f0f6fa"
    Z = 9.0
    m.mound(9.8, 0.35, 0, Z, SN, seed=3, rough=0.1)
    # the chest: walls round a well
    for w, d, x, z in ((15.0, 0.8, 0, Z - 4.1), (15.0, 0.8, 0, Z + 4.1), (0.8, 7.4, -7.1, Z), (0.8, 7.4, 7.1, Z)):
        m.block(w, 4.2, d, x=x, y=0.1, z=z, corner=0.2, edge=0.12, color=W, mat="paint")
    m.part("loft", 0, 3.3, Z, pts=rect(13.6, 7.6), prof=[(0, 0), (0, 0.1)], color=ICE)
    for k in range(18):   # the frost on its rim
        a = k * 0.35
        m.part("dome", (-7.0 + (k % 9) * 1.75), 4.25, Z + (-4.0 if k < 9 else 4.0), r=1, rx=0.95, ry=0.16 + 0.1 * abs(math.sin(k * 2)), rz=0.5, seg=10, color=SN)
    m.slab(6.0, 0.9, 0.06, x=-3.6, y=3.1, z=Z - 4.55, color=B)
    m.text("GRAVES FROST", -3.6, 3.1, Z - 4.62, 0.55, W)
    m.block(2.0, 0.7, 0.12, x=5.4, y=0.7, z=Z - 4.52, corner=0.08, color="#2a3038")
    m.disc(0.16, 0.08, x=5.0, y=1.05, z=Z - 4.62, pitch=90, color="#30ff60", seg=10, emit=0.95)
    m.text("-40", 5.7, 1.05, Z - 4.62, 0.36, "#60c8ff", emit=0.95)
    for k in range(7):
        m.slab(2.4, 0.07, 0.1, x=5.4, y=1.7 + k * 0.17, z=Z - 4.52, color="#9aa4ae")
    # the mammoth: his back, his head, his tusks look out of the ice
    with m.at(-2.4, 2.7, Z + 0.2, rot=-62):
        F = "#6a4228"
        m.part("sphere", 0, 0.8, 0.6, r=1.7, rx=1.6, ry=1.6, rz=2.3, seg=18, color=F)
        m.part("sphere", 0, 1.9, -1.4, r=1.0, rx=1.0, ry=1.15, rz=1.0, seg=16, color=tint(F, 1.1))
        m.part("dome", 0, 2.7, -1.3, r=0.6, rx=0.7, ry=0.6, rz=0.7, color="#4a2c1a")
        m.tube([(0, 1.7, -2.2), (0, 1.0, -2.9), (0, 1.0, -3.5), (0, 1.7, -3.8)], 0.36, tint(F, 1.05), n=4, seg=10, r2=0.16)
        for s in (-1, 1):
            m.tube([(s * 0.55, 1.4, -2.0), (s * 1.0, 0.9, -3.0), (s * 1.0, 1.4, -4.1), (s * 0.5, 2.4, -4.4)], 0.2, "#f0e6cc", n=4, seg=9, r2=0.05)
            m.part("loft", s * 0.95, 2.0, -1.0, roll=s * 24, pitch=-90, pts=[(0, 0.4), (s * 0.9, 0.3), (s * 0.8, -0.6), (0, -0.4)], prof=[(0, 0), (0, 0.1)], corner=0.15, color=tint(F, 0.85))
            m.ball(0.1, s * 0.5, 2.1, -2.2, color="#101010", seg=8)
        for k in range(26):   # shaggy
            a = k * 0.24
            m.tube([(math.cos(a) * 1.5, 1.2, 0.6 + math.sin(a) * 2.1), (math.cos(a) * 1.75, 0.5, 0.6 + math.sin(a) * 2.4)], 0.13, tint(F, 0.75 + 0.05 * (k % 5)), seg=4, r2=0.03)
    # beside him: peas, fish fingers, an ice lolly, a coffin at the back
    for x, z, a, c, t in ((3.2, Z - 2.2, 20, "#3a8a3a", "PEAS"), (4.6, Z + 1.8, -14, "#d87a2a", "FISH"), (5.4, Z - 0.6, 70, "#c83a5a", "HOPE")):
        with m.at(x, 3.4, z, rot=a, pitch=20):
            m.block(1.9, 0.5, 1.3, corner=0.08, color=c, mat="paint")
            with m.at(0, 0.52, 0):
                m.text(t, 0, 0, 0, 0.5, W, face="top", bold=0.09)
    m.coffin(1.6, 3.4, Z + 2.4, 1.2, rot=80, color="#8ab8d0", trim="#e8f4fa")
    with m.at(1.4, 3.3, Z - 0.6, pitch=-18, roll=12):
        m.block(0.9, 2.0, 0.36, corner=0.4, edge=0.1, color="#e84a7a", mat="paint")
        m.bar((0, -0.6, 0), (0, 0.1, 0), 0.1, "#d8b080")
    # the lid: it opens, it shuts
    with m.group("lid"):
        with m.at(0, 4.36, Z):
            m.block(15.4, 0.6, 9.2, corner=0.3, edge=0.14, color=W, mat="paint")
            m.slab(10.0, 0.03, 4.8, y=0.62, color=B)
            with m.at(0, 0.66, 0.0):
                m.text("KEEP", 0, 0, 1.1, 1.3, W, face="top", bold=0.09)
                m.text("SHUT", 0, 0, -1.1, 1.3, W, face="top", bold=0.09)
            m.block(2.4, 0.3, 0.4, y=0.1, z=-4.8, corner=0.1, color="#9aa4ae")
            m.slab(13.4, 0.1, 7.2, y=-0.05, color=ICE)
    m.move("lid", at=(0, 4.36, Z + 4.4), axis="x", turn=[(0, 74), (6, 74), (6.7, 4), (6.9, 9), (7.1, 0), (8.6, 0), (9.6, 74), (13, 74)])
    for x in (-5, 0, 5):
        m.vent("steam", x, 4.0, Z - 3.6, dir=(0, 0.7, -1.3), r=1.0, rate=6, when=(8.8, 12.5, 13))
    m.light(0, 5.0, Z - 1.0, "#90d8ff", r=0.03)
    # who wanted an ice: frozen before it with his hand out
    m.skeleton(3.0, 0.3, 2.2, 1.6, rot=180, color="#b8dcec", arms=(None, ((0.4, 1.34, -0.3), (0.34, 1.5, -0.62))), look=(0, -20, 0))
    m.board("CLOSE THE DOOR", -4.4, 1.3, 1.4, 0.55, lean=40, legs=1, back=B, color=W)
    for x in (-9.0, 9.0):
        m.lamppost(x, 1.6, 4.8, light=COLD)


centre("pas_eis", "pass", "arena_freezer", "20 15", 9, scale=1.5)


@model(V, "the party, 22 x 17 m: a bomb with a hat, a fuse that burns, a glitter ball, guests who dance", "lamp=1")
def arena_bomb(m):
    Z = 9.6
    m.floor(20, 14.4, z=8.6, color="#4a4638", corner=1.0)
    for x in range(-4, 5):   # a dance floor whose tiles change
        for z in range(0, 3):
            g = (x + 2 * z) % 3
            with m.group("tile%d" % g):
                m.slab(1.5, 0.08, 1.5, x=x * 1.6, y=0.14, z=2.4 + z * 1.6, color=("#ff3a8a", "#30c8ff", "#ffd030")[g], emit=0.8)
    for g in range(3):
        m.slab(14.6, 0.05, 5.0, y=0.1, z=4.0, color="#1a1a20") if g == 0 else None
        m.move("tile%d" % g, show=[(0.5 * g, 0.5 * g + 0.5)], period=1.5)
    # the bomb
    m.turned([(1.6, 0), (2.4, 0.1), (2.4, 0.5), (1.9, 0.6)], 0, 0.1, Z, color="#6a5a3a", seg=24)
    m.ball(3.3, 0, 3.7, Z, color="#1c1c22", seg=34, mat="paint")
    m.part("sphere", -1.2, 5.0, Z - 2.4, r=0.5, rx=0.75, ry=0.4, rz=0.25, seg=12, color="#5a5a66")
    with m.at(0, 3.7, Z, pitch=30):
        m.turned([(1.0, 3.1), (1.0, 3.6), (0.86, 3.7), (0, 3.7)], color="#3a3a42", seg=20, mat="metal")
        m.tube([(0, 3.6, 0), (0.2, 4.5, 0.2), (0.9, 5.0, 0.3), (1.5, 4.6, 0.0)], 0.12, "#c8b080", n=5, seg=7)
    m.vent("spark", 1.5, 7.7, Z + 2.4, dir=(0.5, 2.4, -0.4), r=0.34, rate=36, wide=0.25)
    m.vent("glow", 1.5, 7.6, Z + 1.6, r=7.0, color="#ffb050")
    for s in (-1, 1):   # its face
        m.ball(0.62, s * 1.1, 4.3, Z - 2.72, color="#f8f4e8", seg=14)
        m.ball(0.3, s * 1.0, 4.36, Z - 3.24, color="#101010", seg=10)
        m.bar((s * 1.7, 5.2, Z - 2.5), (s * 0.6, 4.96, Z - 3.1), 0.12, "#f8f4e8")
    m.tube([(-1.4, 3.0, Z - 3.0), (-0.7, 2.4, Z - 3.18), (0, 2.2, Z - 3.1), (0.7, 2.4, Z - 3.18), (1.4, 3.0, Z - 3.0)], 0.13, "#f8f4e8", n=3, seg=6)
    with m.at(-1.7, 6.3, Z - 0.6, roll=26, pitch=16):   # the hat
        m.turned([(0.95, 0), (0.0, 2.6)], color="#e03a6a", seg=18)
        for k in range(3):
            m.turned([(0.96 - 0.36 * k * 0.8, k * 0.8), (0.86 - 0.36 * k * 0.8, k * 0.8 + 0.28)], color="#ffe060", seg=18)
        m.ball(0.3, 0, 2.7, 0, color="#ffffff", seg=10)
    # the glitter ball on a gallows
    m.lattice((-8.4, 0.1, 6.6), (-8.4, 7.0, 6.6), 0.22, "#c8ccd0", n=10, r=0.05)
    m.lattice((-8.4, 7.0, 6.6), (-3.8, 7.0, 4.2), 0.2, "#c8ccd0", n=8, r=0.05)
    m.bar((-4.0, 7.0, 4.3), (-4.0, 6.2, 4.3), 0.03, "#c8ccd0")
    with m.group("glitter"):
        for q in range(7):
            b = math.radians(-72 + q * 24)
            n = max(4, int(12 * math.cos(b)))
            for k in range(n):
                a = 2 * math.pi * k / n
                m.slab(0.34, 0.3, 0.06, x=-4.0 + math.cos(a) * math.cos(b) * 0.85, y=5.35 + math.sin(b) * 0.85, z=4.3 + math.sin(a) * math.cos(b) * 0.85, rot=90 - math.degrees(a) + 0, color=("#f4f8ff", "#a8b4c8", "#ffd8f0", "#c8e8ff")[(k + q) % 4], emit=0.5 if (k + q) % 3 == 0 else None)
        m.ball(0.8, -4.0, 5.35, 4.3, color="#8a94a8", seg=12)
    m.move("glitter", at=(-4.0, 5.35, 4.3), axis="y", speed=50)
    m.light(-4.0, 4.4, 3.6, "#ff80d0", r=0.03)
    m.light(3.6, 4.0, 3.2, "#80d0ff", r=0.03)
    # those who dance
    for i, (x, z) in enumerate(((-4.6, 3.6), (-1.6, 4.8), (1.8, 3.2), (4.8, 4.6))):
        n = "dancer%d" % i
        with m.group(n):
            m.skeleton(x, 0.2, z, 1.5, rot=190 + 25 * math.sin(i * 2), arms=(((-0.5, 1.6, 0), (-0.4, 1.95, -0.1)), ((0.5, 1.6, 0), (0.62, 1.9, -0.1)) if i % 2 else ((0.5, 1.2, 0), (0.26, 1.0, -0.2))),
                       legs=(((-0.3, 0.5, -0.12), (-0.16, 0.04, 0.0)), ((0.26, 0.56, -0.2), (0.34, 0.12, -0.1))), look=(0, 0, 10 * (i % 2 * 2 - 1)), jaw=0.05)
            if i % 2:
                m.part("dome", x, 0.2 + 1.72 * 1.5, z, r=0.3, rx=0.27, ry=0.26, rz=0.3, color="#5c6640")
            else:
                m.part("cone", x, 0.2 + 1.98 * 1.5, z, pitch=90, r=0.16, len=0.6, seg=10, color=("#30c8ff", "#ffd030")[i // 2])
        m.move(n, at=(x, 0.2, z), axis="z", swing=11, period=1.0 + 0.1 * (i % 2), phase=0.25 * i)
    # crates of what makes the noise, bunting
    for x, y, z, a in ((7.6, 0.1, 6.0, 10), (7.9, 0.1, 8.2, -20), (7.7, 1.1, 6.9, 30), (-7.8, 0.1, 10.6, 14)):
        with m.at(x, y, z, rot=a):
            m.block(1.7, 1.0, 1.4, corner=0.04, color="#6a7044")
            for q in (-0.5, 0.5):
                m.slab(1.74, 0.1, 1.44, y=0.5 + q * 0.7, color="#4a5030")
            m.text("TNT", 0, 0.5, -0.76, 0.5, "#e0b020")
    for a, b in (((-8.4, 7.0, 6.6), (0, 8.6, Z + 0.4)), ((0, 8.6, Z + 0.4), (8.6, 5.6, 6.6))):
        for k in range(1, 11):
            t = k / 11
            p = [a[i] + (b[i] - a[i]) * t for i in range(3)]
            m.part("cone", p[0], p[1] - 0.9 * math.sin(t * math.pi) - 0.2, p[2], pitch=-90, r=0.2, len=0.5, seg=3, color=("#ff3a8a", "#ffd030", "#30c8ff", "#60d060")[k % 4])
    m.bar((8.6, 0.1, 6.6), (8.6, 5.7, 6.6), 0.08, "#c8ccd0")
    m.board(("GOING OUT", "WITH A BANG"), 6.4, 1.5, 0.9, 0.55, lean=40, legs=1, back="#e0b020")


centre("prv_crater", "proving", "arena_bomb", "21 16.6", 9)


@model(V, "the boiler, 21 x 17 m: a kettle with a door that glows, needles past the red, pistons, somebody shovelling", "lamp=1")
def arena_boiler(m):
    I, C, Y = "#4a3a34", "#b87038", "#e0a820"
    Z = 9.4
    m.floor(20, 15.6, z=8.6, color="#4a4844", corner=0.4)
    m.turned([(3.6, 0), (3.9, 0.3), (3.9, 0.8), (3.7, 0.9), (3.7, 4.6), (3.95, 4.7), (3.95, 5.2), (3.6, 5.3), (3.0, 6.6), (1.9, 7.5), (0.9, 7.8), (0.9, 8.8), (1.2, 8.9), (1.2, 9.2), (0.7, 9.2), (0.6, 8.6), (0, 8.6)], 0, 0.08, Z, color=C, seg=40, mat="metal")
    for y, rr in ((0.62, 3.95), (2.6, 3.76), (4.95, 4.0)):
        for k in range(32):   # rivets
            a = k * math.pi / 16
            m.ball(0.09, math.cos(a) * rr, y, Z + math.sin(a) * rr, color=tint(C, 1.3), seg=5)
    m.turned([(3.74, 2.5), (3.78, 2.55), (3.78, 2.75), (3.74, 2.8)], 0, 0.0, Z, color=tint(C, 0.7), seg=40)
    m.vent("steam", 0, 9.4, Z, r=1.5, rate=9)
    # the firebox: its door swings, inside it burns
    m.slab(2.7, 1.9, 0.4, y=1.3, z=Z - 3.72, color=I)
    m.slab(2.1, 1.35, 0.1, y=1.3, z=Z - 3.94, color="#ff6a1a", emit=0.95)
    for k in range(6):
        m.bar((-0.9 + k * 0.36, 0.66, Z - 4.0), (-0.9 + k * 0.36, 1.1 + 0.3 * abs(math.sin(k * 2)), Z - 4.0), 0.05, "#ffd040", emit=0.95)
    m.vent("fire", 0, 1.0, Z - 4.2, dir=(0, 1.0, -0.9), r=0.7, rate=8)
    m.vent("glow", 0, 1.4, Z - 5.6, r=9.0, color="#ff8030")
    with m.group("door"):
        with m.at(1.15, 1.3, Z - 4.05):
            m.block(2.3, 1.7, 0.14, x=-1.15, y=-0.85, corner=0.03, color=I)
            for q in (-0.5, 0.5):
                m.slab(1.9, 0.14, 0.06, x=-1.05, y=q, z=-0.1, color="#2a2220")
            m.text("OPEN SLOWLY", -1.15, 0.0, -0.1, 0.22, Y)
    m.move("door", at=(1.15, 1.3, Z - 4.05), axis="y", turn=[(0, 100), (3.6, 100), (4.4, 12), (5.0, 24), (5.6, 100), (7, 100)])
    # the gauges: one large, two small, all past the red
    for i, (x, y, rr, z, sp) in enumerate(((0, 4.2, 1.35, Z - 3.75, 1.0), (-2.3, 3.2, 0.7, Z - 3.05, 1.4), (2.3, 3.2, 0.7, Z - 3.05, 0.8))):
        with m.at(x, y, z, rot=(0, 28, -28)[i], pitch=24):
            m.disc(rr, 0.3, pitch=90, color="#c8a040", seg=30, mat="metal")
            m.disc(rr * 0.88, 0.05, z=-0.17, pitch=90, color="#f4f0e2", seg=30, emit=0.25)
            for k in range(11):
                a = math.radians(-125 + 25 * k)
                m.slab(0.07 * rr, 0.2 * rr, 0.03, x=-math.sin(a) * 0.72 * rr, y=math.cos(a) * 0.72 * rr, z=-0.2, roll=math.degrees(a), color="#c82018" if k < 3 else "#2a2624")
            n = "gauge%d" % i
            with m.group(n):
                m.slab(0.08 * rr, 0.72 * rr, 0.04, y=0.28 * rr, z=-0.24, color="#c82018")
            m.disc(0.12 * rr, 0.08, z=-0.26, pitch=90, color="#2a2624", seg=10)
            m.move(n, at=(0, 0, 0), axis="z", turn=[(0, 84 * 1), (0.4 / sp, 112), (0.9 / sp, 92), (1.3 / sp, 120), (1.9 / sp, 100), (2.6 / sp, 84)])
    # pipes, a wheel, the pistons that work
    for s in (-1, 1):
        m.tube([(s * 3.4, 5.6, Z), (s * 5.6, 5.9, Z), (s * 6.6, 5.0, Z), (s * 6.6, 0.1, Z)], 0.42, "#8a8e92", n=4, seg=12, mat="metal")
        for y in (1.6, 3.8):
            m.disc(0.62, 0.18, x=s * 6.6, y=y, z=Z, color="#5a5e62", seg=14)
        with m.at(s * 8.0, 0.08, Z - 1.2):   # a steam engine at each side
            m.block(1.6, 0.7, 3.4, corner=0.1, color=I)
            m.cyl(0.62, 1.8, 0, 0.7, 0.8, color="#8a3a24", seg=18, mat="paint")
            n = "rod%d" % (s > 0)
            with m.group(n):
                m.bar((0, 2.0, 0.8), (0, 3.9, 0.8), 0.12, "#d8dce0", mat="metal")
                m.block(0.8, 0.3, 0.5, y=3.8, z=0.8, corner=0.05, color=Y)
            m.move(n, dir=(0, 1, 0), nod=0.42, period=1.6, phase=0.5 * (s > 0))
            w = "fly%d" % (s > 0)
            with m.group(w):
                m.part("ring", 0, 2.0, -1.0, roll=90, r=1.25, thick=0.13, seg=26, color="#c82a20")
                for q in range(5):
                    a = q * 2 * math.pi / 5
                    m.bar((0, 2.0, -1.0), (0, 2.0 + math.cos(a) * 1.2, -1.0 + math.sin(a) * 1.2), 0.07, "#a02018")
            m.bar((-0.7, 2.0, -1.0), (0.7, 2.0, -1.0), 0.1, "#d8dce0")
            m.move(w, at=(0, 2.0, -1.0), axis="x", speed=225)
        m.vent("steam", s * 6.6, 4.4, Z - 0.6, dir=(s * 1.0, 0.8, -1.4), r=0.9, rate=9, when=(1.0 if s > 0 else 3.0, 2.0 if s > 0 else 4.0, 5.0))
    # coal, one who shovels
    m.part("rock", -4.4, 0.1, 3.2, rx=1.9, ry=1.1, rz=1.5, rough=0.4, cuts=6, split=3, seed=8, color="#1c1c20", col2="#34343a")
    with m.group("stoker"):
        m.skeleton(-2.4, 0.1, 3.4, 1.5, rot=150, hip=(0, 0.86, 0.05), neck=(0, 1.28, -0.2), arms=(((-0.4, 1.0, -0.34), (-0.1, 0.8, -0.5)), ((0.4, 1.0, -0.4), (0.14, 0.72, -0.78))), look=(0, -10, 0), eyes="#ffb040")
        with m.at(-2.4, 0.1, 3.4, rot=150):
            m.bar((-0.15, 1.24, -0.7), (0.3, 0.7, -1.9), 0.05, "#8a6a40")
            m.slab(0.5, 0.05, 0.6, x=0.38, y=0.62, z=-2.1, pitch=-14, color="#8a8e92")
        m.part("dome", -2.4, 0.1 + 1.55 * 1.5, 3.66, r=0.3, rx=0.24, ry=0.16, rz=0.26, color="#c8a020")
    m.move("stoker", at=(-2.4, 0.1, 3.4), axis="y", turn=[(0, 0), (1.2, 0), (2.0, 48), (2.4, 48), (3.4, 0)])
    m.board(("PRESSURE: NORMAL", "IT IS ALWAYS LIKE THIS"), 3.6, 1.5, 0.9, 0.42, lean=40, legs=1, back=Y)
    for x in (-9.2, 9.2):
        m.lamppost(x, 1.6, 5.0)


centre("ref_kessel", "refinery", "arena_boiler", "21 17", 9)


@model(V, "the spa, 22 x 16 m: a crocodile in a tub of mud, cucumber on its eyes, a brush that scrubs, mud that spouts", "lamp=1")
def arena_mudbath(m):
    W, MUD, G = "#e8e0d0", "#4a3622", "#c8a040"
    r = random.Random(8)
    m.floor(21, 15, z=8.2, color="#7a6040", corner=1.2)
    for k in range(30):
        m.slab(0.66, 0.05, 14.6, x=-10.0 + k * 0.69, y=0.1, z=8.2, color=tint("#8a6c48", r.uniform(0.86, 1.1)))
    Z = 9.0
    # the tub
    egg = [(math.cos(a * math.pi / 12) * 5.6, math.sin(a * math.pi / 12) * 2.7) for a in range(24)]
    m.part("loft", 0, 0.8, Z, pts=egg, prof=[(-1.3, 0), (-0.4, 0.5), (0.0, 2.2), (0.3, 2.35), (0.3, 2.6), (-0.1, 2.6), (-0.3, 1.9)], crease=60, color=W, mat="paint")
    m.part("loft", 0, 2.8, Z, pts=egg, prof=[(-0.3, 0), (-0.3, 0.1)], color=MUD, mat="water")
    for x in (-3.4, 3.4):   # feet of gold
        for z in (-1.4, 1.4):
            m.tube([(x, 1.4, Z + z), (x * 1.14, 0.7, Z + z * 1.3), (x * 1.06, 0.14, Z + z * 1.45)], 0.24, G, n=3, seg=8, mat="metal")
            m.ball(0.34, x * 1.06, 0.36, Z + z * 1.5, color=G, seg=10, mat="metal")
    m.tube([(-5.6, 2.4, Z), (-6.6, 2.6, Z), (-6.7, 5.4, Z), (-5.9, 5.9, Z), (-4.9, 5.6, Z)], 0.17, G, n=4, seg=9, mat="metal")
    m.turned([(0.1, 0.4), (0.6, 0.1), (0.6, 0), (0, 0)], -4.7, 5.1, Z, color=G, seg=16, mat="metal")
    m.vent("spray", -4.7, 5.0, Z, dir=(0, -3.0, 0), r=0.2, rate=26, wide=0.35, color="#6a4e30")
    # the guest, on her back, her tail over the rim
    with m.group("croc"):
        m.part("shell", 0.3, 2.45, Z, rot=-90, pitch=6, of="gator_body", sx=2.1, sy=2.0, sz=1.9)
        for z in (-0.42, 0.42):
            m.disc(0.42, 0.1, x=-2.1, y=3.68, z=Z + z, roll=8, color="#8ac84a", seg=14)
            m.disc(0.32, 0.11, x=-2.1, y=3.69, z=Z + z, roll=8, color="#d8f0a8", seg=14)
        m.part("dome", -1.5, 3.5, Z, r=1, rx=0.75, ry=0.95, rz=0.8, seg=14, color="#e86a9a")   # a shower cap
        m.part("ring", -1.5, 3.55, Z, r=0.8, thick=0.12, seg=18, color="#f8b0cc")
    m.move("croc", at=(0, 2.8, Z), axis="x", swing=4, period=3.2)
    # the brush, held by one who is paid too little
    m.stairs(2.2, 5, 0.42, 0.42, x=2.0, z=3.4, color="#8a6c48")
    m.slab(2.4, 0.16, 1.4, x=2.0, y=2.1, z=6.0, color="#8a6c48")
    m.skeleton(2.0, 2.18, 5.9, 1.4, rot=180, arms=(((-0.4, 1.2, -0.3), (-0.2, 1.16, -0.62)), False), look=(0, -14, 0))
    m.tophat(2.0, 2.18 + 1.84 * 1.4, 5.94, 1.45, "#f0ece0", "#c83a6a")
    with m.group("brush"):
        m.limb((1.72, 4.1, 5.9), (1.4, 3.7, 6.3), (1.5, 4.0, 6.9), 1.4)
        m.bar((1.5, 4.0, 6.7), (1.0, 3.9, 8.6), 0.06, "#c89a5a")
        m.slab(1.0, 0.16, 0.5, x=0.95, y=3.9, z=8.8, color="#c89a5a")
        m.slab(0.94, 0.2, 0.44, x=0.95, y=3.72, z=8.8, color="#f0ece0")
    m.move("brush", dir=(1, 0, 0), nod=0.5, period=0.9)
    # pools of mud that spout; one who came for the mask and stayed
    for i, (x, z, rr) in enumerate(((-7.6, 3.4, 1.9), (7.8, 3.8, 1.6), (8.2, 12.4, 1.7), (-7.8, 13.0, 1.5))):
        m.part("loft", x, 0.08, z, pts=[(math.cos(k * 0.45) * rr * r.uniform(0.9, 1.08), math.sin(k * 0.45) * rr * 0.8 * r.uniform(0.9, 1.08)) for k in range(14)], prof=[(0.2, 0), (0, 0.24), (-0.2, 0.24), (-0.25, 0.16)], color="#8a7050")
        m.part("disc", x, 0.22, z, r=rr * 0.82, h=0.06, seg=18, color=MUD, mat="water")
        m.vent("spray", x, 0.4, z, dir=(0, 4.6 - 0.5 * i, 0), r=0.32, rate=30, color="#5a4228", when=(i * 1.3, i * 1.3 + 0.8, 5.6))
        m.vent("bubble", x, 0.35, z, r=0.36, rate=6, color="#7a5c3a")
    m.skeleton(-7.6, -0.7, 3.4, 1.4, rot=200, arms=(((-0.44, 1.0, 0), (-0.62, 0.9, -0.3)), ((0.44, 1.0, 0), (0.62, 0.9, -0.3))), legs=(False, False), color="#8a7050")
    m.disc(0.09, 0.05, x=-7.66, y=1.68, z=3.12, pitch=60, color="#8ac84a", seg=9)
    # towels, a sign, lanterns
    m.bar((5.4, 0.1, 13.6), (5.4, 2.2, 13.6), 0.07, "#5a4630")
    m.bar((-5.4, 0.1, 13.6), (-5.4, 2.2, 13.6), 0.07, "#5a4630")
    m.bar((-5.4, 2.1, 13.6), (5.4, 2.1, 13.6), 0.05, "#5a4630")
    for k in range(5):
        m.part("band", pts=[(-4.0 + k * 2, 1.0, 13.45), (-4.0 + k * 2, 2.16, 13.55), (-4.0 + k * 2, 2.16, 13.65), (-4.0 + k * 2, 0.8, 13.8)], w=1.2, side="1,0,0", n=3, color=("#e86a9a", "#f0ece0", "#60a8a0", "#f0c060", "#f0ece0")[k])
    m.board(("SWAMP SPA", "TEN YEARS YOUNGER OR DEAD"), -2.6, 1.6, 1.2, 0.5, lean=40, legs=1, back="#e86a9a", color="#fff4e8")
    for x in (-10.0, 10.0):
        m.lamppost(x, 1.6, 4.6, light="#ffe0a0")


centre("swp_schlamm", "swamp", "arena_mudbath", "22 16", 6, scale=1.15)
