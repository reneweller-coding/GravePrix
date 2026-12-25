"""Writes the family crypt one drives through (docs/DESIGN.md "Walls to drive through"), what stands in it and what is
left of it: data/models/crypt.txt.

    python tools/props_crypt.py
"""
import math
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "marks"))
from common import FILES, model, tint   # noqa: E402
from cemetery import walk_coffin, walk_dead, walk_legs   # noqa: E402
from props_smash import smash   # noqa: E402

V = "crypt"
STONE, MARBLE, SLATE, COPPER, GOLD, OAK, IRON, BONE, WARM = "#8c877a", "#aaa598", "#5a6168", "#5c9a84", "#e0b040", "#5a3420", "#2a2c30", "#e6dec6", "#ffb858"
W = 2.6


def arch(w, h, n=7):
    """@return the outline of a door with a round head, standing on 0"""
    r = w / 2
    return [(-r, 0), (r, 0)] + [(r * math.cos(math.pi * k / (n - 1)), h - r + r * math.sin(math.pi * k / (n - 1))) for k in range(n)]


def frame(m):
    """What a wall and a door share: the plinth, half a pilaster at either end, the cornice."""
    m.slab(W, 0.3, 0.62, y=0.15, color=tint(STONE, 0.8))
    for s in (-1, 1):
        x = s * (W / 2 - 0.13)
        m.slab(0.26, 1.72, 0.56, x=x, y=1.16, color=tint(STONE, 1.1))
        m.slab(0.32, 0.16, 0.66, x=x - 0.03 * s, y=0.38, color=MARBLE)
        m.slab(0.32, 0.2, 0.68, x=x - 0.03 * s, y=2.1, color=MARBLE)
    m.slab(W, 0.3, 0.6, y=2.35, color=tint(STONE, 1.05))
    m.slab(W, 0.1, 0.74, y=2.52, color=MARBLE)


@model(V, "a crypt's wall, 2.6 m: ashlar and a niche with an urn outside (-z), burial places inside")
def brk_crypt(m):
    r = random.Random(7)
    m.slab(W, 1.95, 0.34, y=1.25, color=tint(STONE, 0.62))
    for q in range(5):
        y, off = 0.49 + 0.385 * q, 0.0 if q % 2 else 0.36
        for k in range(4):
            a, b = max(-1.03, -1.39 + off + 0.72 * k), min(1.03, -0.7 + off + 0.72 * k)
            if b - a > 0.1:
                m.slab(b - a, 0.355, 0.06, x=(a + b) / 2, y=y, z=-0.19, color=tint(STONE, r.uniform(0.82, 1.08)))
    m.front(arch(0.8, 1.35), -0.24, -0.2, y=0.66, color="#1c1a1c")
    m.front([(-0.52, 0), (0.52, 0), (0.52, 0.1), (-0.52, 0.1)], -0.4, -0.2, y=0.58, color=MARBLE)
    m.turned([(0.1, 0), (0.12, 0.05), (0.07, 0.12), (0.24, 0.42), (0.2, 0.62), (0.1, 0.7), (0.15, 0.76), (0, 0.9)], 0, 0.68, -0.28, color=GOLD, seg=10)
    for q in range(2):
        for k in range(3):
            x, y = -0.66 + 0.66 * k, 0.8 + 0.78 * q
            m.slab(0.56, 0.6, 0.05, x=x, y=y, z=0.18, color="#1a181a")
            if (q + k) % 2:
                m.slab(0.5, 0.52, 0.05, x=x, y=y, z=0.22, color=MARBLE)
                m.slab(0.3, 0.05, 0.03, x=x, y=y + 0.08, z=0.25, color=GOLD)
            else:
                m.slab(0.36, 0.3, 0.3, x=x, y=y - 0.12, z=0.26, color="#7a4a2a")
                m.ball(0.05, x + 0.2, y - 0.2, 0.3, color="#ffc060", seg=5, emit=0.95)
    frame(m)


