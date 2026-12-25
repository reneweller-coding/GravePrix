"""The tracks' own small things, one for each race track, after its name: `Track::marks` sets them up all round the lap,
every hundred metres or so (`motif MODEL` in the track). 3 to 5 m wide, front to -z, bold enough to be read from above.
And what each track has painted on its road (`say`)."""
from common import *

V = "motifs"


def plinth(m, w, d, h=0.3, color="#6a6862", **k):
    m.block(w, h, d, corner=0.12, edge=0.06, color=color, **k)


def tomb(m, x, y, z, w, h, color="#8a8a84", words="", rot=0.0, pitch=0.0, roll=0.0, ink="#2a2a2c", d=0.34, size=None):
    """A gravestone with a round top."""
    o = [(-w / 2, 0), (w / 2, 0), (w / 2, h - w * 0.45)] + [(math.cos(a * math.pi / 8) * w / 2, h - w * 0.45 + math.sin(a * math.pi / 8) * w * 0.45) for a in range(1, 8)] + [(-w / 2, h - w * 0.45)]
    with m.at(x, y, z, rot, pitch, roll):
        m.part("loft", 0, 0, 0, pitch=-90, pts=o, prof=[(-0.03, -d / 2), (0, -d / 2 + 0.03), (0, d / 2 - 0.03), (-0.03, d / 2)], color=color)
        if words:
            q = size or w * 0.24
            m.text(words, 0, h * 0.62, -d / 2 - 0.03, q, ink, bold=0.09)


# --- the scrapyard ---

@model(V, "a juice press with a car in it, 3 m: what comes out runs into a glass")
def own_squeeze(m):
    plinth(m, 3.6, 3.0, 0.35, "#5a4a3c")
    for s in (-1, 1):
        m.bar((s * 1.4, 0.3, 0.2), (s * 1.4, 4.0, 0.2), 0.16, "#c08a20", seg=8)
    m.block(3.4, 0.5, 0.9, y=3.8, z=0.2, corner=0.1, color="#c08a20")
    with m.group("ram"):
        m.bar((0, 2.9, 0.2), (0, 4.6, 0.2), 0.17, "#c8ccd0", seg=10)
        m.turned([(1.1, 0), (1.15, 0.12), (0.9, 0.35), (0, 0.4)], 0, 2.5, 0.2, color="#8a8e92", seg=20, mat="metal")
        m.bar((-0.9, 4.6, 0.2), (0.9, 4.6, 0.2), 0.09, "#c82a20")
    m.move("ram", dir=(0, 1, 0), slide=[(0, 0.5), (1.6, 0), (2.4, -0.12), (3.0, 0.5), (4, 0.5)])
    m.turned([(0.5, 0), (1.45, 0.35), (1.5, 0.9), (1.4, 0.9), (1.3, 0.4), (0, 0.2)], 0, 0.6, 0.2, color="#c8ccd0", seg=22, mat="metal")
    m.part("shell", 0, 1.1, 0.2, rot=35, of="shell_hatch", color="#c83a2a", sx=0.62, sy=0.85, sz=0.5, dent=0.2, rust=0.2, keep=0.35, glass=0, lights=0, seed=3)
    m.tube([(0, 0.95, -1.2), (0, 0.9, -1.6), (0, 0.6, -1.75)], 0.1, "#c8ccd0", seg=7)
    m.turned([(0, 0), (0.26, 0), (0.34, 0.75), (0.31, 0.75), (0.24, 0.1), (0, 0.1)], 0, 0.02, -1.9, color="#dfe8f0", seg=14, mat="glass")
    m.cyl(0.27, 0.42, 0, 0.1, -1.9, color="#241a14", seg=12, mat="paint")
    m.vent("spray", 0, 0.62, -1.8, dir=(0, -1.6, 0), r=0.08, rate=8, color="#2a1c14")


@model(V, "a car's grave: a crumpled bonnet for a stone, a number plate, plugs in a vase")
def own_writeoff(m):
    m.mound(1.9, 0.5, 0, -0.4, "#5a4632", seed=2)
    with m.at(0, 0.2, 0.7, pitch=-6, roll=5):
        m.part("loft", 0, 0, 0, pitch=-90, pts=[(-1.2, 0), (1.2, 0), (1.25, 2.0), (0.8, 2.9), (-0.8, 2.9), (-1.25, 2.0)], prof=[(-0.08, -0.12), (0, 0), (-0.05, 0.12)], corner=0.25, color="#a83a2a", mat="paint")
        m.part("loft", 0, 1.3, -0.14, pitch=-90, pts=[(-0.5, -0.9), (0.5, -0.9), (0.4, 1.0), (-0.4, 1.0)], prof=[(-0.05, 0), (0, 0.08)], corner=0.1, color="#8a2a1e", mat="paint")
        m.slab(1.7, 0.46, 0.06, y=1.9, z=-0.26, color="#f0ece0")
        m.text("RIP 4 U", 0, 1.9, -0.31, 0.32, "#1c1c1e", bold=0.1)
        for s in (-1, 1):
            m.turned([(0.3, 0), (0.28, 0.06), (0.1, 0.1), (0, 0.06)], s * 0.8, 0.85, -0.2, color="#c8ccd0", seg=14, mat="metal", pitch=90)
    m.part("tyre", 0, 0.62, -0.9, pitch=8, r=0.78, w=0.36, seg=18, wear=0.6, color="#222224")
    for k in range(6):
        a = k * 1.05
        m.part("blossom", math.cos(a) * 0.62, 0.9, -0.9 + math.sin(a) * 0.62, r=0.2, cup=0.4, color=("#e8d040", "#e06a8a", "#f0f0ea")[k % 3])
    m.bar((1.5, 0, -1.2), (1.55, 1.3, -1.1), 0.05, "#8a8e92")
    m.part("ring", 1.55, 1.5, -1.1, pitch=80, r=0.42, thick=0.05, seg=16, color="#1c1c1e")


