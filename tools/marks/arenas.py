"""What stands in the middle of the arenas, one for each, after its name. Scenes with `centre 1`: inside the lap, their
front (-z) to the camera."""
from common import *

V = "arenas"


def centre(track, venue, name, box, tall, *more, scale=1.0):
    """Puts it into its arena; scale: larger where the field is."""
    w, d = (float(q) * scale for q in box.split())
    scene(venue, name, "mark 1", "centre 1", "box %g %g" % (w, d), "near 3", "tall %g" % (tall * scale), "put %s x=0 z=0 scale=%g" % (name, scale), *more, track=track, file=V)


def oval(cx, cz, w, d, n=28, y=0.0):
    """A closed way: straights with round ends, w wide, d deep."""
    r, out = d / 2, []
    for k in range(n // 2):
        a = math.pi / 2 - math.pi * k / (n // 2 - 1)
        out.append((cx + w / 2 - r + math.cos(a) * r, y, cz + math.sin(a) * r))
    for k in range(n // 2):
        a = -math.pi / 2 - math.pi * k / (n // 2 - 1)
        out.append((cx - w / 2 + r + math.cos(a) * r, y, cz + math.sin(a) * r))
    return out


def circle(cx, cz, r, n=24, y=0.0, a0=0.0):
    return [(cx + math.cos(a0 + 2 * math.pi * k / n) * r, y, cz + math.sin(a0 + 2 * math.pi * k / n) * r) for k in range(n)]


def way(pts):
    return sum(math.dist(a, b) for a, b in zip(pts, pts[1:] + pts[:1]))


@model(V, "baggage reclaim, 25 x 16 m: a belt that goes round with cases, coffins and one passenger, the board that says it is late", "lamp=1")
def arena_baggage(m):
    m.floor(25, 16, z=8.2, color="#b8b4a8", corner=1.0)
    for x in range(-11, 12, 2):
        m.slab(0.04, 0.02, 15.6, x=x, y=0.09, z=8.2, color="#98948a")
    belt = oval(0, 8.6, 19.0, 8.4, y=0.92)
    m.part("loft", 0, 0.08, 0, pts=[(p[0], p[2]) for p in oval(0, 8.6, 21.0, 10.4)], prof=[(0, 0), (0, 0.55), (-0.1, 0.66)], color="#3a3e44")
    m.tube([(p[0], 0.78, p[2]) for p in oval(0, 8.6, 21.0, 10.4)] + [(10.5 - 5.2, 0.78, 13.8)], 0.09, "#c8ccd0", seg=6)
    L = way(belt)
    n = int(L / 0.82)
    m.move("plates", path=belt, cars=n, gap=L / n, v=1.15, flat=1)
    with m.group("plates"):
        m.part("loft", 0, -0.12, 0, pts=[(-0.95, 0.36), (0, 0.5), (0.95, 0.36), (0.95, -0.4), (0, -0.26), (-0.95, -0.4)], prof=[(0, 0), (0, 0.06)], color="#1e2024")
    # what comes round
    def on(name, first, cars=1, gap=1.0):
        m.move(name, path=belt, cars=cars, gap=gap, first=first, v=1.15, flat=1)
        return m.group(name)
    for i, (c, s, f) in enumerate((("#a83226", 1.0, 0.0), ("#2f5a86", 1.2, 6.5), ("#7a5a34", 0.9, 11.0), ("#3a7a52", 1.1, 17.4), ("#8a3a7a", 1.0, 23.0), ("#c08a2a", 1.15, 31.0), ("#40444a", 1.3, 37.0))):
        with on("case%d" % i, f):
            with m.at(rot=(-20, 14, 80, 33, -60, 8, 75)[i]):
                m.block(1.25 * s, 0.42 * s, 0.85 * s, corner=0.12, edge=0.06, color=c, mat="paint")
                for q in (-0.35, 0.35):
                    m.slab(0.09, 0.44 * s, 0.88 * s, x=q * s, y=0.22 * s, color=tint(c, 0.6))
                m.tube([(-0.2, 0.2 * s, -0.43 * s), (-0.16, 0.2 * s, -0.55 * s), (0.16, 0.2 * s, -0.55 * s), (0.2, 0.2 * s, -0.43 * s)], 0.035, "#1c1c1e", seg=5)
                m.slab(0.24, 0.02, 0.16, x=0.3 * s, y=0.43 * s, z=0.1, rot=20, color="#f0ece0")
    for i, f in enumerate((3.2, 27.0)):
        with on("coffin%d" % i, f):
            m.coffin(0, 0, 0, 1.05, color=("#5a3a24", "#2a2a30")[i], trim=("#c8a040", "#c8ccd0")[i])
    with on("rider", 14.0):   # a passenger, legs crossed, waiting for himself
        m.skeleton(0, -0.1, 0, 1.35, hip=(0, 0.2, 0), neck=(0, 0.72, 0.06), arms=(((-0.42, 0.42, 0.06), (-0.3, 0.12, -0.2)), ((0.42, 0.42, 0.06), (0.3, 0.12, -0.2))),
                   legs=(((-0.4, 0.24, -0.36), (0.1, 0.1, -0.42)), ((0.4, 0.24, -0.36), (-0.1, 0.12, -0.5))), look=(0, 8, 0))
        m.tophat(0, 1.2, 0.05, 1.5)
    # the middle: where it comes from, the board
    m.part("loft", 0, 0.08, 8.6, pts=[(p[0], p[2] - 8.6) for p in oval(0, 8.6, 15.4, 4.8)], prof=[(0, 0), (0, 0.9), (-0.2, 1.05)], color="#5c6068")
    m.gable(5.0, 3.2, 2.2, 3.1, x=-3.6, z=9.0, y=1.0, wall="#7a7e86", roof="#4a4e56", over=0.2)
    m.slab(2.6, 1.5, 0.08, x=-3.6, y=1.85, z=7.36, color="#14161a")
    for k in range(9):
        m.slab(0.25, 1.4, 0.05, x=-4.7 + k * 0.28, y=1.8, z=7.28 - 0.04 * (k % 2), pitch=6, color="#24262a")
    for s in (-1, 1):
        m.bar((3.6 + s * 2.4, 1.0, 9.2), (3.6 + s * 2.4, 4.2, 9.2), 0.12, "#3a3e44")
    with m.at(3.6, 4.1, 8.9, pitch=38):
        m.slab(6.4, 2.6, 0.24, color="#121418")
        m.text("FLIGHT 13", 0, 0.72, -0.16, 0.62, "#ffc040", emit=0.95)
        m.text("LATE", 1.4, -0.4, -0.16, 0.7, "#ff5030", emit=0.95)
        with m.group("late"):
            m.text("1987", -1.5, -0.4, -0.16, 0.7, "#ffc040", emit=0.95)
        m.move("late", show=[(0, 0.8)], period=1.3)
    m.turned([(0, 0), (0.24, 0), (0.26, 0.1), (0.2, 0.42), (0, 0.46)], -3.6, 4.1, 7.6, color="#ffb020", seg=10, emit=0.9)
    m.light(-3.6, 4.4, 7.2, "#ffb040", r=0.03)
    # who waits
    for x, z, a, hat in ((-9.4, 1.6, 200, 0), (-7.8, 1.3, 170, 1), (8.2, 1.4, 190, 0)):
        m.skeleton(x, 0.08, z, 1.5, rot=a, arms=(None, ((0.44, 1.05, 0.1), (0.24, 1.02, -0.2))), look=(20, -6, 4))
        if hat:
            m.tophat(x, 0.08 + 1.86 * 1.5, z + 0.03, 1.55)
    m.block(1.3, 0.8, 0.6, x=9.7, y=0.08, z=1.6, corner=0.1, color="#6a4a86", mat="paint")
    m.board(("UNCLAIMED", "SINCE 1987"), 0.0, 1.5, 1.2, 0.62, lean=40, legs=1, back="#e8b820")
    for x in (-12.0, 12.0):
        m.lamppost(x, 1.0, 5.0, light=COLD)


centre("air_gepaeckband", "airport", "arena_baggage", "26 17", 5, scale=1.15)


@model(V, "a pool for sunbathers who stayed too long, 23 x 17 m: a sun whose rays turn, a thermometer that burst, deckchairs", "lamp=1")
def arena_sunbath(m):
    W = "#f0ead8"
    m.floor(23, 16.4, z=8.6, color="#a87c4c", corner=1.6)
    pool = [(-4.6, -2.6), (1.0, -3.2), (4.8, -2.2), (5.2, 1.0), (2.4, 2.6), (-1.0, 1.8), (-4.4, 2.8), (-5.6, 0.2)]
    m.part("loft", 0.6, 0.06, 5.4, pts=pool, prof=[(0.5, 0), (0.5, 0.2), (0.42, 0.24), (0.1, 0.24)], corner=1.2, color=W)
    m.part("loft", 0.6, 0.22, 5.4, pts=pool, prof=[(0.34, 0), (0.34, 0.1)], corner=1.2, color="#6ab0ac")
    for x, z, r in ((-2.6, 5.0, 40), (3.4, 4.4, -30), (1.6, 6.6, 110)):   # dry: cracks, a rubber ring
        m.tube([(x, 0.33, z), (x + 0.8, 0.33, z + 0.3), (x + 1.1, 0.33, z + 1.0)], 0.03, "#3a5a54", seg=3)
    m.part("ring", 3.0, 0.5, 5.6, r=0.62, thick=0.2, seg=20, color="#f0a0b8")
    m.skeleton(-1.0, 0.26, 5.4, 1.5, rot=25, hip=(0, 0.16, 0), neck=(0, 0.18, 0.52), arms=(((-0.5, 0.12, 0.6), (-0.66, 0.1, 0.9)), ((0.5, 0.12, 0.6), (0.7, 0.1, 0.86))),
               legs=(((-0.2, 0.12, -0.44), (-0.34, 0.06, -0.86)), ((0.24, 0.12, -0.42), (0.4, 0.06, -0.84))), look=(0, 78, 0))
    m.tube([(5.6, 0.3, 6.6), (5.6, 1.2, 6.6), (5.2, 1.35, 6.4), (4.7, 1.2, 6.2), (4.7, 0.3, 6.2)], 0.05, "#d8dce0", n=2, seg=6)
    # the sun: it has seen better days
    with m.at(0, 5.6, 12.6, pitch=38):
        with m.group("rays"):
            for k in range(16):
                a = k * math.pi / 8
                l = 1.9 if k % 2 else 1.35
                with m.at(math.cos(a) * 2.75, math.sin(a) * 2.75, 0, roll=math.degrees(a) - 90):
                    m.part("loft", 0, 0, 0, pitch=-90, pts=[(-0.42, 0), (0.42, 0), (0, l)], prof=[(0, -0.08), (0, 0.08)], color="#ff8a20" if k % 2 else "#ffd040", emit=0.6)
        m.move("rays", at=(0, 0, 0), axis="z", speed=22)
        m.disc(2.7, 0.4, pitch=90, color="#ffc030", seg=36, emit=0.55)
        m.part("ring", 0, 0, -0.2, pitch=90, r=2.6, thick=0.12, seg=36, color="#ff8a20", emit=0.5)
        for s in (-1, 1):   # sunglasses, a grin, a plaster
            m.part("loft", s * 0.95, 0.55, -0.24, pitch=-90, pts=[(-0.72, 0.4), (0.72, 0.4), (0.6, -0.3), (0.1, -0.5), (-0.5, -0.35)], prof=[(0, 0), (0, 0.14)], corner=0.12, color="#101014", mat="glass")
        m.bar((-0.4, 0.8, -0.32), (0.4, 0.8, -0.32), 0.08, "#101014")
        m.tube([(-1.4, -0.6, -0.26), (-0.8, -1.3, -0.26), (0, -1.55, -0.26), (0.8, -1.3, -0.26), (1.4, -0.6, -0.26)], 0.11, "#5a1a10", n=3, seg=6)
        for k in range(-2, 3):
            m.slab(0.34, 0.36, 0.06, x=k * 0.42, y=-1.12 + 0.09 * k * k, z=-0.26, color="#f8f2e0")
    for s in (-1, 1):
        m.bar((s * 1.6, 0, 13.6), (s * 1.0, 4.6, 13.0), 0.16, "#8a5a30")
    # the thermometer
    with m.at(-9.2, 0, 11.0):
        m.block(1.9, 0.4, 1.6, y=0.06, corner=0.2, color="#8a5a30")
        m.part("loft", 0, 4.0, 0, pitch=-90, pts=[(-0.75, -3.4), (0.75, -3.4), (0.75, 3.2), (0.4, 3.6), (-0.4, 3.6), (-0.75, 3.2)], prof=[(0, 0), (0, 0.24)], corner=0.2, color=W)
        m.ball(0.62, 0, 1.2, -0.35, color="#e02818", seg=16, emit=0.4)
        m.bar((0, 1.4, -0.32), (0, 7.4, -0.32), 0.2, "#e02818", emit=0.4)
        for k in range(9):
            m.slab(0.34 if k % 2 else 0.5, 0.06, 0.05, x=0.42, y=2.2 + k * 0.6, z=-0.27, color="#2a2420")
        m.vent("spray", 0, 7.6, -0.3, dir=(0, 4.2, 0), r=0.24, rate=22, color="#ff3020", when=(0, 1.3, 4.0))
        m.text("50", -0.42, 6.2, -0.28, 0.4, "#2a2420")
    # deckchairs, parasols, the guests
    for i, (x, z, a) in enumerate(((-8.2, 3.0, 160), (-8.6, 6.6, 120), (8.4, 3.0, 200), (8.8, 6.6, 235), (7.8, 10.6, 250))):
        with m.at(x, 0.06, z, rot=a):
            c = ("#c83a2a", "#2a7ac0", "#e0a020", "#3a9a5a", "#c84a8a")[i]
            for s in (-1, 1):
                m.bar((s * 0.5, 0.05, 1.2), (s * 0.5, 0.62, -0.9), 0.05, "#a8804a")
                m.bar((s * 0.5, 0.05, -0.9), (s * 0.5, 1.45, 1.1), 0.05, "#a8804a")
            m.part("band", pts=[(0, 0.6, -0.85), (0, 0.38, -0.2), (0, 0.55, 0.35), (0, 1.4, 1.05)], w=0.94, side="1,0,0", n=4, color=c)
            if i != 3:
                m.skeleton(0, 0.36, 0, 1.25, hip=(0, 0.12, 0.05), neck=(0, 0.52, 0.42), arms=(((-0.36, 0.3, 0.3), (-0.3, 0.12, 0.0)), ((0.4, 0.4, 0.2), (0.24, 0.62, 0.06)) if i % 2 else ((0.36, 0.3, 0.3), (0.3, 0.12, 0.0))),
                           legs=(((-0.12, 0.3, -0.36), (-0.12, 0.12, -0.8)), ((0.14, 0.22, -0.4), (0.12, 0.1, -0.84))), look=(0, 40, 0))
            m.bar((0.95, 0, 0.7), (0.95, 2.9, 0.7), 0.05, "#e8e0c8")
            m.part("canvas", 0.95, 2.4, 0.7, r=1.7, r2=0.05, h=0.7, gores=10, sag=0.05, hem=0.12, color=c, col2=W)
    m.board(("LAST GUEST", "AUG 1974"), 0.4, 1.3, 1.1, 0.6, lean=40, legs=1, back="#f0ead8", color="#c83a2a")
    m.part("shell", -5.6, 0.1, 11.8, rot=160, of="vulture_body", sx=1.6, sy=1.6, sz=1.6, keep=0.6)
    m.part("shell", 5.6, 0.1, 12.4, rot=200, of="vulture_body", sx=1.6, sy=1.6, sz=1.6, keep=0.6)


centre("des_sunstroke", "desert", "arena_sunbath", "24 17", 8, scale=1.5)


@model(V, "feeding time, 22 x 18 m: a tank with fins going round, a cage that goes down and comes up, the menu", "lamp=1")
def arena_sharks(m):
    m.round_floor(8.9, 0, 9.2, color="#5c6068", h=0.12, seg=44)
    Z = 9.2
    m.turned([(8.2, 0), (8.2, 1.5), (8.4, 1.55), (8.4, 1.75), (7.7, 1.75), (7.7, 1.2)], 0, 0.1, Z, color="#3c6474", seg=44, mat="paint")
    for k in range(22):
        a = k * 2 * math.pi / 22
        m.bar((math.cos(a) * 8.28, 0.1, Z + math.sin(a) * 8.28), (math.cos(a) * 8.28, 1.6, Z + math.sin(a) * 8.28), 0.07, "#2c4a58", seg=4)
    m.part("disc", 0, 1.42, Z, r=7.75, h=0.05, seg=44, color="#0c4658", mat="paint")
    # fins: three ways round, one against the others
    for i, (r, v_, first, s) in enumerate(((6.4, 3.0, 0, 1.0), (4.6, 2.4, 6, 1.25), (6.9, 3.4, 18, 0.8))):
        name = "shark%d" % i
        m.move(name, path=circle(0, Z, r, 28, 1.46, i) if i != 1 else list(reversed(circle(0, Z, r, 24, 1.46))), v=v_, first=first, flat=1)
        with m.group(name):
            m.side([(-0.62 * s, 0), (0.5 * s, 0), (0.42 * s, 0.95 * s), (0.1 * s, 0.7 * s)], -0.05, 0.05, color="#4a5660")
            m.part("loft", 0, -0.05, 0, pts=[(0, -1.6 * s), (0.42 * s, -0.7 * s), (0.4 * s, 0.4 * s), (0, 1.5 * s), (-0.4 * s, 0.4 * s), (-0.42 * s, -0.7 * s)], prof=[(0, 0), (-0.16 * s, 0.09)], corner=0.2, color="#3a4854")
            m.side([(1.5 * s, 0), (1.95 * s, 0), (1.95 * s, 0.55 * s)], -0.04, 0.04, color="#4a5660")
            for q in (-1, 1):
                m.bar((0, 0.0, 0.9 * s), (q * 0.6 * s, 0.0, 2.2 * s), 0.035, "#6aa0b0", seg=3)
    # one that jumps
    with m.group("jump"):
        with m.at(0, 1.2, Z - 5.0, pitch=50):
            m.part("loft", 0, 0, 0, pts=[(0, -1.9), (0.55, -0.9), (0.6, 0.4), (0.16, 2.0), (-0.16, 2.0), (-0.6, 0.4), (-0.55, -0.9)], prof=[(-0.25, -0.45), (0, -0.05), (-0.1, 0.32), (-0.4, 0.55)], corner=0.25, color="#4a5a66", col2="#d8dcd8")
            m.side([(-0.3, 0.4), (0.6, 0.4), (0.5, 1.2)], -0.05, 0.05, color="#4a5660")
            m.part("loft", 0, -0.24, -1.05, pts=[(-0.36, 0.5), (0, -0.5), (0.36, 0.5)], prof=[(0, -0.24), (0, 0.06)], color="#8a1a1c")
            for q in range(-3, 4):
                m.part("cone", q * 0.09, -0.1, -1.4 + abs(q) * 0.16, pitch=-90, r=0.05, len=0.2, seg=4, color="#f8f4e8")
            m.side([(1.8, -0.3), (2.5, -0.9), (2.3, 0), (2.6, 1.0), (1.8, 0.3)], -0.05, 0.05, color="#4a5660")
    m.move("jump", dir=(0, 1, 0), slide=[(0, -3.4), (3.4, -3.4), (3.8, 0.6), (4.2, 1.0), (4.8, -3.4), (9, -3.4)], show=[(3.4, 4.8)])
    m.vent("spray", 0, 1.5, Z - 4.6, dir=(0, 4.5, -0.6), r=0.35, rate=40, when=(3.4, 3.9, 9))
    m.vent("spray", 0, 1.5, Z - 5.2, dir=(0, 3.6, 0.5), r=0.4, rate=40, when=(4.7, 5.2, 9))
    # the davit with its cage: a diver in it, less of him each time
    m.block(2.0, 0.5, 2.0, x=9.6, y=0.1, z=Z + 3, corner=0.1, color="#c8a020")
    m.bar((9.6, 0.5, Z + 3), (9.6, 7.0, Z + 3), 0.26, "#e0b020", seg=10)
    m.tube([(9.6, 6.8, Z + 3), (8.6, 7.8, Z + 2.6), (2.2, 7.2, Z + 0.7)], 0.2, "#e0b020", n=3, seg=8)
    m.bar((9.6, 4.2, Z + 3), (6.0, 7.5, Z + 1.8), 0.09, "#c89a1a")
    with m.group("cage"):
        X, Y, C = 2.2, 3.2, Z + 0.7
        m.bar((X, Y + 2.4, C), (X, 7.1, C), 0.035, "#1c1c1e", seg=4)
        for y in (0, 1.2, 2.3):
            m.part("ring", X, Y + y, C, r=0.95, thick=0.06, seg=18, color="#8a9298")
        for k in range(12):
            a = k * math.pi / 6
            m.bar((X + math.cos(a) * 0.95, Y, C + math.sin(a) * 0.95), (X + math.cos(a) * 0.95, Y + 2.3, C + math.sin(a) * 0.95), 0.035, "#8a9298", seg=4)
            m.bar((X + math.cos(a) * 0.95, Y + 2.3, C + math.sin(a) * 0.95), (X, Y + 2.7, C), 0.03, "#8a9298", seg=4)
        m.skeleton(X, Y, C, 1.2, rot=180, arms=(((-0.5, 1.5, 0), (-0.6, 1.8, -0.1)), None))
        m.part("ring", X, Y + 1.98, C - 0.18, pitch=90, r=0.16, thick=0.04, seg=12, color="#20c0c8")
    m.move("cage", dir=(0, 1, 0), slide=[(0, 0), (2, 0), (6, -3.0), (11, -3.0), (15, 0)])
    m.vent("bubble", 2.2, 1.5, Z + 0.7, r=0.4, rate=10, when=(5.5, 12, 15))
    # the pier with the buckets, the menu
    for k in range(6):
        m.slab(1.7, 0.1, 0.4, x=-6.4, y=1.9, z=Z - 7.4 + k * 0.46, color=tint("#8a6a44", 0.9 + 0.05 * (k % 3)))
    m.stairs(1.6, 6, 0.3, 0.32, x=-6.4, z=0.2, color="#7a5a38")
    for x, z in ((-6.8, 2.6), (-6.0, 3.0)):
        m.turned([(0, 0), (0.24, 0), (0.32, 0.5), (0.29, 0.5), (0, 0.4)], x, 1.95, z, color="#9aa0a6", seg=12, mat="metal")
        m.part("sphere", x, 2.42, z, r=0.2, rx=0.26, ry=0.12, rz=0.24, seg=8, color="#a83a3a")
    m.board(("FEEDING TIME", "ALL DAY"), 5.6, 1.6, 0.7, 0.62, lean=40, legs=1, back="#e8e0d0", color="#a8281e")
    m.board("PLEASE DO NOT FEED THE HANDS", -1.6, 0.9, 0.5, 0.34, lean=45, legs=1, back="#e0b020", w=8.6)
    for x, z in ((-10.0, 3.0), (10.2, 4.0)):
        m.lamppost(x, z, 5.4, light=COLD)


centre("dock_fishfood", "docks", "arena_sharks", "22 18.6", 7)


@model(V, "the car park that never gives one back, 20 x 15 m: cars going up and down on a chain, a barrier, a till", "lamp=1")
def arena_parking(m):
    m.floor(20, 15, z=7.6, color="#4c4e54", corner=0.6)
    for k in range(5):
        m.slab(0.12, 0.02, 4.2, x=-8.6 + k * 2.7, y=0.1, z=3.2, color="#d8d8d0")
    X, Z = 2.4, 10.4
    # the frame of the paternoster
    for x in (-3.4, 3.4):
        for z in (-3.0, 3.0):
            m.lattice((X + x, 0, Z + z), (X + x, 11.2, Z + z), 0.2, "#e0a020", n=16, r=0.07, thin=0.035)
        m.lattice((X + x, 11.2, Z - 3.0), (X + x, 11.2, Z + 3.0), 0.2, "#e0a020", n=8, r=0.07, thin=0.035)
    for z in (-3.0, 3.0):
        m.lattice((X - 3.4, 11.2, Z + z), (X + 3.4, 11.2, Z + z), 0.2, "#e0a020", n=8, r=0.07, thin=0.035)
    for y, r in ((9.7, 1.7), (2.1, 1.7)):
        for z in (-2.9, 2.9):
            n = "wheel%d%d" % (y > 5, z > 0)
            with m.group(n):
                m.part("ring", X, y, Z + z, pitch=90, r=r, thick=0.1, seg=26, color="#8a8e92")
                for q in range(6):
                    a = q * math.pi / 3
                    m.bar((X, y, Z + z), (X + math.cos(a) * r, y + math.sin(a) * r, Z + z), 0.06, "#8a8e92", seg=4)
            m.move(n, at=(X, y, Z + z), axis="z", speed=17)
    loop = [(X + 1.9, 2.1, Z), (X + 1.9, 9.7, Z), (X + 1.34, 11.04, Z), (X, 11.6, Z), (X - 1.34, 11.04, Z), (X - 1.9, 9.7, Z), (X - 1.9, 2.1, Z), (X - 1.34, 0.8, Z), (X, 0.3, Z), (X + 1.34, 0.8, Z)]
    L = way(loop)
    cars = (("shell_sedan", "#a83226"), ("shell_hatch", "#3a7a9a"), ("shell_wagon", "#c8a030"), ("shell_flat", "#5a8a4a"), ("shell_hearse", "#1c1c22"), ("shell_sedan", "#8a5a8a"), ("shell_hatch", "#d8d4c8"))
    for i, (shape, c) in enumerate(cars):
        n = "bay%d" % i
        p = [(q[0], q[1], q[2]) for q in loop]
        # they hang level: small steps up and down instead of a way that turns them
        k, keys, at = 0, [], 0.0
        for j in range(len(loop)):
            keys.append((at, loop[j]))
            at += math.dist(loop[j], loop[(j + 1) % len(loop)]) / 0.5
        T = L / 0.5
        off = T * i / len(cars)

        def where(t):
            t %= T
            for (t0, a), (t1, b) in zip(keys, keys[1:] + [(T, loop[0])]):
                if t0 <= t <= t1:
                    f = (t - t0) / (t1 - t0)
                    return tuple(a[q] + (b[q] - a[q]) * f for q in range(3))
        steps = [T * q / 40 for q in range(41)]
        base = where(off)
        m.move(n + "y", dir=(0, 1, 0), slide=[(t, round(where(t + off)[1] - base[1], 2)) for t in steps])
        m.move(n, on=n + "y", dir=(1, 0, 0), slide=[(t, round(where(t + off)[0] - base[0], 2)) for t in steps])
        with m.group(n):
            m.slab(2.3, 0.1, 5.2, x=base[0], y=base[1] - 0.06, z=Z, color="#6a6e74")
            for z in (-2.7, 2.7):
                m.bar((base[0], base[1] + 1.55, Z + z), (base[0] - 1.1, base[1], Z + z), 0.05, "#4a4e54", seg=4)
                m.bar((base[0], base[1] + 1.55, Z + z), (base[0] + 1.1, base[1], Z + z), 0.05, "#4a4e54", seg=4)
            m.part("shell", base[0], base[1], Z, of=shape, color=c, sx=0.86, sy=0.86, sz=0.86 if i != 4 else 0.8, keep=0.35, dent=0.03, rust=0.1 * (i % 3), seed=i + 1)
    # its sign, the till, the barrier
    with m.at(X, 12.6, Z - 3.2, pitch=30):
        m.slab(6.6, 2.0, 0.2, color="#1c3a8a")
        m.text("P", 2.4, 0, -0.14, 1.5, "#f4f4f0", emit=0.9, bold=0.11)
        m.text("FULL", -0.9, 0, -0.14, 1.1, "#ff4030", emit=0.95)
    m.block(2.2, 2.3, 1.8, x=-6.4, y=0.08, z=9.6, corner=0.15, color="#c8c4b8")
    m.slab(1.6, 1.0, 0.06, x=-6.4, y=1.55, z=8.68, color="#ffe0a0", emit=0.6)
    m.block(2.6, 0.2, 2.2, x=-6.4, y=2.4, z=9.6, corner=0.15, color="#1c3a8a")
    m.skeleton(-6.4, 0.6, 9.4, 1.1, look=(10, 0, 0))
    m.light(-6.4, 1.8, 7.9, WARM, r=0.03)
    m.block(0.5, 1.2, 0.5, x=-4.2, y=0.08, z=6.4, corner=0.08, color="#e0b020")
    with m.group("bar"):
        for k in range(8):
            m.slab(0.62, 0.16, 0.1, x=-4.2 - 0.3 - k * 0.62, y=1.15, z=6.4, color="#c8281e" if k % 2 else "#f0ece0")
    m.move("bar", at=(-4.2, 1.15, 6.4), axis="z", turn=[(0, 0), (4, 0), (4.8, -14), (5.4, 0), (5.9, -9), (6.3, 0), (9, 0)])
    m.part("shell", -6.3, 0.09, 3.6, rot=180, of="shell_sedan", color="#6a7a58", dent=0.05, rust=0.5, keep=0.5, seed=9, lights=0)
    m.skeleton(-5.0, 0.08, 3.2, 1.4, rot=20, arms=(None, ((0.46, 1.5, 0), (0.56, 1.82, -0.16))))
    m.board(("FIRST HOUR 2 $", "THEN: YOUR CAR"), 2.4, 1.5, 0.9, 0.55, lean=40, legs=1, back="#e0b020")
    for x in (-9.4, 9.4):
        m.lamppost(x, 1.0, 5.4, light=COLD)


centre("dwn_park", "downtown", "arena_parking", "21 16", 12, scale=1.2)
