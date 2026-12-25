"""The other seven arches over the start lines (tools/marks/gantries.py)."""
from gantries import *


@model(V, "the city's arch: neon round a girder, traffic lights that are all red", "lamp=1")
def gantry_downtown(m):
    P, C, D_ = "#ff3a9a", "#30e0ff", "#1c1e24"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            m.block(2.4, 0.6, 3.2, corner=0.15, color="#4a4c52")
            m.block(1.3, 6.4, 1.8, y=0.6, corner=0.3, color=D_, mat="paint")
            for k, c in ((0, P), (1, C), (2, P)):
                m.tube([(-0.72, 1.0 + 0.0 * k, -0.95 - 0.09 * k), (-0.72, 6.6 + 0.12 * k, -0.95 - 0.09 * k)], 0.05, c, seg=6, emit=0.95)
                m.tube([(0.72, 1.0, 0.95 + 0.09 * k), (0.72, 6.6 + 0.12 * k, 0.95 + 0.09 * k)], 0.05, c, seg=6, emit=0.95)
            for y in (1.6, 2.9, 4.2):   # posters
                m.slab(0.03, 1.0, 1.1, x=-0.68, y=y, rot=0, color=("#c8a030", "#a83a2a", "#3a6a8a")[int(y) % 3])
                m.slab(0.03, 1.0, 1.1, x=0.68, y=y + 0.2, color=("#3a6a8a", "#c8a030", "#a83a2a")[int(y) % 3])
            m.part("light", 0, 5.0, 1.8, r=0.05, color=P if s < 0 else C)
            # a skull in neon on top
            with m.at(0, 7.1, 0.1):
                m.block(2.6, 0.18, 2.8, corner=0.6, color=D_)
                with m.group("skull%d" % (s > 0)):
                    o = [(-0.95, -0.95), (-0.5, -1.25), (0.5, -1.25), (0.95, -0.95), (1.05, -0.3), (0.8, 0.25), (0.55, 0.4), (0.5, 1.05), (-0.5, 1.05), (-0.55, 0.4), (-0.8, 0.25), (-1.05, -0.3), (-0.95, -0.95)]
                    m.tube([(x, 0.3, z) for x, z in o], 0.07, C if s < 0 else P, n=2, seg=6, emit=0.95)
                    for q in (-1, 1):
                        m.part("ring", q * 0.42, 0.3, -0.35, r=0.24, thick=0.06, seg=14, color=P if s < 0 else C, emit=0.95)
                    for q in (-0.25, 0, 0.25):
                        m.bar((q, 0.3, 0.6), (q, 0.3, 1.0), 0.045, C if s < 0 else P, emit=0.95)
                m.move("skull%d" % (s > 0), show=[(0, 2.6), (2.75, 2.9), (3.0, 5.0)], period=5.0)
    m.block(27.6, 0.9, 2.0, y=6.15, corner=0.2, color=D_, mat="paint")
    for z, c in ((-1.08, P), (1.08, C)):
        for y in (6.35, 6.85):
            m.bar((-12.8, y, z), (12.8, y, z), 0.05, c, emit=0.95)
    sign(m, 7.06, 16.6, 1.75, frame="#0e0e12", check=("#ff3a9a", "#141418"))
    m.bulbs([(-11.8, 7.3, -0.95), (-9.0, 7.3, -0.95), (-9.0, 7.3, 0.95), (-11.8, 7.3, 0.95), (-11.8, 7.3, -0.95)], 0.5, "#ffd870", 0.09)
    m.bulbs([(11.8, 7.3, -0.95), (9.0, 7.3, -0.95), (9.0, 7.3, 0.95), (11.8, 7.3, 0.95), (11.8, 7.3, -0.95)], 0.5, "#ffd870", 0.09)
    for s in (-1, 1):   # arrows that point at the name
        with m.at(s * 10.4, 7.12, 0, rot=0 if s < 0 else 180):
            m.part("loft", pts=[(-0.9, -0.3), (0.2, -0.3), (0.2, -0.7), (1.1, 0), (0.2, 0.7), (0.2, 0.3), (-0.9, 0.3)], prof=[(0, 0), (0, 0.12)], color=P, emit=0.75)
    lamps(m, 5.75, 1.2)
    for x in (-9.0, -5.4, 5.4, 9.0):   # traffic lights: red, all of them
        m.bar((x, 6.2, 0.6), (x, 5.95, 0.6), 0.05, "#3a3c40")
        m.block(0.5, 1.3, 0.4, x=x, y=4.75, z=0.6, corner=0.08, color="#1a1c1e")
        for k, c in enumerate(("#1c3a20", "#4a3a14", "#ff2a1a")):
            m.disc(0.16, 0.06, x=x, y=4.98 + k * 0.4, z=0.83, pitch=90, color=c, seg=12, emit=0.95 if k == 2 else None)
    m.light(0, 6.0, 2.0, P)