@model(V, "a nail as long as a man through a boot, a drop of something, a syringe")
def own_tetanus(m):
    m.slab(3.4, 0.16, 1.2, y=0.1, z=0.2, color="#7a5c3c")
    m.slab(1.0, 0.16, 2.6, x=-1.0, y=0.24, z=0.2, rot=12, color="#6a4e32")
    with m.at(0.3, 0, 0.1, roll=8, pitch=-6):
        m.turned([(0, 0), (0.05, 0.02), (0.17, 0.6), (0.17, 3.7), (0.52, 3.76), (0.52, 3.92), (0, 3.96)], color="#8a5a3a", seg=12, mat="metal")
        for k in range(5):
            m.part("ring", 0, 3.0 + k * 0.13, 0, r=0.17, thick=0.02, seg=12, color="#6a4028")
    # the boot
    m.turned([(0.52, 0.0), (0.55, 0.2), (0.5, 0.9), (0.56, 1.5), (0.6, 1.56), (0.46, 1.56), (0.4, 1.0), (0, 0.6)], 0.35, 0.5, 0.35, color="#c08a30", seg=16)
    m.part("sphere", 0.35, 0.72, -0.5, r=0.5, rx=0.5, ry=0.42, rz=1.05, seg=16, color="#c08a30")
    m.part("loft", 0.35, 0.3, -0.3, pts=[(-0.5, 0.9), (-0.5, -0.8), (-0.25, -1.35), (0.25, -1.35), (0.5, -0.8), (0.5, 0.9)], prof=[(0, 0), (0, 0.2)], corner=0.15, color="#2a2018")
    for k in range(4):
        m.bar((0.1, 1.1 + k * 0.24, -0.24 + 0.05 * k), (0.62, 1.16 + k * 0.24, -0.24 + 0.05 * k), 0.035, "#e8e0c8", seg=4)
    m.part("sphere", 0.32, 0.22, -0.2, r=0.7, rx=0.8, ry=0.05, rz=0.7, seg=14, color="#a01a18", mat="paint")
    with m.at(-1.5, 0.95, -0.6, rot=30, roll=62):   # your shot
        m.cyl(0.24, 0.95, color="#50d060", seg=14, emit=0.35)
        m.cyl(0.24, 0.55, 0, 0.95, 0, color="#e8f0f4", seg=14)
        m.cyl(0.36, 0.08, 0, 1.5, 0, color="#f0f0ec", seg=14)
        m.cyl(0.07, 0.7, 0, 1.5, 0, color="#c8ccd0", seg=8)
        m.cyl(0.26, 0.08, 0, 2.15, 0, color="#f0f0ec", seg=14)
        m.bar((0, 0, 0), (0, -0.9, 0), 0.025, "#c8ccd0", seg=4)


@model(V, "a car with a ribbon on a pile of money, a price tag that swings")
def own_scrappage(m):
    r = random.Random(3)
    for k in range(16):   # bundles
        a, q = k * 0.9, 0.5 + 1.5 * (k % 4) / 3
        with m.at(math.cos(a) * q, 0.0 + 0.26 * (3 - k % 4), math.sin(a) * q * 0.7, rot=r.uniform(0, 180)):
            m.block(1.1, 0.28, 0.6, corner=0.03, color=tint("#7aa86a", r.uniform(0.85, 1.12)))
            m.slab(0.24, 0.3, 0.62, y=0.14, color="#e8e0c0")
    m.part("shell", 0, 1.05, 0, rot=70, roll=5, pitch=-4, of="shell_sedan", color="#7a6a4a", sx=0.72, sy=0.72, sz=0.72, dent=0.1, rust=0.55, glass=1, lights=0, keep=0.35, seed=12)
    m.slab(0.26, 0.05, 1.7, y=2.13, z=0, rot=70, color="#e02a3a")
    for s in (-1, 1):
        m.part("sphere", s * 0.34, 2.36, 0, r=0.3, rx=0.42, ry=0.2, rz=0.26, seg=12, color="#e02a3a", roll=s * 14)
    m.ball(0.18, 0, 2.34, 0, color="#b81a2a", seg=10)
    m.bar((-1.9, 0, -0.9), (-1.9, 3.4, -0.9), 0.08, "#3a3a3c")
    m.bar((-1.9, 3.3, -0.9), (-0.7, 3.3, -0.9), 0.06, "#3a3a3c")
    with m.group("tag"):
        m.bar((-0.95, 3.3, -0.9), (-0.95, 2.9, -0.9), 0.02, "#e8e0c8", seg=3)
        m.part("loft", -0.95, 1.95, -0.9, pitch=-90, pts=[(-0.62, -0.5), (0.62, -0.5), (0.62, 0.6), (0.25, 1.0), (-0.25, 1.0), (-0.62, 0.6)], prof=[(0, -0.04), (0, 0.04)], color="#ffd030")
        m.text("$5", -0.95, 2.05, -0.98, 0.75, "#a81a1a", bold=0.1)
    m.move("tag", at=(-0.95, 3.3, -0.9), axis="z", swing=14, period=2.6)


own("junk_squeeze", "SQUEEZE HARDER", "own_squeeze")
own("junk_writeoff", "TOTAL LOSS", "own_writeoff")
own("junk_tetanus", "GOT YOUR SHOT?", "own_tetanus")
own("junk_scrappage", "BEST PRICE PAID", "own_scrappage")


# --- the cemetery ---

@model(V, "coffins on a clothes rail, on hangers, one of them reduced", "lamp=1")
def own_overcoat(m):
    m.light(0, 2.6, -1.8, WARM, r=0.03)
    for s in (-1, 1):
        m.bar((s * 2.1, 0.1, 0), (s * 2.1, 3.6, 0), 0.08, "#c8a040", mat="metal")
        m.bar((s * 2.1, 0.12, -0.8), (s * 2.1, 0.12, 0.8), 0.07, "#c8a040")
        for z in (-0.8, 0.8):
            m.ball(0.12, s * 2.1, 0.12, z, color="#1c1c1e", seg=8)
    m.bar((-2.2, 3.6, 0), (2.2, 3.6, 0), 0.07, "#c8a040", mat="metal")
    for k, (c, t) in enumerate((("#6a3a1e", "#e0b040"), ("#26262c", "#c8ccd0"), ("#e8e0d0", "#c84a5a"))):
        x = -1.35 + k * 1.35
        n = "coat%d" % k
        with m.group(n):
            m.tube([(x, 3.62, 0), (x, 3.82, 0), (x + 0.14, 3.72, 0), (x + 0.1, 3.5, 0), (x, 3.36, 0)], 0.035, "#d8dce0", n=2, seg=5)
            m.tube([(x - 0.5, 3.02, 0), (x, 3.36, 0), (x + 0.5, 3.02, 0)], 0.05, "#a87a4a", seg=6)
            m.coffin(x, 1.72, 0.2, 1.2, color=c, trim=t, pitch=-90)
        m.move(n, at=(x, 3.6, 0), axis="x", swing=5, period=2.8 + 0.3 * k, phase=0.3 * k)
    m.slab(0.8, 0.5, 0.04, x=1.35, y=2.05, z=-0.62, roll=-8, color="#e02a2a")
    m.text("-50", 1.35, 2.05, -0.66, 0.3, "#ffffff", bold=0.11)


@model(V, "a double bed of stone: two tombstones for a headboard, pillows, a blanket of moss, two pairs of feet", "lamp=1")
def own_plot(m):
    m.light(0, 2.4, -1.2, "#c8d8ff", r=0.03)
    plinth(m, 3.9, 4.0, 0.25, "#7a7a74")
    m.block(3.5, 0.55, 3.4, y=0.25, z=0.0, corner=0.12, color="#8a8a84")
    for s, w in ((-1, "HIS"), (1, "HERS")):
        tomb(m, s * 0.92, 0.25, 1.75, 1.7, 2.3, words=w, size=0.4)
        m.part("bag", s * 0.85, 0.8, 1.1, w=1.3, h=0.34, d=0.7, full=0.9, seg=8, creases=0.4, color="#e8e2d4")
        m.skull(s * 0.85, 1.36, 1.05, 2.2, pitch=52, roll=-s * 10)
        for q in (-0.2, 0.2):
            m.part("sphere", s * 0.85 + q, 1.02, -1.8, r=0.16, rx=0.13, ry=0.3, rz=0.12, seg=9, color=BONE)
    m.part("loft", 0, 0.8, -0.35, pts=rect(3.55, 2.5), prof=[(0.05, -0.5), (0.06, 0), (0.0, 0.14), (-0.25, 0.3)], corner=0.2, color="#5a2a4a")
    m.part("loft", 0, 0.82, 0.72, pts=rect(3.62, 0.5), prof=[(0.02, 0), (0, 0.3), (-0.08, 0.34)], corner=0.1, color="#e8e2d4")
    m.part("leaves", -1.5, 1.0, -1.2, rx=0.7, ry=0.2, rz=0.8, size=0.16, n=50, color="#5a7a3a", col2="#3a5228")
    with m.group("z1"):
        m.text("Z", 1.4, 2.4, 0.9, 0.7, "#dfe8ff", emit=0.6)
    m.move("z1", dir=(0.4, 1, 0), slide=[(0, 0), (2.6, 1.5)], show=[(0, 2.4)])


