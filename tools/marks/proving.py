"""The proving ground's landmarks: a rocket in its silo, the giant gun, the dummy town, the balloon on its rope."""
from common import *

V = "proving"
SAND, CONC, OLIVE = "#b8a888", "#9a968c", "#5a6040"


def dummy(m, x, z, y=0.0, rot=0.0, s=1.0, pitch=0.0, **k):
    m.part("shell", x, y, z, of="dummy", keep=0.22, rot=rot, pitch=pitch, sx=s, sy=s, sz=s, **k)


def hazard(m, x0, x1, z, y=0.09, w=0.6, step=1.0):
    """A yellow and black stripe on the ground along x."""
    m.slab(x1 - x0, 0.03, w, x=(x0 + x1) / 2, y=y, z=z, color="#1c1c1c")
    n = int((x1 - x0) / step)
    for k in range(n):
        m.slab(0.42 * step, 0.03, w * 0.96, x=x0 + (k + 0.5) * (x1 - x0) / n, y=y + 0.01, z=z, color="#e0b020")


@model(V, "a silo, 24 x 19 m: its lids slide apart, a coffin with fins rides up on fire and smoke, thinks better of it, goes down again", "lamp=1")
def mark_silo(m):
    Z = 10.2
    m.floor(24, 18, z=9.4, color=CONC, h=0.08)
    m.turned([(4.6, 0), (4.6, 0.5), (4.2, 0.62), (3.3, 0.62), (3.2, -2.5)], z=Z, color="#8a867c", seg=32)
    m.disc(3.2, 0.05, y=0.1, z=Z, color="#0c0b0a", seg=28)
    for x, z, a in ring(16, 4.0):
        m.slab(0.5, 0.05, 0.7, x=x, y=0.64, z=Z + z, rot=a, color="#e0b020" if int(a / 22.5) % 2 else "#1c1c1c")
    T = 26.0
    for s, n in ((-1, "lidl"), (1, "lidr")):
        m.move(n, dir=(s, 0, 0), slide=[(0, 0), (2, 0), (4.5, 3.6), (20, 3.6), (23, 0), (T, 0)])
        with m.group(n):
            half = [(3.4 * math.sin(math.pi * k / 10), 3.4 * math.cos(math.pi * k / 10)) for k in range(11)]
            o = [(s * a, b) for a, b in half]
            m.part("loft", 0, 0.66, Z, pts=o[::s], prof=[(0, 0), (0, 0.28), (-0.12, 0.34)], color="#6e7468", mat="metal")
            m.slab(0.3, 0.05, 5.8, x=0.35 * s, y=1.02, z=Z, color="#e0b020")
            for q in (-1.4, 1.4):
                m.slab(1.8, 0.16, 0.24, x=1.6 * s, y=1.06, z=Z + q, color="#4a4e46")
    for s in (-1, 1):   # the rails the lids run on
        for q in (-2.4, 2.4):
            m.slab(4.2, 0.6, 0.2, x=6.2 * s, y=0.32, z=Z + q, color="#4a4c4a")
    m.move("rocket", dir=(0, 1, 0), slide=[(0, -9.5), (4.5, -9.5), (9, 0), (13.5, 0.6), (15, 0.6), (19.5, -9.5), (T, -9.5)], show=[(4, 20)])
    with m.group("rocket"):
        m.turned([(0.7, 0.4), (0.9, 0.9), (1.15, 1.4), (1.2, 6.0), (1.05, 7.4), (0.55, 8.7), (0, 9.4)], z=Z, color="#e8e2d2", seg=20, mat="paint")
        m.turned([(1.23, 2.6), (1.23, 3.1)], z=Z, color="#c82a20", seg=20)
        m.turned([(1.08, 7.3), (0.56, 8.75), (0, 9.46)], z=Z, color="#c82a20", seg=20, mat="paint")
        for a in range(4):
            with m.at(0, 0, Z, rot=45 + 90 * a):
                m.part("plate", 0, 1.9, -1.7, roll=90, pts=[(-1.9, 0.5), (0.4, 0.5), (1.9, 0.5), (0.3, -0.7), (-1.5, -0.8)], thick=0.16, color="#c82a20")
        m.part("loft", 0, 4.6, Z - 1.14, pitch=-90, pts=[(-0.32, 1.1), (-0.56, 0.4), (-0.3, -1.4), (0.3, -1.4), (0.56, 0.4), (0.32, 1.1)], prof=[(0, 0), (0, 0.12)], color="#4a2c1c")
        m.slab(0.09, 1.5, 0.05, y=4.5, z=Z - 1.32, color="#e0b040")
        m.slab(0.5, 0.09, 0.05, y=4.8, z=Z - 1.32, color="#e0b040")
        dummy(m, 0, Z + 0.15, 9.1, 180, 0.75)
    m.vent("fire", 0, 0.7, Z - 1.6, rate=22, r=1.0, wide=1.6, when="5:18:26")
    m.vent("smoke", -1.8, 0.7, Z - 2.4, dir=(-2.0, 1.4, -0.8), rate=12, r=1.6, color="#d8d2c4", alpha=0.7, when="4.4:18.5:26")
    m.vent("smoke", 1.8, 0.7, Z - 2.4, dir=(2.0, 1.4, -0.8), rate=12, r=1.6, color="#d8d2c4", alpha=0.7, when="4.4:18.5:26")
    m.lattice((-4.6, 0.1, Z + 4.4), (-4.6, 11.0, Z + 4.4), 0.7, "#a83a28", n=10, r=0.08, thin=0.045)   # the tower with its arm
    m.move("arm", at=(-4.6, 7.0, Z + 4.4), axis="y", turn=[(0, 0), (12, 0), (14, 46), (15, 46), (19, 0), (T, 0)])
    with m.group("arm"):
        m.lattice((-4.2, 7.0, Z + 4.0), (-1.4, 7.0, Z + 1.0), 0.3, "#e0b020", n=6, r=0.05, thin=0.03)
    m.part("sphere", -4.6, 11.4, Z + 4.4, r=0.3, seg=8, color="#ff3a20", emit=0.95)
    # the bunker with its slit, dummies behind the wall of sandbags, a clock that never gets to nought
    m.part("loft", 8.2, 0, 14.6, pts=rect(6.4, 4.4), prof=[(0, 0), (-0.5, 2.3), (-0.8, 2.5)], color="#87836f")
    m.slab(4.4, 0.5, 0.2, x=8.2, y=1.6, z=12.6, color="#ffd890", emit=0.7)
    m.slab(3.6, 1.6, 0.2, x=8.2, y=3.4, z=13.6, color="#16181a")
    m.text("00:01", 8.2, 3.4, 13.46, 0.85, "#ff4a2a", emit=0.95)
    m.tube([(9.6, 2.4, 15.4), (9.6, 4.0, 15.4), (9.6, 4.0, 14.9)], 0.12, "#5a5e58", n=2, seg=6)
    for k in range(9):
        for q in range(2):
            m.part("cushion", 5.4 + 0.75 * k + 0.36 * q, 0.2 + 0.28 * q, 9.6, w=0.72, d=0.42, h=0.3, color=("#b8a47c", "#a89468")[k % 2])
    for k in range(4):
        dummy(m, 6.2 + 1.4 * k, 10.7, 0.05, 90 if k < 2 else 80)
    for x, z, rot in ((-10.6, 2.0, 215), (10.8, 3.4, 145), (-10.8, 16.4, 325)):
        m.bar((x, 0, z), (x, 5.0, z), 0.08, "#4a4c48")
        with m.at(x, 5.0, z, rot=rot, pitch=30):
            m.box(1.4, 0.5, 0.3, color="#26272b")
            m.slab(1.2, 0.36, 0.03, z=-0.17, color="#fff4dc", emit=0.95)
    hazard(m, -11.6, 11.6, 0.7)
    m.board("STAND WELL BACK", -6.8, 1.5, 1.6, 0.5, lean=40, legs=1)
    m.light(0, 2.6, Z - 5.2, "#ffd0a0")


