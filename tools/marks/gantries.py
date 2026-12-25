"""The arches over the start lines, one for each venue: feet beyond +-13 m, nothing lower than 5 m above the road, and on
top the track's name, which the renderer prints (`part banner ad=title`)."""
from common import *

V = "gantries"
LEG = 14.4


def sign(m, y, w=16.0, h=2.1, frame="#2a2a2e", check=("#16161a", "#e8e6e0"), z=0.0):
    """The board with the track's name, lying on the beam: a frame, a chequered rim before and behind."""
    m.block(w + 0.5, 0.2, h + 0.4, y=y, z=z, corner=0.08, edge=0.04, color=frame)
    m.part("banner", 0, y + 0.225, z, w=w, h=h, ad="title")
    n = int((w + 0.5) / 0.5)
    for s in (-1, 1):
        for k in range(n):
            m.slab((w + 0.5) / n, 0.1, 0.34, x=-(w + 0.5) / 2 + (k + 0.5) * (w + 0.5) / n, y=y + 0.1, z=z + s * (h / 2 + 0.38), color=check[k % 2])


def lamps(m, y, z=1.5, n=5, color="#ff3a20", box="#141416"):
    """The start lights, hung on the side of the grid."""
    m.block(n * 0.72 + 0.3, 0.62, 0.34, y=y - 0.3, z=z, corner=0.06, color=box)
    for k in range(n):
        x = (k - (n - 1) / 2) * 0.72
        m.disc(0.25, 0.08, x=x, y=y, z=z + 0.18, pitch=90, color=color, seg=14, emit=0.95)
        m.disc(0.3, 0.05, x=x, y=y, z=z + 0.16, pitch=90, color="#3a3a3e", seg=14)


def spot(m, x, y, z, color=WARM, shine=False):
    """A floodlight on the arch, down on the road; shine: it lights it up, too (where nothing else does)."""
    m.part("lathe", x, y, z, pitch=-150 if z < 0 else 150, pts=[(0, 0.3), (0.12, 0.28), (0.26, 0), (0.22, 0.02), (0, 0.06)], seg=12, color="#2c2e32")
    m.disc(0.2, 0.02, x=x, y=y - 0.03, z=z, pitch=30 if z < 0 else -30, color=color, seg=12, emit=0.95)
    if shine:
        m.light(x, y - 0.3, z, color, r=0.08)


