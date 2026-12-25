"""The vehicles by the road (docs/DESIGN.md "Round parts and shells"): writes tools/cars3d/specs/props.json and builds each with
make_car.py (Blender, on the processor) into assets/props/shell_<name>.glb. The models in data/models use them as a part
(part shell of=shell_sedan color=... rust=... dent=...): parked, burnt out, flattened in a stack, sunk in a pool.

Usage: python tools/cars3d/props.py [NAME-PREFIX] [--specs-only] [--draft] [--workers 4]
"""
import concurrent.futures, glob, json, math, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
BLENDER = sorted(glob.glob("C:/Program Files/Blender Foundation/Blender */blender.exe"))[-1]
SPEC = {}

def part(kind, x, y, z, mat, c=None, m=False, **k): return dict(kind=kind, at=[x, y, z], mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def box(x, y, z, w, h, d, mat, c=None, m=False, **k): return part("box", x, y, z, mat, c, m, size=[w, h, d], **k)
def cyl(x, y, z, r, h, mat, c=None, axis="y", m=False, **k): return part("cyl", x, y, z, mat, c, m, r=r, h=h, axis=axis, **k)
def lathe(x, y, z, prof, mat, c=None, axis="z", m=False, seg=18, **k): return part("lathe", x, y, z, mat, c, m, profile=prof, axis=axis, seg=seg, **k)
def tube(pts, r, mat, c=None, m=False, sides=6): return dict(kind="tube", pts=pts, r=r, sides=sides, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}))
def bar(y, h, d, pts, mat, c=None): return dict(kind="bar", y=y, h=h, d=d, pts=pts, mat=mat, **({"color": c} if c else {}))

def wheel(x, z, r, w, rim="#8a8e94", kind="cap", m=True, seg=20):
    """A standing wheel, its outer face towards +x (mirrored for the other side)."""
    o = w / 2
    q = [lathe(x, r, z, [(r * .62, o - .03), (r * .66, o), (r * .9, o + .004), (r * .985, o - .02), (r, o - .05), (r, -o + .05), (r * .97, -o + .01), (r * .6, -o), (0, -o)], "rubber", axis="x", m=m, seg=seg)]
    if kind == "cap":      # a pressed steel wheel with its cap
        q.append(lathe(x, r, z, [(r * .64, o - .012), (r * .6, o - .004), (r * .54, o - .05), (r * .34, o - .035), (r * .3, o - .005), (r * .12, o + .012), (0, o + .014)], "metal", rim, "x", m, seg))
    if kind == "alloy":    # five spokes over a dark well
        q.append(lathe(x, r, z, [(r * .655, o - .004), (r * .6, o + .002), (r * .575, o - .03)], "metal", rim, "x", m, seg))
        q.append(lathe(x, r, z, [(r * .6, o - .035), (0, o - .035)], "trim", "#17181a", "x", m, seg))
        for k in range(5):
            a = math.radians(72 * k + 18); q.append(box(x + o - .014, r + r * .31 * math.sin(a), z + r * .31 * math.cos(a), .022, r * .56, r * .16, "metal", rim, m, pitch=90 - math.degrees(a), bevel=0.0))
        q.append(lathe(x, r, z, [(r * .15, o - .01), (r * .13, o + .006), (0, o + .008)], "metal", rim, "x", m, 10))
    if kind == "truck":    # a dished disc with its nuts' ring
        q.append(lathe(x, r, z, [(r * .64, o - .01), (r * .6, o), (r * .55, o - .1), (r * .36, o - .13), (r * .3, o - .03), (r * .22, o + .02), (0, o + .03)], "metal", rim, "x", m, seg))
    if kind == "dual":     # the outer of two: its disc lies deep
        q.append(lathe(x, r, z, [(r * .64, o - .01), (r * .6, o), (r * .55, o - .16), (r * .28, o - .19), (r * .24, o - .1), (0, o - .08)], "metal", rim, "x", m, seg))
        q.append(lathe(x - w * 1.12, r, z, [(r * .6, o - .03), (r * .98, o - .03), (r, o - .06), (r, -o + .06), (r * .97, -o + .01), (0, -o)], "rubber", axis="x", m=m, seg=seg))
    return q

