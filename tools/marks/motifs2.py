"""The other 31 of the tracks' own small things (tools/marks/motifs.py)."""
from motifs import *


# --- the airfield ---

@model(V, "somebody who waves the aircraft in with two paddles, ear muffs on what are no ears", "lamp=1")
def own_marshal(m):
    m.round_floor(1.7, color="#4c4e54", h=0.1, seg=22)
    m.part("ring", 0, 0.12, 0, r=1.45, thick=0.05, seg=26, color="#e0b020")
    S = 2.1
    m.skeleton(0, 0.1, 0, S, arms=(False, False))
    m.coat(0, 0.1, 0, S, "#f07a20", "#e8ff40", 0.9)
    m.part("ring", 0, 0.1 + 1.74 * S, 0, pitch=90, r=0.36, thick=0.05, seg=16, color="#1c1c1e")
    for s in (-1, 1):
        m.part("sphere", s * 0.3, 0.1 + 1.64 * S, 0, r=0.2, rx=0.1, ry=0.2, rz=0.2, seg=10, color="#1c1c1e")
        n = "arm%d" % (s > 0)
        p = (s * 0.19 * S, 0.1 + 1.4 * S, 0)
        with m.group(n):
            m.limb(p, (s * 0.95, 3.0, -0.25), (s * 1.3, 3.75, -0.4), S)
            m.bar((s * 1.3, 3.75, -0.4), (s * 1.4, 4.1, -0.45), 0.05, "#1c1c1e")
            m.disc(0.46, 0.08, x=s * 1.52, y=4.5, z=-0.5, pitch=70, color="#ff4020", seg=18, emit=0.75)
            m.disc(0.24, 0.1, x=s * 1.52, y=4.5, z=-0.52, pitch=70, color="#fff0d0", seg=14, emit=0.75)
        m.move(n, at=p, axis="z", swing=24, period=1.6, phase=0.0 if s < 0 else 0.5)
    m.light(0, 4.4, -1.2, "#ff8060", r=0.03)


@model(V, "one bag only: a case bigger than the frame it has to fit, bones out of every side")
def own_carryon(m):
    C = "#8a4a2a"
    m.floor(3.8, 2.6, color="#5a5e66", h=0.1, corner=0.2)
    with m.at(0.15, 0.3, 0.1, roll=7):
        m.block(2.7, 3.2, 1.2, corner=0.2, edge=0.12, color=C, mat="paint")
        for q in (-0.75, 0.75):
            m.slab(0.26, 3.24, 1.26, x=q, y=1.6, color=tint(C, 0.6))
            m.slab(0.34, 0.26, 0.1, x=q, y=2.2, z=-0.66, color="#d8a840")
        m.tube([(-0.5, 3.2, 0), (-0.45, 3.6, 0), (0.45, 3.6, 0), (0.5, 3.2, 0)], 0.08, "#2a2018", seg=7)
        m.limb((-1.3, 2.4, -0.1), (-2.0, 2.9, -0.3), (-2.3, 2.1, -0.5), 2.4)   # an arm, a foot, a head
        m.limb((1.3, 0.8, 0), (1.9, 0.9, -0.3), (2.1, 0.2, -0.5), 2.6, foot=True)
        m.skull(0.0, 3.42, -0.1, 0.01)
        with m.group("lid"):
            m.skull(1.25, 3.35, -0.2, 2.4, roll=-28, jaw=0.05)
        m.move("lid", at=(1.1, 3.1, 0), axis="z", swing=8, period=2.3)
        m.slab(0.9, 0.6, 0.04, x=0.0, y=1.0, z=-0.64, roll=-9, color="#f0ece0")
        m.text("GP 13", 0.0, 1.0, -0.68, 0.24, "#a81a1a")
    for x in (-1.75, 1.85):   # the frame that measures it
        for z in (-0.9, 1.0):
            m.bar((x * 0.55, 0.1, z), (x * 0.55, 1.7, z), 0.07, "#2a6ac8")
    for z in (-0.9, 1.0):
        m.bar((-1.0, 1.7, z), (1.05, 1.7, z), 0.07, "#2a6ac8")
    for x in (-1.0, 1.05):
        m.bar((x, 1.7, -0.9), (x, 1.7, 1.0), 0.07, "#2a6ac8")


@model(V, "steps to an aircraft that left, somebody in a cap who still says goodbye", "lamp=1")
def own_steps(m):
    Y = "#e0b020"
    m.block(2.2, 0.5, 4.4, y=0.45, z=0.3, corner=0.15, color=Y, mat="paint")
    for x in (-0.95, 0.95):
        for z in (-1.2, 1.6):
            m.disc(0.42, 0.3, x=x, y=0.42, z=z, roll=90, color="#1c1c1e", seg=16)
    m.stairs(1.5, 9, 0.29, 0.36, y=0.7, z=-2.0, color="#c8ccd0")
    m.slab(1.7, 0.12, 1.5, y=3.4, z=1.9, color="#c8ccd0")
    for s in (-1, 1):
        m.railing([(s * 0.8, 0.9, -1.9), (s * 0.8, 3.45, 1.2), (s * 0.8, 3.45, 2.6)], 0.95, "#e8ecf0", every=1.1, r=0.04)
        m.bar((s * 0.7, 0.8, 2.2), (s * 0.7, 3.4, 2.2), 0.08, Y)
    m.skeleton(0, 3.46, 1.8, 1.5, arms=(None, False), look=(0, -8, 6))
    m.coat(0, 3.46, 1.8, 1.5, "#1c3a78", "#e0b040", 0.62)
    m.turned([(0.22, 0), (0.24, 0.12), (0.34, 0.16), (0.3, 0.3), (0, 0.34)], 0, 3.46 + 1.66 * 1.5, 1.8, color="#1c3a78", seg=14)
    with m.group("wave"):
        m.limb((0.28, 5.56, 1.8), (0.75, 5.35, 1.6), (0.8, 6.0, 1.5), 1.5)
        m.part("band", pts=[(0.8, 6.0, 1.5), (1.05, 6.2, 1.4), (1.35, 6.05, 1.35)], w=0.36, side="0,1,0", n=3, color="#ffffff")
    m.move("wave", at=(0.75, 5.35, 1.6), axis="z", swing=22, period=1.3)
    m.ball(0.12, 0.8, 0.95, -1.95, color="#ff5030", seg=8, emit=0.95)


@model(V, "a pole with loudspeakers that shake, the board for gate 13", "lamp=1")
def own_lastcall(m):
    m.turned([(0.7, 0), (0.7, 0.14), (0.2, 0.3), (0, 0.3)], color="#5a5e66", seg=18)
    m.bar((0, 0.2, 0), (0, 5.1, 0), 0.12, "#c8ccd0", seg=9)
    for k, (a, y) in enumerate(((-38, 4.7), (38, 4.7), (180, 5.0))):
        n = "horn%d" % k
        with m.group(n):
            with m.at(0, y, 0, rot=a, pitch=-10):
                m.turned([(0.12, 0.2), (0.16, 0.7), (0.34, 1.2), (0.78, 1.6), (0.7, 1.58), (0.28, 1.15), (0, 0.8)], pitch=-90, color="#e8ecf0", seg=20)
                m.turned([(0, 0), (0.24, 0), (0.24, 0.4), (0, 0.42)], z=0.02, pitch=-90, color="#8a8e92", seg=12)
        m.move(n, dir=(0, 1, 0), nod=0.05, period=0.18, phase=0.3 * k)
    with m.at(0, 2.15, -0.5, pitch=24):
        m.slab(3.0, 1.9, 0.18, color="#14161a")
        m.slab(3.1, 0.6, 0.2, y=0.68, color="#e0b020")
        m.text("GATE 13", 0, 0.68, -0.14, 0.42, "#14161a", bold=0.1)
        m.text("FINAL", -0.0, 0.06, -0.13, 0.42, "#ffc040", emit=0.95)
        with m.group("blink"):
            m.text("CALL", 0, -0.55, -0.13, 0.42, "#ff5030", emit=0.95)
        m.move("blink", show=[(0, 0.6)], period=1.0)
    m.light(0, 2.6, -1.6, "#ffb060", r=0.03)
    m.block(0.9, 0.6, 0.45, x=1.2, z=-0.7, rot=20, corner=0.1, color="#a83226", mat="paint")


own("air_startbahn", "CLEARED FOR TAKE-OFF", "own_marshal")
own("air_handgepaeck", "ONE BAG ONLY", "own_carryon")
own("air_vorfeld", "YOUR FLIGHT HAS LEFT", "own_steps")
own("air_letzteraufruf", "GATE 13 IS CLOSING", "own_lastcall")


# --- the town ---

@model(V, "traffic lights in a bunch, every one of them red, one bent to look at you", "lamp=1")
def own_redwave(m):
    m.block(1.5, 0.35, 1.5, corner=0.2, color="#6a6862")
    posts = (((0, 0.3, 0), (0, 2.0, 0), (0.0, 3.9, 0)), ((0.2, 0.3, 0.1), (0.9, 2.2, 0.2), (1.4, 3.0, 0.0)), ((-0.2, 0.3, 0.1), (-0.8, 1.8, 0.1), (-1.5, 2.2, -0.4)))
    for k, p in enumerate(posts):
        m.tube(list(p), 0.1, "#3a3e44", n=4, seg=8)
        n = "lamp%d" % k
        with m.group(n):
            with m.at(*p[-1], roll=(0, 24, -30)[k], pitch=12):
                m.block(0.85, 2.1, 0.6, y=-0.3, corner=0.12, color="#1c1c1e", mat="paint")
                for q in range(3):
                    y = 1.45 - q * 0.62
                    m.disc(0.27, 0.1, y=y, z=-0.32, pitch=90, color="#ff2a18", seg=16, emit=0.95)
                    m.part("loft", 0, y + 0.16, -0.46, pts=[(-0.3, 0.16), (0.3, 0.16), (0.26, -0.2), (-0.26, -0.2)], prof=[(0, 0), (0, 0.06)], color="#1c1c1e")
        m.move(n, at=p[-1], axis="z", swing=5, period=2.0 + 0.3 * k, phase=0.3 * k)
    m.light(0, 3.4, -1.6, "#ff4030", r=0.03)