@model(V, "the scrapyard's arch: stacks of pressed cars, a crane's girder, a skull of hubcaps", "lamp=1")
def gantry_junkyard(m):
    cars = ("shell_sedan", "shell_hatch", "shell_flat", "shell_wagon", "shell_sedan", "shell_hatch")
    paint = ("#8a3a24", "#4a6a7a", "#a08a4a", "#5c6a3c", "#7a2a2a", "#8a8c88", "#3a4a6a", "#a86a30", "#6a5a78", "#4c7a68", "#b0a890", "#6e3a20")
    for s in (-1, 1):
        for k in range(6):
            i = k + (6 if s > 0 else 0)
            m.part("shell", s * LEG + 0.18 * math.sin(i * 2.3), 0.05 + k * 0.94, 0.25 * math.cos(i * 1.7), rot=(0 if i % 2 else 180) + 6 * math.sin(i * 3.1), roll=2.2 * math.sin(i), of=cars[(i * 5) % 6],
                   color=paint[i], sy=0.6, sx=0.96, dent=0.14, rust=0.45, glass=0, lights=0, seed=i + 3, keep=0.4)
        m.slab(2.7, 0.16, 4.2, x=s * LEG, y=5.86, color="#4a4642")
        m.turned([(0, 0), (0.2, 0), (0.22, 0.1), (0.16, 0.36), (0, 0.4)], s * LEG, 6.0, 1.6, color="#ff9a20", seg=10, emit=0.9)
        m.light(s * LEG, 6.3, 1.6, "#ffa040")
        m.part("tyre", s * (LEG - 0.1), 6.04, -1.5, r=0.42, w=0.24, seg=14, wear=0.7, color="#222224")
    for z in (-0.9, 0.9):
        m.lattice((-LEG, 6.55, z), (LEG, 6.55, z), 0.42, "#c08a20", n=30, r=0.08, thin=0.04)
    for x in (-9.5, -3.2, 3.2, 9.5):
        m.slab(0.3, 0.14, 2.6, x=x, y=7.02, color="#8a6418")
    sign(m, 7.1, 14.0, frame="#6a3a20")
    lamps(m, 6.0, 1.45)
    # the skull: a bonnet, hubcaps for eyes, spanners for teeth
    for s in (-1, 1):
        with m.at(s * 9.9, 7.2, 0):
            m.part("loft", pts=[(-1.0, -1.1), (1.0, -1.1), (1.3, 0.1), (0.7, 0.55), (0.62, 1.25), (-0.62, 1.25), (-0.7, 0.55), (-1.3, 0.1)], prof=[(-0.1, 0), (0, 0.08), (0, 0.22), (-0.14, 0.34)], corner=0.25, color="#b8b4a8", mat="paint")
            for q in (-1, 1):
                m.turned([(0.42, 0), (0.4, 0.06), (0.24, 0.09), (0.14, 0.04), (0, 0.05)], q * 0.52, 0.33, -0.2, color="#c8ccd0", seg=16, mat="metal")
                m.disc(0.15, 0.07, x=q * 0.52, y=0.36, z=-0.2, color="#ff4020", seg=10, emit=0.9)
            m.part("loft", 0, 0.33, 0.35, pts=[(-0.16, 0.16), (0, -0.2), (0.16, 0.16)], prof=[(0, 0), (0, 0.03)], color="#2a2018")
            for k in range(5):
                m.slab(0.13, 0.05, 0.5, x=(k - 2) * 0.23, y=0.36, z=0.95, color="#8a8e92", mat="metal")
    # a chain with an engine hanging over the shoulder
    m.bar((-11.4, 6.2, 0), (-11.4, 5.3, 0), 0.05, "#5a5650", seg=4)
    m.block(0.7, 0.5, 0.9, x=-11.4, y=4.75, corner=0.08, color="#5a5c5e", mat="metal")
    for x in (-7, 7):
        spot(m, x, 6.2, 1.2)


