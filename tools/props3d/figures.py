"""The figures of the roadside: statues, gnomes, skulls, animals (docs/DESIGN.md "Round parts and shells"). Each is grown from
capsules, eggs and robes (sdf.py) and saved as assets/props/NAME.glb for `part shell of=NAME`.

Usage: python tools/props3d/figures.py [PREFIX]
"""
import math, os, sys, time
from concurrent.futures import ProcessPoolExecutor
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sdf import Figure, noise
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "assets", "props")
FIG = {}
def fig(f): FIG[f.__name__] = f; return f

def moss(F, col="#4e5a3a", amount=0.75, freq=2.2):   # what grows on stone: on top and in the wet
    F.stain(col, lambda p, n: (noise(p, freq, 9) - 0.52) * 4 + n[:, 1] * 0.5 - 0.1, amount)
    return F.stain("#3a3936", lambda p, n: (noise(p * [1, 0.25, 1], freq * 2.4, 5) - 0.58) * 5, 0.55)   # rain's streaks

# ------------------------------------------------------------------------------------------------------------ statues
def mourner(c, seed, cell):
    """A robed woman, 2 m tall, her feet at y = 0; the arms are the statue's own."""
    F = Figure(cell, c, 0.05)
    F.turned([(.46, 0), (.43, .12), (.36, .42), (.27, .85), (.205, 1.12), (.2, 1.2)], folds=11, deep=.17, twist=.7, wander=.45, seed=seed)
    F.turned([(.2, 1.1), (.235, 1.32), (.215, 1.48), (.12, 1.58)], sz=.74, folds=9, deep=.05, wander=.4, seed=seed + 1, k=.06)
    F.ring((0, 1.16, 0), .2, .024, k=.02)   # the girdle
    F.limb((-.16, 1.52, .01), (.16, 1.52, .01), .075)
    F.limb((.14, .05, -.42), (.15, .06, -.5), .05, .04, mirror=True, k=.02)   # toes under the hem
    return F

def head(F, at, tilt, hair=True, seed=1):
    """A bowed head: tilt in degrees forward."""
    x, y, z = at; a = math.radians(tilt); fw, up = np.array([0, -math.sin(a), -math.cos(a)]), np.array([0, math.cos(a), -math.sin(a)]); o = np.array(at, float)
    F.limb((x, y - .22, z + .05), o, .06, .055, k=.04)
    F.egg(o, (.095, .13, .115), (0, -tilt, 0), k=.03)
    F.egg(o + up * -.075 + fw * .045, (.06, .055, .06), (0, -tilt, 0), k=.03)   # the jaw
    F.limb(o + up * .02 + fw * .112, o + up * -.028 + fw * .135, .012, .018, k=.015)   # the nose
    F.limb(o + up * .035 + fw * .095 + [.02, 0, 0], o + up * .03 + fw * .085 + [.055, 0, 0], .014, k=.012, mirror=(x == 0))   # brows
    if hair:
        F.egg(o + up * .035 - fw * .03, (.118, .125, .125), (0, -tilt, 0), k=.015); F.egg(o + up * .03 - fw * .15, (.06, .06, .06), k=.03)
        F.egg(o + fw * .13 + up * -.03, (.07, .1, .07), (0, -tilt, 0), k=.02)
    return F

@fig
def fig_angel():   # weeping, its face in its hands
    F = mourner("#9a9992", 4, .05); head(F, (0, 1.78, -.07), 32)
    F.chain([(.19, 1.51, .0), (.27, 1.27, -.2), (.085, 1.62, -.27)], [.075, .066, .045], mirror=True, k=.03)
    F.limb((.265, 1.27, -.2), (.25, .98, -.16), .085, .03, mirror=True, k=.05)   # the sleeve hangs
    F.egg((.06, 1.71, -.235), (.035, .085, .03), (15, -20, -8), mirror=True, k=.02)
    return moss(F.weather(.010, 7))

@fig
def fig_mourner():   # her hands folded over a flower, looking down at the grave
    F = mourner("#aeaca2", 11, .058); head(F, (0, 1.79, -.05), 24)
    F.chain([(.19, 1.51, .0), (.26, 1.24, -.05), (.05, 1.27, -.27)], [.072, .062, .042], mirror=True, k=.03)
    F.limb((.25, 1.24, -.06), (.27, .95, -.03), .08, .03, mirror=True, k=.05)
    F.egg((.022, 1.29, -.29), (.03, .06, .035), (0, -25, 0), mirror=True, k=.02); F.limb((0, 1.32, -.31), (.01, 1.5, -.33), .012, k=.01); F.egg((.01, 1.53, -.335), .04, k=.01)
    F.turned([(.17, 1.45), (.18, 1.62), (.15, 1.86), (.05, 1.93)], sz=1.0, at=(0, 0, .045), folds=7, deep=.08, wander=.4, k=.02)   # a veil over the hair
    F.egg((0, 1.77, -.17), (.075, .11, .09), (0, -24, 0), k=.01); F.limb((0, 1.785, -.265), (0, 1.735, -.28), .012, .017, k=.012)
    return moss(F.weather(.008, 7), "#5a6446", .6)