@model(V, "a zebra crossing up to heaven: the sign, and the walker with wings who rises from it", "lamp=1")
def own_passing(m):
    m.floor(3.0, 3.0, z=-0.2, color="#34363c", h=0.08, corner=0.1)
    for k in range(4):
        m.slab(0.42, 0.02, 2.6, x=-1.05 + k * 0.7, y=0.1, z=-0.2, color="#a8a8a4")
    m.bar((-1.6, 0, 0.9), (-1.6, 3.9, 0.9), 0.08, "#c8ccd0")
    with m.at(-1.6, 3.6, 0.8, pitch=16):
        m.part("loft", 0, 0, 0, pitch=-90, pts=[(-0.95, -0.7), (0.95, -0.7), (0, 0.95)], prof=[(0, 0), (0, 0.1)], corner=0.1, color="#d82a20")
        m.part("loft", 0, 0, -0.08, pitch=-90, pts=[(-0.66, -0.55), (0.66, -0.55), (0, 0.58)], prof=[(0, 0), (0, 0.06)], corner=0.05, color="#f4f4ee")
        m.ball(0.1, 0, 0.16, -0.16, color="#1c1c1e", seg=7)
        for a, b in (((0, 0.05), (0, -0.25)), ((0, -0.25), (0.16, -0.5)), ((0, -0.25), (-0.16, -0.5)), ((0, -0.02), (0.18, -0.16)), ((0, -0.02), (-0.18, -0.16))):
            m.bar((a[0], a[1], -0.17), (b[0], b[1], -0.17), 0.035, "#1c1c1e", seg=4)
    with m.group("soul"):
        m.skeleton(0.4, 0.3, -0.2, 1.5, arms=(((-0.36, 1.1, -0.2), (-0.06, 1.22, -0.34)), ((0.36, 1.1, -0.2), (0.06, 1.22, -0.34))), legs=(((-0.1, 0.5, -0.1), (-0.12, 0.1, 0.2)), ((0.1, 0.5, 0.05), (0.12, 0.12, 0.3))), look=(0, 16, 0), color="#e8f0ff")
        for s in (-1, 1):
            m.part("loft", 0.4 + s * 0.2, 1.9, 0.12, pitch=-90, pts=[(0, 0.2), (s * 0.7, 0.9), (s * 1.3, 1.0), (s * 1.1, 0.3), (s * 0.8, -0.3), (s * 0.35, -0.5), (0, -0.3)], prof=[(0, 0), (0, 0.09)], corner=0.12, color="#ffffff", emit=0.2)
        m.part("ring", 0.4, 3.3, -0.2, r=0.36, thick=0.05, seg=20, color="#ffd850", emit=0.95)
    m.move("soul", dir=(0, 1, 0), slide=[(0, 0), (1.0, 0), (5.0, 2.6)], show=[(0, 4.9)])
    m.light(0.4, 2.8, -1.4, "#d8e8ff", r=0.03)


@model(V, "a street that ends: the sign, a bin with legs out of it, a rat on the lid", "lamp=1")
def own_deadend(m):
    m.light(0, 2.8, -1.8, "#b0ffc0", r=0.03)
    G = "#3a6a4a"
    m.block(2.6, 1.7, 1.5, x=0.4, y=0.25, z=0.3, corner=0.08, color=G, mat="paint")
    for k in range(4):
        m.slab(0.12, 1.5, 0.08, x=-0.5 + k * 0.6, y=1.1, z=-0.48, color=tint(G, 0.7))
    for x in (-0.7, 1.5):
        for z in (-0.2, 0.8):
            m.ball(0.15, x, 0.14, z, color="#1c1c1e", seg=7)
    with m.group("lid"):
        with m.at(0.4, 1.96, 1.05, pitch=36):
            m.block(2.7, 0.12, 1.6, z=-0.8, corner=0.05, color=tint(G, 1.15))
        m.part("shell", 0.9, 2.55, 0.5, rot=60, of="rat_body", sx=1.7, sy=1.7, sz=1.7)
    m.move("lid", at=(0.4, 1.96, 1.05), axis="x", swing=5, period=1.1)
    for s in (0, 1):   # who is in it
        n = "leg%d" % s
        x = 0.0 + 0.5 * s
        with m.group(n):
            m.limb((x, 1.8, -0.1), (x - 0.1, 2.5, -0.7), (x + 0.1, 3.1, -0.9), 2.2)
            m.part("sphere", x + 0.1, 3.2, -1.05, r=0.2, rx=0.17, ry=0.36, rz=0.15, seg=9, color="#a82a2a")
        m.move(n, at=(x, 1.8, -0.1), axis="x", swing=9, period=0.8, phase=0.5 * s)
    m.bar((-1.6, 0, 0.6), (-1.6, 3.4, 0.6), 0.08, "#c8ccd0")
    with m.at(-1.6, 3.0, 0.5, pitch=16, roll=6):
        m.slab(1.5, 1.5, 0.1, color="#1c4ab0")
        m.slab(0.26, 0.9, 0.05, y=-0.2, z=-0.08, color="#f4f4ee")
        m.slab(0.95, 0.3, 0.05, y=0.38, z=-0.08, color="#d82a20")
    m.part("bag", -0.9, 0.25, -0.9, w=0.8, h=0.7, d=0.7, full=0.8, seg=8, creases=0.6, color="#202024")
    m.part("bag", -0.2, 0.2, -1.2, rot=40, w=0.7, h=0.5, d=0.6, full=0.8, seg=8, creases=0.6, color="#28282e")


@model(V, "a table laid for one, a silver dish whose cover lifts, the waiter's glove is all there is of him", "lamp=1")
def own_wakedish(m):
    m.cyl(0.2, 1.3, color="#3a2a20", seg=9)
    m.turned([(0.8, 0), (0.8, 0.1), (0.2, 0.25), (0, 0.25)], color="#3a2a20", seg=14)
    m.turned([(1.75, 0.0), (1.8, 0.7), (1.7, 0.78), (0, 0.8)], 0, 0.72, 0, color="#8a1c28", seg=28)
    m.turned([(0, 0), (1.05, 0), (1.25, 0.1), (1.0, 0.06), (0, 0.06)], 0, 1.54, -0.1, color="#d8dce0", seg=26, mat="metal")
    m.part("leaves", 0, 1.66, -0.1, rx=0.8, ry=0.12, rz=0.75, size=0.2, n=50, color="#5aa040", col2="#2f6a2a")
    m.skull(0, 1.95, -0.1, 2.7, eyes="#ff5030", jaw=0.05)
    m.ball(0.17, 0, 1.78, -0.62, color="#d82a20", seg=9, mat="paint")
    for q in range(5):
        a = q * 1.256 + 0.5
        m.ball(0.12, math.cos(a) * 0.72, 1.76, -0.1 + math.sin(a) * 0.68, color="#e8b030", seg=8)
    with m.group("cover"):
        m.turned([(1.0, 0), (1.0, 0.06), (0.95, 0.5), (0.7, 0.95), (0.3, 1.2), (0.1, 1.24), (0.14, 1.4), (0, 1.46)], 0, 1.62, -0.1, color="#d8dce0", seg=26, mat="metal")
        m.limb((0.0, 3.2, -0.1), (0.5, 3.9, 0.2), (1.3, 3.8, 0.4), 2.2, color="#f8f8f4")
        m.part("sphere", 0, 3.16, -0.1, r=0.2, rx=0.26, ry=0.18, rz=0.22, seg=10, color="#f8f8f4")
        m.cyl(0.24, 0.34, 1.25, 3.62, 0.4, color="#1c1c20", seg=12, roll=80)
    m.move("cover", dir=(0, 1, 0), slide=[(0, 0), (1.2, 0), (1.9, 1.3), (4.2, 1.3), (4.7, 0), (6, 0)])
    m.vent("steam", 0, 2.0, -0.1, r=0.5, rate=6, when=(1.4, 3.6, 6))
    for s in (-1, 1):
        m.bar((s * 1.4, 1.56, -0.6), (s * 1.4, 1.56, 0.3), 0.045, "#d8dce0", seg=5)
    m.cyl(0.07, 0.6, -1.2, 1.52, 0.7, color="#f4ecd8", seg=8)
    m.part("cone", -1.2, 2.27, 0.7, pitch=90, r=0.07, len=0.28, seg=6, color="#ffb040", emit=0.95)
    m.light(-1.0, 2.5, -0.2, WARM, r=0.03)


own("dwn_welle", "RED MEANS GO", "own_redwave")
own("dwn_ueber", "LOOK BOTH WAYS", "own_passing")
own("dwn_gasse", "NO WAY OUT", "own_deadend")
own("dwn_schmaus", "TODAY: ROADKILL", "own_wakedish")


# --- the estate ---

