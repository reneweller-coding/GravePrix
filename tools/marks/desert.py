"""The desert's landmarks: a giant doughnut over its diner, the dinosaur dig, the aeroplane graveyard, the crater; and
nodding donkeys."""
from common import *
from refinery import donkey

V = "desert"
SAND, RED = "#d8b47a", "#b86a3a"


def cactus(m, x, z, h=3.0, seed=1):
    c = ("#4a7a3a", "#3f6e36")[seed % 2]
    m.turned([(0.24, 0), (0.3, h * 0.4), (0.28, h * 0.9), (0.14, h), (0, h * 1.02)], x, 0, z, color=c, seg=10, ribs=10, rib=0.1)
    for s, q in ((-1, 0.35), (1, 0.5)):
        m.tube([(x, h * q, z), (x + 0.75 * s, h * q + 0.05, z), (x + 0.8 * s, h * (q + 0.34), z)], 0.18, c, n=3, seg=7)


@model(V, "a diner under a doughnut nine metres across, 25 x 17 m: pink icing, sprinkles, one bite gone; stools, cars, neon", "lamp=1")
def mark_donut(m):
    Z = 10.2
    m.floor(25, 16, z=8.6, color="#8a8078", h=0.06, corner=1.2)
    for k in range(6):
        m.slab(0.12, 0.02, 3.4, x=-11 + 2.8 * k, y=0.08, z=3.0, color="#f0ece0")
    # the diner: a chrome box with red stripes, windows all round
    m.block(15.0, 3.6, 7.0, x=0, y=0.1, z=Z, corner=1.2, edge=0.3, color="#c8ccd0", mat="metal")
    for y in (0.7, 3.1):
        m.block(15.1, 0.24, 7.1, x=0, y=y, z=Z, corner=1.25, color="#c8281e")
    for k in range(6):
        if k != 3:
            m.pane(1.9, 1.4, -5.6 + 2.2 * k, 2.0, Z - 3.56, shop=1)
    m.slab(1.4, 2.4, 0.1, x=1.0, y=1.3, z=Z - 3.56, color="#ffdf9a", emit=0.6)
    m.stairs(2.0, 2, 0.2, 0.4, x=1.0, y=0, z=Z - 4.4, color="#8a867c")
    # the doughnut stands on the roof, leaning back
    with m.at(0, 8.3, Z + 0.4, pitch=24):
        n, R, r0 = 40, 3.35, 1.45
        bite = lambda a: 1.0 - 0.75 * max(0.0, 1 - abs(((a - 40 + 180) % 360 - 180)) / 17.0) ** 0.5
        pts = [(R * math.cos(math.radians(360 * k / n)), R * math.sin(math.radians(360 * k / n)), 0) for k in range(n)]
        a0, a1 = 60, 380   # the bite: a gap in the ring, its ends pale
        dough = [(R * math.cos(math.radians(a)), R * math.sin(math.radians(a)), 0) for a in range(a0, a1 + 1, 8)]
        m.tube(dough, r0, "#d89a50", n=1, seg=18, round=0)
        ice = [(R * math.cos(math.radians(a)), R * math.sin(math.radians(a)), -0.42) for a in range(a0, a1 + 1, 8)]
        m.tube(ice, r0 * 0.93, "#f07ab0", n=1, seg=18, round=0, mat="paint")
        for a in (a0, a1):
            x, y = R * math.cos(math.radians(a)), R * math.sin(math.radians(a))
            for q in range(5):
                b = q * 1.256
                m.ball(0.72, x + 0.62 * math.cos(b) * math.cos(math.radians(a)), y + 0.62 * math.cos(b) * math.sin(math.radians(a)), 0.62 * math.sin(b), color="#f0d090", seg=8)
        rr = random.Random(3)
        for k in range(70):   # sprinkles
            a = math.radians(rr.uniform(a0 + 6, a1 - 6))
            b = rr.uniform(-1.05, 1.05)
            q = R + r0 * 0.95 * math.sin(b)
            z = -0.42 - r0 * 0.95 * math.cos(b)
            with m.at(q * math.cos(a), q * math.sin(a), z, roll=rr.uniform(0, 180)):
                m.slab(0.42, 0.12, 0.12, color=rr.choice(("#ffe040", "#40c8e0", "#f4f0e8", "#60d060", "#e83030")))
    for s in (-1, 1):
        m.bar((2.4 * s, 3.7, Z + 1.4), (2.0 * s, 6.2, Z + 0.4), 0.16, "#8c9094")
        m.bar((2.4 * s, 3.7, Z + 3.0), (2.0 * s, 7.0, Z + 0.8), 0.12, "#8c9094")
    m.board("LAST BITE", 0, 4.4, Z - 3.2, 0.95, lean=24, back="#2a1a3a", color="#ff8ad0", emit=0.9)
    m.bulbs([(-3.7, 5.35, Z - 2.75), (3.7, 5.35, Z - 2.75)], 0.6)
    # a coffee cup that steams, parasols, a pole with prices
    with m.at(-9.4, 0, 5.4):
        m.turned([(0.0, 0.1), (0.8, 0.1), (1.0, 1.7), (1.1, 1.75), (0.95, 1.75), (0.9, 1.45), (0, 1.45)], color="#f4f0e4", seg=20, mat="paint")
        m.disc(0.88, 0.04, y=1.46, color="#3a2214", seg=18)
        m.tube([(0.95, 1.4, 0), (1.6, 1.3, 0), (1.5, 0.7, 0), (0.88, 0.6, 0)], 0.12, "#f4f0e4", n=4, seg=7)
        m.disc(1.7, 0.1, y=0.06, color="#f4f0e4", seg=22)
        m.vent("steam", 0, 1.6, 0, rate=3, r=0.6, alpha=0.5)
    for x, c in ((6.4, "#f07ab0"), (10.0, "#40b8c8")):
        m.disc(0.8, 0.08, x=x, y=0.8, z=4.8, color="#e8e4d8", seg=14)
        m.bar((x, 0, 4.8), (x, 2.7, 4.8), 0.05, "#c8ccd0", seg=5)
        m.part("canvas", x, 2.3, 4.8, r=1.7, r2=0.1, h=0.6, gores=8, sag=0.05, hem=0.12, color=c, col2="#f4f0e4")
        for a, b, q in ring(4, 1.25, 45):
            m.turned([(0.2, 0), (0.05, 0.05), (0.05, 0.42), (0.24, 0.45), (0.24, 0.52), (0, 0.52)], x + a, 0.05, 4.8 + b, color="#c8281e", seg=10)
    m.part("shell", -4.6, 0.07, 3.2, of="shell_wagon", color="#4ab0b8", col2="#f0ece0", rot=4, seed=2)
    m.part("shell", 3.8, 0.07, 3.0, of="shell_flat", color="#d8a030", rot=-3, seed=6)
    cactus(m, 11.6, 13.0, 3.4, 1)
    cactus(m, -11.6, 14.0, 2.6, 2)


