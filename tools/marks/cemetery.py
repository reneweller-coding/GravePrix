"""The cemetery's landmarks (written below) and what moves there."""
from common import *

import math

V = "cemetery"


def field(m, w, d, z0, color="#b89a50", dark="#9a7e3c", mown=0.0, seed=1):
    """Ripe corn in rows: ears that sway."""
    r = random.Random(seed)
    m.part("loft", 0, 0, z0 + d / 2, pts=rect(w, d), prof=[(0, 0), (0, 0.05)], color="#5a4a2c")
    rows = int(d / 0.9)
    for k in range(rows):
        z = z0 + (k + 0.5) * d / rows
        x0 = -w / 2 + (mown if k * d / rows < 5.2 else 0)
        if x0 > w / 2 - 1:
            continue
        x = x0
        while x < w / 2 - 0.4:
            long = min(r.uniform(1.6, 2.6), w / 2 - x)
            h = r.uniform(0.95, 1.2)
            m.part("loft", x + long / 2, 0, z, pts=rect(long, 0.62), prof=[(0.05, 0), (0, h * 0.75), (-0.2, h)], color=tint(color if k % 2 else dark, r.uniform(0.88, 1.12)), noise=0.2, group="sway", sway=0.4)
            x += long


@model(V, "a cornfield 26 x 14 m where the Reaper has moved with the times: he mows it with a combine, round after round", "lamp=1")
def move_reaper(m):
    field(m, 16.0, 5.6, 4.2, seed=3)
    m.part("loft", 0, 0.0, 7.0, pts=[(-13, -6.4), (13, -6.4), (13, 6.6), (-13, 6.6)], prof=[(0, 0), (-0.1, 0.03)], color="#8a7440", corner=3.0)
    n = 36
    path = []
    for k in range(n):   # round the corn that still stands
        a = 2 * math.pi * k / n
        c, s = math.cos(a), math.sin(a)
        path.append((10.2 * math.copysign(abs(c) ** 0.6, c), 0, 7.0 + 4.5 * math.copysign(abs(s) ** 0.6, s)))
    for k in range(46):   # stubble in the tracks
        r = random.Random(k)
        x, z = path[k % n][0] + r.uniform(-1.2, 1.2), path[k % n][2] + r.uniform(-1.2, 1.2)
        m.slab(0.9, 0.16, 0.08, x=x, y=0.1, z=z, rot=r.uniform(-20, 20), color="#c8aa60")
    m.move("combine", path=path, v=2.6)
    m.move("reel", on="combine", at=(0, 0.95, -2.7), axis="x", speed=-150)
    with m.group("combine"):
        m.block(1.9, 1.7, 3.4, y=0.75, z=0.7, corner=0.12, edge=0.08, color="#1e1e22", mat="paint")
        m.slab(1.95, 0.3, 3.2, y=1.3, z=0.7, color="#a8202a")
        m.block(1.5, 1.4, 1.2, y=1.5, z=-1.0, corner=0.1, color="#22303a", mat="glass")
        m.slab(1.6, 0.1, 1.4, y=2.95, z=-1.0, color="#a8202a")
        m.block(1.7, 0.7, 2.0, y=2.4, z=1.2, corner=0.08, color="#2a2a30")
        m.slab(1.5, 0.06, 1.8, y=3.08, z=1.2, color="#d8b050")
        m.tube([(0.9, 2.5, 1.9), (1.6, 3.4, 1.9), (2.6, 3.3, 1.9)], 0.13, "#a8202a", n=2, seg=7)
        for s in (-1, 1):
            m.part("tyre", 0.98 * s, 0.75, -0.7, roll=90, r=0.75, w=0.5, seg=18, wear=0.2, color="#1c1c1e")
            m.part("tyre", 0.95 * s, 0.45, 2.0, roll=90, r=0.45, w=0.34, seg=14, wear=0.2, color="#1c1c1e")
            m.part("sphere", 0.7 * s, 2.2, -1.65, r=0.14, seg=6, color="#fff0c0", emit=0.95)
        m.slab(4.4, 0.5, 0.9, y=0.35, z=-2.1, color="#a8202a")
        m.slab(4.4, 0.06, 0.5, y=0.12, z=-2.75, color="#c8ccd0")
        for s in (-2.2, 2.2):
            m.slab(0.08, 0.9, 1.7, x=s, y=0.55, z=-2.4, color="#7a1820")
        # the Reaper in the open roof hatch, his scythe over the shoulder
        m.turned([(0.42, 2.9), (0.36, 3.5), (0.22, 3.95), (0, 4.0)], z=-0.9, color="#141416", seg=10)
        m.turned([(0.3, 3.85), (0.33, 4.15), (0.2, 4.5), (0, 4.62)], z=-0.86, color="#141416", seg=10)
        m.part("shell", 0, 3.98, -1.02, of="skull_bone", keep=0.5, sx=1.25, sy=1.25, sz=1.25)
        m.bar((-0.7, 3.0, -0.6), (0.7, 5.0, -0.3), 0.045, "#5a4430", seg=5)
        m.part("loft", 0.7, 4.95, -0.3, pitch=-90, pts=[(0, 0), (-0.6, 0.16), (-1.3, -0.12), (-1.7, -0.6), (-1.2, -0.25), (-0.5, -0.02)], prof=[(0, -0.02), (0, 0.02)], color="#d8dce0", mat="metal")
        m.vent("smoke", 0.7, 3.3, 2.0, rate=4, r=0.5, color="#4a4640", alpha=0.5)
        m.vent("smoke", 0, 0.7, 2.6, rate=5, r=0.7, color="#c8aa60", alpha=0.45)
        m.vent("glow", 0, 1.4, -4.4, r=6.0, color="#ffe6b0")
    with m.group("reel"):
        for k in range(6):
            a = k * math.pi / 3
            m.slab(4.2, 0.07, 0.14, y=0.95 + 0.62 * math.sin(a), z=-2.7 + 0.62 * math.cos(a), pitch=-k * 60, color="#e0b030")
        for s in (-2.0, 0, 2.0):
            for k in range(3):
                m.slab(0.05, 1.24, 0.05, x=s, y=0.95, z=-2.7, pitch=60 * k, color="#e0b030")
    for k, (x, z) in enumerate(((-11.6, 12.4), (11.4, 1.6), (8.6, 13.0))):   # what he has bound already
        for q in range(3):
            m.turned([(0.34, 0), (0.18, 0.7), (0.4, 1.35), (0, 1.3)], x + 0.4 * q, 0, z + 0.3 * (q % 2), color="#c8a850", seg=8, ribs=8, rib=0.08, roll=(q - 1) * 9)
    m.light(-12, 2.4, 0.9)


