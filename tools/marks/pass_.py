"""The mountain pass's landmarks: the dam, the hotel at the last bend, the glass coffin with the seven dwarfs, the ski
jump; the cable car across the road and the windmills with scythes for wings."""
from common import *

V = "pass"
SNOW, ROCK, STONE, PINEW = "#eef2f6", "#6c6a68", "#8a8680", "#6a4428"


def crag(m, x, z, rx, h, rz, seed=1, y=-0.2):
    """A block of rock with snow on it."""
    m.part("rock", x, y, z, rx=rx, ry=h, rz=rz, rough=0.28, cuts=5, split=3, seed=seed, color=ROCK, top=SNOW)


def fir(m, x, z, h=5.0, seed=1):
    m.bar((x, 0, z), (x, h * 0.3, z), 0.14 * h / 5, "#4a3626")
    for k in range(4):
        m.turned([(0.26 * h * (1 - k * 0.21), h * (0.14 + 0.2 * k)), (0.1 * h * (1 - k * 0.2), h * (0.24 + 0.2 * k)), (0, h * (0.42 + 0.195 * k))],
                 x, 0, z, color=("#2c4a34", "#33543a")[k % 2], seg=9, ribs=9, rib=0.1, rot=17 * k + seed * 13)
        m.turned([(0.17 * h * (1 - k * 0.21), h * (0.205 + 0.2 * k)), (0, h * (0.435 + 0.195 * k))], x, 0.02, z, color=SNOW, seg=9, ribs=9, rib=0.16, rot=17 * k + seed * 13)