@model(V, "the pass's arch: logs under the snow, icicles, crossed skis nobody came back for", "lamp=1")
def gantry_pass(m):
    W, SN = "#6a4a2e", "#eef3f8"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            for k in range(11):   # a log house's corner
                y = 0.3 + k * 0.56
                if k % 2:
                    for z in (-0.95, 0.95):
                        m.bar((-1.6, y, z), (1.6, y, z), 0.29, tint(W, 0.9 + 0.05 * (k % 3)), seg=9)
                else:
                    for x in (-0.95, 0.95):
                        m.bar((x, y, -1.7), (x, y, 1.7), 0.29, tint(W, 0.94 + 0.04 * (k % 3)), seg=9)
            m.part("dome", 0, 6.25, 0, r=1, rx=1.75, ry=0.75, rz=1.9, seg=16, color=SN)
            m.mound(2.5, 0.9, 0.3 * s, 0.4, SN, seed=11 + s, rough=0.16)
            m.pane(0.9, 0.9, -s * 1.28, 3.0, 0, rot=90)
            with m.at(s * 1.9, 0, -1.2):
                m.part("fir", h=5.5, r=1.6, snow=0.8, sag=0.3, color="#2f4a34")
    for z in (-0.75, 0.75):
        m.tube([(-LEG - 1.2, 6.5, z), (0, 6.62, z), (LEG + 1.2, 6.5, z)], 0.34, W, n=4, seg=10)
    for k in range(13):   # the snow on it
        x = -12.0 + k * 2.0
        if abs(x) < 7.5:
            continue
        m.part("dome", x, 6.85, 0, r=1, rx=1.5, ry=0.42 + 0.12 * math.sin(k * 3), rz=1.25, seg=12, color=SN)
    for k in range(60):   # icicles
        x = -13.0 + k * 0.44
        l = 0.35 + 0.5 * abs(math.sin(k * 1.7)) * abs(math.cos(k * 0.6))
        for z in (0.95, -0.95):
            m.part("cone", x, 6.3 - l / 2, z, pitch=-90, r=0.075, len=l, seg=5, color="#bcdcec")
    sign(m, 6.98, 13.6, 2.0, frame="#7a5636", check=("#a02a24", "#f0f0ec"))
    lamps(m, 5.85, 1.35, box="#3a2a1c")
    for s in (-1, 1):
        with m.at(s * 9.2, 7.35, 0.0):   # skis across each other
            for q in (-1, 1):
                with m.at(0, 0.06 * (q + 1), 0, rot=q * 34):
                    m.part("loft", pts=[(-0.13, -1.5), (0, -1.75), (0.13, -1.5), (0.13, 1.6), (-0.13, 1.6)], prof=[(0, 0), (0, 0.07)], color="#c83a2a" if s < 0 else "#2a6ac8")
                    m.block(0.24, 0.16, 0.5, y=0.07, corner=0.05, color="#1c1c20")
            m.skull(0, 0.5, 0.1, 2.0, rot=180, pitch=-50, color="#e8eef2")
        m.bar((s * 11.5, 6.4, 0.9), (s * 11.5, 5.7, 1.0), 0.03, "#2a2420", seg=3)
        m.turned([(0, 0), (0.24, 0), (0.28, 0.1), (0.24, 0.5), (0.1, 0.62), (0, 0.62)], s * 11.5, 5.1, 1.0, color="#ffd080", seg=8, emit=0.9)
        m.light(s * 11.5, 5.3, 1.3, WARM)


