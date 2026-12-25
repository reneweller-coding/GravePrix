"""The refinery's landmarks: a derrick on fire, two spherical tanks that watch the race, the cooling towers, the still
house full of lamps; and a nodding donkey."""
from common import *

V = "refinery"
CONC, STEELB, RUST = "#5c5a56", "#7c858c", "#7a4a2c"
SODIUM = "#ffb060"


def pipe(m, pts, r=0.22, color=STEELB, n=1, seg=8, flanges=True):
    m.tube(pts, r, color, n=n, seg=seg, round=0, mat="metal")
    if flanges:
        for a, b in zip(pts, pts[1:]):
            L = math.dist(a, b)
            for k in range(1, int(L / 3.0)):
                q = [a[i] + (b[i] - a[i]) * k * 3.0 / L for i in range(3)]
                d = [(b[i] - a[i]) / L * 0.07 for i in range(3)]
                m.bar([q[i] - d[i] for i in range(3)], [q[i] + d[i] for i in range(3)], r * 1.4, tint(color, 0.8), seg=seg)


def ladder(m, x, z, h, y=0.0, rot=0.0, color="#c8a030"):
    with m.at(x, y, z, rot=rot):
        for s in (-0.22, 0.22):
            m.bar((s, 0, 0), (s, h, 0), 0.03, color, seg=3)
        for k in range(int(h / 0.5)):
            m.bar((-0.22, 0.3 + 0.5 * k, 0), (0.22, 0.3 + 0.5 * k, 0), 0.02, color, seg=3)


def platform(m, x, z, y, r, color="#4a4e52", lamps=6, seg=16):
    m.disc(r, 0.1, x=x, y=y, z=z, color=color, seg=seg)
    for a, b, d in ring(10, r - 0.08):
        m.bar((x + a, y, z + b), (x + a, y + 0.9, z + b), 0.03, "#c8a030", seg=3)
    m.tube([(x + a, y + 0.9, z + b) for a, b, d in ring(14, r - 0.08)] + [(x + r - 0.08, y + 0.9, z)], 0.03, "#c8a030", n=1, seg=3, round=0)
    for a, b, d in ring(lamps, r, 15):
        m.part("sphere", x + a, y - 0.12, z + b, r=0.12, seg=5, color=SODIUM, emit=0.95)