def mod(bottom, belt, top, green, **k):
    b = dict(style="modern", bottom=bottom, belt=belt, top=top, green=green, n_low=4.8, n_up=4.8, tuck=.12, corner_front=.34, inset_front=.15, corner_rear=.28, inset_rear=.12, rings=22, sections=24, subsurf=0, smooth=42)
    b.update(k); return b

def face(L, W, lo, hi, tail_lo, tail_hi, grille=True, lamps="#d4dade", bump="trim", bump_c="#26272b", plate="#e4dfcc"):
    """Lamps, grille, bumpers, plates and door handles' worth of small things, for a car L long and W wide."""
    f, r, x = -L / 2, L / 2, W / 2
    p = [box(x - .33, hi - .045, f + .055, .34, .11, .1, "lens", lamps, True, yaw=-16, bevel=.02), box(x - .33, hi - .045, f + .075, .38, .15, .1, "trim", "#1a1b1e", True, yaw=-16, bevel=.02)]
    p += [box(x - .27, tail_hi - .06, r - .045, .36, .14, .11, "lens_red", "#a01c16", True, yaw=19, bevel=.02), box(x - .52, tail_hi - .06, r - .008, .13, .11, .05, "lens", "#b8bcc0", True, yaw=5, bevel=.01)]
    if grille:
        p.append(box(0, hi - .06, f + .02, W - 1.06, .1, .05, "trim", "#141517", bevel=.01))
        p += [box(0, hi - .085 + .025 * k, f - .004, W - 1.1, .008, .012, "chrome", "#b8bcc2", bevel=0) for k in range(3)]
    p += [bar(lo + .1, .15, .1, [(-x + .06, f + .42), (-x + .1, f + .12), (-.42, f - .015), (.42, f - .015), (x - .1, f + .12), (x - .06, f + .42)], bump, bump_c)]
    p += [bar(tail_lo + .12, .16, .1, [(-x + .05, r - .36), (-x + .1, r - .1), (-.45, r + .015), (.45, r + .015), (x - .1, r - .1), (x - .05, r - .36)], bump, bump_c)]
    p += [box(0, lo + .1, f - .07, .5, .11, .012, "plate", plate, bevel=0), box(0, tail_lo + .29, r + .004, .5, .11, .02, "plate", plate, bevel=0)]
    return p

def trimmings(x, belt, zs, mz, my, wiper=None, c="#1c1d20"):
    """Door handles at zs, mirrors at mz, wipers."""
    p = [box(x, belt - .1, z, .03, .025, .13, "trim", c, True, bevel=.008) for z in zs]
    p += [box(x + .07, my, mz, .15, .1, .07, "trim", c, True, bevel=.025), box(x - .02, my - .04, mz, .1, .03, .04, "trim", c, True, bevel=0)]
    if wiper:
        y, z, t = wiper
        p += [tube([[-.05 + a, y, z], [-.42 + a, y + .05, z + .1]], .007, "trim", c, sides=4) for a in (0, .5)]
    return p

def shell(name, L, W, wheels, body, glass, parts, **k):
    SPEC["shell_" + name] = dict(seed=5, len=L, wid=W, wheels=wheels, body=body, paint=k.pop("paint", {"body": "paint0", "roof": "paint0", "lips": "trim", "lips_color": "#1a1b1e"}), parts=parts, standing=True, ao=k.pop("ao", 28), **({"glass": glass} if glass else {}), **k)

G = {"sill": .08, "side": 42, "pillar_lo": 36, "pillar_hi": 50, "frame": .06, "color": "#161d26"}