@model(V, "the cemetery's arch: pillars with angels, wrought iron from one to the other, open gates", "lamp=1")
def gantry_cemetery(m):
    S, I = "#8a8a84", "#1e2024"
    for s in (-1, 1):
        with m.at(s * LEG, 0, 0):
            for w, y0, h, c in ((2.8, 0, 0.5, 0.9), (2.4, 0.5, 0.3, 1.0), (2.0, 0.8, 4.6, 0.96), (2.5, 5.4, 0.35, 1.05), (2.8, 5.75, 0.3, 1.0)):
                m.block(w, h, w, y=y0, corner=0.05, edge=0.06, color=tint(S, c))
            for k in range(6):   # courses
                m.slab(2.03, 0.03, 2.03, y=1.5 + k * 0.7, color=tint(S, 0.7))
            for q in range(4):
                with m.at(rot=q * 90):
                    m.part("loft", 0, 2.6, -1.0, pitch=-90, pts=[(-0.45, -0.9), (0.45, -0.9), (0.45, 0.6), (0, 1.15), (-0.45, 0.6)], prof=[(0, 0), (0, 0.05)], color=tint(S, 0.62))
                    m.text("RIP", 0, 2.6, -1.08, 0.42, "#c8a040")
            m.part("shell", 0, 6.05, 0.2, rot=180, of="fig_angel", sx=1.6, sy=1.6, sz=1.6, color="#b4b4ac", keep=0.5)
            m.part("leaves", 0, 0.9, 1.1, rx=1.3, ry=0.8, rz=0.35, size=0.16, n=90, color="#2c4424", col2="#1a2a16")
            m.turned([(0, 0), (0.2, 0), (0.24, 0.12), (0.2, 0.5), (0, 0.66)], -s * 1.35, 4.5, 0.9, color="#ffd890", seg=8, emit=0.95)
            m.bar((-s * 1.0, 5.3, 0.9), (-s * 1.35, 5.2, 0.9), 0.04, I)
            m.light(-s * 1.35, 4.7, 1.2, WARM)
            # its gate stands open along the road
            for z in (0.0, 4.2):
                m.bar((-s * 1.15, 0, 1.2 + z), (-s * 1.15, 2.7, 1.2 + z), 0.06, I)
            for y in (0.35, 1.5, 2.4):
                m.bar((-s * 1.15, y, 1.2), (-s * 1.15, y, 5.4), 0.035, I)
            for k in range(1, 12):
                z = 1.2 + k * 0.35
                top = 2.6 + 0.5 * math.sin(k / 12 * math.pi)
                m.bar((-s * 1.15, 0.2, z), (-s * 1.15, top, z), 0.022, I, seg=4)
                m.part("cone", -s * 1.15, top + 0.09, z, pitch=90, r=0.05, len=0.18, seg=4, color="#c8a040")
    for z in (-0.95, 0.95):
        arc = lambda k, up: ((-1 + k / 8) * (LEG - 1.2), 5.7 + up + 1.3 * math.sin(k / 16 * math.pi), z)
        for up, r in ((0, 0.17), (0.5, 0.09), (0.66, 0.07)):
            m.tube([arc(k, up) for k in range(17)], r, I, n=2, seg=6)
        for k in range(1, 48):
            x = (-1 + k / 24) * (LEG - 1.2)
            y = 5.7 + 1.3 * math.sin(k / 48 * math.pi)
            m.bar((x, y, z), (x, y + 0.66, z), 0.045, I, seg=4)
            if k % 2:
                m.part("cone", x, y + 0.92, z, pitch=90, r=0.12, len=0.5, seg=4, color="#c8a040")
        for k in range(1, 12):   # scrolls
            x = (-1 + k / 6) * (LEG - 1.2)
            m.part("ring", x, 6.0 + 1.3 * math.sin(k / 12 * math.pi), z, pitch=90, r=0.16, thick=0.025, seg=12, color=I)
    sign(m, 7.75, 13.0, frame="#5a5a56", check=("#2a2a2c", "#a8a8a0"))
    for x in (-5.5, 0, 5.5):
        m.slab(0.4, 0.9, 1.6, x=x, y=7.3, color="#4a4a48")
    lamps(m, 6.55, 1.25, box="#1e2024")
    m.skull(0, 7.98, -1.75, 3.0, pitch=-62, eyes="#ff5030")


