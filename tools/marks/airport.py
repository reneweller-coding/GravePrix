"""The airport's landmarks: the hangar with half an airliner, the giant baggage carousel, the fire drill, the airship."""
from common import *
from desert import jet

V = "airport"
CONC, YEL = "#5e6064", "#e0b020"
BAGS = ("#a83a2c", "#2a4a7a", "#3a6a4a", "#c8a030", "#5a3a2a", "#1e1e22", "#8a5a9a")


def suitcase(m, x, y, z, k=0, s=1.0, rot=0.0, **q):
    with m.at(x, y, z, rot=rot, **q):
        m.block(1.0 * s, 0.4 * s, 0.7 * s, corner=0.09 * s, edge=0.06 * s, color=BAGS[k % 7])
        m.slab(0.08 * s, 0.43 * s, 0.72 * s, x=-0.24 * s, y=0.2 * s, color=tint(BAGS[k % 7], 0.6))
        m.slab(0.08 * s, 0.43 * s, 0.72 * s, x=0.24 * s, y=0.2 * s, color=tint(BAGS[k % 7], 0.6))
        m.slab(0.3 * s, 0.09 * s, 0.09 * s, y=0.2 * s, z=-0.4 * s, color="#1a1a1a")


@model(V, "an open hangar, 32 x 19 m: the front of an airliner that hit something laid out for the experts, lamps, a puzzle", "lamp=1")
def mark_hangar(m):
    m.floor(32, 18.4, z=9.4, color=CONC, h=0.06)
    n = 9
    for k in range(n):   # the vault: only its rear half is still covered
        a0, a1 = (math.pi * (k + q) / n for q in (0, 1))
        x0, y0, x1, y1 = -14.4 * math.cos(a0), 7.2 * math.sin(a0) + 0.6, -14.4 * math.cos(a1), 7.2 * math.sin(a1) + 0.6
        L, ang = math.hypot(x1 - x0, y1 - y0), math.degrees(math.atan2(y1 - y0, x1 - x0))
        for z in (4.4, 9.4, 14.4, 17.8):
            m.bar((x0, y0, z), (x1, y1, z), 0.16, "#8a9298", seg=5)
        with m.at((x0 + x1) / 2, (y0 + y1) / 2, 14.6, roll=ang):
            m.slab(L * 1.02, 0.12, 6.6, y=0.1, color=("#a4acb0", "#98a0a6")[k % 2])
        if k:
            m.bar((x0, y0, 4.4), (x0, y0, 17.8), 0.1, "#8a9298", seg=4)
    m.slab(27.6, 5.4, 0.2, y=2.9, z=17.9, color="#6a7278")
    m.text("LOST AND FOUND", 0, 7.9, 4.1, 0.95, "#ffd890", emit=0.9)
    # the plane: a nose with a dent, wing roots, the hull in rings laid out behind
    with m.at(-2.0, 1.9, 9.6, rot=90):
        m.turned([(0.0, -8.2), (1.0, -8.0), (1.5, -7.0), (1.75, -5.4), (1.8, -1.4), (1.72, -1.2), (0, -1.2)], color="#e0e2e2", seg=20, pitch=90, mat="paint")
        m.turned([(1.0, -8.05), (0.7, -7.6), (0, -7.4)], color="#4a4c50", seg=16, pitch=90)
        m.turned([(1.82, -5.2), (1.82, -1.4)], color="#c83a2a", seg=20, pitch=90, sy=0.3)
        m.slab(2.0, 0.6, 1.2, y=1.2, z=-6.4, pitch=-24, color="#1a2228", mat="glass")
        for s in (-1, 1):
            for k in range(4):
                m.disc(0.2, 0.04, x=1.8 * s, y=0.5, z=-4.8 + 0.9 * k, roll=90, color="#1a2228", seg=8)
        for k in range(4):
            z = 0.8 + 2.2 * k
            m.part("ring", 0, 0, z, pitch=90, r=1.75 - 0.12 * k, thick=0.12, seg=22, color="#c8ccd0")
            if k < 3:
                for a in (30, 150, 205, 335):
                    aa = math.radians(a)
                    m.bar((1.7 * math.cos(aa), 1.7 * math.sin(aa), z), (1.6 * math.cos(aa), 1.6 * math.sin(aa), z + 1.9), 0.06, "#c8ccd0", seg=4)
        for k in range(5):   # seats in the bare hull
            for s in (-0.8, 0.8):
                m.slab(0.9, 0.2, 0.6, x=s, y=-0.9, z=0.6 + 1.3 * k, color="#2a4a7a")
                m.slab(0.9, 0.9, 0.16, x=s, y=-0.4, z=0.95 + 1.3 * k, color="#2a4a7a")
        m.part("fin", 0, 1.0, 8.6, h=4.2, root=2.8, tip=1.4, sweep=1.6, thick=0.2, color="#c83a2a")
    m.part("plate", 2.0, 0.5, 4.4, pts=[(-4.6, -0.4), (3.8, -1.4), (3.8, 1.2), (-4.4, 0.5)], thick=0.24, roll=2, color="#c8ccd0", mat="metal")
    m.turned([(0.8, -1.4), (0.92, -1.1), (0.8, 0.9), (0.4, 1.6), (0, 1.6)], 9.2, 0.95, 5.0, color="#8c9094", seg=16, pitch=90, rot=30, mat="metal")
    # small pieces on numbered cards, trestles, floodlights on stands
    r = random.Random(12)
    for k in range(20):
        x, z = -11.6 + 1.25 * (k % 10), 2.0 + 1.3 * (k // 10)
        m.slab(0.4, 0.02, 0.5, x=x + 0.5, y=0.08, z=z - 0.2, color="#f4ecd0")
        m.box(r.uniform(0.3, 0.9), r.uniform(0.1, 0.4), r.uniform(0.3, 0.7), x=x, y=0.2, z=z, rot=r.uniform(0, 90), color=r.choice(("#c8ccd0", "#8c9094", "#c83a2a", "#2a4a7a", "#4a4c50")))
    for x, z, rot in ((-12.4, 5.4, 60), (12.4, 7.0, -70), (6.0, 14.6, 180)):
        for a in range(3):
            m.bar((x, 2.4, z), (x + 0.6 * math.cos(a * 2.1), 0, z + 0.6 * math.sin(a * 2.1)), 0.05, YEL, seg=4)
        m.slab(1.0, 0.6, 0.14, x=x, y=2.7, z=z, rot=rot, color="#fff6e0", emit=0.95)
        m.light(x, 2.8, z)
    m.board("PLEASE DO NOT TOUCH", 8.6, 1.3, 1.3, 0.55, lean=42, legs=1, back=YEL, color="#1a1a1a")


scene(V, "mark_air_hangar", "mark 1", "box 33 19", "near 2", "tall 8", "put mark_hangar x=0 z=0", "put fig_worker x=-6 z=3 rot=60", "put fig_undertaker x=3.4 z=2.6 rot=-30", track="air_startbahn")


@model(V, "the giant baggage carousel, 28 x 18 m: suitcases as large as cars go round, one coffin among them, one with an arm out", "lamp=1")
def mark_baggage(m):
    m.floor(28, 17.4, z=9, color="#6a6c72", h=0.06, corner=1.0)
    Z = 9.8
    o = []
    for k in range(28):
        a = 2 * math.pi * k / 28
        o.append((9.4 * math.copysign(abs(math.cos(a)) ** 0.62, math.cos(a)), 5.2 * math.copysign(abs(math.sin(a)) ** 0.8, math.sin(a))))
    m.part("loft", 0, 0, Z, pts=[(a * 1.21, b * 1.32) for a, b in o], prof=[(0, 0), (0, 0.9), (-0.1, 1.0)], color="#c8ccd0", mat="metal")
    m.part("loft", 0, 0.95, Z, pts=[(a * 1.17, b * 1.26) for a, b in o], prof=[(0, 0), (0, 0.08)], color="#1e1f22")
    m.part("loft", 0, 0.9, Z, pts=[(a * 0.8, b * 0.68) for a, b in o], prof=[(0, 0), (0, 0.6), (-0.2, 0.8)], color="#c8ccd0", mat="metal")
    for k in range(28):   # the seams of the belt
        a, b = o[k]
        m.bar((a * 0.82, 1.05, Z + b * 0.7), (a * 1.15, 1.05, Z + b * 1.24), 0.03, "#4a4c50", seg=3)
    path = [(a, 1.06, Z + b) for a, b in o]
    items = 11
    for k in range(items):
        nm = "bag%d" % k
        m.move(nm, path=path, v=1.5, phase=k / items)
        with m.group(nm):
            if k == 4:
                m.coffin(0, 0, 0, s=1.2, rot=14)
            elif k == 7:
                suitcase(m, 0, 0, 0, k, 2.4, 80)
                m.tube([(0.3, 0.8, -0.8), (0.6, 1.4, -1.3), (0.5, 2.0, -1.4)], 0.13, "#e0b898", n=2, seg=6)
                m.ball(0.2, 0.5, 2.1, -1.4, color="#e0b898", seg=7)
            elif k == 9:
                m.turned([(0.5, 0), (0.62, 0.3), (0.62, 1.7), (0.4, 1.9), (0, 1.9)], roll=90, y=0.65, x=0.9, color="#c86a2a", seg=12)
            elif k == 2:
                m.part("shell", 0, 0.1, 0, of="skull_bone", sx=5.0, sy=5.0, sz=5.0, keep=0.4)
            else:
                suitcase(m, 0, 0, 0, k, (1.9, 2.4, 1.6, 2.1)[k % 4], 70 + 13 * k)
    # the island: the chute with rubber strips, the board of flights
    m.block(6.0, 3.0, 2.8, y=1.6, z=Z, corner=0.3, color="#2a3a5a", mat="paint")
    for k in range(7):
        m.slab(0.34, 1.5, 0.05, x=-1.2 + 0.4 * k, y=2.4, z=Z - 1.42, roll=(k % 3 - 1) * 5, color="#141416")
    m.slab(8.4, 3.2, 0.4, y=6.6, z=Z + 0.4, pitch=16, color="#101216")
    with m.at(0, 6.6, Z + 0.4, pitch=16):
        for k, q in enumerate(("HEAVEN  DELAYED", "HELL    ON TIME", "LIMBO   WAIT")):
            m.text(q, 0, 0.95 - 0.95 * k, -0.24, 0.62, ("#ffd060", "#ff5a3a", "#8ad0ff")[k], emit=0.95)
    for x in (-3.4, 3.4):
        m.bar((x, 4.4, Z + 0.5), (x, 6.0, Z + 0.5), 0.12, "#8c9094")
    for k in range(5):   # trolleys, a heap nobody fetched
        with m.at(-11.6 + 1.7 * k, 0, 1.8, rot=6 * k - 12):
            m.slab(1.0, 0.1, 1.5, y=0.3, color="#c8ccd0")
            for s in (-0.45, 0.45):
                m.bar((s, 0.3, 0.7), (s, 1.2, 0.9), 0.04, "#c8ccd0", seg=4)
            m.bar((-0.45, 1.2, 0.9), (0.45, 1.2, 0.9), 0.05, "#c83a2a", seg=4)
            if k % 2:
                suitcase(m, 0, 0.35, 0, k, 0.9, 90)
    for k in range(9):
        suitcase(m, 9.4 + 1.2 * (k % 3), 0.06 + 0.42 * (k // 3), 2.2, k + 2, 1.0, 9 * k)
    m.board("LOST SINCE 1974", 3.4, 1.2, 1.2, 0.55, lean=40, legs=1, back=YEL, color="#1a1a1a")
    for x, z in ((-12.4, 16.2), (12.4, 16.2), (-12.6, 5.0), (12.6, 5.6)):
        m.lamppost(x, z, 4.6, light=COLD)
    m.light(0, 4.2, Z - 3.4, COLD)


scene(V, "mark_air_baggage", "mark 1", "box 29 18", "near 2", "tall 8", "put mark_baggage x=0 z=0", "put crowd_small x=4 z=2.4", track="air_handgepaeck")


@model(V, "a fire drill, 27 x 17 m: an old hull that burns for the thousandth time, two engines spraying, a third on fire itself", "lamp=1")
def mark_drill(m):
    m.floor(27, 16.4, z=8.6, color=CONC, h=0.05, corner=1.0)
    m.disc(6.6, 0.05, y=0.07, z=10.0, color="#26241f", seg=30)
    with m.at(0, 1.7, 10.2, rot=78, roll=5):
        m.turned([(0.0, -6.6), (0.7, -6.3), (1.2, -5.2), (1.35, -3.6), (1.35, 3.0), (0.9, 5.2), (0.3, 6.6), (0, 6.6)], color="#4a3a30", seg=18, pitch=90)
        for k in range(8):
            for s in (-1, 1):
                m.slab(0.05, 0.4, 0.5, x=1.33 * s, y=0.3, z=-3.6 + 0.95 * k, color="#ff9a40", emit=0.9)
        m.part("fin", 0, 1.0, 4.6, h=2.6, root=2.0, tip=1.0, sweep=1.0, thick=0.16, color="#3a2e28")
        for s in (-1, 1):
            m.part("plate", 3.6 * s, -0.4, 0, pts=[(a * s, b) for a, b in ((-2.6, -1.4), (3.0, 0.4), (3.0, 1.2), (-2.6, 1.4))][::s], thick=0.2, color="#3a2e28")
        for z in (-3.0, 0.2, 2.8):
            m.vent("fire", 0, 1.3, z, rate=13, r=1.0, wide=0.6)
            m.vent("smoke", 0, 2.6, z, dir=(0.8, 2.4, 0), rate=3, r=1.6, wide=0.6, color="#1e1c1a", alpha=0.75)
    m.vent("glow", 0, 2.4, 8.0, r=17.0, color="#ff9040")

    def engine(x, z, rot, spray=True, burn=False):
        with m.at(x, 0.05, z, rot=rot):
            m.block(2.3, 1.7, 5.6, y=0.75, z=0.3, corner=0.15, edge=0.1, color="#c8281e", mat="paint")
            m.block(2.2, 1.0, 1.6, y=2.1, z=-1.6, corner=0.2, color="#1c262c", mat="glass")
            m.slab(2.2, 0.1, 1.7, y=3.12, z=-1.6, color="#e8e4d8")
            m.slab(2.36, 0.3, 5.5, y=1.2, z=0.3, color="#e8e4d8")
            for s in (-1, 1):
                for q in (-1.5, 1.0, 2.2):
                    m.part("tyre", 1.05 * s, 0.6, q, roll=90, r=0.6, w=0.42, seg=14, wear=0.2, color="#1c1c1e")
                m.part("sphere", 0.7 * s, 3.3, -1.6, r=0.17, seg=6, color="#4aa0ff", emit=0.95)
            m.bar((0, 2.5, 0.6), (0, 3.2, 0.6), 0.2, "#c8ccd0")
            m.bar((0, 3.2, 0.7), (0, 3.7, -1.0), 0.13, "#c8ccd0")
            m.slab(0.8, 0.1, 3.2, x=0.6, y=2.56, z=1.4, color="#c8ccd0")
            if spray:
                m.vent("spray", 0, 3.8, -1.1, dir=(0, 4.0, -8.4), rate=30, r=0.42, wide=0.1)
                m.vent("glow", 0, 2.6, -1.8, r=7.0, color="#5090ff")
            if burn:
                m.vent("fire", 0, 2.6, 1.6, rate=10, r=0.8, wide=0.6)
                m.vent("smoke", 0, 3.6, 1.6, rate=2, r=1.0, color="#2a2826", alpha=0.6)

    engine(-9.4, 3.8, 135)
    engine(9.6, 4.4, 225)
    engine(11.0, 13.0, 300, spray=False, burn=True)
    m.vent("steam", 0, 1.4, 7.0, rate=6, r=1.6, wide=2.5, alpha=0.5)
    for k in range(6):
        m.turned([(0.24, 0), (0.24, 0.04), (0.05, 0.6), (0, 0.6)], -5.0 + 2.0 * k, 0.05, 1.4, color="#e06a20", seg=8)
    m.board("DRILL NO. 1000", 0, 1.4, 2.0, 0.65, lean=42, legs=1, back="#c8281e", color="#f4f0e4")
    for x, z in ((-12.4, 14.6), (-12.4, 1.2), (12.6, 1.2)):
        m.lamppost(x, z, 4.4, light=COLD)


scene(V, "mark_air_drill", "mark 1", "box 28 17", "near 2", "tall 6", "put mark_drill x=0 z=0", "put fig_worker x=-3 z=3 rot=170", track="air_vorfeld")


@model(V, "an airship at its mast, 30 x 17 m: a silver hull with the firm's name in lamps, a gondola of brass, stairs for the brave", "lamp=1")
def mark_airship(m):
    m.floor(30, 16.4, z=9, color=CONC, h=0.05, corner=2.0)
    m.disc(5.0, 0.04, x=12.0, y=0.08, z=9.6, color="#7a7c80", seg=30)
    m.lattice((12.0, 0, 9.6), (12.0, 9.2, 9.6), 0.8, "#c83a2a", n=8, r=0.09, thin=0.05, w2=0.3)
    m.part("sphere", 12.0, 10.2, 9.6, r=0.24, seg=7, color="#ff4a2a", emit=0.95)
    m.move("swing", at=(12.0, 9.4, 9.6), axis="y", swing=7, period=13)
    m.move("nod", on="swing", at=(0, 9.4, 9.6), axis="z", swing=2, period=7)
    with m.group("nod"):
        with m.at(-1.0, 9.4, 9.6, rot=-90):
            p = [(0.0, -12.6), (0.5, -12.5), (1.6, -11.2), (2.6, -8.8), (3.15, -5.0), (3.25, -1.0), (3.0, 3.0), (2.2, 7.0), (1.0, 10.4), (0.2, 12.0), (0, 12.0)]
            m.turned(p, color="#c4cad0", seg=28, pitch=90, ribs=14, rib=0.02, mat="metal")
            for z, w in ((-8.8, 2.68), (-5.0, 3.23), (-1.0, 3.33), (3.0, 3.08), (7.0, 2.28)):
                m.part("ring", 0, 0, z, pitch=90, r=w, thick=0.05, seg=28, color="#8a9298")
            for a in range(4):
                with m.at(roll=90 * a + 45):
                    m.part("fin", 0, 1.3, 8.6, h=2.6, root=3.2, tip=1.8, sweep=0.9, thick=0.2, color="#c83a2a")
        with m.at(-0.4, 11.5, 7.15, pitch=40):
            m.text("GRAVES AIR", 0, 0, 0, 1.35, "#a8281e", emit=0.25, bold=0.12)
        m.bulbs([(-9.0, 8.5, 6.75), (-4, 8.4, 6.5), (3, 8.4, 6.4), (8, 8.6, 7.2)], 0.9, color="#ff7a5a")
        # the gondola
        m.block(6.0, 1.5, 1.8, x=0.6, y=4.6, z=9.6, corner=0.5, edge=0.15, color="#b88a34", mat="metal")
        m.slab(5.4, 0.6, 1.86, x=0.6, y=5.5, z=9.6, color="#ffe0a0", emit=0.8)
        for k in range(6):
            m.slab(0.12, 0.7, 1.9, x=-2.0 + 1.04 * k, y=5.5, z=9.6, color="#8a642a")
        for s in (-1, 1):
            m.turned([(0.0, -0.9), (0.4, -0.6), (0.44, 0.4), (0.2, 0.9), (0, 0.9)], -4.6, 6.0, 9.6 + 2.2 * s, color="#8c9094", seg=12, pitch=90, rot=90, mat="metal")
            m.bar((-4.4, 6.0, 9.6 + 2.2 * s), (-3.8, 7.2, 9.6 + 1.0 * s), 0.08, "#8c9094")
        m.vent("glow", 0.6, 4.4, 7.4, r=9.0, color="#ffd890")
    # ropes, sandbags, the stairs on wheels that lead almost there
    for x, z in ((-9.6, 3.4), (-9.4, 15.6), (-2.6, 2.6), (-2.6, 16.2)):
        m.box(0.9, 0.6, 0.9, x=x, y=0.35, z=z, color="#8a8c88")
        for k in range(3):
            m.part("cushion", x + 0.7, 0.16 + 0.24 * k, z, w=0.7, d=0.44, h=0.28, color="#b8a47c")
    m.stairs(1.4, 11, 0.36, 0.4, x=0.6, y=0.1, z=4.0, color="#c8ccd0")
    m.slab(1.6, 0.1, 1.2, x=0.6, y=4.1, z=8.3, color="#c8ccd0")
    m.slab(1.4, 0.03, 3.2, x=0.6, y=0.08, z=2.2, color="#a81a26")
    m.board("NO OPEN FLAMES", -6.4, 1.4, 1.4, 0.62, lean=42, legs=1, back=YEL, color="#1a1a1a")
    for x, z in ((-13.4, 1.4), (6.0, 1.4), (-13.4, 15.6)):
        m.lamppost(x, z, 4.4, light=COLD)
    m.light(4.0, 2.4, 5.0)


scene(V, "mark_air_airship", "mark 1", "box 31 18", "near 2", "tall 13", "put mark_airship x=0 z=0", "put fig_undertaker x=2 z=2.4 rot=20", "put crowd_small x=-2.6 z=0.6 rot=180", track="air_letzteraufruf")