@model(V, "a scarecrow in a black suit")
def scarecrow_field(m):
    m.bar((0, 0, 0), (0, 2.3, 0), 0.06, "#5a4430")
    m.bar((-1.0, 1.7, 0), (1.0, 1.7, 0), 0.05, "#5a4430")
    m.turned([(0.34, 0.8), (0.3, 1.5), (0.16, 1.85), (0, 1.88)], color="#24242a", seg=9)
    for s in (-1, 1):
        m.tube([(0.15 * s, 1.7, 0), (0.85 * s, 1.68, 0)], 0.13, "#24242a", seg=7)
        m.part("leaves", 1.0 * s, 1.68, 0, r=0.16, size=0.2, n=14, slim=0.2, color="#d0b060", col2="#a08840", core=0)
    m.ball(0.24, 0, 2.12, 0, color="#c8a868", seg=9)
    m.tophat(0, 2.28, 0, 1.4)


scene(V, "move_cem_field", "extra 1", "box 27 15", "near 2", "tall 4", "put move_reaper x=0 z=0", "put scarecrow_field x=-2 z=10.6 rot=15")


STONE, MOSSY, MARBLE = "#8c8a82", "#6a7258", "#c8c4b8"


def headstone(m, x, z, s=1.0, rot=0.0, kind=0, roll=0.0, color=STONE):
    with m.at(x, 0, z, rot=rot, roll=roll):
        if kind == 2:
            m.slab(0.2 * s, 1.5 * s, 0.18 * s, y=0.75 * s, color=color)
            m.slab(0.9 * s, 0.2 * s, 0.18 * s, y=1.05 * s, color=color)
        else:
            top = [(-0.45, 0), (0.45, 0), (0.45, 0.85), (0.28, 1.12), (0, 1.2), (-0.28, 1.12), (-0.45, 0.85)] if kind == 0 else [(-0.4, 0), (0.4, 0), (0.44, 1.0), (0, 1.35), (-0.44, 1.0)]
            m.part("loft", 0, 0, -0.09 * s, pitch=-90, pts=[(a * s, b * s) for a, b in top], prof=[(0, 0), (0, 0.18 * s)], color=color)
        m.slab(1.1 * s, 0.14 * s, 0.5 * s, y=0.07 * s, color=tint(color, 0.85))