@model(V, "the fair's arch: striped poles, bulbs that run, two clowns who know what is coming", "lamp=1")
def gantry_fairground(m):
    R, W, G = "#c8282a", "#f2ead8", "#e0b030"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            m.block(2.6, 0.7, 2.6, corner=0.3, edge=0.08, color=G, mat="paint")
            for k in range(12):   # a sugar stick
                m.cyl(0.62, 0.45, 0, 0.7 + k * 0.45, 0, color=R if k % 2 else W, seg=18)
            m.tube([(math.cos(k * 0.55) * 0.68, 0.8 + k * 0.17, math.sin(k * 0.55) * 0.68) for k in range(32)], 0.06, G, n=2, seg=5)
            m.turned([(0.6, 0), (1.35, 0.25), (1.35, 0.45), (0.8, 0.5), (0, 0.5)], 0, 6.0, 0, color=G, seg=20, mat="paint")
            m.part("shell", 0, 6.45, 0, rot=180 - 18 * s, pitch=-14, of="head_clown", sx=0.78, sy=0.78, sz=0.78, keep=0.6)
            for k, c in enumerate(("#e03030", "#30a0e0", "#f0c030", "#50c050", "#e060c0")):
                a = k * 1.257
                p = (s * 1.5 + math.cos(a) * 0.55, 6.6 + 0.5 * math.sin(k * 2.2), 1.3 + math.sin(a) * 0.5)
                m.part("sphere", *p, r=0.36, rx=0.36, ry=0.44, rz=0.36, seg=12, color=c, mat="paint")
                m.tube([(p[0], p[1] - 0.42, p[2]), (s * 1.0, 3.6, 1.0)], 0.012, "#e8e4d8", seg=3)
    arc = [(-LEG + 0.9 + k * (2 * LEG - 1.8) / 24, 6.1 + 0.9 * math.sin(k / 24 * math.pi), 0) for k in range(25)]
    for a, b in zip(arc, arc[1:]):
        x = (a[0] + b[0]) / 2
        with m.at(x, (a[1] + b[1]) / 2, 0, roll=math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))):
            m.slab(math.dist(a, b) + 0.03, 0.55, 2.1, color=R if arc.index(a) % 2 else W)
    for z in (-1.15, 1.15):   # the bulbs run
        for part in range(3):
            with m.group("run%d%d" % (part, z > 0)):
                for k in range(part, 72, 3):
                    t = k / 72
                    m.ball(0.1, -LEG + 0.9 + t * (2 * LEG - 1.8), 6.45 + 0.9 * math.sin(t * math.pi), z, color="#ffe090", seg=5, emit=0.95)
            m.move("run%d%d" % (part, z > 0), show=[(0.3 * part, 0.3 * part + 0.3)], period=0.9)
    sign(m, 7.22, 13.6, 1.8, frame="#8a1a1c", check=(R, W))
    lamps(m, 6.1, 1.3, box="#8a1a1c")
    for s in (-1, 1):   # bunting down to the ground
        pts = [(s * (LEG - 0.5), 6.0, 1.4), (s * (LEG - 1.0), 4.2, 3.6), (s * (LEG - 0.6), 3.2, 5.6)]
        m.tube(pts, 0.02, "#e8e4d8", n=4, seg=3)
        for k in range(9):
            t = k / 8
            m.part("cone", s * (LEG - 0.5 - 0.5 * math.sin(t * 3.1)), 5.7 - 2.6 * t, 1.5 + 4.0 * t, pitch=-90, r=0.18, len=0.42, seg=3, color=(R, G, "#2a7ac0", "#3aa050")[k % 4])
        m.light(s * 10.5, 5.7, 1.8, "#ffd080")


