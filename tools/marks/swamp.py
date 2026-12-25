"""The swamp's landmarks: a church that sank, a paddle steamer aground, the witch's house, a flying boat full of
alligators; and an airboat that goes round and round."""
from common import *

V = "swamp"
MOSS, ROT, MUD = "#4a5a34", "#4c4030", "#2e2a20"


def pond(m, pts, x=0.0, z=0.0, color="#1c2a22", rim="#33301f"):
    """Bog water with a muddy rim; w and d tell the plants to stay out."""
    big = [(a * 1.07, b * 1.07) for a, b in pts]
    m.part("loft", x, 0.0, z, pts=big, prof=[(0.3, 0), (0, 0.06), (-0.3, 0.09)], color=rim, corner=1.2)
    m.part("loft", x, 0.075, z, pts=pts, prof=[(0, 0), (0, 0.03)], color=color, mat="water", corner=1.4)


def blob(rx, rz, n=14, seed=1, wild=0.16):
    r = random.Random(seed)
    return [(math.cos(2 * math.pi * k / n) * rx * r.uniform(1 - wild, 1), math.sin(2 * math.pi * k / n) * rz * r.uniform(1 - wild, 1)) for k in range(n)]


def reeds(m, spots, color="#6a7a3a"):
    for x, z in spots:
        r = random.Random(int(x * 31 + z * 17))
        for k in range(7):
            a, q = r.uniform(0, 6.28), r.uniform(0, 0.4)
            h = r.uniform(0.9, 1.8)
            m.bar((x + math.cos(a) * q, 0, z + math.sin(a) * q), (x + math.cos(a) * (q + 0.25), h, z + math.sin(a) * (q + 0.25)), 0.03, tint(color, r.uniform(0.8, 1.2)), seg=3)
            if k % 3 == 0:
                m.bar((x + math.cos(a) * (q + 0.2), h * 0.82, z + math.sin(a) * (q + 0.2)), (x + math.cos(a) * (q + 0.25), h, z + math.sin(a) * (q + 0.25)), 0.07, "#5a3a22", seg=5)