@model(V, "the coffin maker's yard, 27 x 17 m: a workshop with a saw that sings, coffins on show in every size, one for a whole car", "lamp=1")
def mark_showroom(m):
    WOODS = ("#7a4a28", "#4a2a18", "#a8743c", "#e8e0d0", "#2a2a2e", "#8a2a22")
    m.floor(27, 16.4, z=8.4, color="#57503f", h=0.05, corner=1.5)
    m.gable(12.0, 6.6, 3.8, 6.8, x=-6.4, z=12.0, wall="#6a4a34", roof="#3a3230", over=0.5)
    m.slab(4.0, 3.0, 0.1, x=-8.6, y=1.5, z=8.64, color="#ffce80", emit=0.6)
    for k in range(3):
        m.pane(1.3, 1.3, -5.2 + 1.9 * k, 2.0, 8.64)
    m.board(("BUY ONE", "GET ONE FREE"), -6.4, 5.0, 8.0, 0.72, lean=30, back="#2a1c14", color="#ffd890", emit=0.8)
    # the saw in the open: a log goes through, back, through
    m.move("log", dir=(1, 0, 0), slide=[(0, -1.4), (5, 1.6), (6, 1.6), (7, -1.4), (8, -1.4)])
    m.move("blade", at=(-9.6, 1.2, 5.2), axis="z", speed=700)
    m.slab(5.4, 0.2, 1.3, x=-9.6, y=0.8, z=5.2, color="#5a4a3a")
    for x in (-11.8, -7.4):
        for z in (4.7, 5.7):
            m.bar((x, 0, z), (x, 0.8, z), 0.08, "#4a3a2c")
    with m.group("log"):
        m.turned([(0.34, -1.6), (0.34, 1.6), (0, 1.6)], -9.6, 1.24, 5.5, color="#8a6440", seg=10, roll=90)
        m.disc(0.33, 0.04, x=-8.0, y=1.24, z=5.5, roll=90, color="#d8b078", seg=10)
    with m.group("blade"):
        m.disc(0.9, 0.05, x=-9.6, y=1.2, z=5.0, pitch=90, color="#d0d4d8", seg=26, mat="metal")
        for x, y, a in ring(12, 0.9):
            m.slab(0.14, 0.14, 0.04, x=-9.6 + x, y=1.2 + y, z=5.0, roll=a, color="#d0d4d8")
    m.vent("spark", -9.6, 1.4, 5.0, dir=(-2.0, 2.0, -0.4), rate=9, when="0.6:4.6:8")
    m.part("rock", -12.4, 0, 6.8, rx=1.0, ry=0.8, rz=0.9, rough=0.1, cuts=0, split=2, seed=2, color="#d8b078")
    # the show: carpets, coffins in rows, one open and upright with a price
    m.slab(13.0, 0.04, 9.4, x=6.0, y=0.07, z=6.4, color="#5a1a22")
    for a in range(4):
        for b in range(2):
            x, z = 1.6 + 2.9 * a, 4.0 + 3.6 * b
            m.slab(1.5, 0.3, 2.7, x=x, y=0.2, z=z, color="#2a2624")
            m.coffin(x, 0.35, z, s=1.1, color=WOODS[(a + 3 * b) % 6], lid=(a + b) % 3 != 1, open_=0)
            m.board(("$99", "$199", "$666", "$13")[(a + b) % 4], x + 0.95, 0.75, z - 1.1, 0.24, lean=40, back="#f0e8d0", color="#1a1a1a")
    with m.at(11.4, 0, 10.6, rot=-20, pitch=0):   # the car's own
        o = [(-1.5, -3.6), (1.5, -3.6), (2.0, 1.2), (1.5, 3.6), (-1.5, 3.6), (-2.0, 1.2)]
        m.part("loft", 0, 0.1, 0, pts=o, prof=[(-0.1, 0), (0, 0.1), (0, 1.0), (-0.12, 1.04), (-0.18, 1.0), (-0.18, 0.2)], color="#2a2a2e", mat="paint")
        m.part("loft", 0, 0.2, 0, pts=o, prof=[(-0.2, 0), (-0.2, 0.1)], color="#8a1a22")
        m.part("loft", 0, 0.8, 0, pts=o, prof=[(0.03, 0), (0.04, 0.07), (0.03, 0.14)], color="#d8b040", mat="metal")
        m.part("shell", 0, 0.32, 0, of="shell_sedan", color="#a83a2a", seed=2, dent=0.05, rust=0.2)
    m.move("spin", at=(6.2, 0, 11.6), axis="y", speed=22)
    m.turned([(1.6, 0), (1.6, 0.4), (0, 0.4)], 6.2, 0, 11.6, color="#c8a040", seg=22)
    with m.group("spin"):
        with m.at(6.2, 2.9, 11.6, pitch=-90 + 12):
            m.coffin(0, -0.2, 0, s=2.0, color="#e8e0d0", trim="#d8b040", lid=False)
    m.bulbs([(-0.6, 0.12, 1.8), (12.6, 0.12, 1.8), (12.6, 0.12, 11.0)], 0.9, r=0.1)
    for x in (-13.0, -1.6, 12.8):
        m.lamppost(x, 1.2, 4.2)
    m.light(5.0, 2.6, 4.4)
    m.light(-8.6, 2.6, 6.4)