@model(V, "a slalom gate between two stones, a skier of bones who took it", "lamp=1")
def own_slalom(m):
    m.light(0, 2.8, -1.9, COLD, r=0.03)
    for s, c in ((-1, "#d82a2a"), (1, "#2a6ad8")):
        tomb(m, s * 1.9, 0, 0.5, 1.2, 1.7, words="RIP", roll=s * 6)
        m.bar((s * 1.5, 0, -0.3), (s * 1.7, 3.4, -0.3), 0.06, c)
        m.part("band", pts=[(s * 1.62, 3.2, -0.3), (s * 0.95, 3.1, -0.4), (s * 0.4, 3.2, -0.28)], w=0.9, side="0,1,0", n=4, color=c)
    with m.group("ski"):
        for q in (-0.25, 0.25):
            m.part("loft", q, 0.12, -0.3, pts=[(-0.1, 1.5), (-0.1, -1.6), (0, -1.9), (0.1, -1.6), (0.1, 1.5)], prof=[(0, 0), (0, 0.06)], color="#f0c020")
        m.skeleton(0, 0.18, 0.1, 1.7, hip=(0, 0.6, 0.2), neck=(0, 1.02, -0.12), arms=(((-0.5, 0.8, -0.2), (-0.42, 0.62, 0.2)), ((0.5, 0.8, -0.2), (0.42, 0.62, 0.2))),
                   legs=(((-0.13, 0.4, -0.3), (-0.13, 0.03, 0.0)), ((0.13, 0.4, -0.3), (0.13, 0.03, 0.0))))
        for q in (-1, 1):
            m.bar((q * 0.72, 1.2, 0.4), (q * 0.9, 0.7, 2.0), 0.03, "#c8ccd0")
        m.part("dome", 0, 2.36, -0.12, r=0.3, rx=0.25, ry=0.22, rz=0.29, color="#d82a2a")
        m.slab(0.5, 0.36, 0.03, y=1.3, z=-0.3, pitch=-20, color="#ffffff")
        m.text("13", 0, 1.3, -0.35, 0.26, "#1c1c1e", bold=0.1)
    m.move("ski", at=(0, 0, 0), axis="z", swing=12, period=1.8)


@model(V, "a signpost at a crossroads: hands of bone that point everywhere, and turn", "lamp=1")
def own_cross(m):
    m.mound(1.3, 0.35, 0, 0, "#4a4038", seed=6)
    m.bar((0, 0, 0), (0, 4.6, 0), 0.13, "#4a3422", seg=8)
    m.skull(0, 4.95, 0, 2.4)
    for k, (w, c, v_) in enumerate((("CRYPT", "#8a6a44", 9), ("CRYPT", "#7a5c3a", -14), ("CRYPT", "#94744c", 11))):
        n = "arm%d" % k
        y = 3.9 - k * 0.85
        with m.group(n):
            with m.at(0, y, 0, rot=20 + k * 115):
                m.part("loft", 1.1, 0, 0, pitch=-90, pts=[(-1.2, -0.3), (0.7, -0.3), (1.05, 0), (0.7, 0.3), (-1.2, 0.3)], prof=[(0, -0.06), (0, 0.06)], color=c)
                m.text(w, 0.85, 0, -0.1, 0.36, "#f0e8d0", bold=0.1)
                with m.at(2.35, 0, 0):   # the hand
                    m.part("sphere", 0, 0, 0, r=0.2, rx=0.24, ry=0.2, rz=0.09, seg=9, color=BONE)
                    m.bar((0.1, 0.1, 0), (0.85, 0.12, 0), 0.055, BONE)
                    for q in range(3):
                        m.tube([(0.14, -0.02 - q * 0.08, 0), (0.36, -0.03 - q * 0.08, -0.06), (0.22, -0.05 - q * 0.08, -0.12)], 0.045, BONE, seg=5)
        m.move(n, at=(0, y, 0), axis="y", swing=30, period=abs(v_), phase=0.3 * k)
    m.turned([(0, 0), (0.18, 0), (0.22, 0.08), (0.18, 0.4), (0, 0.5)], 0.42, 1.0, -0.3, color="#ffd890", seg=8, emit=0.95)
    m.light(0.42, 1.3, -0.8, WARM, r=0.03)


own("cem_overcoat", "MADE TO MEASURE", "own_overcoat")
own("cem_plot", "ROOM FOR TWO", "own_plot")
own("cem_slalom", "MIND THE GRAVES", "own_slalom")
own("cem_cross", "PICK A CRYPT", "own_cross")


# --- the harbour ---

@model(V, "somebody overboard: a barrel's hole of water, an arm that waves, a ring that came too late", "lamp=1")
def own_overboard(m):
    m.light(1.0, 2.9, -0.9, "#a0e0ff", r=0.03)
    m.turned([(2.1, 0), (2.1, 0.3), (1.9, 0.36), (1.8, 0.2), (0, 0.18)], color="#8a6a44", seg=22)
    m.disc(1.85, 0.06, y=0.24, color="#0f4a5e", seg=22, mat="paint")
    for r_ in (0.7, 1.2):
        m.part("ring", -0.3, 0.3, 0.1, r=r_, thick=0.035, seg=22, color="#a8d8e0")
    with m.group("arm"):
        m.limb((-0.3, 0.2, 0.1), (-0.1, 1.3, 0.1), (-0.4, 2.3, 0.0), 2.6)
        for q in range(4):
            m.bar((-0.52 + q * 0.1, 2.4, 0), (-0.72 + q * 0.2, 2.86, 0), 0.05, BONE, seg=5)
    m.move("arm", at=(-0.3, 0.2, 0.1), axis="z", swing=20, period=1.5)
    m.vent("bubble", 0.4, 0.3, -0.2, r=0.3, rate=6)
    m.bar((1.9, 0, 1.2), (1.9, 3.2, 1.2), 0.1, "#e8e4da")
    m.part("ring", 1.9, 2.4, 1.0, pitch=90, r=0.72, thick=0.19, seg=22, color="#e84a24")
    for q in range(4):
        a = q * math.pi / 2 + 0.78
        m.ball(0.23, 1.9 + math.cos(a) * 0.72, 2.4 + math.sin(a) * 0.72, 1.0, color="#f4f0e4", seg=8)
    m.part("sphere", 0.7, 0.42, 0.5, r=0.4, rx=0.5, ry=0.14, rz=0.46, seg=12, color="#f4f4ee")   # the cap floats
    m.part("dome", 0.7, 0.5, 0.5, r=0.3, rx=0.36, ry=0.22, rz=0.34, color="#f4f4ee")