scene(V, "mark_prv_silo", "mark 1", "box 25 19", "near 2", "tall 9", "put mark_silo x=0 z=0", track="prv_runway")


@model(V, "the giant gun, 30 x 15 m: Mourning Glory on her railway carriage, she lifts her barrel and fires a coffin over the hills", "lamp=1")
def mark_gun(m):
    m.floor(30, 14, z=7.6, color=SAND, h=0.05, corner=2.5)
    for s in (-1, 1):
        for q in (-1, 1):
            m.slab(29, 0.18, 0.14, y=0.36, z=8.4 + 1.6 * s + 0.72 * q, color="#6a625a")
    for k in range(24):
        m.slab(0.4, 0.16, 5.4, x=-13.8 + 1.2 * k, y=0.18, z=8.4, color=("#5a4632", "#64503a")[k % 2])
    for s in (-1, 1):   # the carriage: two trucks of wheels, a long bed
        for k in range(4):
            for q in (-1, 1):
                for w in (-1, 1):
                    m.disc(0.55, 0.16, x=6.2 * s + (k - 1.5) * 1.4, y=0.98, z=8.4 + 1.6 * q + 0.72 * w, pitch=90, color="#3a3c38", seg=14)
        m.block(6.2, 1.0, 5.0, x=6.2 * s, y=1.3, z=8.4, corner=0.15, color="#4c5236", mat="paint")
    for q in (-1, 1):
        m.part("plate", 0, 3.2, 8.4 + 1.7 * q, pitch=90, pts=[(-9.4, -0.5), (9.4, -0.5), (9.0, 0.6), (4.0, 1.7), (-4.0, 1.7), (-9.0, 0.6)], thick=0.4, color=OLIVE, mat="paint")
        for k in range(9):
            m.disc(0.22, 0.46, x=-8 + 2 * k, y=3.0, z=8.4 + 1.7 * q, pitch=90, color="#6c7250", seg=8)
        m.railing([(-9.0, 3.9, 8.4 + 2.0 * q), (-4.4, 3.9, 8.4 + 2.0 * q)], 0.9, "#3a3c34", every=1.2)
        m.disc(0.85, 0.5, x=2.4, y=5.2, z=8.4 + 1.55 * q, pitch=90, color="#3a3e2c", seg=16)
    m.slab(4.4, 0.16, 3.4, x=-7.0, y=3.86, z=8.4, color="#6c6a52")
    T = 15.0
    m.move("lift", at=(2.4, 5.2, 8.4), axis="z", turn=[(0, 0), (2, 0), (6, 30), (11, 30), (14, 0), (T, 0)])
    m.move("barrel", on="lift", dir=(-1, 0, 0), slide=[(0, 0), (7.98, 0), (8.08, 2.4), (8.3, 2.4), (10.2, 0), (T, 0)])
    with m.group("lift"):
        m.block(7.0, 1.9, 2.1, x=1.6, y=4.3, z=8.4, corner=0.3, edge=0.2, color="#565c3e", mat="paint")
        m.tube([(-2.0, 6.5, 8.4), (3.6, 6.5, 8.4)], 0.28, "#8c9094", seg=8, mat="metal")
    with m.group("barrel"):
        m.turned([(0.0, 3.0), (1.0, 2.9), (1.1, 1.8), (0.95, 0.9), (0.85, -2.0), (0.66, -5.0), (0.56, -13.0), (0.74, -13.2), (0.76, -14.4), (0.5, -14.5), (0.42, -13.6)], x=2.4, y=5.25, z=8.4, color="#454a34", seg=20, rot=90, pitch=90, mat="paint")
        for x in (8.6, 10.6):
            m.part("ring", x, 5.25, 8.4, roll=90, r=0.64, thick=0.09, seg=18, color="#e0e0d0")
        # the kills on her barrel: small crosses
        for k in range(8):
            m.slab(0.5, 0.05, 0.1, x=4.6 + 0.5 * k, y=6.1 - 0.035 * k, z=8.4, color="#e8e4d4")
            m.slab(0.12, 0.05, 0.34, x=4.7 + 0.5 * k, y=6.1 - 0.035 * k, z=8.4, color="#e8e4d4")
    m.vent("fire", 15.0, 12.5, 8.4, dir=(9, 5, 0), rate=60, r=1.9, when="8:8.3:15")
    m.vent("smoke", 15.6, 12.9, 8.4, dir=(5, 3, 0), rate=30, r=2.4, wide=0.8, color="#c8c0b0", alpha=0.75, when="8:9:15")
    m.vent("glow", 15.0, 12.5, 8.4, r=16.0, color="#ffd080", when="8:8.25:15")
    m.text("MOURNING GLORY", 0, 3.4, 6.44, 0.8, "#e8d8a0")
    # shells: coffins with brass caps on a trolley, a crane to hand them up; the crew of dummies
    for k in range(3):
        m.coffin(9.2 + 1.5 * k, 0.35, 3.0, s=1.0, color="#5a5e3e", trim="#d8b040")
    m.slab(4.8, 0.2, 2.6, x=10.7, y=0.24, z=3.0, color="#4a4438")
    m.bar((12.4, 0, 12.4), (12.4, 5.4, 12.4), 0.16, "#4a4c40")
    m.tube([(12.4, 5.4, 12.4), (11.0, 6.4, 10.6), (9.6, 6.2, 8.8)], 0.12, "#4a4c40", n=3, seg=6)
    m.bar((9.6, 6.2, 8.8), (9.6, 3.0, 8.8), 0.02, "#1a1a1a", seg=3)
    for x, z, rot in ((-6.2, 3.4, 60), (-4.6, 3.0, 20), (4.0, 3.4, -40), (-7.0, 7.6, 90)):
        dummy(m, x, z, 0.05 if z < 6 else 3.94, rot)
        if z < 6:
            m.ball(0.2, x, 1.05, z, color="#5a6040", seg=8, ry=0.12)
    hazard(m, -14.6, 14.6, 1.0, y=0.06)
    for x in (-13, 13):
        m.bar((x, 0, 2.2), (x, 4.6, 2.2), 0.08, "#4a4c48")
        m.box(1.3, 0.45, 0.3, x=x, y=4.6, z=2.1, pitch=30, color="#26272b")
        m.slab(1.1, 0.32, 0.03, x=x, y=4.5, z=1.92, pitch=30, color="#fff4dc", emit=0.95)