scene(V, "mark_des_donut", "mark 1", "box 26 17", "near 2", "tall 13", "put mark_donut x=0 z=0", "put fig_worker x=2.4 z=4.6 rot=30", track="des_checkout")


@model(V, "a dig, 28 x 17 m: a dinosaur's bones in the open pit, strings and pegs, tents, a skull with a hard hat", "lamp=1")
def mark_dinosaur(m):
    B = "#e4dcc4"
    m.part("loft", 0, 0, 8.6, pts=[(-13.4, -6.4), (-9, -8), (9, -8), (13.4, -6), (13.6, 5.6), (9, 7.8), (-9, 7.8), (-13.6, 5.4)], prof=[(0.2, 0), (0, 0.5), (-0.8, 0.7), (-1.5, 0.62), (-2.6, 0.12)], color="#b88a54", corner=2.0)
    m.part("loft", 0, 0.1, 8.6, pts=[(-11, -5.0), (-7.4, -6), (7.4, -6), (11, -4.6), (11, 4.4), (7.4, 5.8), (-7.4, 5.8), (-11, 4.2)], prof=[(0, 0), (0, 0.05)], color="#94683e", corner=1.6)
    # its spine from skull to tail, ribs, legs folded under it
    spine = [(-6.2, 1.4, 8.0), (-4.4, 1.7, 7.4), (-2.4, 1.9, 7.6), (0.0, 2.0, 8.3), (2.4, 1.6, 9.0), (4.8, 1.0, 9.6), (7.2, 0.6, 9.4), (9.4, 0.4, 8.0)]
    m.tube(spine, 0.2, B, n=4, seg=6, r2=0.06)
    for k in range(26):
        t = k / 25 * (len(spine) - 1)
        i = min(int(t), len(spine) - 2)
        f = t - i
        p = [spine[i][q] + (spine[i + 1][q] - spine[i][q]) * f for q in range(3)]
        m.part("sphere", p[0], p[1] + 0.08, p[2], r=0.34 * (1 - 0.68 * k / 25), seg=6, color=B)
    for k in range(9):
        t = 1.0 + k * 0.28
        i = int(t)
        f = t - i
        p = [spine[i][q] + (spine[i + 1][q] - spine[i][q]) * f for q in range(3)]
        w = 1.75 * math.sin(math.pi * (k + 1.6) / 11.5)
        for s in (-1, 1):
            m.tube([(p[0], p[1], p[2]), (p[0] + 0.1, p[1] - 0.1, p[2] + w * s * 0.8), (p[0] + 0.2, p[1] - 0.9, p[2] + w * s), (p[0] + 0.1, 0.25, p[2] + w * s * 0.8)], 0.1, B, n=3, seg=5, r2=0.05)
    for s in (-1, 1):
        m.tube([(1.6, 1.6, 8.8 + 0.4 * s), (2.6, 1.2, 8.8 + 2.4 * s), (0.4, 0.4, 8.8 + 2.9 * s), (1.6, 0.3, 8.8 + 3.6 * s)], 0.2, B, n=2, seg=6)
        for q in (-0.35, 0, 0.35):
            m.bar((1.6, 0.3, 8.8 + 3.6 * s), (1.0 + q, 0.2, 8.8 + 4.3 * s), 0.09, B, seg=4)
        m.tube([(-3.2, 1.6, 7.6 + 0.6 * s), (-3.6, 0.9, 7.6 + 1.3 * s), (-4.4, 0.7, 7.6 + 1.2 * s)], 0.1, B, n=2, seg=5)
    with m.at(-7.8, 1.2, 7.9, rot=78, pitch=12):   # the skull
        m.part("loft", 0, 0.3, 0, pts=[(-0.5, -1.6), (0.5, -1.6), (0.75, 0.2), (0.6, 1.1), (-0.6, 1.1), (-0.75, 0.2)], prof=[(-0.08, 0), (0, 0.1), (-0.05, 0.5), (-0.28, 0.85)], color=B)
        m.part("loft", 0, -0.55, 0.1, pts=[(-0.42, -1.5), (0.42, -1.5), (0.62, 0.9), (-0.62, 0.9)], prof=[(-0.05, 0), (0, 0.1), (-0.04, 0.32)], pitch=-14, color=tint(B, 0.93))
        for s in (-1, 1):
            m.ball(0.26, 0.62 * s, 0.78, 0.1, color="#241a10", seg=8)
            for k in range(7):
                m.part("cone", 0.46 * s + 0.03 * k * s, 0.32, -1.5 + 0.3 * k, r=0.08, len=0.34, pitch=-90, seg=4, color="#f4eed8")
        m.turned([(0.62, 0), (0.6, 0.05), (0.48, 0.1), (0.42, 0.34), (0, 0.46)], 0, 1.14, 0.35, color="#f0c020", seg=14, mat="paint")
    # the grid of strings, a ladder, buckets, sieves, tents
    for k in range(6):
        x = -10 + 4 * k
        m.bar((x, 0.75, 3.0), (x, 0.75, 14.2), 0.02, "#f0ece0", seg=3)
        for z in (3.0, 14.2):
            m.bar((x, 0.1, z), (x, 1.0, z), 0.05, "#c83a24", seg=4)
    for z in (5.8, 8.6, 11.4):
        m.bar((-11.4, 0.75, z), (11.4, 0.75, z), 0.02, "#f0ece0", seg=3)
    for x, z, c in ((-10.6, 1.4, "#e8e0c8"), (10.4, 15.0, "#d8ccA8".lower())):
        m.gable(3.2, 2.6, 0.7, 2.4, x=x, z=z + 0.4, wall=c, roof=c, over=0.15)
    for k in range(5):
        m.turned([(0.2, 0), (0.28, 0.45), (0.25, 0.45), (0.18, 0.05)], 4.0 + 0.9 * k, 0.1, 3.4 + 0.3 * (k % 2), color=("#c83a24", "#3a6a9a")[k % 2], seg=9)
    m.slab(3.0, 0.1, 1.5, x=6.4, y=0.9, z=1.5, color="#9a7a4c")
    for s in (-1.3, 1.3):
        for q in (-0.6, 0.6):
            m.bar((6.4 + s, 0, 1.5 + q), (6.4 + s, 0.9, 1.5 + q), 0.05, "#7a5c38", seg=4)
    for k in range(4):
        m.part("shell", 5.4 + 0.7 * k, 0.95, 1.5, of="skull_bone", keep=0.4, rot=20 * k, sx=1.3, sy=1.3, sz=1.3)
    m.board("OLDER THAN YOUR CAR", -2.0, 1.5, 1.2, 0.6, lean=40, legs=1, back="#6a4a2a", color="#f4ecd0")