@model(V, "a church that sank into the bog, 22 x 18 m: the leaning steeple still rings, light in the windows below the water line", "lamp=1")
def mark_church(m):
    pond(m, blob(10.6, 8.6, seed=4), z=9.4)
    WALL, ROOF = "#b8ae98", "#4a4a44"
    # the nave, one side deeper than the other
    with m.at(2.6, -1.9, 10.4, rot=-14, pitch=5, roll=-7):
        m.gable(12.0, 6.6, 4.4, 8.2, wall=WALL, roof=ROOF, over=0.4)
        for s in (-1, 1):
            for k in range(4):
                x = -4.4 + 2.9 * k
                m.part("loft", x, 0, 3.32 * s, pitch=-90 * s, pts=[(-0.55, 2.2 * s), (0.55, 2.2 * s), (0.55, 3.6 * s), (0, 4.3 * s), (-0.55, 3.6 * s)][::s], prof=[(0, 0), (0, 0.06)], color="#f0b050", emit=0.7)
                m.slab(0.4, 4.4, 0.7, x=x - 1.45, y=2.2, z=3.5 * s, color="#9a907c")
        for x, z, w, d in ((1.6, -1.6, 2.4, 1.8), (-3.0, 1.4, 1.6, 1.4)):   # holes in the roof, the beams bare
            m.slab(w, 0.06, d, x=x, y=8.2 - abs(z) * 1.15 + 0.35, z=z, pitch=-49 if z < 0 else 49, color="#14120e")
            for q in range(3):
                m.slab(0.14, 0.1, d, x=x - w / 2 + (q + 0.5) * w / 3, y=8.2 - abs(z) * 1.15 + 0.4, z=z, pitch=-49 if z < 0 else 49, color="#6a563c")
    # the steeple leans the other way
    with m.at(-5.6, -1.4, 7.6, rot=8, pitch=-6, roll=11):
        m.slab(3.8, 8.0, 3.8, y=4.0, color=tint(WALL, 0.95))
        for h in (3.0, 7.9):
            m.slab(4.1, 0.3, 4.1, y=h, color="#9a907c")
        for a in range(4):
            with m.at(0, 0, 0, rot=90 * a):
                m.part("loft", 0, 0, -1.92, pitch=-90, pts=[(-0.7, 5.0), (0.7, 5.0), (0.7, 6.5), (0, 7.3), (-0.7, 6.5)], prof=[(0, -0.04), (0, 0.04)], color="#181612")
                m.slab(1.4, 0.1, 0.06, y=5.6, z=-1.98, color="#7a705c")
        m.turned([(2.95, 8.0), (2.7, 8.3), (0.08, 14.6), (0, 14.6)], color=ROOF, seg=4, rot=45, crease=20)
        m.bar((0, 14.4, 0), (0, 16.4, 0), 0.08, "#c8a040", mat="metal")
        m.bar((-0.55, 15.7, 0), (0.55, 15.7, 0), 0.08, "#c8a040", mat="metal")
        m.disc(0.8, 0.08, y=4.2, z=-1.95, pitch=90, color="#e8e0c8", seg=18)
        m.bar((0, 4.2, -2.02), (0.1, 4.75, -2.02), 0.05, "#1a1a1a", seg=4)
        m.bar((0, 4.2, -2.02), (-0.4, 4.05, -2.02), 0.05, "#1a1a1a", seg=4)
        m.move("bell", at=(0, 7.2, 0), axis="z", swing=26, period=2.6)
        with m.group("bell"):
            m.turned([(0.72, 5.7), (0.66, 5.85), (0.42, 6.2), (0.34, 6.7), (0.12, 6.9), (0, 6.9)], color="#c89a40", seg=14, mat="metal")
            m.bar((0, 6.9, 0), (0, 7.2, 0), 0.06, "#3a3428")
    for x, z, a, t in ((-9.4, 4.0, 12, 10), (-7.8, 2.6, -8, -14), (-1.4, 2.4, 4, 8), (0.9, 3.0, -10, -9), (7.6, 3.2, 14, 12), (9.4, 5.6, -20, 6)):
        with m.at(x, -0.15, z, rot=a, roll=t):
            m.part("loft", 0, 0, -0.1, pitch=-90, pts=[(-0.45, 0), (0.45, 0), (0.45, 0.9), (0.2, 1.2), (-0.2, 1.2), (-0.45, 0.9)], prof=[(0, -0.1), (0, 0.1)], color="#8c8a80")
            m.slab(0.95, 0.05, 0.3, y=1.05, color=MOSS)
    with m.at(4.6, 0.1, 2.6, rot=70):   # a punt with a lantern
        m.part("loft", pts=[(-0.5, -1.6), (0.5, -1.6), (0.62, 0.6), (0.4, 1.8), (-0.4, 1.8), (-0.62, 0.6)], prof=[(-0.15, 0), (0, 0.3), (-0.07, 0.32), (-0.1, 0.1)], color=ROT)
        m.bar((0, 0.2, 1.4), (0, 1.5, 1.4), 0.05, ROT)
        m.ball(0.17, 0, 1.45, 1.2, color="#ffc060", seg=8, emit=0.95)
        m.light(0, 1.4, 1.1, "#8a5a28")
    m.light(1.6, 1.4, 6.4, "#8a5a28")
    m.light(-5.6, 3.6, 4.6, "#8a6434")
    reeds(m, ((-10.4, 7), (-10, 11.6), (9.9, 8), (9.4, 12.4), (4.2, 1.4), (-4.4, 1.2), (6.6, 16.6), (-7, 16.4)))
    for k in range(3):
        m.vent("bubble", -8 + 7 * k, 0.12, 4.2 + k, rate=1.4, r=0.2)


scene(V, "mark_swp_church", "mark 1", "box 23 19", "near 2", "tall 13", "put mark_church x=0 z=0", "put gator x=-10 z=2.2 rot=70", track="swp_moor")