@fig
def fig_reaper():   # 2.7 m, hooded, his hands round a scythe's shaft at x .42, z -.42
    F = Figure(0.066, "#45454a", .05)
    F.turned([(.62, 0), (.56, .18), (.47, .7), (.37, 1.3), (.33, 1.7), (.36, 2.02), (.27, 2.2)], folds=9, deep=.22, twist=.6, wander=.6, sz=.86, seed=3)
    F.limb((-.27, 2.07, .02), (.27, 2.07, .02), .13, k=.08)
    F.egg((0, 2.42, .02), (.235, .30, .28), (0, -14, 0), k=.06); F.limb((0, 2.62, .1), (0, 2.72, .28), .13, .03, k=.1)   # the hood and its tip
    F.egg((0, 2.36, -.26), (.145, .20, .22), (0, -14, 0), cut=True, color="#0a0a0c", k=.03)
    F.egg((0, 2.37, -.085), (.092, .115, .09), color="#cfc8b4", k=.008); F.egg((0, 2.28, -.115), (.058, .05, .06), color="#cfc8b4", k=.02)
    for s in (-1, 1): F.egg((.037 * s, 2.385, -.165), (.026, .03, .03), cut=True, color="#08080a", k=.008)
    F.egg((0, 2.335, -.175), (.012, .02, .02), cut=True, color="#08080a", k=.005)
    F.chain([(.30, 2.02, 0), (.52, 1.72, -.14), (.42, 1.86, -.4)], [.13, .115, .075], k=.06); F.limb((.5, 1.7, -.14), (.52, 1.22, -.08), .15, .03, k=.08)   # the arm up the shaft
    F.chain([(-.30, 2.02, 0), (-.36, 1.6, -.2), (.28, 1.42, -.44)], [.13, .115, .07], k=.06); F.limb((-.33, 1.58, -.2), (-.3, 1.05, -.16), .15, .03, k=.08)
    for y, a in ((1.87, 0), (1.43, 0)):   # bones round the wood
        for i in range(4): F.ring((.42, y + .035 * i - .05, -.43), .045, .016, (0, 12, 0), color="#cfc8b4", k=.006)
    return moss(F.weather(.012, 5), "#4e5a44", .5)

@fig
def fig_gargoyle():   # crouched on a 1.1 m block, its claws over the edge, y = 0 the stone it sits on
    F = Figure(0.05, "#66666a", .06)
    F.egg((0, .42, .16), (.32, .36, .34), (0, -20, 0)); F.egg((0, .74, -.06), (.34, .30, .28), (0, -20, 0), k=.12)   # belly, chest
    F.limb((-.27, .86, -.05), (.27, .86, -.05), .15, k=.1)
    F.chain([(0, .9, -.1), (0, 1.02, -.28), (0, 1.04, -.36)], [.15, .15, .18], k=.08)   # neck and skull
    F.limb((0, 1.0, -.42), (0, .93, -.64), .13, .10, k=.05); F.limb((0, .87, -.42), (0, .82, -.58), .09, .075, k=.03)   # muzzle, jaw
    F.block((0, .905, -.6), (.17, .03, .2), .01, (0, -6, 0), cut=True, color="#1c1b1b", k=.01)
    for x in (-.06, -.02, .02, .06): F.limb((x, .925, -.7), (x, .875, -.7), .016, .005, color="#a8a49a", k=.004)
    F.limb((.055, 1.12, -.5), (.15, 1.16, -.42), .04, .05, mirror=True, k=.03)   # brows
    F.egg((.085, 1.075, -.525), (.035, .03, .03), mirror=True, cut=True, color="#1a1010", k=.012)
    F.chain([(.11, 1.15, -.3), (.2, 1.36, -.24), (.24, 1.5, -.36)], [.055, .038, .012], mirror=True, k=.03, color="#4a4a4e")   # horns
    F.limb((.17, 1.06, -.3), (.34, 1.16, -.18), .05, .012, mirror=True, k=.03)
    F.chain([(.30, .84, -.06), (.40, .48, -.18), (.30, .08, -.42)], [.12, .095, .07], mirror=True, k=.05)   # arms
    F.egg((.26, .36, .08), (.15, .26, .30), (12, -30, 0), mirror=True, k=.06); F.chain([(.32, .26, -.16), (.36, .1, .08), (.34, .05, -.2)], [.10, .07, .075], mirror=True, k=.04)   # haunches
    for z0, x0 in ((-.46, .30), (-.22, .35)):
        for i in (-1, 0, 1): F.limb((x0 + .055 * i, .055, z0), (x0 + .075 * i, -.03, z0 - .12), .032, .01, mirror=True, k=.02)
    for i in range(7): F.limb((0, .98 - .09 * i, .02 + .07 * i), (0, 1.05 - .09 * i, .1 + .075 * i), .035, .008, k=.02)   # the spine's thorns
    F.chain([(0, .16, .46), (.18, .03, .56), (.38, .0, .42), (.45, -.02, .2)], [.075, .06, .045, .03], k=.04); F.egg((.46, -.02, .13), (.06, .03, .09), k=.02)
    return moss(F.weather(.014, 6), "#525e42", .6)