@model(V, "the harbour's arch: containers on containers", "lamp=1")
def gantry_docks(m):
    def box(x, y, z, long, color, name, along="z"):
        with m.at(x, y, z, rot=0 if along == "z" else 90):
            m.block(2.36, 2.5, long, corner=0.04, edge=0.05, color=color, mat="paint")
            for q in (-1, 1):
                for e in (-1, 1):
                    m.slab(0.16, 2.56, 0.16, x=q * 1.12, y=1.27, z=e * (long / 2 - 0.08), color=tint(color, 0.7))
            n = int(long / 0.42)
            for k in range(n):
                z0 = -long / 2 + (k + 0.5) * long / n
                m.slab(2.46, 2.1, 0.16, y=1.25, z=z0, color=tint(color, 0.86))
                m.slab(2.0, 0.06, 0.16, y=2.52, z=z0, color=tint(color, 0.82))
            m.text(name, -1.27, 1.3, 0, 0.75, "#ece6d4", face="left")
            m.text(name, 1.27, 1.3, 0, 0.75, "#ece6d4", face="right")
            for q in (-0.35, 0.35):   # the doors' rods
                m.bar((q, 0.15, -long / 2 - 0.05), (q, 2.35, -long / 2 - 0.05), 0.03, "#c8c8c0", seg=4)
                m.slab(0.3, 0.06, 0.06, x=q + 0.12, y=1.1, z=-long / 2 - 0.08, color="#c8c8c0")

    box(-LEG, 0, 0.3, 6.0, "#8a3222", "GRAVES")
    box(-LEG - 0.1, 2.6, -0.2, 6.0, "#2f5a72", "SONS", )
    box(LEG, 0, -0.2, 6.0, "#3c6a48", "BONES")
    box(LEG + 0.12, 2.6, 0.3, 6.0, "#b07a24", "ASHES")
    for x, c, n in ((-9.75, "#6a2a5a", "FRAGILE"), (0.0, "#24465e", "THIS SIDE UP"), (9.75, "#8a4420", "NO RETURNS")):
        box(x, 5.22, 0, 9.6, c, n, along="x")
    sign(m, 7.78, 15.0, frame="#d8a020", check=("#1a1a1c", "#e0b020"))
    lamps(m, 6.1, 1.42)
    for s in (-1, 1):
        with m.at(s * LEG, 7.8, 0):   # a lamp to port, one to starboard
            m.turned([(0, 0), (0.5, 0), (0.5, 0.1), (0.36, 0.16), (0.36, 0.9), (0.46, 1.0), (0.1, 1.3), (0, 1.3)], color="#2c3036", seg=12)
            m.turned([(0.37, 0.2), (0.4, 0.5), (0.37, 0.86)], color="#ff3020" if s < 0 else "#30ff60", seg=12, emit=0.95)
            m.light(0, 0.6, 0.6, "#ff4030" if s < 0 else "#40ff70")
        for z in (-0.5, 0.5):   # chains hold it
            m.tube([(s * 12.0, 7.8, z * 3.2), (s * 13.2, 6.0, z * 5.0), (s * 14.2, 2.6, z * 6.2)], 0.06, "#4a4c50", n=2, seg=4)
        m.part("ring", s * 8.8, 6.6, 1.36, pitch=90, r=0.5, thick=0.13, seg=18, color="#e85a28")
        for q in range(4):
            a = q * math.pi / 2
            m.slab(0.2, 0.3, 0.3, x=s * 8.8 + math.cos(a) * 0.5, y=6.6 + math.sin(a) * 0.5, z=1.36, color="#f0ece0")
        spot(m, s * 6.0, 5.3, 1.5)
    # gulls that do not mind
    for x, z, r in ((-13.6, -1.6, 30), (-12.9, 1.0, 200), (12.8, -1.2, 100)):
        m.part("shell", x, 7.8, z, rot=r, of="bird_trunk", sx=2.2, sy=2.2, sz=2.2, color="#e8e8e4")