@model(V, "the proving ground's arch: two shells that did not go off, a girder in camouflage, a dish that turns", "lamp=1")
def gantry_proving(m):
    O, Y, K_ = "#5c6640", "#e0b020", "#1c1c1e"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            m.turned([(1.0, 0), (1.05, 0.3), (0.98, 0.5), (0.98, 4.2), (1.03, 4.3), (1.03, 4.6), (0.98, 4.7), (0.9, 6.0), (0.62, 7.6), (0.28, 8.7), (0.2, 9.1), (0, 9.15)], color=O, seg=20, mat="paint")
            for y, c in ((1.4, Y), (1.75, K_), (2.1, Y)):
                m.cyl(1.0, 0.28, 0, y, 0, color=c, seg=20)
            m.turned([(0.42, 0), (0.28, 0.9), (0.2, 1.3), (0, 1.35)], 0, 7.85, 0, color="#b8862c", seg=14, mat="metal")
            m.skull(0, 3.35, 1.0, 3.2, rot=180, color="#e8e0c8")
            m.skull(0, 3.35, -1.0, 3.2, color="#e8e0c8")
            for k in range(12):   # sandbags
                a = k * math.pi / 6
                for j in range(2 if k % 3 else 3):
                    m.part("bag", math.cos(a + j * 0.25) * 1.7, 0.03 + j * 0.26, math.sin(a + j * 0.25) * 1.7, rot=-math.degrees(a + j * 0.25) + 90, w=0.85, h=0.3, d=0.45, full=0.8, seg=8, creases=0.3, color=tint("#a08a5c", 0.9 + 0.05 * (k % 4)))
    m.lattice((-LEG + 0.9, 6.0, -0.75), (LEG - 0.9, 6.0, -0.75), 0.35, "#4a5236", n=28, r=0.07)
    m.lattice((-LEG + 0.9, 6.0, 0.75), (LEG - 0.9, 6.0, 0.75), 0.35, "#4a5236", n=28, r=0.07)
    m.part("leaves", -10.4, 6.75, 0, w=4.6, h=0.35, d=2.4, size=0.32, n=150, flat=0.8, color="#6a7044", col2="#3c4428", core=0)
    m.part("leaves", 10.4, 6.75, 0, w=4.6, h=0.35, d=2.4, size=0.32, n=150, flat=0.8, color="#7a7048", col2="#4a4428", core=0)
    sign(m, 6.6, 14.6, 2.0, frame="#4a5236", check=(Y, K_))
    lamps(m, 5.7, 1.35, box="#3a4028")
    with m.at(-9.8, 6.9, 0):   # the dish
        m.cyl(0.16, 0.8, color="#3c4030", seg=8)
        with m.group("dish"):
            m.part("lathe", 0, 1.25, -0.1, pitch=-62, pts=[(0, 0), (0.7, 0.12), (1.25, 0.5), (1.28, 0.5), (0.7, 0.04), (0, -0.06)], seg=20, color="#8a9070")
            m.bar((0, 1.3, -0.1), (0, 1.65, -0.85), 0.04, "#2c2e28")
            m.ball(0.12, 0, 1.68, -0.9, color="#ff4020", seg=8, emit=0.9)
        m.move("dish", at=(0, 0, 0), axis="y", speed=70)
    with m.at(10.0, 6.9, 0):   # a searchlight
        m.cyl(0.4, 0.4, color="#3c4030", seg=10)
        with m.group("beam"):
            m.part("lathe", 0, 0.85, 0, pitch=62, pts=[(0, -0.5), (0.42, -0.45), (0.6, 0.1), (0.62, 0.4), (0.55, 0.4), (0, 0.3)], seg=16, color="#4a5040")
            m.disc(0.54, 0.03, y=1.03, z=0.34, pitch=62, color="#f4f8ff", seg=16, emit=0.95)
        m.move("beam", at=(0, 0, 0), axis="y", swing=50, period=7)
        m.light(0, 1.0, 1.2, COLD)
    for x in (-6, 6):
        spot(m, x, 5.8, 1.2, shine=True)