# ------------------------------------------------------------------------------------------------- gnomes, skulls, heads
def gnome(pose, cell=0.028):   # 0.95 m tall with its cap; paint0 the coat, paint1 the cap, paint2 the trousers
    F = Figure(cell, "paint0", .02); skin, beard, boot = "#e4b494", "#ece8e0", "#4a3222"
    for s in (-1, 1): F.limb((.065 * s, .05, -.05), (.07 * s, .05, .02), .052, .05, color=boot, k=.01); F.limb((.065 * s, .08, 0), (.06 * s, .24, 0), .058, .07, color="paint2", k=.02)
    F.turned([(.172, .20), (.168, .26), (.155, .34), (.125, .45), (.07, .52)], folds=6, deep=.05, wander=.3, k=.015); F.ring((0, .31, 0), .152, .018, color="#33241a", k=.004); F.block((0, .31, -.166), (.055, .05, .02), .006, color="#d8b040", mat="metal", k=.003)
    F.egg((0, .575, -.01), (.105, .10, .10), color=skin, k=.01); F.egg((0, .575, -.125), (.026, .024, .028), color="#d88a74", k=.008); F.egg((.062, .555, -.085), (.03, .024, .022), color="#dc9880", mirror=True, k=.012)
    F.limb((0, .52, -.075), (0, .36, -.15), .078, .02, color=beard, k=.012); F.limb((.035, .545, -.115), (.085, .52, -.085), .026, .012, color=beard, mirror=True, k=.008); F.egg((0, .57, .04), (.115, .09, .085), color=beard, k=.01)
    F.egg((.04, .605, -.098), (.011, .015, .008), color="#16181c", mat="glass", mirror=True, k=.002)
    F.ring((0, .635, 0), .098, .024, (0, -6, 0), color="paint1", k=.01); F.chain([(0, .64, 0), (0, .76, .01), (.012, .86, .035), (.05, .93, .08)], [.10, .07, .036, .012], color="paint1", k=.02)
    sh_, r = .43, (.05, .044, .036)
    if pose == "lantern": F.chain([(.13, sh_, 0), (.2, .33, -.05), (.21, .36, -.15)], r, k=.015); F.egg((.21, .36, -.17), .034, color=skin, k=.008); F.chain([(-.13, sh_, 0), (-.2, .32, .01), (-.14, .26, -.1)], r, k=.015); F.egg((-.13, .26, -.115), .034, color=skin, k=.008)
    if pose == "salute": F.chain([(.13, sh_, 0), (.25, .43, -.03), (.13, .62, -.09)], r, k=.015); F.egg((.11, .635, -.1), (.034, .02, .034), color=skin, k=.008); F.chain([(-.13, sh_, 0), (-.18, .32, 0), (-.17, .22, -.02)], r, k=.015); F.egg((-.17, .2, -.025), .034, color=skin, k=.008)
    if pose == "spade": F.chain([(.13, sh_, 0), (.2, .33, -.04), (.17, .34, -.16)], r, k=.015); F.chain([(-.13, sh_, 0), (-.2, .34, -.04), (-.04, .42, -.2)], r, k=.015); F.egg((.17, .34, -.175), .034, color=skin, k=.008); F.egg((-.02, .43, -.215), .034, color=skin, k=.008)
    return F
@fig
def gnome_lantern(): return gnome("lantern")
@fig
def gnome_salute(): return gnome("salute")
@fig
def gnome_spade(): return gnome("spade")
@fig
def gnome_salute_far(): return gnome("salute", .046)
@fig
def gnome_spade_far(): return gnome("spade", .046)

def skull(F, s=1.0, at=(0, 0, 0), jaw=True, bone="#d6ccb4", dark="#141210"):
    """A human skull, 1.0 wide = its cranium, looking to -z, at = the middle of the cranium."""
    o = np.array(at, float); P = lambda x, y, z: tuple(o + np.array((x, y, z)) * s); R = lambda *r: tuple(v * s for v in r); kw = dict(color=bone)
    F.egg(P(0, .08, .1), R(.5, .47, .62), k=.05 * s, **kw); F.egg(P(0, .02, -.32), R(.40, .34, .24), k=.12 * s, **kw)
    F.limb(P(.12, -.02, -.5), P(.34, -.06, -.42), .075 * s, .07 * s, mirror=o[0] == 0, k=.05 * s, **kw)   # brows
    F.chain([P(.33, -.26, -.42), P(.42, -.28, -.22), P(.45, -.2, .05)], R(.08, .055, .04), mirror=True, k=.05 * s, **kw)   # cheekbones
    F.egg(P(0, -.32, -.36), R(.24, .20, .20), k=.08 * s, **kw); F.block(P(0, -.46, -.44), R(.38, .16, .2), .06 * s, k=.05 * s, **kw)
    F.egg(P(.19, -.13, -.52), R(.125, .115, .16), (10, 0, 0), cut=True, color=dark, mirror=True, k=.03 * s)
    F.limb(P(0, -.22, -.58), P(0, -.30, -.6), .03 * s, .062 * s, cut=True, color=dark, k=.02 * s); F.egg(P(.44, -.1, -.1), R(.05, .12, .16), cut=True, color=bone, mirror=True, k=.05 * s)
    if jaw:
        F.chain([P(.36, -.34, .02), P(.34, -.62, -.08), P(.19, -.78, -.44), P(0, -.8, -.52)], R(.05, .075, .085, .09), mirror=True, k=.04 * s, **kw)
        F.block(P(0, -.665, -.47), R(.36, .13, .15), .05 * s, k=.03 * s, **kw)
    return F