scene(V, "mark_des_dinosaur", "mark 1", "box 29 18", "near 2", "tall 4", "put mark_dinosaur x=0 z=0", "put fig_worker x=-1 z=5 rot=150", "put fig_worker x=5 z=12 rot=-60", "put fig_tramp x=9 z=2.6 rot=70", track="des_bonedry")


def jet(m, x, z, rot, body="#c8ccd0", trim="#2a5a8a", s=1.0, engines=2, tail=True, wings=(1, 1), y=1.6, roll=0.0, pitch=0.0, nose=True):
    """An old airliner some 15 m long, missing what it misses."""
    with m.at(x, 0, z, rot=rot):
        with m.at(0, y * s, 0, pitch=pitch, roll=roll):
            p = [(0.0, -7.4), (0.45, -7.1), (0.85, -6.2), (1.0, -5.0), (1.0, 3.4), (0.7, 5.8), (0.25, 7.6), (0, 7.7)] if nose else [(0, -4.6), (0.98, -4.6), (1.0, -4.4), (1.0, 3.4), (0.7, 5.8), (0.25, 7.6), (0, 7.7)]
            m.turned([(a * s, b * s) for a, b in p], color=body, seg=16, pitch=90, mat="metal")
            for q in (-1, 1):
                m.slab(0.03, 0.16 * s, 8.6 * s, x=1.0 * s * q, y=0.12 * s, z=-0.8 * s, color=trim)
                for k in range(8):
                    m.slab(0.03, 0.2 * s, 0.18 * s, x=0.985 * s * q, y=0.36 * s, z=(-4.0 + 0.95 * k) * s, color="#1a2228", mat="glass")
                if wings[0 if q < 0 else 1]:
                    m.part("plate", 3.6 * s * q, -0.35 * s, 0.4 * s, pts=[(a * s * q, b * s) for a, b in ((-2.8, -1.7), (3.4, 1.0), (3.4, 1.8), (-2.8, 1.6))][::q], thick=0.2 * s, color=tint(body, 0.94), mat="metal")
                    if engines:
                        m.turned([(0.34 * s, -0.9 * s), (0.4 * s, -0.7 * s), (0.36 * s, 0.6 * s), (0.2 * s, 1.0 * s), (0, 1.0 * s)], 2.6 * s * q, -0.75 * s, -0.5 * s, color="#8c9094", seg=12, pitch=90, mat="metal")
            if nose:
                m.slab(1.1 * s, 0.34 * s, 0.7 * s, y=0.62 * s, z=-6.0 * s, pitch=-22, color="#1a2228", mat="glass")
            if tail:
                m.part("fin", 0, 0.7 * s, 5.9 * s, h=2.7 * s, root=2.2 * s, tip=1.1 * s, sweep=1.4 * s, thick=0.16 * s, color=trim)
                for q in (-1, 1):
                    m.part("plate", 1.5 * s * q, 0.35 * s, 6.5 * s, pts=[(a * s * q, b * s) for a, b in ((-1.2, -0.7), (1.3, 0.3), (1.3, 0.8), (-1.2, 0.7))][::q], thick=0.12 * s, color=tint(body, 0.94))


