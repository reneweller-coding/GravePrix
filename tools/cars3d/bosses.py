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

# ---- the finer work on a body (detail.py): recessed lamps and grilles, shut lines, a cabin behind the panes
LAMPCASE = ["lamp_case", "#1b1c20"]
def round_lamp(x, y, r, bezel="chrome"): return dict(name="lamp", view="front", mirror=True, circle=[x, y, r], depth=.055, cover="lens", cover_color="#c8d2dc", wall=LAMPCASE, floor=LAMPCASE, units=[dict(at=[x, y, r * .72])], bezel=[.018, bezel])
def square_lamp(q, units): return dict(name="lamp", view="front", mirror=True, round=.02, poly=q, depth=.055, cover="lens", cover_color="#c8d2dc", wall=LAMPCASE, floor=LAMPCASE, units=[dict(at=u) for u in units])
def mouth(w, y0, y1, n, mat=("chrome",), up=True, bezel="chrome", sw=.03, depth=.09): return dict(name="mouth", view="front", mirror=True, round=.025, poly=[[-1, y0], [w, y0], [w + .03, (y0 + y1) / 2], [w - .02, y1], [-1, y1]], depth=depth, slats=[dict(n=n, w=sw, h=.03, mat=list(mat), up=up, **{"in": .014})], bezel=[.018, *([bezel] if isinstance(bezel, str) else bezel)])
def tails(x0, x1, y0, y1): return dict(name="tail", view="rear", mirror=True, round=.015, poly=[[x0, y0], [x1, y0], [x1, y1], [x0, y1]], depth=.035, cover="lens_red", cover_color="#5a0806", floor=["tail_well", "#140505"], tubes=[dict(pts=[[x0 + .03, (y0 + y1) / 2], [x1 - .03, (y0 + y1) / 2]], w=.014, h=.035, mat=["light_tail", "#ff2010"], **{"in": .02})])
def vent(x0, x1, z0, z1, n=5): return dict(name="vent", view="top", mirror=True, facing=.3, round=.02, poly=[[x0, z0], [x1, z0], [x1, z1], [x0, z1]], depth=.035, slats=[dict(n=n, w=.02, h=.012, mat=["mesh", "#1c1d20"], **{"in": .02})])
def detail(kit, openings, inside, flare=(.04, .085), **k): return dict(whole=True, flare=dict(h=flare[0], w=flare[1], mat=["trim", "#18181c"]), kit=kit, openings=openings, inside=inside, rays=28, **k)
def bolts(pts, r=.022, mat="steel", c="#8a8d92"): return [ball(x, y, z, r, mat, c) for x, y, z in pts]
def hose(pts, r=.022, c="#16161a", m=False): return tube(pts, r, "rubber", c, m, 7)
def flaps(x, z, w=.34, h=.42, y=.42): return [box(x, y, z, w, h, .03, "rubber", "#141416", True, bevel=.008), box(x, y + h * .5, z - .01, w + .04, .04, .05, "steel", "#6a6d72", True, bevel=.006)]
def chain(a, b, sag=.08, n=9, r=.014, c="#7a7d82"):   # links, every other one turned
    out = []
    for i in range(n):
        t, u = i / n, (i + 1) / n; P = lambda t: [a[k] + (b[k] - a[k]) * t - (sag * 4 * t * (1 - t) if k == 1 else 0) for k in range(3)]; p, q = P(t), P(u); m = [(v + w) / 2 for v, w in zip(p, q)]; e = [(w - v) * .62 for v, w in zip(p, q)]
        o = [0, r * 1.7, 0] if i % 2 else [r * 1.7, 0, 0]; out.append(dict(kind="tube", pts=[[m[k] - e[k] + o[k] for k in range(3)], [m[k] + e[k] + o[k] for k in range(3)], [m[k] + e[k] - o[k] for k in range(3)], [m[k] - e[k] - o[k] for k in range(3)], [m[k] - e[k] + o[k] for k in range(3)]], r=r * .55, sides=5, mat="steel", color=c))
    return out
def ladder(x, y0, y1, z, w=.36, n=5, mat="chrome", c="#c8ccd4", back=0.0):
    return [tube([[x + s * w / 2, y0, z], [x + s * w / 2, y1, z + back]], .02, mat, c, sides=6) for s in (-1, 1)] + [tube([[x - w / 2, y0 + (y1 - y0) * (k + .5) / n, z + back * (k + .5) / n], [x + w / 2, y0 + (y1 - y0) * (k + .5) / n, z + back * (k + .5) / n]], .014, mat, c, sides=6) for k in range(n)]
def horn(x, y, z, s=1.0): return lathe(x, y, z, [[0, .2 * s], [.022 * s, .2 * s], [.024 * s, -.06 * s], [.04 * s, -.16 * s], [.085 * s, -.24 * s], [.075 * s, -.24 * s], [.02 * s, -.12 * s], [0, -.1 * s]], "chrome", "#d8dce4", "z", True, 14)
def spot(x, y, z, r=.09): return [lathe(x, y, z, [[0, .1], [r * .5, .09], [r, -.02], [r * 1.08, -.05], [r * .95, -.05], [r * .9, -.03]], "chrome", "#c8ccd4", "z", True, 16), cyl(x, y, z - .035, r * .9, .012, "light_head", "#fff4d8", "z", True)]

def monster(name, body, wheels, parts, glass=None, lines="", **k):
    SPEC[name] = dict(seed=k.pop("seed", 7), len=k.pop("len"), wid=k.pop("wid"), wheels=wheels, body=body, paint=k.pop("paint", {"body": "paint0", "roof": "paint0"}), parts=parts, **({"glass": glass} if glass else {}), **k)
    w = wheels; txt = [f"model {name}"]
    for i, z in enumerate(w["draw"] if "draw" in w else w["z"]):
        txt.append(f"  part wheel r={w['r']} w={w['w']} x={w['x']} z={z}" + (" front=1" if i == 0 else "") + f" style={w.get('style', 'truck')} hub={w.get('hub', 'paint3')}")
    MODELS.append("\n".join(txt) + ("\n" + lines.strip("\n") if lines else "") + "\n")