@fig
def skull_stone():   # the fountain's: 1.7 m wide, the mouth open for the water
    F = Figure(0.085, "#98938a", .05); skull(F, 1.7, (0, 0, 0), True, "#98938a", "#161513"); F.egg((0, -.98, -.82), (.24, .1, .3), cut=True, color="#141312", k=.04)
    return moss(F.weather(.02, 2.6), "#4a5a40", .7, 1.3)
@fig
def skull_bone(): return skull(Figure(0.021, "#ded4bc", .01), .26).weather(.003, 20)
@fig
def skull_horned():   # an ox's, picked clean; horns 1.4 m from tip to tip, y = 0 the sand
    b = "#e2d8c0"; F = Figure(0.03, b, .04)
    F.egg((0, .2, .06), (.17, .13, .19), (0, -12, 0)); F.limb((0, .19, -.08), (0, .11, -.52), .13, .075, k=.06); F.egg((0, .1, -.56), (.085, .055, .08), k=.04); F.limb((.09, .1, -.1), (.055, .06, -.5), .05, .035, mirror=True)
    F.limb((-.16, .29, .1), (.16, .29, .1), .05, k=.05); F.egg((.135, .2, -.1), (.045, .055, .07), (20, 0, 0), cut=True, color="#17120d", mirror=True, k=.015); F.limb((.03, .15, -.52), (.035, .12, -.62), .024, .03, cut=True, color="#17120d", mirror=True, k=.01)
    F.chain([(.17, .29, .1), (.38, .27, .1), (.58, .33, .0), (.68, .47, -.12)], [.052, .046, .032, .008], color="#a8987c", mirror=True, k=.02)
    return F.weather(.004, 14)
@fig
def head_clown():   # 4 m of peeling plaster, a grin with teeth in it; y = 0 the collar
    w = "#e8dfd0"; F = Figure(0.115, w, .12); red = "#c41e1e"
    F.egg((0, 1.95, 0), (1.62, 1.9, 1.5)); F.egg((0, .95, -.35), (1.15, .75, 1.1), k=.3); F.egg((.85, 1.5, -.95), (.55, .5, .45), color="#d88a8a", mirror=True, k=.25)   # skull, chin, cheeks
    F.chain([(-1.05, 1.42, -1.2), (-.6, 1.05, -1.5), (0, .92, -1.62), (.6, 1.05, -1.5), (1.05, 1.42, -1.2)], [.10, .22, .25, .22, .10], color=red, k=.06)
    F.chain([(-.9, 1.4, -1.36), (-.5, 1.09, -1.66), (0, .98, -1.78), (.5, 1.09, -1.66), (.9, 1.4, -1.36)], [.03, .13, .16, .13, .03], cut=True, color="#1c0a0a", k=.03)
    for i in range(-5, 6): a = i * .155; F.block((math.sin(a) * 1.02, 1.1 + .55 * a * a, -1.7 + .5 * a * a), (.13, .17, .1), .04, (math.degrees(a) * .8, 0, 0), color="#d8cc9c", k=.01)
    F.egg((.58, 2.35, -1.25), (.34, .42, .28), cut=True, color="#1e3a8a", mirror=True, k=.08); F.egg((.58, 2.33, -1.13), (.27, .30, .27), color="#f4f2ea", mat="glass", mirror=True, k=.01)
    F.chain([(.2, 2.86, -1.42), (.55, 3.02, -1.3), (1.0, 2.8, -1.1)], [.09, .13, .06], color="#20409a", mirror=True, k=.04)   # brows
    F.egg((1.6, 1.9, .1), (.2, .36, .26), mirror=True, k=.08)
    F.stain("#8a7c6a", lambda p, n: (noise(p, 1.4, 4) - .62) * 7, .8); F.stain("#4a3a30", lambda p, n: (noise(p * [1, .3, 1], 3.1, 6) - .66) * 6, .6)
    return F.weather(.02, 1.6)