@model(V, "a dam, 34 x 21 m: a concrete arch with a lake of ice behind it, sluices roaring, a crack someone has plastered over", "lamp=1")
def mark_dam(m):
    CONC, H = "#a4a29c", 10.0
    m.floor(32, 9, z=5.0, color="#7e7a74", h=0.05, corner=2.0)
    m.part("loft", 0, 0.03, 4.6, pts=[(-6, -4.4), (6, -4.4), (8, 0), (7, 3.6), (-7, 3.6), (-8, 0)], prof=[(0, 0), (0, 0.05)], color="#2a5668", mat="water", corner=1.5)
    n = 12
    R = 26.0
    span = 62.0
    for k in range(n):   # the arch bows towards the lake; a lake slab behind every piece
        a0, a1 = (math.radians(-span / 2 + span * (k + q) / n) for q in (0, 1))
        am = (a0 + a1) / 2
        x, z = R * math.sin(am), 10.8 + R * (math.cos(am) - math.cos(math.radians(span / 2)))
        w = R * (a1 - a0) * 1.03
        with m.at(x, 0, z, rot=-math.degrees(am)):
            m.part("loft", pts=rect(w + 1.0, 3.6), prof=[(0, 0), (-0.5, H - 1.0), (-0.5, H)], color=("#a4a29c", "#9c9a94")[k % 2])
            m.slab(w, 0.16, 3.0, y=H + 0.06, color="#5c5a58")
            m.slab(w, 0.7, 0.24, y=H + 0.4, z=-1.4, color=CONC)
            m.slab(w, 0.7, 0.24, y=H + 0.4, z=1.4, color=CONC)
            m.slab(0.16, 0.03, 0.9, y=H + 0.16, color="#e8e4d8")
            for h in (3.0, 6.2):
                m.slab(w, 0.1, 0.06, y=h, z=-1.76 + 0.052 * h, color="#86847e")
            if k % 2 == 0:
                m.lamppost(0, -1.1, 3.0)
        back = 21.4
        m.slab(w * 1.02, 0.2, back - z, x=x, y=H - 1.2, z=(back + z) / 2, color="#3a7088", mat="water")
    r = random.Random(5)
    for k in range(16):   # floes, a boat frozen in
        x, z = r.uniform(-11, 11), r.uniform(17.8, 20.6)
        m.part("loft", x, H - 1.1, z, pts=blob5(r, r.uniform(0.6, 1.5)), prof=[(0, 0), (0, 0.14)], color=SNOW)
    for s in (-1, 1):
        crag(m, 15.0 * s, 14.6, 4.2, 12.4, 7.0, 3 + s)
        crag(m, 13.2 * s, 9.6, 3.0, 7.0, 3.0, 8 + s)
        crag(m, 11.6 * s, 21.2, 4.4, 12.6, 2.2, 12 + s)
        crag(m, 4.4 * s, 21.8, 5.0, 11.6 + s, 1.9, 31 + s)
    for k, x in enumerate((-4.6, 0.0, 4.6)):   # the sluices: gates, water that shoots out
        z = 10.8 + R * (math.cos(math.asin(x / R)) - math.cos(math.radians(span / 2))) - 1.65
        m.slab(2.4, 2.2, 0.5, x=x, y=2.2, z=z - 0.1, color="#4a5258")
        m.disc(0.8, 0.5, x=x, y=2.2, z=z - 0.4, pitch=90, color="#22282c", seg=16)
        m.part("loft", x, 0.08, z - 2.0, pts=[(-0.7, -1.9), (0.7, -1.9), (0.55, 1.7), (-0.55, 1.7)], prof=[(0, 0), (0, 0.5), (-0.2, 0.7)], color="#c8dce4")
        m.vent("spray", x, 2.2, z - 0.7, dir=(0, 1.0, -6.5), rate=26, r=0.6, wide=0.5)
        m.vent("steam", x, 0.5, z - 4.0, rate=4, r=1.4, wide=1.0, alpha=0.4)
    # the crack: a black zigzag, plaster over it, a leak
    zc = 10.8 + R * (math.cos(math.asin(8.4 / R)) - math.cos(math.radians(span / 2))) - 1.5
    m.tube([(8.2, 9.2, zc - 0.05), (8.7, 8.0, zc - 0.15), (8.0, 6.9, zc - 0.2), (8.8, 5.6, zc - 0.28), (8.3, 4.4, zc - 0.35)], 0.09, "#1c1a18", n=1, seg=4)
    for y, a in ((8.0, 35), (6.4, -35)):
        for q in (0, 90):
            m.slab(2.2, 0.55, 0.08, x=8.4, y=y, z=zc - 0.32 - (8 - y) * 0.06, roll=a + q, color="#e8c8a0")
    m.vent("spray", 8.3, 4.6, zc - 0.5, dir=(0.4, 0.8, -3.4), rate=14, r=0.25)
    # the power house, its insulators, the board
    m.gable(6.0, 3.4, 3.0, 4.6, x=-11.6, z=4.8, wall="#b8b09c", roof="#4a4c50", over=0.35)
    m.slab(6.4, 0.16, 1.7, x=-11.6, y=4.1, z=3.9, pitch=-38, color=SNOW)
    for k in range(3):
        m.pane(1.0, 1.4, -13.4 + 1.8 * k, 1.6, 3.06)
    for k in range(3):
        m.turned([(0.2, 0), (0.1, 0.2), (0.24, 0.3), (0.1, 0.45), (0.24, 0.55), (0.1, 0.7), (0.05, 1.0)], 9.4 + 1.2 * k, 0.8, 5.6, color="#8a4a2a", seg=8)
        m.slab(0.8, 0.8, 0.8, x=9.4 + 1.2 * k, y=0.4, z=5.6, color="#6a6e70")
    m.board("STILL HOLDING", 10.0, 1.5, 1.8, 0.62, lean=40, legs=1, back="#2a5a3a", color="#f0ece0")
    m.light(0, 3.0, 3.6, "#c8dcf0")


def blob5(r, s):
    return [(math.cos(a * 1.05) * s * r.uniform(0.7, 1.0), math.sin(a * 1.05) * s * r.uniform(0.7, 1.0)) for a in range(6)]


scene(V, "mark_pas_dam", "mark 1", "box 35 23", "near 2", "tall 12", "put mark_dam x=0 z=0", "put fig_worker x=8 z=4 rot=170", track="pas_serpentin")