scene(V, "mark_cem_showroom", "mark 1", "box 28 17", "near 2", "tall 8", "put mark_showroom x=0 z=0", "put fig_undertaker x=3.2 z=5.8 rot=30", "put fig_widow x=8.6 z=5.6 rot=-40", track="cem_overcoat")


@model(V, "the wall of urns, 30 x 14 m: a crescent with two hundred niches, candles in every third, a pool, a slot for coins", "lamp=1")
def mark_urns(m):
    Z0, R = -4.0, 15.6
    m.floor(30, 13.4, z=7.0, color="#5a5850", h=0.06, corner=3.0)
    r = random.Random(4)
    n = 13
    for k in range(n):
        a = math.radians(-58 + 116 * k / (n - 1))
        x, z = R * math.sin(a) * 0.98, Z0 + R * math.cos(a)
        w = R * math.radians(116 / (n - 1)) * 1.02
        with m.at(x, 0, z, rot=math.degrees(-a) * -1 * -1):
            m.slab(w, 0.5, 2.0, y=0.25, color=STONE)
            m.slab(w, 4.8, 1.0, y=2.7, z=0.3, color="#6e6b62")
            m.slab(w + 0.1, 0.4, 1.7, y=5.2, z=0.1, color=STONE)
            m.slab(0.3, 4.6, 0.3, x=-w / 2, y=2.7, z=-0.3, color=STONE)
            for q in range(4):
                for b in range(4):
                    px, py = -w / 2 + (b + 0.5) * w / 4, 1.0 + 1.06 * q
                    lit = (k * 5 + q * 3 + b * 7) % 5 == 0
                    m.slab(0.6, 0.8, 0.05, x=px, y=py, z=-0.21, color="#ffb050" if lit else "#2a2824", **({"emit": 0.35} if lit else {}))
                    if (k + q * 2 + b) % 2:
                        m.turned([(0.09, 0), (0.2, 0.22), (0.08, 0.42), (0.0, 0.54)], px, py - 0.36, -0.3, color=("#c8a040", "#4a6a8a", "#8a3a2a", "#c8c4b8")[(k + b) % 4], seg=6)
            if k % 3 == 0:
                m.ball(0.26, 0, 5.7, 0.1, color=WARM, seg=8, emit=0.95)
                m.light(0, 3.0, -1.6, "#7a5c38")
    # the middle bay: a gate with an hourglass that turns
    m.move("glass", at=(0, 3.2, 6.0), axis="z", turn=[(0, 0), (8, 0), (9.4, 180), (17.4, 180), (18.8, 360)])
    m.turned([(1.5, 0), (1.5, 0.3), (1.1, 0.5), (1.1, 0.8), (0, 0.8)], z=6.0, color=MARBLE, seg=20)
    for s in (-1, 1):
        m.bar((1.35 * s, 0.7, 6.0), (1.35 * s, 3.3, 6.0), 0.12, "#c8a040", mat="metal")
        m.ball(0.2, 1.35 * s, 3.2, 6.0, color="#c8a040", seg=8)
    with m.group("glass"):
        m.bar((-1.3, 3.2, 6.0), (1.3, 3.2, 6.0), 0.07, "#c8a040", mat="metal")
        for s in (-1, 1):
            m.turned([(0.95, 0), (0.95, 0.16), (0, 0.16)], 0, 3.2 + 1.75 * s - 0.08, 6.0, color="#c8a040", seg=16, mat="metal")
        m.turned([(0.75, -1.66), (0.78, -1.2), (0.5, -0.4), (0.1, 0), (0.5, 0.4), (0.78, 1.2), (0.75, 1.66)], 0, 3.2, 6.0, color="#a8d0e0", seg=16, mat="glass")
        m.turned([(0, -1.64), (0.8, -1.62), (0.8, -1.1), (0, -0.7)], 0, 3.2, 6.0, color="#e8c060", seg=14, emit=0.4)
        for x, z, a in ring(3, 0.84):
            m.bar((x, 1.5, 6.0 + z), (x, 4.9, 6.0 + z), 0.06, "#c8a040")
    m.part("loft", 0, 0.06, 2.8, pts=[(-4.4, -1.1), (4.4, -1.1), (5.0, 0), (4.4, 1.1), (-4.4, 1.1), (-5.0, 0)], prof=[(0.3, 0), (0.3, 0.3), (0, 0.34), (0, 0.16)], color=MARBLE)
    m.part("loft", 0, 0.2, 2.8, pts=[(-4.4, -1.1), (4.4, -1.1), (5.0, 0), (4.4, 1.1), (-4.4, 1.1), (-5.0, 0)], prof=[(0, 0), (0, 0.05)], color="#1a2c38", mat="water")
    for k in range(7):
        m.ball(0.12, -3.6 + 1.2 * k, 0.36, 2.8 + 0.5 * (-1) ** k, color="#ffc060", seg=6, emit=0.95)
    for x in (-9, 9):
        m.bench(x, 5.0, rot=180 + (18 if x < 0 else -18))
        m.part("shell", x * 1.24, 0.06, 3.2, of="fig_mourner", keep=0.5, sx=0.9, sy=0.9, sz=0.9)
    m.board("STANDING ROOM ONLY", 0, 6.4, 11.0, 0.8, lean=26, back="#3a3834", color="#e8d8a0")