@model(V, "the desert's arch: a ranch gate of logs, a horned skull, vultures that wait", "lamp=1")
def gantry_desert(m):
    W, D_ = "#8a6238", "#5c3e22"
    for s in (-1, 1):
        for z in (-1.0, 1.0):
            m.tube([(s * (LEG + 0.5), 0, z * 1.5), (s * LEG, 3.4, z * 1.05), (s * (LEG - 0.2), 7.4, z * 0.8)], 0.3, W, n=2, seg=9, r2=0.22)
        for y0, y1 in ((0.8, 3.2), (3.2, 5.6)):
            m.bar((s * (LEG + 0.3), y0, -1.3), (s * LEG, y1, 1.0), 0.1, D_)
            m.bar((s * (LEG + 0.3), y0, 1.3), (s * LEG, y1, -1.0), 0.1, D_)
        for z in (-0.85, 0.85):
            m.turned([(0.3, 0), (0.34, 0.08), (0.3, 0.16), (0.34, 0.24), (0.3, 0.32), (0.34, 0.4), (0.3, 0.5)], s * (LEG - 0.12), 6.0, z, color="#c8b080", seg=10)
        with m.at(s * (LEG + 0.35), 1.45, 1.75, pitch=78, rot=s * 12):   # a wagon's wheel leans on it
            m.part("ring", r=1.25, thick=0.1, seg=28, color="#6a4426")
            m.disc(0.24, 0.3, color="#4a3020", seg=10)
            for q in range(10):
                a = q * math.pi / 5
                m.bar((math.cos(a) * 0.2, 0, math.sin(a) * 0.2), (math.cos(a) * 1.22, 0, math.sin(a) * 1.22), 0.05, "#7a5230", seg=5)
        with m.at(s * (LEG + 2.0), 0, -1.4):   # a cactus
            m.turned([(0.34, 0), (0.42, 0.6), (0.42, 2.8), (0.3, 3.4), (0, 3.6)], color="#4f7038", seg=14, ribs=10, rib=0.12)
            m.tube([(0.3, 1.3, 0), (1.0, 1.4, 0), (1.05, 2.5, 0)], 0.24, "#567a3c", n=4, seg=10)
            m.tube([(-0.3, 1.8, 0), (-0.9, 1.9, 0), (-0.95, 2.7, 0)], 0.2, "#4a6a34", n=4, seg=10)
            m.part("blossom", 0, 3.6, 0, r=0.2, cup=0.5, color="#e04a7a")
        m.mound(2.0, 0.35, s * LEG, 0.0, "#c09a5c", seed=5 + s)
        m.part("shell", s * 11.9, 7.42, 0.35 * s, rot=180 + 25 * s, of="vulture_body", sx=1.7, sy=1.7, sz=1.7, keep=0.5)
        m.bar((s * 11.0, 6.6, 1.0), (s * 11.0, 5.7, 1.0), 0.03, "#2a2420", seg=3)
        m.turned([(0, 0), (0.24, 0), (0.28, 0.1), (0.24, 0.5), (0.1, 0.62), (0, 0.62)], s * 11.0, 5.1, 1.0, color="#ffc060", seg=8, emit=0.9)
        m.light(s * 11.0, 5.2, 1.2, "#ffb050")
    for y, z in ((6.8, 0.78), (6.8, -0.78)):
        m.tube([(-LEG - 1.5, y, z), (-5, y + 0.08, z), (5, y - 0.05, z), (LEG + 1.5, y, z)], 0.26, W, n=3, seg=10)
    for k in range(14):   # planks
        m.slab(0.95, 0.12, 2.5, x=-6.6 + k * 1.02, y=7.12, z=0.05 * math.sin(k * 4), rot=1.4 * math.sin(k * 7), color=tint("#9a7044", 0.86 + 0.05 * (k % 4)))
    sign(m, 7.18, 12.4, 1.9, frame="#7a5230", check=("#3a2616", "#d8c090"))
    lamps(m, 6.2, 1.25, box="#4a3020")
    m.part("shell", 0, 7.45, -1.7, rot=180, pitch=-30, of="skull_horned", sx=2.6, sy=2.6, sz=2.6, color="#efe6cc")
    for x in (-3.4, 3.4):
        m.tube([(x - 1.6, 6.6, 1.05), (x, 5.9, 1.1), (x + 1.6, 6.6, 1.05)], 0.05, "#c8b080", n=4, seg=5)


