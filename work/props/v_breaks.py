"""data/models/breaks.txt: what cars drive through (src/Breaks.cpp): wall panels of 2.6 m (standing and what is left of
them), roofs for the buildings over a side way (10.8 m across, 8 m deep), and the pieces that fly."""
import math, os, random, sys
sys.path.insert(0, os.path.dirname(__file__))
from lib import M, circle, write
random.seed(1224)
OUT = os.path.join(os.path.dirname(__file__), "..", "..", "data", "models")
out = []
R = random.uniform
def shade(c, k):
    v = [int(c[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{max(0, min(255, int(q * k))):02x}" for q in v)
def new(n, note): m = M(n, note=note); out.append(m); return m
W = 2.6

# --- planks: a hoarding of weathered boards, a red "keep out" cross on it
def planks(name, col, note, cross=None):
    m = new(name, note)
    for z in (0.09,):
        for y in (0.5, 1.7): m.box(W, 0.14, 0.09, y0=y, z=z, c=shade(col, 0.6))
    n = 9
    for k in range(n):
        h = 2.25 + R(-0.14, 0.14)
        m.box(W / n - 0.02, h, 0.05, x=-W / 2 + (k + 0.5) * W / n, y0=0.03, c=shade(col, R(0.78, 1.12)), rot=R(-1, 1))
    for x in (-W / 2 + 0.05, W / 2 - 0.05): m.box(0.13, 2.35, 0.13, x=x, z=0.09, c=shade(col, 0.55))
    if cross:
        m.beam((-0.8, 0.75, -0.05), (0.8, 1.85, -0.05), 0.03, 0.2, c=cross); m.beam((-0.8, 1.85, -0.05), (0.8, 0.75, -0.05), 0.03, 0.2, c=cross)
    r = new(name + "_rest", "what is left: splintered stumps")
    for k in range(n):
        if k % 3 == 1: continue
        x = -W / 2 + (k + 0.5) * W / n; h = R(0.05, 0.13)
        r.box(W / n - 0.03, h, 0.05, x=x, c=shade(col, R(0.8, 1.1)))
    for k in range(3): r.box(0.2, 0.04, R(0.7, 1.2), x=R(-1, 1), z=R(-0.9, 0.9), rot=R(0, 180), c=shade(col, R(0.7, 1.1)))
planks("brk_planks", "#9a7448", "a wall of old boards", "#b8302a")
planks("brk_fair", "#d8c49a", "a painted fairground wall", "#2a7fb0")

# --- bricks
def bricks(name, col, note, cap):
    m = new(name, note)
    m.box(W - 0.02, 2.0, 0.3, c=shade(col, 0.55))
    rows = 7
    for r in range(rows):
        y = 0.03 + r * 0.285; off = 0.0 if r % 2 else 0.26
        for k in range(6):
            x = -W / 2 + off + 0.26 + (k - 0.5) * 0.52
            a, b = max(-W / 2 + 0.01, x - 0.245), min(W / 2 - 0.01, x + 0.245)
            if b - a < 0.08: continue
            m.box(b - a, 0.25, 0.36, x=(a + b) / 2, y0=y, c=shade(col, R(0.82, 1.16)))
    m.box(W, 0.12, 0.5, y0=2.02, c=cap)
    q = new(name + "_rest", "what is left: a row of broken bricks")
    for k in range(5):
        if k in (1, 3): continue
        q.box(0.45, 0.12, 0.34, x=-W / 2 + 0.26 + k * 0.52, c=shade(col, R(0.8, 1.1)))
    for k in range(7): q.box(0.24, 0.1, 0.13, x=R(-1.2, 1.2), z=R(-1.1, 1.1), rot=R(0, 180), c=shade(col, R(0.75, 1.15)))
bricks("brk_brick", "#a4553c", "a brick wall", "#b9b0a2")
bricks("brk_stone", "#7d7f7c", "an old churchyard wall", "#9a9c96")
bricks("brk_tile", "#c9cfc6", "a walled-up tunnel", "#5a6a64")

# --- corrugated iron
m = new("brk_sheet", "corrugated iron on posts")
n = 13
for k in range(n):
    x = -W / 2 + (k + 0.5) * W / n
    m.box(W / n * 0.6, 2.2 + 0.05 * ((k * 5) % 3), 0.07, x=x, z=-0.02 if k % 2 else 0.03, c=shade("#8b9094" if (k // 4) % 2 else "#94694a", R(0.85, 1.1)))
m.box(W, 2.1, 0.03, c="#6d7276")
for x in (-W / 2 + 0.05, W / 2 - 0.05): m.box(0.1, 2.35, 0.1, x=x, z=0.09, c="#4a4e52")
for y in (0.55, 1.75): m.box(W, 0.08, 0.06, y0=y, z=0.09, c="#4a4e52")
m = new("brk_sheet_rest", "a torn strip of it")
for k in (1, 2, 6, 10, 11): m.box(W / n * 0.7, 0.1, 0.05, x=-W / 2 + (k + 0.5) * W / n, c="#7d6a5a")
m.box(0.9, 0.03, 0.7, x=0.5, z=0.8, rot=25, c="#8b9094"); m.box(0.7, 0.03, 0.8, x=-0.7, z=-0.7, rot=70, c="#94694a")

# --- chain-link
m = new("brk_wire", "chain-link on steel posts")
for x in (-W / 2 + 0.04, W / 2 - 0.04): m.cyl(0.05, 2.3, x=x, c="#8a9094", seg=6)
for y in (0.12, 2.15): m.box(W, 0.06, 0.05, y0=y, c="#8a9094")
for k in range(-4, 9):
    a, b = -W / 2 + k * 0.325, -W / 2 + k * 0.325 + 2.0
    for (p, q, ya, yb) in ((a, b, 0.15, 2.15), (a, b, 2.15, 0.15)):
        t0, t1 = max(0.0, (-W / 2 - p) / (q - p)), min(1.0, (W / 2 - p) / (q - p))
        if t1 - t0 < 0.05: continue
        m.beam((p + (q - p) * t0, ya + (yb - ya) * t0, 0), (p + (q - p) * t1, ya + (yb - ya) * t1, 0), 0.028, c="#9aa2a6")
m.box(1.0, 0.5, 0.03, y0=1.2, z=-0.05, c="#e8c030"); m.box(0.8, 0.1, 0.03, y0=1.4, z=-0.07, c="#1c1c1c")
m = new("brk_wire_rest", "bent posts and a roll of mesh")
for x in (-W / 2 + 0.04, W / 2 - 0.04): m.cyl(0.05, 0.12, x=x, c="#8a9094", seg=6)
for k in range(5): m.beam((-0.9 + k * 0.4, 0.04, 0.3), (-0.4 + k * 0.4, 0.05, 1.2), 0.03, c="#9aa2a6")

# --- canvas
def cloth(name, a, b, note):
    m = new(name, note)
    n = 6
    for k in range(n): m.box(W / n + 0.005, 2.35, 0.05, x=-W / 2 + (k + 0.5) * W / n, y0=0.04, z=0.03 * math.sin(k * 1.9), c=a if k % 2 else b)
    for k in range(n): m.box(W / n * 0.96, 0.26, 0.06, x=-W / 2 + (k + 0.5) * W / n, y0=2.16, z=-0.05, c=b if k % 2 else a)
    for x in (-W / 2 + 0.05, W / 2 - 0.05): m.cyl(0.06, 2.55, x=x, c="#7a5a3a", seg=6)
    r = new(name + "_rest", "torn canvas on the ground")
    r.box(1.1, 0.03, 0.8, x=-0.5, z=0.5, rot=20, c=a); r.box(0.8, 0.035, 0.6, x=0.6, z=-0.5, rot=-30, c=b)
    for x in (-W / 2 + 0.05, W / 2 - 0.05): r.cyl(0.06, 0.12, x=x, c="#7a5a3a", seg=6)
cloth("brk_cloth", "#c8352e", "#efe6d2", "a marquee's striped canvas")
cloth("brk_cloth_dark", "#2c2a34", "#5a4a6a", "the mourners' tent")

# --- greenhouse glass
m = new("brk_glass", "a greenhouse wall")
m.box(W, 0.35, 0.16, c="#8d8a80")
for k in range(4):
    x = -W / 2 + (k + 0.5) * W / 4
    for r in range(2): m.box(W / 4 - 0.07, 0.86, 0.03, x=x, y0=0.4 + r * 0.92, c="#a8d4cc" if (k + r) % 3 else "#c4e6e0", emit=0.06)
for k in range(5): m.box(0.06, 1.95, 0.07, x=-W / 2 + k * W / 4, y0=0.32, c="#e6ebe6")
for y in (1.27, 2.2): m.box(W, 0.06, 0.07, y0=y, c="#e6ebe6")
m = new("brk_glass_rest", "its broken foot")
for k in (0, 2, 3): m.box(0.5, 0.12, 0.16, x=-W / 2 + 0.35 + k * 0.62, c="#8d8a80")
for k in range(9): m.box(R(0.1, 0.25), 0.02, R(0.08, 0.2), x=R(-1.2, 1.2), z=R(-1, 1), rot=R(0, 180), c="#c4e6e0")

# --- blocks of ice and snow
m = new("brk_ice", "a wall of ice blocks")
for r in range(4):
    off = 0.0 if r % 2 else 0.32
    for k in range(5):
        a, b = max(-W / 2, -W / 2 + off + (k - 0.5) * 0.65), min(W / 2, -W / 2 + off + (k + 0.5) * 0.65)
        if b - a < 0.12: continue
        m.box(b - a - 0.03, 0.47, 0.5, x=(a + b) / 2, y0=r * 0.49, z=R(-0.03, 0.03), c=shade("#a9cfe2", R(0.88, 1.12)))
m.box(W, 0.14, 0.6, y0=1.95, c="#eef4fa")
m = new("brk_ice_rest", "broken blocks")
for k in range(8): m.box(R(0.15, 0.32), R(0.06, 0.13), R(0.15, 0.3), x=R(-1.2, 1.2), z=R(-0.9, 0.9), rot=R(0, 90), c=shade("#a9cfe2", R(0.9, 1.15)))

# --- a clipped hedge
m = new("brk_hedge", "a clipped hedge")
m.box(W, 1.7, 0.7, y0=0.08, c="#22401f")
for k in range(26): m.boxc(R(0.28, 0.5), R(0.25, 0.45), R(0.3, 0.45), x=R(-1.15, 1.15), y=R(0.3, 1.8), z=random.choice((-0.3, 0.3)) + R(-0.05, 0.05), rot=R(0, 90), c=shade("#2f5a2a", R(0.75, 1.3)))
for k in range(10): m.boxc(R(0.3, 0.5), 0.25, R(0.3, 0.6), x=-1.2 + k * 0.265, y=1.8 + R(-0.04, 0.06), rot=R(0, 90), c=shade("#3a6a32", R(0.85, 1.25)))
m = new("brk_hedge_rest", "twigs and earth")
for k in range(6): m.beam((R(-1.2, 1.2), 0.02, R(-0.5, 0.5)), (R(-1.2, 1.2), 0.1, R(-0.9, 0.9)), 0.06, c="#4a3520")
for k in range(6): m.box(R(0.2, 0.4), 0.08, R(0.2, 0.4), x=R(-1.2, 1.2), z=R(-0.8, 0.8), rot=R(0, 90), c=shade("#2f5a2a", R(0.8, 1.2)))

# --- roofs: 10.8 m across the way (x), 8 m along it (z)
def gable(name, col, note, step=0.9, ridge="#3a3026", over=0.4):
    m = new(name, note)
    w, d, lo, hi = 10.8 / 2 + over, 8.0 / 2 + over, 2.35, 4.3
    n = int(2 * d / step)
    for sx in (-1, 1):
        for k in range(n):
            z0 = -d + k * 2 * d / n; z1 = z0 + 2 * d / n - 0.03; zc = (z0 + z1) / 2
            m.beam((sx * w, lo, zc), (0.0, hi, zc), z1 - z0, 0.09, c=shade(col, R(0.82, 1.14)))
    m.box(0.3, 0.16, 2 * d, y0=hi - 0.02, c=ridge)
    return m
m = gable("brk_roof_barn", "#6e4a34", "a barn's roof"); m.box(1.1, 0.5, 1.1, y0=4.2, z=1.2, c="#8a4a3a")
gable("brk_roof_sheet", "#7f878c", "a shed's tin roof", 0.6, "#5a6064")
gable("brk_roof_ice", "#e8eef4", "a snowed-in roof", 1.4, "#ffffff")
gable("brk_roof_slate", "#4a5058", "a slate roof", 0.7, "#33383e")
m = gable("brk_roof_glass", "#b4dcd4", "a greenhouse's roof", 0.98, "#e6ebe6")
for sx in (-1, 1):
    for k in range(6): m.beam((sx * 5.8, 2.42, -4.4 + k * 1.76), (0, 4.38, -4.4 + k * 1.76), 0.09, 0.09, c="#e6ebe6")
def marquee(name, a, b, note):
    m = new(name, note)
    # four sides, each of stripes that run up from the eaves to the hips
    w, d, lo, hi, n = 5.8, 4.4, 2.42, 4.95, 8
    for side in range(4):
        half, deep = (w, d) if side % 2 == 0 else (d, w)
        for k in range(n):
            u = -half + (k + 0.5) * 2 * half / n
            q = abs(u) / half
            pts = [(u, lo, deep), (u, lo + (hi - lo) * (1 - q), deep * q)]
            turn = [(lambda p: (p[0], p[1], -p[2])), (lambda p: (p[2], p[1], p[0])), (lambda p: (p[0], p[1], p[2])), (lambda p: (-p[2], p[1], p[0]))][side]
            m.beam(turn(pts[0]), turn(pts[1]), 2 * half / n + 0.01, 0.05, c=a if (k + side) % 2 else b)
        m.beam(*[(lambda p, s=side: ((1, -1, -1, 1)[s] * p[0], p[1], (1, 1, -1, -1)[s] * p[2]))(p) for p in ((w, lo, d), (0.0, hi, 0.0))], 0.22, 0.1, c=b)
    m.ball(0.3, y=5.1, c="#e8c040")
marquee("brk_roof_tent", "#c8352e", "#efe6d2", "a marquee's top")
marquee("brk_roof_mourn", "#2c2a34", "#5a4a6a", "the mourners' tent's top")

# --- what flies
def chunk(name, note): return new(name, note)
m = chunk("chk_plank", "a board"); m.box(0.24, 0.05, 1.3, c="#9a7448")
m = chunk("chk_plank_b", "half a board"); m.box(0.22, 0.05, 0.7, c="#7c5c3a"); m.box(0.05, 0.04, 0.2, x=0.05, z=-0.42, c="#a88454")
m = chunk("chk_brick", "a lump of wall"); m.box(0.5, 0.25, 0.3, c="#a4553c"); m.box(0.25, 0.22, 0.28, x=0.08, y0=0.24, c="#8e4832")
m = chunk("chk_brick_b", "a brick"); m.box(0.26, 0.12, 0.14, c="#b0604a")
m = chunk("chk_stone", "a lump of stone"); m.box(0.5, 0.28, 0.36, c="#7d7f7c"); m.box(0.24, 0.2, 0.22, x=-0.1, y0=0.26, c="#8e908c")
m = chunk("chk_sheet", "a torn sheet")
for k in range(5): m.box(0.13, 0.05 + 0.03 * (k % 2), 1.1 - 0.12 * k, x=-0.3 + k * 0.15, z=0.03 * k, c="#8b9094" if k % 2 else "#94694a")
m = chunk("chk_cloth", "a rag of canvas"); m.box(0.7, 0.04, 0.45, c="#c8352e"); m.box(0.5, 0.05, 0.4, x=0.2, z=0.35, rot=18, c="#efe6d2")
m = chunk("chk_cloth_dark", "a black rag"); m.box(0.7, 0.04, 0.45, c="#2c2a34"); m.box(0.5, 0.05, 0.4, x=0.2, z=0.35, rot=18, c="#5a4a6a")
m = chunk("chk_glass", "shards"); m.box(0.3, 0.02, 0.2, c="#c4e6e0", emit=0.1); m.box(0.18, 0.02, 0.24, x=0.25, z=0.15, rot=35, c="#a8d4cc", emit=0.1); m.box(0.06, 0.05, 0.7, x=-0.2, z=0.1, rot=12, c="#e6ebe6")
m = chunk("chk_ice", "a block of ice"); m.box(0.45, 0.32, 0.4, c="#a9cfe2"); m.box(0.2, 0.16, 0.22, x=0.24, y0=0.02, z=0.18, rot=30, c="#cfe6f0")
m = chunk("chk_leaf", "a branch with leaves"); m.beam((-0.4, 0.06, 0), (0.45, 0.1, 0.1), 0.06, c="#4a3520")
for k in range(4): m.boxc(0.26, 0.2, 0.24, x=-0.2 + k * 0.2, y=0.14, z=0.08 * (-1) ** k, rot=k * 25, c=shade("#2f5a2a", 0.85 + 0.12 * k))
m = chunk("chk_beam", "a roof beam"); m.box(0.2, 0.18, 2.4, c="#5a4230")
m = chunk("chk_roof", "a slab of roof"); m.box(1.4, 0.09, 1.0, c="#6e4a34"); m.box(1.2, 0.1, 0.3, y0=0.05, z=0.2, c="#84583e")
m = chunk("chk_roof_grey", "a slab of tin or slate"); m.box(1.4, 0.08, 1.0, c="#6b7278"); m.box(1.2, 0.09, 0.3, y0=0.05, z=0.2, c="#59606a")

write(os.path.join(OUT, "breaks.txt"), "# What cars drive through (src/Breaks.cpp), written by work/props/v_breaks.py", out)
print("ok", len(out))