@model(V, "a paddle steamer aground, 30 x 16 m: down by the bow, two crooked funnels, her red wheel still turning in the mud", "lamp=1")
def mark_steamer(m):
    pond(m, blob(14.6, 7.4, 18, 7), z=8.4)
    WHITE, RED = "#e2dccb", "#a82a20"
    with m.at(0.8, -0.5, 8.4, rot=6, roll=-3.4, pitch=2.5):
        hull = [(-12.4, 0), (-9.6, -2.6), (9.4, -2.7), (10.0, -2.3), (10.0, 2.3), (9.4, 2.7), (-9.6, 2.6)]
        m.part("loft", 0, 0, 0, pts=hull, prof=[(-0.5, -0.4), (0, 0.6), (0.1, 1.6), (0.25, 1.75), (0.25, 1.95)], color="#6a2a22")
        m.part("loft", 0, 1.9, 0, pts=hull, prof=[(0.15, 0), (0.15, 0.08)], color="#8a7a5c")
        for f, (x0, x1, w) in enumerate(((-7.4, 8.4, 1.9), (-5.8, 7.2, 1.6))):   # two decks: a house, a gallery, posts, rails
            y = 2.0 + 2.7 * f
            m.slab(x1 - x0, 2.4, 2 * w, x=(x0 + x1) / 2, y=y + 1.2, color=WHITE)
            n = 7 - f
            for s in (-1, 1):
                for k in range(n):
                    x = x0 + (k + 0.5) * (x1 - x0) / n
                    m.pane(0.95, 1.2, x, y + 1.3, (w + 0.03) * s, rot=0 if s < 0 else 180)
                    m.slab(0.2, 1.4, 0.06, x=x + 0.66, y=y + 1.3, z=(w + 0.04) * s, color="#3a6a5a")
                    m.slab(0.2, 1.4, 0.06, x=x - 0.66, y=y + 1.3, z=(w + 0.04) * s, color="#3a6a5a")
                    m.bar((x, y, 2.75 * s), (x, y + 2.6, 2.75 * s), 0.06, WHITE, seg=5)
                m.railing([(x0 - 0.8, y, 2.75 * s), (x1 + 0.4, y, 2.75 * s)], 0.8, WHITE, every=1.0, r=0.035)
            m.slab(x1 - x0 + 2.0, 0.16, 5.8, x=(x0 + x1) / 2, y=y + 2.62, color="#6e6a5c" if f else "#9a9078")
            m.bulbs([(x0 - 0.9, y + 2.5, -2.92), (x1 + 0.9, y + 2.5, -2.92)], 1.3, color="#ffcf80", r=0.09)
        with m.at(-3.2, 7.4, 0):   # the pilot house
            m.slab(2.4, 2.0, 2.4, y=1.0, color=WHITE)
            for a in range(4):
                with m.at(rot=90 * a):
                    m.pane(1.7, 0.9, 0, 1.25, -1.23)
            m.turned([(2.0, 2.0), (1.8, 2.2), (0.2, 3.0), (0.1, 3.5), (0, 3.6)], color=RED, seg=8)
        for z, lean in ((-1.3, -9), (1.3, 7)):   # the funnels and their crowns
            with m.at(-6.6, 4.7, z, pitch=lean, roll=5):
                m.cyl(0.42, 7.0, color="#1e1c1a", seg=14)
                m.turned([(0.44, 6.2), (0.9, 7.2), (0.86, 7.25), (0.4, 6.5)], color="#1e1c1a", seg=10, ribs=10, rib=0.12)
                m.cyl(0.44, 0.4, y=5.0, color=RED, seg=14)
        m.vent("smoke", -7.1, 12.2, -2.4, rate=1.6, r=0.9, color="#8a8a86", alpha=0.35)
        m.part("loft", 1.6, 7.6, -2.95, pitch=-90, pts=[(-4.6, -0.55), (4.6, -0.55), (4.6, 0.55), (-4.6, 0.55)], prof=[(-0.05, 0), (0, 0.12)], color="#1a2a3a")
        m.text("SWAMP QUEEN", 1.6, 7.6, -3.1, 0.8, "#e8c050", emit=0.5)
        # the wheel at the stern
        m.move("wheel", at=(12.3, 1.9, 0), axis="z", speed=-26)
        for s in (-1, 1):
            m.slab(4.6, 0.3, 0.24, x=10.9, y=1.95, z=2.35 * s, color="#7a2a20")
        with m.group("wheel"):
            for s in (-2.0, 0, 2.0):
                m.part("ring", 12.3, 1.9, s, pitch=90, r=2.35, thick=0.11, seg=20, color=RED)
                m.part("ring", 12.3, 1.9, s, pitch=90, r=1.3, thick=0.08, seg=14, color=RED)
            for k in range(10):
                a = k * 36 * math.pi / 180
                c, q = math.cos(a), math.sin(a)
                for s in (-2.0, 2.0):
                    m.bar((12.3, 1.9, s), (12.3 + 2.35 * c, 1.9 + 2.35 * q, s), 0.06, RED, seg=4)
                m.slab(0.1, 0.62, 4.3, x=12.3 + 2.3 * c, y=1.9 + 2.3 * q, roll=k * 36 - 90, color="#c84a34")
            m.bar((12.3, 1.9, -2.5), (12.3, 1.9, 2.5), 0.16, "#2a2a2a")
        m.vent("spray", 13.8, 0.7, -1.2, dir=(1.0, 2.6, -0.4), rate=6, r=0.25, color="#8a9a80", alpha=0.6)
    for k in range(5):   # what floats about: barrels, a trunk, a life belt
        x, z = ((-12.0, 4.0), (-8.4, 2.4), (6.6, 2.2), (9.8, 4.0), (-4.6, 2.6))[k]
        if k % 2:
            m.part("ring", x, 0.15, z, r=0.42, thick=0.13, seg=14, color="#e8e0d0")
        else:
            m.cyl(0.32, 0.9, x, 0.18, z, color="#6a4a30", seg=10, roll=84, rot=30 * k)
    m.light(-2, 4.2, 4.6)
    m.light(5, 4.2, 4.6)
    m.light(-3.2, 8.4, 6.0, "#ffb060")
    reeds(m, ((-13.4, 5.6), (-14, 10), (-10, 14.6), (13.8, 6), (13.6, 11.8), (4, 15.4), (-3, 15.6)))