@model(V, "the refinery's arch: a bridge of pipes between two flares", "lamp=1")
def gantry_refinery(m):
    G, Y = "#8a9096", "#d8a020"

    def flange(x, y, z, r, axis="x", color="#5c6066"):
        m.disc(r * 1.45, 0.16, x=x, y=y, z=z, roll=90 if axis == "x" else 0, color=color, seg=14)
        for q in range(8):
            a = q * math.pi / 4
            m.ball(0.045, *((x, y + math.cos(a) * r * 1.25, z + math.sin(a) * r * 1.25) if axis == "x" else (x + math.cos(a) * r * 1.25, y, z + math.sin(a) * r * 1.25)), color="#2c2e30", seg=5)

    for s in (-1, 1):
        m.block(3.4, 0.35, 4.0, x=s * (LEG + 0.2), corner=0.1, color="#6a6862")
        for x, z, r, c in ((0.0, -1.1, 0.42, "#a8482a"), (0.0, 0.0, 0.5, G), (0.0, 1.1, 0.42, Y)):
            m.cyl(r, 6.2, s * LEG + x, 0.3, z, color=c, seg=14, mat="metal")
            for y in (0.5, 3.1, 5.6):
                flange(s * LEG + x, y, z, r, "y")
        with m.at(s * (LEG + 1.35), 0.3, 0.3):   # the flare
            m.cyl(0.34, 9.0, color="#7a7e82", seg=12, r2=0.26, mat="metal")
            m.turned([(0.3, 0), (0.5, 0.5), (0.46, 0.9), (0.36, 0.9), (0.3, 0.4)], 0, 8.9, 0, color="#2c2a28", seg=12)
            m.vent("fire", 0, 9.9, 0, r=1.1, rate=12)
            m.railing([(math.cos(a) * 0.9, 5.4, math.sin(a) * 0.9) for a in (0, 1.05, 2.1, 3.14, 4.2, 5.24, 6.28)], 0.8, Y, every=2, r=0.025)
            m.disc(0.95, 0.08, y=5.36, color="#4a4c50", seg=16)
            for k in range(10):
                m.bar((-0.25, 0.6 + k * 0.5, 0.42), (0.25, 0.6 + k * 0.5, 0.42), 0.025, Y, seg=4)
        with m.at(s * (LEG - 0.55), 2.1, 1.1, rot=0):   # a hand wheel
            m.part("ring", 0, 0, 0.55, pitch=90, r=0.5, thick=0.06, seg=18, color="#c82a20")
            m.bar((0, 0, 0), (0, 0, 0.6), 0.05, "#2c2e30")
            for q in range(3):
                a = q * math.pi / 3
                m.bar((-math.cos(a) * 0.5, -math.sin(a) * 0.5, 0.55), (math.cos(a) * 0.5, math.sin(a) * 0.5, 0.55), 0.035, "#c82a20", seg=4)
    for y, z, r, c in ((6.3, -1.1, 0.42, "#a8482a"), (6.45, 0.0, 0.5, G), (6.3, 1.1, 0.42, Y)):
        m.tube([(-LEG, y - 0.4, z), (-LEG + 0.5, y, z), (LEG - 0.5, y, z), (LEG, y - 0.4, z)], r, c, n=1, seg=14, mat="metal")
        for x in (-10.4, -8.9, 8.9, 10.4):
            flange(x, y, z, r)
    for s in (-1, 1):   # a gauge on either side of the name
        with m.at(s * 9.65, 6.95, 0.0):
            m.disc(1.05, 0.22, y=0.1, color="#2c2e32", seg=26)
            m.disc(0.92, 0.04, y=0.24, color="#f0ece0", seg=26)
            for k in range(9):
                a = (-130 + k * 32.5) * math.pi / 180
                m.slab(0.06, 0.02, 0.2, x=math.sin(a) * 0.76, y=0.27, z=-math.cos(a) * 0.76, rot=(-130 + k * 32.5), color="#c82a20" if k > 6 else "#1c1c1e")
            with m.group("needle%d" % (s > 0)):
                m.slab(0.07, 0.03, 0.8, y=0.3, z=-0.3, color="#c82a20")
                m.disc(0.11, 0.05, y=0.3, color="#1c1c1e", seg=10)
            m.move("needle%d" % (s > 0), at=(0, 0, 0), axis="y", turn=[(0, 60 * s), (0.7, 96), (1.1, 80), (1.9, 118), (2.3, 101), (3.1, 60 * s)])
    sign(m, 6.98, 15.6, 2.0, frame="#3a3c40", check=("#1a1a1c", "#e0b020"))
    lamps(m, 5.7, 1.45)
    m.vent("steam", -9.6, 6.6, 1.3, dir=(0, 0.6, 1.6), r=0.9, rate=6, when=(0, 1.6, 5.0))
    for x in (-6, 6):
        spot(m, x, 5.8, 1.3, shine=x > 0)


