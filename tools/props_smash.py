"""Writes the small things by the road that go to pieces, each in its own way, and their pieces (docs/DESIGN.md "Loose
things"): data/models/smash.txt.

    python tools/props_smash.py
"""
import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "marks"))
from common import FILES, model, ring, tint   # noqa: E402

V = "smash"
WOOD, STRAW = "#a07c4c", "#d8b45a"


def smash(m, **k):
    """How it goes to pieces (src/Data.h SmashDef)."""
    m.lines.append("  smash " + " ".join('%s="%s"' % (a, b) if any(c in str(b) for c in " ;:#") else "%s=%s" % (a, b) for a, b in k.items()))


def awning(m, a, b, w=2.7, d=1.9, y=2.05, lean=14):
    """A striped cloth over a stall: readable from above."""
    with m.at(0, y, 0, pitch=-lean):
        n = 6
        for k in range(n):
            x = -w / 2 + (k + 0.5) * w / n
            m.slab(w / n + 0.01, 0.05, d, x=x, color=(a, b)[k % 2])
            m.slab(w / n + 0.01, 0.24, 0.04, x=x, y=-0.12, z=-d / 2, color=(a, b)[k % 2])
    for s in (-1, 1):
        m.bar((s * (w / 2 - 0.1), 0, -d / 2 + 0.2), (s * (w / 2 - 0.1), y - 0.22, -d / 2 + 0.2), 0.035, "#5a4632", seg=5)
        m.bar((s * (w / 2 - 0.1), 0, d / 2 - 0.2), (s * (w / 2 - 0.1), y + 0.16, d / 2 - 0.2), 0.035, "#5a4632", seg=5)


def counter(m, w=2.4, d=1.0, z=-0.4):
    m.slab(w, 0.06, d, y=0.82, z=z, color=WOOD)
    for k in range(6):
        m.slab(w / 6 - 0.03, 0.7, 0.04, x=-w / 2 + (k + 0.5) * w / 6, y=0.42, z=z - d / 2 + 0.04, color=tint(WOOD, 0.86 if k % 2 else 0.98))