@model(V, "the manor's arch: gothic stone, gargoyles, torches, the family's G", "lamp=1")
def gantry_estate(m):
    S, G = "#6c6a70", "#d0a83c"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            for w, y0, h, c in ((3.0, 0, 0.6, 0.9), (2.5, 0.6, 0.35, 1.0), (2.1, 0.95, 5.2, 0.95), (2.7, 6.15, 0.4, 1.05)):
                m.block(w, h, w, y=y0, corner=0.06, edge=0.08, color=tint(S, c))
            for q in range(4):
                with m.at(rot=q * 90):
                    m.part("loft", 0, 3.0, -1.05, pitch=-90, pts=[(-0.5, -1.5), (0.5, -1.5), (0.5, 0.9), (0.25, 1.5), (0, 1.8), (-0.25, 1.5), (-0.5, 0.9)], prof=[(0, 0), (0, 0.04)], color=tint(S, 0.55))
                    m.tube([(-0.5, 1.5, -1.12), (-0.5, 3.9, -1.12), (-0.25, 4.5, -1.12), (0, 4.8, -1.12), (0.25, 4.5, -1.12), (0.5, 3.9, -1.12), (0.5, 1.5, -1.12)], 0.06, tint(S, 1.1), seg=5)
                    m.part("cone", -1.15, 7.25, -1.15, pitch=90, r=0.2, len=1.5, seg=4, color=tint(S, 0.85))
            m.part("shell", 0, 6.55, 0.1, rot=180, of="fig_gargoyle", sx=1.75, sy=1.75, sz=1.75, color="#5a585e", keep=0.5)
            for z in (-1, 1):   # torches
                m.bar((-s * 1.1, 4.2, 0.6 * z), (-s * 1.5, 4.7, 0.6 * z), 0.06, "#1c1a1a")
                m.turned([(0, 0), (0.12, 0.05), (0.24, 0.35), (0.2, 0.35), (0, 0.2)], -s * 1.5, 4.7, 0.6 * z, color="#2a2624", seg=10)
            m.vent("fire", -s * 1.5, 5.1, 0.6, r=0.45, rate=9)
            m.part("leaves", s * 0.9, 1.6, 1.0, rx=0.5, ry=1.8, rz=0.3, size=0.17, n=110, color="#263c24", col2="#162416")
    for z in (-0.9, 0.9):
        for up, r in ((0, 0.2), (0.75, 0.13)):   # a pointed arch
            m.tube([(-LEG + 1.0, 5.4 + up, z), (-9.5, 6.1 + up, z), (-4.5, 6.75 + up, z), (0, 7.1 + up, z), (4.5, 6.75 + up, z), (9.5, 6.1 + up, z), (LEG - 1.0, 5.4 + up, z)], r, S, n=3, seg=8)
        for k in range(1, 26):
            x = -LEG + 1.0 + k * (2 * LEG - 2.0) / 26
            y = 5.4 + 1.7 * (1 - (abs(x) / (LEG - 1.0)) ** 1.35)
            m.part("ring", x, y + 0.38, z, pitch=90, r=0.24, thick=0.05, seg=10, color=tint(S, 1.08))
            if k % 3 == 0 and abs(x) > 8:
                m.part("cone", x, y + 1.25, z, pitch=90, r=0.13, len=0.9, seg=4, color=G, mat="metal")
    for x in (-6.0, -2.0, 2.0, 6.0):
        m.slab(0.5, 1.4, 1.9, x=x, y=7.1, color=tint(S, 0.85))
    sign(m, 7.95, 13.6, 2.0, frame="#26242a", check=("#2a282e", G))
    lamps(m, 6.35, 1.35, box="#26242a")
    for s in (-1, 1):   # the crest
        with m.at(s * 9.1, 7.5, 0):
            m.block(2.6, 0.25, 2.6, corner=0.4, color="#26242a")
            m.part("loft", 0, 0.25, 0, pts=[(-0.9, -1.0), (0.9, -1.0), (0.9, 0.1), (0.5, 0.8), (0, 1.15), (-0.5, 0.8), (-0.9, 0.1)], prof=[(0, 0), (0, 0.08), (-0.08, 0.14)], color="#6a1420", mat="paint")
            with m.at(rot=180):
                m.text("G", 0, 0.45, 0, 1.2, G, face="top", bold=0.09)