def piece(name, parts):
    SPEC[name] = dict(seed=3, parts=parts, ao=24, standing=True)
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
def cube(y=1.0, z=1.2):   # a car or two, pressed into a cube
    p, cols = [], ["#8e2f24", "#b89a30", "#3a6078", "#7e8186", "#5e3626", "#a8a498"]
    for k in range(8): p.append(box(rnd.uniform(-.03, .03), y + .06 + k * .108, z + rnd.uniform(-.03, .03), rnd.uniform(1.16, 1.28), .115, rnd.uniform(1.18, 1.32), "scrap%d" % (k % 6), cols[k % 6], yaw=rnd.uniform(-4, 4), roll=rnd.uniform(-3, 3), crumple=.075, cuts=4, freq=3.0, seed=k + 1))
    for k in range(5): p.append(box(rnd.uniform(-.4, .4), y + .12 + k * .19, z + rnd.uniform(-.1, .1), 1.24, .03, 1.27, "rust", "#5a3018", yaw=rnd.uniform(-7, 7), roll=rnd.uniform(-5, 5), crumple=.09, cuts=3, freq=3.4, seed=20 + k) | dict(size=[rnd.uniform(.5, 1.0), .03, 1.3]))
    for x, yy, zz, yaw in ((.42, .42, -.66, 10), (-.35, .62, -.66, -8), (0, .3, .68, 0)): p.append(box(x, y + yy, z + zz, .4, .11, .05, "scrap_glass", "#8aa4a8", yaw=yaw, crumple=.03, cuts=2, seed=int(9 * x) + 40))
    p += [tyre(.3, y + .93, z + .2, .3, .1, roll=8), tyre(-.62, y + .5, z + .3, .29, .09, roll=76), lathe(.36, y + .3, z - .68, [[0, .05], [.1, .05], [.11, -.02], [.09, -.03], [0, -.05]], "chrome", "#c8ccd4", "z", seg=14, yaw=14, pitch=12)]
    p += [tube([[-.66, y, z - .66], [-.71, y + .3, z - .5], [-.66, y + .6, z - .2], [-.6, y + .95, z + .1]], .03, "chrome", "#c8ccd4", sides=7), tube([[-.5, y + .9, z - .6], [-.2, y + .98, z - .3], [-.28, y + .96, z + .1], [-.5, y + .99, z + .5]], .036, "chrome", "#a8acb4", sides=7), tube([[.5, y + .55, z - .66], [.66, y + .5, z - .74], [.6, y + .25, z - .7], [.7, y + .1, z - .72]], .012, "wire_red", "#a02018", sides=4)]
    return p
def boom(z=2.15):
    return [box(0.34, 1.35, z, 0.12, 0.8, 0.14, "boom", "#d8a020", True, bevel=0.02), box(0, 1.72, z, 0.86, 0.14, 0.16, "boom", "#d8a020", bevel=0.02), box(0, 1.84, z + 0.34, 0.16, 0.16, 0.95, "boom", "#d8a020", pitch=-18, bevel=0.02),
            cyl(0, 1.98, z + 0.8, 0.1, 0.14, "steel", "#5a5c60", "x"), tube([[0, 1.95, z + 0.86], [0, 1.1, z + 0.88]], 0.018, "steel", "#5a5c60", sides=5), tube([[0, 1.1, z + 0.88], [0.0, 0.98, z + 0.96], [0.0, 0.88, z + 0.9], [0.0, 0.92, z + 0.8]], 0.035, "chrome", "#c8ccd4", sides=6),
            cyl(0, 1.12, z - 0.25, 0.14, 0.5, "steel_dark", "#3a3c40", "x")]
B_body = mod([[-2.4, .55], [-2.2, .4], [2.2, .42], [2.4, .52]], [[-2.4, 1.0], [-2.1, 1.07], [-1.2, 1.12], [.1, 1.12], [.3, 1.0], [.45, .92], [2.4, .92]],
             [[-2.4, 1.06], [-2.3, 1.16], [-2.0, 1.21], [-1.25, 1.24], [-1.0, 1.52], [-.8, 1.78], [-.6, 1.83], [.02, 1.82], [.14, 1.72], [.22, 1.35], [.32, 1.0], [.45, .95], [2.4, .95]],
             [[-2.4, 0], [-1.25, .02], [-.95, .09], [.1, .1], [.3, .02], [.45, 0], [2.4, 0]])