scene(V, "mark_prv_gun", "mark 1", "box 31 15", "near 2", "tall 9", "put mark_gun x=0 z=0", track="prv_noman")


def ranch(m, x, z, w, d, h, wall, roof, rot=0.0, broken=0):
    """A little house of the dummy town, half its front blown off if broken."""
    with m.at(x, 0.05, z, rot=rot):
        t = 0.16
        m.slab(w, 0.1, d, y=0.05, color="#8a7a60")
        m.slab(w, h, t, y=h / 2, z=d / 2, color=wall)
        for s in (-1, 1):
            m.slab(t, h, d, x=s * w / 2, y=h / 2, color=wall)
        if broken:
            m.slab(w * 0.24, h * 0.8, t, x=-w * 0.38, y=h * 0.4, z=-d / 2, color=wall)
            for k in range(5):
                m.slab(0.7, 0.08, 0.3, x=-w * 0.1 + 0.6 * k, y=0.14, z=-d / 2 - 0.5 + 0.2 * (k % 3), rot=37 * k, color=wall)
        else:
            m.slab(w, h, t, y=h / 2, z=-d / 2, color=wall)
            m.pane(w * 0.24, h * 0.4, -w * 0.28, h * 0.55, -d / 2 - t * 0.55)
            m.pane(w * 0.24, h * 0.4, w * 0.3, h * 0.55, -d / 2 - t * 0.55)
            m.slab(0.9, h * 0.8, 0.06, y=h * 0.4, z=-d / 2 - t * 0.6, color="#c8382a")
        if not broken:
            m.gable(w, d, h - 0.02, h + 1.3, wall=wall, roof=roof, over=0.35)
        else:   # only the back half of the roof left, rafters before it
            m.slab(w + 0.6, 0.1, d * 0.62, y=h + 0.62, z=d * 0.27, pitch=30, color=roof)
            for k in range(6):
                m.bar((-w / 2 + 0.3 + k * (w - 0.6) / 5, h + 1.2, 0), (-w / 2 + 0.3 + k * (w - 0.6) / 5, h + 0.05, -d / 2), 0.05, "#7a6248", seg=4)