@model(V, "what is left: the plinth, broken, and blocks")
def brk_crypt_rest(m):
    r = random.Random(3)
    for x, w, h in ((-1.02, 0.52, 0.3), (-0.3, 0.7, 0.14), (0.98, 0.6, 0.24)):
        m.slab(w, h, 0.6, x=x, y=h / 2, color=tint(STONE, r.uniform(0.75, 0.95)))
    for k in range(6):
        s = r.uniform(0.16, 0.34)
        m.slab(s * 1.5, s * 0.8, s, x=r.uniform(-1.2, 1.2), y=s * 0.4, z=r.uniform(-1.2, 1.2), rot=r.uniform(0, 180), color=tint(STONE, r.uniform(0.75, 1.1)))


@model(V, "a crypt's door, one leaf: old oak, iron straps, a skull for a knocker, a light behind the grating")
def brk_crypt_door(m):
    m.slab(W, 0.14, 1.1, y=0.07, color=MARBLE)
    m.slab(2.1, 1.9, 0.2, y=1.2, color="#141214")
    for k in range(7):
        m.slab(0.27, 1.76, 0.1, x=-0.84 + 0.28 * k, y=1.14, z=-0.14, color=tint(OAK, (0.86, 1.12, 0.96)[k % 3]))
        m.slab(0.27, 1.76, 0.1, x=-0.84 + 0.28 * k, y=1.14, z=0.14, color=tint(OAK, (0.96, 0.84, 1.08)[k % 3]))
    for y in (0.55, 1.72):
        m.slab(1.9, 0.1, 0.06, y=y, z=-0.21, color=IRON)
        for k in range(5):
            m.ball(0.045, -0.8 + 0.4 * k, y, -0.25, color="#4a4e54", seg=5)
    m.slab(0.62, 0.42, 0.06, y=1.42, z=-0.2, color=WARM, emit=0.8)
    for k in range(4):
        m.bar((-0.24 + 0.16 * k, 1.2, -0.25), (-0.24 + 0.16 * k, 1.64, -0.25), 0.025, IRON, seg=4)
    m.part("shell", 0.0, 1.0, -0.27, of="skull_bone", rot=0, sx=0.9, sy=0.9, sz=0.9)
    m.part("ring", 0, 0.8, -0.27, pitch=90, r=0.14, thick=0.03, seg=10, color=GOLD)
    frame(m)


@model(V, "what is left: the threshold, a hinge, splinters")
def brk_crypt_door_rest(m):
    r = random.Random(5)
    m.slab(W, 0.08, 1.1, y=0.04, color=tint(MARBLE, 0.86))
    for s in (-1, 1):
        m.slab(0.3, 0.26, 0.56, x=1.16 * s, y=0.13, color=tint(STONE, 0.9))
        m.bar((0.98 * s, 0.1, 0), (0.72 * s, 0.14, 0.24), 0.04, IRON, seg=4)
    for k in range(5):
        m.slab(0.14, 0.05, r.uniform(0.5, 1.0), x=r.uniform(-0.9, 0.9), y=0.11, z=r.uniform(-0.9, 0.9), rot=r.uniform(0, 180), color=tint(OAK, r.uniform(0.8, 1.15)))