B_wheels = dict(r=.44, w=.32, x=.93, z=[-1.5, 1.5], gap=.06, hub="paint3")
B_glass = {"from": -1.25, "to": .22, "roof": [-.76, .1], "b": 3.0, "sill": .1, "side": 44, "pillar_lo": 36, "pillar_hi": 50, "frame": .07, "color": "#141c26"}
def crusher(stage):
    p = [box(0, 1.0, 1.4, 1.86, 0.08, 1.95, "deck", "#3a3c40", bevel=0.01)] + [box(0, 1.05, .6 + k * .2, 1.8, 0.02, 0.05, "deck_rib", "#55585c", bevel=0) for k in range(9)]
    p += [box(.93, 1.16, 1.4, .06, .26, 1.95, "paint1", None, True, bevel=.01), box(0, 1.16, .44, 1.86, .3, .06, "paint1", bevel=.01)]
    p += [horn(.62, 1.93, -.2, .8)] + spot(.24, 1.97, -.62, .08) + flaps(.93, 2.12) + bolts([(sx * .95, 1.26, .55 + .28 * k) for sx in (-1, 1) for k in range(7)], .018)
    p += [box(1.0, .66, .3, .1, .3, .56, "toolbox", "#4a4d52", True, bevel=.02), box(1.055, .7, .3, .012, .05, .12, "chrome", "#c8ccd4", True, bevel=.004), hose([[.8, 1.2, .36], [.9, 1.6, .46], [.86, 1.5, .8]]), tube([[-.95, .5, -.7], [-1.03, .47, -.4], [-1.03, .47, .0]], .035, "chrome", "#c8ccd4")]
    p += [box(sx * .93, 1.38, .5 + k * .6, .05, .22, .07, "steel_dark", "#3a3c40", bevel=.008) for sx in (-1, 1) for k in range(4)] + [box(.93, 1.47, 1.4, .05, .07, 1.95, "wood", "#7a5c3a", True, bevel=.01), box(0, .6, 2.46, .5, .1, .08, "steel_dark", "#2a2a2c", bevel=.01), tube([[0, .56, 2.46], [0, .5, 2.56], [0, .42, 2.54], [0, .4, 2.46]], .022, "chrome", "#c8ccd4")]
    p += [box(.36, 1.9, -.4, .2, .12, .16, "light_beacon", "#ffa020", True, bevel=.02), box(0, 1.86, -.4, 1.0, .05, .24, "trim", "#18181c", bevel=.01)]
    p += [cyl(.84, 1.6, .3, .075, 1.1, "chrome", "#c8ccd4"), cyl(.84, 2.14, .3, .095, .12, "steel_dark", "#2a2a2c"), cyl(.84, 1.5, .3, .105, .6, "chrome_cage", "#a8acb4")]
    p += [box(.98, .62, 0, .08, .16, 1.2, "steel", "#6a6d72", True, bevel=.02), bar(.5, .16, .12, [[-1.0, 2.44], [1.0, 2.44]], "steel", "#6a6d72")]
    p += [dict(kind="box", at=[0, .62, -2.44], size=[1.9, .22, .1], mat="steel", color="#6a6d72", bevel=.02)]
    if stage < 3: p += chain((-.9, 1.5, .55), (-.6, 1.98, .86), .02, 6) + chain((-.3, 1.98, .86), (.35, 1.98, 1.6), .1, 9) + chain((.9, 1.5, 2.2), (.55, 1.95, 1.6), .03, 7)
    if stage == 1: p += [cyl(.9, .74, -2.0, .045, .9, "chrome", "#d8dce4", "z", True), cyl(.9, .74, -1.7, .075, .55, "steel_dark", "#2a2c30", "z", True)] + bolts([(x, y, -2.81) for x in (-1.08, -.42, .42, 1.08) for y in (.42, .78, 1.14)], .028) + plate() + [cyl(.55, .78, -2.52, .06, .34, "chrome", "#d8dce4", "z", True), box(.55, .78, -2.42, .2, .2, .14, "steel_dark", "#2a2c30", True, bevel=.02)]
    if stage <= 2: p += cube() + [tube([[-.93, 1.28, .85], [-.5, 2.0, .86], [.5, 2.0, .86], [.93, 1.28, .85]], .02, "chrome", "#c8ccd4", sides=5), tube([[-.93, 1.28, 1.6], [-.5, 2.0, 1.6], [.5, 2.0, 1.6], [.93, 1.28, 1.6]], .02, "chrome", "#c8ccd4", sides=5)] + boom()
    else: p += [box(-.2, 1.12, 1.2, .5, .1, .3, "scrap0", "#a03024", yaw=30, bevel=.01), box(.4, 1.12, 1.7, .3, .08, .4, "scrap3", "#8a8d90", yaw=-20, bevel=.01), box(.34, 1.1, 2.2, .14, .16, .16, "boom", "#d8a020", True, bevel=.02), box(.3, 1.26, -1.8, .5, .02, .6, "soot", "#101010", True, bevel=0)]
    dec = [dict(mat="rust", color="#7a4a2a", at=[.9, .9, -.4], n=[1, .1, 0], r=.3), dict(mat="rust", color="#7a4a2a", at=[-.9, .7, .5], n=[-1, 0, 0], r=.25), dict(mat="rust", color="#8a5a34", at=[.4, 1.18, -1.7], n=[0, 1, 0], r=.28)]
    monster("boss_crusher" + ("" if stage == 1 else f"_{stage}"), B_body, B_wheels, p, B_glass, len=4.8, wid=1.96, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"}, decals=dec, seed=5, detail=detail(dict(hood=dict(z=[-2.3, -1.3], k=.8), doors=[[-1.02, .1]], sill=.5, handles="chrome", handle_down=.13, mirror=dict(z=-.98, mat="trim", color="#18181c", size=[.14, .26, .11], up=.2), wiper=.5, plates=[None, .64]),
            [mouth(.5, .77, 1.0, 9), round_lamp(.74, .885, .11), tails(.6, .88, .72, .84), vent(.16, .48, -2.05, -1.6)], dict(z=-.42, dash=-.98, cloth="#3a2a20", floor=.5, wall=.08), creases=[dict(line=[[-2.3, .86], [-1.0, .9], [2.3, .84]], h=.018, up=.05, down=.2, fade=.3)]))
for s in (1, 2, 3): crusher(s)
piece("shed_press", shift(plate(0), 0, -.3, 0)); piece("shed_cube", shift(cube(0, 0))); piece("shed_boom", shift(boom(0), 0, -.9, 0)); piece("haz_scrap", shift(cube(0, 0)))

# --------------------------------------------------------------------------------------------- The Jackknife (Jack)
J_body = mod([[-2.9, .5], [-2.75, .36], [2.7, .5], [2.9, .56]], [[-2.9, 1.02], [-2.7, 1.12], [-.95, 1.16], [-.8, .98], [-.6, .86], [2.9, .86]],
             [[-2.9, 1.1], [-2.86, 1.25], [-2.72, 1.75], [-2.55, 2.12], [-2.3, 2.24], [-1.1, 2.26], [-.95, 2.18], [-.86, 1.6], [-.76, 1.0], [-.6, .89], [2.9, .89]],
             [[-2.9, .02], [-2.6, .05], [-2.3, .07], [-1.0, .07], [-.8, .02], [-.6, 0], [2.9, 0]], corner_front=.3, inset_front=.14)
J_wheels = dict(r=.5, w=.34, x=1.0, z=[-1.95, .95, 2.1], gap=.05, hub="#c8ccd4")
J_glass = {"from": -2.88, "to": -.86, "roof": [-2.42, -1.0], "b": 3.2, "sill": .16, "side": 40, "pillar_lo": 34, "pillar_hi": 48, "frame": .1, "color": "#141c26"}
def curve(pts, n=5):   # Catmull-Rom through an open line of points
    out, q = [], [pts[0], *pts, pts[-1]]
    for i in range(1, len(q) - 2):
        for k in range(n):
            t = k / n; out.append(tuple(.5 * (2 * q[i][a] + (q[i + 1][a] - q[i - 1][a]) * t + (2 * q[i - 1][a] - 5 * q[i][a] + 4 * q[i + 1][a] - q[i + 2][a]) * t * t + (3 * q[i][a] - q[i - 1][a] - 3 * q[i + 1][a] + q[i + 2][a]) * t ** 3) for a in (0, 1)))
    return out + [pts[-1]]
def scythe(x, y, z):   # the blade lies flat: a curve that sweeps back, the hub's boss
    outer = [(-.12, .0), (-.2, .3), (-.12, .62), (.1, .88), (.42, 1.02)]; inner = [(.3, .84), (.16, .58), (.1, .3), (.12, .0)]
    p = [poly(x, y, z, [[a, b] for a, b in curve(outer) + curve(inner)], .035, "chrome_blade", "#e8ecf2", True, roll=-90), lathe(x + .02, y, z, [[0, .12], [.07, .12], [.1, .08], [.13, .07], [.13, -.06], [.11, -.08], [0, -.08]], "steel", "#5a5c60", "x", True, 22), poly(x, y + .02, z, [[-.13, .02], [-.21, .3], [-.13, .62], [-.08, .6], [-.15, .3], [-.07, .02]], .03, "light_dim_blood", "#7a1410", True, roll=-90)]
    return p
def stacks(z=-.62):
    return [cyl(.95, 1.75, z, .1, 1.9, "chrome", "#d0d4dc", m=True), cyl(.95, 1.5, z, .15, .9, "chrome_cage", "#a8acb4", m=True), cyl(.95, 2.74, z + .02, .12, .16, "steel_dark", "#2a2a2c", m=True)]