@model(V, "the mountain hotel at the last bend, 28 x 18 m: balconies, snow on its roof, a terrace, a hot tub whose guests have stayed too long", "lamp=1")
def mark_hotel(m):
    X, Z = -2.6, 11.4
    WALL, DARKW = "#e8dcc0", "#5a3822"
    m.floor(28, 17, z=8.8, color="#d8dde2", h=0.07, corner=2.5)
    m.slab(16.4, 1.0, 9.4, x=X, y=0.5, z=Z, color=STONE)
    m.slab(16, 3.0, 9, x=X, y=2.4, z=Z, color=WALL)
    m.slab(16.1, 5.2, 9.1, x=X, y=6.4, z=Z, color=PINEW)
    with m.at(X, 0, Z, rot=90):   # its gable looks at the road
        m.gable(9.0, 16.0, 9.0, 13.6, wall=PINEW, roof="#4a3a30", over=0.01)
    for s in (-1, 1):   # the snow on both slopes, thick at the eaves
        a = math.degrees(math.atan2(4.6, 8.0))
        m.slab(10.6, 0.5, 11.0, x=X + 4.7 * s, y=11.4 + 0.0, z=Z - 0.4, roll=-a * s, color=SNOW)
        m.slab(10.9, 0.16, 11.3, x=X + 4.75 * s, y=11.08, z=Z - 0.4, roll=-a * s, color=DARKW)
    F = Z - 4.5
    for f, y in enumerate((1.4, 4.0, 6.6)):
        n = 6
        for k in range(n):
            x = X - 6.6 + k * 2.64
            m.pane(1.2, 1.4, x, y + 1.1, F - 0.08)
            for s in (-1, 1):
                m.slab(0.4, 1.5, 0.08, x=x + 0.86 * s, y=y + 1.1, z=F - 0.1, color="#a8302a" if f else "#3a5a3a")
        if f:
            m.slab(16.6, 0.2, 1.5, x=X, y=y, z=F - 0.75, color=DARKW)
            m.railing([(X - 8.2, y, F - 1.45), (X + 8.2, y, F - 1.45)], 0.9, DARKW, every=0.55, r=0.05)
            for k in range(5):
                m.slab(1.9, 0.3, 0.3, x=X - 6.4 + 3.2 * k, y=y + 0.75, z=F - 1.6, color="#5a3a24")
                for q in range(5):
                    m.part("sphere", X - 7.1 + 3.2 * k + 0.36 * q, y + 0.95, F - 1.65, r=0.15, seg=5, color=("#d83040", "#e8e0e8")[q % 2])
    m.pane(1.6, 1.6, X, 10.4, F - 0.08)
    m.part("loft", X, 8.9, F - 0.2, pitch=-90, pts=[(-5.6, -0.6), (5.6, -0.6), (5.6, 0.6), (-5.6, 0.6)], prof=[(-0.05, 0), (0, 0.14)], color=DARKW)
    m.text("ZUR LETZTEN KEHRE", X, 8.9, F - 0.38, 0.72, "#ffd890", emit=0.85)
    m.slab(1.6, 2.4, 0.1, x=X, y=2.2, z=F - 0.1, color="#4a2818")
    m.stairs(2.6, 4, 0.26, 0.4, x=X, y=0, z=F - 1.8, color=STONE)
    for x in (X - 3.6, X + 4.4):
        m.block(1.1, 2.6, 1.1, x=x, y=11.6, z=Z + 1.2, color=STONE)
        m.slab(1.4, 0.24, 1.4, x=x, y=14.3, z=Z + 1.2, color=SNOW)
        m.vent("smoke", x, 14.6, Z + 1.2, rate=2.6, r=0.9, color="#d0d4d8", alpha=0.5)
    # antlers over the door: a stag's skull
    m.part("shell", X, 3.75, F - 0.3, of="skull_horned", keep=0.4, sx=1.7, sy=1.7, sz=1.7)
    # the terrace with tables, the hot tub, the shuttle
    for x, c in ((-13.2, "#c83a2a"), (4.0, "#2a6a9a"), (-9.4, "#d8a030")):
        z = 3.0 if x != -9.4 else 1.8
        m.disc(0.8, 0.08, x=x, y=0.8, z=z, color="#8a6a44", seg=14)
        m.bar((x, 0, z), (x, 2.7, z), 0.05, "#c8ccd0", seg=5)
        m.part("canvas", x, 2.3, z, r=1.7, r2=0.1, h=0.6, gores=8, sag=0.05, hem=0.12, color=c, col2="#f0ece0")
        for q, a, b in ring(3, 1.25, 20):
            m.slab(0.45, 0.08, 0.45, x=x + q, y=0.48, z=z + a, color="#6a4a2c")
    with m.at(9.6, 0, 4.2):
        m.turned([(2.1, 0), (2.1, 1.0), (1.85, 1.05), (1.8, 0.75)], color=PINEW, seg=20, ribs=20, rib=0.03)
        m.disc(1.82, 0.05, y=0.78, color="#4aa0b8", seg=20, mat="water")
        for x, z, a in ring(4, 1.35, 20):
            m.part("shell", x, 0.92, z, of="skull_bone", keep=0.4, sx=1.7, sy=1.7, sz=1.7, rot=90 - a)
            m.turned([(0.24, 0.7), (0.2, 0.95), (0, 1.0)], x, 0, z, color=BONE, seg=7)
        m.tophat(1.35 * math.cos(math.radians(20)), 1.28, 1.35 * math.sin(math.radians(20)), 0.75)
        m.vent("steam", 0, 1.0, 0, rate=5, r=1.0, wide=1.2, alpha=0.5)
        m.light(0, 1.6, -2.2)
    m.part("shell", 9.4, 0.07, 9.6, of="shell_hearse", color="#1a1a1e", rot=68, lights=1, seed=3)
    m.slab(2.4, 0.14, 1.2, x=9.4, y=1.72, z=9.6, rot=68, color=SNOW)
    m.board(("SHUTTLE", "ONE WAY"), 12.4, 1.5, 7.4, 0.5, lean=40, legs=1, back="#2a3a6a", color="#f0ece0")
    for k in range(6):   # skis in their rack
        m.slab(0.12, 1.8, 0.05, x=X + 2.4 + 0.3 * k, y=1.0, z=F - 2.4, pitch=14, color=("#d83a2a", "#e8c030", "#2a7ab0")[k % 3])
    for x, z, h in ((-13.2, 15.4, 6.5), (-13.6, 11.0, 5.0), (8.8, 15.8, 6.8), (12.6, 14.0, 5.6)):
        fir(m, x, z, h, int(h * 3))
    for x in (-6.4, 1.2):
        m.lamppost(x, 1.2, 3.8)
    m.light(X, 3.0, F - 2.6)