# ---------------------------------------------------------------------------------------------------------- the cars
shell("sedan", 4.5, 1.78, dict(r=.33, w=.21, x=.8, z=[-1.4, 1.36], gap=.05),
      mod([[-2.25, .3], [-2.05, .23], [-1.6, .21], [1.6, .21], [2.05, .26], [2.25, .34]], [[-2.25, .66], [-1.98, .77], [-1.0, .86], [0, .9], [1.25, .945], [2.0, .95], [2.25, .91]],
          [[-2.25, .74], [-2.14, .83], [-1.68, .9], [-1.05, .965], [-.55, 1.22], [-.2, 1.39], [.1, 1.44], [.6, 1.44], [.92, 1.38], [1.28, 1.2], [1.58, 1.06], [1.9, 1.015], [2.16, 1.0], [2.25, .95]],
          [[-2.25, 0], [-1.1, .02], [-.75, .16], [-.3, .24], [.6, .24], [1.15, .18], [1.5, .04], [2.25, 0]]),
      {**G, "from": -1.04, "to": 1.56, "roof": [-.25, .8], "b": .3, "frame_rear": .2},
      face(4.5, 1.78, .24, .74, .27, .92) + trimmings(.885, .9, [.12, 1.02], -.72, 1.0, (.99, -1.0, 0)) + wheel(.8, -1.4, .33, .21) + wheel(.8, 1.36, .33, .21) + [cyl(-.5, .24, 2.24, .03, .12, "metal", "#8a8c90", "z"), box(0, 1.455, .55, .03, .04, .12, "trim", bevel=.01)],
      shutlines={"z": [-.78, .3, 1.2], "y": [.3, .9], "color": "#15161a"})

shell("hatch", 3.85, 1.7, dict(r=.31, w=.2, x=.76, z=[-1.2, 1.2], gap=.045),
      mod([[-1.925, .31], [-1.76, .25], [1.66, .25], [1.925, .34]], [[-1.925, .7], [-1.66, .8], [-.95, .885], [0, .92], [1.35, .95], [1.925, .92]],
          [[-1.925, .8], [-1.84, .885], [-1.45, .955], [-1.0, 1.0], [-.64, 1.24], [-.3, 1.43], [0, 1.5], [.95, 1.49], [1.35, 1.42], [1.66, 1.23], [1.84, 1.07], [1.925, .97]],
          [[-1.925, 0], [-1.1, .02], [-.74, .14], [-.3, .21], [1.2, .21], [1.65, .12], [1.925, .05]], corner_front=.42, inset_front=.19),
      {**G, "from": -1.0, "to": 1.85, "roof": [-.25, 1.18], "b": .42, "frame_rear": .22},
      face(3.85, 1.7, .27, .79, .29, .93) + trimmings(.845, .92, [.22], -.66, 1.02, (1.03, -.96, 0)) + wheel(.76, -1.2, .31, .2, "#a4a8ae", "alloy") + wheel(.76, 1.2, .31, .2, "#a4a8ae", "alloy") + [box(0, 1.465, 1.4, 1.1, .025, .2, "trim", bevel=.01)],
      shutlines={"z": [-.76, .42], "y": [.32, .92], "color": "#15161a"})