@model(V, "the swamp's arch: two cypresses, a trunk that fell across, an alligator that likes it there", "lamp=1")
def gantry_swamp(m):
    B, M_ = "#5a4a36", "#6a7a3e"
    for s in (-1, 1):
        with m.at(s * (LEG + 0.2), 0, 0):
            m.turned([(1.5, 0), (0.95, 0.7), (0.7, 1.9), (0.6, 5.0), (0.52, 8.6), (0.3, 10.4), (0, 10.6)], color=B, seg=14, ribs=7, rib=0.16)
            for q in range(6):   # roots and knees
                a = q * 1.05 + 0.3
                m.tube([(math.cos(a) * 0.8, 1.0, math.sin(a) * 0.8), (math.cos(a) * 1.7, 0.45, math.sin(a) * 1.7), (math.cos(a) * 2.4, -0.05, math.sin(a) * 2.4)], 0.24, tint(B, 0.92), n=3, seg=7, r2=0.1)
            for q, (y, l) in enumerate(((7.6, 2.2), (8.6, 1.9), (9.4, 1.6))):
                a = q * 2.3 + (0 if s > 0 else 2)
                tip = (math.cos(a) * l, y + 0.9, math.sin(a) * l)
                m.tube([(0, y, 0), (math.cos(a) * l * 0.5, y + 0.3, math.sin(a) * l * 0.5), tip], 0.16, B, n=2, seg=6, r2=0.06)
                m.part("leaves", *tip, rx=1.1, ry=0.6, rz=1.0, size=0.26, n=80, color="#5c7436", col2="#38502a")
                for k in range(3):   # moss hangs down
                    m.tube([(tip[0] + 0.3 * (k - 1), tip[1] - 0.2, tip[2]), (tip[0] + 0.32 * (k - 1), tip[1] - 1.4 - 0.3 * k, tip[2] + 0.1)], 0.09, "#8a9468", seg=5, r2=0.02)
            m.part("dome", 0.75, 1.6, 0.35, r=0.34, rx=0.4, ry=0.12, rz=0.36, color="#c86a3a")
            m.part("dome", 0.7, 2.1, 0.3, r=0.3, rx=0.32, ry=0.1, rz=0.3, color="#d8804a")
    m.tube([(-LEG - 1.6, 6.3, 0.2), (-6, 6.55, -0.1), (5, 6.5, 0.1), (LEG + 1.8, 6.7, -0.1)], 0.72, tint(B, 1.1), n=4, seg=12, r2=0.55)
    m.part("dome", 0.0, 6.62, -0.1, rx=9.0, ry=0.62, rz=0.66, r=1, seg=16, color=M_)
    for k in range(17):
        x = -12.0 + k * 1.5
        m.tube([(x, 6.2, 0.55), (x + 0.1, 5.8, 0.7), (x + 0.05, 5.2 - 0.3 * abs(math.sin(k * 2.1)), 0.72)], 0.1, "#8a9468", seg=5, r2=0.02)
    for k in range(15):
        m.slab(0.86, 0.12, 2.5, x=-6.5 + k * 0.93, y=7.2, rot=2.2 * math.sin(k * 5.1), color=tint("#7a6444", 0.85 + 0.06 * (k % 4)))
    sign(m, 7.26, 12.6, 1.9, frame="#5a4630", check=("#3a2e1e", "#b0a070"))
    lamps(m, 5.9, 1.15, box="#3a2e20")
    m.part("shell", 9.8, 7.05, 0.0, rot=80, pitch=2, of="gator_body", sx=1.5, sy=1.4, sz=1.4, keep=0.5)
    m.skull(-9.4, 7.7, 0.1, 3.4, rot=170, pitch=-38, eyes="#80ff90")
    m.vent("wisp", -9.4, 7.6, 0.4, r=0.7, rate=2)
    for x in (-11.4, 11.4):
        m.bar((x, 6.1, 0.8), (x, 5.6, 0.9), 0.03, "#2a2420", seg=3)
        m.turned([(0, 0), (0.24, 0), (0.28, 0.1), (0.24, 0.5), (0.1, 0.62), (0, 0.62)], x, 5.0, 0.9, color="#d8ff90", seg=8, emit=0.9)
        m.light(x, 5.2, 1.2, "#c8ff90")