def knife(z=-1.7):
    return [poly(0, 2.3, z, [[-.85, .02], [.55, .0]] + curve([(.55, .2), (.1, .33), (-.4, .29), (-.7, .18), (-.85, .03)]), .05, "chrome_blade", "#e8ecf2"), box(0, 2.38, z + .82, .1, .2, .56, "handle", "#4a2f1c", bevel=.03), ball(.052, 2.38, z + .7, .03, "gilt", "#b8962e", True), ball(.052, 2.38, z + .95, .03, "gilt", "#b8962e", True), box(0, 2.38, z + .54, .13, .28, .06, "gilt", "#b8962e", bevel=.02)]
def load(z=1.5):   # a rack of tyres
    p = [tyre(sx * .52, .98 + .24 * k, z + dz, .46, .13) for k in range(3) for sx in (-1, 1) for dz in (-.5, .5)]
    return p + [box(1.02, 1.3, z, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.3, z - .98, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.3, z + .98, .06, .62, .06, "steel", "#5a5c60", True, bevel=.01), box(1.02, 1.58, z, .05, .05, 2.0, "steel", "#5a5c60", True, bevel=0)]
def jackknife(stage):
    p = [box(0, .92, 1.1, 1.5, .08, 3.4, "deck", "#2a2c30", bevel=.01), box(.86, .78, 1.1, .2, .16, 3.5, "steel_dark", "#3a3c40", True, bevel=.02)]
    p += [cyl(1.0, .6, -.45, .27, .9, "chrome", "#c8ccd4", "z", True), ladder(1.04, .5, 1.0, -1.32, .4, 2)[0], horn(.3, 2.36, -1.75, 1.1)] + flaps(1.0, 2.72, .4, .46, .44)
    p += [lathe(1.13, 1.5, -.72, [[0, -.36], [.12, -.36], [.16, -.3], [.16, .3], [.12, .36], [0, .36]], "chrome", "#c8ccd4", "y", True, 18), box(1.0, .62, .45, .24, .34, .7, "toolbox", "#8a8d92", True, bevel=.02), box(1.125, .62, .45, .012, .06, .16, "steel_dark", "#2a2a2c", True, bevel=.004)]
    p += [box(1.0, .5, -1.3, .28, .05, .44, "steel_dark", "#3a3c40", True, bevel=.01), hose([[.2, 1.1, -.72], [.3, 1.5, -.5], [.25, 1.0, -.2]]), hose([[-.05, 1.1, -.72], [0, 1.6, -.5], [.02, 1.0, -.2]], .018, "#a02018"), box(.98, 1.12, 2.55, .1, .1, .5, "steel_dark", "#2c2e32", True, bevel=.02)]
    p += [box(0, .42, -2.92, 2.24, .22, .2, "chrome", "#c8ccd4", bevel=.05), poly(0, 1.06, -2.93, [[-.34, 0], [0, .2], [.34, 0], [0, -.06]], .03, "chrome", "#e8ecf2", yaw=90)]
    p += [box(x, 2.3, -2.4, .1, .07, .08, "light_marker", "#ffa020", x > 0, bevel=0) for x in (0, .35, .7)] + [box(0, 2.18, -2.72, 1.9, .05, .3, "trim", "#18181c", pitch=-12, bevel=.01)]
    p += [box(0, .42, 2.94, 2.0, .3, .05, "steel", "#6a6d72", bevel=.015), tail(.85, 1.02, 2.94), box(.42, 2.28, -1.2, .3, .05, .5, "vent", "#18181a", True, bevel=.01)]
    p += [dict(kind="band", mat="paint1", y=.98, h=.09, z=[-2.6, -.95], mirror=True)]
    if stage == 1:
        for z in J_wheels["z"][:2]: p += scythe(1.24, .5, z)
    if stage <= 2: p += chain((-1.0, 1.62, .55), (1.0, 1.62, .55), -.06, 16, .02) + chain((-1.0, 1.62, 2.45), (1.0, 1.62, 2.45), -.06, 16, .02) + load() + knife()
    if stage == 3: p += [tyre(-.2, 1.02, 1.8, .46, .13, roll=8), box(1.02, 1.1, .6, .06, .3, .06, "steel", "#5a5c60", bevel=.01, roll=25), box(0, 2.3, -.9, .3, .05, .16, "steel", "#5a5c60", bevel=.01), cyl(-.95, 1.2, -.62, .1, .7, "chrome", "#d0d4dc"), cyl(-.95, 1.58, -.62, .11, .1, "soot", "#151515"), box(-.6, 2.27, -1.9, .5, .02, .7, "soot", "#141414", yaw=15, bevel=0)]
    else: p += stacks()
    monster("boss_jackknife" + ("" if stage == 1 else f"_{stage}"), J_body, J_wheels, p, J_glass, len=5.8, wid=2.2, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"},
            detail=detail(dict(doors=[[-2.5, -1.28]], sill=.66, handles="chrome", handle_down=.12, mirror=dict(z=-2.62, mat="chrome", size=[.13, .42, .13], up=.42), wiper=.7, plates=[None, .72]), [mouth(.66, .58, 1.0, 6, up=False, sw=.045), square_lamp([[.76, .62], [.98, .64], [1.0, .88], [.77, .88]], [[.88, .76, .085]])],
                dict(z=-1.86, dash=-2.5, cloth="#5a2418", floor=.82, wall=-1.06), creases=[dict(line=[[-2.7, 1.28], [-1.0, 1.3]], h=.016, up=.05, down=.16, fade=.2)]))
