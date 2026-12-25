"""Writes the things in and by the water into data/models: the harbour basin with its boats, and the water itself
(mat=water, docs/DESIGN.md "Water") in the models that lie in it.

    python tools/props_water.py      (seconds, no Blender)
"""
import math
import os
import random
import re

from props_details import M, MODELS, tint

STONE, WOOD, ROPE = "#77766f", "#6a5236", "#b8a070"


def harbour_basin():
    """~31 x 19 m, the road in front (-z): a fishing boat, a launch and a dinghy at the quay wall."""
    m = M("harbour_basin", "props_docks.txt", "a harbour basin ~31 x 19 m: the quay's stones round it, boats that ride on its water, tyres, a ladder, a lamp", "lamp=1")
    r = random.Random(5)
    w, d = 29.0, 16.6
    m.slab(w, 0.02, d, y=0.015, color="#0f2a33", mat="water")
    # the quay: stones of two and a half metres, their inner face green with weed
    for s in (-1, 1):
        for k in range(12):
            m.box(w / 12 - 0.05, 0.36, 1.0, x=-w / 2 + (k + 0.5) * w / 12, y=0.18, z=s * (d / 2 + 0.45), color=tint(STONE, r.uniform(0.86, 1.10)))
        for k in range(8):
            m.box(1.0, 0.36, (d + 2.0) / 8 - 0.05, x=s * (w / 2 + 0.45), y=0.18, z=-d / 2 - 1.0 + (k + 0.5) * (d + 2.0) / 8, color=tint(STONE, r.uniform(0.86, 1.10)))
        m.slab(w, 0.26, 0.06, y=0.13, z=s * (d / 2 - 0.05), color="#28341f")
        m.slab(0.06, 0.26, d, x=s * (w / 2 - 0.05), y=0.13, color="#28341f")
    for x, z in ((-11, -1), (-4, -1), (4, -1), (11, -1), (-11, 1), (-3, 1), (5, 1), (12, 1)):
        with m.at(x, 0.36, z * (d / 2 + 0.55)):   # bollards
            m.part("lathe", pts=[(0.24, 0), (0.24, 0.06), (0.15, 0.1), (0.13, 0.34), (0.23, 0.42), (0.23, 0.5), (0.1, 0.56), (0, 0.56)], seg=10, color="#2a2c30")
    for x in (-13, -8.6, -1.2, 1.6, 7.4, 13):   # tyres against the wall
        for s in (-1, 1):
            m.part("ring", x + 0.6 * s, 0.22, s * (d / 2 - 0.16), r=0.36, thick=0.13, pitch=90, seg=12, color="#17171a")
    for x in (9.0, 9.5):   # a ladder
        m.tube([(x, 0.03, d / 2 - 0.22), (x, 0.8, d / 2 - 0.22), (x, 0.8, d / 2 + 0.5), (x, 0.36, d / 2 + 0.5)], 0.035, "#c8a02a", seg=5, mat="metal")
    # the lamp
    m.part("lathe", -14.9, 0.3, -d / 2 - 0.3, pts=[(0.22, 0), (0.2, 0.3), (0.09, 0.5), (0.07, 5.4), (0.07, 5.5)], seg=8, color="#30363c")
    m.tube([(-14.9, 5.6, -d / 2 - 0.3), (-14.6, 5.9, -d / 2), (-13.9, 5.95, -d / 2 + 0.7)], 0.05, "#30363c", seg=5)
    m.part("dome", -13.9, 5.72, -d / 2 + 0.7, r=0.32, ry=0.2, color="#30363c", seg=8)
    m.part("light", -13.9, 5.6, -d / 2 + 0.7, r=0.14, color="#ffc878")

    def afloat(x, z, rock, first):
        pole = "%g,%g" % (x, z)
        for k in range(first, len(m.lines)):
            line, _, note = m.lines[k].partition("   #")
            m.lines[k] = line + " group=float rock=%g pole=%s" % (rock, pole)

    # the fishing boat, 10 m, along the quay
    at = len(m.lines)
    with m.at(-6.4, 0, 4.6, rot=90):
        m.part("hull", 0, 0.18, 0, len=10.2, wid=3.2, hgt=1.2, shape="dart", round=4, seg=12, belly=0.5, color="#7a2418")
        m.part("hull", 0, 0.62, 0, len=10.4, wid=3.3, hgt=1.7, shape="dart", round=5, seg=12, belly=0.3, color="#2c5a72")
        m.part("hull", 0, 1.44, 0, len=10.5, wid=3.4, hgt=0.14, shape="dart", round=5, seg=12, color="#e4ded0")
        m.part("hull", 0, 1.49, 0.05, len=9.8, wid=2.9, hgt=0.14, shape="dart", round=5, seg=12, color=WOOD)
        for k in range(5):
            m.slab(0.03, 0.01, 6.0, x=-0.9 + k * 0.45, y=1.57, z=0.4, color="#4c3a26")
        m.block(1.9, 1.75, 2.3, y=1.5, z=1.9, corner=0.2, edge=0.08, color="#e8e2d2")
        m.slab(2.2, 0.12, 2.8, y=3.3, z=1.85, color="#8a3020")
        m.slab(1.6, 0.55, 0.05, y=2.7, z=0.74, color="#1c2a34", mat="glass")
        for s in (-1, 1):
            m.part("window", 0.96 * s, 2.7, 1.9, rot=-90 * s, w=1.2, h=0.6)
        m.slab(0.5, 0.05, 0.9, x=-0.4, y=3.4, z=2.2, color="#30363c")
        m.tube([(0, 1.5, -0.6), (0, 6.2, -0.6)], 0.075, "#d8c8a0", seg=6)
        m.tube([(0, 2.4, -0.6), (0.7, 3.9, -3.6)], 0.05, "#d8c8a0", seg=5)
        for q in ((0, 1.6, -4.7), (1.3, 1.6, 0.4), (-1.3, 1.6, 0.4), (0, 3.3, 2.6)):
            m.tube([(0, 6.1, -0.6), q], 0.014, "#1c1c20", seg=3, round=0)
        m.part("disc", 0, 1.95, -1.9, r=0.42, h=1.5, roll=90, seg=10, color="#3a6a4a")   # the net on its drum
        for s in (-1, 1):
            m.part("disc", 0.8 * s, 1.95, -1.9, r=0.55, h=0.08, roll=90, seg=12, color="#8a8e92", mat="metal")
        for x, z, c in ((-0.7, -3.0, "#d86a2a"), (0.1, -3.2, "#3a7ab8"), (-0.6, 3.9, "#d86a2a"), (0.45, 3.95, "#d8c040")):
            m.slab(0.7, 0.32, 0.5, x=x, y=1.72, z=z, rot=r.uniform(-12, 12), color=c)
            m.slab(0.6, 0.05, 0.4, x=x, y=1.89, z=z, color="#b8c4cc", mat="metal")
        m.part("ring", 0.99, 2.0, 2.75, r=0.3, thick=0.08, rot=90, pitch=90, seg=12, color="#ff6a2a")
        m.part("sphere", 0.9, 3.5, 0.8, r=0.09, seg=6, color="#40ff70", emit=1.0)
        m.part("sphere", -0.9, 3.5, 0.8, r=0.09, seg=6, color="#ff3030", emit=1.0)
        m.part("ring", 0.3, 1.62, -3.95, r=0.3, thick=0.09, seg=10, color=ROPE)
    m.tube([(-10.9, 1.6, 4.7), (-11.0, 1.0, 6.9), (-11.0, 0.75, d / 2 + 0.55)], 0.035, ROPE, seg=4, round=0)
    m.tube([(-1.7, 1.6, 4.9), (-2.8, 1.0, 7.1), (-3.0, 0.75, d / 2 + 0.55)], 0.035, ROPE, seg=4, round=0)
    afloat(-6.4, 4.6, 0.42, at)
    # a launch with an outboard
    at = len(m.lines)
    with m.at(7.4, 0, -4.2, rot=-76):
        m.part("hull", 0, 0.32, 0, len=6.0, wid=2.0, hgt=0.95, shape="dart", round=4, seg=10, belly=0.4, color="#d8d4c8")
        m.part("hull", 0, 0.74, 0, len=6.1, wid=2.08, hgt=0.1, shape="dart", round=4, seg=10, color="#a83226")
        m.part("hull", 0, 0.77, 0.5, len=4.4, wid=1.5, hgt=0.1, shape="dart", round=4, seg=10, color="#3a3228")
        for z in (-0.4, 1.0):
            m.slab(1.6, 0.07, 0.4, y=0.92, z=z, color=WOOD)
        m.slab(1.3, 0.42, 0.05, y=1.12, z=-1.05, pitch=28, color="#28404c", mat="glass")
        m.block(0.4, 0.62, 0.55, y=0.62, z=2.9, corner=0.12, edge=0.08, color="#24282c")
        m.part("ring", 0.2, 0.9, 1.9, r=0.26, thick=0.08, seg=10, color=ROPE)
    m.tube([(4.6, 0.9, -4.9), (4.1, 0.6, -7.0), (4.0, 0.75, -d / 2 - 0.55)], 0.03, ROPE, seg=4, round=0)
    afloat(7.4, -4.2, 0.8, at)
    # a dinghy and its oars
    at = len(m.lines)
    with m.at(10.6, 0, 4.4, rot=24):
        m.part("hull", 0, 0.24, 0, len=3.5, wid=1.35, hgt=0.7, shape="dart", round=3, seg=9, belly=0.4, color="#4a7a5a")
        m.part("hull", 0, 0.56, 0.04, len=3.1, wid=1.08, hgt=0.1, shape="dart", round=3, seg=9, color="#3a2c1e")
        for z in (-0.5, 0.6):
            m.slab(1.15, 0.05, 0.26, y=0.62, z=z, color=WOOD)
        for s in (-1, 1):
            m.tube([(0.2 * s, 0.7, -1.1), (0.62 * s, 0.7, 1.2)], 0.03, "#c8b080", seg=4)
    afloat(10.6, 4.4, 0.95, at)
    # a buoy, a barrel and a crate somebody lost
    for x, z, rock, what in ((0.6, -1.4, 0.95, 0), (-10.6, -4.6, 0.9, 1), (1.6, 6.6, 0.9, 2)):
        at = len(m.lines)
        if what == 0:
            m.part("lathe", x, 0, z, pts=[(0.62, 0), (0.66, 0.3), (0.58, 0.55), (0.2, 1.5), (0.1, 1.6), (0, 1.6)], seg=10, color="#c8301e")
            m.part("lathe", x, 0, z, pts=[(0.45, 0.86), (0.36, 1.1)], seg=10, color="#e8e4dc")
            m.part("sphere", x, 1.75, z, r=0.13, seg=6, color="#ffd040", emit=1.0)
        elif what == 1:
            m.part("disc", x, 0.14, z, r=0.3, h=0.88, roll=90, rot=30, seg=12, color="#2a5a8a")
        else:
            m.box(0.8, 0.5, 0.7, x=x, y=0.12, z=z, rot=25, roll=8, color="#7a6240")
        afloat(x, z, rock, at)
    return m