shell("wagon", 4.7, 1.82, dict(r=.35, w=.22, x=.82, z=[-1.45, 1.4], gap=.05),
      mod([[-2.35, .34], [-2.15, .27], [2.15, .27], [2.35, .36]], [[-2.35, .72], [-2.05, .84], [-1.1, .93], [0, .97], [2.05, 1.0], [2.35, .97]],
          [[-2.35, .82], [-2.24, .92], [-1.75, .99], [-1.12, 1.05], [-.68, 1.3], [-.32, 1.49], [0, 1.56], [.9, 1.57], [1.75, 1.54], [2.05, 1.45], [2.25, 1.22], [2.35, 1.03]],
          [[-2.35, 0], [-1.15, .02], [-.78, .15], [-.35, .21], [1.7, .2], [2.15, .11], [2.35, .05]], corner_rear=.22, inset_rear=.09),
      {**G, "from": -1.1, "to": 2.28, "roof": [-.3, 1.74], "b": .32, "frame_rear": .2},
      face(4.7, 1.82, .29, .83, .3, .97) + trimmings(.905, .97, [.14, 1.06], -.76, 1.08, (1.08, -1.04, 0)) + wheel(.82, -1.45, .35, .22, "#6e7278", "alloy") + wheel(.82, 1.4, .35, .22, "#6e7278", "alloy")
      + [tube([[.62, 1.55, -.05], [.62, 1.62, .1], [.62, 1.625, 1.4], [.62, 1.56, 1.6]], .016, "chrome", "#a8acb2", True)],
      shutlines={"z": [-.82, .32, 1.32], "y": [.36, .97], "color": "#15161a"}, regions=[{"mat": "trim", "color": "#202226", "z": [-2.4, 2.4], "y": [.2, .42]}])

shell("van", 5.3, 2.0, dict(r=.36, w=.23, x=.88, z=[-1.72, 1.62], gap=.05),
      mod([[-2.65, .36], [-2.5, .29], [2.5, .29], [2.65, .36]], [[-2.65, .84], [-2.4, .98], [-2.0, 1.1], [-1.4, 1.17], [2.65, 1.2]],
          [[-2.65, .98], [-2.55, 1.1], [-2.2, 1.22], [-1.92, 1.36], [-1.5, 1.78], [-1.15, 2.12], [-.85, 2.27], [-.35, 2.33], [2.35, 2.35], [2.58, 2.3], [2.65, 2.16]],
          [[-2.65, 0], [-1.95, .02], [-1.5, .08], [-1.1, .1], [2.45, .1], [2.65, .09]], n_low=5.2, n_up=[[-1.3, 5.0], [.2, 6.5]], tuck=.06, corner_front=.4, inset_front=.19, corner_rear=.12, inset_rear=.05),
      {**G, "from": -1.9, "to": -.58, "roof": [-1.08, 9], "b": -5, "side": 35, "pillar_lo": 31, "pillar_hi": 48, "frame": .07},
      face(5.3, 2.0, .32, .98, .33, 1.18) + trimmings(1.0, 1.12, [-.72], -1.62, 1.36, (1.33, -1.94, 0)) + wheel(.88, -1.72, .36, .23, "#9a9ea4") + wheel(.88, 1.62, .36, .23, "#9a9ea4")
      + [box(0, 1.45, 2.655, .012, 1.5, .012, "shut", "#15161a", bevel=0), box(.44, 1.74, 2.655, .6, .46, .03, "glass", "#161d26", True, bevel=.012), box(.1, 1.22, 2.67, .03, .16, .03, "trim", None, bevel=.008),
         box(1.0, 1.72, .85, .012, .025, 2.1, "trim", "#1a1b1e", True, bevel=0), tube([[.86, 2.33, -.6], [.86, 2.33, 2.3]], .014, "trim", None, True)],
      shutlines={"z": [-1.5, -.5, .72], "y": [.4, 1.2], "color": "#15161a"}, regions=[{"mat": "trim", "color": "#222428", "z": [-2.8, 2.8], "y": [.2, .46]}])