scene(V, "mark_cem_urns", "mark 1", "box 31 14", "near 2", "tall 7", "put mark_urns x=0 z=0", track="cem_plot")


@model(V, "the giant angel, 17 x 14 m and 13 m high: she covers her eyes at your driving; graves about her feet, four braziers", "lamp=1")
def mark_angel(m):
    Z = 8.4
    m.round_floor(8.2, z=Z, color="#4c4a44", h=0.1)
    for k, (w, h) in enumerate(((6.4, 0.6), (5.4, 0.6), (4.4, 2.2))):
        m.slab(w, h, w, y=(0.3, 0.9, 2.3)[k], z=Z, color=("#5c5a54", "#66645c", "#74716a")[k])
    m.slab(4.8, 0.3, 4.8, y=3.5, z=Z, color="#74716a")
    m.text("I CAN NOT LOOK", 0, 2.3, Z - 2.24, 0.4, "#e8d8a0")
    m.part("shell", 0, 3.6, Z, of="fig_angel", sx=4.3, sy=4.3, sz=4.3)
    for x, z, a in ring(4, 6.4, 45):
        m.turned([(0.5, 0), (0.24, 0.3), (0.2, 1.4), (0.62, 1.8), (0.66, 2.0), (0.4, 1.9), (0, 1.85)], x, 0.1, Z + z, color="#2a2a2c", seg=12)
        m.vent("fire", x, 2.0, Z + z, rate=8, r=0.6, wide=0.25)
        m.light(x, 2.9, Z + z, "#80481c")
    for k, (x, z, a) in enumerate(ring(11, 7.6, 14)):
        if abs(x) > 1.6 or z > 0:
            headstone(m, x, Z + z * 0.94, 0.95, 0, k % 3, (k * 37 % 15) - 7)
    m.vent("glow", 0, 7.0, Z - 3.4, r=12.0, color="#50607c")
    m.vent("steam", 0, 0.3, Z, rate=3, r=1.8, wide=6.0, alpha=0.22)


