"""Downtown's landmarks: a building site under its tower crane, the elevated railway across the street, the square with
Graves' fountain, the department store for coffins."""
from common import *

V = "downtown"


@model(V, "a building site 28 x 20 m: the shell of a tower, a crane that swings a coffin over it, an excavator digging, huts", "lamp=1")
def mark_site(m):
    r = random.Random(3)
    m.floor(28, 20, z=10, color="#5c4c3a", h=0.06)
    m.part("rock", 8.6, -0.1, 4.6, rx=3.4, ry=0.5, rz=2.6, rough=0.3, cuts=0, split=3, seed=5, color="#4a3b2c", col2="#3a2e22")
    m.part("loft", 8.4, 0.02, 4.4, pts=[(-2.4, -1.5), (2.2, -1.8), (2.6, 1.2), (-1.9, 1.7)], prof=[(0, 0.42), (-0.5, 0.36), (-0.9, 0.1)], color="#2c221a")
    # the hoarding, a gate in it, posters
    for x, w in ((-10.0, 8.0), (-1.0, 6.0), (10.5, 7.0)):
        m.slab(w, 2.2, 0.08, x=x, y=1.1, z=0.3, color="#b8892e")
        for k in range(int(w / 1.6)):
            m.slab(1.0, 1.4, 0.03, x=x - w / 2 + 0.9 + k * 1.6, y=1.15, z=0.24, color=("#8a2420", "#e6dcc2", "#22384a", "#2a5a3a")[k % 4])
    m.text("GRAVES TOWER", -1.0, 1.85, 0.2, 0.6, "#fff0d0", emit=0.7)
    # the shell: five floors on columns, stairs, rods sticking out of the last one
    X, Z, W, D = -6.4, 12.6, 12.0, 9.6
    for f in range(5):
        y = f * 3.1
        if f:
            m.slab(W, 0.3, D, x=X, y=y, z=Z, color=("#8c8a84", "#94918a")[f % 2])
            m.slab(W + 0.1, 0.12, 0.1, x=X, y=y + 0.1, z=Z - D / 2 - 0.02, color="#c8a040")
        if f < 4:
            for a in range(4):
                for b in range(3):
                    m.slab(0.42, 3.1, 0.42, x=X - W / 2 + 0.5 + a * (W - 1) / 3, y=y + 1.55, z=Z - D / 2 + 0.5 + b * (D - 1) / 2, color="#7e7c76")
            with m.at(X + 3.4, y, Z + 0.4, rot=0):
                for k in range(8):
                    m.slab(1.4, 0.14, 0.42, y=0.36 * (k + 0.6), z=-1.7 + k * 0.42, color="#6e6c66")
    for a in range(4):
        for b in range(3):
            for q in range(4):
                m.bar((X - W / 2 + 0.36 + a * (W - 1) / 3 + 0.28 * (q % 2), 12.4, Z - D / 2 + 0.36 + b * (D - 1) / 2 + 0.28 * (q // 2)),
                      (X - W / 2 + 0.36 + a * (W - 1) / 3 + 0.28 * (q % 2), 13.6 + 0.2 * q, Z - D / 2 + 0.36 + b * (D - 1) / 2 + 0.28 * (q // 2)), 0.03, "#8a4a2c", seg=3)
    for k in range(6):   # what lies on the last floor
        m.slab(3.2, 0.1, 0.2, x=X - 2.5, y=12.65 + 0.11 * (k % 3), z=Z + 1 + 0.3 * k, color="#9a7a4c")
    m.block(1.2, 0.9, 1.2, x=X + 1.0, y=12.55, z=Z - 2.6, color="#a8a49a")
    m.slab(2.6, 0.06, 2.0, x=X - 3.6, y=12.6, z=Z - 2.4, color="#3a6a8a")
    # the scaffold before it
    for a in range(6):
        m.bar((X - 6.2 + a * 2.5, 0, Z - 6.0), (X - 6.2 + a * 2.5, 11.4, Z - 6.0), 0.045, "#a8acb0", seg=5)
    for f in range(4):
        m.slab(12.7, 0.06, 0.9, x=X, y=2.2 + f * 2.9, z=Z - 5.55, color="#a88454")
        m.bar((X - 6.3, 3.2 + f * 2.9, Z - 6.0), (X + 6.4, 3.2 + f * 2.9, Z - 6.0), 0.035, "#c8ccd0", seg=4)
    # the crane: a mast, the slewing top with its jib, the trolley, a coffin on the hook
    CX, CZ, H = 4.4, 13.0, 17.0
    m.slab(4.0, 0.7, 4.0, x=CX, y=0.35, z=CZ, color="#8c8a84")
    m.lattice((CX, 0.6, CZ), (CX, H, CZ), 0.62, "#e0a818", n=16, r=0.08, thin=0.045)
    m.move("slew", at=(CX, 0, CZ), axis="y", turn=[(0, -60), (7, -60), (15, 58), (24, 58), (33, -60)])
    m.move("hoist", on="slew", dir=(0, 1, 0), slide=[(0, -7.5), (3, -7.5), (7, 0), (15, 0), (19, -3.6), (21, -3.6), (24, 0), (29, 0), (33, -7.5)])
    with m.group("slew"):
        m.disc(1.0, 0.5, x=CX, y=H + 0.2, z=CZ, color="#3a3a3c", seg=14)
        m.block(1.3, 1.7, 1.4, x=CX + 0.9, y=H + 0.3, z=CZ - 0.9, color="#e8e2d2")
        m.slab(1.1, 0.9, 0.04, x=CX + 0.9, y=H + 1.3, z=CZ - 1.62, color="#1a242c", mat="glass")
        m.lattice((CX, H + 0.9, CZ), (CX, H + 1.1, CZ - 15.5), 0.5, "#e0a818", n=18, r=0.07, thin=0.04, w2=0.34)
        m.lattice((CX, H + 0.9, CZ), (CX, H + 0.9, CZ + 6.0), 0.5, "#e0a818", n=6, r=0.07, thin=0.04)
        m.slab(1.9, 1.7, 1.6, x=CX, y=H + 0.2, z=CZ + 5.4, color="#77746c")
        m.lattice((CX, H + 1.0, CZ), (CX, H + 4.6, CZ), 0.4, "#e0a818", n=4, r=0.06, thin=0.035, w2=0.12)
        for z in (-9.0, -15.0, 5.6):
            m.bar((CX, H + 4.6, CZ), (CX, H + 1.5, CZ + z), 0.03, "#2a2a2c", seg=4)
        m.slab(1.3, 0.24, 1.2, x=CX, y=H + 0.42, z=CZ - 10.6, color="#3a3a3c")
        for k in range(5):
            m.part("sphere", CX, H + 1.75, CZ - 2.5 - 3.1 * k, r=0.11, seg=5, color="#ff4a2a", emit=0.95)
    with m.group("hoist"):
        y = H - 3.4
        for s in (-0.3, 0.3):
            m.bar((CX + s, H + 0.4, CZ - 10.6), (CX + s, y + 0.8, CZ - 10.6), 0.022, "#1c1c1c", seg=3)
        m.slab(0.8, 0.35, 0.3, x=CX, y=y + 0.7, z=CZ - 10.6, color="#c83020")
        for sx in (-0.7, 0.7):
            for sz in (-1.5, 1.5):
                m.bar((CX, y + 0.6, CZ - 10.6), (CX + sx, y - 0.9, CZ - 10.6 + sz), 0.02, "#1c1c1c", seg=3)
        m.coffin(CX, y - 1.6, CZ - 10.6, s=1.75)
    # the excavator over its pit
    m.move("dig", at=(12.0, 0, 8.6), axis="y", turn=[(0, 0), (4, 0), (7, 70), (9, 70), (12, 0)])
    m.move("arm", on="dig", at=(11.6, 1.7, 7.6), axis="x", turn=[(0, 0), (2, -14), (4, 10), (9, 10), (10, 2), (12, 0)])
    for s in (-1, 1):
        m.block(0.6, 0.8, 3.2, x=12.0 + 1.0 * s, z=8.6, corner=0.25, color="#232322")
    with m.group("dig"):
        m.block(2.4, 1.3, 2.9, x=12.0, y=0.85, z=9.0, corner=0.15, color="#e0a020", mat="paint")
        m.block(1.0, 1.5, 1.3, x=12.6, y=1.4, z=8.0, corner=0.08, color="#20262c", mat="glass")
        m.slab(1.05, 0.08, 1.35, x=12.6, y=2.95, z=8.0, color="#e0a020")
    with m.group("arm"):
        m.tube([(11.6, 1.7, 7.6), (11.6, 3.6, 5.8), (11.6, 3.3, 4.6)], 0.2, "#e0a020", seg=6)
        m.tube([(11.6, 3.4, 4.7), (11.6, 1.5, 3.9)], 0.16, "#d8981c", seg=6)
        m.part("loft", 11.6, 0.9, 3.9, pts=rect(1.1, 0.9), prof=[(-0.2, 0), (0, 0.3), (0, 0.8)], color="#4a4844")
    # huts, pipes, sand, cones of light
    for k in range(2):
        m.box(5.6, 2.4, 2.3, x=10.4, y=1.25 + 2.45 * k, z=16.6, color=("#d8d4c8", "#4a7a9a")[k])
        for q in range(3):
            m.pane(1.0, 0.9, 8.8 + 1.6 * q, 1.45 + 2.45 * k, 15.42)
    for k in range(6):
        m.part("disc", 2.6 + 0.62 * (k % 3) + 0.31 * (k // 3), 0.32 + 0.52 * (k // 3), 2.6, pitch=90, r=0.3, h=3.2, seg=10, color="#c86a2a")
    m.part("rock", -11.0, 0, 3.6, rx=2.2, ry=1.3, rz=1.9, rough=0.1, cuts=0, split=3, seed=9, color="#c8a868", col2="#b89858")
    m.block(1.2, 2.3, 1.2, x=5.6, z=18.0, corner=0.06, color="#2a6a9a")
    for x, z, rot in ((-12.6, 1.6, 200), (13.2, 1.6, 160), (0.8, 18.6, 0)):
        m.bar((x, 0, z), (x, 6.0, z), 0.07, "#3a3c40")
        with m.at(x, 6.0, z, rot=rot, pitch=30):
            m.box(1.5, 0.5, 0.3, color="#26272b")
            m.slab(1.3, 0.36, 0.03, z=-0.17, color="#fff4dc", emit=0.95)
        m.light(x, 5.4, z, "#fff0d0")


scene(V, "mark_dwn_site", "mark 1", "box 29 21", "near 1.5", "tall 17", "put mark_site x=0 z=0", "put fig_worker x=-3 z=1.6 rot=20", "put fig_worker x=3.6 z=6 rot=-60", track="dwn_welle")


@model(V, "the elevated railway over the street, 74 m long: two stations on stilts and one train that shuttles between HERE and THERE", "lamp=1")
def mark_elrail(m):
    G, Y = "#3f5a4c", 6.6
    for s in (-1, 1):   # girders, the deck's sleepers, the rails
        m.slab(0.34, 1.0, 74, x=1.7 * s, y=Y - 0.6, color=G)
        m.slab(0.7, 0.12, 74, x=1.7 * s, y=Y - 0.08, color=tint(G, 1.25))
        m.slab(0.12, 0.16, 74, x=0.78 * s, y=Y + 0.2, color="#9a9ca0")
        for k in range(37):
            m.slab(0.08, 0.9, 0.1, x=1.9 * s, y=Y - 0.6, z=-36 + k * 2, color=tint(G, 0.8))
    for k in range(62):
        m.slab(3.0, 0.14, 0.34, y=Y + 0.06, z=-36.6 + k * 1.2, color=("#4a3a2c", "#54422f")[k % 2])
    for z in (-34, -24, -13.5, 13.5, 24, 34):   # bents: two legs, a lattice between them
        for s in (-1, 1):
            m.lattice((2.5 * s, 0, z), (2.0 * s, Y - 1.1, z), 0.26, G, n=7, r=0.07, thin=0.035)
            m.slab(1.2, 0.5, 1.2, x=2.5 * s, y=0.25, z=z, color="#77746e")
        m.slab(5.2, 0.5, 0.5, y=Y - 1.3, z=z, color=G)
        for s in (-1, 1):
            m.bar((2.2 * s, Y - 2.4, z), (0.6 * s, Y - 1.4, z), 0.07, G)
    for q in (-1, 1):   # the two stations
        z0 = 27.6 * q
        with m.at(0, 0, z0):
            for s in (-1, 1):
                m.slab(2.4, 0.3, 18.4, x=3.4 * s, y=Y + 0.75, color="#6e6a60")
                m.slab(0.2, 0.05, 18.4, x=2.4 * s, y=Y + 0.92, color="#e0b828")
                m.railing([(4.5 * s, Y + 0.9, -9.1), (4.5 * s, Y + 0.9, 9.1)], 1.1, "#2c3a34", every=2.2)
                for k in range(4):
                    m.bar((3.7 * s, Y + 0.8, -7.5 + 5 * k), (3.7 * s, Y + 4.0, -7.5 + 5 * k), 0.09, "#2c4a3c")
                    m.bar((3.7 * s, Y + 3.0, -7.5 + 5 * k), (2.6 * s, Y + 3.9, -7.5 + 5 * k), 0.05, "#2c4a3c", seg=4)
                with m.at(3.4 * s, Y + 4.1, 0, roll=8 * s):
                    m.slab(2.6, 0.12, 17.6, color="#8a3a2a")
                    for k in range(17):
                        m.slab(2.62, 0.05, 0.07, y=0.08, z=-8.2 + k * 1.025, color="#6e2c20")
                for k in range(3):
                    m.part("sphere", 3.5 * s, Y + 3.6, -6 + 6 * k, r=0.2, seg=8, color=WARM, emit=0.95)
                    m.light(3.5 * s, Y + 3.3, -6 + 6 * k)
                m.bench(3.9 * s, 2.5, rot=90 * s)
                m.stairs(1.5, 14, 0.52, 0.5, x=3.6 * s, y=0, z=-2.6 * q + (9.2 if q < 0 else -9.2) * -1, rot=0 if q < 0 else 180, color="#5a6a60")
            m.slab(7.4, 1.0, 0.2, y=Y + 5.1, z=-9.0 * 1, color="#1a2c44")
            m.text("HERE" if q < 0 else "THERE", 0, Y + 5.1, -9.14, 0.72, "#f4f0e0", emit=0.9)
            m.text("HERE" if q < 0 else "THERE", 0, Y + 5.1, -8.86, 0.72, "#f4f0e0", face="back", emit=0.9)
    # the train: two cars, lit
    m.move("train", dir=(0, 0, 1), slide=[(0, -26.5), (5, -26.5), (13, 26.5), (18, 26.5), (26, -26.5)])
    with m.group("train"):
        for q in (-1, 1):
            with m.at(0, Y + 0.3, 4.55 * q):
                m.block(2.5, 2.5, 8.7, y=0.55, corner=0.25, edge=0.3, color="#b03024", mat="paint")
                m.slab(2.54, 0.5, 8.4, y=1.25, color="#e6dcc2")
                m.block(1.6, 0.35, 7.6, y=3.0, corner=0.2, edge=0.12, color="#8c8e90")
                for s in (-1, 1):
                    for k in range(5):
                        m.slab(0.04, 0.85, 1.05, x=1.27 * s, y=2.05, z=-3.4 + 1.7 * k, color="#ffe2a0", emit=0.85)
                    m.slab(1.9, 0.5, 1.6, y=0.35, z=2.7 * s, color="#1e1e20")
                    m.slab(1.8, 0.9, 0.04, y=2.1, z=4.37 * s, color="#182026", mat="glass")
                    for x in (-0.8, 0.8):
                        m.part("sphere", x, 1.2, 4.38 * s, r=0.16, seg=7, color="#fff4d0" if s * q > 0 else "#ff3020", emit=0.95)


scene(V, "mark_dwn_elrail", "mark 1", "over 1", "box 11 75", "near 12", "tall 11", "put mark_elrail x=0 z=0", track="dwn_ueber")


@model(V, "a square with a fountain, 24 x 20 m: Old Graves in gold on his plinth, water round him, benches, trees, lamps", "lamp=1")
def mark_fountain(m):
    m.floor(24, 20, z=10, color="#6e6a66", h=0.1, corner=3.0)
    for r1, c in ((9.2, "#8a7a68"), (8.4, "#5e5a58"), (7.0, "#94887a")):
        m.round_floor(r1, z=10, color=c, h=0.1 + (9.4 - r1) * 0.01)
    for x, z, a in ring(24, 8.0):
        m.slab(0.1, 0.03, 2.0, x=x, y=0.14, z=10 + z, rot=a + 90, color="#4a4644")
    with m.at(0, 0, 10):
        m.turned([(5.7, 0), (5.7, 0.55), (5.85, 0.62), (5.85, 0.78), (5.3, 0.78), (5.3, 0.3), (0, 0.3)], color="#a89c8a", seg=40)
        m.part("lathe", 0, 0.02, 0, pts=[(5.32, 0.62), (0, 0.62)], seg=40, color="#17485a", mat="water")
        m.turned([(1.5, 0.3), (1.2, 0.9), (0.7, 1.3), (0.7, 1.8), (2.9, 2.35), (3.05, 2.6), (2.8, 2.62), (0.8, 2.3)], color="#b4a894", seg=30, ribs=12, rib=0.04)
        m.part("lathe", pts=[(2.8, 2.55), (0, 2.55)], seg=30, color="#1a5266", mat="water")
        m.turned([(1.0, 2.4), (1.0, 2.9), (1.15, 3.0), (0.85, 3.15), (0.75, 4.3), (0.95, 4.45), (0.95, 4.65), (0, 4.65)], color="#8a8074", seg=8)
        m.graves(0, 4.65, 0, s=2.1)
        for x, z, a in ring(8, 5.0, 22.5):
            m.vent("spray", x, 0.8, z, dir=(-x * 0.42, 6.0, -z * 0.42), rate=9, r=0.22)
            m.turned([(0.12, 0.3), (0.16, 0.75), (0.07, 0.85)], x, 0, z, color="#c8a040", seg=7, mat="metal")
            m.part("sphere", x * 0.93, 0.66, z * 0.93, r=0.12, seg=6, color="#7ae0ff", emit=0.95)
        for x, z, a in ring(6, 2.7):
            m.vent("spray", x, 2.5, z, dir=(x * 0.5, 0.6, z * 0.5), rate=7, r=0.2)
        m.light(0, 2.2, -4.4, "#8adfff")
        m.light(0, 6.0, -2.2, "#ffd890")
    for x, z in ((-10, 3), (10, 3), (-10, 17), (10, 17)):
        m.block(2.2, 0.7, 2.2, x=x, z=z, corner=0.2, color="#8a7e70")
        m.tree(x, z, 5.4, 1.9, y=0.5, color="#4a6a34")
        for k in range(9):
            m.part("blossom", x - 0.8 + 0.2 * k, 0.75, z - 0.8 + 0.18 * (k * 3 % 7), r=0.14, color=("#d83a4a", "#f0d050", "#e8e4f0")[k % 3])
    for x, z, rot in ((-5.4, 1.6, 0), (5.4, 1.6, 0), (-11, 10, 90), (11, 10, -90), (-4.5, 18.6, 180), (4.5, 18.6, 180)):
        m.bench(x, z, rot + 180 if abs(x) < 6 else rot)
    for x, z in ((-7.6, 1.4), (7.6, 1.4), (-7.6, 18.4), (7.6, 18.4)):
        m.lamppost(x, z, 4.6)
    with m.at(0, 0.75, 3.3, pitch=50):   # the plaque leans back so that one reads it from above
        m.slab(3.8, 1.0, 0.12, color="#2a2a2c")
        m.text("OUR FOUNDER", 0, 0, -0.09, 0.42, "#e8c860", emit=0.7)


scene(V, "mark_dwn_fountain", "mark 1", "box 24 20", "near 1.5", "tall 9", "put mark_fountain x=0 z=0", "put crowd_small x=-5 z=3.2", "put fig_widow x=6.4 z=5 rot=-30", "put fig_tramp x=11 z=8 rot=-90", track="dwn_gasse")


@model(V, "Graves & Sons' department store, 26 x 16 m: shop windows under awnings, a red carpet, a coffin of lights turning on the roof", "lamp=1")
def mark_store(m):
    W, D, H = 26.0, 14.0, 9.5
    Z = 9.0
    m.slab(W, H, D, y=H / 2, z=Z, color="#5a4a50")
    m.slab(W - 0.6, 0.1, D - 0.6, y=H + 0.02, z=Z, color="#4a4648")
    for z in (Z - D / 2 + 0.15, Z + D / 2 - 0.15):
        m.slab(W, 0.9, 0.3, y=H + 0.45, z=z, color="#c8a040")
    for s in (-1, 1):
        m.slab(0.3, 0.9, D, x=s * (W / 2 - 0.15), y=H + 0.45, z=Z, color="#c8a040")
    F = Z - D / 2
    for k in range(9):   # pilasters
        m.slab(0.5, H, 0.3, x=-W / 2 + 0.25 + k * (W - 0.5) / 8, y=H / 2, z=F - 0.12, color="#7a666c")
    for k in range(8):
        x = -W / 2 + 0.25 + (k + 0.5) * (W - 0.5) / 8
        if k not in (3, 4):
            m.pane(2.5, 2.7, x, 1.75, F - 0.03, shop=1)
            m.part("loft", x, 3.2, F - 0.1, pts=[(-1.4, -1.5), (1.4, -1.5), (1.4, 0), (-1.4, 0)], prof=[(0, 0), (0, 0.05)], pitch=-24, color=("#8a1a22", "#e6dcc2")[k % 2])
        for f in range(2):
            m.pane(1.9, 1.7, x, 5.1 + f * 2.5, F - 0.03)
            m.slab(2.2, 0.14, 0.3, x=x, y=4.15 + f * 2.5, z=F - 0.1, color="#c8a040")
    for s in (-1, 1):   # windows on the flanks
        for k in range(4):
            for f in range(2):
                m.pane(1.9, 1.7, s * (W / 2 + 0.03), 5.1 + f * 2.5, F + 2.2 + 3.2 * k, rot=90 * s)
    # the porch: columns, a canopy full of bulbs, the carpet
    m.slab(6.8, 0.4, 3.6, y=3.7, z=F - 1.7, color="#1c1a1c")
    m.bulbs([(-3.4, 3.7, F - 0.1), (-3.4, 3.7, F - 3.5), (3.4, 3.7, F - 3.5), (3.4, 3.7, F - 0.1)], 0.42)
    for s in (-1, 1):
        m.turned([(0.4, 0), (0.4, 0.25), (0.26, 0.35), (0.22, 3.1), (0.4, 3.3), (0.4, 3.5)], 2.9 * s, 0, F - 3.0, color="#d8c8a0", seg=14, ribs=10, rib=0.06)
        m.slab(1.4, 2.8, 0.06, x=0.75 * s, y=1.5, z=F - 0.05, color="#ffdf9a", emit=0.7)
        m.slab(0.06, 2.8, 0.1, x=0.06 * s, y=1.5, z=F - 0.08, color="#c8a040")
        m.lamppost(6.2 * s, 0.6, 3.6)
        for q in (0.8, 1.7):
            m.turned([(0.16, 0), (0.04, 0.1), (0.03, 0.8), (0.06, 0.9), (0, 0.95)], 1.5 * s, 0, q, color="#c8a040", seg=8, mat="metal")
        m.tube([(1.5 * s, 0.8, 0.8), (1.5 * s, 0.55, 1.25), (1.5 * s, 0.8, 1.7)], 0.04, "#8a1a22", n=3, seg=5)
    m.slab(2.5, 0.04, 3.4, y=0.03, z=1.3, color="#9a1a26")
    m.text("GRAVES & SONS", 0, 8.95, F - 0.42, 1.5, "#ffdf90", emit=0.95, bold=0.09)
    m.text("ALL FOR THE LAST TRIP", 0, 4.3, F - 3.6, 0.5, "#ff5a4a", emit=0.9)
    # the roof: lights chasing round it, machinery, and the coffin that turns
    m.bulbs([(-W / 2 + 0.2, H + 1.0, F + 0.2), (W / 2 - 0.2, H + 1.0, F + 0.2), (W / 2 - 0.2, H + 1.0, Z + D / 2 - 0.2), (-W / 2 + 0.2, H + 1.0, Z + D / 2 - 0.2), (-W / 2 + 0.2, H + 1.0, F + 0.2)], 1.0, r=0.13)
    for x in (-10, 10):
        m.block(2.6, 1.3, 2.0, x=x, y=H + 0.05, z=Z + 3, color="#8e9294")
        m.disc(0.75, 0.1, x=x, y=H + 1.4, z=Z + 3, color="#2a2c2e", seg=14)
    m.turned([(2.2, H + 0.05), (2.2, H + 0.5), (1.0, H + 0.8), (0.8, H + 2.0), (0, H + 2.0)], z=Z, color="#c8a040", seg=20)
    m.move("coffin", at=(0, 0, Z), axis="y", speed=16)
    with m.group("coffin"):
        m.coffin(0, H + 2.0, Z, s=3.4, color="#5a2c1c", trim="#ffd070")
        o = [(-0.24, -1.1), (0.24, -1.1), (0.42, 0.45), (0.26, 1.1), (-0.26, 1.1), (-0.42, 0.45)]
        o = [(a * 3.55, H + 3.35, Z + b * 3.55) for a, b in o]
        m.bulbs(o + [o[0]], 0.55, color="#ffe8a0", r=0.13)
        m.slab(0.34, 0.08, 4.0, y=H + 4.14, z=Z + 0.35, color="#fff0b0", emit=0.95)
        m.slab(1.6, 0.08, 0.34, y=H + 4.14, z=Z + 1.0, color="#fff0b0", emit=0.95)
    m.light(0, H + 3.0, Z - 4.4, "#ffd890")
    m.light(0, 3.2, F - 1.8, "#ffd890")
    for s in (-1, 1):
        m.light(9.0 * s, 2.8, F - 1.2, "#ffd890")


scene(V, "mark_dwn_store", "mark 1", "box 27 17", "near 1.5", "tall 13", "put mark_store x=0 z=0", "put fig_undertaker x=-1.8 z=1.2 rot=10", "put fig_undertaker x=1.8 z=1.2 rot=-10", "put crowd_small x=-8 z=0.4 rot=180", track="dwn_schmaus")
