"""The champions' monsters in their stages (docs/DESIGN.md "Monsters in stages"): writes tools/cars3d/specs/bosses.json (every
stage's body and every piece a monster loses), builds them with make_car.py (Blender, on the processor) into assets/cars, and
writes data/models/bosses.txt (their wheels, lamps and the pieces' names for the game).

Usage: python tools/cars3d/bosses.py [NAME-PREFIX] [--specs-only] [--workers 4]
"""
import concurrent.futures, copy, glob, json, math, os, random, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
BLENDER = sorted(glob.glob("C:/Program Files/Blender Foundation/Blender */blender.exe"))[-1]   # the newest installed
SPEC, OUT, MODELS = {}, {}, []
rnd = random.Random(1225)

# ------------------------------------------------------------------------------------------------------------- parts
def box(x, y, z, w, h, d, mat, c=None, m=False, **k): return dict(kind="box", at=[x, y, z], size=[w, h, d], mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def cyl(x, y, z, r, h, mat, c=None, axis="y", m=False, **k): return dict(kind="cyl", at=[x, y, z], r=r, h=h, axis=axis, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def cone(x, y, z, r, l, mat, c=None, m=False, **k): return dict(kind="cone", at=[x, y, z], r=r, len=l, tip="up", mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def ball(x, y, z, r, mat, c=None, m=False): return dict(kind="sphere", at=[x, y, z], r=r, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}))
def tube(pts, r, mat, c=None, m=False, sides=8): return dict(kind="tube", pts=pts, r=r, sides=sides, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}))
def poly(x, y, z, pts, thick, mat, c=None, m=False, **k): return dict(kind="poly", at=[x, y, z], pts=pts, thick=thick, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def lathe(x, y, z, prof, mat, c=None, axis="z", m=False, seg=18, **k): return dict(kind="lathe", at=[x, y, z], profile=prof, axis=axis, seg=seg, mat=mat, **({"color": c} if c else {}), **({"mirror": True} if m else {}), **k)
def tyre(x, y, z, r, t, **k): return dict(kind="tyre", at=[x, y, z], r=r, t=t, mat="rubber", **k)
def lamp(x, y, z, r, c="#fff0d0", m=True): return dict(kind="lamp", at=[x, y, z], r=r, mat="light_head", color=c, mirror=m)
def bar(y, h, d, pts, mat, c=None): return dict(kind="bar", y=y, h=h, d=d, pts=pts, mat=mat, **({"color": c} if c else {}))
def tail(x, y, z): return box(x, y, z, 0.2, 0.1, 0.04, "light_tail", "#ff2414", True, bevel=0.0)
def shift(parts, dx=0, dy=0, dz=0):
    out = copy.deepcopy(parts)
    for p in out:
        if "at" in p: p["at"] = [p["at"][0] + dx, p["at"][1] + dy, p["at"][2] + dz]
        if p["kind"] == "tube": p["pts"] = [[a + dx, b + dy, c + dz] for a, b, c in p["pts"]]
        if p["kind"] == "bar": p["y"] += dy; p["pts"] = [[a + dx, c + dz] for a, c in p["pts"]]
    return out

def monster(name, body, wheels, parts, glass=None, lines="", **k):
    SPEC[name] = dict(seed=k.pop("seed", 7), len=k.pop("len"), wid=k.pop("wid"), wheels=wheels, body=body, paint=k.pop("paint", {"body": "paint0", "roof": "paint0"}), parts=parts, **({"glass": glass} if glass else {}), **k)
    w = wheels; txt = [f"model {name}"]
    for i, z in enumerate(w["draw"] if "draw" in w else w["z"]):
        txt.append(f"  part wheel r={w['r']} w={w['w']} x={w['x']} z={z}" + (" front=1" if i == 0 else "") + f" hub={w.get('hub', 'paint3')}")
    MODELS.append("\n".join(txt) + ("\n" + lines.strip("\n") if lines else "") + "\n")

def piece(name, parts):
    SPEC[name] = dict(seed=3, parts=parts)
    MODELS.append(f"model {name}\n  part box w=0.4 h=0.3 d=0.4 y=0.15 color=#5a5c60\n")

def mod(bottom, belt, top, green, **k):
    b = dict(style="modern", bottom=bottom, belt=belt, top=top, green=green, n_low=5.5, n_up=5.5, tuck=0.05, corner_front=0.25, inset_front=0.1, corner_rear=0.08, inset_rear=0.03, rings=34, sections=24, subsurf=1, smooth=42)
    b.update(k); return b

def stripes(x0, x1, y, z, h, d, n, a="#e0b020", b="#18181a", yaw=0):
    w = (x1 - x0) / n
    return [box(x0 + (k + 0.5) * w, y, z, w, h, d, "warn%d" % (k % 2), a if k % 2 == 0 else b, bevel=0.0) for k in range(n)]

# ------------------------------------------------------------------------------------------- The Scrap Press (Barry)
def plate(z=-2.72):   # its foot at y 0.3
    p = [box(0, 0.78, z, 2.34, 0.92, 0.16, "steel", "#6a6d72", bevel=0.03)]
    for x in (-1.0, -0.5, 0.0, 0.5, 1.0): p.append(box(x, 0.78, z + 0.12, 0.08, 0.86, 0.12, "steel_dark", "#44474c", bevel=0.01))
    p += stripes(-1.17, 1.17, 1.25, z, 0.1, 0.2, 12)
    p += stripes(-1.17, 1.17, 0.31, z, 0.08, 0.2, 12, "#8a1c14", "#5a5c60")
    for x in (0.25, 0.62, 1.0):
        for y in (0.58, 0.98): p.append(cone(x, y, z - 0.24, 0.075, 0.34, "chrome", "#d8dce4", True, pitch=-90))
    p.append(box(0.0, 0.8, z - 0.09, 0.34, 0.5, 0.03, "rust", "#7a4a2a", bevel=0.0))
    return p
def cube(y=1.0, z=1.2):   # a car, cubed
    p, cols = [], ["#a03024", "#c8a828", "#3a6a8a", "#8a8d90", "#6a3a26", "#b8bcc0"]
    for k in range(9):
        w, d = rnd.uniform(1.18, 1.32), rnd.uniform(1.18, 1.34)
        p.append(box(rnd.uniform(-.04, .04), y + 0.05 + k * 0.095, z + rnd.uniform(-.04, .04), w, 0.1, d, "scrap%d" % (k % 6), cols[k % 6], yaw=rnd.uniform(-5, 5), roll=rnd.uniform(-3, 3), bevel=0.02))
    for (x, yy, zz, yaw) in ((0.42, 0.42, -0.66, 10), (-0.35, 0.6, -0.66, -8), (0.0, 0.3, 0.68, 0)): p.append(box(x, y + yy, z + zz, 0.42, 0.14, 0.04, "scrap_glass", "#a8c4c8", yaw=yaw, bevel=0.0))
    p += [tyre(0.35, y + 0.93, z + 0.2, 0.3, 0.1, roll=8), cyl(-0.4, y + 0.95, z - 0.25, 0.05, 0.9, "chrome", "#c8ccd4", "z", yaw=30), tube([[-0.66, y, z - .66], [-0.7, y + .5, z - .4], [-0.62, y + .95, z + .1]], 0.03, "chrome", "#c8ccd4", sides=6)]
    return p
def boom(z=2.15):
    return [box(0.34, 1.35, z, 0.12, 0.8, 0.14, "boom", "#d8a020", True, bevel=0.02), box(0, 1.72, z, 0.86, 0.14, 0.16, "boom", "#d8a020", bevel=0.02), box(0, 1.84, z + 0.34, 0.16, 0.16, 0.95, "boom", "#d8a020", pitch=-18, bevel=0.02),
            cyl(0, 1.98, z + 0.8, 0.1, 0.14, "steel", "#5a5c60", "x"), tube([[0, 1.95, z + 0.86], [0, 1.1, z + 0.88]], 0.018, "steel", "#5a5c60", sides=5), tube([[0, 1.1, z + 0.88], [0.0, 0.98, z + 0.96], [0.0, 0.88, z + 0.9], [0.0, 0.92, z + 0.8]], 0.035, "chrome", "#c8ccd4", sides=6),
            cyl(0, 1.12, z - 0.25, 0.14, 0.5, "steel_dark", "#3a3c40", "x")]
B_body = mod([[-2.4, .55], [-2.2, .4], [2.2, .42], [2.4, .52]], [[-2.4, .92], [-2.1, 1.02], [-1.2, 1.1], [.1, 1.12], [.3, 1.0], [.45, .92], [2.4, .92]],
             [[-2.4, .98], [-2.3, 1.1], [-2.0, 1.16], [-1.25, 1.2], [-1.0, 1.52], [-.8, 1.78], [-.6, 1.83], [.02, 1.82], [.14, 1.72], [.22, 1.35], [.32, 1.0], [.45, .95], [2.4, .95]],
             [[-2.4, 0], [-1.25, .02], [-.95, .09], [.1, .1], [.3, .02], [.45, 0], [2.4, 0]])
B_wheels = dict(r=.44, w=.32, x=.93, z=[-1.5, 1.5], gap=.06, hub="paint3")
B_glass = {"from": -1.25, "to": .22, "roof": [-.76, .1], "b": 3.0, "sill": .1, "side": 44, "pillar_lo": 36, "pillar_hi": 50, "frame": .07, "color": "#141c26"}
def crusher(stage):
    p = [box(0, 1.0, 1.4, 1.86, 0.08, 1.95, "deck", "#3a3c40", bevel=0.01)] + [box(0, 1.05, .6 + k * .2, 1.8, 0.02, 0.05, "deck_rib", "#55585c", bevel=0) for k in range(9)]
    p += [box(.93, 1.16, 1.4, .06, .26, 1.95, "paint1", None, True, bevel=.01), box(0, 1.16, .44, 1.86, .3, .06, "paint1", bevel=.01)]
    p += [lamp(.7, .82, -2.42, .13), box(0, .8, -2.42, .9, .34, .06, "grille", "#141416", bevel=.01)] + [box(-.36 + k * .12, .8, -2.46, .04, .32, .03, "chrome", "#c8ccd4", bevel=0) for k in range(7)]
    p += [box(.36, 1.9, -.4, .2, .12, .16, "light_beacon", "#ffa020", True, bevel=.02), box(0, 1.86, -.4, 1.0, .05, .24, "trim", "#18181c", bevel=.01)]
    p += [cyl(.84, 1.6, .3, .075, 1.1, "chrome", "#c8ccd4"), cyl(.84, 2.14, .3, .095, .12, "steel_dark", "#2a2a2c"), box(.3, 1.22, -1.8, .34, .05, .5, "vent", "#18181a", True, bevel=.01)]
    p += [box(.98, .62, 0, .08, .16, 1.2, "steel", "#6a6d72", True, bevel=.02), tail(.8, .74, 2.43), bar(.5, .16, .12, [[-1.0, 2.44], [1.0, 2.44]], "steel", "#6a6d72")]
    p += [dict(kind="box", at=[0, .62, -2.44], size=[1.9, .22, .1], mat="steel", color="#6a6d72", bevel=.02)]
    if stage == 1: p += plate() + [cyl(.55, .78, -2.52, .06, .34, "chrome", "#d8dce4", "z", True), box(.55, .78, -2.42, .2, .2, .14, "steel_dark", "#2a2c30", True, bevel=.02)]
    if stage <= 2: p += cube() + [tube([[-.93, 1.28, .85], [-.5, 2.0, .86], [.5, 2.0, .86], [.93, 1.28, .85]], .02, "chrome", "#c8ccd4", sides=5), tube([[-.93, 1.28, 1.6], [-.5, 2.0, 1.6], [.5, 2.0, 1.6], [.93, 1.28, 1.6]], .02, "chrome", "#c8ccd4", sides=5)] + boom()
    else: p += [box(-.2, 1.12, 1.2, .5, .1, .3, "scrap0", "#a03024", yaw=30, bevel=.01), box(.4, 1.12, 1.7, .3, .08, .4, "scrap3", "#8a8d90", yaw=-20, bevel=.01), box(.34, 1.1, 2.2, .14, .16, .16, "boom", "#d8a020", True, bevel=.02), box(.3, 1.26, -1.8, .5, .02, .6, "soot", "#101010", True, bevel=0)]
    dec = [dict(mat="rust", color="#7a4a2a", at=[.9, .9, -.4], n=[1, .1, 0], r=.3), dict(mat="rust", color="#7a4a2a", at=[-.9, .7, .5], n=[-1, 0, 0], r=.25), dict(mat="rust", color="#8a5a34", at=[.4, 1.18, -1.7], n=[0, 1, 0], r=.28)]
    monster("boss_crusher" + ("" if stage == 1 else f"_{stage}"), B_body, B_wheels, p, B_glass, len=4.8, wid=1.96, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"}, decals=dec, seed=5)
for s in (1, 2, 3): crusher(s)
piece("shed_press", shift(plate(0), 0, -.3, 0)); piece("shed_cube", shift(cube(0, 0))); piece("shed_boom", shift(boom(0), 0, -.9, 0)); piece("haz_scrap", shift(cube(0, 0)))

# --------------------------------------------------------------------------------------------- The Jackknife (Jack)
J_body = mod([[-2.9, .5], [-2.75, .36], [2.7, .5], [2.9, .56]], [[-2.9, 1.02], [-2.7, 1.12], [-.95, 1.16], [-.8, .98], [-.6, .86], [2.9, .86]],
             [[-2.9, 1.1], [-2.86, 1.25], [-2.72, 1.75], [-2.55, 2.12], [-2.3, 2.24], [-1.1, 2.26], [-.95, 2.18], [-.86, 1.6], [-.76, 1.0], [-.6, .89], [2.9, .89]],
             [[-2.9, .02], [-2.6, .05], [-2.3, .07], [-1.0, .07], [-.8, .02], [-.6, 0], [2.9, 0]], corner_front=.3, inset_front=.14)
J_wheels = dict(r=.5, w=.34, x=1.0, z=[-1.95, .95, 2.1], gap=.05, hub="#c8ccd4")
J_glass = {"from": -2.88, "to": -.86, "roof": [-2.42, -1.0], "b": 3.2, "sill": .16, "side": 40, "pillar_lo": 34, "pillar_hi": 48, "frame": .1, "color": "#141c26"}
def scythe(x, y, z):   # the blade lies flat: a curve that sweeps back, the hub's boss
    outer = [(-.12, .0), (-.2, .3), (-.12, .62), (.1, .88), (.42, 1.02)]; inner = [(.3, .84), (.16, .58), (.1, .3), (.12, .0)]
    p = [poly(x, y, z, [[a, b] for a, b in outer + inner], .035, "chrome_blade", "#e8ecf2", True, roll=-90), cyl(x + .02, y, z, .13, .16, "steel", "#5a5c60", "x", True), poly(x, y + .02, z, [[-.13, .02], [-.21, .3], [-.13, .62], [-.08, .6], [-.15, .3], [-.07, .02]], .03, "light_dim_blood", "#7a1410", True, roll=-90)]
    return p
def stacks(z=-.62):
    return [cyl(.95, 1.75, z, .1, 1.9, "chrome", "#d0d4dc", m=True), cyl(.95, 1.5, z, .15, .9, "chrome_cage", "#a8acb4", m=True), cyl(.95, 2.74, z + .02, .12, .16, "steel_dark", "#2a2a2c", m=True)]
def knife(z=-1.7):
    return [poly(0, 2.3, z, [[-.85, .02], [.55, .0], [.55, .2], [.1, .34], [-.4, .3], [-.85, .1]], .05, "chrome_blade", "#e8ecf2"), box(0, 2.38, z + .82, .1, .2, .56, "handle", "#4a2f1c", bevel=.03), ball(.052, 2.38, z + .7, .03, "gilt", "#b8962e", True), ball(.052, 2.38, z + .95, .03, "gilt", "#b8962e", True), box(0, 2.38, z + .54, .13, .28, .06, "gilt", "#b8962e", bevel=.02)]
def load(z=1.5):   # a rack of tyres
    p = [tyre(sx * .52, .98 + .24 * k, z + dz, .46, .13) for k in range(3) for sx in (-1, 1) for dz in (-.5, .5)]
    return p + [box(1.02, 1.3, z, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.3, z - .98, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.3, z + .98, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.58, z, .05, .05, 2.0, "steel", "#5a5c60", True, bevel=0)]
def jackknife(stage):
    p = [box(0, .92, 1.1, 1.5, .08, 3.4, "deck", "#2a2c30", bevel=.01), box(.86, .78, 1.1, .2, .16, 3.5, "steel_dark", "#3a3c40", True, bevel=.02)]
    p += [cyl(1.0, .6, -.45, .27, .9, "chrome", "#c8ccd4", "z", True), box(0, .8, -2.94, 1.7, .5, .08, "grille", "#18181a", bevel=.02)] + [box(0, .62 + k * .1, -2.99, 1.66, .045, .04, "chrome", "#d8dce4", bevel=0) for k in range(5)]
    p += [box(.84, .8, -2.95, .3, .16, .06, "light_head", "#fff4d0", True, bevel=.01), box(0, .42, -2.92, 2.24, .22, .2, "chrome", "#c8ccd4", bevel=.05), poly(0, 1.06, -2.93, [[-.34, 0], [0, .2], [.34, 0], [0, -.06]], .03, "chrome", "#e8ecf2", yaw=90)]
    p += [box(x, 2.3, -2.4, .1, .07, .08, "light_marker", "#ffa020", x > 0, bevel=0) for x in (0, .35, .7)] + [box(0, 2.18, -2.72, 1.9, .05, .3, "trim", "#18181c", pitch=-12, bevel=.01)]
    p += [box(1.14, 1.5, -2.62, .1, .34, .16, "trim", "#18181c", True, bevel=.03), box(0, .75, 2.93, 2.1, .4, .05, "rubber", bevel=0), tail(.85, 1.02, 2.94), box(.42, 2.28, -1.2, .3, .05, .5, "vent", "#18181a", True, bevel=.01)]
    p += [dict(kind="band", mat="paint1", y=.98, h=.09, z=[-2.6, -.95], mirror=True)]
    if stage == 1:
        for z in J_wheels["z"][:2]: p += scythe(1.24, .5, z)
    if stage <= 2: p += load() + knife()
    if stage == 3: p += [tyre(-.2, 1.02, 1.8, .46, .13, roll=8), box(1.02, 1.1, .6, .06, .3, .06, "steel", "#5a5c60", bevel=.01, roll=25), box(0, 2.3, -.9, .3, .05, .16, "steel", "#5a5c60", bevel=.01), cyl(-.95, 1.2, -.62, .1, .7, "chrome", "#d0d4dc"), cyl(-.95, 1.58, -.62, .11, .1, "soot", "#151515"), box(-.6, 2.27, -1.9, .5, .02, .7, "soot", "#141414", yaw=15, bevel=0)]
    else: p += stacks()
    monster("boss_jackknife" + ("" if stage == 1 else f"_{stage}"), J_body, J_wheels, p, J_glass, len=5.8, wid=2.2, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"})
for s in (1, 2, 3): jackknife(s)
piece("shed_scythe", scythe(0, .1, 0)[:1] + [cyl(0, .1, 0, .13, .16, "steel", "#5a5c60", "x")]); SPEC["shed_scythe"]["parts"][0].pop("mirror")
piece("shed_stack", shift([x for x in stacks(0)], -.95, -.8, 0)); [x.pop("mirror", None) for x in SPEC["shed_stack"]["parts"]]
piece("shed_knife", shift(knife(0), 0, -2.2, 0)); piece("haz_tyre", [tyre(0, .46, 0, .46, .14, roll=90), cyl(0, .46, 0, .24, .1, "steel", "#6a6d72", "x")])

# ------------------------------------------------------------------------------------------------ Hellfire (Petra)
def I_body(L):
    h = L / 2
    return mod([[-h, .5], [-h + .15, .36], [h - .15, .46], [h, .55]], [[-h, .98], [-h + .25, 1.08], [-h + .8, 1.12], [-h + 2.0, 1.14], [-h + 2.15, .95], [-h + 2.3, .82], [h, .82]],
               [[-h, 1.05], [-h + .1, 1.16], [-h + .5, 1.24], [-h + .75, 1.5], [-h + 1.0, 1.88], [-h + 1.2, 1.98], [-h + 1.9, 2.0], [-h + 2.05, 1.9], [-h + 2.12, 1.4], [-h + 2.22, .92], [-h + 2.4, .85], [h, .85]],
               [[-h, .02], [-h + .5, .04], [-h + .9, .09], [-h + 2.0, .09], [-h + 2.2, .02], [-h + 2.4, 0], [h, 0]], corner_front=.35, inset_front=.16)
def I_glass(L): h = L / 2; return {"from": -h + .52, "to": -h + 2.1, "roof": [-h + 1.08, -h + 2.0], "b": 4.0, "sill": .1, "side": 42, "pillar_lo": 34, "pillar_hi": 48, "frame": .08, "color": "#141c26"}
def tank(y=1.68, z=1.05, L=3.75):
    h, R = L / 2, .9
    prof = [[0, -h - .16], [.45, -h - .12], [.75, -h], [R, -h + .2], [R, h - .2], [.75, h], [.45, h + .12], [0, h + .16]]
    p = [lathe(0, y, z, prof, "chrome", "#c0c4cc", seg=28)]
    for k in (-1.35, -.45, .45, 1.35): p.append(lathe(0, y, z + k, [[R + .012, -.05], [R + .02, 0], [R + .012, .05]], "paint1", seg=28))
    # flames painted on its flanks
    for k in range(5): p.append(poly(.0, y - .05, z - 1.5 + k * .62, [[0, -.2], [.5, -.26], [.62, .0], [.42, -.04], [.36, .26], [.2, .02], [.08, .16]], 1.83, "flame%d" % (k % 2), "#e8601c" if k % 2 else "#f0a020"))
    p += [box(0, y + .93, z, .5, .07, 2.9, "steel", "#4a4d52", bevel=.01), cyl(0, y + .98, z - .7, .26, .1, "steel_dark", "#2a2c30"), cyl(0, y + .98, z + .7, .26, .1, "steel_dark", "#2a2c30"), box(0, y + 1.05, z - .7, .4, .04, .05, "chrome", "#d8dce4", bevel=0), box(.3, y + 1.0, z, .03, .14, 2.8, "chrome", "#d8dce4", True, bevel=0)]
    for zz in (-.95, .95): p.append(poly(0, y, z + zz, [[-.2, .0], [0, .2], [.2, 0], [0, -.2]], 1.86, "sign", "#f0c020"))
    return p
def nozzle(z=-3.1):
    return [cyl(0, .84, z - .3, .09, .8, "steel", "#5a5c60", "z"), lathe(0, .84, z - .72, [[.1, .1], [.2, -.1], [.16, -.12], [.06, .1]], "steel_dark", "#2a2c30"), ball(0, .84, z - .82, .07, "light_pilot", "#ff7020"), box(0, .84, z + .02, .5, .4, .14, "steel_dark", "#3a3c40", bevel=.03), cyl(.24, .98, z - .1, .07, .5, "gilt", "#a8703a", "z", True), tube([[.3, .84, z], [.5, .9, z + .1], [.62, 1.0, z + .5]], .035, "gilt", "#a8703a", True)]
def inferno(stage):
    L = 6.2 if stage < 3 else 3.9; h = L / 2
    p = [box(0, .84, -h - .02, 1.5, .36, .06, "grille", "#141416", bevel=.02)] + [box(-.6 + k * .15, .84, -h - .06, .05, .34, .03, "chrome", "#c8ccd4", bevel=0) for k in range(9)]
    p += [lamp(.86, .86, -h - .02, .13), bar(.46, .22, .16, [[-1.1, -h + .12], [-.9, -h - .1], [.9, -h - .1], [1.1, -h + .12]], "chrome", "#c8ccd4"), box(0, 2.02, -h + 1.3, 1.5, .05, .4, "trim", "#18181c", bevel=.01)]
    p += [box(x, 2.08, -h + 1.15, .1, .07, .08, "light_marker", "#ffa020", x > 0, bevel=0) for x in (0, .32, .64)] + [box(1.06, 1.5, -h + 1.0, .1, .3, .14, "trim", "#18181c", True, bevel=.03), tail(.85, .8, h + .02)]
    p += [box(.3, 1.28, -h + .45, .4, .04, .3, "vent", "#18181a", True, bevel=.01), cyl(1.02, .62, (-h + 2.75) if stage < 3 else .55, .22, .8 if stage < 3 else .5, "chrome", "#c8ccd4", "z", True)]
    if stage < 3:
        p += tank() + [box(.7, .92, 1.05, .16, .14, 3.7, "steel_dark", "#3a3c40", True, bevel=.02), box(0, .82, h + .06, 1.9, .3, .06, "steel", "#4a4d52", bevel=.02), cyl(.6, .72, h + .05, .1, .16, "gilt", "#a8703a", "z")]
        if stage == 1: p += nozzle()
        else: p += [box(0, .84, -h - .08, .4, .3, .06, "soot", "#101010", bevel=.01), box(.25, 1.3, 2.5, .5, .5, .04, "soot", "#141210", yaw=0, bevel=0)] + [ball(.91, 1.5, .3 + k * .7, .05, "hole", "#0a0a0a", True) for k in range(4)]
    else: p += [box(0, .9, 1.1, 1.5, .1, 1.5, "deck", "#2a2c30", bevel=.01), cyl(0, 1.0, .9, .42, .1, "steel_dark", "#18181a"), box(.6, 1.0, 1.7, .5, .1, .4, "scrap", "#c0c4cc", yaw=25, bevel=.01), box(0, .92, 1.5, 1.4, .02, .8, "soot", "#0c0c0c", bevel=0), tube([[.4, .95, .5], [.5, 1.3, .7], [.35, 1.2, 1.2]], .04, "gilt", "#a8703a")]
    w = dict(r=.48, w=.32, x=.98, z=[-2.1, 1.05, 2.2] if stage < 3 else [-1.0, 1.2], gap=.05, hub="paint3")
    monster("boss_inferno" + ("" if stage == 1 else f"_{stage}"), I_body(L), w, p, I_glass(L), len=L, wid=2.14, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"})
for s in (1, 2, 3): inferno(s)
piece("shed_nozzle", shift(nozzle(0), 0, -.7, .3)); piece("shed_tank", shift(tank(), 0, -.78, -1.05))

# --------------------------------------------------------------------------------------------- Sic Transit (Gloria)
def S_body(L, half=False):
    h = L / 2
    if half: return mod([[-h, .42], [-h + .2, .27], [h, .27]], [[-h, .7], [-h + .4, .78], [-h + 1.5, .84], [h, .87]], [[-h, .74], [-h + .1, .84], [-h + .5, .9], [-h + 1.45, .96], [-h + 1.85, 1.22], [-h + 2.2, 1.38], [-h + 2.5, 1.42], [h, 1.44]],
        [[-h, 0], [-h + 1.45, .03], [-h + 1.9, .12], [-h + 2.4, .16], [h, .16]], n_low=4.6, n_up=5, tuck=.08, corner_front=.4, inset_front=.2, corner_rear=.02, inset_rear=.0)
    return mod([[-h, .42], [-h + .2, .27], [h - .25, .27], [h, .42]], [[-h, .7], [-h + .4, .78], [-h + 1.5, .84], [h - .8, .9], [h, .86]],
        [[-h, .74], [-h + .1, .84], [-h + .5, .9], [-h + 1.45, .96], [-h + 1.85, 1.22], [-h + 2.2, 1.38], [-h + 2.5, 1.42], [h - 1.6, 1.44], [h - 1.3, 1.36], [h - .85, 1.05], [h - .6, .98], [h - .1, .95], [h, .86]],
        [[-h, 0], [-h + 1.45, .03], [-h + 1.9, .12], [-h + 2.4, .16], [h - 1.5, .16], [h - .9, .06], [h - .6, 0], [h, 0]], n_low=4.6, n_up=5, tuck=.08, corner_front=.4, inset_front=.2, corner_rear=.3, inset_rear=.12, rings=42)
def bottle(x, y, z, s=1.0, pitch=0, yaw=0, m=False): return [lathe(x, y, z, [[0, -.3 * s], [.09 * s, -.3 * s], [.09 * s, .06 * s], [.035 * s, .18 * s], [.03 * s, .3 * s], [0, .3 * s]], "bottle", "#1c4a2a", "y", m, 12, pitch=pitch, yaw=yaw), lathe(x, y, z, [[.037 * s, .17 * s], [.04 * s, .31 * s], [0, .33 * s]], "gilt", "#d4af37", "y", m, 10, pitch=pitch, yaw=yaw)]
GOLD = "#d4af37"
def sictransit(stage):
    L = 6.6 if stage < 3 else 4.0; h = L / 2
    p = [box(0, .6, -h - .02, .9, .3, .07, "gilt", GOLD, bevel=.02)] + [box(-.36 + k * .12, .6, -h - .06, .04, .28, .03, "trim", "#2a2418", bevel=0) for k in range(7)]
    p += [box(.74, .64, -h + .03, .34, .1, .08, "light_head", "#fff4e0", True, bevel=.01, yaw=-12), bar(.4, .12, .1, [[-.92, -h + .16], [-.7, -h - .05], [.7, -h - .05], [.92, -h + .16]], "gilt", GOLD)]
    p += [box(0, .92, -h + .22, .03, .16, .03, "gilt", GOLD, bevel=0), ball(0, 1.03, -h + .22, .06, "gilt", GOLD), poly(0, 1.0, -h + .24, [[0, 0], [.2, .1], [.26, .2], [.1, .12]], .26, "gilt", GOLD)]
    p += [dict(kind="band", mat="gilt", color=GOLD, y=.72, h=.05, z=[-h + .4, h - (.4 if stage < 3 else .02)], mirror=True), dict(kind="band", mat="paint1", y=.4, h=.12, z=[-h + .7, h - (.7 if stage < 3 else .02)], mirror=True)]
    p += [box(.4, 1.46, -h + 3.0, .05, .04, 1.4 if stage < 3 else .9, "gilt", GOLD, True, bevel=0)] + [box(.96, .98, -h + 1.75, .1, .1, .14, "gilt", GOLD, True, bevel=.02)]
    if stage < 3:
        p += [box(0, 1.46, .2, .9, .03, .8, "trim", "#101014", bevel=.01), box(0, .92, h - .3, 1.3, .03, .05, "gilt", GOLD, bevel=0), box(.6, .8, h + .01, .5, .09, .05, "light_tail", "#ff2414", True, bevel=.01), bar(.4, .12, .1, [[-.9, h - .12], [-.7, h + .05], [.7, h + .05], [.9, h - .12]], "gilt", GOLD)]
        for k, x in enumerate((-.3, -.1, .1, .3)): p += [tube([[x, .35, h], [x * 1.2, .16, h + .3], [x * 1.4, .12, h + .55 + .1 * (k % 2)]], .008, "string", "#e0e0e0", sides=4), cyl(x * 1.45, .11, h + .66 + .1 * (k % 2), .07, .15, "chrome", "#c8ccd4", "z")]
        if stage == 1:
            p += [box(0, 1.5, 1.55, .92, .12, .6, "wood", "#5a3a22", bevel=.01)] + sum((bottle(x, 1.62, z) for x in (-.34, -.11, .12, .35) for z in (1.4, 1.7)), []) + [lathe(0, 1.62, .95, [[0, -.14], [.17, -.14], [.24, .14], [.2, .14], [.14, -.1], [0, -.1]], "gilt", GOLD, "y")] + bottle(.04, 1.8, .95, .9, 12)
        else: p += [box(0, 1.49, 1.55, .92, .06, .6, "wood", "#5a3a22", bevel=.01), box(.95, 1.08, .3, .06, .3, 1.0, "hole", "#08080a", True, bevel=0), box(.95, 1.08, 1.45, .06, .3, .7, "hole", "#08080a", True, bevel=0)]
    else:   # torn in two behind the front doors: the frame's stumps, seats, wires
        p += [box(0, .72, h + .01, 1.6, .74, .05, "hole", "#0a0a0c", bevel=0), box(.42, .62, h + .05, .5, .5, .16, "velvet", "#7a1420", True, bevel=.05), tube([[.6, .35, h - .1], [.62, .33, h + .3], [.7, .28, h + .42]], .05, "steel", "#5a5c60", True)]
        for k, (x, y, s) in enumerate(((-.86, .8, 1), (-.7, 1.28, -1), (-.3, 1.42, 1), (.2, 1.42, -1), (.66, 1.3, 1), (.9, .7, 1), (.5, .3, -1), (-.4, .3, 1))): p.append(poly(x, y, h - .02, [[0, -.1], [.12 + .05 * (k % 3), -.04 * s], [.06, .02], [.16, .08 * s], [0, .12]], .05 if abs(x) > .8 else .22, "paint0" if k % 2 else "steel_dark", None if k % 2 else "#3a3c40"))
        p += [tube([[.2, .9, h], [.25, .8, h + .2], [.2, .5, h + .34]], .015, "wire_red", "#c02018", sides=4), tube([[-.1, .9, h], [-.2, .7, h + .25], [-.05, .4, h + .3]], .015, "wire_blue", "#2050c0", sides=4)]
    w = dict(r=.38, w=.26, x=.87, z=[-2.25, 2.25], gap=.04, hub=GOLD) if stage < 3 else dict(r=.38, w=.26, x=.87, z=[-.95, 1.35], gap=.04, hub=GOLD)
    g = {"from": -h + 1.48, "to": h - .92 if stage < 3 else h - .06, "roof": [-h + 2.3, h - 1.42 if stage < 3 else h - .02], "b": -h + 3.1, "bwidth": .06, "sill": .08, "side": 44, "pillar_lo": 36, "pillar_hi": 50, "frame": .06, "color": "#0c1014"}
    monster("boss_sictransit" + ("" if stage == 1 else f"_{stage}"), S_body(L, stage == 3), w, p, g, len=L, wid=1.98)
for s in (1, 2, 3): sictransit(s)
piece("shed_crate", shift([box(0, .06, 0, .92, .12, .6, "wood", "#5a3a22", bevel=.01)] + sum((bottle(x, .18, z) for x in (-.34, -.11, .12, .35) for z in (-.15, .15)), []), 0, .24, 0))
def half_limo():   # the back half, standing on its axle
    L = 2.9; h = L / 2
    b = mod([[-h, .27], [h - .25, .27], [h, .42]], [[-h, .88], [h - .8, .9], [h, .86]], [[-h, 1.44], [h - 1.6, 1.44], [h - 1.3, 1.36], [h - .85, 1.05], [h - .6, .98], [h - .1, .95], [h, .86]],
            [[-h, .16], [h - 1.5, .16], [h - .9, .06], [h - .6, 0], [h, 0]], n_low=4.6, n_up=5, tuck=.08, corner_front=.02, inset_front=0, corner_rear=.3, inset_rear=.12)
    p = [box(0, .72, -h - .01, 1.6, .74, .05, "hole", "#0a0a0c", bevel=0), box(.42, .62, -h - .05, .5, .5, .16, "velvet", "#7a1420", True, bevel=.05), box(.6, .8, h + .01, .5, .09, .05, "light_dim_tail", "#8a1810", True, bevel=.01), bar(.4, .12, .1, [[-.9, h - .12], [-.7, h + .05], [.7, h + .05], [.9, h - .12]], "gilt", GOLD), cyl(.87, .38, .4, .38, .26, "rubber", None, "x", True), cyl(.94, .38, .4, .2, .2, "gilt", GOLD, "x", True), dict(kind="band", mat="gilt", color=GOLD, y=.72, h=.05, z=[-h + .02, h - .4], mirror=True)]
    for k, (x, y) in enumerate(((-.86, .8), (-.6, 1.36), (-.1, 1.42), (.4, 1.4), (.86, .9), (.4, .3), (-.4, .3))): p.append(poly(x, y, -h + .02, [[0, -.1], [-.14 - .05 * (k % 3), .03], [-.05, .05], [0, .12]], .2, "paint0" if k % 2 else "steel_dark", None if k % 2 else "#3a3c40"))
    SPEC["shed_limo"] = dict(seed=3, len=L, wid=1.98, wheels=dict(r=.38, w=.26, x=.87, z=[.4], gap=.04), body=b, paint={"body": "paint0", "roof": "paint0"}, parts=p, glass={"from": -h + .03, "to": h - .92, "roof": [-h, h - 1.42], "b": -.6, "bwidth": .06, "sill": .08, "side": 44, "pillar_lo": 36, "pillar_hi": 50, "frame": .06, "color": "#0c1014"})
    MODELS.append("model shed_limo\n  part box w=0.4 h=0.3 d=0.4 y=0.15 color=#5a5c60\n")
half_limo()
piece("haz_bottle", bottle(0, .24, 0, 2.6, 90) + [ball(0, .24, .8, .1, "foam", "#f4f0e0")])
def man(x, y, z, suit="#141418", skin="#c89a78"):   # from the belt up, in a dark suit and glasses
    return [box(x, y + .2, z, .42, .42, .26, "suit", suit, bevel=.07), ball(x, y + .55, z, .13, "skin", skin), box(x, y + .57, z - .11, .2, .05, .06, "glasses", "#08080a", bevel=0), ball(x, y + .6, z + .03, .125, "hair", "#1a120c"), box(x, y + .27, z - .135, .06, .2, .01, "shirt", "#e8e8e8", bevel=0),
            tube([[x + .2, y + .34, z], [x + .24, y + .26, z - .24], [x + .06, y + .3, z - .44]], .055, "suit", suit), tube([[x - .2, y + .34, z], [x - .2, y + .24, z - .3], [x, y + .28, z - .6]], .055, "suit", suit)]
piece("boss_gunner", man(0, -.12, 0) + [box(0, .22, -.62, .08, .12, .7, "gunmetal", "#26282c", bevel=.01), cyl(0, .23, -1.15, .025, .5, "gunmetal", "#1a1c20", "z"), cyl(0, .12, -.5, .1, .08, "gunmetal", "#26282c", "x")])

# ------------------------------------------------------------------------------------------------- The gunner on the roof
# Two in one car: a hatch with its ring, somebody in the team's colours with a helmet and goggles; the gun itself is the
# car's own (Render.cpp puts it in front of the hands). Its middle turns.
piece("roof_gunner", [lathe(0, .02, 0, [[0, -.02], [.44, -.02], [.44, .04], [.36, .07], [0, .05]], "steel_dark", "#2a2c30", "y", seg=16), box(0, .36, .1, .44, .44, .28, "paint1", bevel=.08), ball(0, .74, .1, .15, "paint0"), box(0, .75, -.03, .25, .09, .06, "glass_goggles", "#101418", bevel=.03), box(0, .66, -.02, .12, .07, .05, "skin", "#c89a78", bevel=.02), box(0, .74, .1, .06, .33, .33, "paint2", None, bevel=.02),
      tube([[.21, .5, .1], [.27, .4, -.16], [.08, .3, -.4]], .06, "paint1"), tube([[-.21, .5, .1], [-.27, .4, -.16], [-.08, .3, -.4]], .06, "paint1"), ball(.08, .3, -.42, .06, "glove", "#1a1612", True), box(0, .2, -.42, .1, .3, .1, "steel_dark", "#2a2c30", bevel=.01)])

# ------------------------------------------------------------------------------------------------- Triage (Major Casualty)
T_body = mod([[-3.0, .62], [-2.85, .45], [2.85, .5], [3.0, .6]], [[-3.0, 1.0], [-2.7, 1.12], [-2.0, 1.2], [-.6, 1.22], [-.45, 1.08], [-.3, .98], [3.0, .98]],
             [[-3.0, 1.08], [-2.9, 1.2], [-2.6, 1.28], [-2.05, 1.32], [-1.8, 1.62], [-1.55, 1.92], [-1.35, 1.98], [-.72, 1.98], [-.58, 1.85], [-.48, 1.3], [-.36, 1.02], [3.0, 1.0]],
             [[-3.0, .02], [-2.05, .04], [-1.6, .1], [-.7, .1], [-.45, .02], [3.0, 0]], n_low=7, n_up=7, corner_front=.2, inset_front=.1, tuck=.03)
def track():
    prof = [[-1.55, .5], [-1.4, .16], [-1.1, .04], [1.1, .04], [1.4, .16], [1.55, .5], [1.4, .8], [1.1, .9], [-1.1, .9], [-1.4, .8]]
    p = [poly(.98, 0, 1.4, prof, .42, "rubber", None, True), poly(.98, 0, 1.4, [[a * .86, .47 + (b - .47) * .72] for a, b in prof], .46, "steel_dark", "#33363a", True)] + [cyl(.98, .42, 1.4 + dz, .25, .5, "steel", "#5a5c60", "x", True) for dz in (-1.0, -.33, .33, 1.0)]
    return p + [box(.98, .92, .3 + k * .22, .44, .05, .08, "rubber2", "#26262a", True, bevel=0) for k in range(11)]
def ward(y=1.0, z=1.25):
    p = [box(0, y + .62, z, 2.24, 1.24, 3.3, "paint1", bevel=.07), box(0, y + 1.26, z, 1.9, .05, 3.0, "roof_pad", "#c8c8c0", bevel=.02)]
    p += [box(0, y + 1.3, z + .1, .34, .03, 1.5, "light_dim_cross", "#c01818", bevel=0), box(0, y + 1.301, z - .15, 1.2, .03, .34, "light_dim_cross", "#c01818", bevel=0)]
    p += [box(1.13, y + .75, z, .03, .26, 1.0, "cross", "#c01818", True, bevel=0), box(1.13, y + .75, z, .03, .8, .26, "cross", "#c01818", True, bevel=0), box(1.14, y + .3, z, .02, .1, 3.2, "stripe", "#f0a020", True, bevel=0)]
    p += [box(0, y + .6, z + 1.67, 1.5, 1.0, .04, "steel", "#8a8d90", bevel=.01), box(0, y + .6, z + 1.7, .04, 1.0, .03, "trim", "#18181c", bevel=0), box(.86, y + 1.1, z + 1.66, .2, .1, .06, "light_blue", "#3060ff", True, bevel=.01), box(.7, y + 1.34, z + 1.1, .5, .2, .6, "kit", "#6a6a52", True, bevel=.05), cyl(-.75, y + 1.38, z - 1.1, .12, .8, "oxygen", "#d8dce4", "z"), cyl(-.48, y + 1.38, z - 1.1, .12, .8, "oxygen2", "#2a7a4a", "z")]
    return p
def triage(stage):
    p = track() + [box(0, .8, -3.05, 2.36, .5, .14, "armour", "#4a4d50", bevel=.04)] + [box(-.9 + k * .3, .8, -3.14, .08, .48, .05, "steel_dark", "#26282c", bevel=.01) for k in range(7)]
    p += [lamp(.8, 1.08, -3.02, .13), box(0, 1.3, -2.5, 1.5, .05, .7, "armour", "#4a4d50", bevel=.02), box(.62, 2.06, -1.1, .3, .14, .2, "light_blue", "#3060ff", True, bevel=.03), box(0, 2.02, -1.1, 1.7, .06, .3, "trim", "#18181c", bevel=.01), box(1.16, 1.5, -1.95, .1, .28, .14, "trim", "#18181c", True, bevel=.03), box(1.1, .62, -.4, .2, .3, .5, "armour", "#4a4d50", True, bevel=.03)]
    p += [tail(.95, 1.02, 3.02), ball(0, 1.2, -3.06, .13, "bone", "#e4e0d0"), box(0, 1.08, -3.1, .13, .08, .1, "bone", "#e4e0d0", bevel=.01), ball(.05, 1.22, -3.17, .032, "light_eye", "#ff2010", True)]
    if stage < 3: p += ward()
    if stage == 2: p += [cyl(0, 2.28, .5, .5, .06, "soot", "#101010")]
    if stage == 3: p += [box(0, 1.04, 1.3, 2.0, .06, 3.1, "deck", "#3a3c40", bevel=.01), box(.55, 1.22, 1.3, .62, .1, 1.8, "stretcher", "#e0e0d8", bevel=.02), box(.55, 1.32, .6, .5, .1, .3, "pillow", "#f4f4f0", bevel=.03), box(-.5, 1.12, 2.2, .7, .1, .5, "scrap", "#c8c8c0", yaw=20, bevel=.01), box(1.0, 1.24, 1.3, .06, .36, 3.0, "paint1", None, True, bevel=0), cyl(-.6, 1.2, .6, .12, .8, "oxygen2", "#2a7a4a", "z", yaw=30), box(-.2, 1.08, 1.4, 1.0, .02, 1.4, "soot", "#141414", bevel=0)]
    w = dict(r=.46, w=.32, x=.98, z=[-1.95], gap=.06, hub="paint3")
    monster("boss_triage" + ("" if stage == 1 else f"_{stage}"), T_body, w, p, {"from": -2.02, "to": -.5, "roof": [-1.42, -.66], "b": 4.0, "sill": .14, "side": 40, "pillar_lo": 34, "pillar_hi": 48, "frame": .1, "color": "#141c26"}, len=6.0, wid=2.2, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"})
for s in (1, 2, 3): triage(s)
turret = [lathe(0, .16, 0, [[0, -.16], [.62, -.16], [.58, .1], [.4, .2], [0, .22]], "paint0", None, "y", seg=14), box(0, .16, -.56, .34, .26, .2, "armour", "#4a4d50", bevel=.04), cyl(0, .17, -1.3, .075, 1.5, "gunmetal", "#2a2c30", "z"), cyl(0, .17, -2.02, .11, .2, "gunmetal", "#1a1c20", "z"), cyl(-.2, .38, .16, .2, .06, "steel", "#5a5c60"), box(.3, .34, .1, .16, .14, .2, "steel_dark", "#3a3c40", bevel=.02)]
piece("boss_turret", turret); piece("shed_ward", shift(ward(0, 0))); piece("haz_stretcher", [box(0, .5, 0, .66, .08, 1.9, "stretcher", "#e0e0d8", bevel=.02), box(0, .58, -.7, .5, .1, .32, "pillow", "#f4f4f0", bevel=.03), box(0, .6, .2, .5, .14, 1.2, "blanket", "#b02a24", bevel=.05), ball(0, .66, -.68, .12, "bandage", "#f0ece0"), tube([[.3, .48, -.8], [.3, .1, -.6], [.3, .48, -.4]], .02, "chrome", "#c8ccd4", True), tube([[.3, .48, .4], [.3, .1, .6], [.3, .48, .8]], .02, "chrome", "#c8ccd4", True)] + [cyl(.3, .08, z, .08, .05, "rubber", None, "x", True) for z in (-.6, .6)])

# ------------------------------------------------------------------------------------------- The Undertaker (Graves)
def undertaker(stage):
    s = copy.deepcopy(json.load(open(os.path.join(HERE, "specs", "car_undertaker.json")))["car_undertaker"])
    keep = []
    for p in s["parts"]:
        gilt = p["mat"] == "gilt" and p["kind"] in ("box", "tube") and (p.get("at", [0, 0, 0])[1] > 1.3 or p["kind"] == "tube")
        top = p["mat"] in ("candle", "light_flame", "plume") or (p["mat"] == "gilt" and p.get("at", [0, 0])[1] > 1.79) or (p["kind"] == "tube" and p["mat"] == "gilt" and p["pts"][0][1] > 1.75)
        if stage >= 2 and gilt and not top: continue
        if stage >= 3 and top: continue
        keep.append(p)
    s["parts"] = keep
    if stage == 2: s["parts"] += [box(.985, 1.4, 1.0, .03, .3, 2.4, "hole", "#08080a", True, bevel=0), cyl(.3, 1.84, 2.2, .16, .7, "gunmetal", "#26282c", "z", True), cyl(.3, 1.84, 1.84, .11, .04, "soot", "#0a0a0a", "z", True)]
    if stage == 3:
        s["parts"] += [box(0, 1.8, 1.2, 1.3, .03, 2.2, "hole", "#0a0806", bevel=0), box(0, 1.76, 1.2, .74, .16, 2.0, "coffin_wood", "#4a2c1a", bevel=.05), box(0, 1.86, 1.2, .5, .06, 1.6, "coffin_wood2", "#5e3a22", bevel=.02), box(0, 1.9, 1.0, .06, .02, .6, "gilt", "#b8962e", bevel=0), box(0, 1.9, .9, .3, .02, .06, "gilt", "#b8962e", bevel=0), box(.985, 1.4, 1.0, .03, .3, 2.4, "light_dim_ember", "#c84010", True, bevel=0)]
        s.setdefault("regions", []).append({"mat": "soot", "color": "#15110e", "z": [-.6, 2.6], "up": .4})
    name = "boss_undertaker_%d" % stage
    s["body"] = dict(s["body"]); SPEC[name] = s
    MODELS.append(f"model {name}\n  part wheel r=0.42 w=0.28 x=0.98 z=-2.0 front=1 hub=#b8962e\n  part wheel r=0.42 w=0.28 x=0.98 z=1.95 hub=#b8962e\n")
for s in (2, 3): undertaker(s)
piece("shed_gilt", [box(0, .33, z, .035, .66, .05, "gilt", "#b8962e", bevel=0) for z in (-1.4, -.7, 0, .7, 1.4)] + [tube([[0, .45, z + .03], [0, .6, z + .2], [0, .66, z + .35], [0, .6, z + .5], [0, .45, z + .67]], .02, "gilt", "#b8962e", sides=5) for z in (-1.4, -.7, 0, .7)] + [box(0, .02, 0, .06, .04, 2.9, "gilt", "#b8962e", bevel=0)])
piece("shed_candles", [box(0, .03, 0, .2, .06, 2.6, "gilt", "#b8962e", bevel=.01)] + [cyl(0, .16, z, .05, .2, "candle", "#e8e0c8") for z in (-1.1, -.4, .3, 1.0)] + [cone(0, .3, -1.25, .1, .5, "plume", "#121212"), cone(0, .3, 1.25, .1, .5, "plume", "#121212")])

# ---------------------------------------------------------------------------------------------------------------- run
def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    n = int(sys.argv[sys.argv.index("--workers") + 1]) if "--workers" in sys.argv else 4
    pre = args[0] if args and not args[0].isdigit() else ""
    spec = os.path.join(HERE, "specs", "bosses.json")
    json.dump(SPEC, open(spec, "w", encoding="utf-8", newline="\n"), separators=(",", ":"))
    with open(os.path.join(ROOT, "data", "models", "bosses.txt"), "w", encoding="utf-8", newline="\n") as f:
        f.write("# The champions' monsters in their stages, and what they lose: written by tools/cars3d/bosses.py. Their bodies are\n# assets/cars/<model>.glb; here only the wheels, and a stand-in for each piece.\n\n" + "\n".join(MODELS))
    if "--specs-only" in sys.argv: return
    def build(name):
        r = subprocess.run([BLENDER, "-b", "--python-exit-code", "1", "-P", os.path.join(HERE, "make_car.py"), "--", name, "--spec", spec], capture_output=True, text=True, creationflags=0x4000 | 0x08000000)
        tri = [l for l in r.stdout.splitlines() if "triangles" in l]
        err = [l for l in (r.stdout + r.stderr).splitlines() if "Error" in l or "error" in l]
        return name, r.returncode, (tri or ["?"])[0] + ("  " + err[-1] if r.returncode else "")
    with concurrent.futures.ThreadPoolExecutor(n) as ex:
        for name, code, line in ex.map(build, [k for k in SPEC if k.startswith(pre)]): print("ok " if code == 0 else "BAD", line)
main()