@fig
def dummy():   # a crash-test dummy tied to a post, one arm up: hip at y .95, head at 2.3
    y, b = "#e0b820", "#2a2a2c"; F = Figure(0.036, y, .015)
    F.turned([(.1, 1.24), (.155, 1.3), (.17, 1.42), (.2, 1.72), (.19, 1.86), (.1, 1.95)], sz=.72, k=.03); F.egg((0, 1.18, 0), (.17, .11, .13), color=b, k=.03); F.limb((0, 1.93, 0), (0, 2.1, -.01), .055, color=b, k=.01)
    F.egg((0, 2.26, -.03), (.105, .14, .125), (0, -12, 0)); F.egg((0, 2.18, -.08), (.075, .07, .07), k=.03); F.limb((0, 2.27, -.155), (0, 2.235, -.17), .014, .02, k=.015)
    for s in (-1, 1):
        F.egg((.21 * s, 1.84, .02), .072, color=b, k=.008); e, h = ((.42, 2.0, -.04), (.40, 2.34, -.08)) if s > 0 else ((-.29, 1.5, .03), (-.27, 1.2, -.05))   # one waves
        m1, m2 = [tuple(u + (v - u) * t for u, v in zip(p, q)) for p, q, t in (((.21 * s, 1.84, .02), e, .8), (e, h, .2))]
        F.chain([(.215 * s, 1.83, .02), m1], [.062, .05], k=.01); F.egg(e, .055, color=b, k=.006); F.chain([m2, h], [.05, .036], k=.01); F.egg((h[0], h[1] + .07 * s, h[2] - .01), (.045, .065, .03), color=b, k=.01)
        F.egg((.1 * s, 1.1, 0), .085, color=b, k=.01); F.chain([(.1 * s, 1.03, -.01), (.12 * s, .68, -.06)], [.088, .066], k=.01); F.egg((.12 * s, .63, -.06), .068, color=b, k=.006); F.chain([(.12 * s, .57, -.05), (.13 * s, .24, .03)], [.062, .044], k=.01); F.limb((.13 * s, .17, .02), (.15 * s, .08, -.13), .05, .036, color=b, k=.02)
    return F.stain("#6a4a26", lambda p, n: (noise(p, 5, 3) - .66) * 7, .7)

# ------------------------------------------------------------------------------------------------------------ gunners
# They stand in a car's roof (assets/cars, drawn by the car): from the belt up.
def gunner(F, cloth, z, hands, helmet):
    F.egg((0, .06, z), (.19, .16, .14), color=cloth, k=.05); F.egg((0, .30, z), (.215, .21, .145), color=cloth, k=.07); F.limb((-.15, .46, z), (.15, .46, z), .075, color=cloth, k=.06)
    F.limb((0, .5, z), (0, .62, z - .01), .055, color="#c89a78", k=.02); F.egg((0, .70, z - .015), (.083, .115, .10), color="#c89a78", k=.015); F.egg((0, .635, z - .045), (.055, .045, .055), color="#c89a78", k=.025)
    F.limb((0, .71, z - .112), (0, .675, z - .13), .012, .018, color="#c08e6c", k=.012); F.egg((.086, .69, z), (.018, .034, .024), color="#c08e6c", mirror=True, k=.008); F.limb((-.026, .635, z - .098), (.026, .635, z - .098), .008, color="#8a4a3c", k=.004)
    for s, h in zip((1, -1), hands):
        F.chain([(.2 * s, .45, z), (.285 * s, .28, z - .08), (h[0] + .02 * s, h[1], h[2] + .07)], [.078, .066, .046], color=cloth, k=.03)
        F.egg(h, (.042, .05, .058), color="#1a1612" if helmet else "#c89a78", k=.012)
        for i in range(3): F.limb((h[0] - .02 * s, h[1] + .025 - .022 * i, h[2] - .045), (h[0] - .045 * s, h[1] + .022 - .022 * i, h[2] - .02), .013, color="#1a1612" if helmet else "#c89a78", k=.006)
    return F

@fig
def boss_gunner():   # a bodyguard in a dark suit, a machine gun at the hip
    F = gunner(Figure(.029, "#16161b", .04), "#16161b", 0, [(.07, .16, -.42), (-.05, .15, -.74)], False)
    F.egg((0, .29, -.10), (.05, .15, .055), color="#e8e8e6", k=.004); F.limb((0, .42, -.135), (0, .22, -.158), .013, .022, color="#7a1018", k=.003); F.limb((.03, .47, -.10), (.075, .2, -.15), .022, .012, color="#101014", mirror=True, k=.006)
    F.egg((0, .75, .02), (.092, .085, .098), color="#1a120c", k=.004); F.block((0, .718, -.10), (.165, .05, .052), .012, color="#08080a", mat="glass", k=.002); F.limb((.06, .72, -.095), (.088, .715, 0), .006, color="#08080a", mirror=True, k=.002)
    F.limb((.092, .68, .01), (.07, .5, .05), .006, color="#e0e0e0", k=.002)   # the earpiece's wire
    F.block((0, .2, -.5), (.075, .115, .42), .012, color="#2a2c31", mat="metal", k=.004); F.limb((0, .215, -.7), (0, .215, -1.32), .036, color="#1e2024", mat="metal", k=.004); F.limb((0, .215, -1.3), (0, .215, -1.42), .022, .03, color="#16181c", mat="metal", k=.004)
    for i in range(6): F.ring((0, .215, -.78 - .085 * i), .037, .011, (0, 90, 0), color="#2e3137", mat="metal", k=.002)
    F.block((0, .3, -.52), (.022, .04, .2), .008, color="#1a1c20", k=.004); F.egg((.1, .15, -.52), (.055, .085, .085), color="#33362c", k=.004); F.block((0, .19, -.24), (.045, .1, .16), .012, color="#1a1c20", k=.006)
    return F