@model(V, "a lectern with the will on it: it goes down to the ground and on, a quill that writes", "lamp=1")
def own_will(m):
    W = "#5a2f1a"
    m.block(1.6, 0.25, 1.3, corner=0.1, color=W)
    m.turned([(0.4, 0), (0.24, 0.2), (0.2, 1.2), (0.34, 1.5), (0.4, 1.7), (0, 1.7)], 0, 0.2, 0.2, color=W, seg=14)
    with m.at(0, 2.2, 0.1, pitch=-34):
        m.block(2.1, 0.14, 1.6, corner=0.06, color=W)
    P = "#f0e6c8"
    m.part("band", pts=[(0, 2.95, 0.85), (0, 2.5, 0.1), (0, 2.0, -0.62), (0, 1.2, -0.8), (0, 0.4, -1.0), (0, 0.1, -1.6), (0, 0.12, -2.4)], w=1.5, side="1,0,0", n=4, color=P)
    m.bar((-0.8, 3.0, 0.88), (0.8, 3.0, 0.88), 0.13, P, seg=10)
    m.bar((-0.8, 0.2, -2.5), (0.8, 0.2, -2.5), 0.17, P, seg=10)
    for k in range(11):   # the lines of it
        t = k / 11
        y, z = (2.72 - t * 1.5, 0.5 - t * 1.9) if k < 5 else (1.85 - (k - 5) * 0.27, -0.72 - 0.05 * (k - 5))
        m.slab(1.1 - 0.12 * (k % 3), 0.06, 0.04, x=-0.06 * (k % 3), y=y + 0.05, z=z - 0.06, pitch=-36 if k < 5 else -80 + 80, color="#3a2a20")
    m.disc(0.2, 0.05, x=0.45, y=0.35, z=-1.12, pitch=50, color="#b01a1c", seg=12)
    with m.group("quill"):
        m.bar((0.2, 2.6, -0.1), (0.62, 3.5, 0.1), 0.03, "#f8f8f8", seg=4)
        m.part("loft", 0.56, 3.3, 0.06, pitch=-90, roll=-25, pts=[(0, -0.5), (0.22, -0.1), (0.24, 0.6), (0, 1.0), (-0.16, 0.5), (-0.14, -0.1)], prof=[(0, 0), (0, 0.04)], color="#f4f4ff")
    m.move("quill", dir=(1, 0, 0), nod=0.3, period=0.7)
    m.cyl(0.13, 0.24, -0.7, 2.6, 0.5, color="#1c1c30", seg=10)
    for s in (-1, 1):
        m.cyl(0.1, 1.0 + 0.3 * (s > 0), s * 1.35, 0, 0.3, color="#f4ecd8", seg=9)
        m.part("cone", s * 1.35, 1.2 + 0.3 * (s > 0), 0.3, pitch=90, r=0.09, len=0.34, seg=6, color="#ffb040", emit=0.95)
    m.light(1.2, 1.9, -0.5, WARM, r=0.03)


@model(V, "a coin telescope for the view: it looks at you, and turns away", "lamp=1")
def own_lookout(m):
    m.light(0, 3.0, -2.2, "#c8e0ff", r=0.03)
    m.round_floor(1.7, color="#8a8a84", h=0.2, seg=20)
    m.turned([(0.5, 0), (0.42, 0.1), (0.2, 0.4), (0.18, 1.8), (0.3, 2.0), (0, 2.05)], 0, 0.2, 0, color="#5a7a8a", seg=16, mat="metal")
    with m.group("glasses"):
        C = "#8ab0c0"
        m.part("loft", 0, 2.25, 0, pts=[(-0.85, 0.7), (0.85, 0.7), (0.95, -0.3), (0.55, -0.9), (-0.55, -0.9), (-0.95, -0.3)], prof=[(-0.12, 0), (0, 0.14), (0, 0.95), (-0.16, 1.15)], corner=0.25, color=C, mat="metal")
        for s in (-1, 1):
            m.turned([(0.36, 0), (0.42, 0.06), (0.44, 0.7), (0.36, 0.7), (0.3, 0.5), (0, 0.5)], s * 0.46, 2.8, -0.6, pitch=-90, color=tint(C, 0.8), seg=18, mat="metal")
            m.disc(0.32, 0.05, x=s * 0.46, y=2.8, z=-1.2, pitch=90, color="#f8f4e8", seg=16)
            m.disc(0.15, 0.06, x=s * 0.46, y=2.76, z=-1.23, pitch=90, color="#101014", seg=12)
        m.slab(0.4, 0.5, 0.06, x=0, y=3.42, z=0.2, color="#d8a840")
        m.bar((-0.9, 2.7, 0.3), (-1.35, 2.7, 0.5), 0.06, "#2a2a2c")
        m.bar((0.9, 2.7, 0.3), (1.35, 2.7, 0.5), 0.06, "#2a2a2c")
    m.move("glasses", at=(0, 2.2, 0), axis="y", turn=[(0, 0), (1.6, 0), (2.4, 62), (4.0, 62), (5.0, -58), (6.6, -58), (7.4, 0), (8, 0)])
    m.disc(0.42, 0.07, x=1.15, y=0.62, z=-0.9, pitch=64, rot=-20, color="#d8a840", seg=18, mat="metal")
    m.text("1", 1.13, 0.62, -0.97, 0.36, "#5a3a10")
    tomb(m, -1.25, 0.15, 0.9, 1.1, 1.6, words="VIEW", size=0.22, roll=5)


@model(V, "a family portrait and scissors as long as a man, which open and shut", "lamp=1")
def own_cutout(m):
    m.light(0, 3.2, -1.6, WARM, r=0.03)
    m.bar((-1.0, 0, 0.9), (-0.7, 4.0, 0.7), 0.08, "#8a5a30")
    m.bar((1.0, 0, 0.9), (0.7, 4.0, 0.7), 0.08, "#8a5a30")
    m.bar((0, 0, 1.8), (0, 3.6, 0.8), 0.08, "#8a5a30")
    with m.at(0, 2.5, 0.5, pitch=12):
        m.block(2.9, 3.0, 0.18, y=-1.5, corner=0.06, color="#c8a040", mat="metal")
        m.slab(2.4, 2.5, 0.06, z=-0.12, color="#3a4a42")
        for x, c in ((-0.65, "#5a2a4a"), (0.0, "#2a3a5a")):   # those who inherit
            m.part("loft", x, -0.72, -0.17, pitch=-90, pts=[(-0.36, -0.45), (0.36, -0.45), (0.28, 0.3), (-0.28, 0.3)], prof=[(0, 0), (0, 0.05)], corner=0.12, color=c)
            m.disc(0.24, 0.05, x=x, y=-0.12, z=-0.19, pitch=90, color="#e8c8a8", seg=14)
        m.part("loft", 0.72, -0.5, -0.17, pitch=-90, pts=[(-0.4, -0.66), (0.44, -0.66), (0.44, 0.9), (0.1, 1.0), (-0.3, 0.8), (-0.4, 0.2)], prof=[(0, 0), (0, 0.02)], color="#101010")   # and one who does not
    with m.at(0.4, 0.05, -1.5, rot=30):
        m.slab(0.8, 0.04, 1.4, color="#3a4a42")
        m.disc(0.22, 0.05, y=0.05, z=0.25, color="#e8c8a8", seg=12)
        m.slab(0.5, 0.05, 0.6, y=0.05, z=-0.3, color="#7a2a2a")
    for s in (-1, 1):
        n = "blade%d" % (s > 0)
        with m.group(n):
            with m.at(1.75, 2.2, -0.5, roll=48 + s * 11):
                m.part("loft", 0, 0.02 * s, 0, pitch=-90, pts=[(-0.16, -0.2), (0.16, -0.2), (0.1 if s > 0 else 0.02, 2.2), (-0.02 if s > 0 else -0.1, 2.2)], prof=[(0, 0.05 * s), (0, 0.05 * s + 0.05)], color="#e0e4e8", mat="metal")
                m.bar((0, -0.2, 0), (s * 0.3, -1.0, 0), 0.1, "#c82a2a", seg=7)
                m.part("ring", s * 0.42, -1.4, 0, pitch=90, r=0.42, thick=0.12, seg=18, color="#c82a2a")
        m.move(n, at=(1.75, 2.2, -0.5), axis="z", turn=[(0, s * 6), (0.5, s * -8), (1.0, s * 6)])
    m.disc(0.16, 0.24, x=1.75, y=2.2, z=-0.52, pitch=90, color="#8a8e92", seg=10)


own("est_finale", "READ THE SMALL PRINT", "own_will")
own("est_vault", "MIND THE DROP", "own_lookout")
own("est_disinherit", "YOU GET NOTHING", "own_cutout")


# --- the fairground ---

@model(V, "the measure at the gate: a reaper of wood with his arm out, a guest who is just tall enough", "lamp=1")
def own_measure(m):
    m.block(3.2, 0.25, 1.8, corner=0.15, color="#6a2a86")
    m.part("shell", -0.75, 0.25, 0.2, of="fig_reaper", sx=1.35, sy=1.35, sz=1.35, keep=0.6, color="#2c2440")
    with m.at(0.95, 0.25, 0.45):
        m.slab(0.5, 3.9, 0.12, y=1.95, color="#f8e8b0")
        for k in range(12):
            m.slab(0.4 if k % 3 == 0 else 0.24, 0.05, 0.04, x=0.05 if k % 3 == 0 else 0.12, y=0.3 + k * 0.3, z=-0.08, color="#a82020")
        m.slab(1.5, 0.14, 0.16, x=0, y=3.05, z=-0.35, color="#d82a20")
    m.skeleton(0.95, 0.25, -0.35, 1.52, look=(0, 6, 0))
    with m.at(0, 4.7, 0.3, pitch=20):
        m.slab(3.5, 1.1, 0.14, color="#a81a2a")
        m.text("THIS DEAD", 0, 0.0, -0.11, 0.44, "#ffe070", emit=0.7, bold=0.1)
        m.bulbs([(-1.7, 0.62, -0.05), (1.7, 0.62, -0.05)], 0.34, "#ffe090", 0.07)
        m.bulbs([(-1.7, -0.62, -0.05), (1.7, -0.62, -0.05)], 0.34, "#ffe090", 0.07)
    m.bar((-1.4, 0.25, 0.6), (-1.4, 4.6, 0.4), 0.07, "#c8a040")
    m.bar((1.45, 0.25, 0.6), (1.45, 4.6, 0.4), 0.07, "#c8a040")
    m.light(0, 3.8, -1.4, "#ffd080", r=0.03)