for s in (1, 2, 3): jackknife(s)
piece("shed_scythe", scythe(0, .1, 0)[:2]); [x.pop("mirror") for x in SPEC["shed_scythe"]["parts"]]
piece("shed_stack", shift([x for x in stacks(0)], -.95, -.8, 0)); [x.pop("mirror", None) for x in SPEC["shed_stack"]["parts"]]
piece("shed_knife", shift(knife(0), 0, -2.2, 0)); MODELS.append("model haz_tyre\n  part tyre r=0.46 w=0.28 wear=0.15 roll=90 y=0.46\n  part lathe pts=\"0,-0.06;0.12,-0.06;0.2,-0.02;0.26,-0.1;0.28,-0.1;0.28,0.1;0.26,0.1;0.2,0.03;0,0.03\" seg=20 roll=90 y=0.46 color=#7a7d82 mat=metal\n")   # the forge's own tyre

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
    p = [horn(.52, 2.1, -h + 1.35, 1.0)] + spot(.62, 1.24, -h + .1, .075) + flaps(.98, h - .32, .36, .44, .43)
    p += [bar(.46, .22, .16, [[-1.1, -h + .12], [-.9, -h - .1], [.9, -h - .1], [1.1, -h + .12]], "chrome", "#c8ccd4"), box(0, 2.02, -h + 1.3, 1.5, .05, .4, "trim", "#18181c", bevel=.01)]
    p += [box(x, 2.08, -h + 1.15, .1, .07, .08, "light_marker", "#ffa020", x > 0, bevel=0) for x in (0, .32, .64)] + [tail(.85, .8, h + .02)]
    p += [cyl(1.02, .62, (-h + 2.75) if stage < 3 else .55, .22, .8 if stage < 3 else .5, "chrome", "#c8ccd4", "z", True)]
    if stage < 3:
        p += tank() + [box(.7, .92, 1.05, .16, .14, 3.7, "steel_dark", "#3a3c40", True, bevel=.02), box(0, .82, h + .06, 1.9, .3, .06, "steel", "#4a4d52", bevel=.02), cyl(.6, .72, h + .05, .1, .16, "gilt", "#a8703a", "z")]
        p += ladder(-.55, .95, 2.52, h - .06, .36, 7, back=-.3) + [tube([[1.0, 1.2, -.6], [1.03, 1.2, .2], [1.0, 1.2, 2.6]], .025, "chrome", "#c8ccd4", True, 7), cyl(.98, 1.2, -.2, .05, .12, "gilt", "#a8703a", "x", True), lathe(.98, .74, -.55, [[0, -.25], [.07, -.25], [.085, -.2], [.085, .14], [.04, .2], [.03, .27], [0, .27]], "extinguisher", "#b81a18", "y", True, 14)]
        for k in range(3): p += [dict(kind="ring", at=[1.03, 1.02 + .0 * k, .95 + .05 * k], r=.2 - .02 * k, thick=.03, mat="rubber", color="#18181a", axis="x")] if False else [hose([[1.04, 1.12 - .06 * k, .5], [1.07, .98 - .06 * k, .9], [1.07, .98 - .06 * k, 1.7], [1.04, 1.12 - .06 * k, 2.1]], .03, "#18181a", True)]
        p += [lathe(x, 2.72, 1.05 + z, [[0, 0], [.05, 0], [.05, .1], [.09, .11], [.09, .14], [.03, .16], [0, .16]], "gilt", "#a8703a", "y", False, 12) for x, z in ((.16, -.1), (-.14, .15))] + bolts([(math.sin(a) * .72, 1.68 + math.cos(a) * .72, 3.03) for a in [k * math.pi / 6 for k in range(12)]], .026)
        if stage == 1: p += nozzle()
        else: p += [box(0, .84, -h - .08, .4, .3, .06, "soot", "#101010", bevel=.01), box(.25, 1.3, 2.5, .5, .5, .04, "soot", "#141210", yaw=0, bevel=0)] + [ball(.91, 1.5, .3 + k * .7, .05, "hole", "#0a0a0a", True) for k in range(4)]
    else: p += [box(0, .9, 1.1, 1.5, .1, 1.5, "deck", "#2a2c30", bevel=.01), cyl(0, 1.0, .9, .42, .1, "steel_dark", "#18181a"), box(.6, 1.0, 1.7, .5, .1, .4, "scrap", "#c0c4cc", yaw=25, bevel=.01), box(0, .92, 1.5, 1.4, .02, .8, "soot", "#0c0c0c", bevel=0), tube([[.4, .95, .5], [.5, 1.3, .7], [.35, 1.2, 1.2]], .04, "gilt", "#a8703a")]
    w = dict(r=.48, w=.32, x=.98, z=[-2.1, 1.05, 2.2] if stage < 3 else [-1.0, 1.2], gap=.05, hub="paint3")
    monster("boss_inferno" + ("" if stage == 1 else f"_{stage}"), I_body(L), w, p, I_glass(L), len=L, wid=2.14, paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"},
            detail=detail(dict(hood=dict(z=[-h + .14, -h + .56], k=.8), doors=[[-h + 1.02, -h + 1.94]], sill=.6, handles="chrome", handle_down=.13, mirror=dict(z=-h + 1.0, mat="trim", color="#18181c", size=[.13, .32, .13], up=.26), wiper=.6, plates=[None, .66]), [mouth(.58, .7, .99, 11), round_lamp(.83, .85, .115)],
                dict(z=-h + 1.42, dash=-h + .84, cloth="#30282a", floor=.58, wall=-h + 1.98), creases=[dict(line=[[-h + .1, .94], [-h + 2.0, 1.0]], h=.018, up=.05, down=.2, fade=.2)]))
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
def bottle(x, y, z, s=1.0, pitch=0, yaw=0, m=False): return [lathe(x, y, z, [[0, -.3 * s], [.09 * s, -.3 * s], [.09 * s, .06 * s], [.035 * s, .18 * s], [.03 * s, .3 * s], [0, .3 * s]], "bottle", "#1c4a2a", "y", m, 16, pitch=pitch, yaw=yaw), lathe(x, y, z, [[.0915 * s, -.2 * s], [.0935 * s, -.19 * s], [.0935 * s, -.01 * s], [.0915 * s, 0]], "label", "#e8dcc0", "y", m, 16, pitch=pitch, yaw=yaw, open=True), lathe(x, y, z, [[.037 * s, .17 * s], [.04 * s, .31 * s], [0, .33 * s]], "gilt", "#d4af37", "y", m, 10, pitch=pitch, yaw=yaw)]
GOLD = "#d4af37"
def sictransit(stage):
    L = 6.6 if stage < 3 else 4.0; h = L / 2
    p = [bar(.4, .12, .1, [[-.92, -h + .16], [-.7, -h - .05], [.7, -h - .05], [.92, -h + .16]], "gilt", GOLD)]
    p += [box(0, .92, -h + .22, .03, .16, .03, "gilt", GOLD, bevel=0), ball(0, 1.03, -h + .22, .06, "gilt", GOLD), poly(0, 1.0, -h + .24, [[0, 0], [.2, .1], [.26, .2], [.1, .12]], .26, "gilt", GOLD)]
    p += [dict(kind="band", mat="gilt", color=GOLD, y=.72, h=.05, z=[-h + .4, h - (.4 if stage < 3 else .02)], mirror=True), dict(kind="band", mat="paint1", y=.4, h=.12, z=[-h + .7, h - (.7 if stage < 3 else .02)], mirror=True)]
    p += [box(.4, 1.46, -h + 3.0, .05, .04, 1.4 if stage < 3 else .9, "gilt", GOLD, True, bevel=0)]
    p += [tube([[.6, .8, -h + .5], [.62, 1.05, -h + .5]], .01, "chrome", "#c8ccd4", True, 6), poly(.62, 1.0, -h + .5, [[0, -.05], [.2, -.03], [.2, .05], [0, .05]], .006, "flag", "#7a1420", True)] + [cyl(.4, .2, h - .1, .035, .3, "chrome", "#c8ccd4", "z", True)] * (stage < 3)
    if stage < 3:
        p += [box(0, 1.46, .2, .9, .03, .8, "trim", "#101014", bevel=.01), box(0, .92, h - .3, 1.3, .03, .05, "gilt", GOLD, bevel=0), tube([[-.5, 1.42, h - 1.7], [-.62, 1.62, h - 1.3], [.62, 1.62, h - 1.3], [.5, 1.42, h - 1.7]], .014, "chrome", "#c8ccd4", sides=6), bar(.4, .12, .1, [[-.9, h - .12], [-.7, h + .05], [.7, h + .05], [.9, h - .12]], "gilt", GOLD)]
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
    monster("boss_sictransit" + ("" if stage == 1 else f"_{stage}"), S_body(L, stage == 3), w, p, g, len=L, wid=1.98,
            detail=detail(dict(hood=dict(z=[-h + .16, -h + 1.5], k=.8), doors=[[-h + 1.66, -h + 2.76]] + ([[h - 2.6, h - 1.5]] if stage < 3 else []), sill=.34, handles="chrome", handle_down=.1, mirror=dict(z=-h + 1.82, mat="gilt", color=GOLD, size=[.17, .11, .1]), wiper=.56, plates=[None, .56] if stage < 3 else [None, None], **({"boot": dict(z=[h - .62, h - .06], k=.8), "bumper": [.5, .52]} if stage < 3 else {})),
                [mouth(.36, .47, .75, 13, ("gilt", GOLD), bezel=("gilt", GOLD)), square_lamp([[.47, .58], [.84, .6], [.87, .7], [.48, .73]], [[.56, .652, .05], [.70, .652, .05]])] + ([tails(.36, .86, .76, .84)] if stage < 3 else []),
                dict(z=-h + 2.45, dash=-h + 1.78, cloth="#7a1420", floor=.34, wall=-h + 3.05), flare=(.016, .05), rim=.012, rim_mat=["gilt_rim", GOLD], creases=[dict(line=[[-h + .1, .74], [h - .1, .84]], h=.012, up=.04, down=.16, fade=.3)]))