scene(V, "mark_cem_angel", "mark 1", "box 18 17", "near 2", "tall 13", "put mark_angel x=0 z=0", "put fig_widow x=-2 z=2.4 rot=170", track="cem_slalom")


@model(V, "the crematorium, 24 x 17 m: a temple with an oven's glow in the door, a tall chimney that makes smoke rings, a belt that feeds it", "lamp=1")
def mark_crematorium(m):
    BRICK = "#6a3a2c"
    m.floor(24, 16.4, z=8.6, color="#4e4b44", h=0.06, corner=1.5)
    m.slab(13, 5.0, 8.0, x=-2.4, y=2.5, z=11.2, color=BRICK)
    m.gable(13.2, 8.0, 5.0, 7.8, x=-2.4, z=11.2, wall=BRICK, roof="#33302e", over=0.4)
    m.slab(14.0, 0.5, 9.4, x=-2.4, y=0.25, z=10.8, color=STONE)
    for k in range(6):   # the porch of columns
        x = -8.0 + 2.24 * k
        m.turned([(0.5, 0.5), (0.5, 0.8), (0.36, 0.9), (0.3, 4.0), (0.5, 4.2), (0.5, 4.4)], x, 0, 6.2, color=MARBLE, seg=12, ribs=10, rib=0.05)
    m.slab(13.4, 0.7, 1.6, x=-2.4, y=4.8, z=6.3, color=MARBLE)
    m.part("loft", -2.4, 5.15, 5.6, pitch=-90, pts=[(-6.8, 0), (6.8, 0), (0, 2.3)], prof=[(0, 0), (0, 1.3)], color=MARBLE)
    m.text("WARM WELCOME", -2.4, 4.8, 5.44, 0.62, "#ffb050", emit=0.85)
    m.slab(2.6, 3.2, 0.1, x=-2.4, y=2.1, z=7.14, color="#ff8a30", emit=0.85)
    for s in (-1, 1):
        m.slab(1.0, 1.8, 0.06, x=-2.4 + 3.3 * s, y=2.4, z=7.14, color="#ff9a40", emit=0.6)
    m.vent("glow", -2.4, 1.6, 4.4, r=11.0, color="#ff9040")
    # the belt carries coffins in
    m.slab(1.8, 0.7, 6.0, x=-2.4, y=0.85, z=4.0, color="#2a2c2e")
    for k in range(9):
        m.disc(0.12, 1.7, x=-2.4, y=1.24, z=1.4 + 0.66 * k, roll=90, color="#8c9094", seg=6)
    m.move("belt", dir=(0, 0, 1), slide=[(0, 0), (5.4, 5.2), (5.6, 5.2), (6.0, 5.2)], show=[(0, 5.4)])
    with m.group("belt"):
        m.coffin(-2.4, 1.34, 2.2, s=0.95)
    # the chimney
    m.slab(2.8, 1.6, 2.8, x=7.2, y=0.8, z=12.4, color=STONE)
    m.turned([(1.15, 1.6), (0.8, 13.4), (0.98, 13.6), (0.98, 14.0), (0.7, 14.0), (0.66, 13.0)], 7.2, 0, 12.4, color=BRICK, seg=18)
    for y in (5.0, 9.0):
        m.turned([(1.1 - 0.03 * y, y), (1.1 - 0.03 * y, y + 0.3)], 7.2, 0, 12.4, color="#a8a49a", seg=18)
    m.vent("smoke", 7.2, 14.0, 12.4, dir=(0.3, 2.2, 0), rate=7, r=1.5, wide=0.4, color="#5a5650", alpha=0.7)
    m.vent("spark", 7.2, 14.0, 12.4, dir=(0, 4, 0), rate=3)
    m.vent("glow", 7.2, 13.4, 11.4, r=7.0, color="#ff9040")
    # urns to take home, a queue of hearses, cypresses
    for k in range(7):
        m.turned([(0.16, 0), (0.36, 0.4), (0.3, 0.72), (0.14, 0.84), (0.22, 0.92), (0, 1.1)], 3.6 + 0.9 * k, 0.06, 5.0 + 0.0 * k, color=("#c8a040", MARBLE, "#4a5a6a")[k % 3], seg=10)
    m.part("shell", 5.6, 0.06, 2.4, of="shell_hearse", keep=0.4, color="#17171a", rot=88, lights=1)
    m.part("shell", 10.0, 0.06, 7.4, of="shell_hearse", keep=0.4, color="#1e1a24", rot=8, lights=1, seed=4)
    for x, z in ((-10.6, 3.4), (-10.8, 8.4), (-10.6, 13.6), (11.0, 13.6)):
        m.turned([(0.1, 0.2), (0.75, 0.9), (0.8, 2.0), (0.5, 4.2), (0, 5.8)], x, 0, z, color="#27402c", seg=10, ribs=10, rib=0.08)
    for x in (-8.6, 2.6):
        m.lamppost(x, 1.4, 4.0)