scene(V, "mark_swp_steamer", "mark 1", "box 31 16", "near 2", "tall 12", "put mark_steamer x=0 z=0", "put gator x=-13 z=2.4 rot=20", "put gator x=8 z=1.4 rot=100", track="swp_grab")


@model(V, "the witch's house, 20 x 17 m: a crooked hut on the claws of a dead tree, a cauldron that boils green, wisps about it", "lamp=1")
def mark_witch(m):
    r = random.Random(8)
    pond(m, blob(9.0, 7.2, 14, 12), z=9.0, color="#1a3022")
    WOODY = "#4a3c30"
    for k in range(9):   # roots like claws
        a = k * 40 * math.pi / 180 + 0.2
        c, s = math.cos(a), math.sin(a)
        q = r.uniform(4.2, 6.4)
        m.tube([(c * 1.2, 4.6, 9 + s * 1.2), (c * 2.8, 4.2, 9 + s * 2.8), (c * q * 0.9, 1.8, 9 + s * q * 0.9), (c * q, -0.2, 9 + s * q)], 0.55, WOODY, n=3, seg=7, r2=0.2)
    m.turned([(2.0, 3.2), (1.7, 4.4), (2.6, 5.0), (0, 5.0)], z=9, color=WOODY, seg=10, ribs=6, rib=0.12)
    m.slab(7.4, 0.24, 6.6, y=5.05, z=9, color="#5a4836")
    m.railing([(-3.7, 5.1, 12.2), (-3.7, 5.1, 5.8), (-1.2, 5.1, 5.8)], 0.9, "#5a4836", every=0.7, r=0.05)
    m.railing([(1.2, 5.1, 5.8), (3.7, 5.1, 5.8), (3.7, 5.1, 12.2)], 0.9, "#5a4836", every=0.7, r=0.05)
    with m.at(0, 5.1, 9.6, rot=4, roll=5):   # the hut leans, its hat of a roof too
        m.part("loft", pts=rect(4.8, 4.2), prof=[(0, 0), (0.25, 3.2)], color="#6a5842")
        for k in range(9):
            m.slab(0.07, 3.2, 0.05, x=-2.2 + k * 0.55, y=1.6, z=-2.24, color="#4a3c2c")
        m.turned([(3.9, 2.9), (3.4, 3.3), (2.0, 4.8), (1.1, 6.6), (0.5, 8.0), (0, 8.4)], color="#2c2a34", seg=9, ribs=9, rib=0.04)
        m.tube([(0.1, 7.8, 0), (0.6, 8.9, 0.1), (1.5, 9.2, 0.2)], 0.4, "#2c2a34", n=3, seg=7, r2=0.06)
        m.part("ring", 0, 4.75, 0, r=2.08, thick=0.14, seg=18, color="#7a2a6a")
        for x in (-1.45, 1.45):
            m.pane(0.9, 1.0, x, 1.7, -2.26)
            m.slab(1.0, 1.1, 0.03, x=x, y=1.7, z=-2.2, color="#8aff7a", emit=0.8)
        m.slab(1.1, 2.2, 0.08, y=1.1, z=-2.28, color="#2a1e18")
        m.ball(0.1, 0.35, 1.1, -2.36, color="#c8a040", seg=6)
        m.tube([(2.2, 2.6, 1.0), (3.0, 3.2, 1.0), (2.9, 6.4, 1.1)], 0.3, "#5a5450", n=2, seg=7)
        m.vent("smoke", 2.9, 6.6, 1.1, rate=3, r=0.7, color="#5aa060", alpha=0.45)
    m.move("sign", at=(3.6, 7.4, 5.4), axis="x", swing=14, period=2.2)
    m.bar((3.6, 5.1, 5.7), (3.6, 7.5, 5.7), 0.08, "#4a3c2c")
    m.bar((3.6, 7.4, 5.9), (3.6, 7.4, 4.6), 0.06, "#4a3c2c")
    with m.group("sign"):
        m.slab(0.08, 0.8, 1.0, x=3.6, y=6.7, z=5.1, color="#2a2430")
        m.part("shell", 3.5, 6.35, 5.1, of="skull_bone", keep=0.5, sx=1.6, sy=1.6, sz=1.6, rot=-90)
    for k in range(12):   # a ladder of bones
        m.slab(1.1, 0.08, 0.12, y=0.42 * (k + 0.4), z=5.6 - 2.0 * (1 - k / 12), color=BONE)
    for s in (-0.55, 0.55):
        m.bar((s, 0, 3.4), (s, 5.2, 5.6), 0.06, BONE)
    with m.at(-6.6, 0, 3.4):   # the cauldron on its fire
        for k in range(5):
            m.bar((0.6 * math.cos(k * 1.26), 0.05, 0.6 * math.sin(k * 1.26)), (0.1, 0.35, 0), 0.09, "#3a2a1e", seg=5)
        m.turned([(0.4, 0.35), (0.95, 0.6), (1.15, 1.1), (1.0, 1.6), (1.12, 1.7), (1.0, 1.72), (0.9, 1.5)], color="#1c1c1e", seg=18)
        m.disc(0.95, 0.06, y=1.52, color="#6aff50", seg=18, emit=0.85)
        m.vent("fire", 0, 0.3, 0, rate=10, r=0.55, color="#7aff6a")
        m.vent("bubble", 0, 1.6, 0, rate=9, r=0.2, color="#a0ff80", wide=0.7)
        m.vent("steam", 0, 1.8, 0, rate=3, r=0.8, color="#7ae080", alpha=0.35)
        m.light(0, 2.0, -0.4, "#7aff6a")
    for x, z in ((-9.2, 2.0), (-3.6, 1.6), (4.2, 1.6), (7.0, 2.2), (9.4, 5.0)):   # skulls on sticks, candles in them
        m.bar((x, 0, z), (x, 1.7, z), 0.06, "#5a4836")
        m.part("shell", x, 1.7, z, of="skull_bone", keep=0.5, sx=1.7, sy=1.7, sz=1.7, rot=x * 9)
        m.ball(0.09, x, 1.84, z - 0.05, color="#ffb040", seg=5, emit=0.95)
    m.light(0, 7.0, 6.4, "#8aff7a")
    for x, z in ((-8.4, 9), (-4, 14), (5.4, 13.4), (8.4, 8.6), (3.4, 3.4)):
        m.vent("wisp", x, 1.2, z, rate=1.6, r=0.8, wide=1.6)
        m.vent("glow", x, 1.0, z, r=5.0, color="#6aff90")
    reeds(m, ((-9, 12), (9, 11.6), (6, 15.8), (-6, 15.4)))