@fig
def roof_gunner():   # the second one in the player's car: helmet, goggles, the team's colours; the gun is the car's
    F = gunner(Figure(.030, "paint1", .04), "paint1", .1, [(.08, .3, -.40), (-.08, .3, -.40)], True)
    F.egg((0, .745, .1), (.128, .125, .14), color="paint0", k=.004); F.egg((0, .69, -.06), (.075, .06, .06), cut=True, color="#c89a78", k=.004); F.block((0, .80, .09), (.05, .16, .27), .05, color="paint2", k=.004)
    F.block((0, .735, -.012), (.17, .058, .06), .024, color="#101418", mat="glass", k=.004); F.ring((0, .735, .09), .125, .013, color="#1a1a1c", k=.003); F.egg((0, .65, .0), (.052, .05, .05), color="#c89a78", k=.01)
    F.limb((0, .5, -.045), (0, .22, -.06), .008, color="#d0d0d0", k=.003); F.block((.09, .36, -.06), (.07, .06, .03), .01, color="paint2", k=.004); F.ring((0, .1, .1), .2, .022, color="#1c1a18", k=.004)
    F.limb((0, .02, -.42), (0, .3, -.42), .045, .03, color="#2a2c30", mat="metal", k=.006); F.limb((-.11, .3, -.42), (.11, .3, -.42), .018, color="#2a2c30", mat="metal", k=.006)
    F.turned([(.44, -.02), (.45, .03), (.41, .065), (.37, .06), (.36, .03)], color="#2a2c30", k=.004)
    F.turned([(.37, -.05), (.36, .06), (.0, .06)], cut=True, color="#141416", k=.004)
    return F

# ------------------------------------------------------------------------------------------------------------ animals
@fig
def horse_carousel():   # in full leap, the pole through its back; paint0 the coat, paint1 saddle and harness, paint2 mane and tail
    F = Figure(0.05, "paint0", .035)
    F.chain([(0, .02, .38), (0, .0, .1), (0, .02, -.22), (0, .06, -.36)], [.165, .15, .165, .13], k=.06); F.egg((.075, .02, .4), (.09, .15, .14), mirror=True, k=.05)
    F.chain([(0, .1, -.36), (0, .32, -.5), (0, .5, -.58)], [.115, .085, .07], k=.05); F.chain([(0, .5, -.57), (0, .42, -.72), (0, .33, -.83)], [.075, .055, .042], k=.03); F.limb((.03, .56, -.55), (.045, .65, -.55), .024, .008, mirror=True, k=.015)
    F.egg((.055, .47, -.665), .016, color="#101010", mat="glass", mirror=True, k=.003); F.egg((.022, .335, -.865), .009, color="#201818", mirror=True, k=.004)
    for s, a, b, c in ((1, (.09, -.12, -.5), (.09, -.3, -.42), (.09, -.36, -.36)), (-1, (-.09, -.05, -.56), (-.09, -.16, -.7), (-.09, -.26, -.62))): F.chain([(.08 * s, -.04, -.3), a, b], [.075, .045, .03], k=.02); F.limb(b, c, .036, .04, color="#2a241e", k=.008)
    for s, a, b, c in ((1, (.1, -.26, .52), (.1, -.36, .7), (.1, -.42, .76)), (-1, (-.1, -.28, .44), (-.1, -.42, .58), (-.1, -.49, .62))): F.chain([(.09 * s, -.04, .42), a, b], [.10, .05, .032], k=.02); F.limb(b, c, .036, .04, color="#2a241e", k=.008)
    for i in range(6): t = i / 5; F.egg((.02 * (-1) ** i, .60 - .40 * t, -.52 + .22 * t), (.028, .08, .06), (0, -35, 0), color="paint2", k=.02)
    F.chain([(0, .06, .52), (0, .14, .66), (0, .02, .8), (0, -.16, .84)], [.045, .055, .05, .016], color="paint2", k=.03)
    F.egg((0, .13, .02), (.135, .06, .19), color="paint1", k=.01); F.egg((0, .19, .17), (.09, .07, .035), color="paint1", k=.02); F.egg((0, .20, -.13), (.04, .06, .03), color="paint1", k=.02)
    F.ring((0, .01, -.27), .165, .018, (0, 78, 0), color="paint1", k=.004); F.ring((0, .375, -.785), .055, .010, (0, 40, 0), color="paint1", k=.003); F.ring((0, .5, -.62), .082, .010, (0, 60, 0), color="paint1", k=.003)
    return F