def watered():
    """The dark plates that stood for water become water."""
    # (file, model, how the plate's line starts, its new colour, how many)
    for file, model, start, color in (
        ("props_docks.txt", "ship_hull", "  part box w=64 h=0.02 d=20", "#0f2a33"),
        ("props_swamp.txt", "boat_wreck", "  part plate", "#0c1610"),
        ("props_swamp.txt", "reeds", "  part plate", "#0c1610"),
        ("props_swamp.txt", "dock_wood", "  part box w=5 h=0.02", "#0c1610"),
        ("props_swamp.txt", "sunken_car", "  part plate", "#0c1610"),
        ("props_swamp.txt", "bog_pool", '  part plate pts="0,-4;', "#0c1610"),
        ("props_estate.txt", "fountain_skull", "  part disc r=2.95", "#123430"),
    ):
        path = os.path.join(MODELS, file)
        with open(path, encoding="utf-8", newline="") as f:
            lines = f.read().split("\n")
        i = next(k for k, l in enumerate(lines) if re.match(r"model " + model + r"\b", l))
        while not lines[i].startswith(start):
            i += 1
            if lines[i].startswith("model "):
                raise SystemExit("%s: no plate" % model)
        end = "\r" if lines[i].endswith("\r") else ""
        line = lines[i].rstrip("\r").partition("   #")[0]
        line = re.sub(r" (color|emit|mat)=\S+", "", line) + " color=%s mat=water" % color
        lines[i] = line + end
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write("\n".join(lines))
        print("%-16s water" % model)


if __name__ == "__main__":
    path = os.path.join(MODELS, "props_docks.txt")
    with open(path, encoding="utf-8", newline="") as f:
        text = f.read()
    if "\nmodel harbour_basin" not in text:
        nl = "\r\n" if "\r\n" in text else "\n"
        with open(path, "a", encoding="utf-8", newline="") as f:
            f.write(nl + "model harbour_basin" + nl + "  part box w=1" + nl)
    harbour_basin().write()
    watered()