@model(V, "a drum that glows and leaks, a coffin's lid on it with a clip", "lamp=1")
def own_storage(m):
    m.pallet(2.8, 2.6, random.Random(3))
    for x, z, c in ((-0.65, 0.5, "#e0b020"), (0.7, 0.4, "#e0b020"), (0.05, -0.65, "#e0b020")):
        m.turned([(0, 0), (0.6, 0), (0.6, 0.5), (0.64, 0.54), (0.6, 0.58), (0.6, 1.1), (0.64, 1.14), (0.6, 1.18), (0.6, 1.7), (0.62, 1.74), (0.56, 1.76), (0.54, 1.66), (0, 1.66)], x, 0.15, z, color=c, seg=20, mat="paint")
        with m.at(x, 1.0, z - 0.62):   # three blades
            m.disc(0.34, 0.03, pitch=90, color="#1c1c1e", seg=16)
            for q in range(3):
                a = math.radians(90 + q * 120)
                m.part("loft", 0, 0, -0.03, pitch=-90, pts=[(math.cos(a - 0.45) * 0.08, math.sin(a - 0.45) * 0.08), (math.cos(a - 0.5) * 0.3, math.sin(a - 0.5) * 0.3), (math.cos(a) * 0.32, math.sin(a) * 0.32), (math.cos(a + 0.5) * 0.3, math.sin(a + 0.5) * 0.3), (math.cos(a + 0.45) * 0.08, math.sin(a + 0.45) * 0.08)], prof=[(0, 0), (0, 0.03)], color="#e0b020")
    m.coffin(0, 1.95, 0.2, 1.25, rot=78, roll=6, color="#4a5a3a", trim="#90ff50")
    m.part("sphere", -0.4, 0.1, -1.6, r=1, rx=1.3, ry=0.06, rz=0.7, seg=16, color="#80ff40", emit=0.7)
    m.tube([(0.05, 1.7, -1.26), (0.05, 0.9, -1.3), (-0.1, 0.12, -1.45)], 0.09, "#80ff40", emit=0.8, seg=6)
    m.vent("wisp", -0.4, 0.3, -1.4, r=0.6, rate=3, color="#90ff60")
    m.light(-0.2, 1.0, -1.8, "#80ff50", r=0.03)


@model(V, "an anchor with somebody tied to it, his hat still on", "lamp=1")
def own_keelhaul(m):
    m.light(0, 3.0, -1.8, "#a0d8ff", r=0.03)
    plinth(m, 3.0, 1.6, 0.35, "#5c6068")
    I = "#3a4046"
    m.bar((0, 0.5, 0.1), (0, 4.2, 0.1), 0.2, I, seg=10)
    m.part("ring", 0, 4.6, 0.1, pitch=90, r=0.42, thick=0.12, seg=18, color=I)
    m.bar((-1.0, 3.6, 0.1), (1.0, 3.6, 0.1), 0.14, I, seg=8)
    m.tube([(-1.9, 1.9, 0.1), (-1.4, 0.95, 0.1), (0, 0.5, 0.1), (1.4, 0.95, 0.1), (1.9, 1.9, 0.1)], 0.22, I, n=4, seg=10)
    for s in (-1, 1):
        m.part("loft", s * 1.86, 1.86, 0.1, roll=-s * 28, pitch=-90, pts=[(-0.42, -0.1), (0.42, -0.1), (0, 0.8)], prof=[(-0.04, -0.1), (0, 0), (-0.04, 0.1)], color=I)
    m.skeleton(0, 0.7, -0.24, 1.75, arms=(((-0.44, 1.5, 0.06), (-0.62, 1.68, 0.12)), ((0.44, 1.5, 0.06), (0.62, 1.68, 0.12))), look=(10, -16, 14), jaw=0.06)
    for y in (1.6, 2.1, 2.6):
        m.part("ring", 0, y, -0.1, r=0.44, thick=0.05, seg=16, color="#c8a868", roll=4)
    with m.at(0.08, 0.7 + 1.76 * 1.75, -0.28, roll=-12):   # a cocked hat
        m.part("loft", pts=[(-0.62, 0.06), (0, 0.36), (0.62, 0.06), (0, -0.2)], prof=[(0, 0), (0.03, 0.08), (-0.14, 0.4), (-0.24, 0.42)], corner=0.08, color="#1c1c24")
        m.skull(0, 0.24, -0.18, 0.7)
    m.tube([(0.4, 4.6, 0.1), (1.6, 3.6, 0.5), (2.0, 0.3, 0.6), (1.4, 0.1, -0.8)], 0.07, "#8a7a5a", n=5, seg=5)


@model(V, "a ship's wheel for a cross, a buoy whose bell tolls", "lamp=1")
def own_sailors(m):
    m.mound(2.0, 0.4, 0.4, 0.2, "#8a8064", seed=4)
    with m.at(-0.6, 1.9, 0.3, pitch=-8, roll=9):
        m.part("ring", pitch=90, r=1.05, thick=0.11, seg=26, color="#7a4a26")
        m.disc(0.28, 0.26, pitch=90, color="#c8a040", seg=14, mat="metal")
        for k in range(8):
            a = k * math.pi / 4
            m.bar((math.cos(a) * 0.2, math.sin(a) * 0.2, 0), (math.cos(a) * 1.5, math.sin(a) * 1.5, 0), 0.075, "#8a5a30", seg=7)
        m.bar((0, -1.0, 0.1), (0, -2.0, 0.1), 0.14, "#5a3a20")
    tomb(m, -0.7, 0.1, 1.1, 1.3, 1.3, words="AHOY", size=0.36)
    with m.group("buoy"):
        m.turned([(0, 0), (0.7, 0.05), (0.85, 0.4), (0.8, 0.8), (0.3, 1.0), (0, 1.0)], 1.5, 0.15, -0.4, color="#d83a24", seg=18, mat="paint")
        for k in range(4):
            a = k * math.pi / 2 + 0.78
            m.bar((1.5 + math.cos(a) * 0.55, 1.05, -0.4 + math.sin(a) * 0.55), (1.5 + math.cos(a) * 0.22, 2.7, -0.4 + math.sin(a) * 0.22), 0.05, "#d83a24")
        m.turned([(0.34, 0), (0.3, 0.1), (0.2, 0.4), (0, 0.5)], 1.5, 1.6, -0.4, color="#d8a840", seg=14, mat="metal")
        m.turned([(0, 0), (0.18, 0), (0.18, 0.3), (0, 0.36)], 1.5, 2.7, -0.4, color="#ff5030", seg=10, emit=0.95)
    m.move("buoy", at=(1.5, 0.15, -0.4), axis="z", swing=13, period=2.6)
    m.light(1.5, 2.9, -0.9, "#ff5030", r=0.03)


