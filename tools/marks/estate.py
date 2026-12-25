"""The estate's landmarks: the golden rider, the observatory over the vault, the chess board of the heirs."""
from common import *

V = "estate"
GOLD, MARBLE, HEDGE = "#d8a838", "#c8c4b8", "#2c4a30"


@model(V, "Mr. Graves in gold on a rearing horse, 17 x 16 m, 13 m high: his hat goes up when you pass, eight gardeners once died of it", "lamp=1")
def mark_rider(m):
    Z = 8.4
    m.round_floor(8.0, z=Z, color="#6a665c", h=0.1)
    m.part("loft", 0, 0.1, Z, pts=[(7.6 * math.cos(k * 0.2244), 7.0 * math.sin(k * 0.2244)) for k in range(28)], prof=[(0, 0), (0, 0.5), (-0.4, 0.55), (-0.4, 0)], color="#8a867a")
    m.part("loft", 0, 0.12, Z, pts=[(7.3 * math.cos(k * 0.2244), 6.7 * math.sin(k * 0.2244)) for k in range(28)], prof=[(0, 0), (0, 0.06)], color="#33402a")
    for k in range(18):   # a bed of roses round it
        a = math.radians(20 * k)
        x, z = 6.4 * math.cos(a), Z + 5.8 * math.sin(a)
        m.ball(0.62, x, 0.5, z, color=HEDGE, seg=7)
        m.ball(0.2, x + 0.1, 1.1, z - 0.2, color=("#c8283a", "#e8e0d8", "#c8283a")[k % 3], seg=5)
    for k, (w, d, h) in enumerate(((7.4, 5.4, 0.5), (6.6, 4.6, 0.5), (5.6, 3.6, 2.6))):
        m.slab(w, h, d, y=(0.35, 0.85, 2.4)[k], z=Z, color=("#5e5b52", "#6a675d", "#76736a")[k])
    m.slab(6.0, 0.3, 4.0, y=3.8, z=Z, color="#5a4a3a")
    m.board(("HUMBLE", "AS EVER"), 0, 2.0, Z - 3.1, 0.8, lean=44, back="#3a2412", color=GOLD, emit=0.45)
    Y = 3.95
    g = dict(mat="metal")
    # the horse rears to the right of the picture (its head at -x is the picture's right from the front)
    with m.at(0.3, Y, Z, rot=0):
        m.tube([(1.5, 2.3, 0), (0.4, 2.7, 0), (-0.9, 3.7, 0), (-1.4, 4.4, 0)], 1.0, GOLD, n=8, seg=14, r2=0.86, **g)
        m.ball(1.08, 1.5, 2.3, 0, color=GOLD, seg=14, **g)
        m.tube([(-1.2, 4.3, 0), (-1.9, 5.5, 0), (-2.5, 6.4, 0)], 0.72, GOLD, n=6, seg=12, r2=0.42, **g)
        m.tube([(-2.35, 6.4, 0), (-3.1, 6.2, 0), (-3.8, 5.6, 0)], 0.46, GOLD, n=5, seg=10, r2=0.27, **g)
        for s in (-1, 1):
            m.part("cone", -2.3, 6.95, 0.24 * s, r=0.14, len=0.5, pitch=90, seg=5, color=GOLD)
            m.ball(0.09, -2.8, 6.4, 0.38 * s, color="#ff4030", seg=6, emit=0.9)
            m.tube([(1.7, 2.2, 0.55 * s), (2.3, 1.2, 0.62 * s), (1.5, 0.5, 0.6 * s), (1.9, 0.05, 0.6 * s)], 0.46, GOLD, n=6, seg=9, r2=0.17, **g)
            m.slab(0.6, 0.26, 0.42, x=1.8, y=0.1, z=0.6 * s, color=GOLD)
            m.tube([(-1.2, 4.0, 0.5 * s), (-2.5 - 0.2 * s, 4.2, 0.55 * s), (-2.9 - 0.2 * s, 3.2, 0.5 * s), (-2.5 - 0.2 * s, 2.7, 0.5 * s)], 0.34, GOLD, n=6, seg=9, r2=0.15, **g)
        m.tube([(2.4, 2.9, 0), (3.4, 2.8, 0), (3.6, 1.6, 0), (3.3, 0.5, 0)], 0.2, GOLD, n=7, seg=8, r2=0.42, **g)
        for k in range(8):   # the mane
            f = k / 7
            m.part("cone", -1.0 - 1.3 * f + 0.3, 5.0 + 1.9 * f - 0.05, 0, r=0.24, len=0.7, rot=-90, pitch=-24, seg=5, color=tint(GOLD, 0.8))
        # the rider: coat, sash, hat in his hand
        m.block(1.5, 0.3, 1.9, x=0.1, y=3.75, z=0, corner=0.2, color="#8a1a22", roll=-24)
        m.turned([(0.1, 0), (0.62, 0.1), (0.5, 0.8), (0.7, 1.7), (0.55, 2.0), (0.2, 2.15), (0, 2.2)], 0.2, 4.0, 0, color=GOLD, seg=14, roll=-6, **g)
        m.ball(0.44, 0.45, 6.55, 0, color=GOLD, seg=12, sy=1.15, **g)
        for s in (-1, 1):
            m.tube([(0.1, 4.2, 0.5 * s), (-0.9, 3.7, 1.05 * s), (-0.6, 2.5, 1.1 * s)], 0.3, GOLD, n=5, seg=8, r2=0.2, **g)
        m.tube([(0.3, 5.8, 0.6), (-0.5, 5.2, 0.9), (-1.4, 5.6, 0.4)], 0.2, GOLD, n=4, seg=7, r2=0.13, **g)
        m.move("salute", at=(0.4, Y + 5.8, Z - 0.6), axis="z", turn=[(0, 0), (3, 0), (3.6, -34), (4.4, -26), (5.2, -34), (6.0, 0), (8, 0)])
        with m.group("salute"):
            m.tube([(0.3, 5.8, -0.6), (1.1, 6.6, -0.9), (1.2, 7.6, -0.8)], 0.2, GOLD, n=4, seg=7, r2=0.13, **g)
            m.tophat(1.25, 7.7, -0.8, s=1.1, color=GOLD, band="#8a1a22")
    for x, z, a in ring(4, 7.0, 45):
        m.turned([(0.5, 0), (0.2, 0.3), (0.16, 1.5), (0.5, 1.8), (0.5, 1.95), (0, 1.9)], x, 0.1, Z + z * 0.92, color="#2a2a2c", seg=10)
        m.vent("fire", x, 1.95, Z + z * 0.92, rate=7, r=0.5, wide=0.2)
        m.light(x * 0.8, 3.0, Z + z * 0.72, "#6e4820")
    m.vent("glow", 0, 6.0, Z - 3.6, r=12.0, color="#6a5836")
    m.board("DO NOT FEED", 5.6, 1.4, 0.8, 0.5, lean=40, legs=1, back="#2c4a30", color="#f0ece0")