@fig
def dog_trunk():   # body, neck, head, tail; the legs are the game's own (hips at y .42)
    c, d, b = "#6e4c34", "#2e211a", "#a8835e"; F = Figure(0.03, c, .04)
    F.chain([(0, .55, .3), (0, .55, .05), (0, .57, -.22)], [.115, .125, .15], k=.06); F.egg((0, .47, -.2), (.1, .12, .16), color=b, k=.05); F.egg((.09, .47, -.24), (.06, .13, .08), mirror=True, k=.04); F.egg((.08, .48, .3), (.065, .14, .1), mirror=True, k=.04)
    F.chain([(0, .62, -.28), (0, .77, -.42), (0, .82, -.47)], [.11, .085, .09], k=.05); F.egg((0, .83, -.49), (.09, .085, .11), k=.03)
    F.limb((0, .81, -.57), (0, .765, -.73), .055, .042, color=d, k=.025); F.limb((0, .755, -.57), (0, .725, -.69), .035, .028, color=d, k=.012); F.egg((0, .79, -.765), (.024, .02, .02), color="#101012", mat="glass", k=.006)
    F.limb((0, .738, -.67), (0, .715, -.74), .016, .018, color="#c86a6a", k=.004)
    F.egg((.043, .855, -.585), .015, color="#0c0c0e", mat="glass", mirror=True, k=.003); F.chain([(.06, .89, -.46), (.105, .92, -.44), (.13, .82, -.47)], [.03, .032, .014], color=d, mirror=True, k=.02)
    F.chain([(0, .62, .36), (0, .72, .5), (0, .86, .56), (0, .95, .53)], [.045, .035, .028, .012], k=.03); F.ring((0, .665, -.335), .108, .017, (0, 40, 0), color="#b02020", k=.004); F.egg((0, .575, -.415), .02, color="#d8b040", mat="metal", k=.004)
    F.stain(d, lambda p, n: (p[:, 1] - .60) * 9 * (p[:, 2] > -.36) + (noise(p, 9, 2) - .5) * 1.6, .75)   # a dark saddle
    return F.weather(.006, 22)
@fig
def dog_limb():   # from the hip at y = 0
    F = Figure(0.026, "#664630", .02); F.chain([(0, .02, 0), (0, -.19, .02), (0, -.37, .0)], [.06, .036, .028]); F.limb((0, -.4, .0), (0, -.405, -.04), .034, .03, color="#a8835e"); return F
@fig
def penguin_body():
    d, w, o = "#1e242c", "#f0f0ea", "#ec9a24"; F = Figure(0.034, d, .02)
    F.turned([(.12, .05), (.205, .16), (.225, .34), (.19, .54), (.125, .68), (.11, .74)], k=.03); F.egg((0, .82, -.005), (.12, .125, .125), k=.04); F.egg((0, .38, -.075), (.18, .29, .165), color=w, k=.012); F.egg((.05, .83, -.06), (.055, .06, .07), color=w, mirror=True, k=.008)
    F.limb((0, .81, -.12), (0, .79, -.25), .036, .008, color=o, k=.01); F.egg((.056, .85, -.108), .014, color="#0a0a0c", mat="glass", mirror=True, k=.002); F.egg((0, .66, -.085), (.085, .035, .05), color="#e8b040", k=.03)
    F.chain([(.18, .6, .01), (.26, .42, .0), (.29, .26, -.02)], [.045, .04, .014], mirror=True, k=.02)
    for i in (-1, 0, 1): F.limb((.1, .03, -.03), (.1 + .04 * i, .02, -.2), .03, .018, color=o, mirror=True, k=.012)
    F.limb((0, .1, .14), (0, .03, .27), .06, .02, k=.03); return F
@fig
def penguin_scarf(): return Figure(0.024, "#c0302a", .012).ring((0, .7, 0), .125, .032, (0, -5, 0)).chain([(.05, .69, -.13), (.075, .58, -.2), (.07, .46, -.235)], [.03, .036, .034])
@fig
def bird_trunk():   # white: the game tints it; it flies to -z
    F = Figure(0.032, "#ffffff", .04); F.chain([(0, .19, .14), (0, .19, .0), (0, .21, -.1), (0, .255, -.18)], [.045, .09, .08, .058]); F.egg((0, .265, -.2), (.056, .055, .065)); F.limb((0, .262, -.25), (0, .245, -.335), .022, .005, color="#e0b850", k=.008); F.egg((.042, .28, -.225), .012, color="#101010", mirror=True, k=.002)
    F.slab((0, .2, .26), (.15, .022, .2), rnd=.01, color="#e4e4e4", k=.03); return F
@fig
def rat_body():
    c, p = "#554c44", "#c09488"; F = Figure(0.021, c, .03)
    F.chain([(0, .1, .16), (0, .115, .05), (0, .1, -.1), (0, .1, -.2)], [.09, .1, .075, .06]); F.limb((0, .1, -.22), (0, .075, -.33), .055, .02, k=.02); F.egg((0, .077, -.345), .014, color=p, k=.004)
    F.egg((.045, .165, -.2), (.034, .036, .012), (25, 15, 0), color=p, mirror=True, k=.006); F.egg((.032, .12, -.275), .011, color="#080808", mat="glass", mirror=True, k=.002); F.limb((.05, .05, -.12), (.055, .012, -.18), .022, .014, color=p, mirror=True, k=.012); F.egg((.075, .07, .12), (.035, .06, .07), mirror=True, k=.02); F.limb((.08, .02, .14), (.085, .012, .06), .018, .016, color=p, mirror=True, k=.012)
    F.chain([(0, .07, .24), (.04, .03, .36), (-.02, .02, .5), (.03, .02, .64)], [.026, .02, .014, .006], color=p, k=.01); return F.weather(.006, 30)