own("dock_overboard", "WALK THE PLANK", "own_overboard")
own("dock_storage", "DO NOT OPEN", "own_storage")
own("dock_keelhaul", "ALL HANDS DOWN", "own_keelhaul")
own("dock_sailorsgrave", "SIX FATHOMS DOWN", "own_sailors")


# --- the desert ---

@model(V, "a hotel key as tall as a door, number 13, a bell with a hand on it")
def own_checkout(m):
    plinth(m, 3.0, 1.8, 0.3, "#a87848")
    B = "#d8a840"
    with m.at(-0.5, 0.3, 0.3, roll=8):
        m.part("ring", 0, 3.5, 0, pitch=90, r=0.62, thick=0.16, seg=22, color=B)
        m.bar((0, 0.2, 0), (0, 2.95, 0), 0.15, B, seg=10, mat="metal")
        m.slab(0.75, 0.3, 0.2, x=-0.42, y=0.5, color=B)
        m.slab(0.55, 0.3, 0.2, x=-0.35, y=1.05, color=B)
    with m.group("fob"):
        m.bar((-1.0, 3.4, -0.1), (-0.3, 2.9, -0.35), 0.03, "#c8ccd0", seg=4)
        m.part("loft", -0.1, 1.9, -0.4, pitch=-90, roll=6, pts=[(-0.55, -0.9), (0.55, -0.9), (0.55, 0.6), (0, 1.0), (-0.55, 0.6)], prof=[(-0.04, 0), (0, 0.05), (0, 0.14)], corner=0.1, color="#b82a2a", mat="paint")
        m.text("13", -0.1, 1.85, -0.58, 0.72, "#f8f0dc", bold=0.1)
    m.move("fob", at=(-0.9, 3.3, -0.1), axis="z", swing=7, period=2.4)
    m.turned([(0.7, 0), (0.7, 0.14), (0.62, 0.2), (0.55, 0.5), (0.3, 0.72), (0, 0.76)], 1.0, 0.3, -0.3, color="#e8ecf0", seg=22, mat="metal")
    m.cyl(0.08, 0.2, 1.0, 1.02, -0.3, color=B, seg=8)
    with m.group("hand"):
        m.limb((2.0, 0.4, 0.4), (1.9, 1.9, 0.3), (1.15, 1.55, -0.2), 2.2)
        m.bar((1.15, 1.55, -0.2), (1.02, 1.2, -0.3), 0.06, BONE, seg=5)
    m.move("hand", at=(1.9, 1.9, 0.3), axis="z", turn=[(0, 0), (0.7, 0), (0.85, 12), (1.0, 0), (1.15, 12), (1.3, 0), (3.4, 0)])


@model(V, "a pump that has given nothing for years, its lever still going, a skull in the bucket")
def own_bonedry(m):
    m.mound(1.9, 0.25, 0, 0, "#c8a468", seed=9)
    R = "#b83a28"
    m.turned([(0.5, 0), (0.5, 0.15), (0.24, 0.3), (0.24, 1.9), (0.34, 2.0), (0.34, 2.7), (0.2, 2.9), (0, 3.1)], 0.3, 0.1, 0.3, color=R, seg=16, mat="paint")
    m.tube([(0.3, 2.2, 0.1), (0.3, 2.3, -0.7), (0.3, 1.95, -0.95)], 0.15, R, n=3, seg=9)
    with m.group("lever"):
        m.tube([(0.3, 2.75, 0.5), (1.2, 3.0, 0.7), (2.3, 2.1, 0.8)], 0.09, "#3a3a3c", n=3, seg=7)
        m.ball(0.14, 2.3, 2.1, 0.8, color="#d8a840", seg=8)
    m.move("lever", at=(0.3, 2.75, 0.5), axis="z", swing=16, period=1.7)
    m.turned([(0, 0), (0.5, 0), (0.66, 0.85), (0.62, 0.85), (0.46, 0.1), (0, 0.1)], 0.3, 0.12, -1.1, color="#9aa0a6", seg=18, mat="metal")
    m.skull(0.3, 1.0, -1.15, 2.1, pitch=20, roll=8)
    m.part("shell", -1.3, 0.25, -0.2, rot=150, of="skull_horned", sx=1.3, sy=1.3, sz=1.3, color="#f0e8d0")
    for a in ((-0.9, 0.9), (-1.7, 0.6)):   # ribs in the sand
        for k in range(4):
            m.tube([(a[0] + k * 0.3, 0.05, a[1] - 0.35), (a[0] + k * 0.3, 0.55, a[1]), (a[0] + k * 0.3, 0.05, a[1] + 0.35)], 0.045, "#f0e8d0", n=3, seg=5)
    m.vent("smoke", 0.3, 1.8, -1.1, dir=(0, -0.5, -0.2), r=0.25, rate=2, color="#d8b878", when=(0.6, 1.0, 1.7))


@model(V, "a vulture at table: bib, knife and fork, a plate with nothing but a boot")
def own_vulture(m):
    m.bar((0, 0, 0.9), (0, 1.0, 0.9), 0.3, "#6a4a30", seg=9)
    m.tube([(0, 0.2, 1.1), (0.4, 1.8, 1.4), (-0.2, 3.0, 1.5), (0.3, 3.9, 1.3)], 0.2, "#7a5c40", n=3, seg=7, r2=0.08)
    m.tube([(0.1, 2.4, 1.45), (1.0, 3.0, 1.2), (1.4, 3.7, 1.0)], 0.1, "#7a5c40", n=3, seg=6, r2=0.04)
    with m.group("bird"):
        m.part("shell", 0, 1.0, 0.75, rot=0, of="vulture_body", sx=2.6, sy=2.6, sz=2.6, keep=0.6)
        m.part("loft", 0, 2.05, 0.1, pitch=-104, pts=[(-0.42, 0.4), (0.42, 0.4), (0.5, -0.4), (0, -0.75), (-0.5, -0.4)], prof=[(0, 0), (0, 0.05)], corner=0.1, color="#f8f4ec")
    m.move("bird", at=(0, 1.0, 0.75), axis="x", swing=9, period=2.2)
    m.cyl(1.35, 0.12, 0, 1.15, -1.0, color="#f0ece0", seg=26)
    m.turned([(1.37, -0.5), (1.4, 0.1), (1.3, 0.14)], 0, 1.12, -1.0, color="#c82a2a", seg=26)
    m.cyl(0.16, 1.15, 0, 0, -1.0, color="#7a5030", seg=8)
    m.turned([(0, 0), (0.45, 0), (0.75, 0.1), (0.45, 0.06), (0, 0.06)], 0, 1.28, -1.0, color="#ffffff", seg=22)
    m.turned([(0.2, 0), (0.18, 0.5), (0.22, 0.55), (0, 0.5)], 0.1, 1.42, -0.9, color="#5a3a22", seg=10)
    m.part("sphere", 0.1, 1.46, -1.2, r=0.2, rx=0.18, ry=0.14, rz=0.38, seg=10, color="#5a3a22")
    for s in (-1, 1):
        m.bar((s * 1.0, 1.32, -1.3), (s * 1.0, 1.32, -0.7), 0.05, "#d8dce0", seg=5)