scene(V, "mark_est_rider", "mark 1", "box 17 16", "near 2", "tall 13", "put mark_rider x=0 z=0", "put crowd_small x=-3 z=0.4", track="est_finale")


@model(V, "an observatory, 20 x 17 m: its dome turns, the telescope looks at the neighbours, planets go round a lamp in the garden", "lamp=1")
def mark_observatory(m):
    X, Z = 4.2, 10.0
    m.floor(20, 16.4, z=8.6, color="#5c594e", h=0.06, corner=3.0)
    m.turned([(4.8, 0), (4.8, 0.5), (4.3, 0.6), (4.3, 3.6), (4.6, 3.8), (4.6, 4.1), (0, 4.1)], X, 0, Z, color=MARBLE, seg=28)
    for x, z, a in ring(10, 4.36, 18):
        m.turned([(0.3, 0.5), (0.24, 0.8), (0.2, 3.3), (0.34, 3.6)], X + x, 0, Z + z, color="#d8d4c8", seg=8)
    m.slab(1.4, 2.4, 0.2, x=X, y=1.7, z=Z - 4.3, color="#4a2a1a")
    for s in (-1, 1):
        m.slab(0.8, 1.5, 0.1, x=X + 2.0 * s, y=2.3, z=Z - 3.86, rot=-28 * s, color="#ffd890", emit=0.8)
    m.move("dome", at=(X, 4.1, Z), axis="y", turn=[(0, -32), (6, 30), (9, 30), (15, -32), (18, -32)])
    with m.group("dome"):
        n = 12
        for k in range(n):   # a dome with a slot in the south
            if k == 0:
                continue
            a0 = 360 / n * k - 90
            o = []
            for q in range(7):
                t = math.radians(90 * q / 6)
                o.append((4.4 * math.cos(t), 4.0 * math.sin(t)))
            for q in range(6):
                (r0, y0), (r1, y1) = o[q], o[q + 1]
                L, el = math.hypot(r1 - r0, y1 - y0), math.degrees(math.atan2(y1 - y0, r0 - r1))
                w0, w1 = 2 * math.pi * r0 / n * 1.02, 2 * math.pi * max(r1, 0.02) / n * 1.02
                rm, ym, aa = (r0 + r1) / 2, (y0 + y1) / 2, math.radians(a0)
                with m.at(X + rm * math.cos(aa), 4.1 + ym, Z + rm * math.sin(aa), rot=a0 + 90):
                    m.part("loft", 0, 0, 0, pitch=-el, pts=[(-w0 / 2, -L / 2), (w0 / 2, -L / 2), (w1 / 2, L / 2), (-w1 / 2, L / 2)], prof=[(0, 0), (0, 0.1)], color=("#4a8a7a", "#3f7a6c")[k % 2])
        m.vent("glow", X, 5.0, Z - 5.0, r=8.0, color="#ffd8a0")
        # the telescope through the slot
        with m.at(X, 5.6, Z - 0.6, pitch=26):
            m.turned([(0.0, 1.8), (0.4, 1.8), (0.42, -1.2), (0.6, -1.3), (0.6, -4.0), (0.76, -4.1), (0.76, -5.0), (0.62, -5.0), (0.6, -4.4), (0, -4.4)], color="#c8a040", seg=16, pitch=90, mat="metal")
            m.disc(0.58, 0.06, z=-4.7, pitch=90, color="#8ad8ff", seg=16, emit=0.6)
    # the planets: an orrery in the garden, a lamp for a sun
    OX, OZ = -5.4, 7.6
    m.disc(4.0, 0.06, x=OX, y=0.1, z=OZ, color="#1c2440", seg=32)
    r = random.Random(9)
    for k in range(26):
        a, q = r.uniform(0, 6.28), 3.8 * math.sqrt(r.random())
        m.slab(0.1, 0.02, 0.1, x=OX + q * math.cos(a), y=0.15, z=OZ + q * math.sin(a), rot=45, color="#fff4c8", emit=0.8)
    m.turned([(0.6, 0), (0.24, 0.4), (0.16, 2.4), (0, 2.5)], OX, 0, OZ, color="#c8a040", seg=10, mat="metal")
    m.ball(0.75, OX, 3.0, OZ, color="#ffd860", seg=14, emit=0.95)
    m.light(OX, 3.0, OZ)
    for k, (d, s, c, sp) in enumerate(((1.5, 0.24, "#c86a3a", 70), (2.4, 0.38, "#4a8ad0", 42), (3.4, 0.6, "#d8b070", 23))):
        nm = "planet%d" % k
        m.move(nm, at=(OX, 0, OZ), axis="y", speed=sp)
        with m.group(nm):
            y = 1.7 + 0.45 * k
            m.bar((OX, y, OZ), (OX + d, y, OZ), 0.05, "#c8a040", mat="metal")
            m.bar((OX + d, y, OZ), (OX + d, y + 0.5, OZ), 0.04, "#c8a040")
            if k == 2:
                m.part("shell", OX + d, y + 0.2, OZ, of="skull_bone", keep=0.4, sx=4.0, sy=4.0, sz=4.0)
                m.part("ring", OX + d, y + 0.9, OZ, r=1.0, thick=0.07, seg=22, pitch=14, color="#e8d8a0")
            else:
                m.ball(s, OX + d, y + 0.5 + s, OZ, color=c, seg=10)
    for x, z in ((-9.4, 14.0), (-6.6, 14.6), (-3.8, 14.8), (-9.4, 2.0)):
        m.turned([(0.2, 0), (0.8, 0.4), (0.75, 1.6), (0.3, 3.2), (0, 3.8)], x, 0, z, color=HEDGE, seg=9)
    m.board("I SEE YOU", -4.4, 1.3, 1.2, 0.62, lean=40, legs=1, back="#1c2440", color="#fff4c8", emit=0.4)
    m.lamppost(8.6, 2.0, 4.0)
    m.light(X, 2.8, Z - 6.2)