@model(V, "the aeroplane graveyard, 33 x 19 m: five old liners in the sand, one in two halves, vultures circling over them", "lamp=1")
def mark_planes(m):
    jet(m, -10.4, 11.6, 24, "#d0d2d0", "#c83a2a")
    jet(m, 0.6, 12.4, -12, "#c4b89c", "#2a6a5a", wings=(1, 0), roll=9, y=1.3)
    jet(m, 11.4, 11.2, 30, "#b8bcc0", "#e0a020", tail=False, engines=0)
    jet(m, -4.6, 4.0, 96, "#d8d4c4", "#3a4a8a", s=0.72, wings=(1, 1), pitch=6, y=1.2)
    jet(m, 7.4, 4.4, 74, "#c8c0b0", "#7a2a5a", s=0.72, nose=False, wings=(0, 1), y=1.0, roll=-8)
    with m.at(2.4, 0.5, 3.0, rot=30, roll=60):   # a nose by itself, an engine, tyres
        m.turned([(0, -2.2), (0.4, -1.9), (0.72, -1.0), (0.76, 0.6), (0, 0.6)], color="#c8c0b0", seg=14, pitch=90, mat="metal")
    m.turned([(0.7, -1.1), (0.8, -0.8), (0.72, 0.7), (0.4, 1.3), (0, 1.3)], 12.6, 0.7, 3.4, color="#7a7e80", seg=14, pitch=90, rot=40, mat="metal")
    for x, z in ((-13.4, 4.0), (-12.6, 3.4), (-13.0, 3.6)):
        m.part("tyre", x, 0.2 if z < 3.9 else 0.5, z, r=0.62, w=0.4, seg=16, wear=0.3, color="#1c1c1e")
    # sand has drifted against them
    for x, z, rx, rz in ((-12, 14, 3.4, 1.6), (2, 15.6, 3.8, 1.4), (13, 14.4, 2.6, 1.4), (-6, 5.6, 2.8, 1.0), (8.4, 6.0, 2.4, 1.0)):
        m.part("rock", x, -0.2, z, rx=rx, ry=0.9, rz=rz, rough=0.06, cuts=0, split=3, seed=int(x + 20), color=SAND, col2="#c8a468")
    # the vultures
    m.move("wheel", at=(0, 9.0, 8.0), axis="y", speed=24)
    m.move("wheel2", at=(4, 11.0, 9.0), axis="y", speed=-19)
    for g, cx, cy, cz, n, rr in (("wheel", 0, 9.0, 8.0, 3, 6.0), ("wheel2", 4, 11.0, 9.0, 2, 4.4)):
        with m.group(g):
            for x, z, a in ring(n, rr, 20):
                d = 1 if g == "wheel" else -1
                with m.at(cx + x, cy, cz + z, rot=a if d < 0 else a + 180, roll=14 * d):
                    m.part("loft", pts=[(0, -0.62), (0.13, -0.3), (0.12, 0.3), (0.26, 0.72), (-0.26, 0.72), (-0.12, 0.3), (-0.13, -0.3)], prof=[(-0.04, -0.08), (0, 0), (-0.04, 0.1)], color="#2a221c")
                    m.ball(0.1, 0, 0.0, -0.66, color="#c86a5a", seg=6)
                    for s in (-1, 1):
                        m.part("loft", 0, 0, 0, roll=-9 * s, pts=[(0.1 * s, -0.24), (1.0 * s, -0.36), (1.75 * s, 0.05), (1.6 * s, 0.3), (0.9 * s, 0.24), (0.1 * s, 0.3)][::s], prof=[(0, 0), (0, 0.04)], color="#342a22")
    m.board("PARTS ONLY", -9.0, 1.5, 1.2, 0.7, lean=40, legs=1, back="#d8ccb0", color="#8a2a1c")
    cactus(m, 15.4, 8.0, 3.0, 1)
    cactus(m, -15.6, 8.4, 3.6, 2)