for s in (1, 2, 3): sictransit(s)
piece("shed_crate", [box(0, .03, 0, .96, .05, .62, "wood", "#5a3a22", bevel=.008)] + [box(0, y, sz * .32, .98, .1, .025, "wood", "#5a3a22", bevel=.008) for y in (.11, .24) for sz in (-1, 1)] + [box(sx * .49, y, 0, .025, .1, .62, "wood2", "#4a2e1a", bevel=.008) for y in (.11, .24) for sx in (-1, 1)] + [box(sx * .46, .16, sz * .29, .05, .28, .05, "wood2", "#4a2e1a", bevel=.008) for sx in (-1, 1) for sz in (-1, 1)] + sum((bottle(x, .36, z) for x in (-.34, -.11, .12, .35) for z in (-.15, .15)), []))
def half_limo():   # the back half, standing on its axle
    L = 2.9; h = L / 2
    b = mod([[-h, .27], [h - .25, .27], [h, .42]], [[-h, .88], [h - .8, .9], [h, .86]], [[-h, 1.44], [h - 1.6, 1.44], [h - 1.3, 1.36], [h - .85, 1.05], [h - .6, .98], [h - .1, .95], [h, .86]],
            [[-h, .16], [h - 1.5, .16], [h - .9, .06], [h - .6, 0], [h, 0]], n_low=4.6, n_up=5, tuck=.08, corner_front=.02, inset_front=0, corner_rear=.3, inset_rear=.12)
    p = [box(0, .72, -h - .01, 1.6, .74, .05, "hole", "#0a0a0c", bevel=0), box(.42, .62, -h - .05, .5, .5, .16, "velvet", "#7a1420", True, bevel=.05), box(.6, .8, h + .01, .5, .09, .05, "light_dim_tail", "#8a1810", True, bevel=.01), bar(.4, .12, .1, [[-.9, h - .12], [-.7, h + .05], [.7, h + .05], [.9, h - .12]], "gilt", GOLD), cyl(.87, .38, .4, .38, .26, "rubber", None, "x", True), cyl(.94, .38, .4, .2, .2, "gilt", GOLD, "x", True), dict(kind="band", mat="gilt", color=GOLD, y=.72, h=.05, z=[-h + .02, h - .4], mirror=True)]
    for k, (x, y) in enumerate(((-.86, .8), (-.6, 1.36), (-.1, 1.42), (.4, 1.4), (.86, .9), (.4, .3), (-.4, .3))): p.append(poly(x, y, -h + .02, [[0, -.1], [-.14 - .05 * (k % 3), .03], [-.05, .05], [0, .12]], .2, "paint0" if k % 2 else "steel_dark", None if k % 2 else "#3a3c40"))
    SPEC["shed_limo"] = dict(seed=3, len=L, wid=1.98, wheels=dict(r=.38, w=.26, x=.87, z=[.4], gap=.04), body=b, paint={"body": "paint0", "roof": "paint0"}, parts=p, glass={"from": -h + .03, "to": h - .92, "roof": [-h, h - 1.42], "b": -.6, "bwidth": .06, "sill": .08, "side": 44, "pillar_lo": 36, "pillar_hi": 50, "frame": .06, "color": "#0c1014"}, ao=24, standing=True)
    MODELS.append("model shed_limo\n  part box w=0.4 h=0.3 d=0.4 y=0.15 color=#5a5c60\n")
half_limo()
piece("haz_bottle", bottle(0, .24, 0, 2.6, 90) + [ball(0, .24, .8, .1, "foam", "#f4f0e0")])
STAND = "\n  part box w=0.4 h=0.3 d=0.4 y=0.15 color=#5a5c60\n"   # their bodies come from tools/props3d/figures.py
MODELS.append("model boss_gunner" + STAND); MODELS.append("model roof_gunner" + STAND)

# ------------------------------------------------------------------------------------------------- Triage (Major Casualty)
T_body = mod([[-3.0, .62], [-2.85, .45], [2.85, .5], [3.0, .6]], [[-3.0, 1.0], [-2.7, 1.12], [-2.0, 1.2], [-.6, 1.22], [-.45, 1.08], [-.3, .98], [3.0, .98]],
             [[-3.0, 1.08], [-2.9, 1.2], [-2.6, 1.28], [-2.05, 1.32], [-1.8, 1.62], [-1.55, 1.92], [-1.35, 1.98], [-.72, 1.98], [-.58, 1.85], [-.48, 1.3], [-.36, 1.02], [3.0, 1.0]],
             [[-3.0, .02], [-2.05, .04], [-1.6, .1], [-.7, .1], [-.45, .02], [3.0, 0]], n_low=7, n_up=7, corner_front=.2, inset_front=.1, tuck=.03)