@model(V, "a market stall with melons, oranges and a cat", "scale=1.2")
def market_stall(m):
    smash(m, kind="smashes", r=1.55, d=1.05, h=2.6, points=35, slow=0.965, shed="chk_plank*3;chk_plank_b*3;chk_cloth*3;ball_melon*5;ball_orange*7", dust="#c8483a:14:chip;#b89a6a:5:smoke", spill="#7a1c18", sound="wood",
          say="Marktlücke", say_en="Gap in the market")
    awning(m, "#c8352e", "#efe6d2")
    counter(m)
    for k in range(5):
        m.ball(0.21, -0.95 + 0.42 * (k % 3) + 0.2 * (k // 3), 1.03 + 0.26 * (k // 3), -0.45 - 0.1 * (k % 2), color="#2f7a34", seg=8)
    for k in range(9):
        m.ball(0.12, 0.35 + 0.22 * (k % 4), 0.96 + 0.16 * (k // 5), -0.7 + 0.22 * (k // 4), color="#f08a1c", seg=6)
    m.slab(0.8, 0.34, 0.5, x=0.8, y=0.18, z=-1.05, color=WOOD)
    for k in range(4):
        m.ball(0.17, 0.52 + 0.19 * k, 0.4, -1.05, color="#f0c040", seg=6)


@model(V, "a fish stall: the catch of last week", "scale=1.2")
def market_fish(m):
    smash(m, kind="smashes", r=1.55, d=1.05, h=2.6, points=35, slow=0.965, shed="chk_plank*3;chk_cloth_blue*3;fish*9", dust="#d8ecf4:16:chip;#a8c4d0:5:smoke", spill="#5a7484", sound="wood",
          say="Frisch auf den Tisch", say_en="Fresh off the slab")
    awning(m, "#2a62a8", "#eef0ea")
    counter(m)
    m.slab(2.3, 0.1, 0.9, y=0.9, z=-0.42, color="#dcecf4")
    for k in range(7):
        with m.at(-0.95 + 0.32 * k, 1.0, -0.45, rot=78 + 7 * (k % 3)):
            body(m, ("#9ab0bc", "#c87a5a", "#7a94a8")[k % 3])
    m.slab(0.7, 0.36, 0.5, x=-0.85, y=0.18, z=-1.05, color="#3a7ab0")


def body(m, c, s=1.0):
    m.ball(0.12 * s, color=c, seg=7, rx=0.09 * s, ry=0.06 * s, rz=0.3 * s)
    m.part("loft", 0, -0.02 * s, 0.26 * s, pts=[(0, 0), (0.12 * s, 0.2 * s), (-0.12 * s, 0.2 * s)], prof=[(0, 0), (0, 0.04 * s)], color=c)


@model(V, "a flower stall: bunches for every occasion, mostly one", "scale=1.2")
def market_flowers(m):
    smash(m, kind="smashes", r=1.55, d=1.05, h=2.6, points=35, slow=0.965, shed="chk_plank*3;chk_cloth_green*3;bouquet*8", dust="#e8506a:12:chip;#f4e8f0:12:chip;#e8c840:8:chip", spill="#4a6a7a", sound="wood",
          say="Durch die Blume", say_en="Say it with flowers")
    awning(m, "#3a7a4a", "#f0ead8")
    counter(m)
    for k in range(10):
        x, z = -1.0 + 0.5 * (k % 5), -0.65 if k < 5 else -1.15
        y = 0.86 if k < 5 else 0.0
        m.cyl(0.11, 0.24, x, y, z, color="#6a7a80", seg=7, r2=0.14)
        m.part("leaves", x, y + 0.42, z, r=0.17, size=0.16, n=9, color=("#e83a5a", "#f4f0f4", "#f0c030", "#9a5ac8", "#f08ab0")[k % 5], col2="#3a7a3a")


LOO = "#2a74b8"


def cabin(m, door=True):
    for x in (-0.56, 0.56):
        m.slab(0.06, 2.0, 1.14, x=x, y=1.05, color=LOO)
    m.slab(1.14, 2.0, 0.06, y=1.05, z=0.56, color=LOO)
    m.slab(1.2, 0.12, 1.2, y=0.06, color="#1c3a5a")
    m.part("loft", 0, 2.04, 0, pts=[(-0.62, -0.62), (0.62, -0.62), (0.62, 0.62), (-0.62, 0.62)], prof=[(0, 0), (0, 0.08), (-0.3, 0.3)], color="#e8ecec")
    m.cyl(0.05, 0.42, 0.4, 2.1, 0.42, color="#3a3c40", seg=6)
    if door:
        m.slab(1.04, 1.9, 0.06, y=1.06, z=-0.56, color=tint(LOO, 1.15))
        moon(m, 1.5, -0.6)
        m.slab(0.16, 0.08, 0.04, x=0.38, y=1.0, z=-0.6, color="#d02a20", emit=0.4)
    else:
        m.slab(1.0, 0.5, 0.5, y=0.36, z=0.26, color="#dfe4e4")
        m.disc(0.2, 0.04, y=0.63, z=0.22, color="#1a2a3a", seg=12)


def moon(m, y, z):
    p = [(0.17 * math.cos(a), 0.17 * math.sin(a)) for a in [math.radians(60 + 30 * k) for k in range(9)]] + [(0.07 + 0.13 * math.cos(a), 0.13 * math.sin(a)) for a in [math.radians(280 - 40 * k) for k in range(5)]]
    m.part("loft", 0, y, z, pitch=-90, pts=p, prof=[(0, 0), (0, 0.03)], color="#f4e8b0")


@model(V, "a portable lavatory; the bolt says it is taken", "scale=1.3")
def porta_loo(m):
    smash(m, kind="smashes", r=0.9, h=2.9, left="porta_loo_open", points=40, slow=0.965, shed="loo_door*1;loo_man*1;loo_roll*4", dust="#3a8ad8:22:soft;#8ac4f0:14:chip", spill="#1c5a9c", sound="splash",
          say="Besetzt!", say_en="Occupied!")
    cabin(m)


@model(V, "what is left of it: no door, no dignity", "scale=1.3")
def porta_loo_open(m):
    cabin(m, door=False)


@model(V, "its door", "scale=1.3")
def loo_door(m):
    m.slab(1.04, 0.07, 1.9, y=0.05, color=tint(LOO, 1.15))
    m.part("ring", 0, 0.1, -0.5, r=0.15, thick=0.05, seg=10, color="#f4e8b0")


@model(V, "the man who was in it, still reading", "scale=1.5")
def loo_man(m):
    skin, shirt = "#e0b090", "#e8e4dc"
    m.turned([(0.0, 0.3), (0.22, 0.34), (0.24, 0.6), (0.2, 0.86), (0.08, 0.96), (0, 0.97)], color=shirt, seg=10)
    m.ball(0.14, 0, 1.1, 0, color=skin, seg=9)
    m.turned([(0.24, 1.14), (0.24, 1.17), (0.14, 1.18), (0.13, 1.3), (0, 1.32)], color="#3a3a40", seg=10)
    for s in (-1, 1):
        m.tube([(0.12 * s, 0.4, -0.04), (0.14 * s, 0.44, -0.46), (0.14 * s, 0.06, -0.5)], 0.075, skin, n=1, seg=6)
        m.tube([(0.2 * s, 0.82, 0), (0.28 * s, 0.66, -0.26), (0.18 * s, 0.76, -0.44)], 0.05, shirt, n=1, seg=5)
    m.slab(0.5, 0.2, 0.3, y=0.1, z=-0.5, color="#2a3a5a")   # his trousers
    m.slab(0.62, 0.44, 0.02, y=0.82, z=-0.5, pitch=28, color="#f0ece0")
    m.slab(0.5, 0.08, 0.03, y=0.95, z=-0.44, pitch=28, color="#2a2a2a")


@model(V, "a roll of the paper, unrolling", "scale=1.4")
def loo_roll(m):
    m.turned([(0.05, -0.1), (0.14, -0.1), (0.14, 0.1), (0.05, 0.1)], y=0.15, color="#f8f6f0", seg=10, roll=90)
    for k in range(4):
        m.slab(0.2, 0.012, 0.3, y=0.03 + 0.03 * (k % 2), z=0.24 + 0.29 * k, pitch=(8, -8)[k % 2], color="#f8f6f0")


@model(V, "a shopping trolley, one wheel of its own mind", "scale=1.55")
def shopping_cart(m):
    smash(m, kind="wheels", r=0.75, h=1.7, points=25, slow=0.985, shed="can*5;ball_orange*3;milk*2", dust="#ffe0a0:10:chip", sound="cart", say="Einkaufswagen frei", say_en="Trolley dash")
    W = "#c4ccd2"
    m.slab(0.62, 0.04, 0.95, y=0.24, color="#7a8288")
    m.slab(0.58, 0.03, 0.84, y=0.52, z=-0.02, color="#9aa2a8")
    for y, g in ((0.62, 0.0), (0.76, 0.02), (0.9, 0.04), (1.02, 0.06)):
        a, b = 0.29 + g, 0.44 + g
        for p, q in (((-a, -b), (a, -b)), ((a, -b), (a, b)), ((a, b), (-a, b)), ((-a, b), (-a, -b))):
            m.bar((p[0], y, p[1]), (q[0], y, q[1]), 0.016 if y < 1 else 0.026, W, seg=4)
    for k in range(5):
        for s in (-1, 1):
            z = -0.44 + 0.22 * k
            m.bar((0.29 * s, 0.52, z), (0.35 * s, 1.02, z * 1.13), 0.014, W, seg=3)
    m.bar((-0.34, 1.1, 0.6), (0.34, 1.1, 0.6), 0.04, "#d02a24", seg=6)
    for s in (-1, 1):
        m.bar((0.34 * s, 1.02, 0.48), (0.34 * s, 1.1, 0.6), 0.03, W, seg=4)
        m.bar((0.28 * s, 0.24, 0.42), (0.31 * s, 0.9, 0.46), 0.025, W, seg=4)
        for z in (-0.4, 0.4):
            m.disc(0.09, 0.05, x=0.28 * s, y=0.09, z=z, roll=90, color="#1c1c1e", seg=8)
            m.bar((0.28 * s, 0.1, z), (0.28 * s, 0.24, z), 0.025, "#7a8288", seg=4)
    for k, (x, z, c) in enumerate(((-0.14, -0.26, "#d8382a"), (0.13, -0.2, "#3a7ac0"), (-0.1, 0.1, "#f0c030"), (0.15, 0.16, "#4a9a4a"))):
        m.box(0.2, 0.34, 0.18, x=x, y=0.72, z=z, rot=20 * k, color=c)
    m.bar((0.0, 0.6, 0.0), (0.1, 1.24, 0.1), 0.05, "#c89a5a", seg=6)


@model(V, "a tin of beans", "scale=1.6")
def can(m):
    m.turned([(0.0, 0.0), (0.11, 0.0), (0.11, 0.26), (0, 0.26)], y=0.11, color="#d8382a", seg=8, roll=90, x=0.13)
    m.turned([(0.115, 0.08), (0.115, 0.18)], y=0.11, x=0.13, color="#f0e8d0", seg=8, roll=90)


@model(V, "a carton of milk, off", "scale=1.5")
def milk(m):
    m.box(0.2, 0.18, 0.38, y=0.1, color="#f0f2f4")
    m.box(0.21, 0.1, 0.16, y=0.1, z=0.05, color="#3a7ac0")


def cone(m, s=1.0, scoops=("#f49ab8", "#fff4dc", "#8a5a3a")):
    m.turned([(0.0, 0.0), (0.05, 0.02), (0.3 * s, 0.95 * s), (0.34 * s, 0.97 * s), (0, 0.98 * s)], color="#d89a4a", seg=10, ribs=10, rib=0.05)
    m.ball(0.34 * s, 0, 1.12 * s, 0, color=scoops[0], seg=12)
    m.ball(0.27 * s, 0.02, 1.48 * s, 0, color=scoops[1], seg=10)
    m.ball(0.07 * s, 0.02, 1.76 * s, 0, color="#d0202c", seg=7)


@model(V, "an ice cream cart under a parasol, with a cone as tall as a child", "scale=1.25")
def ice_stand(m):
    smash(m, kind="smashes", r=1.2, d=0.95, h=2.9, points=35, slow=0.965, shed="ice_cone*1;ball_scoop_a*3;ball_scoop_b*3;ball_scoop_c*2;chk_plank*3;chk_cloth_pink*2", dust="#f49ab8:14:soft;#60c8f0:10:chip;#f0d040:10:chip;#ff5a7a:10:chip", spill="#c87a92", sound="jingle",
          say="Drei Kugeln", say_en="Three scoops")
    m.box(1.5, 0.75, 0.85, y=0.62, color="#f4e8d8")
    m.slab(1.54, 0.2, 0.89, y=0.56, color="#f07aa0")
    m.slab(1.56, 0.06, 0.92, y=1.02, color="#d8e4e8")
    for k in range(3):
        m.disc(0.15, 0.08, x=-0.45 + 0.36 * k, y=1.06, z=0.12, color=("#f49ab8", "#fff4dc", "#8a5a3a")[k], seg=10)
    for s in (-1, 1):
        m.part("ring", 0.5 * s, 0.3, -0.46, pitch=90, r=0.26, thick=0.04, seg=14, color="#2a2a2c")
        m.part("ring", 0.5 * s, 0.3, 0.46, pitch=90, r=0.26, thick=0.04, seg=14, color="#2a2a2c")
    m.bar((-0.5, 1.0, 0.0), (-0.5, 2.3, 0.0), 0.03, "#e8e4dc", seg=5)
    for k in range(8):
        a0, a1 = math.radians(45 * k), math.radians(45 * (k + 1))
        m.part("loft", -0.5, 2.0, 0, pts=[(0.95 * math.cos(a0), 0.95 * math.sin(a0)), (0.95 * math.cos(a1), 0.95 * math.sin(a1)), (0, 0)], prof=[(0, 0), (-0.05, 0.16), (-0.18, 0.3)], color=("#f07aa0", "#fff8ee")[k % 2])
    with m.at(0.62, 0.95, 0.0):
        cone(m, 0.95)


@model(V, "the big cone, alone", "scale=1.25")
def ice_cone(m):
    with m.at(0, 0.34, 0.8, pitch=-90):
        cone(m)


for _n, _c in (("a", "#f49ab8"), ("b", "#fff4dc"), ("c", "#8a5a3a")):
    def _scoop(m, c=_c):
        m.ball(0.24, 0, 0.24, 0, color=c, seg=9)
    _scoop.__name__ = "ball_scoop_" + _n
    model(V, "a scoop, still round", "scale=1.3")(_scoop)


@model(V, "a melon", "scale=1.35")
def ball_melon(m):
    m.ball(0.24, 0, 0.24, 0, color="#2f7a34", seg=10)
    for k in range(3):
        m.part("ring", 0, 0.24, 0, roll=90, rot=60 * k, r=0.225, thick=0.022, seg=14, color="#8ac05a")


@model(V, "an orange, large", "scale=1.35")
def ball_orange(m):
    m.ball(0.2, 0, 0.22, 0, color="#f08a1c", seg=8)


@model(V, "a fish", "scale=1.5")
def fish(m):
    with m.at(0, 0.08, 0):
        body(m, "#a8bcc8", 1.35)


@model(V, "a bunch of flowers", "scale=1.5")
def bouquet(m):
    m.part("cone", 0, 0.12, 0.12, r=0.13, len=0.5, pitch=0, rot=180, seg=7, color="#f0ece0")
    m.part("leaves", 0, 0.16, -0.2, r=0.2, size=0.17, n=10, color="#e83a5a", col2="#f4e0e8")


for _n, _a, _b in (("blue", "#2a62a8", "#eef0ea"), ("green", "#3a7a4a", "#f0ead8"), ("pink", "#f07aa0", "#fff8ee")):
    def _rag(m, a=_a, b=_b):
        m.slab(0.8, 0.04, 0.5, y=0.03, color=a)
        m.slab(0.5, 0.05, 0.44, x=0.2, y=0.035, z=0.38, rot=18, color=b)
    _rag.__name__ = "chk_cloth_" + _n
    model(V, "a rag of an awning", "scale=1.3")(_rag)


@model(V, "straw, an armful", "scale=1.2")
def chk_straw(m):
    r = random.Random(3)
    for k in range(9):
        a, L = r.uniform(0, 3.14), r.uniform(0.3, 0.5)
        m.bar((-L * math.cos(a), 0.05 + 0.02 * k, -L * math.sin(a)), (L * math.cos(a), 0.05 + 0.02 * (8 - k), L * math.sin(a)), 0.03, tint(STRAW, r.uniform(0.8, 1.15)), seg=3)


@model(V, "a round bale: it goes its own way", "scale=1.1")
def hay_roll(m):
    smash(m, kind="rolls", r=0.8, h=1.54, points=20, slow=0.975, shed="chk_straw*4", dust="#d8b45a:18:chip;#c8ac70:4:smoke", sound="straw", say="Läuft wie am Schnürchen", say_en="On a roll")
    m.turned([(0.0, -0.6), (0.6, -0.6), (0.68, -0.52), (0.7, 0.52), (0.6, 0.6), (0, 0.6)], y=0.7, color=STRAW, seg=18, roll=90, ribs=18, rib=0.03)
    for s in (-1, 1):
        for q in (0.2, 0.36, 0.5):
            m.part("ring", 0.61 * s, 0.7, 0, roll=90, r=q, thick=0.02, seg=14, color=tint(STRAW, 0.72))
    for x in (-0.25, 0.25):
        m.part("ring", x, 0.7, 0, roll=90, r=0.705, thick=0.014, seg=18, color="#e8e8e0")


CLOTHES = ("#e8e4dc", "#c83a3a", "#3a6ab0", "#f0d060", "#e8a0b8", "#6ab07a")


def shirt(m, c, s=1.0):
    """Flat on the ground plane, its neck to -z."""
    m.part("loft", 0, 0, 0, pts=[(a * s, b * s) for a, b in ((-0.3, 0.45), (-0.3, -0.2), (-0.52, 0.02), (-0.66, -0.16), (-0.32, -0.45), (0.32, -0.45), (0.66, -0.16), (0.52, 0.02), (0.3, -0.2), (0.3, 0.45))], prof=[(0, 0), (0, 0.03)], color=c)


def pants(m, c, s=1.0):
    m.part("loft", 0, 0, 0, pts=[(a * s, b * s) for a, b in ((-0.28, -0.5), (0.28, -0.5), (0.36, 0.55), (0.1, 0.55), (0, -0.1), (-0.1, 0.55), (-0.36, 0.55))], prof=[(0, 0), (0, 0.03)], color=c)


@model(V, "a rotary washing line full of Sunday clothes, the wind in them", "scale=1.25")
def laundry(m):
    smash(m, kind="smashes", r=1.35, h=2.5, points=30, slow=0.98, shed="chk_shirt*2;chk_shirt_b*2;chk_pants*2;chk_sheet_w*2;line_pole*1", dust="#f4f2ec:8:soft", sound="cloth", stick="cloth_sheet",
          say="Große Wäsche", say_en="Dirty laundry")
    m.bar((0, 0, 0), (0, 2.1, 0), 0.045, "#a8b0b6")
    R = 1.25
    for x, z, a in ring(4, R):
        m.bar((0, 1.72, 0), (x, 1.95, z), 0.025, "#a8b0b6", seg=5)
    for q in (0.5, 0.75, 1.0):
        p = [(x * q, 1.72 + 0.23 * q, z * q) for x, z, a in ring(4, R)]
        for k in range(4):
            m.bar(p[k], p[(k + 1) % 4], 0.012, "#f0f0ec", seg=3)
    for k in range(4):   # the wind blows them outwards, so that one sees them from above
        a = math.radians(90 * k + 45)
        d = R * math.cos(math.radians(45))
        with m.at(d * math.cos(a), 1.94, d * math.sin(a), rot=90 * k + 135):
            with m.at(pitch=48):
                if k == 0:
                    with m.at(0, 0, -0.45, rot=180):
                        shirt(m, CLOTHES[1])
                elif k == 1:
                    with m.at(0, 0, -0.52, rot=180):
                        pants(m, CLOTHES[2])
                elif k == 2:
                    m.slab(1.3, 0.03, 0.95, z=-0.48, color=CLOTHES[0])
                    for q in range(6):
                        m.disc(0.1, 0.04, x=-0.45 + 0.45 * (q % 3), z=-0.25 - 0.45 * (q // 3), color="#e8788a", seg=6)
                else:
                    for q, c in ((-0.36, CLOTHES[3]), (0.36, CLOTHES[4])):
                        with m.at(q, 0, -0.36, rot=180):
                            shirt(m, c, 0.62)


@model(V, "its pole")
def line_pole(m):
    m.bar((-1.0, 0.05, 0), (1.0, 0.05, 0), 0.045, "#a8b0b6")
    for s in (-1, 1):
        m.bar((0.7, 0.06, 0), (1.3, 0.08, 0.9 * s), 0.025, "#a8b0b6", seg=4)


for _n, _c in (("", "#c83a3a"), ("_b", "#f0d060")):
    def _shirt(m, c=_c):
        with m.at(0, 0.02, 0):
            shirt(m, c)
    _shirt.__name__ = "chk_shirt" + _n
    model(V, "a shirt, worn in", "scale=1.3")(_shirt)


@model(V, "a pair of trousers", "scale=1.3")
def chk_pants(m):
    with m.at(0, 0.02, 0):
        pants(m, "#3a6ab0")


@model(V, "a pillow case")
def chk_sheet_w(m):
    m.slab(0.8, 0.04, 0.6, y=0.03, color="#f0ece4")
    m.slab(0.5, 0.05, 0.4, x=0.2, y=0.035, z=0.36, rot=24, color="#e4e0d8")


@model(V, "a sheet with roses that wraps itself round a bonnet (its front -z over the grille)")
def cloth_sheet(m):
    seg = [(-1.5, -0.42), (-1.25, -0.14), (-0.6, -0.04), (0.0, 0.0), (0.42, 0.3), (0.8, 0.5)]
    for k in range(5):
        (z0, y0), (z1, y1) = seg[k], seg[k + 1]
        L, a = math.hypot(z1 - z0, y1 - y0), math.degrees(math.atan2(y1 - y0, z1 - z0))
        with m.at(0, (y0 + y1) / 2, (z0 + z1) / 2, pitch=-a):
            m.slab(1.72, 0.03, L + 0.03, color="#f0ece4" if k % 2 else "#e8e4da")
            for q in range(3):
                m.disc(0.12, 0.05, x=-0.55 + 0.55 * q + 0.14 * (k % 2), z=0.0, color=("#e05a72", "#e88aa0")[(q + k) % 2], seg=7)
            for s in (-1, 1):
                with m.at(0.86 * s, 0, 0, roll=-62 * s):
                    m.slab(0.34, 0.03, L + 0.03, x=0.16 * s, color="#e4e0d6")


def hive(m, x=0.0, c="#e8c040", lid=True):
    m.box(0.62, 0.3, 0.7, x=x, y=0.45, color=c)
    m.box(0.62, 0.26, 0.7, x=x, y=0.74, color=tint(c, 0.9))
    m.slab(0.4, 0.05, 0.12, x=x, y=0.34, z=-0.4, color="#6a4a2c")
    m.slab(0.3, 0.05, 0.02, x=x, y=0.4, z=-0.36, color="#1c1410")
    if lid:
        m.slab(0.74, 0.1, 0.82, x=x, y=0.92, color="#c8ccd0")
    else:
        for k in range(4):
            m.slab(0.05, 0.04, 0.6, x=x - 0.2 + 0.13 * k, y=0.89, color="#e0a020", emit=0.15)


@model(V, "three hives in a row, much going on", "scale=1.35")
def bee_hive(m):
    smash(m, kind="smashes", r=1.15, h=1.3, left="bee_hive_open", points=30, slow=0.98, shed="hive_lid*2;hive_frame*5", dust="#e8a820:16:chip", spill="#b87410", sound="bees", bees=1, say="Bienenstich", say_en="The bee's knees")
    for x in (-0.75, 0, 0.75):
        hive(m, x, {-0.75: "#e8c040", 0: "#5aa0c8", 0.75: "#e8e4d8"}[x])
        for s in (-0.22, 0.22):
            m.slab(0.08, 0.3, 0.6, x=x + s, y=0.15, color="#6a4a2c")
    for k in range(8):
        a = 2.4 * k
        m.ball(0.05, 1.0 * math.cos(a), 1.2 + 0.1 * (k % 4), 0.5 * math.sin(a), color="#e8b820" if k % 2 else "#1c1408", seg=4)


@model(V, "the same, opened", "scale=1.35")
def bee_hive_open(m):
    for x in (-0.75, 0, 0.75):
        hive(m, x, {-0.75: "#e8c040", 0: "#5aa0c8", 0.75: "#e8e4d8"}[x], lid=False)


@model(V, "a hive's roof", "scale=1.35")
def hive_lid(m):
    m.slab(0.84, 0.1, 0.94, y=0.06, color="#c8ccd0")


@model(V, "a comb in its frame", "scale=1.3")
def hive_frame(m):
    m.slab(0.62, 0.05, 0.42, y=0.04, color="#e0a020", emit=0.1)
    for s in (-1, 1):
        m.slab(0.74, 0.07, 0.06, y=0.045, z=0.22 * s, color="#8a6438")


@model(V, "a bee, seen from very far away", "scale=1.5")
def bee(m):
    m.ball(0.1, 0, 0, 0, color="#f0b010", seg=6, rx=0.1, ry=0.09, rz=0.16)
    for z in (-0.03, 0.07):
        m.slab(0.17, 0.17, 0.04, z=z, color="#181008")
    m.ball(0.06, 0, 0, -0.15, color="#181008", seg=5)
    for s in (-1, 1):
        m.slab(0.13, 0.012, 0.06, x=0.14 * s, y=0.07, z=-0.03, rot=18 * s, color="#c4ccd4")


@model(V, "a letter: a reminder", "scale=1.5")
def letter(m):
    m.slab(0.42, 0.02, 0.28, y=0.02, color="#f4f0e4")
    m.slab(0.08, 0.025, 0.08, x=0.14, y=0.022, z=-0.07, color="#c83a2a")


def main():
    out = ["# The small things by the road that go to pieces, and the pieces (written by tools/props_smash.py)."]
    n = 0
    for make in FILES[V]:
        m = make()
        n += 1
        out += [""] + m.text_block()
    path = os.path.join(os.path.dirname(HERE), "data", "models", "smash.txt")
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write("\n".join(out) + "\n")
    print("smash: %d models" % n)


if __name__ == "__main__":
    main()