@model(V, "its roof, 10.8 x 8 m: slabs of slate between two gables, a copper dome with lit windows and a skull on top, fire bowls")
def brk_roof_crypt(m):
    smash(m, kind="smashes", points=60, say="Totenruhe gestört", say_en="So much for eternal rest")
    r = random.Random(11)
    H, UP, HALF = 2.57, 1.75, 5.9
    for s in (-1, 1):
        m.slab(11.8, 0.42, 0.8, y=H + 0.21, z=4.05 * s, color=tint(STONE, 1.08))
        m.slab(12.0, 0.12, 1.0, y=H + 0.46, z=4.08 * s, color=MARBLE)
        m.slab(0.8, 0.42, 7.4, x=5.5 * s, y=H + 0.21, color=tint(STONE, 1.0))
        z = 4.05 * s
        # the gable, its sloping edges, the writing
        m.front([(-HALF, 0), (HALF, 0), (0, UP)], min(z, z - 0.34 * s), max(z, z - 0.34 * s), y=H + 0.5, color=tint(STONE, 0.86))
        for q in (-1, 1):
            m.bar((HALF * q, H + 0.6, z), (0, H + 0.62 + UP, z), 0.15, MARBLE, seg=6)
        with m.at(0, H + 1.0, z + 0.5 * s, rot=0 if s < 0 else 180):
            m.board("DEAD END", 0, 0, 0, 0.82, lean=40, back="#262226", color=GOLD, emit=0.85, w=6.2)
    lean = math.degrees(math.atan2(UP, HALF))
    long = math.hypot(UP, HALF) + 0.1
    for s in (-1, 1):
        with m.at(0, H + 0.6 + UP, 0, roll=-lean * s):
            for q in range(4):
                for k in range(6):
                    w = long / 4
                    m.slab(w - 0.05, 0.12 + 0.03 * (3 - q), 1.2, x=s * (q + 0.5) * w, z=-3.1 + 1.24 * k, color=tint(SLATE, r.uniform(0.84, 1.14)))
                    if r.random() < 0.2:
                        m.part("leaves", s * (q + 0.5) * w, 0.12, -3.1 + 1.24 * k, rx=0.5, ry=0.09, rz=0.42, size=0.2, n=16, flat=0.9, core=0, color="#4a6a34", col2="#6c8a48")
    m.bar((0, H + 0.68 + UP, -4.0), (0, H + 0.68 + UP, 4.0), 0.16, tint(SLATE, 1.25), seg=6)
    # the drum with its windows, the dome, who lives there
    top = H + 0.4 + UP
    m.turned([(2.15, -0.9), (2.15, 0.12), (1.85, 0.2), (1.85, 1.2), (2.1, 1.3), (2.1, 1.44), (0, 1.44)], 0, top, 0, color=tint(STONE, 1.12), seg=16)
    for k in range(8):
        a = math.radians(45 * k + 22.5)
        with m.at(1.86 * math.sin(a), top + 0.3, 1.86 * math.cos(a), rot=math.degrees(a) + 180):
            m.front(arch(0.62, 0.84, 6), -0.05, 0.05, color=WARM, emit=0.9)
    dome = [(1.95 * math.cos(math.radians(9 * k)), 1.44 + 1.5 * math.sin(math.radians(9 * k))) for k in range(10)]
    m.turned(dome + [(0, 2.95)], 0, top, 0, color=COPPER, seg=24, ribs=12, rib=0.035)
    for k in range(8):
        a = math.radians(45 * k)
        m.tube([(1.98 * math.cos(math.radians(q)) * math.sin(a), top + 1.45 + 1.52 * math.sin(math.radians(q)), 1.98 * math.cos(math.radians(q)) * math.cos(a)) for q in (0, 28, 55, 82)], 0.05, tint(COPPER, 0.72), n=2, seg=4)
    m.turned([(0.5, 0), (0.5, 0.12), (0.3, 0.2), (0.34, 0.34), (0, 0.34)], 0, top + 2.86, 0, color=GOLD, seg=12)
    m.part("shell", 0, top + 3.62, 0, of="skull_bone", sx=3.4, sy=3.4, sz=3.4)
    for x in (-1, 1):
        for z in (-1, 1):
            m.slab(0.8, 0.34, 0.8, x=5.45 * x, y=H + 0.68, z=3.85 * z, color=MARBLE)
            m.turned([(0.14, 0), (0.16, 0.1), (0.5, 0.42), (0.54, 0.56), (0, 0.5)], 5.45 * x, H + 0.85, 3.85 * z, color=tint(IRON, 1.5), seg=12)
            m.turned([(0.3, 0), (0.38, 0.22), (0.2, 0.62), (0, 1.0)], 5.45 * x, H + 1.35, 3.85 * z, color="#ff9a30", seg=7, emit=1.0)
            m.turned([(0.16, 0.05), (0.2, 0.24), (0, 0.66)], 5.45 * x, H + 1.42, 3.85 * z - 0.12, color="#ffe49a", seg=6, emit=1.0)