@model(V, "the underground's arch: a signal bridge with the clock that is never right, enamel signs, cables", "lamp=1")
def gantry_metro(m):
    I, T = "#3c5148", "#d8d4c4"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            m.block(2.2, 1.5, 2.2, corner=0.05, color=T)
            for q in range(4):   # tiles
                with m.at(rot=q * 90):
                    for k in range(1, 4):
                        m.slab(2.24, 0.025, 0.02, y=k * 0.37, z=-1.105, color="#8a8878")
                    for k in range(-2, 3):
                        m.slab(0.025, 1.46, 0.02, x=k * 0.42, y=0.74, z=-1.107, color="#8a8878")
                    m.slab(2.24, 0.18, 0.03, y=1.36, z=-1.11, color="#2a6a8a")
            for x in (-0.55, 0.55):   # riveted iron
                m.slab(0.16, 5.0, 1.3, x=x, y=4.0, color=I)
                for y in range(9):
                    for z in (-0.5, 0.5):
                        m.ball(0.06, x + 0.1 * (1 if x > 0 else -1), 1.9 + y * 0.52, z, color=tint(I, 1.25), seg=5)
            m.slab(1.0, 5.0, 0.12, y=4.0, color=tint(I, 0.85))
            m.block(2.0, 0.3, 2.4, y=6.4, corner=0.05, color=I)
            # the round sign of the station
            m.disc(1.1, 0.14, y=6.95, z=0.2, color="#f0ece0", seg=28)
            m.part("ring", 0, 7.02, 0.2, r=0.95, thick=0.12, seg=28, color="#b02a24")
            m.slab(2.7, 0.16, 0.6, y=7.05, z=0.2, color="#23407a")
            with m.at(0, 7.16, 0.2, rot=180):
                m.text("GRAVES", 0, 0, 0, 0.36, "#f0ece0", face="top", bold=0.09)
    m.lattice((-LEG + 0.8, 6.1, -0.7), (LEG - 0.8, 6.1, -0.7), 0.4, I, n=30, r=0.075)
    m.lattice((-LEG + 0.8, 6.1, 0.7), (LEG - 0.8, 6.1, 0.7), 0.4, I, n=30, r=0.075)
    sign(m, 6.62, 15.2, 2.0, frame="#1c2f5a", check=("#1c2f5a", "#f0ece0"))
    lamps(m, 5.8, 1.35, box="#1c1e20")
    for x, c in ((-9.6, "#ff3020"), (-8.6, "#30e060"), (8.6, "#ffb020"), (9.6, "#ff3020")):   # signals
        m.block(0.62, 1.5, 0.4, x=x, y=4.8, z=0.95, corner=0.2, color="#1a1c1e")
        m.disc(0.2, 0.06, x=x, y=5.95, z=1.18, pitch=90, color=c, seg=12, emit=0.95)
        m.disc(0.2, 0.06, x=x, y=5.4, z=1.18, pitch=90, color="#2a2420", seg=12)
        m.light(x, 5.9, 1.6, c, r=0.05)
    for s in (-1, 1):   # a clock: its hands run
        with m.at(s * 10.6, 6.6, 0):
            m.turned([(0, 0), (1.12, 0), (1.18, 0.12), (1.12, 0.26), (1.0, 0.26), (1.0, 0.2), (0, 0.2)], color="#1c1e20", seg=28)
            m.disc(1.0, 0.03, y=0.21, color="#f6f0dc", seg=28, emit=0.35)
            for k in range(12):
                a = k * math.pi / 6
                m.slab(0.07, 0.02, 0.2, x=math.sin(a) * 0.84, y=0.235, z=-math.cos(a) * 0.84, rot=k * 30, color="#1c1c1e")
            for n, l, w, v_ in (("h%d" % (s > 0), 0.5, 0.1, 24), ("m%d" % (s > 0), 0.8, 0.06, -288)):
                with m.group(n):
                    m.slab(w, 0.03, l, y=0.26, z=-l / 2 + 0.08, color="#1c1c1e" if l < 0.7 else "#b02a24")
                m.move(n, at=(0, 0, 0), axis="y", speed=v_)
    for z in (-1.25, 1.3):
        m.tube([(-LEG, 6.3, z), (-7, 5.75, z), (0, 6.0, z), (7, 5.7, z), (LEG, 6.3, z)], 0.06, "#16181a", n=5, seg=5)
    m.part("shell", -12.2, 6.62, 0.4, rot=70, of="rat_body", sx=1.9, sy=1.9, sz=1.9)
    for x in (-5, 5):
        spot(m, x, 5.7, 1.2, COLD)