@model(V, "Doom Town, 31 x 19 m: painted houses before the bomb, dummy families at their dinner, the lawn, the barbecue; a siren", "lamp=1")
def mark_doomtown(m):
    r = random.Random(6)
    m.floor(31, 18.4, z=9.6, color="#a8986c", h=0.04, corner=2.0)
    m.slab(30, 0.03, 3.0, y=0.05, z=2.4, color="#5c5a56")
    for k in range(9):
        m.slab(1.4, 0.03, 0.14, x=-13 + 3.2 * k, y=0.075, z=2.4, color="#e0c060")
    for x, w, wall, roof, b in ((-10.4, 6.0, "#e0a0a0", "#5a7a8a", 0), (-2.6, 6.6, "#a0c8c0", "#8a4a3a", 1), (6.0, 6.0, "#e0d090", "#4a6a4a", 0)):
        ranch(m, x, 11.0, w, 5.0, 2.5, wall, roof, 0, b)
        m.slab(6.8, 0.04, 3.6, x=x, y=0.07, z=6.4, color="#7a9a4a")   # lawns of plastic
        for k in range(9):
            m.slab(0.1, 0.7, 0.04, x=x - 3.2 + 0.8 * k, y=0.4, z=4.5, color="#f0ece0")
        m.slab(6.6, 0.08, 0.05, x=x, y=0.5, z=4.5, color="#f0ece0")
        m.bar((x + 2.9, 0, 4.2), (x + 2.9, 1.0, 4.2), 0.04, "#8a6a4a")
        m.box(0.3, 0.26, 0.5, x=x + 2.9, y=1.1, z=4.2, color="#c83a2a")
    # behind the missing wall: the family at table
    m.slab(1.9, 0.08, 1.0, x=-2.4, y=0.85, z=10.4, color="#8a5a34")
    for s in (-1, 1):
        for q in (-1, 1):
            m.bar((-2.4 + 0.8 * s, 0.1, 10.4 + 0.4 * q), (-2.4 + 0.8 * s, 0.85, 10.4 + 0.4 * q), 0.04, "#8a5a34", seg=4)
    for x, z, rot, s in ((-3.8, 10.4, 180, 1.0), (-1.0, 10.4, 0, 1.0), (-2.4, 11.4, -90, 0.75)):
        dummy(m, x, z, 0.12, rot, s)
    m.ball(0.26, -2.4, 1.02, 10.4, color="#a8642c", seg=9)
    m.pane(0.7, 0.5, -4.6, 1.2, 12.9, shop=1)
    # the garden: barbecue, sun lounger, a car on blocks, the child on its swing
    m.turned([(0.1, 0), (0.06, 0.6), (0.4, 0.75), (0.45, 0.95), (0, 0.9)], -9.0, 0.05, 6.4, color="#2a2a2c", seg=12)
    m.disc(0.38, 0.03, x=-9.0, y=0.97, z=6.4, color="#ff6a2a", emit=0.85, seg=12)
    m.vent("smoke", -9.0, 1.1, 6.4, rate=2.4, r=0.5, alpha=0.4)
    dummy(m, -9.9, 6.6, 0.08, 150)
    dummy(m, -11.8, 6.0, 0.25, 0, pitch=0)
    for s in (-1, 1):
        m.bar((3.6 + 0.0, 0, 6.2 + 0.7 * s), (4.0, 2.3, 6.2), 0.05, "#c83a2a")
        m.bar((7.4 + 0.0, 0, 6.2 + 0.7 * s), (7.0, 2.3, 6.2), 0.05, "#c83a2a")
    m.bar((4.0, 2.3, 6.2), (7.0, 2.3, 6.2), 0.05, "#c83a2a")
    m.move("swing", at=(5.5, 2.3, 6.2), axis="x", swing=34, period=2.4)
    with m.group("swing"):
        for s in (-0.3, 0.3):
            m.bar((5.5 + s, 2.3, 6.2), (5.5 + s, 0.7, 6.2), 0.02, "#c8c8c8", seg=3)
        m.slab(0.7, 0.05, 0.3, x=5.5, y=0.7, z=6.2, color="#5a3a24")
        dummy(m, 5.5, 6.2, 0.72, 90, 0.7)
    m.part("shell", 12.6, 0.05, 6.4, of="shell_wagon", color="#8ac0c8", rot=8, seed=5, lights=0)
    # the tower with the thing on top, the siren, the board
    m.lattice((12.4, 0, 14.6), (12.4, 9.0, 14.6), 0.75, "#8c9094", n=9, r=0.07, thin=0.04)
    m.slab(2.4, 0.14, 2.4, x=12.4, y=9.1, z=14.6, color="#6a5a44")
    m.turned([(0, 9.2), (0.7, 9.5), (0.95, 10.3), (0.7, 11.1), (0, 11.4)], 12.4, 0, 14.6, color="#2a2c28", seg=16, mat="paint")
    for a in range(4):
        with m.at(12.4, 11.2, 14.6, rot=45 + 90 * a):
            m.slab(0.06, 0.8, 0.7, z=-0.45, color="#c83a2a")
    m.text("OOPS", 12.4, 10.35, 13.66, 0.55, "#f0e8d0")
    m.part("sphere", 12.4, 9.0, 13.3, r=0.2, seg=7, color="#ff3a20", emit=0.95)
    m.bar((-14.2, 0, 14.6), (-14.2, 6.0, 14.6), 0.12, "#6a6c68")
    m.move("siren", at=(-14.2, 0, 14.6), axis="y", speed=80)
    with m.group("siren"):
        for s in (-1, 1):
            m.turned([(0.16, 0), (0.24, 0.5), (0.62, 1.1), (0.56, 1.1), (0.1, 0.3)], -14.2, 6.3, 14.6, color="#e0b020", seg=12, pitch=90 * s)
    m.board(("DOOM TOWN", "POP. 0"), 1.8, 4.6, 16.6, 0.8, color="#c83a2a", back="#f0e8d0", lean=30, legs=1)
    for x in (-14, -6, 2, 10):
        m.lamppost(x, 0.8, 4.2)