scene(V, "mark_swp_witch", "mark 1", "box 21 18", "near 2", "tall 13", "put mark_witch x=0 z=0", "put fig_widow x=-4.6 z=2.6 rot=70", track="swp_irrlicht")


@model(V, "a flying boat that came down in the bog, 27 x 18 m: broken in two, a wing in the reeds, the last propeller turning", "lamp=1")
def mark_flyingboat(m):
    pond(m, blob(13.0, 8.4, 18, 21), z=9.2)
    BODY, STRIPE, METAL = "#b9bfc0", "#2a5a6a", "#8c9294"
    with m.at(-3.6, 0.3, 9.0, rot=62, pitch=-7, roll=9):   # the front half: nose, cockpit, the wing on its pylon
        m.turned([(0.05, -7.4), (0.7, -7.0), (1.25, -5.8), (1.5, -3.6), (1.5, 3.4), (1.44, 3.6), (0, 3.6)], y=1.1, color=BODY, seg=18, pitch=90, mat="paint")
        m.turned([(1.53, -3.6), (1.53, 3.3)], y=1.1, color=STRIPE, seg=18, pitch=90, sx=1.0)
        m.slab(2.2, 0.9, 1.4, y=2.35, z=-4.7, pitch=-20, color="#1a242a", mat="glass")
        for s in (-1, 1):
            for k in range(5):
                m.disc(0.28, 0.06, x=1.52 * s, y=1.5, z=-2.4 + 1.3 * k, roll=90, color="#20303a", seg=10, mat="glass")
        m.slab(1.0, 1.6, 2.4, y=3.0, z=-0.4, color=BODY)
        m.part("plate", -5.2, 3.9, -0.4, pts=[(-5.0, -0.9), (5.0, -1.4), (5.0, 1.5), (-5.0, 1.0)], thick=0.34, color=BODY, mat="paint")
        m.part("plate", 2.0, 3.9, -0.4, pts=[(-2.2, -1.4), (1.6, -1.4), (2.4, -0.4), (1.7, 0.3), (2.0, 1.5), (-2.2, 1.5)], thick=0.34, color=BODY, mat="paint")
        m.slab(0.9, 0.05, 1.8, x=-8.8, y=4.1, z=-0.4, color="#c83a2a")
        for x in (-3.2, 2.4):
            m.turned([(0.0, -2.6), (0.35, -2.4), (0.62, -1.6), (0.6, 0.8), (0.2, 1.4), (0, 1.4)], x=x, y=4.3, z=-0.6, color=METAL, seg=14, pitch=90, mat="metal")
        m.move("prop", at=(-3.2, 4.3, -3.2), axis="z", speed=140)
        with m.group("prop"):
            for a in range(3):
                with m.at(-3.2, 4.3, -3.2, roll=120 * a):
                    m.slab(0.24, 1.6, 0.06, y=0.85, color="#2a2a2c")
                    m.slab(0.25, 0.24, 0.07, y=1.55, color="#e0b030")
            m.ball(0.24, -3.2, 4.3, -3.25, color="#c83a2a", seg=8)
        m.vent("smoke", 2.4, 5.2, -0.6, rate=4, r=0.9, alpha=0.6, color="#3a3836")
        m.vent("fire", 2.4, 4.9, -1.2, rate=9, r=0.6)
        m.text("LAST CALL AIR", -1.55, 2.0, 0.4, 0.5, "#c83a2a", face="left")
    with m.at(7.0, 0.2, 10.4, rot=118, pitch=12, roll=-16):   # the tail, broken off
        m.turned([(1.42, -2.4), (1.46, -2.2), (1.0, 2.6), (0.45, 5.0), (0, 5.2)], y=1.0, color=BODY, seg=16, pitch=90, mat="paint")
        m.disc(1.3, 0.05, y=1.0, z=-2.2, pitch=90, color="#1c1a18", seg=16)
        for k in range(10):
            a = k * 0.628
            m.bar((1.36 * math.cos(a), 1 + 1.36 * math.sin(a), -2.2), (1.5 * math.cos(a), 1 + 1.5 * math.sin(a), -2.9 - 0.3 * (k % 3)), 0.05, METAL, seg=3)
        m.part("fin", 0, 1.6, 3.8, h=3.4, root=2.2, tip=1.2, sweep=0.9, thick=0.2, color="#c83a2a")
        for s in (-1, 1):
            m.part("plate", 1.7 * s, 1.7, 4.2, pts=[(-1.4, -0.7), (1.4, -0.5), (1.4, 0.6), (-1.4, 0.8)], thick=0.16, color=BODY)
    # alligators have taken the wing and the trunk, suitcases drift
    for x, y, z, rot, s in ((-7.6, 3.45, 12.4, 150, 1.0), (4.0, 0.12, 5.6, 40, 1.15), (-9.8, 0.1, 5.2, -30, 1.2), (8.8, 1.9, 9.8, 118, 0.9)):
        m.part("shell", x, y, z, rot=rot, of="gator_body", keep=0.35, sx=s, sy=s, sz=s, pitch=4 if y > 1 else 0)
    r = random.Random(4)
    for k in range(9):
        x, z = r.uniform(-10, 10), r.uniform(3.4, 6.4)
        m.box(0.8, 0.26, 0.5, x=x, y=0.2, z=z, rot=r.uniform(0, 180), roll=r.uniform(-8, 8), color=r.choice(("#8a4a2a", "#2a4a6a", "#a83a3a", "#4a5a3a", "#c8a860")))
    m.light(-4.4, 3.2, 5.4, "#ffa060")
    reeds(m, ((-12.6, 6), (-12, 12.6), (12.4, 7), (12, 13), (1, 16.6), (-6, 16.8)))