@model(V, "the lake's arch: pillars of ice with fish frozen into them, penguins on the beam", "lamp=1")
def gantry_lake(m):
    A, SN = "#8cc4e0", "#eef4f8"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            for k in range(6):   # blocks
                m.block(2.3 - 0.07 * k, 1.0, 2.3 - 0.07 * k, y=k * 1.02, rot=5 * math.sin(k * 2.4 + s), corner=0.12, edge=0.08, color=tint(A, 0.88 + 0.06 * (k % 3)), mat="glass", emit=0.12)
            m.part("dome", 0, 6.1, 0, r=1, rx=1.35, ry=0.7, rz=1.35, seg=16, color=SN)
            m.mound(2.4, 0.7, 0, 0.3, SN, seed=21 + s, rough=0.14)
            # a fish frozen in, on both sides
            for q in (-1, 1):
                with m.at(0, 2.8, q * 1.12, rot=0 if q < 0 else 180, roll=70):
                    m.part("loft", 0, 0, 0.0, pitch=-90, pts=[(-1.1, 0), (-0.5, 0.34), (0.3, 0.3), (0.75, 0.06), (1.15, 0.36), (1.05, 0), (1.15, -0.36), (0.75, -0.06), (0.3, -0.3), (-0.5, -0.34)], prof=[(-0.04, 0), (0, 0.05), (-0.05, 0.1)], color="#e08040")
                    m.disc(0.07, 0.04, x=0.75, y=0.08, z=-0.12, pitch=90, color="#101010", seg=8)
            m.light(0, 3.2, 1.7, "#90d8ff")
    m.block(27.2, 0.75, 2.0, y=6.1, corner=0.2, edge=0.1, color=A, mat="glass", emit=0.12)
    for k in range(56):
        x = -12.6 + k * 0.46
        l = 0.3 + 0.6 * abs(math.sin(k * 1.9)) * abs(math.cos(k * 0.45))
        for z in (0.9, -0.9):
            m.part("cone", x, 6.1 - l / 2, z, pitch=-90, r=0.08, len=l, seg=5, color="#c4e6f6")
    for s in (-1, 1):
        for k in range(3):
            m.part("dome", s * (9.4 + k * 1.5), 6.8, 0, r=1, rx=1.1, ry=0.3 + 0.08 * k, rz=1.05, seg=12, color=SN)
        for k in range(3):   # they watch
            with m.group("p%d%d" % (s > 0, k)):
                m.part("shell", s * (9.2 + k * 1.35), 7.0, 0.15 * math.sin(k * 5), rot=180 + 22 * math.sin(k * 3 + s), of="penguin_body", sx=1.6, sy=1.6, sz=1.6, keep=0.5)
                if k == 1:
                    m.part("shell", s * (9.2 + k * 1.35), 7.0, 0.15 * math.sin(k * 5), rot=180 + 22 * math.sin(k * 3 + s), of="penguin_scarf", sx=1.6, sy=1.6, sz=1.6, color="#c82a2a", keep=0.5)
            m.move("p%d%d" % (s > 0, k), at=(s * (9.2 + k * 1.35), 7.0, 0), axis="z", swing=7, period=1.6 + 0.3 * k, phase=0.3 * k)
    sign(m, 6.86, 14.6, 2.0, frame="#5a8aa8", check=("#2a5a7a", "#f0f6fa"))
    lamps(m, 5.95, 1.25, box="#2a4a60")
    for x in (-7, 7):
        spot(m, x, 6.0, 1.3, COLD)