shell("hearse", 5.9, 1.95, dict(r=.36, w=.22, x=.88, z=[-1.95, 1.8], gap=.045),
      mod([[-2.95, .28], [-2.78, .22], [-2.4, .2], [2.4, .2], [2.78, .24], [2.95, .32]], [[-2.95, .7], [-2.62, .82], [-1.65, .9], [0, .94], [2.6, .96], [2.95, .94]],
          [[-2.95, .8], [-2.84, .9], [-2.4, .95], [-1.62, .99], [-1.25, 1.18], [-.88, 1.38], [-.6, 1.45], [.2, 1.48], [1.6, 1.5], [2.62, 1.5], [2.86, 1.44], [2.95, 1.28]],
          [[-2.95, 0], [-1.65, .02], [-1.25, .12], [-.72, .17], [2.68, .17], [2.95, .1]], n_low=5, n_up=5, tuck=.1, corner_rear=.18, inset_rear=.07, rings=26),
      {**G, "from": -1.6, "to": 2.88, "roof": [-.74, 2.6], "b": .12, "side": 44},
      face(5.9, 1.95, .23, .78, .26, .96, bump="chrome", bump_c="#c0c4ca") + trimmings(.97, .94, [-.08, .9], -1.22, 1.06, (1.02, -1.56, 0)) + wheel(.88, -1.95, .36, .22, "#c8ccd2") + wheel(.88, 1.8, .36, .22, "#c8ccd2")
      + [tube([[.7, 1.48, .1], [.7, 1.56, .25], [.7, 1.57, 2.3], [.7, 1.5, 2.45]], .018, "brass", "#c8a24a", True), tube([[.93, 1.02, 1.55], [.945, 1.16, 1.75], [.93, 1.3, 1.95], [.9, 1.36, 2.15]], .016, "brass", "#c8a24a", True),
         box(0, 1.0, 1.35, .72, .3, 2.1, "wood", "#4a2c1a", bevel=.05), box(0, .83, 1.35, 1.5, .04, 2.7, "cloth", "#5a1a22", bevel=0)],
      shutlines={"z": [-1.3, -.1, 1.0], "y": [.3, .94], "color": "#08090a"})

# What the scrap press leaves: the sedan with few faces, for stacks and bales.
flat = json.loads(json.dumps(SPEC["shell_sedan"]))
flat["body"].update(rings=13, sections=16); flat["ao"] = 16
flat["parts"] = [p for p in flat["parts"] if p["mat"] in ("lens_red", "lens")] + [box(0, .3, z, 1.5, .13, .12, "trim", "#26272b", bevel=0) for z in (-2.24, 2.24)] + [p for z in (-1.4, 1.36) for p in wheel(.8, z, .33, .21, seg=9)]
for p in flat["parts"]:
    if p["kind"] == "box": p["bevel"] = 0
SPEC["shell_flat"] = flat