@model(V, "a box, a spring, a clown: he comes out, he goes in", "lamp=1")
def own_jackbox(m):
    for f, c in ((0, "#e02a3a"), (90, "#2a6ae0"), (180, "#e02a3a"), (270, "#2a6ae0")):
        with m.at(0, 0, 0, rot=f):
            m.slab(2.3, 2.1, 0.12, y=1.1, z=-1.1, color=c)
            m.part("ring", 0, 1.1, -1.18, pitch=90, r=0.55, thick=0.1, seg=5, color="#ffe060")
    for x in (-1.15, 1.15):
        for z in (-1.15, 1.15):
            m.bar((x, 0, z), (x, 2.25, z), 0.1, "#ffe060", seg=6)
    m.slab(2.1, 0.1, 2.1, y=0.3, color="#1c1c1e")
    with m.at(0, 2.2, 1.15, pitch=64):
        m.slab(2.4, 0.12, 2.4, z=-1.2, color="#ffe060")
    with m.group("clown"):
        m.part("shell", 0, 2.9, 0, of="head_clown", sx=0.55, sy=0.55, sz=0.55, keep=0.6)
        m.turned([(0.9, 0), (0.95, 0.1), (0.5, 0.3), (0.3, 0.4)], 0, 2.7, 0, color="#f8f4e8", seg=12)
        pts = [(math.cos(k * 0.8) * 0.5, 2.8 - k * 0.09, math.sin(k * 0.8) * 0.5) for k in range(34)]
        m.tube(pts, 0.07, "#c8ccd0", seg=5)
        for s in (-1, 1):
            m.tube([(s * 0.6, 2.75, 0), (s * 1.4, 2.6, -0.3), (s * 1.8, 3.1, -0.5)], 0.16, "#2a6ae0", n=3, seg=7)
            m.ball(0.26, s * 1.85, 3.25, -0.52, color="#f8f4e8", seg=9)
    m.move("clown", dir=(0, 1, 0), slide=[(0, -2.4), (1.8, -2.4), (2.0, 0.5), (2.2, -0.2), (2.4, 0.25), (2.6, 0), (4.2, 0), (4.8, -2.4), (5.4, -2.4)], show=[(1.8, 4.8)])
    m.tube([(1.2, 1.1, 0), (1.6, 1.1, 0), (1.6, 0.6, 0), (1.9, 0.6, 0)], 0.07, "#c8a040", seg=6)
    m.light(0, 3.0, -1.8, "#ffd0a0", r=0.03)


@model(V, "a sheet with nobody in it: it hovers, it bows, it has a chain and a ticket", "lamp=1")
def own_spook(m):
    m.round_floor(1.4, color="#3a2a4a", h=0.14, seg=20)
    m.bulbs([(math.cos(k * 0.785) * 1.4, 0.2, math.sin(k * 0.785) * 1.4) for k in range(9)], 0.5, "#b080ff", 0.08)
    with m.group("ghost"):
        G = "#c8f0e8"
        fold = [(math.cos(k * math.pi / 14) * (1.25 if k % 2 else 0.98), math.sin(k * math.pi / 14) * (1.05 if k % 2 else 0.8)) for k in range(28)]
        m.part("loft", 0, 0.6, 0.1, pts=fold, prof=[(0.06, 0), (0, 0.15), (-0.22, 1.1), (-0.32, 1.7), (-0.42, 2.2), (-0.58, 2.5), (-0.8, 2.66)], crease=80, color=G, emit=0.25)
        m.ball(0.62, 0, 2.72, 0.0, color=G, seg=18, emit=0.25)
        for s in (-1, 1):
            m.part("sphere", s * 0.24, 2.85, -0.55, r=0.14, rx=0.13, ry=0.2, rz=0.08, seg=10, color="#141020")
            m.tube([(s * 0.6, 2.1, -0.1), (s * 1.2, 2.3, -0.5), (s * 1.5, 2.8, -0.9)], 0.24, G, n=3, seg=9, r2=0.16, emit=0.25)
            m.part("cone", s * 1.52, 2.45, -0.85, pitch=-90, r=0.2, len=0.6, seg=6, color=G, emit=0.25)
        m.part("sphere", 0, 2.45, -0.62, r=0.2, rx=0.17, ry=0.26, rz=0.08, seg=10, color="#141020")
        for k in range(7):
            m.part("ring", 1.5 + 0.02 * k, 2.5 - 0.2 * k, -0.95, pitch=90 if k % 2 else 0, rot=90 * (k % 2), r=0.13, thick=0.035, seg=10, color="#8a8e92")
    m.move("ghost", dir=(0, 1, 0), nod=0.32, period=3.0)
    m.light(0, 2.0, -1.8, "#a0ffe0", r=0.03)


@model(V, "one carousel horse of its own, up and down on a barley-sugar pole", "lamp=1")
def own_horse(m):
    m.turned([(1.6, 0), (1.6, 0.3), (1.45, 0.4), (0, 0.42)], color="#a81a3a", seg=26)
    m.bulbs([(math.cos(k * 0.524) * 1.62, 0.2, math.sin(k * 0.524) * 1.62) for k in range(13)], 0.5, "#ffe090", 0.08)
    m.bar((0, 0.4, 0), (0, 5.0, 0), 0.09, "#e8c040", seg=8, mat="metal")
    m.tube([(math.cos(k * 0.9) * 0.1, 0.4 + k * 0.13, math.sin(k * 0.9) * 0.1) for k in range(35)], 0.04, "#fff4d0", seg=4)
    m.part("canvas", 0, 4.7, 0, r=0.62, r2=0.05, h=0.5, gores=8, sag=0.05, hem=0.16, color="#d82a3a", col2="#f8ecd0")
    m.ball(0.18, 0, 5.3, 0, color="#e8c040", seg=10)
    with m.group("horse"):
        m.part("shell", 0, 1.1, 0, rot=70, of="horse_carousel", sx=1.25, sy=1.25, sz=1.25)
        with m.at(0, 1.25, 0, rot=70):
            m.skeleton(0, 0.85, 0.05, 1.15, hip=(0, 0.16, 0), neck=(0, 0.68, 0.02), arms=(((-0.36, 0.42, -0.2), (-0.1, 0.36, -0.44)), ((0.42, 0.9, 0), (0.3, 1.2, 0))), legs=(((-0.36, 0.02, -0.2), (-0.38, -0.4, -0.05)), ((0.36, 0.02, -0.2), (0.38, -0.4, -0.05))))
            m.tophat(0, 0.85 + 1.08 * 1.15, 0.06, 1.2, "#6a2a86", "#ffe060")
    m.move("horse", dir=(0, 1, 0), nod=0.4, period=2.6)
    m.light(0, 3.8, -1.6, "#ffd890", r=0.03)


own("fair_lastride", "HOLD ON TO NOTHING", "own_measure")
own("fair_laughdeath", "DIE LAUGHING", "own_jackbox")
own("fair_ghosttrain", "NO REFUNDS, NO RETURN", "own_spook")
own("fair_freeride", "FREE RIDE, ONE WAY", "own_horse")


# --- the lake ---

def snowman(m, x, z, s=1.0, melt=0.0, hat=True, y=0.0):
    """Three balls, coal, a carrot; melt: 0..1, how far he has gone."""
    W, k = "#f4f8fc", 1 - 0.45 * melt
    for r_, yy in ((0.95, 0.75 * k), (0.7, 1.95 * k), (0.48, 2.95 * k)):
        m.part("sphere", x, y + yy * s, z, r=r_ * s, rx=r_ * s * (1 + 0.25 * melt), ry=r_ * s * (1 - 0.2 * melt), rz=r_ * s * (1 + 0.2 * melt), seg=18, color=W)
    for q in range(3):
        m.ball(0.08 * s, x, y + (1.65 + q * 0.27) * k * s, z - (0.68 + 0.16 * melt) * s, color="#1c1c1e", seg=6)
    for q in (-1, 1):
        m.ball(0.07 * s, x + q * 0.17 * s, y + 3.08 * k * s, z - (0.43 + 0.13 * melt) * s, color="#1c1c1e", seg=6)
    m.part("cone", x, y + 2.93 * k * s, z - (0.72 + 0.1 * melt) * s, pitch=-8, r=0.1 * s, len=0.6 * s, seg=8, color="#f08020")
    if hat:
        m.tophat(x, y + 3.34 * k * s, z + 0.02, 2.0 * s)


@model(V, "a snowman who fishes, a fish frozen in its block beside him")
def own_snowangler(m):
    m.mound(1.9, 0.25, 0, 0.3, "#e8f2f8", seed=3)
    snowman(m, 0.5, 0.7)
    m.disc(0.75, 0.05, x=-1.1, y=0.27, z=-0.9, color="#12384c", seg=18, mat="paint")
    m.part("ring", -1.1, 0.28, -0.9, r=0.78, thick=0.12, seg=20, color="#d8ecf6")
    m.tube([(-0.1, 2.0, 0.3), (-0.7, 2.1, -0.2)], 0.06, "#5a4028", seg=5)
    with m.group("rod"):
        m.tube([(-0.55, 1.9, -0.1), (-0.8, 3.0, -0.6), (-1.1, 3.5, -0.9)], 0.05, "#8a6a3a", n=3, seg=5, r2=0.02)
        m.bar((-1.1, 3.5, -0.9), (-1.1, 0.4, -0.9), 0.014, "#c8d8e0", seg=3)
    m.move("rod", at=(-0.55, 1.9, -0.1), axis="x", turn=[(0, 0), (2.4, 0), (2.6, 7), (2.8, -2), (3.0, 8), (3.4, 0), (5, 0)])
    with m.at(1.5, 0.2, -1.0, rot=-24):   # the catch
        m.block(1.7, 1.1, 0.7, corner=0.06, color="#a8dcf0", mat="paint")
        m.part("loft", -0.1, 0.55, -0.36, pitch=-90, pts=[(-0.6, 0), (-0.2, 0.26), (0.3, 0.1), (0.6, 0.28), (0.6, -0.28), (0.3, -0.1), (-0.2, -0.26)], prof=[(0, 0), (0, 0.04)], corner=0.05, color="#4a7a9a")
        m.ball(0.05, -0.4, 0.62, -0.41, color="#101010", seg=5)
    m.part("band", pts=[(0.5 + math.cos(a * 0.7) * 0.6, 2.5 + 0.03 * a, 0.7 + math.sin(a * 0.7) * 0.6) for a in range(10)] + [(-0.1, 2.0, 0.0)], w=0.24, side="0,1,0", n=2, color="#d82a2a")