@model(V, "a machine with cold drinks behind glass, somebody who crawled as far as this", "lamp=1")
def own_thirst(m):
    m.block(1.9, 3.3, 1.3, x=0.7, z=0.8, corner=0.14, color="#c82a2a", mat="paint")
    m.slab(1.5, 1.9, 0.05, x=0.7, y=2.1, z=0.12, color="#dff4ff", emit=0.7)
    for k in range(4):
        for j in range(3):
            m.cyl(0.11, 0.36, 0.15 + k * 0.36, 1.35 + j * 0.6, 0.06, color=("#30a0e0", "#e0b020", "#50b050")[(k + j) % 3], seg=8)
    m.slab(1.5, 0.4, 0.06, x=0.7, y=0.62, z=0.12, color="#1c1c1e")
    m.text("COLD", 0.7, 3.62, 0.5, 0.55, "#ffffff", emit=0.8, bold=0.1)
    m.slab(2.0, 0.7, 0.2, x=0.7, y=3.62, z=0.62, color="#a01a1a")
    m.light(0.7, 2.2, -0.9, "#d0f0ff", r=0.03)
    with m.at(-0.5, 0.1, -1.1, rot=60):
        m.skeleton(0, 0, 0, 1.9, hip=(0, 0.13, 0.45), neck=(0, 0.26, -0.05), arms=(False, ((0.36, 0.1, -0.28), (0.3, 0.04, -0.6))), legs=(((-0.2, 0.08, 0.86), (-0.16, 0.05, 1.28)), ((0.2, 0.1, 0.84), (0.34, 0.05, 1.2))), look=(0, -30, 0), jaw=0.06)
        with m.group("reach"):
            m.limb((-0.38, 0.38, -0.1), (-0.46, 0.5, -0.7), (-0.4, 0.9, -1.25), 1.9)
    with m.at(-0.5, 0.1, -1.1, rot=60):
        m.move("reach", at=(-0.38, 0.38, -0.1), axis="x", swing=13, period=1.9)
    for k in range(4):   # the way he came
        m.part("sphere", -2.2 - 0.3 * k, 0.05, -1.7 - 0.16 * k, r=0.2, rx=0.24, ry=0.03, rz=0.14, seg=8, color="#a88850")


own("des_checkout", "KEYS IN THE BOX", "own_checkout")
own("des_bonedry", "WATER: 99 MILES", "own_bonedry")
own("des_vulture", "LUNCH TIME", "own_vulture")
own("des_thirst", "LAST DRINKS", "own_thirst")


# --- the refinery ---

@model(V, "an oil can on an altar with a halo, candles, a drop that never falls", "lamp=1")
def own_oiling(m):
    m.block(3.0, 0.4, 2.2, corner=0.1, color="#4a4a4e")
    m.block(2.2, 1.1, 1.4, y=0.4, corner=0.08, color="#6a6a70")
    m.part("loft", 0, 1.45, 0, pts=rect(2.3, 1.5), prof=[(0.03, -0.4), (0.02, 0), (0, 0.08)], corner=0.08, color="#e8e0d0")
    m.turned([(0.62, 0), (0.66, 0.06), (0.62, 0.7), (0.2, 1.3), (0.12, 1.5), (0, 1.5)], 0.2, 1.55, 0.1, color="#c83a20", seg=20, mat="paint")
    m.tube([(0.2, 2.8, 0.1), (-0.3, 3.3, 0.0), (-1.1, 3.5, -0.1)], 0.09, "#c8ccd0", n=3, seg=8, r2=0.04)
    m.tube([(0.75, 1.9, 0.1), (1.25, 2.1, 0.1), (1.15, 2.7, 0.1), (0.5, 2.7, 0.1)], 0.07, "#c83a20", n=3, seg=6)
    m.part("sphere", -1.14, 3.24, -0.1, r=0.1, rx=0.09, ry=0.17, rz=0.09, seg=8, color="#141210", mat="paint")
    with m.group("halo"):
        m.part("ring", 0.2, 3.55, 0.1, r=0.62, thick=0.07, seg=26, color="#ffd850", emit=0.95)
    m.move("halo", dir=(0, 1, 0), nod=0.09, period=2.4)
    for s in (-1, 1):
        m.cyl(0.12, 0.7, s * 0.95, 1.53, -0.4, color="#f4ecd8", seg=9)
        m.part("cone", s * 0.95, 2.4, -0.4, pitch=90, r=0.09, len=0.34, seg=6, color="#ffb040", emit=0.95)
        m.tube([(s * 0.3, 0.05, 1.3), (s * 1.5, 1.8, 1.4), (s * 0.9, 3.0, 1.35)], 0.05, "#c8a040", n=3, seg=5)
    m.light(0, 2.7, -1.0, "#ffc870", r=0.03)


@model(V, "a pipe that tied itself in a knot and goes off now and then", "lamp=1")
def own_knot(m):
    for s in (-1, 1):
        m.block(0.9, 0.4, 0.9, x=s * 1.8, corner=0.06, color="#6a6862")
        m.disc(0.5, 0.16, x=s * 1.8, y=0.5, color="#5a5e62", seg=14)
    pts = [(-1.8, 0.4, 0), (-1.8, 1.6, 0), (-0.9, 2.4, -0.2), (0.5, 2.3, -0.4), (0.9, 1.5, 0.1), (0.1, 1.0, 0.5), (-0.7, 1.6, 0.4), (-0.3, 2.7, 0.1), (0.8, 3.0, 0.1), (1.7, 2.2, 0.2), (1.8, 1.4, 0), (1.8, 0.4, 0)]
    m.tube(pts, 0.32, "#c86a2a", n=5, seg=12, mat="metal")
    m.tube([(0.8, 3.0, 0.1), (1.0, 3.5, -0.1), (0.9, 3.9, -0.4)], 0.22, "#8a8e92", n=3, seg=10)
    m.turned([(0.22, 0), (0.5, 0.5), (0.44, 0.5), (0.16, 0.05)], 0.9, 3.8, -0.4, color="#c8a040", seg=16, mat="metal", pitch=-28)
    m.vent("fire", 0.9, 4.2, -0.6, dir=(0, 2.6, -1.2), r=0.5, rate=26, when=(3.0, 3.5, 4.2))
    m.vent("smoke", 0.9, 4.2, -0.6, dir=(0, 1.6, -0.4), r=0.7, rate=10, when=(3.4, 4.1, 4.2))
    m.vent("steam", -0.9, 2.5, -0.5, dir=(-0.4, 0.8, -0.6), r=0.4, rate=5, when=(0.4, 3.0, 4.2))
    with m.group("needle"):
        m.slab(0.05, 0.34, 0.04, x=0.0, y=1.68 + 0.12, z=-0.92, color="#c82018")
    m.disc(0.46, 0.12, x=0.0, y=1.68, z=-0.8, pitch=90, color="#f4f0e2", seg=18, emit=0.3)
    m.part("ring", 0.0, 1.68, -0.84, pitch=90, r=0.46, thick=0.07, seg=18, color="#c8a040")
    m.move("needle", at=(0, 1.68, -0.92), axis="z", turn=[(0, 100), (2.8, -100), (3.0, -118), (3.4, 60), (4.2, 100)])