scene(V, "mark_pas_hotel", "mark 1", "box 29 18", "near 2", "tall 13", "put mark_hotel x=0 z=0", "put fig_undertaker x=-2.4 z=3.6 rot=10", track="pas_frost")


@model(V, "a glade with a glass coffin, 21 x 16 m: seven dwarfs keep watch, one of them has dozed off; a mirror, an apple with a bite", "lamp=1")
def mark_glasscoffin(m):
    G = "#d8b040"
    m.floor(20, 15, z=8, color="#e2e8ee", h=0.06, corner=5.0)
    m.part("rock", 0, -0.1, 8.4, rx=4.4, ry=1.8, rz=3.2, rough=0.12, cuts=0, split=3, seed=4, color=ROCK, top=SNOW)
    with m.at(0, 1.6, 8.4, rot=90):
        o = [(-0.24, -1.1), (0.24, -1.1), (0.42, 0.45), (0.26, 1.1), (-0.26, 1.1), (-0.42, 0.45)]
        o = [(a * 2.5, b * 2.5) for a, b in o]
        m.part("loft", pts=o, prof=[(0.12, 0), (0.05, 0.2), (0, 0.3), (0, 0.42)], color=G, mat="metal")
        m.part("loft", 0, 0.4, 0, pts=o, prof=[(-0.12, 0), (-0.12, 0.12)], color="#a8182a")
        for k in range(6):   # the panes are only their edges and a few glints
            a, b = o[k], o[(k + 1) % 6]
            m.bar((a[0], 0.4, a[1]), (a[0] * 0.9, 1.7, a[1] * 0.96), 0.05, G, seg=4)
            m.bar((a[0] * 0.9, 1.7, a[1] * 0.96), (b[0] * 0.9, 1.7, b[1] * 0.96), 0.05, G, seg=4)
            q = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
            m.bar((q[0] * 0.98 - 0.1, 0.8, q[1] * 0.98 - 0.1), (q[0] * 0.95 + 0.12, 1.35, q[1] * 0.95 + 0.12), 0.025, "#d8f0ff", seg=3, emit=0.5)
        # she sleeps: a blue bodice, a yellow skirt, black hair with a red bow
        m.part("loft", 0, 0.5, -1.3, pts=[(-0.62, -1.2), (0.62, -1.2), (0.36, 1.2), (-0.36, 1.2)], prof=[(0, 0), (-0.04, 0.26), (-0.2, 0.42)], color="#e8c030")
        m.part("loft", 0, 0.5, 0.45, pts=[(-0.36, -0.6), (0.36, -0.6), (0.44, 0.5), (-0.44, 0.5)], prof=[(0, 0), (-0.05, 0.3), (-0.16, 0.42)], color="#2a4a9a")
        for s in (-1, 1):
            m.ball(0.2, 0.44 * s, 0.78, 0.8, color="#d83040", seg=8)
            m.tube([(0.46 * s, 0.78, 0.75), (0.44 * s, 0.9, 0.2), (0.06 * s, 0.98, 0.1)], 0.09, "#f0d8c8", n=2, seg=5)
        m.ball(0.3, 0, 0.86, 1.5, color="#f0d8c8", seg=12)
        m.ball(0.4, 0, 0.78, 1.7, color="#181418", seg=12, ry=0.3)
        m.slab(0.4, 0.06, 0.16, y=1.12, z=1.78, color="#d83040")
        m.part("cushion", 0, 0.52, 1.8, w=1.0, d=0.8, h=0.3, color="#f0ece4")
        m.light(0, 1.9, 0, "#d8ecff")
        m.vent("glow", 0, 1.0, 0, r=9.0, color="#bfe0ff")
    # the seven: scale 1.6, their caps in seven colours
    caps = ("#c82a2a", "#e0a020", "#3a7a3a", "#2a5aa0", "#8a3a8a", "#d86a2a", "#2a8a8a")
    for k in range(7):
        a = math.radians(-22 - 136 * k / 6)
        x, z = 6.0 * math.cos(a), 8.6 + 5.4 * math.sin(a)
        kind = ("gnome_lantern", "gnome_spade", "gnome_salute", "gnome_lantern", "gnome_salute", "gnome_spade", "gnome_lantern")[k]
        rot = math.degrees(math.atan2(-x, 8.6 - z)) + 180
        m.part("shell", x, 0.06, z, of=kind, keep=0.3, color=("#6a4a2a", "#4a5a6a", "#7a3a2a")[k % 3], col2=caps[k], col3="#5a4630", sx=1.8, sy=1.8, sz=1.8, rot=rot)
        if k in (0, 3, 6):
            m.light(x * 1.05, 1.0, z - 0.2, "#ffc070")
    # the mirror that knows better, the apple
    with m.at(-7.8, 0, 11.6, rot=-24):
        m.part("loft", 0, 0.4, 0, pitch=-90, pts=[(-1.0, 0), (1.0, 0), (1.3, 1.4), (1.0, 2.8), (0, 3.4), (-1.0, 2.8), (-1.3, 1.4)], prof=[(0.12, -0.1), (0.12, 0.08), (0, 0.16)], color=G, mat="metal")
        m.part("loft", 0, 0.4, -0.17, pitch=-90, pts=[(-0.85, 0.15), (0.85, 0.15), (1.1, 1.4), (0.85, 2.65), (0, 3.15), (-0.85, 2.65), (-1.1, 1.4)], prof=[(0, 0), (0, 0.03)], color="#5a7a90", emit=0.35)
        m.text("NOT YOU", 0, 2.1, -0.24, 0.34, "#e8f6ff", emit=0.8)
        for s in (-1, 1):
            m.bar((0.9 * s, 0, 0.1), (0.9 * s, 0.6, 0.1), 0.12, G)
    with m.at(5.6, 0, 1.6):
        m.turned([(0, 0.14), (0.4, 0), (0.85, 0.35), (1.0, 0.95), (0.8, 1.45), (0.3, 1.55), (0, 1.4)], color="#c81a20", seg=18, mat="paint")
        m.ball(0.5, -0.62, 1.05, -0.55, color="#f4ecd0", seg=10)
        m.tube([(0, 1.4, 0), (0.05, 1.7, 0), (0.2, 1.95, 0)], 0.06, "#4a3020", n=2, seg=5)
        m.part("loft", 0.5, 1.9, 0, pts=[(-0.4, 0), (0, -0.2), (0.45, 0), (0, 0.2)], prof=[(0, 0), (0, 0.04)], roll=18, color="#3a8a3a")
    # the way into their mine, a truck of gold
    with m.at(7.4, 0, 12.6, rot=24):
        crag(m, 0, 1.6, 2.8, 3.6, 1.8, 17)
        for s in (-1, 1):
            m.slab(0.3, 2.2, 0.3, x=0.9 * s, y=1.1, z=-0.3, color=PINEW)
        m.slab(2.4, 0.34, 0.36, y=2.3, z=-0.3, color=PINEW)
        m.slab(1.6, 2.1, 0.1, y=1.05, z=0.0, color="#0c0a08")
        for s in (-1, 1):
            m.slab(0.07, 0.08, 3.6, x=0.45 * s, y=0.12, z=-2.0, color="#8a8c8e")
        m.box(1.1, 0.7, 1.4, y=0.65, z=-2.4, color="#5a4a3a")
        for k in range(8):
            m.ball(0.2, -0.36 + 0.24 * (k % 4), 1.05, -2.8 + 0.5 * (k // 4), color="#f0c040", seg=5)
    for x, z, h in ((-9.2, 5.0, 5.5), (-9.4, 14.4, 6.5), (-3.6, 14.8, 6.0), (2.6, 15.0, 7.0), (9.6, 6.0, 5.2), (9.4, 15.0, 6.0)):
        fir(m, x, z, h, int(h * 5 + x))


scene(V, "mark_pas_glasscoffin", "mark 1", "box 21 17", "near 2", "tall 7", "put mark_glasscoffin x=0 z=0", track="pas_sarg")


@model(V, "a ski jump, 36 x 13 m: a coffin goes down the ramp, off the table and lands, again and again; three judges give it a six each", "lamp=1")
def mark_skijump(m):
    Z = 8.2
    m.floor(35, 11, z=7.2, color="#dfe5ea", h=0.05, corner=3.0)
    ramp = [(16.0, 13.6), (13.0, 13.0), (9.6, 10.4), (6.0, 7.2), (2.6, 4.8), (-0.4, 3.6), (-2.2, 3.4)]
    hill = [(-3.4, 2.4), (-6.0, 1.9), (-9.0, 1.0), (-12.0, 0.35), (-16.5, 0.1)]
    for (a, h0), (b, h1) in zip(ramp, ramp[1:]):   # the ramp: a trough of ice on a lattice
        L, ang = math.hypot(b - a, h1 - h0), math.degrees(math.atan2(h1 - h0, b - a))
        with m.at((a + b) / 2, (h0 + h1) / 2, Z, roll=ang + 180):
            m.slab(L * 1.01, 0.3, 3.0, y=-0.25, color="#8a4a34")
            m.slab(L * 1.01, 0.12, 2.4, y=-0.0, color=SNOW)
            for s in (-1, 1):
                m.slab(L * 1.01, 0.7, 0.12, y=0.15, z=1.42 * s, color="#c83a2a")
    for x, h in ((15.0, 13.2), (11.4, 11.6), (7.8, 8.6), (4.2, 5.8)):
        for s in (-1, 1):
            m.lattice((x, 0, Z + 1.3 * s), (x, h - 0.3, Z + 1.3 * s), 0.3, "#8c9298", n=max(3, int(h)), r=0.06, thin=0.03)
        m.bar((x, h * 0.5, Z - 1.3), (x, h * 0.5, Z + 1.3), 0.07, "#8c9298")
    m.block(3.6, 2.4, 3.6, x=16.0, y=13.4, z=Z, corner=0.2, color="#e8e2d2")
    m.slab(4.0, 0.3, 4.0, x=16.0, y=15.95, z=Z, color=SNOW)
    m.slab(0.06, 1.3, 2.4, x=14.17, y=14.7, z=Z, color="#ffe0a0", emit=0.8)
    m.slab(2.4, 1.0, 0.06, x=16.0, y=14.9, z=Z - 1.84, color="#ffe0a0", emit=0.8)
    m.slab(2.4, 3.4, 3.2, x=-1.6, y=1.7, z=Z, color=STONE)
    for (a, h0), (b, h1) in zip(hill, hill[1:]):
        L, ang = math.hypot(b - a, h1 - h0), math.degrees(math.atan2(h1 - h0, b - a))
        m.part("loft", (a + b) / 2, 0, Z, pts=rect(L * 1.02, 5.2), prof=[(0, 0), (-0.02, (h0 + h1) / 2)], color=SNOW)
    with m.at(-7.5, 1.55, Z, roll=9.4):
        for k in range(5):
            m.slab(0.16, 0.05, 5.0, x=4 - 2.1 * k, y=0.05, color=("#c83a2a", "#3a7a3a")[k % 2])
    # the coffin's way: down, off, through the air, out, and back unseen under the ground
    path = [(x, h + 0.35, Z) for x, h in ramp[1:]] + [(-3.6, 4.5, Z), (-5.4, 4.5, Z), (-7.4, 3.6, Z), (-9.4, 1.5, Z), (-12.0, 0.75, Z), (-14.6, 0.5, Z), (-16.4, 0.4, Z),
                                                      (-16.9, -2.6, Z), (-10, -4, Z), (0, -4, Z), (12, -4, Z), (15.8, -2, Z), (16.2, 6, Z), (15.8, 13.4, Z)]
    m.move("jumper", path=path, v=3.0, fall=0.7, cars=2, gap=30)
    with m.group("jumper"):
        m.coffin(0, 0.16, 0, s=1.3, color="#4a2a1a")
        for s in (-1, 1):
            m.part("loft", 0.24 * s, 0, 0, pts=rect(0.16, 4.4), prof=[(0, 0), (0, 0.07)], color="#d83a2a")
        m.tophat(0, 0.98, -0.9, 0.9)
    # the judges in their stand with three sixes, the board, flags
    m.slab(7.0, 1.2, 2.2, x=-8.6, y=0.6, z=2.6, color=PINEW)
    m.slab(7.4, 0.14, 2.8, x=-8.6, y=4.2, z=2.9, pitch=-10, color="#c83a2a")
    for s in (-1, 1):
        for q in (1.7, 3.6):
            m.bar((-8.6 + 3.4 * s, 1.2, q), (-8.6 + 3.4 * s, 4.2, q), 0.07, "#e8e2d2")
    for k in range(3):
        x = -10.8 + 2.2 * k
        c = ("#2a3a5a", "#5a2a2a", "#2a4a3a")[k]
        m.turned([(0.3, 1.2), (0.32, 1.9), (0.14, 2.25), (0, 2.3)], x, 0, 2.7, color=c, seg=8)
        m.part("shell", x, 2.22, 2.68, of="skull_bone", keep=0.4, sx=1.5, sy=1.5, sz=1.5)
        m.board("6", x, 1.75, 1.45, 0.85, color="#16161a", back="#f4f0e0", w=1.15, lean=30)
    m.board("COLD COFFIN CUP", 5.4, 2.0, 2.4, 0.72, lean=36, legs=1, back="#1c2a4a", color="#f0ece0")
    for x, z in ((-15.6, 2.4), (13.0, 2.2), (1.0, 12.6)):
        m.bar((x, 0, z), (x, 6.4, z), 0.08, "#4a4c50")
        m.slab(1.4, 0.4, 0.3, x=x, y=6.4, z=z - 0.1, color="#fff6e0", emit=0.95)
        m.light(x, 5.6, z)


scene(V, "mark_pas_skijump", "mark 1", "box 36 14", "near 2", "tall 14", "put mark_skijump x=0 z=0", "put crowd_small x=-1 z=1.6", track="pas_abgang")


@model(V, "the cable car, 62 m: two stations with great wheels, a rope across the road, six coffins swinging along it", "lamp=1")
def move_cable(m):
    Y, S = 10.2, 27.0
    for q in (-1, 1):
        z = S * q
        with m.at(0, 0, z, rot=0 if q < 0 else 180):
            m.slab(7.4, 3.0, 5.0, y=1.5, z=-1.4, color="#b8b2a4")
            m.gable(7.6, 5.4, 3.0, 5.4, z=-1.4, wall=PINEW, roof="#6a2a24", over=0.5)
            for s in (-1, 1):
                m.slab(8.6, 0.2, 3.5, y=4.36, z=-1.4 + 1.5 * s, pitch=(41 if s > 0 else -41), color=SNOW)
                m.lattice((2.5 * s, 0, 1.4), (1.7 * s, Y + 0.6, 0.6), 0.34, "#5a6268", n=9, r=0.07, thin=0.035)
            m.slab(4.6, 0.4, 0.6, y=Y + 0.7, z=0.6, color="#4a5258")
            for k in range(3):
                m.pane(1.1, 1.2, -2.2 + 2.2 * k, 1.7, -3.94)
                m.pane(1.1, 1.2, -2.2 + 2.2 * k, 1.7, 1.14, rot=180)
        m.move("wheel%d" % (q + 1), at=(0, 0, z), axis="y", speed=-52)
        with m.group("wheel%d" % (q + 1)):
            m.part("ring", 0, Y + 0.2, z, r=1.9, thick=0.13, seg=26, color="#e0b020")
            for a in range(3):
                m.slab(3.7, 0.12, 0.16, y=Y + 0.2, z=z, rot=60 * a, color="#e0b020")
        m.light(0, 3.4, z - 4.4 if q < 0 else z + 4.4)
    for s in (-1, 1):
        m.bar((1.9 * s, Y + 0.2, -S), (1.9 * s, Y + 0.2, S), 0.045, "#1c1c1e", seg=4)
    path = [(-1.9, Y + 0.2, -S + 54.0 * k / 6) for k in range(7)]
    path += [(-1.9 * math.cos(math.pi * k / 6), Y + 0.2, S + 1.9 * math.sin(math.pi * k / 6)) for k in range(1, 6)]
    path += [(1.9, Y + 0.2, S - 54.0 * k / 6) for k in range(7)]
    path += [(1.9 * math.cos(math.pi * k / 6), Y + 0.2, -S - 1.9 * math.sin(math.pi * k / 6)) for k in range(1, 6)]
    m.move("cab", path=path, cars=6, gap=20, v=2.6, flat=1)
    with m.group("cab"):
        m.bar((0, 0.05, 0), (0, -1.5, 0), 0.06, "#2a2c30")
        m.slab(0.2, 0.24, 0.7, y=0.06, color="#2a2c30")
        m.coffin(0, -2.6, 0, s=1.3, color="#a8281e", trim="#f0d890")
        m.slab(0.05, 0.3, 1.5, x=0.56, y=-2.3, z=0.1, color="#ffe2a0", emit=0.8)
        m.slab(0.05, 0.3, 1.5, x=-0.56, y=-2.3, z=0.1, color="#ffe2a0", emit=0.8)


scene(V, "move_pas_cable", "extra 1", "over 1", "box 9 64", "near 13", "tall 12", "put move_cable x=0 z=0")


@model(V, "a windmill 15 m high whose three wings are scythes")
def move_windmill(m):
    H, Z = 14.0, 5.0
    m.turned([(1.5, 0), (1.5, 0.4), (0.62, 0.5), (0.32, H)], z=Z, color="#e8eaec", seg=16, mat="paint")
    m.slab(0.7, 1.7, 0.08, y=1.4, z=Z - 0.62, color="#4a5258")
    m.block(1.1, 1.1, 2.8, y=H - 0.3, z=Z + 0.3, corner=0.2, edge=0.2, color="#d8dadc", mat="paint")
    m.part("sphere", 0, H + 1.0, Z + 1.2, r=0.16, seg=6, color="#ff3a20", emit=0.95)
    crag(m, -2.4, Z + 1.0, 1.6, 1.4, 1.2, 5)
    crag(m, 2.2, Z - 1.0, 1.2, 0.9, 1.0, 6)
    with m.at(0, H + 0.25, Z - 1.35, pitch=26):   # leaning back so that one sees the wheel from above
        m.move("rotor", at=(0, 0, 0), axis="z", speed=48)
        with m.group("rotor"):
            m.turned([(0.5, 0), (0.42, 0.4), (0, 0.8)], pitch=-90, color="#c83a2a", seg=12, mat="paint")
            for a in range(3):
                with m.at(roll=120 * a):
                    m.bar((0, 0.3, 0), (0, 4.8, 0), 0.13, "#8a6a44", seg=7)
                    m.part("plate", 0, 0, 0, pitch=-90, pts=[(-0.1, 4.5), (0.5, 5.0), (0.2, 5.3), (-0.8, 5.35), (-2.0, 4.9), (-3.1, 3.9), (-2.0, 4.4), (-0.9, 4.65)], thick=0.1, color="#dce2e8", mat="metal")
                    m.part("loft", 0, 0, -0.06, pitch=-90, pts=[(0.2, 5.3), (-0.8, 5.35), (-2.0, 4.9), (-3.1, 3.9), (-2.05, 4.75), (-0.8, 5.2)], prof=[(0, 0), (0, 0.02)], color="#c83a2a")


scene(V, "move_pas_windmill", "extra 2", "box 13 9", "near 3", "tall 15", "put move_windmill x=0 z=0")