scene(V, "mark_cem_crematorium", "mark 1", "box 25 17", "near 2", "tall 14", "put mark_crematorium x=0 z=0", "put fig_undertaker x=-5 z=2.4 rot=80", track="cem_cross")


# The funeral on foot (src/RenderWalk.cpp): its coffin, the lid, who is in it.
SIX = [(-0.2, -0.98), (0.2, -0.98), (0.4, -0.42), (0.27, 0.98), (-0.27, 0.98), (-0.4, -0.42)]


def six(s, dz=0.0):
    return [(x * s, z * (s * 0.5 + 0.5) + dz) for x, z in SIX]


@model(V, "the funeral's coffin, open: white silk in it, brass handles")
def walk_coffin(m):
    for k in range(6):
        a, b = SIX[k], SIX[(k + 1) % 6]
        L, ang = math.hypot(b[0] - a[0], b[1] - a[1]), math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
        with m.at((a[0] + b[0]) / 2, 0.2, (a[1] + b[1]) / 2, rot=ang):
            m.slab(L + 0.04, 0.36, 0.05, color="#8a4a26")
            m.slab(L + 0.05, 0.04, 0.08, y=0.18, color="#d8a94a")
    m.part("loft", 0, 0, 0, pts=six(0.98), prof=[(0, 0), (0, 0.08)], color="#7a3e20")
    m.part("loft", 0, 0.08, 0, pts=six(0.9), prof=[(0, 0), (0.02, 0.05)], color="#efe8f0")
    m.box(0.3, 0.1, 0.26, y=0.17, z=-0.74, color="#ffffff")
    for s in (-1, 1):
        m.bar((0.42 * s, 0.24, -0.7), (0.4 * s, 0.24, 0.7), 0.025, "#d8a94a", seg=5)