@model(V, "an urn on a stove, a chef of bones who tastes", "lamp=1")
def own_cremation(m):
    m.block(2.0, 1.4, 1.6, x=-0.5, z=0.3, corner=0.1, color="#26262a", mat="paint")
    m.slab(1.4, 0.7, 0.06, x=-0.5, y=0.72, z=-0.53, color="#ff7a20", emit=0.95)
    for k in range(5):
        m.bar((-1.1 + k * 0.3, 0.4, -0.58), (-1.1 + k * 0.3, 1.05, -0.58), 0.035, "#1c1c1e", seg=4)
    for k in range(10):   # the ring of flames
        a = k * 0.628
        m.part("cone", -0.5 + math.cos(a) * 0.55, 1.6, 0.3 + math.sin(a) * 0.55, pitch=90, r=0.09, len=0.36, seg=5, color="#40a0ff" if k % 2 else "#ffb040", emit=0.95)
    m.turned([(0.3, 0), (0.4, 0.06), (0.66, 0.6), (0.6, 1.1), (0.3, 1.35), (0.42, 1.5), (0, 1.5)], -0.5, 1.6, 0.3, color="#8a6ab0", seg=20, mat="paint")
    m.part("ring", -0.5, 2.3, 0.3, r=0.65, thick=0.05, seg=20, color="#e0b040")
    with m.group("lid"):
        m.turned([(0.46, 0), (0.34, 0.16), (0.1, 0.22), (0.12, 0.36), (0, 0.42)], -0.5, 3.12, 0.3, color="#e0b040", seg=16, mat="metal")
    m.move("lid", at=(-0.9, 3.12, 0.3), axis="z", swing=9, period=0.5)
    m.vent("steam", -0.5, 3.3, 0.3, r=0.6, rate=5)
    m.vent("glow", -0.5, 0.8, -1.4, r=6.0, color="#ff8a30")
    m.skeleton(1.3, 0, 0.0, 1.75, rot=50, arms=(None, False), look=(0, 6, 0))
    m.turned([(0.24, 0), (0.24, 0.3), (0.42, 0.55), (0.36, 0.85), (0, 0.92)], 1.3, 1.78 * 1.75, 0.02, color="#ffffff", seg=16)
    with m.group("spoon"):
        m.limb((1.45, 2.42, -0.27), (1.1, 1.95, -0.8), (0.5, 2.4, -0.7), 1.75)
        m.tube([(0.7, 2.3, -0.74), (0.2, 2.9, -0.4), (-0.3, 3.5, 0.1)], 0.045, "#d8dce0", seg=5)
    m.move("spoon", at=(1.1, 1.95, -0.8), axis="y", swing=10, period=2.0)


@model(V, "a match as long as a lamp post, burning, its box beside it", "lamp=1")
def own_match(m):
    with m.at(-0.3, 0, 0, roll=-14):
        m.block(0.3, 3.6, 0.3, corner=0.02, edge=0.01, color="#e0c088")
        m.block(0.29, 0.9, 0.29, y=3.1, corner=0.02, edge=0.01, color="#2a2018")
        m.part("sphere", 0, 4.1, 0, r=0.3, rx=0.27, ry=0.36, rz=0.27, seg=12, color="#ff5a20", emit=0.9)
    m.vent("fire", 0.72, 4.2, 0, dir=(0, 2.4, 0), r=0.6, rate=16)
    m.vent("glow", 0.7, 4.0, -0.6, r=10.0, color="#ffa040")
    with m.at(1.0, 0, -0.9, rot=-24):
        m.block(2.3, 0.75, 1.3, corner=0.02, edge=0.02, color="#d8a030")
        m.slab(2.32, 0.4, 1.0, y=0.42, color="#7a3a20")
        m.text("GRAVES", 0, 0.78, 0.0, 0.5, "#a81a1a", face="top", bold=0.1)
        m.slab(0.9, 0.5, 1.1, x=1.4, y=0.36, color="#e8dcc0")
        for k in range(5):
            m.bar((1.25, 0.66, -0.4 + k * 0.2), (2.1, 0.66, -0.4 + k * 0.2), 0.05, "#e0c088", seg=4)
            m.ball(0.09, 2.1, 0.66, -0.4 + k * 0.2, color="#c82a20", seg=6)
    for x, z, a in ((-1.6, -0.8, 30), (-1.1, 0.9, 120)):   # burnt ones
        with m.at(x, 0.08, z, rot=a):
            m.slab(1.2, 0.09, 0.09, color="#2a2420")
            m.ball(0.09, 0.6, 0, 0, color="#141210", seg=6)


own("ref_oelung", "OIL AND PRAY", "own_oiling")
own("ref_rohr", "STAND BACK", "own_knot")
own("ref_feuer", "WELL DONE", "own_cremation")
own("ref_fackel", "NO NAKED FLAMES", "own_match")


# --- the swamp ---

@model(V, "one of the bog's own, up to the waist, arms out: he goes down and comes up again")
def own_bogbody(m):
    r = random.Random(7)
    o = [(math.cos(k * 0.449) * 2.0 * r.uniform(0.86, 1.1), math.sin(k * 0.449) * 1.6 * r.uniform(0.86, 1.1)) for k in range(14)]
    m.part("loft", 0, 0.02, 0, pts=[(a * 1.15, b * 1.15) for a, b in o], prof=[(0, 0), (-0.2, 0.2)], color="#5a5030")
    m.part("loft", 0, 0.12, 0, pts=o, prof=[(0, 0), (0, 0.1)], color="#2c2416", mat="paint")
    B = "#a8824e"
    with m.group("body"):
        m.skeleton(0, -1.5, 0.2, 2.3, legs=(False, False), arms=(((-0.4, 1.5, -0.3), (-0.36, 1.66, -0.75)), ((0.42, 1.46, -0.3), (0.3, 1.7, -0.72))), look=(0, -8, 10), color=B, eyes="#90ff70", jaw=0.07)
        m.part("leaves", 0.1, 2.72, 0.2, rx=0.42, ry=0.2, rz=0.44, size=0.18, n=36, color="#6a7a3a", col2="#4a5228")
        for s in (-1, 1):
            m.tube([(s * 0.5, 1.7, 0.2), (s * 0.6, 1.0, 0.1), (s * 0.55, 0.4, 0.0)], 0.12, "#5a6a34", seg=5, r2=0.03)
    m.move("body", dir=(0, 1, 0), slide=[(0, 0), (2.5, -0.2), (5.0, -2.3), (7.0, -2.3), (8.5, 0), (10, 0)])
    m.vent("bubble", 0.3, 0.24, -0.2, r=0.4, rate=9, color="#7a7a4a", when=(4.4, 7.6, 10))
    for x, z in ((-2.0, 0.7), (1.9, 0.9), (1.7, -1.0)):
        for k in range(4):
            m.tube([(x + 0.1 * k, 0, z), (x + 0.16 * k - 0.1, 1.2 + 0.2 * k, z + 0.1), (x + 0.3 * k - 0.3, 1.7 + 0.2 * k, z)], 0.04, "#7a8a44", seg=4, r2=0.015)
        m.cyl(0.08, 0.4, x + 0.1, 1.3, z + 0.1, color="#5a3a20", seg=6)