@model(V, "an oil well on fire, 25 x 18 m: a fountain of burning oil through the derrick, a black lake, two monitors hosing it in vain", "lamp=1")
def mark_blowout(m):
    X, Z = 1.0, 10.6
    m.floor(25, 17.4, z=8.9, color="#4a443c", h=0.05, corner=2.0)
    r = random.Random(2)
    pool = [(math.cos(2 * math.pi * k / 16) * 8.6 * r.uniform(0.78, 1), math.sin(2 * math.pi * k / 16) * 5.4 * r.uniform(0.78, 1)) for k in range(16)]
    m.part("loft", X, 0.05, Z - 0.6, pts=pool, prof=[(0.2, 0), (0, 0.05)], color="#08080a", mat="water", corner=1.2)
    H = 13.0
    m.slab(6.6, 1.4, 6.6, x=X, y=0.8, z=Z, color="#3a3630")
    m.slab(7.0, 0.16, 7.0, x=X, y=1.6, z=Z, color="#5a5248")
    m.railing([(X - 3.4, 1.6, Z - 3.4), (X - 3.4, 1.6, Z + 3.4), (X + 3.4, 1.6, Z + 3.4), (X + 3.4, 1.6, Z - 3.4)], 0.9, "#c8a030", every=1.4)
    m.lattice((X, 1.6, Z), (X, H, Z), 2.2, "#8a3a24", n=8, r=0.13, thin=0.07, w2=0.7)
    for y in (5.6, 9.4):
        w = 2.3 - 1.5 * (y - 1.6) / (H - 1.6)
        m.slab(2 * w + 0.9, 0.12, 2 * w + 0.9, x=X, y=y, z=Z, color="#3a2a22")
    m.slab(1.9, 0.5, 1.9, x=X, y=H + 0.2, z=Z, color="#8a3a24")
    ladder(m, X + 1.9, Z - 2.2, 7.0, 1.6)
    pipe(m, [(X, 1.6, Z), (X, 4.0, Z)], 0.4, RUST)
    m.vent("fire", X, 4.4, Z, dir=(0, 9.0, 0), rate=44, r=1.5, wide=0.4)
    m.vent("fire", X, H - 1, Z, dir=(0.4, 6.0, 0), rate=30, r=2.4, wide=0.9)
    m.vent("smoke", X + 0.4, H + 4, Z, dir=(1.6, 3.0, 0.6), rate=9, r=2.8, wide=1.4, color="#1c1a18", alpha=0.8)
    m.vent("glow", X, 6.0, Z - 2, r=22.0, color="#ff9040")
    m.vent("glow", X, 10.0, Z - 3, r=16.0, color="#ff7030")
    m.vent("spark", X, 8.0, Z, dir=(0, 7, 0), rate=14, wide=1.0)
    for a, b in ((-4.6, -3.4), (4.2, -3.6), (6.0, 1.4), (-6.0, 1.0)):
        m.vent("fire", X + a, 0.2, Z + b, rate=9, r=0.8, wide=0.7)
    for s in (-1, 1):   # the monitors: their jets reach the flames and make steam
        x = X + 8.6 * s
        m.block(1.2, 0.7, 1.6, x=x, z=3.4, corner=0.1, color="#c8281e", mat="paint")
        m.bar((x, 0.7, 3.4), (x, 1.3, 3.4), 0.16, "#c8a030")
        m.bar((x, 1.3, 3.4), (x - 1.3 * s, 2.0, 4.6), 0.13, "#c8a030")
        m.vent("spray", x - 1.4 * s, 2.05, 4.7, dir=(-7.4 * s, 5.6, 6.0), rate=30, r=0.42, wide=0.15)
        m.tube([(x, 0.3, 2.6), (x + 1.2 * s, 0.1, 2.0), (x + 0.4 * s, 0.1, 1.2), (x + 2.2 * s, 0.1, 0.8)], 0.11, "#d8cca8", n=4, seg=5)
    m.vent("steam", X, 7.4, Z - 1.8, rate=6, r=1.6, wide=1.5, alpha=0.5)
    for k in range(9):   # drums, two of them over
        a = k * 0.7
        x, z = -9.4 + 0.75 * (k % 3), 13.4 + 0.75 * (k // 3)
        m.turned([(0.3, 0), (0.32, 0.03), (0.3, 0.3), (0.32, 0.45), (0.3, 0.6), (0.32, 0.87), (0.3, 0.9), (0, 0.9)], x, 0.05, z, color=("#a83a24", "#2a4a6a", "#c8a030")[k % 3], seg=12)
    m.board("NO SMOKING", -6.6, 1.6, 1.4, 0.7, lean=40, legs=1, back="#c8281e", color="#f4ecd8")
    for x, z in ((-11.6, 5.0), (12.6, 14.0)):
        m.lamppost(x, z, 4.6, light=SODIUM)


scene(V, "mark_ref_blowout", "mark 1", "box 26 18", "near 2.5", "tall 13", "put mark_blowout x=0 z=0", "put fig_worker x=-7 z=2.4 rot=200", "put fig_worker x=9 z=2 rot=170", track="ref_oelung")


@model(V, "two ball tanks painted as eyes, 26 x 16 m: their pupils follow whoever drives past, a grin of pipes under them", "lamp=1")
def mark_eyes(m):
    m.floor(26, 15.4, z=8, color=CONC, h=0.07, corner=1.0)
    R = 4.3
    for s in (-1, 1):
        X, Y, Z = 5.6 * s, 6.0, 9.4
        for x, z, a in ring(8, R * 0.86, 22):
            m.bar((X + x, 0, Z + z), (X + x, Y - 1.6, Z + z), 0.2, "#d8d4c8", seg=8)
            m.slab(0.8, 0.3, 0.8, x=X + x, y=0.15, z=Z + z, color="#77746e")
        for k in range(8):
            a, b = (math.radians(22 + 45 * q) for q in (k, k + 1))
            m.bar((X + R * 0.86 * math.cos(a), 0.6, Z + R * 0.86 * math.sin(a)), (X + R * 0.86 * math.cos(b), 3.9, Z + R * 0.86 * math.sin(b)), 0.05, "#9aa0a4", seg=3)
        m.move("eye%d" % (s + 1), at=(X, Y, Z), axis="y", turn=[(0, -38), (3, -38), (6, 36), (8, 36), (9, 0), (11, 0), (12, -38)])
        m.move("lid%d" % (s + 1), on="eye%d" % (s + 1), at=(X, Y, Z), axis="x", turn=[(0, 0), (6.6, 0), (6.8, -62), (7.0, 0), (12, 0)])
        with m.group("eye%d" % (s + 1)):
            m.ball(R, X, Y, Z, color="#f2eee0", seg=30, mat="paint")
            with m.at(X, Y, Z, pitch=34):   # looking up a little: at the one who looks down
                for rr, d, c in ((2.1, 3.74, "#2a7a5a"), (1.75, 3.93, "#3aa070"), (1.05, 4.18, "#0a0a0c")):
                    m.turned([(rr, 0), (rr * 0.98, 0.09), (0, 0.2)], 0, 0, -d + 0.02, color=c, seg=26, pitch=-90, mat="paint")
                m.ball(0.34, -0.55, 0.6, -4.28, color="#ffffff", seg=8, emit=0.7)
                r = random.Random(4 + s)
                for k in range(9):
                    a = k * 0.7 + 0.2
                    pts = []
                    for q in (0.62, 0.8, 0.97):
                        aa = a + r.uniform(-0.12, 0.12)
                        pts.append((math.sin(q * 1.35) * math.cos(aa) * R * 1.003, math.sin(q * 1.35) * math.sin(aa) * R * 1.003, -math.cos(q * 1.35) * R * 1.003))
                    m.tube(pts, 0.05, "#c83a30", n=3, seg=4, r2=0.015)
        with m.group("lid%d" % (s + 1)):
            half = [(R * 1.035 * math.cos(math.radians(a)), R * 1.035 * math.sin(math.radians(a))) for a in range(36, 91, 6)]
            m.turned(half, X, Y, Z, color="#8a4a3a", seg=28, pitch=14, mat="paint")
        ladder(m, X + 3.4 * s, Z + 2.6, 5.6)
    # the grin: a fat pipe bowed between them, teeth of valves
    m.tube([(-7.6, 2.4, 2.8), (-5.6, 1.3, 2.4), (0, 0.8, 2.2), (5.6, 1.3, 2.4), (7.6, 2.4, 2.8)], 0.42, "#c83a30", n=8, seg=10, mat="paint")
    for k in range(9):
        x = -6.0 + 1.5 * k
        y = 0.8 + 0.6 * (abs(x) / 5.8) ** 2
        m.slab(0.9, 0.8, 0.2, x=x, y=y + 0.5, z=2.1, roll=-x * 2.4, color="#f2eee0")
    for s in (-1, 1):
        pipe(m, [(7.6 * s, 2.4, 2.8), (9.4 * s, 2.4, 4.4), (9.4 * s, 2.4, 14.6)], 0.3, "#c83a30")
        for z in (6, 10, 14):
            m.slab(0.3, 2.2, 0.4, x=9.4 * s, y=1.1, z=z, color="#5a5c5c")
        m.lamppost(11.6 * s, 1.6, 4.8, light=SODIUM)
        m.light(5.6 * s, 3.4, 3.8, "#fff0d8")
    pipe(m, [(-9.4, 1.2, 14.6), (9.4, 1.2, 14.6)], 0.34, STEELB)
    m.board("WE SEE YOU", 0, 1.0, 0.8, 0.62, lean=44, legs=1, back="#1c2024", color="#ffe08a", emit=0.8)


scene(V, "mark_ref_eyes", "mark 1", "box 27 16", "near 2", "tall 11", "put mark_eyes x=0 z=0", track="ref_rohr")


@model(V, "two cooling towers, 31 x 20 m, 15 m high: they steam without end, red lamps on their rims, a power house at their feet", "lamp=1")
def mark_towers(m):
    m.floor(31, 19, z=10, color=CONC, h=0.06, corner=1.5)
    prof = [(6.0, 1.2), (5.3, 3.2), (4.5, 6.4), (4.0, 9.6), (3.95, 11.6), (4.25, 14.0), (4.4, 15.0)]
    for s, z, c in ((-1, 11.8, "#a8a49a"), (1, 12.6, "#a09c92")):
        X = 8.2 * s
        m.turned(prof + [(4.15, 15.0), (3.95, 14.0), (3.7, 11.6)], X, 0, z, color=c, seg=36, crease=50)
        m.disc(3.75, 0.05, x=X, y=11.4, z=z, color="#5a5c5c", seg=28)
        m.turned([(6.3, 0.05), (6.3, 0.6), (6.0, 0.7), (6.0, 0.4), (0, 0.4)], X, 0, z, color="#2a4a54", seg=32)
        for x, q, a in ring(18, 6.0):
            m.bar((X + x, 0.4, z + q), (X + x * 0.985, 1.3, z + q * 0.985), 0.12, "#8a867c", seg=4)
        for y, rr in ((8.6, 4.13), (9.9, 3.98)):   # the bands painted round them
            m.turned([(rr + 0.05, y - 0.45), (rr + 0.03, y + 0.45)], X, 0, z, color="#a83024", seg=36)
        for x, q, a in ring(8, 4.42):
            m.part("sphere", X + x, 15.1, z + q, r=0.2, seg=6, color="#ff3a20", emit=0.95)
        m.vent("steam", X, 13.2, z, dir=(0.6, 2.4, 0.3), rate=9, r=3.4, wide=2.2, alpha=0.55)
        m.vent("steam", X, 15.4, z, dir=(1.2, 2.0, 0.6), rate=6, r=4.4, wide=2.2, alpha=0.4)
        ladder(m, X - 5.6 * s, z - 2.4, 2.6)
    # a flower on one, a ribbon of mourning on the other
    with m.at(-8.2, 6.0, 7.05, pitch=8):
        for x, y, a in ring(7, 1.0):
            m.part("loft", x, y, 0, pitch=-90, pts=[(0.55 * math.cos(q * 0.7), 0.55 * math.sin(q * 0.7)) for q in range(9)], prof=[(0, 0), (0, 0.06)], color="#e8c040")
        m.part("loft", 0, 0, -0.04, pitch=-90, pts=[(0.6 * math.cos(q * 0.7), 0.6 * math.sin(q * 0.7)) for q in range(9)], prof=[(0, 0), (0, 0.08)], color="#7a3a1c")
    # the hall between them, the turbine under its glass, transformers that hum
    m.slab(8.4, 5.0, 6.0, y=2.5, z=5.8, color="#5a4038")
    m.slab(8.8, 0.3, 6.4, y=5.1, z=5.8, color="#3a3634")
    for k in range(4):
        m.pane(1.4, 3.0, -3.0 + 2.0 * k, 2.4, 2.76)
        m.slab(0.4, 5.0, 0.3, x=-4.0 + 2.0 * k, y=2.5, z=2.7, color="#6a4c42")
    m.move("fan", at=(0, 0, 6.2), axis="y", speed=70)
    m.turned([(2.0, 5.2), (2.0, 5.9), (1.8, 5.9), (1.8, 5.35), (0, 5.35)], z=6.2, color="#77787a", seg=24)
    with m.group("fan"):
        for a in range(5):
            m.slab(0.4, 0.06, 1.6, x=0.95 * math.sin(math.radians(72 * a)), y=5.62, z=6.2 + 0.95 * math.cos(math.radians(72 * a)), rot=72 * a, roll=14, color="#c8ccd0")
        m.disc(0.35, 0.3, y=5.62, z=6.2, color="#c83a20", seg=12)
    m.text("GRAVES POWER", 0, 4.5, 2.46, 0.72, "#ffd890", emit=0.9)
    for x in (-12.6, -10.2, 10.6, 13.0):
        m.block(1.7, 1.6, 1.4, x=x, y=0.1, z=2.6, corner=0.1, color="#6a7068")
        for q in (-0.5, 0, 0.5):
            m.turned([(0.1, 1.6), (0.16, 1.8), (0.08, 1.95), (0.15, 2.1), (0.05, 2.4)], x + q, 0, 2.6, color="#8a4a2a", seg=6)
    m.vent("spark", 10.6, 2.6, 2.6, rate=10, wide=0.6, when="0:0.5:5")
    m.vent("glow", 10.6, 2.6, 2.6, r=6, color="#a0d0ff", when="0:0.4:5")
    pipe(m, [(-4.2, 0.8, 7.2), (-5.4, 0.8, 7.2), (-5.4, 0.8, 9.0)], 0.4)
    pipe(m, [(4.2, 0.8, 7.2), (5.0, 0.8, 7.2), (5.0, 0.8, 9.4)], 0.4)
    for x in (-14.4, 14.4, -5.6, 5.6):
        m.lamppost(x, 1.4, 4.6, light=SODIUM)


scene(V, "mark_ref_towers", "mark 1", "box 32 20", "near 2", "tall 15", "put mark_towers x=0 z=0", track="ref_feuer")


@model(V, "the still house, 28 x 17 m: seven columns with galleries full of lamps, pipes, a wheel that turns, the flare on its mast", "lamp=1")
def mark_columns(m):
    m.floor(28, 16.4, z=8.4, color=CONC, h=0.06, corner=1.0)
    cols = ((-10.6, 10.6, 1.0, 10.5), (-7.4, 11.4, 0.7, 13.0), (-4.2, 10.4, 1.4, 9.0), (0.0, 11.4, 0.9, 14.4), (3.6, 10.2, 1.7, 7.6), (7.6, 11.4, 0.8, 12.0), (10.8, 10.6, 1.15, 9.6))
    for k, (x, z, r, h) in enumerate(cols):
        c = ("#a4acb2", "#8c949a", "#b0a894")[k % 3]
        m.turned([(r * 1.25, 0.1), (r * 1.25, 0.8), (r, 1.4), (r, h - r * 0.7), (r * 0.7, h - r * 0.2), (0, h)], x, 0, z, color=c, seg=18, mat="metal")
        n = max(2, int(h / 3.4))
        for q in range(n):
            platform(m, x, z, 2.8 + q * (h - 3.6) / n, r + 0.75, lamps=5)
        ladder(m, x, z - r - 0.1, h - 2.4)
        m.part("sphere", x, h + 0.2, z, r=0.2, seg=6, color="#ff3a20", emit=0.95)
        m.slab(0.05, 0.05, 0.05, x=x, y=h, z=z, color=c)
        if k:
            a = cols[k - 1]
            y = min(h, a[3]) - 2.2
            pipe(m, [(a[0], y, a[1]), (x, y, z)], 0.2, ("#c8a030", "#a83a24")[k % 2])
    # the rack of pipes in front
    for x in range(-12, 13, 4):
        for z in (4.2, 6.4):
            m.bar((x, 0, z), (x, 4.2, z), 0.12, "#4a4e52", seg=5)
        for y in (2.8, 4.2):
            m.bar((x, y, 4.0), (x, y, 6.6), 0.1, "#4a4e52", seg=5)
        m.part("sphere", x, 4.6, 4.0, r=0.13, seg=5, color=SODIUM, emit=0.95)
    for k in range(4):
        pipe(m, [(-13, 3.05, 4.4 + 0.62 * k), (13, 3.05, 4.4 + 0.62 * k)], 0.2 + 0.05 * (k % 2), ("#7c858c", "#a83a24", "#c8a030", "#4a7a5a")[k])
        if k < 3:
            pipe(m, [(-13, 4.45, 4.5 + 0.8 * k), (13, 4.45, 4.5 + 0.8 * k)], 0.24, ("#c8ccd0", "#5a6a7a", "#8a5a3a")[k])
    # an exchanger of drums, a big valve wheel turned by nobody
    for k in range(3):
        m.turned([(0, 0), (0.45, 0.1), (0.6, 0.4), (0.6, 4.2), (0.45, 4.5), (0, 4.6)], 4.4 + 4.8, 0.8 + 1.3 * (k // 2), 1.5 + 1.4 * (k % 2), color="#8c949a", seg=14, roll=90, mat="metal")
    m.bar((-8.0, 0, 2.4), (-8.0, 2.0, 2.4), 0.3, "#a83a24", seg=10)
    m.move("valve", at=(-8.0, 2.0, 2.0), axis="z", speed=40)
    with m.group("valve"):
        m.part("ring", -8.0, 2.0, 1.7, pitch=90, r=1.0, thick=0.09, seg=20, color="#c8281e")
        for a in range(3):
            m.slab(1.95, 0.1, 0.1, x=-8.0, y=2.0, z=1.7, roll=60 * a, color="#c8281e")
    m.vent("steam", -8.0, 2.4, 2.8, dir=(0.4, 2.2, 0), rate=6, r=0.6)
    # the flare
    m.lattice((13.0, 0, 14.0), (13.0, 13.6, 14.0), 0.6, "#a83a24", n=12, r=0.06, thin=0.03, w2=0.3)
    m.bar((13.0, 0, 14.0), (13.0, 14.6, 14.0), 0.17, "#6a6e70", seg=8)
    m.vent("fire", 13.0, 14.8, 14.0, dir=(1.2, 4.6, 0), rate=22, r=1.3, wide=0.2)
    m.vent("glow", 13.0, 13.6, 13.0, r=16.0, color="#ffa050")
    for x, z in ((-12, 2.0), (-3.0, 2.2), (4.0, 2.2), (-9, 8.2), (0, 8.4), (7, 8.4)):
        m.light(x, 4.0, z, SODIUM)
    m.board("SMELLS LIKE MONEY", -1.0, 1.4, 1.5, 0.6, lean=40, legs=1, back="#c8a030", color="#1c1c1c")


scene(V, "mark_ref_columns", "mark 1", "box 29 17", "near 2", "tall 14", "put mark_columns x=0 z=0", track="ref_fackel")


def donkey(m, Z=4.2, body="#2a5a4a", head="#c83a24", period=4.0):
    """A nodding donkey along x: a beam on a trestle, a crank with its counterweight, the horse's head over the well."""
    m.slab(8.6, 0.3, 2.6, x=0.2, y=0.15, z=Z, color="#77746e")
    for s in (-1, 1):
        for q in (-1, 1):
            m.bar((1.0 * q - 0.4, 0.3, Z + 0.95 * s), (-0.4, 4.0, Z + 0.2 * s), 0.13, body, seg=6)
    m.block(1.9, 1.5, 1.5, x=3.0, y=0.3, z=Z, corner=0.1, color="#5a5e60")
    m.move("beam", at=(-0.4, 4.1, Z), axis="z", swing=15, period=period)
    m.move("crank", at=(3.0, 1.9, Z), axis="z", speed=360.0 / period)
    m.move("rod", dir=(0, 1, 0), nod=0.95, period=period, phase=0.5)
    with m.group("beam"):
        m.slab(7.4, 0.55, 0.42, x=-0.3, y=4.3, z=Z, color=body)
        m.part("loft", -4.3, 4.35, Z - 0.26, pitch=-90, pts=[(0.4, -0.5), (0.4, 0.7), (-0.5, 1.1), (-0.95, 0.5), (-1.05, -0.4), (-0.7, -1.3), (-0.2, -1.3)], prof=[(-0.05, 0), (0, 0.06), (0, 0.46), (-0.05, 0.52)], color=head, mat="paint")
        m.ball(0.13, -4.7, 4.8, Z - 0.32, color="#f4f0e0", seg=7)   # it has an eye
        m.ball(0.13, -4.7, 4.8, Z + 0.32, color="#f4f0e0", seg=7)
        for s in (-1, 1):
            m.bar((3.2, 4.3, Z + 0.55 * s), (3.0, 1.9, Z + 0.62 * s), 0.07, "#c8ccd0", seg=4)
    with m.group("crank"):
        for s in (-1, 1):
            m.part("loft", 3.0, 1.9, Z + 0.9 * s - 0.1, pitch=-90, pts=[(-0.25, 0.5), (0.25, 0.5), (0.9, -0.9), (0.6, -1.5), (-0.6, -1.5), (-0.9, -0.9)], prof=[(0, 0), (0, 0.24)], color=head, mat="paint")
    with m.group("rod"):
        m.bar((-5.25, 1.2, Z), (-5.25, 3.9, Z), 0.05, "#c8ccd0", seg=5)
    m.turned([(0.5, 0), (0.5, 0.3), (0.3, 0.4), (0.3, 1.4), (0.16, 1.6), (0, 1.6)], -5.25, 0, Z, color="#6a6e70", seg=10)


@model(V, "a nodding donkey, 11 x 7 m, with an eye and a taste for oil", "lamp=1")
def move_donkey(m):
    m.floor(12, 7, z=3.9, color="#4a4640", h=0.04, corner=1.5)
    donkey(m)
    m.railing([(-6.4, 0, 1.2), (5.4, 0, 1.2)], 1.0, "#c8a030", every=1.6)
    pipe(m, [(-5.25, 0.5, 4.2), (-5.25, 0.5, 7.0), (5.6, 0.5, 7.0)], 0.16)
    m.lamppost(5.6, 1.4, 4.4, light=SODIUM)


scene(V, "move_ref_donkey", "extra 1", "box 13 8", "near 2", "tall 5", "put move_donkey x=0 z=0")