# ------------------------------------------------------------------------------------- the bus: a school bus with a bonnet
def bus():
    W = 2.5; zs = [-3.05 + 1.03 * k for k in range(9)]
    p = face(11.0, 2.2, .55, 1.32, .5, 1.35, grille=False, bump="trim", bump_c="#1a1a1c")
    p += [box(0, 1.22, -5.49, 1.1, .62, .06, "trim", "#141517", bevel=.02)] + [box(0, 1.0 + .11 * k, -5.53, 1.06, .03, .03, "chrome", "#9a9ea4", bevel=0) for k in range(5)]
    for z in (-2.6, 5.45): p += [box(x, 2.92, z + (.02 if z > 0 else -.12), .2, .16, .1, "lens_red", "#a82018", True, bevel=.03) for x in (.95,)]
    p += [box(0, 2.72, 5.5, 1.3, .2, .02, "sign", "#17181a", bevel=0), box(0, 2.86, -2.7, 1.3, .2, .05, "sign", "#17181a", bevel=0)]
    p += [box(W / 2 + .012, y, 1.35, .02, .07, 8.0, "trim", "#17181a", True, bevel=0) for y in (1.0, 1.42)]
    p += [box(W / 2 + .04, 1.32, -2.4, .1, .3, .05, "trim", None, True, bevel=.01), tube([[W / 2, 2.55, -2.72], [W / 2 + .3, 2.5, -2.95], [W / 2 + .3, 2.05, -2.95], [W / 2, 1.95, -2.72]], .018, "trim", None, True), box(W / 2 + .3, 2.2, -2.97, .2, .36, .05, "trim", None, True, bevel=.02)]
    p += [cyl(0, 3.0, 1.0 + 3.2 * k, .34, .09, "trim", "#8a8476") for k in (0, 1)]
    p += wheel(1.02, -3.95, .48, .28, "#9a9a98", "truck") + wheel(1.04, 2.9, .48, .27, "#9a9a98", "dual")
    shell("bus", 11.0, W, dict(r=.48, w=.3, x=1.02, z=[-3.95, 2.9], gap=.07, **{"in": .5}),
          mod([[-5.5, .55], [-5.3, .45], [5.3, .5], [5.5, .6]], [[-5.5, 1.2], [-5.2, 1.36], [-3.3, 1.46], [-2.75, 1.5], [5.5, 1.5]],
              [[-5.5, 1.36], [-5.35, 1.55], [-4.6, 1.72], [-3.2, 1.86], [-3.02, 2.0], [-2.72, 2.75], [-2.55, 2.94], [-2.2, 2.98], [5.2, 2.98], [5.42, 2.9], [5.5, 2.72]],
              [[-5.5, 0], [-3.1, .02], [-2.7, .03], [5.5, .03]], n_low=7, n_up=[[-4, 4.5], [-2.6, 6.0], [0, 7.0]], tuck=.02, corner_front=.6, inset_front=.32, corner_rear=.2, inset_rear=.1, rings=30, sections=28,
              wide=[[-5.5, -.16], [-3.6, -.12], [-2.75, 0], [5.5, 0]]),
          {**G, "from": -3.04, "to": -2.66, "roof": [-2.66, 9], "b": -5, "sill": .3, "pillar_hi": 40, "frame": .05}, p, ao=22,
          regions=[{"mat": "glass", "color": "#141b22", "z": [z - .43, z + .43], "y": [1.72, 2.42], "side": .5} for z in zs]
          + [{"mat": "glass", "color": "#141b22", "z": [5.3, 5.6], "y": [1.85, 2.45], "up": -9}][:0])
bus()