scene(V, "mark_swp_plane", "mark 1", "box 28 19", "near 2", "tall 7", "put mark_flyingboat x=0 z=0", "put gator x=1 z=1.6 rot=-70", track="swp_gator")


@model(V, "a pond where an airboat goes round and round, nobody at the helm any more, 20 x 13 m")
def move_airboat(m):
    pond(m, blob(9.6, 6.2, 18, 31, 0.08), z=6.6)
    n = 28
    path = [(6.6 * math.cos(-2 * math.pi * k / n), 0.12, 6.6 + 3.7 * math.sin(-2 * math.pi * k / n)) for k in range(n)]
    m.move("boat", path=path, v=5.4)
    m.move("fan", on="boat", at=(0, 1.5, 1.5), axis="z", speed=900)
    with m.group("boat"):
        m.part("loft", 0, 0, 0, pts=[(-0.95, -1.9), (-0.6, -2.5), (0.6, -2.5), (0.95, -1.9), (0.95, 2.1), (-0.95, 2.1)], prof=[(-0.2, 0), (0, 0.3), (-0.06, 0.34), (-0.1, 0.16)], color="#6a7a4a", mat="paint")
        m.slab(0.7, 0.1, 0.6, y=1.0, z=-0.1, color="#2a2a2c")
        m.slab(0.7, 0.7, 0.08, y=1.35, z=0.2, color="#2a2a2c")
        for s in (-0.3, 0.3):
            m.bar((s, 0.2, -0.3), (s, 1.0, -0.1), 0.04, "#c8ccd0", seg=4)
            m.slab(0.06, 1.5, 0.7, x=s * 2, y=1.5, z=2.2, color="#c83a2a")
        m.part("ring", 0, 1.5, 1.7, pitch=90, r=1.15, thick=0.05, seg=20, color="#c8ccd0")
        m.part("ring", 0, 1.5, 1.7, pitch=90, r=0.65, thick=0.03, seg=14, color="#c8ccd0")
        m.box(0.6, 0.6, 0.8, y=0.95, z=0.9, color="#3a3c40")
        m.tophat(0.02, 1.04, -0.1, 1.1)
        m.vent("spray", 0, 0.2, 2.4, dir=(0, 2.4, 3.0), rate=16, r=0.3, color="#aab8a0", alpha=0.55)
    with m.group("fan"):
        for k in range(2):
            m.slab(0.16, 2.1, 0.05, y=1.5, z=1.5, roll=90 * k, color="#5a3a24")
    for x, z in ((-9.6, 3), (9.4, 4), (-8.6, 10.8), (8.4, 11), (0, 13)):
        reeds(m, ((x, z),))
    m.part("rock", 0, 0, 6.6, rx=1.7, ry=0.5, rz=1.1, rough=0.2, cuts=0, split=2, seed=3, color="#4a4a30", top="#5a6a38")
    m.part("shell", 0.1, 0.4, 6.6, rot=50, of="gator_body", keep=0.35)


scene(V, "move_swp_airboat", "extra 1", "box 21 14", "near 1.5", "tall 3", "put move_airboat x=0 z=0")