def track():
    prof = [[-1.55, .5], [-1.4, .16], [-1.1, .04], [1.1, .04], [1.4, .16], [1.55, .5], [1.4, .8], [1.1, .9], [-1.1, .9], [-1.4, .8]]; inner = [[a * .93, .47 + (b - .47) * .86] for a, b in prof]; n = len(prof); p = []
    p += [poly(.98, 0, 1.4, inner, .36, "steel_dark", "#24262a", True)]
    seg = [(prof[i], prof[(i + 1) % n]) for i in range(n)]; lens = [math.dist(a, b) for a, b in seg]; L = sum(lens); m = 46
    for k in range(m):   # one plate a link, a bar across it
        d = L * k / m; i = 0
        while d > lens[i]: d -= lens[i]; i += 1
        (az, ay), (bz, by) = seg[i]; t = d / lens[i]; z, y = az + (bz - az) * t, ay + (by - ay) * t; pit = math.degrees(math.atan2(by - ay, bz - az)); nz, ny = (by - ay) / lens[i], -(bz - az) / lens[i]
        p += [box(.98, y, 1.4 + z, .44, .045, L / m * .86, "rubber", "#1c1c1f", True, pitch=pit, bevel=.006), box(.98, y + ny * .03, 1.4 + z + nz * .03, .44, .035, .035, "rubber2", "#2a2a2e", True, pitch=pit, bevel=.0)]
    for dz in (-1.02, -.34, .34, 1.02): p += [lathe(1.1, .36, 1.4 + dz, [[0, .1], [.1, .1], [.12, .05], [.26, .07], [.3, .05], [.3, -.1], [0, -.1]], "steel", "#5a5d62", "x", True, 20)]
    for dz in (-1.24, 1.24): p += [lathe(1.1, .52, 1.4 + dz, [[0, .1], [.08, .1], [.1, .05], [.22, .06], [.25, .04], [.25, -.1], [0, -.1]], "steel", "#6a6d72", "x", True, 18)]
    return p + [box(.98, .985, 1.4, .5, .05, 2.7, "steel_dark", "#33363a", True, bevel=.015)]
def heart(x0, y, z, s=.05):   # broken in two, lying on a roof, its tip backwards
    rim = [(16 * math.sin(t) ** 3 * s, -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) * s) for t in [math.pi * k / 14 for k in range(15)]]
    crack = [(.0, .62), (.1, .42), (-.09, .22), (.1, .0), (-.07, -.16)]
    out = [poly(x0 + .05, y, z, [[b, a] for a, b in rim + [(a, b) for a, b in crack]], .03, "light_dim_heart", "#c01818", roll=-90, yaw=4), poly(x0 - .05, y, z, [[b, -a] for a, b in rim] + [[b, a] for a, b in crack], .03, "light_dim_heart", "#c01818", roll=-90, yaw=-6)]
    return out
def ward(y=1.0, z=1.25):
    p = [box(0, y + .62, z, 2.24, 1.24, 3.3, "paint1", bevel=.07), box(0, y + 1.26, z, 1.9, .05, 3.0, "roof_pad", "#c8c8c0", bevel=.02)]
    p += heart(0, y + 1.29, z + .1)
    p += [tube([[1.135, y + .75 + v, z + u] for u, v in ((-1.35, 0), (-.5, 0), (-.38, .12), (-.26, 0), (-.18, 0), (-.08, -.12), (.06, .42), (.2, -.3), (.3, 0), (.42, 0), (.54, .1), (.66, 0), (1.35, 0))], .032, "heartbeat", "#c01818", True, 6), box(1.14, y + .3, z, .02, .1, 3.2, "stripe", "#f0a020", True, bevel=0)]
    p += [box(0, y + .6, z + 1.67, 1.5, 1.0, .04, "steel", "#8a8d90", bevel=.01), box(0, y + .6, z + 1.7, .04, 1.0, .03, "trim", "#18181c", bevel=0), box(.86, y + 1.1, z + 1.66, .2, .1, .06, "light_blue", "#3060ff", True, bevel=.01), box(.7, y + 1.34, z + 1.1, .5, .2, .6, "kit", "#6a6a52", True, bevel=.05), cyl(-.75, y + 1.38, z - 1.1, .12, .8, "oxygen", "#d8dce4", "z"), cyl(-.48, y + 1.38, z - 1.1, .12, .8, "oxygen2", "#2a7a4a", "z")]
    return p
def triage(stage):
    p = track() + [box(0, .8, -3.05, 2.36, .5, .14, "armour", "#4a4d50", bevel=.04)] + [box(-.9 + k * .3, .8, -3.14, .08, .48, .05, "steel_dark", "#26282c", bevel=.01) for k in range(7)]
    p += [box(0, 1.325, -2.34, 1.5, .035, .42, "armour", "#4a4d50", bevel=.012)] + bolts([(sx * .68, 1.35, z) for sx in (-1, 1) for z in (-2.5, -2.34, -2.18)] + [(sx * .5, 1.35, -2.5) for sx in (-1, 1)], .02) + spot(.98, 2.1, -.95, .07) + [tube([[-.96, 1.96, -.8], [-.99, 2.9, -.6], [-1.0, 3.5, -.2]], .009, "steel_dark", "#1c1c1e", sides=5), box(.62, 2.06, -1.1, .3, .001, .2, "trim", "#18181c", True, bevel=0),
          box(1.0, .72, -.95, .24, .05, .7, "steel_dark", "#3a3c40", True, bevel=.012), box(.62, 2.06, -1.1, .3, .14, .2, "light_blue", "#3060ff", True, bevel=.03), box(0, 2.02, -1.1, 1.7, .06, .3, "trim", "#18181c", bevel=.01), box(1.1, .62, -.4, .2, .3, .5, "armour", "#4a4d50", True, bevel=.03)]
    p += [ball(0, 1.2, -3.06, .13, "bone", "#e4e0d0"), box(0, 1.08, -3.1, .13, .08, .1, "bone", "#e4e0d0", bevel=.01), ball(.05, 1.22, -3.17, .032, "light_eye", "#ff2010", True)]
    if stage < 3:
        p += ward() + ladder(-.72, 1.05, 2.3, 2.98, .34, 6) + [tube([[1.16, 1.98, -.25], [1.2, 2.0, -.2], [1.2, 2.0, 2.7], [1.16, 1.98, 2.75]], .022, "chrome", "#c8ccd4", True, 7), box(1.135, 1.98, .2, .02, .22, .62, "pane", "#141c26", True, bevel=.01), box(1.135, 1.98, 2.25, .02, .22, .62, "pane", "#141c26", True, bevel=.01)]
        p += [box(1.14, 2.105, z, .03, .025, .68, "trim", "#18181c", True, bevel=0) for z in (.2, 2.25)] + [box(1.14, 1.855, z, .03, .025, .68, "trim", "#18181c", True, bevel=0) for z in (.2, 2.25)] + bolts([(sx * 1.13, y, z) for sx in (-1, 1) for y in (1.16, 2.12) for z in (-.3, .75, 1.75, 2.8)], .022) + [lathe(.0, 2.27, 2.35, [[0, 0], [.17, 0], [.17, .07], [.24, .09], [.22, .14], [0, .17]], "steel", "#8a8d90", "y", False, 18)]
    if stage == 2: p += [cyl(0, 2.28, .5, .5, .06, "soot", "#101010")]
    if stage == 3: p += [box(0, 1.04, 1.3, 2.0, .06, 3.1, "deck", "#3a3c40", bevel=.01), box(.55, 1.22, 1.3, .62, .1, 1.8, "stretcher", "#e0e0d8", bevel=.02), box(.55, 1.32, .6, .5, .1, .3, "pillow", "#f4f4f0", bevel=.03), box(-.5, 1.12, 2.2, .7, .1, .5, "scrap", "#c8c8c0", yaw=20, bevel=.01), box(1.0, 1.24, 1.3, .06, .36, 3.0, "paint1", None, True, bevel=0), cyl(-.6, 1.2, .6, .12, .8, "oxygen2", "#2a7a4a", "z", yaw=30), box(-.2, 1.08, 1.4, 1.0, .02, 1.4, "soot", "#141414", bevel=0)]
    w = dict(r=.46, w=.32, x=.98, z=[-1.95], gap=.06, hub="paint3")
    monster("boss_triage" + ("" if stage == 1 else f"_{stage}"), T_body, w, p, {"from": -2.02, "to": -.5, "roof": [-1.42, -.66], "b": 4.0, "sill": .14, "side": 40, "pillar_lo": 34, "pillar_hi": 48, "frame": .1, "color": "#141c26"}, len=6.0, wid=2.2, detail=detail(dict(hood=dict(z=[-2.86, -2.1], k=.8), doors=[[-1.72, -.62]], sill=.62, handles="black", handle_down=.14, mirror=dict(z=-1.78, mat="trim", color="#18181c", size=[.13, .32, .13], up=.26), wiper=.6, plates=[None, .74]),
            [round_lamp(.76, 1.075, .085), tails(.7, .98, .86, .95)], dict(z=-1.2, dash=-1.76, cloth="#3a4030", floor=.6, wall=-.64)), paint={"body": "paint0", "roof": "paint0", "lips": "flare", "lips_color": "#18181c"})