@model(V, "a coffin on a hearse trolley, its owner awake", "scale=1.2")
def crypt_bier(m):
    smash(m, kind="wheels", r=0.95, h=1.9, points=45, slow=0.972, shed="bouquet*3;chk_bone*2", dust="#d8d4c8:8:smoke", sound="cart", say="Umgebettet", say_en="Moved to another plot")
    for z in (-0.72, 0.72):
        m.bar((-0.46, 0.2, z), (0.46, 0.2, z), 0.035, IRON, seg=5)
        for s in (-1, 1):
            m.disc(0.2, 0.07, x=0.48 * s, y=0.2, z=z, roll=90, color="#1c1c1e", seg=12)
            m.disc(0.09, 0.09, x=0.48 * s, y=0.2, z=z, roll=90, color=GOLD, seg=8)
            m.bar((0.4 * s, 0.22, z), (0.4 * s, 0.5, z), 0.035, GOLD, seg=5)
    m.slab(0.98, 0.07, 1.95, y=0.53, color="#3a1a28")
    for s in (-1, 1):
        m.slab(0.03, 0.26, 1.9, x=0.5 * s, y=0.44, color="#6a1a3a")
        m.slab(0.035, 0.05, 1.9, x=0.502 * s, y=0.34, color=GOLD)
    with m.at(0, 0.57, 0, rot=180):
        walk_coffin(m)
        with m.at(0, 0.18, -0.35):
            walk_dead(m)
            with m.at(0, 0.12, 0.2):
                walk_legs(m)


@model(V, "a stone coffin with its owner on the lid, hands folded")
def crypt_sarcophagus(m):
    smash(m, kind="smashes", r=0.95, h=1.2, points=40, slow=0.95, shed="chk_crypt_slab*3;chk_crypt_stone*4;ball_skull*1;chk_bone*5", dust="#e8e4d8:9:smoke;#c8c4b8:14:chip", sound="stone", say="Grabräuberei", say_en="Grave robbery")
    m.block(1.2, 0.2, 2.5, corner=0.04, color=tint(STONE, 0.86))
    m.block(1.0, 0.62, 2.3, y=0.2, corner=0.04, color=tint(STONE, 1.05))
    for s in (-1, 1):
        for k in range(4):
            m.slab(0.04, 0.4, 0.38, x=0.51 * s, y=0.5, z=-0.84 + 0.56 * k, color=tint(STONE, 0.72))
    m.block(1.2, 0.16, 2.5, y=0.82, corner=0.05, edge=0.04, color=MARBLE)
    m.box(0.5, 0.14, 0.34, y=1.05, z=0.86, color=tint(MARBLE, 0.92))
    m.ball(0.17, 0, 1.2, 0.84, color=tint(MARBLE, 1.05), seg=10)
    m.part("loft", 0, 0.98, -0.12, pts=[(-0.16, -0.95), (0.16, -0.95), (0.3, 0.4), (0.26, 0.74), (-0.26, 0.74), (-0.3, 0.4)], prof=[(0, 0), (-0.03, 0.14), (-0.12, 0.24)], color=tint(MARBLE, 0.98))
    for s in (-1, 1):
        m.tube([(0.27 * s, 1.14, 0.42), (0.26 * s, 1.18, 0.12), (0.04 * s, 1.24, 0.22)], 0.06, tint(MARBLE, 1.04), n=1, seg=6)
    m.slab(0.05, 0.05, 1.1, y=1.24, z=-0.36, color=GOLD)
    m.slab(0.34, 0.05, 0.06, y=1.24, z=0.0, color=GOLD)