@model(V, "the airport's arch: a wing on two undercarriages, its engines still running", "lamp=1")
def gantry_airport(m):
    W, R = "#d8dce0", "#c02a24"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):   # the undercarriage
            for x in (-0.62, 0.62):
                for z in (-0.95, 0.95):
                    m.part("tyre", x, 0.85, z, roll=90, r=0.85, w=0.5, hole=0.5, seg=22, wear=0.2, color="#1c1c1e")
                    m.disc(0.42, 0.44, x=x, y=0.85, z=z, roll=90, color="#a8acb0", seg=14)
            m.bar((0, 0.85, -1.1), (0, 0.85, 1.1), 0.2, "#8a8e92")
            m.bar((-0.7, 0.85, -0.95), (0.7, 0.85, -0.95), 0.12, "#8a8e92")
            m.bar((-0.7, 0.85, 0.95), (0.7, 0.85, 0.95), 0.12, "#8a8e92")
            m.bar((0, 0.85, 0), (0, 3.6, 0), 0.2, "#e8eaec", seg=12, mat="metal")
            m.bar((0, 3.2, 0), (0, 6.4, 0), 0.34, W, seg=12)
            m.bar((0, 2.0, 0.2), (0, 5.9, 1.5), 0.1, "#8a8e92")
            m.bar((0, 2.0, -0.2), (-s * 2.6, 6.2, 0), 0.11, "#8a8e92")
            for z in (-1.35, 1.35):   # its doors
                m.slab(1.7, 1.9, 0.08, y=5.0, z=z, roll=0, color=W)
                m.slab(1.7, 0.2, 0.1, y=4.6, z=z, color=R)
            m.block(1.1, 0.4, 0.5, x=0, y=0, z=2.3, corner=0.05, color="#e0b020")   # chocks
    foil = [(-1.75, -0.02), (-1.5, 0.3), (-0.8, 0.52), (0.3, 0.42), (1.5, 0.14), (2.2, 0.0), (1.4, -0.12), (-0.8, -0.22), (-1.5, -0.2)]
    m.side(foil, -LEG - 1.5, LEG + 1.5, y=6.6, color=W, mat="paint")
    for s in (-1, 1):   # the winglets, the lights that blink
        m.part("loft", s * (LEG + 1.5), 6.6, 0, rot=90, pitch=-90, pts=[(-1.4, 0), (1.9, 0), (2.5, 2.2), (1.4, 2.2)], prof=[(-0.05, -0.08), (0, 0), (-0.05, 0.08)], color=R, mat="paint")
        with m.group("nav%d" % (s > 0)):
            m.ball(0.2, s * (LEG + 1.3), 7.1, -1.4, color="#ff3020" if s < 0 else "#30ff50", seg=10, emit=0.95)
        m.move("nav%d" % (s > 0), show=[(0, 0.5)], period=1.0 + 0.1 * (s > 0))
        m.light(s * (LEG + 0.8), 6.4, 1.9, "#ff4030" if s < 0 else "#40ff60")
        with m.at(s * 10.2, 6.35, -1.9):   # an engine
            m.part("lathe", 0, 0, 0, pitch=-90, pts=[(0.8, -1.9), (0.98, -1.4), (1.08, 0.0), (1.12, 0.9), (1.05, 1.15), (0.92, 1.1), (0.86, 0.6), (0, 0.55)], seg=24, color="#c8ccd0", mat="paint")
            m.part("lathe", 0, 0, 0, pitch=-90, pts=[(1.09, 0.2), (1.12, 0.5)], seg=24, color=R)
            m.slab(0.3, 0.9, 2.2, y=0.35, z=1.1, color=W)
            with m.group("fan%d" % (s > 0)):
                for q in range(12):
                    a = q * math.pi / 6
                    m.part("box", math.cos(a) * 0.46, math.sin(a) * 0.46, -0.72, roll=math.degrees(a), pitch=0, w=0.78, h=0.16, d=0.03, round=0, color="#4a4e54" if q % 2 else "#6a6e74")
                m.part("cone", 0, 0, -0.95, r=0.24, len=0.5, seg=12, color="#e8e8e8")
            m.move("fan%d" % (s > 0), at=(0, 0, -0.7), axis="z", speed=640)
    for x in range(-13, 14, 2):   # panel lines, a walkway
        if abs(x) > 8:
            m.slab(0.04, 0.02, 2.4, x=x, y=7.09, z=-0.2, pitch=2, color="#9aa0a6")
    sign(m, 6.98, 15.2, 1.9, frame="#2a3440", check=("#1c1c1e", "#f0c020"), z=0.0)
    lamps(m, 5.95, 2.0)
    for x in (-6, 0, 6):
        m.slab(1.0, 0.4, 0.5, x=x, y=6.25, z=1.2, color="#9aa0a6")
    for x, q in ((-11.6, "NO STEP"), (11.6, "NO GRAVE")):
        with m.at(x, 7.13, 0.5, rot=180):
            m.text(q, 0, 0, 0, 0.55, R, face="top", bold=0.1)