scene(V, "mark_est_observatory", "mark 1", "box 21 17", "near 2", "tall 9", "put mark_observatory x=0 z=0", "put fig_undertaker x=2.6 z=3.4 rot=170", track="est_vault")


@model(V, "a chess board of 14 m: the pieces are heirs, reapers and hearses; a knight takes a lawyer again and again; a hedge about it", "lamp=1")
def mark_chess(m):
    S, Z = 1.75, 8.6
    W, B_ = "#b8b2a0", "#2c2a30"
    m.floor(18.4, 17.0, z=Z, color="#4a4638", h=0.05, corner=1.5)
    m.slab(8 * S + 0.8, 0.2, 8 * S + 0.8, y=0.12, z=Z, color=GOLD)
    for a in range(8):
        for b in range(8):
            m.slab(S, 0.1, S, x=(a - 3.5) * S, y=0.24, z=Z + (b - 3.5) * S, color=("#a09a88", "#4a3438")[(a + b) % 2])
    sq = lambda a, b: ((a - 3.5) * S, Z + (b - 3.5) * S)

    def pawn(x, z, c, y=0.29):   # a mourner with a round head
        m.turned([(0.5, 0), (0.52, 0.14), (0.3, 0.3), (0.2, 1.0), (0.32, 1.1), (0.16, 1.2), (0, 1.2)], x, y, z, color=c, seg=10)
        m.ball(0.3, x, y + 1.42, z, color=c, seg=9)

    def rook(x, z, c):
        m.turned([(0.6, 0), (0.62, 0.2), (0.42, 0.4), (0.36, 1.5), (0.55, 1.7), (0.55, 2.1), (0.4, 2.1), (0.38, 1.85), (0, 1.85)], x, 0.29, z, color=c, seg=12)

    def bishop(x, z, c):
        m.turned([(0.6, 0), (0.62, 0.2), (0.3, 0.4), (0.2, 1.6), (0.4, 1.75), (0.2, 1.85), (0.36, 2.2), (0.1, 2.75), (0, 2.8)], x, 0.29, z, color=c, seg=12)

    def queen(x, z, c):
        m.turned([(0.7, 0), (0.72, 0.2), (0.36, 0.5), (0.24, 2.2), (0.5, 2.4), (0.28, 2.5), (0.5, 3.1), (0.3, 3.0), (0, 3.0)], x, 0.29, z, color=c, seg=14)
        for q, w, t in ring(6, 0.46):
            m.ball(0.1, x + q, 3.44, z + w, color=GOLD, seg=6)

    def king(x, z, c):   # the reaper
        m.part("shell", x, 0.3, z, of="fig_reaper", keep=0.4, color=c, sx=1.6, sy=1.6, sz=1.6, rot=0 if z > Z else 180)

    def knight(x, z, c, y=0.29, rot=0.0):
        with m.at(x, y, z, rot=rot):
            m.turned([(0.6, 0), (0.62, 0.2), (0.4, 0.4), (0.4, 0.6), (0, 0.6)], color=c, seg=12)
            m.tube([(0, 0.5, 0.2), (0, 1.4, 0.3), (0, 2.1, 0), (0, 2.0, -0.6)], 0.4, c, n=6, seg=10, r2=0.24)
            for s in (-1, 1):
                m.part("cone", 0.14 * s, 2.5, 0.05, r=0.1, len=0.36, pitch=80, seg=5, color=c)
                m.ball(0.07, 0.22 * s, 2.2, -0.2, color="#ff4030", seg=5, emit=0.9)

    for (a, b), f, c in (((0, 0), rook, W), ((3, 0), queen, W), ((4, 0), king, W), ((5, 0), bishop, W), ((7, 0), rook, W), ((2, 7), bishop, B_), ((3, 7), king, B_), ((0, 7), rook, B_), ((6, 5), queen, B_), ((6, 0), knight, W)):
        f(*sq(a, b), c)
    for a, b in ((0, 1), (1, 1), (5, 2), (6, 1), (7, 1), (3, 3)):
        pawn(*sq(a, b), W)
    for a, b in ((0, 6), (2, 6), (4, 6), (7, 6), (5, 5)):
        pawn(*sq(a, b), B_)
    # the knight's leap: up, over, down on a pawn, which flies off the board; and back
    (x0, z0), (x1, z1) = sq(1, 5), sq(2, 3)
    T = 10.0
    dx, dz = x1 - x0, z1 - z0
    L = math.hypot(dx, dz)
    m.move("over", dir=(dx / L, 0, dz / L), slide=[(0, 0), (3, 0), (4, L), (8.6, L), (9.4, 0), (T, 0)])
    m.move("up", on="over", dir=(0, 1, 0), slide=[(0, 0), (2.6, 0), (3.2, 3.0), (3.7, 3.0), (4.0, 0), (8.2, 0), (8.8, 2.4), (9.2, 2.4), (9.6, 0), (T, 0)])
    with m.group("up"):
        knight(x0, z0, B_, rot=0)
    m.move("fly", dir=(-0.7, 0.35, -0.6), slide=[(0, 0), (4.0, 0), (5.2, 13.0), (T, 13.0)], show=[(0, 5.1), (9.0, T)])
    m.move("tumble", on="fly", at=(x1, 1.2, z1), axis=(0.93, 0, 0.37), turn=[(0, 0), (4.0, 0), (5.2, 900), (T, 900)])
    with m.group("tumble"):
        pawn(x1, z1, W)
    m.vent("smoke", x1, 0.5, z1, rate=20, r=0.7, wide=1.2, color="#8a8478", alpha=0.6, when="3.95:4.2:10")
    m.vent("spark", x1, 0.6, z1, dir=(0, 3, 0), rate=50, wide=0.6, when="3.95:4.1:10")
    # what has been taken: in a row, some in urns; the clock of the players
    for k in range(6):
        with m.at(8.1, 0.1, Z - 5.6 + 1.7 * k, roll=88 if k % 2 else 0):
            m.turned([(0.5, 0), (0.3, 0.3), (0.2, 1.0), (0.32, 1.1), (0, 1.2)], y=0.5 if k % 2 else 0, color=(W, B_)[k // 3 % 2], seg=9)
    for x, z, a in ((-9.0, 1.0, 0), (9.0, 1.0, 0), (-9.0, 16.4, 0), (9.0, 16.4, 0)):
        m.ball(0.9, x, 0.9, z, color=HEDGE, seg=10)
        m.lamppost(x, z, 4.2)
    for k in range(9):
        m.block(1.9, 1.3, 0.9, x=-7.6 + 1.9 * k, y=0, z=17.0, corner=0.15, color=(HEDGE, "#27432b")[k % 2])
    m.board("YOUR MOVE", -4.6, 1.2, 0.2, 0.6, lean=42, legs=1, back="#4a2a1a", color=GOLD)
    m.light(0, 4.6, Z, "#6a5a40")


scene(V, "mark_est_chess", "mark 1", "box 19 17", "near 2", "tall 4", "put mark_chess x=0 z=0", "put fig_undertaker x=8.4 z=2.4 rot=60", track="est_disinherit")