@model(V, "a penguin who dances on a mirror")
def own_pirouette(m):
    m.cyl(2.0, 0.18, color="#d8ecf6", seg=34)
    m.disc(1.85, 0.05, y=0.2, color="#8ad0ec", seg=34, mat="paint")
    for r_, a in ((1.2, 0.2), (0.8, 2.2), (1.5, 4.0)):   # the lines he cut
        m.tube([(math.cos(a + q * 0.3) * r_, 0.24, math.sin(a + q * 0.3) * r_) for q in range(8)], 0.025, "#f4fcff", seg=3)
    with m.group("spin"):
        with m.at(0, 0.3, 0, roll=10):
            m.part("shell", 0, 0.2, 0, of="penguin_body", sx=2.9, sy=2.9, sz=2.9)
            m.part("loft", 0, 0.75, 0, pts=[(math.cos(k * math.pi / 12) * (1.5 if k % 2 else 1.2), math.sin(k * math.pi / 12) * (1.5 if k % 2 else 1.2)) for k in range(24)], prof=[(0, 0), (0, 0.05), (-0.7, 0.34)], crease=80, color="#f08ab0")   # a tutu
            m.part("loft", 0.1, 0.0, -0.1, pts=[(-0.05, 0.4), (-0.05, -0.5), (0.05, -0.5), (0.05, 0.4)], prof=[(0, 0), (0, 0.16)], color="#d8dce0")
            m.limb((-0.4, 0.7, 0.1), (-1.0, 0.9, 0.5), (-1.5, 1.3, 0.9), 1.6, color="#f0a030", foot=True)
        m.part("ring", 0, 3.1, 0, r=0.24, thick=0.06, seg=12, color="#ffd850")
    m.move("spin", at=(0, 0, 0), axis="y", speed=150)
    with m.at(1.7, 0, 1.2, rot=-20):   # the jury
        m.bar((0, 0, 0), (0, 1.9, 0), 0.05, "#8a5a30")
        m.slab(0.9, 0.9, 0.08, y=2.2, color="#f4f4ee")
        m.text("-3", 0, 2.2, -0.08, 0.46, "#1c1c1e", bold=0.1)


@model(V, "a swan to pedal, frozen fast, two in it who still do")
def own_swan(m):
    W = "#e8708c"
    m.part("loft", 0, 0.0, 0.2, pts=[(math.cos(k * 0.5236) * 2.0, math.sin(k * 0.5236) * 2.6) for k in range(12)], prof=[(0, 0), (-0.2, 0.22)], color="#c8e6f4")
    with m.at(0, 0.1, 0.2, roll=7, pitch=-4):
        m.part("loft", 0, 0, 0, pts=[(0, -1.8), (0.75, -1.2), (1.05, 0), (0.95, 1.2), (0.4, 1.9), (-0.4, 1.9), (-0.95, 1.2), (-1.05, 0), (-0.75, -1.2)], prof=[(-0.35, 0), (-0.05, 0.3), (0, 0.8), (-0.12, 0.9)], corner=0.3, color=W, mat="paint")
        m.tube([(0, 0.7, -1.4), (0, 1.5, -2.0), (0, 2.6, -1.7), (0, 3.2, -1.9), (0, 3.2, -2.3)], 0.3, W, n=5, seg=12, r2=0.22)
        m.ball(0.34, 0, 3.24, -2.2, color=W, seg=14)
        m.part("cone", 0, 3.14, -2.75, r=0.16, len=0.6, seg=8, color="#f08a20")
        m.part("dome", 0, 3.4, -2.3, r=0.2, rx=0.26, ry=0.18, rz=0.2, color="#1c1c1e")
        for s in (-1, 1):
            m.ball(0.06, s * 0.26, 3.34, -2.44, color="#101010", seg=6)
            m.part("loft", s * 1.0, 0.75, 0.2, roll=s * 18, pts=[(0, -1.1), (s * 0.3, -0.5), (s * 0.34, 0.8), (0, 1.8), (s * -0.15, 0.4)], prof=[(0, 0), (0.03, 0.4), (-0.06, 0.75)], corner=0.12, color=tint(W, 0.94))
            n = "ped%d" % (s > 0)
            m.skeleton(s * 0.42, 0.65, 0.5, 1.15, hip=(0, 0.2, 0.1), neck=(0, 0.72, 0.14), arms=(((-0.3, 0.5, -0.1), (-0.12, 0.46, -0.4)), ((0.3, 0.5, -0.1), (0.12, 0.46, -0.4))), legs=(False, False), look=(s * -20, 0, 0))
            with m.group(n):
                m.limb((s * 0.42 - 0.08, 0.9, 0.55), (s * 0.42 - 0.08, 1.25, 0.1), (s * 0.42 - 0.08, 0.8, -0.2), 1.15, foot=True)
                m.limb((s * 0.42 + 0.1, 0.9, 0.55), (s * 0.42 + 0.1, 1.1, 0.05), (s * 0.42 + 0.1, 0.66, -0.3), 1.15, foot=True)
            m.move(n, at=(s * 0.42, 0.9, 0.55), axis="x", swing=11, period=0.7, phase=0.5 * (s > 0))
    for k in range(7):   # icicles
        m.part("cone", -1.2 + k * 0.4, 0.62, -1.05 - 0.3 * math.cos((k - 3) * 0.5), pitch=-90, r=0.07, len=0.5, seg=5, color="#d8f2ff")


@model(V, "a snowman who dries his hair and wonders where he went", "lamp=1")
def own_melting(m):
    m.part("sphere", 0, 0.05, 0, r=1, rx=2.2, ry=0.08, rz=1.6, seg=22, color="#4a9ac8", mat="paint")
    m.part("sphere", 0.1, 0.16, 0.1, r=1, rx=1.6, ry=0.28, rz=1.2, seg=18, color="#f4f8fc")
    snowman(m, 0.2, 0.2, 1.0, melt=0.7, hat=False, y=0.1)
    m.tophat(1.7, 0.1, -0.9, 2.0)
    m.limb((-0.6, 1.5, 0.1), (-1.3, 1.8, -0.1), (-1.25, 2.6, -0.2), 1.4, color="#5a4028")
    with m.group("dryer"):
        m.turned([(0.3, 0), (0.36, 0.1), (0.34, 0.7), (0.2, 1.0), (0.24, 1.1), (0, 0.9)], -1.6, 2.75, -0.25, roll=-90, color="#e84a8a", seg=16, mat="paint")
        m.bar((-1.3, 2.7, -0.25), (-1.2, 2.1, -0.2), 0.12, "#e84a8a", seg=8)
        m.disc(0.17, 0.05, x=-0.62, y=2.75, z=-0.25, roll=90, color="#ff6a20", seg=12, emit=0.95)
    m.move("dryer", at=(-1.25, 2.5, -0.2), axis="z", swing=9, period=1.4)
    m.vent("steam", -0.3, 2.6, -0.2, dir=(1.4, 0.3, 0), r=0.4, rate=7)
    m.tube([(-1.2, 2.1, -0.2), (-1.7, 1.0, 0.3), (-2.1, 0.1, 0.8)], 0.04, "#1c1c1e", n=3, seg=4)
    for k in range(3):
        n = "drop%d" % k
        with m.group(n):
            m.part("sphere", -0.4 + 0.5 * k, 1.5, -0.7, r=0.1, rx=0.08, ry=0.14, rz=0.08, seg=8, color="#60b8e0", emit=0.3)
        m.move(n, dir=(0, 1, 0), slide=[(0, 0), (0.8, -1.3), (1.2, -1.3)], show=[(0, 0.8)], phase=0.33 * k)
    m.light(-0.4, 2.6, -1.4, "#ffb080", r=0.03)


own("lak_eisangeln", "SOMETHING IS BITING", "own_snowangler")
own("lak_spiegelglatt", "SCORE: 0.3", "own_pirouette")
own("lak_seerunde", "KEEP PEDALLING", "own_swan")
own("lak_tauwetter", "THIN ICE", "own_melting")


# --- the underground ---

@model(V, "a buffer stop with a wreath and a red lamp: here it ends", "lamp=1")
def own_buffers(m):
    for k in range(5):
        m.slab(2.6, 0.16, 0.34, y=0.08, z=-1.9 + k * 0.75, color="#4a3a2c")
    for s in (-1, 1):
        m.slab(0.12, 0.2, 3.8, x=s * 0.75, y=0.26, z=-0.3, color="#a89a8a", mat="metal")
        m.bar((s * 0.95, 0.2, 1.4), (s * 0.95, 1.9, 0.5), 0.13, "#c82a20", seg=7)
        m.bar((s * 0.95, 0.2, 0.2), (s * 0.95, 1.9, 0.5), 0.13, "#c82a20", seg=7)
        m.turned([(0.14, 0), (0.14, 0.5), (0.36, 0.55), (0.36, 0.7), (0, 0.74)], s * 0.75, 1.6, 0.25, pitch=-90, color="#5a5e62", seg=14, mat="metal")
    m.slab(2.9, 0.75, 0.3, y=1.65, z=0.42, color="#c82a20")
    for q in range(4):
        m.slab(0.34, 0.76, 0.04, x=-1.05 + q * 0.7, y=1.65, z=0.25, color="#f4f0e4")
    tomb(m, 0, 1.6, 0.9, 1.7, 2.1, words="THE END", size=0.26)
    m.part("ring", 0, 1.65, 0.0, pitch=90, r=0.52, thick=0.16, seg=16, color="#2f5a2c")
    for k in range(7):
        a = k * 0.9
        m.ball(0.12, math.cos(a) * 0.52, 1.65 + math.sin(a) * 0.52, -0.12, color=("#e84a5a", "#f4f0e4")[k % 2], seg=7)
    with m.group("lamp"):
        m.turned([(0, 0), (0.26, 0), (0.3, 0.1), (0.24, 0.5), (0, 0.56)], 0, 3.75, 0.9, color="#ff2a18", seg=14, emit=0.95)
    m.move("lamp", show=[(0, 1.0)], period=1.5)
    m.light(0, 3.9, 0.2, "#ff4030", r=0.03)