# ------------------------------------------------------------------ trucks: a cab over its engine, a frame behind it (the cab's middle at z 0)
def truck(name, tail, axles):
    p = [box(.42, .82, tail / 2 + .2, .1, .22, tail + 1.6, "frame", "#26272b", True, bevel=.01)] + [box(0, .84, z, .78, .12, .1, "frame", "#26272b", bevel=0) for z in (1.4, 2.4, tail - .4)]
    p += face(2.3, 2.44, .42, 1.06, .4, .4, grille=False, bump="paint1", bump_c="#2a2b2f")[:2]
    p += [box(0, .62, -1.12, 2.4, .36, .22, "trim", "#2a2b2f", bevel=.05), box(.86, .64, -1.235, .4, .16, .04, "lens", "#d4dade", True, bevel=.02), box(0, 1.24, -1.16, 1.5, .42, .05, "trim", "#141517", bevel=.03)]
    p += [box(0, 1.1 + .1 * k, -1.195, 1.44, .025, .03, "chrome", "#aeb2b8", bevel=0) for k in range(4)] + [box(0, .6, -1.24, .5, .11, .01, "plate", "#e4dfcc", bevel=0)]
    p += [tube([[1.2, 2.3, -.86], [1.42, 2.32, -1.0], [1.42, 1.62, -1.0], [1.2, 1.6, -.9]], .016, "trim", None, True), box(1.42, 1.98, -1.02, .2, .44, .07, "trim", None, True, bevel=.025)]
    p += [box(1.24, 1.42, .28, .03, .03, .16, "trim", None, True, bevel=.008), box(1.12, .52, .72, .3, .05, .4, "trim", "#2a2b2f", True, bevel=.01), box(1.12, .84, .72, .26, .05, .36, "trim", "#2a2b2f", True, bevel=.01)]
    p += [cyl(1.02, .74, 1.9, .27, .95, "metal", "#a8acb2", "z", True), box(1.02, .74, 1.6, .02, .56, .05, "trim", None, True, bevel=0), box(1.02, .74, 2.2, .02, .56, .05, "trim", None, True, bevel=0)]
    p += [tube([[-.95, .7, 1.25], [-.95, 1.0, 1.28], [-.95, 2.75, 1.28], [-.95, 2.86, 1.4]], .06, "chrome", "#b8bcc2", sides=8), cyl(-.95, 1.6, 1.28, .1, 1.0, "metal", "#8a8e94")]
    p += [box(.96, .62, tail + .02, .34, .13, .05, "lens_red", "#8a1814", True, bevel=.02), box(0, .7, tail + .02, 2.2, .2, .08, "trim", "#26272b", bevel=.02)]
    for x, y in ((.35, 2.89), (.98, 2.84)): p.append(box(x, y, -.66, .12, .07, .08, "lens", "#d8a040", True, bevel=.02))
    p += wheel(1.04, 0.0, .5, .3, "#a8acb2", "truck")
    for z in axles:
        p += wheel(1.06, z, .5, .27, "#a8acb2", "dual")
        p += [part("tube", 0, 0, 0, "trim", "#1c1d20", True, pts=[[1.06, .98, z - .62], [1.06, 1.1, z - .35], [1.06, 1.12, z + .35], [1.06, .98, z + .62]], r=.03, sides=4), box(1.06, 1.12, z, .56, .03, .9, "trim", "#1c1d20", True, bevel=0)]
    shell(name, 2.3, 2.44, dict(r=.5, w=.32, x=1.04, z=[0.0], gap=.09, **{"in": .5}),
          mod([[-1.15, .6], [-1.0, .52], [1.0, .58], [1.15, .64]], [[-1.15, 1.5], [1.15, 1.56]], [[-1.15, 1.72], [-1.12, 1.9], [-1.04, 2.45], [-.9, 2.78], [-.62, 2.9], [.6, 2.92], [1.0, 2.86], [1.15, 2.72]],
              [[-1.15, .02], [-.9, .05], [1.15, .05]], n_low=7, n_up=6.5, tuck=.03, corner_front=.3, inset_front=.13, corner_rear=.14, inset_rear=.05, rings=20, sections=28),
          {**G, "from": -1.14, "to": .42, "roof": [-.94, 9], "b": -5, "sill": .1, "side": 44, "pillar_lo": 40, "pillar_hi": 44, "frame": .06}, p, ao=22,
          shutlines={"z": [-.62, .5], "y": [.8, 1.56], "color": "#15161a"}, regions=[{"mat": "trim", "color": "#2a2b2f", "z": [-2, 2], "y": [.3, .72]}])
truck("truck", 6.6, [4.5, 5.6])
truck("lorry", 5.0, [3.9])

def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    n = int(sys.argv[sys.argv.index("--workers") + 1]) if "--workers" in sys.argv else 4
    pre = args[0] if args and not args[0].isdigit() else ""
    spec = os.path.join(HERE, "specs", "props.json")
    json.dump(SPEC, open(spec, "w", encoding="utf-8", newline="\n"), separators=(",", ":"))
    if "--specs-only" in sys.argv: return
    def build(name):
        out = os.path.join(ROOT, "assets", "props", name + ".glb")
        r = subprocess.run([BLENDER, "-b", "--python-exit-code", "1", "-P", os.path.join(HERE, "make_car.py"), "--", name, "--spec", spec, "--out", out] + (["--draft"] if "--draft" in sys.argv else []), capture_output=True, text=True, creationflags=0x4000 | 0x08000000)
        tri = [l for l in r.stdout.splitlines() if "triangles" in l]
        err = [l for l in (r.stdout + r.stderr).splitlines() if "Error" in l or "error" in l]
        return name, r.returncode, (tri or ["?"])[0] + ("  " + err[-1] if r.returncode and err else "")
    with concurrent.futures.ThreadPoolExecutor(n) as ex:
        for name, code, line in ex.map(build, [k for k in SPEC if pre in k]): print("ok " if code == 0 else "BAD", name, line, flush=True)
main()