scene(V, "mark_prv_doomtown", "mark 1", "box 32 19", "near 1.5", "tall 9", "put mark_doomtown x=0 z=0", track="prv_shellshock")


@model(V, "the balloon on its rope, 22 x 16 m: a grey whale with fins and a painted grin, a basket of dummies, the winch lorry", "lamp=1")
def mark_blimp(m):
    m.floor(21, 14, z=7.8, color=SAND, h=0.05, corner=3.0)
    for x, z, a in ring(3, 5.6, 85):
        m.box(0.9, 0.7, 0.9, x=x, y=0.35, z=8 + z, color=CONC)
    m.move("winch", at=(0, 1.2, 9.0), axis="x", swing=200, period=14)
    m.move("up", dir=(0, 1, 0), slide=[(0, 0), (6, 2.4), (12, 0)])
    m.move("sway", on="up", at=(0, 6, 9.0), axis="y", swing=11, period=9)
    m.move("nod", on="sway", at=(0, 7, 9.0), axis="x", swing=4, period=5)
    with m.group("nod"):
        m.turned([(0, -7.4), (0.9, -7.1), (2.0, -5.6), (2.7, -3.2), (2.85, -0.6), (2.5, 2.2), (1.6, 4.8), (0.6, 6.6), (0, 7.0)], y=9.5, z=9.0, color="#b4b8bc", seg=24, pitch=90, ribs=12, rib=0.018, rot=90)
        for a, c in ((0, "#c83a2a"), (120, "#c83a2a"), (240, "#c83a2a")):
            with m.at(0, 9.5, 9.0, rot=90):
                with m.at(roll=a):
                    m.part("loft", 0, 1.2, 4.9, pts=[(-0.36, -1.7), (0.36, -1.7), (0.3, 1.8), (-0.3, 1.8)], prof=[(0, 0), (-0.16, 2.2), (-0.3, 2.4)], color=c)
        # a shark's grin on the side one sees
        for k in range(9):
            m.part("cone", 5.8 - 0.42 * k, 9.05 - 0.11 * abs(k - 1), 9.0 - 1.4 - 0.22 * min(k, 5), r=0.19, len=0.5, pitch=-90, seg=4, color="#f4f0e4")
        m.ball(0.42, 5.0, 10.5, 7.45, color="#f4f0e4", seg=10)
        m.ball(0.21, 5.12, 10.5, 7.1, color="#16161a", seg=8)
        with m.at(-0.6, 11.35, 6.55, pitch=44):
            m.text("GRAVES & SONS", 0, 0, 0, 0.85, "#c83a2a")
        for x in (-2.2, 0, 2.2):
            for z in (-0.9, 0.9):
                m.bar((x, 7.4, 9.0 + z * 1.4), (x * 0.5, 5.4, 9.0 + z * 0.7), 0.025, "#2a2a2a", seg=3)
        m.block(2.6, 1.0, 1.5, y=4.5, z=9.0, corner=0.15, color="#8a6a40")
        for x, rot in ((-0.7, 60), (0.2, 90), (0.9, 130)):
            dummy(m, x, 9.0, 4.75, rot, 0.9)
        m.bar((0, 4.5, 9.0), (0, 0.8, 9.0), 0.05, "#2a2a2a", seg=4)
        m.part("sphere", 0, 4.3, 9.0, r=0.2, seg=7, color="#ff3a20", emit=0.95)
    m.part("shell", 0, 0.05, 10.2, of="shell_flat", color=OLIVE, rot=90, seed=3, lights=0)
    with m.group("winch"):
        m.disc(0.62, 1.2, y=1.2, z=9.0, roll=90, color="#8a8c80", seg=14)
        for a in range(4):
            with m.at(0, 1.2, 9.0, pitch=90 * a):
                m.slab(1.26, 0.12, 0.12, y=0.6, color="#e0b020")
    for x, z in ((-8, 3), (8, 3)):   # its smaller sisters, still on the ground
        with m.at(x, 0, z + 1.5, rot=20 * (1 if x < 0 else -1)):
            m.turned([(0, -2.4), (0.7, -1.9), (1.0, -0.6), (0.8, 1.0), (0.2, 2.3), (0, 2.4)], y=1.0, color="#b4b8bc" if x < 0 else "#8a9a6a", seg=14, pitch=90, rot=90)
            m.part("ring", 0, 0.15, 0, r=0.7, thick=0.12, seg=12, color="#5a4a34")
    m.board("DO NOT POP", 0, 1.0, 2.2, 0.62, lean=40, legs=1)


scene(V, "mark_prv_blimp", "mark 1", "box 22 16", "near 2", "tall 11", "put mark_blimp x=0 z=0", "put fig_worker x=3 z=7 rot=120", track="prv_salute")