for s in (1, 2, 3): triage(s)
turret = [lathe(0, .16, 0, [[0, -.16], [.6, -.16], [.64, -.12], [.63, .02], [.55, .14], [.38, .215], [0, .235]], "paint0", None, "y", seg=30), lathe(0, .02, 0, [[.6, -.04], [.67, -.04], [.67, .03], [.6, .04]], "steel_dark", "#33363a", "y", seg=30),
    lathe(0, .17, -.58, [[0, -.2], [.12, -.2], [.17, -.12], [.2, .1], [.2, .2], [0, .2]], "armour", "#4a4d50", "z", seg=20), lathe(0, .17, -1.3, [[0, .75], [.095, .75], [.09, .2], [.07, .18], [.066, -.62], [0, -.62]], "gunmetal", "#2a2c30", "z", seg=18), lathe(0, .17, -2.0, [[0, .14], [.075, .14], [.115, .1], [.115, .04], [.085, .02], [.085, -.02], [.115, -.04], [.11, -.12], [.05, -.12], [.05, .05], [0, .05]], "gunmetal", "#1a1c20", "z", seg=18),
    lathe(-.2, .38, .16, [[0, -.02], [.2, -.02], [.21, .02], [.18, .05], [0, .06]], "steel", "#5a5c60", "y", seg=20), box(-.2, .45, .16, .16, .02, .03, "steel_dark", "#2a2c30", bevel=.006), box(.26, .39, .1, .13, .12, .16, "steel_dark", "#3a3c40", bevel=.025), box(.26, .4, .015, .09, .05, .012, "glass", "#141c26", bevel=.004), hose([[.62, .1, .2], [.7, .05, .4], [.5, -.05, .55]])]
turret += [cyl(sx * (.5 + .06 * k), .26 - .03 * k, -.36 + .08 * k, .035, .16, "gunmetal", "#2a2c30", "z", pitch=-25) for sx in (-1, 1) for k in range(3)] + bolts([(math.sin(a) * .5, .335, math.cos(a) * .5) for a in [k * math.pi / 7 + .2 for k in range(14)]], .016) + [tube([[.4, .3, .3], [.42, .9, .4], [.43, 1.3, .5]], .007, "steel_dark", "#1c1c1e", sides=5)]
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
        s["parts"] += [poly(0, 1.79, 1.2, [[-1.15, -.5], [-.9, .1], [-1.2, .55], [-.4, .72], [.1, .62], [.6, .74], [1.1, .6], [1.0, .1], [1.2, -.4], [.5, -.72], [-.1, -.6], [-.7, -.74]], .035, "hole", "#0a0806", roll=-90)] + [poly(0, y, 1.2, [[a * k, b * k] for a, b in ((-1.0, -.2), (-1.0, .2), (-.45, .37), (1.0, .2), (1.0, -.2), (-.45, -.37))], t, "coffin_wood" + n, c, roll=-90) for y, k, t, n, c in ((1.83, 1.0, .14, "", "#4a2c1a"), (1.915, 1.05, .035, "2", "#5e3a22"), (1.95, .86, .04, "2", "#5e3a22"), (1.985, .7, .035, "", "#4a2c1a"))] + [box(0, 2.01, 1.0, .06, .02, .7, "gilt", "#b8962e", bevel=.004), box(0, 2.01, .86, .3, .02, .06, "gilt", "#b8962e", bevel=.004), tube([[.36, 1.85, .55], [.43, 1.8, .6], [.43, 1.8, .8], [.36, 1.85, .85]], .014, "gilt", "#b8962e", True, 6), tube([[.27, 1.85, 1.5], [.34, 1.8, 1.55], [.33, 1.8, 1.75], [.25, 1.85, 1.8]], .014, "gilt", "#b8962e", True, 6), box(.89, 1.42, 1.0, .02, .3, 2.3, "light_dim_ember", "#c84010", True, bevel=0)]
        s.setdefault("regions", []).append({"mat": "soot", "color": "#15110e", "z": [-.6, 2.6], "up": .4})
    name = "boss_undertaker_%d" % stage
    s["body"] = dict(s["body"]); s["detail"]["whole"] = True; SPEC[name] = s
    MODELS.append(f"model {name}\n  part wheel r=0.42 w=0.28 x=0.98 z=-2.0 front=1 style=cap hub=#b8962e\n  part wheel r=0.42 w=0.28 x=0.98 z=1.95 style=cap hub=#b8962e\n")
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
        for name, code, line in ex.map(build, [k for k in SPEC if k.startswith(tuple(pre.split(",")))]): print("ok " if code == 0 else "BAD", line)
main()