@model(V, "a gravestone with a snorkel, a duck that swims round it")
def own_watery(m):
    m.turned([(2.1, 0), (2.1, 0.2), (1.9, 0.28), (1.85, 0.16), (0, 0.16)], color="#6a6448", seg=24)
    m.disc(1.9, 0.06, y=0.2, color="#2a5a50", seg=24, mat="paint")
    tomb(m, 0, 0.1, 0.4, 1.7, 2.3, color="#7a8a7c", words="GLUB", roll=-7, size=0.42)
    m.tube([(0.8, 0.9, 0.1), (1.05, 1.9, 0.1), (1.05, 3.1, 0.1), (0.9, 3.35, 0.1), (0.65, 3.25, 0.1)], 0.1, "#f07a20", n=3, seg=8)
    m.part("loft", 0.1, 2.06, 0.12, pitch=-90, roll=-7, pts=[(-0.62, -0.26), (0.62, -0.26), (0.62, 0.26), (-0.62, 0.26)], prof=[(0, 0), (0, 0.16)], corner=0.2, color="#20a8d0", mat="glass")
    m.part("leaves", -0.8, 0.5, 0.2, rx=0.5, ry=0.35, rz=0.3, size=0.16, n=40, color="#4a7a3a", col2="#2c4c26")
    m.move("duck", path=[(math.cos(k * 0.5236) * 1.4, 0.26, 0.1 + math.sin(k * 0.5236) * 1.3) for k in range(12)], v=0.9, flat=1)
    with m.group("duck"):
        m.part("sphere", 0, 0.2, 0.05, r=0.3, rx=0.32, ry=0.26, rz=0.44, seg=14, color="#ffd020", mat="paint")
        m.part("cone", 0, 0.34, 0.5, rot=180, pitch=30, r=0.16, len=0.3, seg=8, color="#ffd020")
        m.ball(0.23, 0, 0.6, -0.22, color="#ffd020", seg=12, mat="paint")
        m.part("sphere", 0, 0.56, -0.46, r=0.1, rx=0.12, ry=0.05, rz=0.12, seg=8, color="#f07a20")
        for s in (-1, 1):
            m.ball(0.04, s * 0.12, 0.68, -0.4, color="#101010", seg=5)
    m.vent("bubble", 0.5, 0.24, -0.4, r=0.25, rate=5)


@model(V, "a lantern on a crook, lights that go round it and call", "lamp=1")
def own_wisps(m):
    m.mound(1.4, 0.35, 0, 0.3, "#4a4a2c", seed=12)
    m.tube([(0.9, 0, 0.6), (0.8, 2.2, 0.6), (0.7, 3.8, 0.5), (0.1, 4.3, 0.3), (-0.4, 4.0, 0.2)], 0.11, "#5a4630", n=4, seg=7)
    m.bar((-0.4, 4.0, 0.2), (-0.4, 3.5, 0.2), 0.02, "#2a2420", seg=3)
    m.turned([(0, 0), (0.3, 0), (0.36, 0.12), (0.32, 0.7), (0.12, 0.9), (0, 0.92)], -0.4, 2.6, 0.2, color="#60d890", seg=10, emit=0.7)
    m.turned([(0.38, 0), (0.38, 0.08), (0, 0.1)], -0.4, 2.54, 0.2, color="#2a2420", seg=10)
    m.light(-0.4, 2.8, -1.6, "#50b070", r=0.03)
    for i, (r_, y, v_) in enumerate(((1.5, 1.2, 1.7), (1.1, 2.0, -1.4), (1.8, 2.9, 1.2))):
        pts = [(-0.2 + math.cos(k * 0.449) * r_, y + 0.35 * math.sin(k * 0.898 + i), 0.0 + math.sin(k * 0.449) * r_) for k in range(14)]
        m.move("wisp%d" % i, path=pts if v_ > 0 else pts[::-1], v=abs(v_), flat=1, first=2.0 * i)
        with m.group("wisp%d" % i):
            for q, (s, c) in enumerate(((0.27, "#90f8b0"), (0.2, "#48d080"), (0.14, "#30b068"), (0.09, "#208a50"))):   # a light and its tail
                m.ball(s, 0, 0.05 * q, 0.34 * q, color=c, seg=10, emit=0.7 - 0.1 * q)
    m.skeleton(-1.4, 0, -0.4, 1.3, rot=-60, hip=(0, 0.14, 0), neck=(0, 0.62, 0.1), legs=(((-0.2, 0.3, -0.36), (-0.2, 0.03, -0.66)), ((0.2, 0.12, -0.42), (0.2, 0.03, -0.84))), look=(0, -30, 0))


@model(V, "a crocodile in tears: a handkerchief, a puddle, tissues")
def own_croctears(m):
    m.part("loft", 0, 0.02, -0.5, pts=[(-1.9, -0.7), (0.4, -1.1), (1.8, -0.3), (1.2, 0.8), (-1.2, 0.9)], prof=[(0, 0), (0, 0.06)], corner=0.4, color="#3a8aa8", mat="paint")
    m.part("shell", 0.1, 0.1, 0.5, rot=-62, pitch=8, of="gator_body", sx=1.35, sy=1.7, sz=1.2, keep=0.7)
    for s in (-1, 1):   # tears
        for k in range(2):
            n = "tear%d%d" % (s > 0, k)
            with m.group(n):
                m.part("sphere", -1.15 + 0.12 * s, 1.35, -0.16 + 0.35 * s, r=0.14, rx=0.13, ry=0.19, rz=0.13, seg=9, color="#70d0f0", emit=0.4, mat="paint")
            m.move(n, dir=(0, 1, 0), slide=[(0, 0), (0.25, 0.1), (0.9, -1.25), (1.0, -1.25)], show=[(0, 0.9)], phase=0.5 * k + 0.22 * (s > 0))
    m.part("band", pts=[(-1.9, 0.9, 0.5), (-1.7, 1.2, 0.2), (-1.5, 0.95, -0.1), (-1.6, 0.6, -0.4)], w=0.9, side="0.8,0.2,0.5", n=4, color="#f4f0ff")
    m.block(0.9, 0.55, 0.6, x=1.6, y=0.02, z=-0.9, rot=20, corner=0.05, color="#e86a9a", mat="paint")
    m.part("bag", 1.6, 0.6, -0.9, w=0.4, h=0.4, d=0.3, full=0.4, seg=6, creases=0.7, color="#ffffff")
    for x, z in ((0.9, -1.5), (-0.4, -1.6), (2.2, -0.1), (-1.9, -1.0)):
        m.part("bag", x, 0.05, z, rot=x * 50, w=0.4, h=0.26, d=0.36, full=0.6, seg=6, creases=0.9, color="#f4f4f8")
    tomb(m, 1.0, 0, 1.5, 1.2, 1.4, words="LUNCH", size=0.2)


own("swp_moor", "KEEP SINKING", "own_bogbody")
own("swp_grab", "OUT OF DEPTH", "own_watery")
own("swp_irrlicht", "FOLLOW THE LIGHT", "own_wisps")
own("swp_gator", "SEE YOU LATER", "own_croctears")