scene(V, "mark_des_planes", "mark 1", "box 34 20", "near 2", "tall 5", "put mark_planes x=0 z=0", "put vulture_post x=5 z=8", track="des_vulture")


@model(V, "a crater 24 x 18 m with the thing that made it, still smoking; a fence, a till, tourists' signs", "lamp=1")
def mark_crater(m):
    Z = 9.6
    o = [(math.cos(2 * math.pi * k / 26) * 10.8, math.sin(2 * math.pi * k / 26) * 7.6) for k in range(26)]
    m.part("loft", 0, 0, Z, pts=o, prof=[(0.6, 0), (0, 0.5), (-0.7, 1.35), (-1.3, 1.5), (-2.0, 1.2), (-3.4, 0.5), (-5.0, 0.16)], color="#a8683c", corner=0.8)
    m.part("loft", 0, 0.1, Z, pts=[(a * 0.52, b * 0.36) for a, b in o], prof=[(0, 0), (0, 0.09)], color="#4a2e20")
    r = random.Random(9)
    for k in range(18):
        a = r.uniform(0, 6.28)
        q = r.uniform(0.95, 1.12)
        m.part("rock", math.cos(a) * 10.4 * q, 0.2, Z + math.sin(a) * 7.2 * q, rx=r.uniform(0.3, 0.9), ry=r.uniform(0.3, 0.7), rz=r.uniform(0.3, 0.8), rough=0.3, cuts=4, split=1, seed=k, color="#8a5230")
    m.part("rock", 0.4, 0.0, Z + 0.3, rx=2.1, ry=2.3, rz=1.8, rough=0.36, cuts=7, split=3, seed=12, color="#2a2422", col2="#3a302c")
    for k in range(9):   # veins that glow
        a = k * 0.7
        m.tube([(0.4 + 1.9 * math.cos(a), 0.5, Z + 0.3 + 1.6 * math.sin(a)), (0.4 + 1.75 * math.cos(a + 0.2), 1.2, Z + 0.3 + 1.45 * math.sin(a + 0.2)), (0.4 + 1.0 * math.cos(a), 2.05, Z + 0.3 + 0.9 * math.sin(a))], 0.1, "#7aff5a", n=2, seg=4, emit=0.95)
    m.vent("glow", 0.4, 1.6, Z, r=11.0, color="#80ff60")
    m.vent("smoke", 0.4, 2.4, Z, rate=4, r=1.3, wide=1.0, color="#8ab080", alpha=0.55)
    m.vent("wisp", 0.4, 2.2, Z, rate=3, r=0.6, wide=2.6)
    for x, z in ((-3.6, 7.0), (4.4, 12.0), (3.6, 7.2)):   # small green ones look over the edge of the hole
        with m.at(x, 0.35, z, rot=x * 24):
            m.turned([(0.2, 0), (0.16, 0.4), (0.07, 0.62), (0, 0.63)], color="#6ac05a", seg=8)
            m.ball(0.3, 0, 0.9, 0, color="#7ad868", seg=12, ry=0.36)
            for s in (-1, 1):
                m.ball(0.12, 0.13 * s, 0.92, -0.22, color="#0c100c", seg=8, ry=0.16)
    # the fence, the path up, the hut that sells tickets
    m.railing([(-11.2, 0, 1.0), (-3.0, 0, 1.0)], 1.0, "#e8e0d0", every=1.4)
    m.railing([(3.0, 0, 1.0), (11.2, 0, 1.0)], 1.0, "#e8e0d0", every=1.4)
    m.gable(3.0, 2.4, 2.4, 3.6, x=-9.4, z=2.8, wall="#4a8a8a", roof="#c83a2a", over=0.35)
    m.pane(1.5, 0.9, -9.4, 1.6, 1.56)
    m.board(("IT CAME", "FROM ABOVE"), 7.6, 2.2, 2.2, 0.72, lean=36, legs=1, back="#1c2a3a", color="#8aff70", emit=0.6)
    with m.at(0.2, 0, 1.6, rot=-20):   # a telescope for a coin
        m.bar((0, 0, 0), (0, 1.3, 0), 0.07, "#4a5058")
        m.turned([(0.16, -0.6), (0.16, 0.2), (0.1, 0.5), (0, 0.5)], y=1.45, color="#2a6a9a", seg=10, pitch=80)
    m.light(0, 2.6, 4.0, "#80ff70")


scene(V, "mark_des_crater", "mark 1", "box 25 18", "near 2", "tall 4", "put mark_crater x=0 z=0", "put crowd_small x=0 z=0.6 rot=180", track="des_thirst")


@model(V, "two nodding donkeys, 13 x 13 m, out of step with each other")
def move_donkeys(m):
    donkey(m, 3.0, "#8a5a24", "#c83a24", 4.0)
    donkey(m, 9.6, "#2a5a4a", "#e0a020", 4.7)
    m.turned([(1.3, 0), (1.3, 1.9), (0, 2.1)], 5.4, 0, 6.2, color="#b8b0a0", seg=18, ribs=18, rib=0.03)
    m.tube([(-5.25, 0.4, 3.0), (-5.25, 0.4, 6.2), (4.2, 0.4, 6.2)], 0.12, "#7a4a2c", n=1, seg=6)


scene(V, "move_des_donkeys", "extra 1", "box 14 13", "near 2.5", "tall 5", "put move_donkeys x=0 z=0")