@model(V, "a post of signs that all say the same, somebody with a case who has been reading them", "lamp=1")
def own_change(m):
    m.turned([(0.6, 0), (0.6, 0.12), (0.18, 0.26), (0, 0.26)], -0.6, 0, 0.3, color="#5a5e66", seg=16)
    m.bar((-0.6, 0.2, 0.3), (-0.6, 4.7, 0.3), 0.1, "#c8ccd0", seg=8)
    for k, (c, d) in enumerate((("#d82a2a", -1), ("#2a8a4a", 1), ("#2a5ac8", -1), ("#e0a020", 1))):
        n = "sign%d" % k
        y = 4.3 - k * 0.62
        with m.group(n):
            with m.at(-0.6, y, 0.2):
                m.part("loft", 0.35 * d, 0, 0, pitch=-90, pts=[(-1.25, -0.25), (1.25, -0.25), (1.25 + 0.3 * (d > 0), 0) if d > 0 else (1.25, 0), (1.25, 0.25), (-1.25, 0.25), (-1.55, 0) if d < 0 else (-1.25, 0)], prof=[(0, 0), (0, 0.1)], color=c)
                m.disc(0.18, 0.04, x=0.35 * d + 0.95, z=-0.12, pitch=90, color="#f4f4ee", seg=12)
                m.text("LINE 13", 0.35 * d - 0.2, 0, -0.13, 0.28, "#f4f4ee", emit=0.5)
        m.move(n, at=(-0.6, y, 0.3), axis="y", turn=[(0, 0), (2.0 + 0.4 * k, 0), (2.6 + 0.4 * k, 180), (2.7 + 0.4 * k, 180), (3.3 + 0.4 * k, 360), (6, 360)])
    m.skeleton(1.0, 0, -0.5, 1.7, rot=150, arms=(None, False), look=(10, 24, 0))
    with m.at(1.0, 0, -0.5, rot=150):
        with m.group("scratch"):
            m.limb((0.32, 2.38, 0), (0.75, 2.5, 0.1), (0.3, 3.0, 0.1), 1.7)
        m.move("scratch", at=(0.75, 2.5, 0.1), axis="z", swing=8, period=0.7)
    m.block(1.0, 0.8, 0.45, x=1.75, z=-0.7, rot=24, corner=0.1, color="#8a5a30", mat="paint")
    m.light(-0.4, 3.4, -1.0, COLD, r=0.03)


@model(V, "the guard of a train that never came, his lantern swings", "lamp=1")
def own_guard(m):
    m.round_floor(1.4, color="#2c3038", h=0.12, seg=20)
    P = "#b8d8e8"
    m.skeleton(0, 0.3, 0, 2.0, color=P, arms=(((-0.44, 1.05, -0.1), (-0.3, 0.8, -0.3)), False), eyes="#80f0ff", jaw=0.04, look=(0, 0, 8))
    m.coat(0, 0.3, 0, 2.0, "#26406a", "#c8a040", 0.4)
    m.turned([(0.3, 0), (0.32, 0.22), (0.44, 0.28), (0.4, 0.42), (0, 0.46)], 0, 0.3 + 1.66 * 2, 0, color="#26406a", seg=16)
    m.slab(0.5, 0.04, 0.24, y=0.3 + 1.67 * 2, z=-0.4, pitch=-14, color="#101014")
    m.limb((0.38, 3.1, 0), (0.95, 2.9, -0.2), (1.35, 3.3, -0.4), 2.0, color=P)
    with m.group("lantern"):
        m.part("ring", 1.36, 3.05, -0.4, pitch=90, r=0.22, thick=0.04, seg=12, color="#8a8e92")
        m.turned([(0.3, 0), (0.3, 0.1), (0, 0.1)], 1.36, 2.1, -0.4, color="#2a2c30", seg=12)
        m.turned([(0, 0), (0.22, 0), (0.26, 0.3), (0.22, 0.6), (0, 0.62)], 1.36, 2.18, -0.4, color="#80ffe0", seg=12, emit=0.95)
        m.turned([(0.3, 0), (0.12, 0.2), (0, 0.22)], 1.36, 2.76, -0.4, color="#2a2c30", seg=12)
    m.move("lantern", at=(1.36, 3.25, -0.4), axis="z", swing=24, period=2.2)
    m.light(1.36, 2.3, -1.2, "#70ffe0", r=0.03)
    m.vent("wisp", 0, 0.4, 0.2, r=0.9, rate=4, color="#90c8e8")
    m.bar((-0.62, 1.7, -0.62), (-0.62, 2.3, -0.62), 0.05, "#d8b040")
    m.disc(0.3, 0.05, x=-0.62, y=2.5, z=-0.62, pitch=90, color="#d82a20", seg=14)