@model(V, "a floor candlestick with five lights", "scale=1.15")
def crypt_candles(m):
    m.turned([(0.26, 0), (0.24, 0.06), (0.06, 0.14), (0.04, 0.9), (0.09, 0.96), (0.04, 1.02), (0, 1.02)], color=GOLD, seg=8)
    for k in range(5):
        x = -0.4 + 0.2 * k
        y = 1.2 - 0.9 * x * x
        if x:
            m.tube([(0, 0.94, 0), (x * 0.7, 0.92, 0), (x, y - 0.06, 0)], 0.022, GOLD, n=2, seg=4)
        m.slab(0.1, 0.03, 0.1, x=x, y=y - 0.04, color=GOLD)
        m.cyl(0.036, 0.2, x, y - 0.03, 0, color="#f4ecd8", seg=6)
        m.turned([(0.035, 0), (0.05, 0.06), (0, 0.19)], x, y + 0.17, 0, color="#ffc860", seg=5, emit=1.0)


@model(V, "a slab with a name on it nobody can read any more")
def chk_crypt_slab(m):
    m.slab(0.85, 0.09, 0.55, y=0.045, color=MARBLE)
    m.slab(0.2, 0.09, 0.3, x=0.5, y=0.045, z=0.08, rot=14, color=tint(MARBLE, 0.92))
    for k in range(3):
        m.slab(0.5 - 0.12 * k, 0.02, 0.05, x=-0.06, y=0.095, z=-0.14 + 0.13 * k, color=tint(GOLD, 0.8))


@model(V, "a block of dressed stone with a piece of moulding")
def chk_crypt_stone(m):
    m.slab(0.56, 0.3, 0.36, y=0.15, color=STONE)
    m.slab(0.6, 0.09, 0.42, y=0.34, color=MARBLE)
    m.slab(0.2, 0.16, 0.22, x=0.36, y=0.08, z=0.16, rot=30, color=tint(STONE, 0.84))


@model(V, "splintered oak with its iron")
def chk_crypt_door(m):
    m.slab(0.26, 0.08, 1.15, y=0.04, color=OAK)
    m.slab(0.24, 0.07, 0.8, x=0.25, y=0.036, z=-0.12, color=tint(OAK, 1.2))
    m.slab(0.52, 0.03, 0.09, x=0.12, y=0.09, z=0.1, color=IRON)


@model(V, "a shard of the copper dome")
def chk_crypt_dome(m):
    m.part("loft", 0, 0.0, 0, pts=[(-0.75, -0.5), (0.3, -0.7), (0.8, 0.1), (0.2, 0.7), (-0.5, 0.45)], prof=[(0, 0), (-0.04, 0.1), (-0.3, 0.26), (-0.32, 0.22)], color=COPPER)
    m.bar((-0.5, 0.2, -0.3), (0.45, 0.27, 0.25), 0.05, tint(COPPER, 0.7), seg=4)


@model(V, "a skull that rolls")
def ball_skull(m):
    m.part("shell", 0, 0, 0, of="skull_bone", sx=1.9, sy=1.9, sz=1.9)


@model(V, "a thigh bone")
def chk_bone(m):
    m.part("lathe", 0, 0.08, 0, pts=[(0, -0.48), (0.08, -0.45), (0.09, -0.39), (0.045, -0.31), (0.038, 0), (0.045, 0.31), (0.09, 0.39), (0.08, 0.45), (0, 0.48)], sx=0.85, pitch=90, seg=8, color=BONE)


def main():
    out = ["# The crypt one drives through, what stands in it, and its pieces (written by tools/props_crypt.py)."]
    for make in FILES[V]:
        out += [""] + make().text_block()
    path = os.path.join(os.path.dirname(HERE), "data", "models", "crypt.txt")
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write("\n".join(out) + "\n")
    print("crypt: %d models, %d parts" % (len(FILES[V]), sum(q.startswith("  part") for q in out)))


if __name__ == "__main__":
    main()