@model(V, "its lid, with a gold cross and a wreath")
def walk_lid(m):
    m.part("loft", 0, 0, 0, pts=six(1.04), prof=[(0, 0), (0, 0.05), (-0.09, 0.13), (-0.13, 0.15)], color="#a05a2e")
    m.slab(0.07, 0.03, 0.8, y=0.16, z=-0.1, color="#f0c040")
    m.slab(0.36, 0.03, 0.07, y=0.162, z=-0.28, color="#f0c040")
    m.part("ring", 0, 0.18, 0.5, r=0.19, thick=0.07, seg=12, color="#2f7a3a")
    for x, z, a in ring(6, 0.19):
        m.ball(0.055, x, 0.24, 0.5 + z, color="#e8384a" if a % 120 else "#f4f0f4", seg=6)


@model(V, "who is in it, from the hips up, looking at his feet (+z): bones in his best suit")
def walk_dead(m):
    BONE_ = "#efe8d0"
    m.turned([(0, 0), (0.15, 0.0), (0.19, 0.3), (0.2, 0.46), (0.08, 0.55), (0, 0.56)], color="#2c3a66", seg=10)
    m.slab(0.12, 0.34, 0.04, y=0.34, z=0.19, color="#f4f2ec")
    m.slab(0.05, 0.28, 0.03, y=0.32, z=0.215, color="#c8202c")
    m.bar((0, 0.52, 0), (0, 0.64, 0.02), 0.035, BONE_, seg=5)
    m.ball(0.15, 0, 0.78, 0.02, color=BONE_, seg=10)
    m.box(0.15, 0.09, 0.14, y=0.65, z=0.08, color=BONE_)
    for s in (-1, 1):
        m.ball(0.045, 0.06 * s, 0.79, 0.15, color="#141018", seg=6)
        m.tube([(0.2 * s, 0.46, 0), (0.33 * s, 0.24, 0.12), (0.2 * s, 0.14, 0.36)], 0.05, "#2c3a66", n=1, seg=6)
        m.ball(0.055, 0.19 * s, 0.14, 0.4, color=BONE_, seg=6)
    m.slab(0.1, 0.015, 0.03, y=0.66, z=0.155, color="#141018")


@model(V, "his legs, laid out")
def walk_legs(m):
    for s in (-1, 1):
        m.bar((0.09 * s, 0.02, 0.0), (0.1 * s, 0.0, 0.62), 0.075, "#26304e", seg=6)
        m.box(0.1, 0.16, 0.09, x=0.1 * s, y=0.05, z=0.68, color="#16120f")


@model(V, "a torch, held upright (its origin in the fist)")
def hold_torchlight(m):
    m.bar((0, -0.3, 0), (0, 0.85, 0), 0.028, "#8a6438", seg=5)
    m.turned([(0, 0.82), (0.05, 0.82), (0.1, 0.95), (0.07, 0.97), (0, 0.97)], color="#c8a050", seg=8)
    m.turned([(0, 0.94), (0.075, 1.0), (0.1, 1.1), (0.05, 1.26), (0, 1.4)], color="#ffb040", seg=7, emit=0.9)
    m.turned([(0, 0.96), (0.05, 1.04), (0.03, 1.2), (0, 1.3)], z=-0.06, color="#fff0b0", seg=6, emit=1.0)