@model(V, "the seven o'clock: a piece of a carriage with everybody in it, the door will not shut", "lamp=1")
def own_crush(m):
    C = "#a8321e"
    m.block(3.4, 0.4, 2.2, corner=0.15, color="#3a3e42")
    m.slab(3.4, 3.4, 0.14, y=2.1, z=1.0, color=C)
    for s in (-1, 1):
        m.slab(0.14, 3.4, 2.0, x=s * 1.66, y=2.1, z=0.0, color=C)
        m.slab(0.5, 3.4, 0.12, x=s * 1.45, y=2.1, z=-1.0, color=C)
    m.part("loft", 0, 3.78, 0, pts=rect(3.6, 2.3), prof=[(0, 0), (0, 0.16), (-0.2, 0.34)], corner=0.2, color="#c8ccd0")
    r = random.Random(11)
    for k in range(8):   # rows of heads, arms on the straps
        x, z = -0.95 + (k % 4) * 0.62 + r.uniform(-0.08, 0.08), -0.55 + (k // 4) * 0.6
        m.skeleton(x, 0.4, z, 1.42 + 0.1 * r.random(), rot=r.uniform(-24, 24), arms=(((-0.24, 1.72, 0), (-0.14, 2.05, 0)) if k % 2 else ((-0.2, 1.15, 0.05), (-0.16, 0.9, -0.1)), ((0.2, 1.15, 0.05), (0.16, 0.9, -0.1))), legs=(None, None) if k < 4 else (False, False), look=(r.uniform(-30, 30), r.uniform(-10, 14), r.uniform(-14, 14)))
        if k in (1, 6):
            m.tophat(x, 0.4 + 1.8 * 1.46, z, 1.45)
    for s in (-1, 1):   # the doors
        n = "door%d" % (s > 0)
        with m.group(n):
            m.slab(0.5, 3.2, 0.1, x=s * 1.1, y=2.05, z=-1.08, color=tint(C, 0.8))
            m.slab(0.3, 1.1, 0.04, x=s * 1.08, y=2.7, z=-1.15, color="#ffd890", emit=0.6)
        m.move(n, dir=(-s, 0, 0), slide=[(0, 0), (1.0, 0), (1.3, 0.36), (1.5, 0.2), (1.8, 0.38), (2.1, 0), (3.2, 0)])
    m.limb((0.4, 1.4, -1.0), (0.7, 1.3, -1.5), (0.6, 0.8, -1.8), 1.5)
    m.block(0.5, 0.36, 0.2, x=0.6, y=0.42, z=-1.85, corner=0.05, color="#5a3a22")
    m.light(0, 3.2, -1.7, WARM, r=0.03)


own("mtr_endstation", "ALL CHANGE", "own_buffers")
own("mtr_umsteigen", "FOLLOW THE SIGNS", "own_change")
own("mtr_geisterlinie", "TICKETS PLEASE", "own_guard")
own("mtr_feierabend", "MOVE DOWN INSIDE", "own_crush")


# --- the pass ---

@model(V, "a snake in a scarf round the sign that warns of it")
def own_serpent(m):
    m.bar((0, 0, 0.2), (0, 4.4, 0.2), 0.12, "#c8ccd0", seg=8)
    with m.at(0, 3.7, 0.1, pitch=14, roll=45):
        m.block(1.7, 1.7, 0.12, y=-0.85, corner=0.03, color="#e0b020")
    m.tube([(-0.3, 3.2, -0.1), (0.3, 3.4, -0.15), (-0.3, 3.75, -0.2), (0.25, 4.1, -0.2)], 0.08, "#1c1c1e", n=5, seg=6)
    n, pts = 46, []
    for k in range(n):
        t = k / (n - 1)
        a = t * 4.4 * math.pi
        rr = 1.6 * (1 - t) ** 1.5 + 0.34
        pts.append((math.cos(a) * rr, 0.24 + 2.7 * max(0.0, t - 0.22) / 0.78, 0.2 + math.sin(a) * rr))
    for k in range(n - 1):   # bands of two colours
        m.tube([pts[k], pts[k + 1]], 0.25 - 0.05 * abs(k / n - 0.5), "#3a9a5a" if (k // 3) % 2 else "#e8d060", seg=9)
    with m.group("head"):
        x, y, z = pts[-1]
        m.tube([(x, y, z), (0.6, 3.1, -0.4), (0.7, 3.2, -0.8)], 0.23, "#3a9a5a", n=3, seg=9)
        m.part("sphere", 0.72, 3.26, -1.15, r=0.4, rx=0.42, ry=0.28, rz=0.52, seg=14, color="#3a9a5a")
        for s in (-1, 1):
            m.ball(0.12, 0.72 + s * 0.24, 3.46, -1.35, color="#ffe040", seg=8, emit=0.5)
            m.ball(0.06, 0.72 + s * 0.27, 3.48, -1.45, color="#101010", seg=6)
            m.bar((0.72, 3.18, -1.95), (0.72 + s * 0.14, 3.16, -2.25), 0.03, "#d82a3a", seg=4)
        m.bar((0.72, 3.2, -1.6), (0.72, 3.18, -1.95), 0.035, "#d82a3a", seg=4)
        m.part("ring", 0.64, 3.12, -0.62, pitch=70, r=0.3, thick=0.13, seg=14, color="#d82a3a")
        m.part("band", pts=[(0.9, 3.0, -0.7), (1.15, 2.5, -0.8), (1.1, 2.0, -0.7)], w=0.34, side="0,0,1", n=3, color="#d82a3a")
        m.ball(0.16, 0.7, 3.62, -1.05, color="#f4f4f8", seg=8)
        m.part("dome", 0.7, 3.42, -1.05, r=0.3, rx=0.32, ry=0.24, rz=0.32, color="#d82a3a")
    m.move("head", at=(0.3, 2.9, 0), axis="y", swing=16, period=2.6)
    m.mound(1.9, 0.2, 0, 0.2, "#f0f6fa", seed=9)


@model(V, "a hitch-hiker in a block of ice, his thumb is out of it", "lamp=1")
def own_frozen(m):
    I = "#4a9cd0"
    m.mound(1.9, 0.28, 0, 0.1, "#f0f6fa", seed=5)
    m.skeleton(0.2, 0.3, -0.55, 1.75, arms=(((-0.4, 1.1, -0.1), (-0.7, 1.2, -0.35)), ((0.24, 1.15, -0.02), (0.2, 0.9, -0.1))), look=(18, 0, 6), jaw=0.05)
    m.part("loft", 0.2, 0.2, 0.25, rot=8, pts=[(-1.2, -0.7), (0.9, -0.85), (1.3, 0.1), (0.9, 0.8), (-0.8, 0.85), (-1.35, 0.2)], prof=[(0, 0), (0.02, 1.2), (-0.08, 2.9), (-0.35, 3.5)], color=I, mat="paint")
    for a, b in (((-0.7, 3.3, -0.3), (-0.75, 0.3, -0.62)), ((1.1, 3.3, -0.2), (1.1, 0.3, -0.62))):   # the block's front edges
        m.bar(a, b, 0.13, "#d8f2ff", seg=5)
    m.bar((-0.75, 3.4, -0.45), (1.1, 3.4, -0.45), 0.12, "#d8f2ff", seg=5)
    m.part("sphere", -1.1, 2.46, -1.2, r=0.2, rx=0.18, ry=0.17, rz=0.18, seg=10, color=BONE)
    m.bar((-1.1, 2.5, -1.2), (-1.1, 2.95, -1.2), 0.07, BONE)
    with m.at(-1.35, 1.2, -1.15, roll=-6):
        m.slab(1.5, 0.75, 0.06, color="#c8a878")
        m.text("SOUTH", 0, 0, -0.06, 0.34, "#1c1c1e", bold=0.1)
    m.bar((-1.35, 0.2, -1.1), (-1.35, 0.85, -1.1), 0.05, "#6a4a30")
    for k in range(5):
        m.part("cone", -0.6 + k * 0.4, 3.0, -0.6, pitch=-90, r=0.08, len=0.5 + 0.2 * (k % 2), seg=5, color="#e8f8ff")
    m.vent("steam", 0.2, 0.6, -1.0, r=0.8, rate=3)
    m.light(0.2, 2.4, -1.9, "#a0e0ff", r=0.03)


@model(V, "one of the seven with an apple that glows; somebody has had a bite", "lamp=1")
def own_apple(m):
    m.mound(1.9, 0.22, 0, 0, "#f0f6fa", seed=7)
    m.part("shell", -0.85, 0.2, 0.2, rot=-14, of="gnome_spade", sx=2.5, sy=2.5, sz=2.5)
    m.cyl(0.62, 0.7, 0.9, 0.1, -0.3, color="#7a5a3a", seg=12)
    m.cyl(0.55, 0.04, 0.9, 0.8, -0.3, color="#d8b080", seg=12)
    with m.group("apple"):
        m.turned([(0.0, 0.08), (0.36, 0.0), (0.68, 0.3), (0.78, 0.75), (0.62, 1.15), (0.3, 1.24), (0, 1.08)], 0.9, 0.86, -0.3, color="#d81a2a", seg=22, mat="paint")
        m.part("sphere", 0.55, 1.62, -0.84, r=0.3, rx=0.34, ry=0.3, rz=0.2, seg=12, color="#f4ecc8")
        m.bar((0.9, 1.9, -0.3), (1.0, 2.35, -0.25), 0.05, "#4a3020")
        m.part("loft", 1.24, 2.2, -0.25, rot=20, pitch=-60, pts=[(-0.3, 0), (0, 0.18), (0.36, 0), (0, -0.18)], prof=[(0, 0), (0, 0.05)], corner=0.05, color="#4aa040")
        m.skull(1.14, 1.62, -1.0, 1.1, color="#90ff50")
    m.move("apple", at=(0.9, 0.86, -0.3), axis="z", swing=6, period=1.9)
    m.part("sphere", 0.7, 0.4, -1.05, r=0.3, rx=0.5, ry=0.24, rz=0.34, seg=12, color="#80ff40", emit=0.7)
    m.vent("wisp", 0.9, 2.1, -0.4, r=0.5, rate=4, color="#90ff60")
    m.light(0.9, 1.6, -1.6, "#90ff60", r=0.03)


@model(V, "a heap of snow, two skis that wave out of it")
def own_skis(m):
    m.mound(2.1, 1.3, 0, 0.2, "#f0f6fa", col2="#d0e4f0", seed=11, rough=0.2)
    for s in (-1, 1):
        n = "ski%d" % (s > 0)
        p = (s * 0.35, 1.2, 0.1)
        with m.group(n):
            m.limb((s * 0.35, 1.0, 0.1), (s * 0.45, 1.7, 0.0), (s * 0.5, 2.3, -0.1), 2.0)
            m.part("sphere", s * 0.5, 2.44, -0.1, r=0.25, rx=0.2, ry=0.2, rz=0.36, seg=10, color="#2a4a8a")
            with m.at(s * 0.5, 2.6, -0.1, roll=-s * 14, pitch=6):
                m.part("loft", pts=[(-0.14, 1.6), (-0.14, -1.5), (0, -1.9), (0.14, -1.5), (0.14, 1.6)], prof=[(0, 0), (0, 0.08)], color="#e02a3a", mat="paint")
                m.slab(0.2, 0.02, 0.8, y=0.1, z=-0.6, color="#f8f4e8")
        m.move(n, at=p, axis="z", swing=12, period=0.9, phase=0.5 * (s > 0))
    m.bar((1.7, 0.2, -0.5), (1.9, 2.0, -0.7), 0.045, "#c8ccd0")
    m.part("ring", 1.72, 0.7, -0.52, r=0.2, thick=0.03, seg=10, color="#1c1c1e")
    m.part("dome", -1.4, 0.6, -0.9, r=0.4, rx=0.42, ry=0.32, rz=0.42, color="#e0b020", roll=16)
    m.ball(0.17, -1.45, 0.98, -0.9, color="#f4f4f8", seg=8)
    m.board("I AM FINE", 0, 0.75, -1.8, 0.5, lean=20, legs=1, back="#8a6a44", color="#f8f4e8")


own("pas_serpentin", "HISSING BENDS", "own_serpent")
own("pas_frost", "BRING A COAT", "own_frozen")
own("pas_sarg", "DO NOT EAT THE APPLE", "own_apple")
own("pas_abgang", "SKI SCHOOL: CLOSED", "own_skis")


# --- the range ---

@model(V, "a bomb nose down in the ground with a veil and a rose, somebody's widow", "lamp=1")
def own_widow(m):
    m.mound(1.7, 0.4, 0, 0, "#8a7a54", seed=2, rough=0.4)
    with m.at(0, 0.1, 0.1, roll=9, pitch=-6):
        m.turned([(0.45, 0), (0.72, 0.5), (0.78, 1.3), (0.62, 2.3), (0.34, 3.1), (0.2, 3.4), (0, 3.44)], color="#4a5a34", seg=22, mat="paint")
        m.turned([(0.785, 0), (0.79, 0.02), (0.79, 0.2), (0.77, 0.22)], 0, 1.2, 0, color="#e0b020", seg=22)
        for k in range(4):
            with m.at(0, 2.7, 0, rot=45 + 90 * k):
                m.part("loft", 0, 0.5, -0.55, roll=90, pitch=0, pts=[(-0.6, 0.3), (0.5, 0.3), (0.6, -0.35), (0.0, -0.35)], prof=[(0, -0.03), (0, 0.03)], color="#3a4828")
        # her face: painted eyes that blink, lips
        for s in (-1, 1):
            m.part("sphere", s * 0.27, 1.85, -0.66, r=0.15, rx=0.15, ry=0.11, rz=0.08, seg=10, color="#f8f4e8")
            m.ball(0.06, s * 0.25, 1.85, -0.75, color="#101010", seg=6)
            for q in range(3):
                m.bar((s * (0.2 + 0.1 * q), 1.94, -0.7), (s * (0.22 + 0.15 * q), 2.1, -0.78), 0.018, "#101010", seg=3)
        m.part("sphere", 0, 1.5, -0.78, r=0.14, rx=0.19, ry=0.09, rz=0.07, seg=10, color="#d81a3a")
        m.part("ring", 0, 2.9, 0, r=0.66, thick=0.1, seg=20, color="#141216")
        for k in range(13):   # the veil, open at the front
            a = math.radians(-60 + k * 25)
            m.bar((math.cos(a) * 0.66, 2.92, math.sin(a) * 0.66), (math.cos(a) * 1.05, 1.5, math.sin(a) * 1.05), 0.03, "#1c1a20", seg=3)
        for y, rr in ((2.45, 0.79), (1.98, 0.92), (1.52, 1.05)):
            m.tube([(math.cos(math.radians(-60 + k * 25)) * rr, y, math.sin(math.radians(-60 + k * 25)) * rr) for k in range(13)], 0.03, "#1c1a20", seg=3)
        m.part("blossom", 0.42, 3.0, -0.5, r=0.3, cup=0.8, color="#d81a3a")
    m.board("MISS ME?", 0, 0.7, -1.5, 0.42, lean=30, legs=1, back="#f0ece0", color="#a81a2a")


@model(V, "a trench with a periscope that goes round, a helmet, a white flag nobody saw")
def own_periscope(m):
    S = "#a8946a"
    for x, z, a in ((-1.5, -0.5, 10), (-0.5, -0.75, -4), (0.55, -0.7, 6), (1.5, -0.45, -12), (-1.0, -0.6, 4), (0.05, -0.72, 0), (1.05, -0.58, -6), (-1.6, 0.9, 80), (1.6, 0.9, 96), (-0.5, 1.3, 2), (0.6, 1.3, -4)):
        y = 0.5 if x in (-1.0, 0.05, 1.05) else 0.0
        m.part("bag", x, y, z, rot=a, w=1.1, h=0.5, d=0.7, full=0.9, seg=8, creases=0.3, color=tint(S, 0.9 + 0.1 * (abs(x) % 0.4)))
    m.part("disc", 0, 0.06, 0.4, r=1.3, h=0.06, seg=16, color="#2a2216")
    with m.group("scope"):
        m.tube([(0, 0.1, 0.4), (0, 3.2, 0.4)], 0.17, "#4a5a34", seg=10)
        m.block(0.5, 0.75, 0.5, y=3.0, z=0.36, corner=0.1, color="#4a5a34")
        m.turned([(0.2, 0), (0.26, 0.06), (0.28, 0.4), (0.2, 0.36), (0, 0.3)], 0, 3.45, 0.14, pitch=-90, color="#3a4828", seg=14)
        m.disc(0.19, 0.04, y=3.45, z=-0.2, pitch=90, color="#f8f4e8", seg=14)
        m.disc(0.09, 0.05, y=3.43, z=-0.22, pitch=90, color="#101010", seg=10)
        m.part("dome", 0, 3.72, 0.36, r=0.5, rx=0.55, ry=0.4, rz=0.6, color="#5c6640")
    m.move("scope", at=(0, 0, 0.4), axis="y", turn=[(0, 0), (1.5, 0), (2.3, 88), (3.4, 88), (5.0, -95), (6.2, -95), (7.2, 0), (8, 0)])
    m.bar((1.2, 0.1, 0.8), (1.45, 3.0, 0.9), 0.05, "#7a5a38")
    with m.group("flag"):
        m.part("band", pts=[(1.42, 2.6, 0.9), (0.95 + 1.0, 2.7, 0.8), (2.5, 2.55, 0.95)], w=0.75, side="0,1,0", n=4, color="#f4f4ee")
    m.move("flag", at=(1.42, 2.6, 0.9), axis="y", swing=16, period=1.6)
    m.limb((-1.0, 0.7, 0.5), (-1.3, 1.6, 0.3), (-1.0, 2.2, 0.0), 2.0)
    for k in range(5):
        m.tube([(-2.2 + k * 0.9, 0.05, -1.5), (-1.9 + k * 0.9, 0.55, -1.6), (-1.55 + k * 0.9, 0.05, -1.5)], 0.03, "#8a5a3a", n=3, seg=4)


@model(V, "a tortoise with a gun for a hat: it looks round, it fires, its head goes in", "lamp=1")
def own_tortoise(m):
    G, D = "#5a7a3a", "#c8a86a"
    m.part("dome", 0, 0.7, 0.2, r=1.5, rx=1.6, ry=1.35, rz=1.9, seg=20, color=G)
    m.part("loft", 0, 0.5, 0.2, pts=[(math.cos(k * 0.5236) * 1.75, math.sin(k * 0.5236) * 2.05) for k in range(12)], prof=[(-0.2, 0), (0, 0.12), (-0.06, 0.32)], corner=0.2, color=tint(G, 0.7))
    for k in range(7):   # its plates
        a = k * 0.9
        m.part("disc", math.cos(a) * 0.95, 1.56, 0.2 + math.sin(a) * 1.1, r=0.42, h=0.16, seg=6, pitch=math.sin(a) * 42, roll=-math.cos(a) * 42, color=tint(G, 1.3))
    for x in (-1.25, 1.25):
        for z in (-1.0, 1.5):
            m.part("sphere", x, 0.36, z, r=0.4, rx=0.42, ry=0.4, rz=0.52, seg=10, color=D)
    with m.group("head"):
        m.tube([(0, 0.8, -1.4), (0, 1.0, -2.1), (0, 1.35, -2.4)], 0.3, D, n=3, seg=10)
        m.part("sphere", 0, 1.5, -2.6, r=0.4, rx=0.4, ry=0.36, rz=0.5, seg=14, color=D)
        for s in (-1, 1):
            m.ball(0.13, s * 0.24, 1.72, -2.86, color="#f8f4e8", seg=8)
            m.ball(0.06, s * 0.25, 1.73, -2.97, color="#101010", seg=6)
        m.part("dome", 0, 1.72, -2.52, r=0.4, rx=0.46, ry=0.3, rz=0.5, color="#5c6640")
    m.move("head", dir=(0, 0, 1), slide=[(0, 0), (2.9, 0), (3.05, 1.0), (4.4, 1.0), (5.2, 0), (6, 0)])
    with m.group("gun"):
        m.turned([(0.75, 0), (0.8, 0.1), (0.7, 0.55), (0.5, 0.7), (0, 0.72)], 0, 1.95, 0.2, color="#5a6440", seg=18, mat="paint")
        m.tube([(0, 2.3, -0.4), (0, 2.55, -2.2)], 0.16, "#4a5434", seg=10)
        m.turned([(0.24, 0), (0.24, 0.4), (0.12, 0.4)], 0, 2.5, -1.95, pitch=-82, color="#4a5434", seg=12)
        m.disc(0.24, 0.1, x=0.3, y=2.7, z=0.35, color="#3a4430", seg=12)
    m.move("gun", dir=(0, 0, 1), slide=[(0, 0), (2.9, 0), (2.96, 0.5), (3.6, 0), (6, 0)])
    m.vent("fire", 0, 2.6, -2.4, dir=(0, 0.5, -3.0), r=0.3, rate=50, when=(2.88, 3.04, 6))
    m.vent("smoke", 0, 2.6, -2.5, dir=(0, 0.6, -1.0), r=0.4, rate=24, when=(2.95, 3.5, 6))


@model(V, "a cannon that salutes: a fez on its barrel, white gloves, balls in a heap", "lamp=1")
def own_salute(m):
    m.floor(3.2, 3.4, color="#8a8a84", h=0.14, corner=0.2)
    for s in (-1, 1):
        with m.at(s * 0.85, 0.95, 0.4):
            m.part("ring", roll=90, r=0.8, thick=0.12, seg=22, color="#6a4a2c")
            for q in range(8):
                a = q * math.pi / 4
                m.bar((0, 0, 0), (0, math.cos(a) * 0.78, math.sin(a) * 0.78), 0.06, "#8a6236", seg=5)
            m.ball(0.17, s * 0.1, 0, 0, color="#c8a040", seg=9)
        m.bar((s * 0.5, 0.95, 0.4), (s * 0.35, 0.3, 1.9), 0.13, "#6a4a2c", seg=6)
    m.bar((-0.85, 0.95, 0.4), (0.85, 0.95, 0.4), 0.1, "#3a3e42")
    with m.group("barrel"):
        with m.at(0, 1.35, 0.6, pitch=28):
            m.turned([(0, -0.2), (0.16, -0.16), (0.2, 0), (0.5, 0.1), (0.5, 0.5), (0.4, 0.6), (0.34, 2.1), (0.44, 2.2), (0.44, 2.4), (0.24, 2.4), (0.22, 1.6), (0, 1.5)], pitch=-90, color="#c89030", seg=20, mat="metal")
        m.turned([(0.34, 0), (0.28, 0.42), (0, 0.44)], 0, 2.7, -1.25, pitch=8, color="#a81a2a", seg=14)
        m.bar((0, 3.14, -1.2), (0.3, 3.0, -1.35), 0.025, "#1c1c1e", seg=3)
        for s in (-1, 1):   # it has eyes too
            m.ball(0.12, s * 0.24, 2.48, -1.0, color="#f8f4e8", seg=8)
            m.ball(0.06, s * 0.26, 2.5, -1.11, color="#101010", seg=6)
    m.move("barrel", at=(0, 1.35, 0.6), axis="x", turn=[(0, 0), (2.4, 0), (2.5, -13), (3.4, 0), (5, 0)])
    m.vent("fire", 0, 2.6, -1.9, dir=(0, 1.8, -3.0), r=0.3, rate=50, when=(2.4, 2.55, 5))
    m.vent("smoke", 0, 2.6, -2.0, dir=(0, 1.2, -1.2), r=0.6, rate=24, when=(2.45, 3.0, 5))
    with m.group("arm"):
        m.limb((0.95, 1.6, 0.5), (1.6, 2.0, 0.2), (0.75, 2.75, -0.5), 2.0, color="#f8f8f4")
        m.part("sphere", 0.62, 2.84, -0.6, r=0.2, rx=0.3, ry=0.1, rz=0.18, seg=10, color="#ffffff", roll=-20)
    m.move("arm", at=(0.95, 1.6, 0.5), axis="z", swing=4, period=2.4)
    for k, (x, y, z) in enumerate(((-1.2, 0.36, -1.1), (-0.72, 0.36, -1.1), (-0.96, 0.36, -0.7), (-0.96, 0.74, -0.97))):
        m.ball(0.24, x, y, z, color="#26262a", seg=12, mat="paint")
    m.bar((1.35, 0.1, -1.1), (1.35, 2.6, -1.1), 0.05, "#c8ccd0")
    for k, c in enumerate(("#1c1c24", "#d8a840", "#1c1c24")):
        m.part("band", pts=[(1.35, 2.4 - k * 0.32, -1.1), (1.8, 2.45 - k * 0.32, -1.2), (2.2, 2.36 - k * 0.32, -1.05)], w=0.26, side="0,1,0", n=3, color=c)


own("prv_runway", "WIDOWS WELCOME", "own_widow")
own("prv_noman", "KEEP YOUR HEAD DOWN", "own_periscope")
own("prv_shellshock", "DUCK", "own_tortoise")
own("prv_salute", "PRESENT ARMS AND LEGS", "own_salute")