@fig
def gator_body():   # 3.6 m, its belly on the mud, the jaws a hand apart
    c, l = "#465032", "#8a8a5e"; F = Figure(0.055, c, .06)
    F.chain([(0, .27, .85), (0, .3, .35), (0, .3, -.25), (0, .27, -.75)], [.2, .27, .26, .19], k=.1); F.egg((0, .16, 0), (.33, .13, .95), color=l, k=.08)
    F.egg((0, .3, -1.0), (.2, .12, .26), k=.08); F.chain([(0, .285, -1.15), (0, .27, -1.45), (0, .265, -1.75)], [.115, .085, .085], k=.05); F.egg((0, .3, -1.78), (.095, .06, .08), k=.03)
    F.chain([(.06, .12, -1.0), (.055, .1, -1.4), (.03, .1, -1.72)], [.08, .06, .045], mirror=True, color=l, k=.05)
    F.egg((0, .19, -1.42), (.09, .03, .3), color="#b06a5a", cut=True, k=.02)
    F.egg((.11, .4, -1.02), (.05, .055, .065), mirror=True, k=.03); F.egg((.035, .355, -1.8), .02, mirror=True, k=.02)
    F.chain([(0, .24, .95), (.05, .2, 1.35), (.22, .14, 1.75), (.45, .09, 2.05)], [.19, .13, .075, .02], k=.06)
    for z, x in ((-.55, .28), (.55, .3)):
        F.chain([(x - .08, .24, z), (x + .2, .16, z - .04), (x + .2, .06, z - .2)], [.09, .07, .05], mirror=True, k=.05)
        for i in (-1, 0, 1): F.limb((x + .2, .05, z - .2), (x + .2 + .06 * i, .03, z - .34), .035, .012, mirror=True, k=.02)
    for i in range(22):   # scutes in rows down its back, one comb on the tail
        z = -.75 + .115 * i; h = .52 - .12 * max(0, (z - .7) / 1.0) - .05 * abs(z) * (z < .7)
        for x in ((.06, .15) if z < .95 else (.0,)): F.limb((x + max(0, z - .95) * .12, h - .07 - x * .25, z - .03), (x + max(0, z - .95) * .12, h + .015 - x * .3, z + .035), .034, .008, mirror=x > 0, k=.025, color="#343d26")
    F.stain("#2c3420", lambda p, n: (np.sin(p[:, 2] * 8.5 + noise(p, 3, 2) * 3) - .35) * 2 * (p[:, 1] > .2), .6)
    return F.weather(.012, 11)
@fig
def vulture_body():   # sitting, its feet at y = 0, looking down over its shoulder
    d, r, n_ = "#352b24", "#c87468", "#e4dccc"; F = Figure(0.034, d, .04)
    F.chain([(0, .16, .16), (0, .34, .06), (0, .5, -.06)], [.13, .19, .17], k=.08); F.egg((.17, .36, .06), (.075, .23, .2), (-8, -28, 8), color="#2a221d", mirror=True, k=.03); F.limb((0, .2, .2), (0, .0, .38), .09, .05, color="#241d19", k=.05)
    F.egg((0, .62, -.12), (.15, .085, .13), (0, -25, 0), color=n_, k=.03); F.chain([(0, .64, -.18), (.01, .76, -.3), (.03, .74, -.4)], [.05, .042, .058], color=r, k=.02); F.limb((.035, .745, -.44), (.045, .69, -.55), .034, .012, color="#e8dcb8", k=.012); F.limb((.045, .69, -.55), (.045, .655, -.545), .014, .006, color="#5a4a3a", k=.006)
    for s in (-1, 1): F.egg((.03 + .045 * s, .775, -.42), .012, color="#0a0a0a", mat="glass", k=.002); F.limb((.08 * s, .16, -.02), (.08 * s, .03, -.05), .05, .025, k=.03); [F.limb((.08 * s, .02, -.06), (.08 * s + .035 * i, .005, -.15), .02, .01, color="#b8a890", k=.01) for i in (-1, 0, 1)]
    F.stain("#1c1613", lambda p, n: (np.sin(p[:, 1] * 38 + noise(p, 7, 3) * 5) - .2) * 1.5 * (np.abs(p[:, 0]) > .12), .55)
    return F.weather(.012, 13)

def one(name):
    t = time.time(); n = FIG[name]().write(os.path.join(OUT, "..", "cars" if name.endswith("_gunner") else "props", name + ".glb")); return f"{name}: {n} triangles, {time.time() - t:.1f} s"
if __name__ == "__main__":
    want = [n for n in FIG if n.startswith(sys.argv[1] if len(sys.argv) > 1 else "")]
    with ProcessPoolExecutor(4) as ex:
        for line in ex.map(one, want): print(line, flush=True)
