"""The fairground's landmarks: a roller coaster with its train, the giant octopus, the ghost ship that swings, the chair
carousel; and the fair's own cornfield, mown by the Reaper."""
from common import *

V = "fairground"


def smooth(vals, n):
    """@return n values round a closed table of (share of the round, value), eased"""
    out = []
    for k in range(n):
        u = k / n
        for (a, p), (b, q) in zip(vals, vals[1:] + [(vals[0][0] + 1, vals[0][1])]):
            if a <= u < b:
                t = (u - a) / (b - a)
                out.append(p + (q - p) * t * t * (3 - 2 * t))
                break
    return out


@model(V, "a roller coaster 36 x 22 m, a figure of eight: a lift hill, a plunge, a train of five cars that never stops", "lamp=1")
def mark_coaster(m):
    n = 72
    hs = smooth([(0.0, 11.5), (0.06, 11.8), (0.2, 1.6), (0.3, 7.2), (0.42, 1.8), (0.52, 4.6), (0.62, 1.5), (0.68, 1.5), (0.94, 11.2)], n)
    pts = [(15.5 * math.sin(2 * math.pi * k / n), hs[k], 11 + 7.6 * math.sin(4 * math.pi * k / n)) for k in range(n)]
    side = []
    for k in range(n):
        a, b = pts[k - 1], pts[(k + 1) % n]
        dx, dz = b[0] - a[0], b[2] - a[2]
        q = math.hypot(dx, dz)
        side.append((-dz / q, dx / q))
    RED, CREAM = "#c8281e", "#f0e4c8"
    loop = pts + [pts[0]]
    sides = side + [side[0]]
    for s in (-1, 1):
        m.tube([(p[0] + q[0] * 0.55 * s, p[1], p[2] + q[1] * 0.55 * s) for p, q in zip(loop, sides)], 0.09, RED, n=1, seg=5, round=0, mat="paint")
    m.tube([(p[0], p[1] - 0.42, p[2]) for p in loop], 0.16, tint(RED, 0.75), n=1, seg=6, round=0)
    for p, q, k in zip(pts, side, range(n)):
        m.bar((p[0] - q[0] * 0.55, p[1] - 0.04, p[2] - q[1] * 0.55), (p[0], p[1] - 0.42, p[2]), 0.05, CREAM, seg=3)
        m.bar((p[0] + q[0] * 0.55, p[1] - 0.04, p[2] + q[1] * 0.55), (p[0], p[1] - 0.42, p[2]), 0.05, CREAM, seg=3)
        if k % 3 == 0 and p[1] > 2.2 and not (abs(p[0]) < 4.0 and p[1] > 8.5):   # trestles, not through the track below
            w = 0.5 + p[1] * 0.13
            for s in (-1, 1):
                m.bar((p[0] + q[0] * w * s, 0, p[2] + q[1] * w * s), (p[0] + q[0] * 0.2 * s, p[1] - 0.5, p[2] + q[1] * 0.2 * s), 0.085, CREAM, seg=5)
            for h in range(1, int(p[1] / 2.6) + 1):
                f = h * 2.6 / p[1]
                if f < 0.95:
                    r = w * (1 - f) + 0.2 * f
                    m.bar((p[0] - q[0] * r, h * 2.6, p[2] - q[1] * r), (p[0] + q[0] * r, h * 2.6, p[2] + q[1] * r), 0.05, CREAM, seg=3)
        if k % 2 == 0:
            m.part("sphere", p[0] + q[0] * 0.8, p[1] + 0.1, p[2] + q[1] * 0.8, r=0.13, seg=5, color=("#ffd060", "#ff5a4a", "#6ae0ff")[k // 2 % 3], emit=0.95)
    # two big portals carry the crossing
    for z in (8.0, 14.0):
        for x in (-4.6, 4.6):
            m.bar((x, 0, z), (x * 0.25, 11.0, 11 + (z - 11) * 0.3), 0.14, CREAM, seg=6)
    m.bar((-1.2, 11.0, 10.2), (1.2, 11.0, 10.2), 0.12, CREAM)
    m.bar((-1.2, 11.0, 11.8), (1.2, 11.0, 11.8), 0.12, CREAM)
    # the station at the front, its sign, the queue's rails
    m.slab(8.0, 0.8, 3.0, x=9.2, y=0.4, z=1.7, color="#7a5a40")
    for x in (5.6, 9.2, 12.8):
        for z in (0.5, 2.9):
            m.bar((x, 0.8, z), (x, 3.6, z), 0.08, CREAM)
    m.part("canvas", 9.2, 3.5, 1.7, r=4.4, r2=0.4, h=1.3, gores=14, sag=0.08, hem=0.3, color=RED, col2=CREAM)
    m.slab(9.0, 1.5, 0.2, x=-8.6, y=3.4, z=1.0, color="#231a30")
    m.text("THE LAST RIDE", -8.6, 3.4, 0.86, 0.85, "#ffe08a", emit=0.95)
    m.bulbs([(-13.1, 2.65, 0.85), (-4.1, 2.65, 0.85), (-4.1, 4.15, 0.85), (-13.1, 4.15, 0.85), (-13.1, 2.65, 0.85)], 0.55, color="#ff7a5a")
    for x in (-12.6, -4.6):
        m.bar((x, 0, 1.1), (x, 4.2, 1.1), 0.1, "#3a2a40")
    for k in range(3):
        m.railing([(4.6 - k * 1.3, 0, 0.6), (4.6 - k * 1.3, 0, 4.0)], 1.0, "#c8a040", every=1.1)
    m.gable(3.0, 2.6, 2.4, 3.6, x=-1.6, z=1.9, wall="#4a6a8a", roof=RED, over=0.3)
    m.pane(1.4, 1.0, -1.6, 1.5, 0.58)
    # the train
    m.move("train", path=pts, cars=5, gap=2.15, v=3.2, fall=0.62)
    with m.group("train"):
        m.part("loft", 0, 0.12, 0, pts=[(-0.55, 0.9), (-0.62, -0.5), (-0.3, -1.0), (0.3, -1.0), (0.62, -0.5), (0.55, 0.9)], prof=[(-0.05, 0), (0, 0.1), (0.03, 0.6), (-0.04, 0.66)], color="#2a2a78", mat="paint")
        m.slab(1.1, 0.5, 0.1, y=0.95, z=0.75, color="#e0b030")
        m.slab(1.28, 0.08, 1.5, y=0.45, z=0.1, color="#e0b030")
        for s in (-1, 1):   # two riders, their arms in the air
            c = "#d84a3a" if s < 0 else "#4aa06a"
            m.turned([(0.17, 0), (0.2, 0.3), (0.12, 0.5), (0, 0.52)], 0.27 * s, 0.6, 0.3, color=c, seg=7)
            m.ball(0.13, 0.27 * s, 1.24, 0.3, color="#e0b090", seg=7)
            for q in (-1, 1):
                m.bar((0.27 * s + 0.12 * q, 1.02, 0.3), (0.27 * s + 0.2 * q, 1.55, 0.05), 0.045, "#e0b090", seg=4)
    for x, z in ((-13, 3), (0, 4.2), (13.4, 4.4)):
        m.light(x, 3.2, z)


scene(V, "mark_fair_coaster", "mark 1", "box 34 22", "near 2", "tall 12", "put mark_coaster x=0 z=0", "put crowd_small x=0 z=3.4", "put fig_marshal x=5 z=-0.4", track="fair_lastride")


@model(V, "the giant octopus, 20 m across: a purple one in a top hat; eight arms rise and fall as it turns, a coffin on each", "lamp=1")
def mark_octopus(m):
    Z, P = 10.4, "#6a2a8a"
    m.round_floor(10.0, z=Z, color="#3a3440", h=0.35)
    for x, z, a in ring(40, 9.7):
        m.part("sphere", x, 0.45, Z + z, r=0.14, seg=5, color=("#ffd060", "#ff4a8a", "#5ae0c0")[int(a / 9) % 3], emit=0.95)
    for x, z, a in ring(20, 9.9):
        m.bar((x, 0.3, Z + z), (x, 1.35, Z + z), 0.05, "#c8a040", seg=4)
    m.tube([(x, 1.35, Z + z) for x, z, a in ring(40, 9.9, 100, 340)], 0.05, "#c8a040", seg=4, round=0)
    m.move("turn", at=(0, 0, Z), axis="y", speed=32)
    with m.group("turn"):
        m.turned([(2.4, 0.35), (2.2, 1.6), (1.5, 2.2), (0, 2.2)], z=Z, color="#4a1e62", seg=20, ribs=8, rib=0.08)
        m.part("loft", 0, 0, 0, pts=[(0, 0), (0.01, 0), (0.01, 0.01)], prof=[(0, 0), (0, 0.01)], color=P)
        m.turned([(1.4, 1.9), (2.0, 3.0), (2.5, 4.4), (2.35, 5.8), (1.6, 6.8), (0.7, 7.25), (0, 7.3)], z=Z, color=P, seg=22, mat="paint")
        for x, z, a in ring(14, 2.35, 20):
            m.ball(0.26, x * 0.94, 5.9 - 0.4 * (a % 3), Z + z * 0.94, color="#9a5ac0", seg=6)
        for s in (-1, 1):   # eyes, a grin
            m.ball(0.72, 0.95 * s, 4.7, Z - 2.0, color="#f4f0e0", seg=14, mat="paint")
            m.ball(0.34, 0.9 * s, 4.65, Z - 2.58, color="#141018", seg=10)
            m.slab(1.1, 0.2, 0.3, x=0.95 * s, y=5.5, z=Z - 2.3, roll=16 * s, color="#3a1450")
            m.ball(0.72, 0.95 * s, 4.7, Z + 2.0, color="#f4f0e0", seg=14, mat="paint")
            m.ball(0.34, 0.9 * s, 4.65, Z + 2.58, color="#141018", seg=10)
        m.tube([(-1.0, 3.3, Z - 2.05), (-0.5, 2.9, Z - 2.3), (0.5, 2.9, Z - 2.3), (1.0, 3.3, Z - 2.05)], 0.12, "#1c0a28", n=4, seg=6)
        m.tophat(0.2, 6.95, Z, 5.2, "#17151a", "#c8281e")
    for k in range(8):
        a = k * 45.0
        with m.at(0, 2.0, Z, rot=a):
            m.move("arm%d" % k, on="turn", at=(0, 0, -1.7), axis="x", swing=17, period=3.4, phase=k / 8)
            with m.group("arm%d" % k):
                pts = [(0, -0.2, -1.4), (0.1, 0.9, -3.2), (0.0, 1.1, -5.2), (-0.12, 0.7, -7.0), (0, 0.6, -8.0)]
                m.tube(pts, 0.6, P, n=4, seg=9, r2=0.24, mat="paint")
                for q in range(6):
                    m.part("sphere", 0, (0.0, 0.55, 0.78, 0.72, 0.5, 0.4)[q] - 0.12, -2.0 - q * 1.1, r=0.24 - 0.02 * q, ry=0.12, seg=7, color="#e0a0c8")
                m.part("sphere", 0, 1.35, -3.3, r=0.13, seg=5, color="#ffd060", emit=0.95)
                m.part("sphere", 0, 1.5, -5.2, r=0.13, seg=5, color="#ff4a8a", emit=0.95)
                m.bar((0, 0.6, -8.0), (0, -0.2, -8.0), 0.08, "#2a2a2c")
                c = ("#c8281e", "#2a6ac0", "#e0b030", "#2a8a5a")[k % 4]
                m.coffin(0, -1.0, -8.0, s=1.15, color=c, trim="#f0e0a0", lid=False, rot=90)
                m.ball(0.17, -0.1, -0.2, -8.0, color="#e0b090", seg=7)
                m.turned([(0.2, -0.75), (0.2, -0.45), (0, -0.35)], -0.1, 0, -8.0, color="#e8e0d0", seg=7)
    m.gable(2.6, 2.2, 2.3, 3.4, x=8.8, z=1.4, wall="#3a7a6a", roof="#c8281e", over=0.3)
    m.pane(1.3, 0.9, 8.8, 1.5, 0.28)
    m.slab(6.0, 1.1, 0.16, x=-7.2, y=2.6, z=0.8, color="#1e1428")
    m.text("KRAKEN", -7.2, 2.6, 0.68, 0.75, "#ff8ad0", emit=0.95)
    for x in (-9.8, -4.6):
        m.bar((x, 0, 0.9), (x, 3.1, 0.9), 0.09, "#c8a040")
    for x, z, a in ring(4, 7.6, 45):
        m.light(x, 2.4, Z + z, "#ff9ad8")


scene(V, "mark_fair_octopus", "mark 1", "box 23 21", "near 2", "tall 9", "put mark_octopus x=0 z=0", "put crowd_small x=2.5 z=0.2", track="fair_laughdeath")


@model(V, "the ghost ship on its swing, 22 x 16 m: a rotten hull with torn sails and green lights, higher with every stroke", "lamp=1")
def mark_pirate(m):
    Z, H = 8.5, 11.0
    W, D = "#4a3a2c", "#33281f"
    m.floor(22, 13, z=Z, color="#3c3632", h=0.3)
    for z in (-3.6, 3.6):   # the two frames
        for s in (-1, 1):
            m.bar((8.0 * s, 0.2, Z + z), (0, H, Z + z * 0.82), 0.32, "#5c2a24", seg=8, mat="paint")
            m.bulbs([(8.0 * s, 0.6, Z + z - 0.35), (0, H + 0.3, Z + z * 0.82 - 0.35)], 0.8, color="#8affa0")
        m.bar((-4.0, H * 0.5, Z + z * 0.9), (4.0, H * 0.5, Z + z * 0.9), 0.16, "#5c2a24") if z > 0 else None
    m.bar((0, H, Z - 3.4), (0, H, Z + 3.4), 0.3, "#8a8e92", seg=12, mat="metal")
    for z in (-3.7, 3.7):
        m.disc(0.7, 0.3, y=H, z=Z + z * 0.88, pitch=90, color="#c8a040", seg=14, mat="metal")
    m.move("ship", at=(0, H, Z), axis="z", swing=58, period=5.6)
    with m.group("ship"):
        for s in (-1, 1):
            for z in (-1.9, 1.9):
                m.bar((3.6 * s, 2.7, Z + z), (0.2 * s, H, Z + z), 0.13, "#8a8e92", seg=5)
        # the hull along x: a loft of its outline, higher at both ends
        for lo, hi, w, c in ((0.9, 1.6, 0.62, D), (1.6, 2.3, 0.85, W), (2.3, 3.0, 1.0, tint(W, 1.15))):
            o = [(-6.2 * w, 0), (-4.6 * w, -1.75 * w), (4.4 * w, -1.75 * w), (6.4 * w, 0), (4.4 * w, 1.75 * w), (-4.6 * w, 1.75 * w)]
            m.part("loft", 0, lo, Z, pts=o, prof=[(-0.14, 0), (0, hi - lo)], color=c)
        m.part("loft", 0, 2.6, Z, pts=[(-5.6, 0), (-4.3, -1.5), (4.2, -1.5), (5.8, 0), (4.2, 1.5), (-4.3, 1.5)], prof=[(0, 0.35), (0, 0.42)], color="#7a6248")
        for s in (-1, 1):
            m.part("loft", 5.0 * s, 3.0, Z, pts=[(-1.4, -1.4), (1.0, -1.0), (1.5, 0), (1.0, 1.0), (-1.4, 1.4)] if s > 0 else [(1.4, 1.4), (-1.0, 1.0), (-1.5, 0), (-1.0, -1.0), (1.4, -1.4)], prof=[(0, 0), (0.1, 1.5), (0, 1.55)], color=W)
            m.railing([(3.7 * s, 4.5, Z - 1.35), (6.0 * s, 4.5, Z - 0.7), (6.0 * s, 4.5, Z + 0.7), (3.7 * s, 4.5, Z + 1.35)], 0.7, "#c8a040", every=0.9, r=0.05)
            m.part("sphere", 6.3 * s, 5.5, Z, r=0.32, seg=8, color="#7aff9a", emit=0.95)
            for k in range(5):
                m.slab(0.4, 0.4, 0.05, x=(-3 + 1.5 * k), y=2.25, z=Z + 1.78 * s, color="#8affa0", emit=0.75)
        for x in range(-3, 4):   # benches full of passengers
            m.slab(0.4, 0.4, 2.7, x=x, y=3.2, z=Z, color="#5a2a24")
            for q in range(3):
                c = ("#c84a3a", "#e8d8b0", "#4a7ab0", "#6aa05a", "#b06ac0")[(x * 3 + q) % 5]
                m.turned([(0.18, 0), (0.2, 0.35), (0.1, 0.55), (0, 0.56)], x, 3.35, Z - 0.9 + 0.9 * q, color=c, seg=6)
                m.ball(0.14, x, 4.02, Z - 0.9 + 0.9 * q, color="#d8b898", seg=6)
        m.part("shell", -7.0, 2.6, Z, rot=90, of="skull_bone", keep=0.5, sx=3.2, sy=3.2, sz=3.2)
    # torn sails hang between the frames at the back, behind it all the board
    for x in (-5.6, 0, 5.6):
        m.bar((x, 0, 14.6), (x, 8.4 - abs(x) * 0.3, 14.6), 0.14, "#4a3a2c")
    for x in (-2.8, 2.8):
        m.part("band", 0, 0, 0, pts=[(x, 7.4, 14.5), (x + 0.2, 5.6, 14.1), (x - 0.1, 3.4, 14.2), (x + 0.1, 1.4, 14.6)], w=4.6, side="1,0,0", n=4, color="#8a8c80")
    m.slab(9.6, 1.5, 0.16, y=8.6, z=14.4, color="#141c18")
    m.text("GHOST SHIP", 0, 8.6, 14.26, 1.0, "#8affa8", emit=0.95)
    for x, z in ((-9.6, 2.6), (9.6, 2.6), (-9.6, 14.2), (9.6, 14.2)):
        m.lamppost(x, z, 3.4, light="#9affb0")
        m.vent("wisp", x * 0.8, 1.0, z, rate=2)


scene(V, "mark_fair_pirate", "mark 1", "box 23 16", "near 2.5", "tall 12", "put mark_pirate x=0 z=0", "put crowd_small x=-6 z=0.6", track="fair_ghosttrain")


@model(V, "the chair carousel, 21 m across: its crown of painted panels turns and eighteen chairs fly out on their chains", "lamp=1")
def mark_chairs(m):
    Z, H = 10.4, 8.6
    RED, CREAM, GOLD = "#b8242a", "#f2e6cc", "#e0b040"
    m.round_floor(5.2, z=Z, color="#6a4a34", h=0.6)
    m.round_floor(10.2, z=Z, color="#8a7a62", h=0.1)
    for x, z, a in ring(24, 10.0, 95, 350):
        m.bar((x, 0, Z + z), (x, 1.1, Z + z), 0.05, GOLD, seg=4)
    m.tube([(x, 1.1, Z + z) for x, z, a in ring(36, 10.0, 95, 350)], 0.05, GOLD, seg=4, round=0)
    m.turned([(1.3, 0.6), (1.3, 1.0), (0.95, 1.3), (0.95, H - 2.4), (1.5, H - 1.4), (0, H - 1.4)], z=Z, color=CREAM, seg=16, ribs=8, rib=0.05)
    for x, z, a in ring(8, 0.99):
        m.slab(0.1, H - 4.4, 0.36, x=x, y=3.9, z=Z + z, rot=a, color="#3a5a9a" if int(a / 45) % 2 else RED)
        m.part("sphere", x * 1.1, 2.0, Z + z * 1.1, r=0.12, seg=5, color="#ffd890", emit=0.95)
    m.move("turn", at=(0, 0, Z), axis="y", speed=46)
    with m.group("turn"):
        m.part("canvas", 0, H - 0.2, Z, r=5.6, r2=0.6, h=1.9, gores=18, sag=0.05, hem=0, color=RED, col2=CREAM)
        for k in range(18):   # panels and bulbs round the crown
            a = k * 20.0
            with m.at(0, H - 0.65, Z, rot=a):
                m.slab(1.94, 1.1, 0.08, z=-5.55, color=("#3a5a9a", "#e0b040", "#2a7a5a")[k % 3])
                m.part("disc", 0, 0, -5.61, pitch=90, r=0.36, h=0.04, seg=10, color=CREAM)
                m.part("sphere", 0.97, 0.5, -5.6, r=0.12, seg=5, color="#ffe0a0", emit=0.95)
                m.part("sphere", 0.97, -0.5, -5.6, r=0.12, seg=5, color="#ffe0a0", emit=0.95)
                m.bar((0, -0.3, -1.0), (0, 0.2, -5.3), 0.06, GOLD, seg=4)
                q = 38 * math.pi / 180   # the chair, flung out
                L = 5.0
                ex, ey = -5.1 - math.sin(q) * L, -0.45 - math.cos(q) * L
                for s in (-0.24, 0.24):
                    m.bar((s, -0.45, -5.1), (s, ey + 0.6, ex + 0.25), 0.022, "#c8ccd0", seg=3)
                with m.at(0, ey, ex, pitch=-38):
                    m.slab(0.56, 0.06, 0.5, color=RED if k % 2 else "#3a5a9a")
                    m.slab(0.56, 0.5, 0.05, y=0.26, z=0.24, color=RED if k % 2 else "#3a5a9a")
                    if k % 5 != 3:
                        c = ("#d8a840", "#4a9a6a", "#e8e0d0", "#8a4aa0", "#3a3a40")[k % 5]
                        m.turned([(0.16, 0.05), (0.18, 0.35), (0.1, 0.56), (0, 0.57)], color=c, seg=6)
                        m.ball(0.13, 0, 0.7, 0, color="#e0b898", seg=6)
                        for s in (-0.09, 0.09):
                            m.bar((s, 0.1, -0.1), (s, 0.02, -0.55), 0.06, "#3a4a6a", seg=4)
        m.turned([(0.6, H + 1.6), (0.75, H + 1.9), (0.3, H + 2.4), (0, H + 2.9)], z=Z, color=GOLD, seg=12, mat="metal")
    for x, z, a in ring(3, 4.0, 30):
        m.light(x, H - 1.6, Z + z)
    m.light(0, 2.4, Z - 8.4)
    m.gable(2.4, 2.0, 2.3, 3.3, x=8.6, z=1.2, wall="#c84a3a", roof="#3a5a9a", over=0.3)
    m.pane(1.2, 0.9, 8.6, 1.5, 0.18)


scene(V, "mark_fair_chairs", "mark 1", "box 22 21", "near 2", "tall 9", "put mark_chairs x=0 z=0", "put crowd_small x=-6 z=0 rot=0", track="fair_freeride")
scene(V, "move_fair_field", "extra 1", "box 27 15", "near 2", "tall 4", "put move_reaper x=0 z=0", "put scarecrow_field x=-9 z=11 rot=20")
