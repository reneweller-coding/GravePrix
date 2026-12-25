"""The finer work on a car's body for make_car.py (description key "detail"): flared wheel arches, creases and domes
pressed into the skin, real shut lines, recessed grilles and lamps behind their covers, panes with a black rim, a cabin
to look into, and soft shadows in the corners baked into the vertex colours.

Every outline is a signed distance (negative inside) in one of four views: "top" (x, z), "side" (z, y), "front" and
"rear" (x, y). The skin is cut along its levels, so borders are as smooth as the skin itself.
"""
import math
import random
from array import array

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from mathutils.kdtree import KDTree

FAR = 9.0


# ---------------------------------------------------------------------------------------------------------- outlines


def poly_distance(p, pts):
    """Signed distance to a closed polygon (negative inside)."""
    d, inside, n = 1e9, False, len(pts)
    for i in range(n):
        ax, ay = pts[i]
        bx, by = pts[(i + 1) % n]
        ex, ey, wx, wy = bx - ax, by - ay, p[0] - ax, p[1] - ay
        t = max(0.0, min(1.0, (wx * ex + wy * ey) / max(1e-12, ex * ex + ey * ey)))
        d = min(d, math.hypot(wx - ex * t, wy - ey * t))
        if (ay > p[1]) != (by > p[1]) and p[0] < (bx - ax) * (p[1] - ay) / (by - ay) + ax:
            inside = not inside
    return -d if inside else d


def shrink(pts, r):
    """The polygon moved inwards by r (corner by corner), so that adding r back rounds its corners."""
    n = len(pts)
    area = sum(pts[i][0] * pts[(i + 1) % n][1] - pts[(i + 1) % n][0] * pts[i][1] for i in range(n))
    s = 1 if area > 0 else -1
    out = []
    for i in range(n):
        p0, p1, p2 = Vector(pts[i - 1]), Vector(pts[i]), Vector(pts[(i + 1) % n])
        e1, e2 = (p1 - p0).normalized(), (p2 - p1).normalized()
        n1, n2 = Vector((-e1.y, e1.x)) * s, Vector((-e2.y, e2.x)) * s
        b = n1 + n2
        b = n1 if b.length < 1e-6 else b.normalized()
        out.append(tuple(p1 + b * (r / max(0.35, b.dot(n1)))))
    return out


def line_at(pts, t):
    """A polyline y(t), smoothed a little at its points by the caller's choice of points."""
    if t <= pts[0][0]:
        return pts[0][1]
    for (a, ya), (b, yb) in zip(pts, pts[1:]):
        if t <= b:
            return ya + (yb - ya) * (t - a) / max(1e-9, b - a)
    return pts[-1][1]


def outline(d, wheels=None):
    """The distance function f(co, normal) of an outline's description."""
    view, r = d["view"], d.get("round", 0.0)
    poly = shrink([tuple(p) for p in d["poly"]], r) if "poly" in d else None
    facing = d.get("facing", 0.12)
    mirror = d.get("mirror", False)
    only = d.get("sx", 0)
    box = None   # far outside of it the exact distance does not matter
    if poly:
        us, vs = [q[0] for q in d["poly"]], [q[1] for q in d["poly"]]
        box = (min(us) - 0.12, max(us) + 0.12, min(vs) - 0.12, max(vs) + 0.12)
    elif "circle" in d:
        u, v, cr = d["circle"]
        box = (u - 1.6 * cr - 0.1, u + 1.6 * cr + 0.1, v - 1.6 * cr - 0.1, v + 1.6 * cr + 0.1)

    def f(c, n):
        if view == "top":
            if n.y < facing:
                return FAR
            p = (abs(c.x) if mirror else c.x, c.z)
        elif view == "side":
            if abs(n.x) < facing or (only and c.x * only < 0):
                return FAR
            p = (c.z, c.y)
        else:
            if (n.z if view == "rear" else -n.z) < facing:
                return FAR
            p = (abs(c.x) if mirror else c.x, c.y)
        if "z" in d and not (d["z"][0] <= c.z <= d["z"][1]):
            return FAR
        if box and not (box[0] < p[0] < box[1] and box[2] < p[1] < box[3]):
            return 0.1
        if "circle" in d:
            cx, cy, cr = d["circle"]
            v = math.hypot(p[0] - cx, p[1] - cy) - cr
            if "ragged" in d:   # a patch of rust: no two edges alike
                a, k = math.atan2(p[1] - cy, p[0] - cx), d.get("seed", 1)
                v += cr * d["ragged"] * (0.5 * math.sin(2 * a + k) + 0.32 * math.sin(5 * a + 2.3 * k) + 0.2 * math.sin(11 * a + 4.1 * k)
                                         + 0.14 * math.sin(23 * a + 7.7 * k))
        elif "line" in d:
            v = p[1] - line_at(d["line"], p[0])
            if "ragged" in d:
                k = d.get("seed", 1)
                v += d["ragged"] * (0.5 * math.sin(7 * p[0] + k) + 0.3 * math.sin(17 * p[0] + 2 * k) + 0.2 * math.sin(41 * p[0] + 3 * k))
        else:
            v = poly_distance(p, poly) - r
        if wheels and view == "side" and d.get("arches", True):
            for z in wheels["z"]:
                v = max(v, wheels["r"] + wheels["gap"] + d.get("clear", 0.07) - math.hypot(c.z - z, c.y - wheels["r"]))
        return v
    return f


# --------------------------------------------------------------------------------------------------------------- kit


def expand(spec, body, side):
    """The key "kit": what every car has, from a few numbers: shut lines of bonnet, boot or tailgate, doors and bumpers,
    the fuel flap, handles, mirrors, wipers, an aerial. side(y, z) is the skin's half width."""
    det = spec["detail"]
    kit = det.get("kit")
    if not kit:
        return
    wh, g, b = spec["wheels"], spec["glass"], body.b
    seams, parts = det.setdefault("seams", []), spec.setdefault("parts", [])

    def belt(z):
        return line_at(b["belt"], z)

    def top(z):
        return line_at(b["top"], z)

    def lid(d, nose):   # bonnet, boot: along the plan's corner, a little inside the flank
        (z0, z1), k, m = d["z"], d.get("k", 0.81), 7
        rim = [[round(k * min(body.half_width(z0 + (z1 - z0) * i / m), d.get("wide", 9)), 4), round(z0 + (z1 - z0) * i / m, 4)] for i in range(m + 1)]
        first, last = rim[0][1], rim[-1][1]
        bow = d.get("bow", 0.06)   # the edge at the windscreen follows its curve
        if nose:
            return [[-1.0, first], *rim, [-1.0, last + bow * 2]]
        return [[-1.0, first], *rim, [-1.0, last]]
    named = {}
    if "hood" in kit:
        seams.append({"view": "top", "mirror": True, "facing": 0.2, "round": kit["hood"].get("round", 0.05), "poly": lid(kit["hood"], True)})
        named["hood"] = seams[-1]
    if "boot" in kit:
        seams.append({"view": "top", "mirror": True, "facing": 0.2, "round": kit["boot"].get("round", 0.05), "poly": lid(kit["boot"], False)})
        named["boot"] = seams[-1]
    if "hatch" in kit:   # [[half width, height], ...] from the bumper up to the roof
        h = kit["hatch"]
        seams.append({"view": "rear", "mirror": True, "facing": 0.10, "round": 0.05, "poly": [[-1.0, h[0][1]], *h, [-1.0, h[-1][1]]]})
        named["hatch"] = seams[-1]
    sill = kit.get("sill", 0.27)
    for i, (z0, z1) in enumerate(kit.get("doors", [])):   # up to the belt: above it the panes' black frame is the edge
        y0, y1 = belt(z0), belt(z1)
        poly = [[z0 + 0.03, sill], [z0, (sill + y0) / 2], [z0 + 0.02, y0 - 0.01], [z1, y1 - 0.01]]
        poly += [[z1, (sill + y1) / 2], [z1 - 0.03, sill]]
        seams.append({"view": "side", "round": 0.012, "poly": [[round(u, 4), round(v, 4)] for u, v in poly]})
        named["door%d" % i] = seams[-1]
        hy, hz = y1 - kit.get("handle_down", 0.10), z1 - 0.15
        style = kit.get("handles", "flush")
        if style != "none":
            parts.append({"kind": "box", "mat": "handle", "color": "#0e0e10", "at": [0.0, hy, hz], "size": [0.012, 0.036, 0.17], "sidebody": True, "bevel": 0.005, "mirror": True})
            parts.append({"kind": "box", "mat": "chrome" if style == "chrome" else "trim" if style == "black" else spec["paint"]["body"], "at": [0.0, hy + 0.002, hz],
                          "size": [0.034, 0.018, 0.155], "sidebody": True, "bevel": 0.007, "segments": 2, "mirror": True})
    R = wh["r"] + wh["gap"]

    def in_arch(z, y):   # half the arch's opening at that height
        return math.sqrt(max(0.0, R * R - (y - wh["r"]) ** 2))
    if "bumper" in kit:
        yf, yr = kit["bumper"]
        L = spec["len"] / 2
        zf, zr = min(wh["z"]), max(wh["z"])
        if yf:
            e = zf - in_arch(zf, yf + 0.05) + 0.025
            seams.append({"view": "side", "facing": -1, "arches": False, "z": [-L - 0.2, e], "line": [[-L, yf], [(e - L) / 2, yf + 0.01], [e, yf + 0.05]]})
            named["bumper_front"] = seams[-1]
        if yr:
            e = zr + in_arch(zr, yr) - 0.025
            seams.append({"view": "side", "facing": -1, "arches": False, "z": [e, L + 0.2], "line": [[e, yr], [L, yr + kit.get("bumper_rise", 0.02)]]})
            named["bumper_rear"] = seams[-1]
    for c in kit.get("colors", []):   # a lid or a door from another car
        d = {k: v for k, v in named[c["of"]].items() if k != "w"}
        if "rise" in c:   # over the seam at the belt, up to the pane
            hi = max(p[1] for p in d["poly"])
            d["poly"] = [[u, v + c["rise"] if v > hi - 0.12 else v] for u, v in d["poly"]]
        det.setdefault("patches", []).insert(0, {**d, "grid": False, **{k: v for k, v in c.items() if k not in ("of", "rise")}})
    if "fuel" in kit:
        z, y, sx = kit["fuel"]
        zw, clear = min(wh["z"], key=lambda q: abs(q - z)), R + det.get("flare", {}).get("w", 0.07) + 0.075
        while math.hypot(z - zw, y - wh["r"]) < clear:   # not in the arch's flare
            z += 0.01 if z >= zw else -0.01
        seams.append({"view": "side", "sx": sx, "arches": False, "circle": [z, y, 0.058], "w": 0.003})
    if "mirror" in kit:
        m = kit["mirror"]
        z = m["z"]
        y = belt(z) + m.get("up", 0.10)
        x = side(belt(z), z)
        mat, big = m.get("mat", spec["paint"]["body"]), m.get("size", [0.17, 0.105, 0.09])
        cx = x + 0.045 + big[0] / 2
        col = {"color": m["color"]} if "color" in m else {}
        parts.append({"kind": "tube", "mat": "trim", "color": "#121214", "pts": [[x - 0.03, belt(z) + 0.02, z + 0.01], [x + 0.05, y - big[1] * 0.30, z - 0.01], [cx, y - big[1] * 0.35, z - 0.01]],
                      "r": 0.013, "sides": 6, "mirror": True})
        parts.append({"kind": "box", "mat": mat, **col, "at": [cx, y, z], "size": big, "yaw": -8, "bevel": min(big) * 0.38, "segments": 3, "mirror": True})
        parts.append({"kind": "box", "mat": "chrome", "at": [cx, y, z + big[2] * 0.5 + 0.001], "size": [big[0] * 0.80, big[1] * 0.72, 0.006], "yaw": -8, "bevel": 0.002, "mirror": True})
    if "wiper" in kit:
        z = g["from"] + 0.035
        slope = math.degrees(math.atan2(top(z + 0.06) - top(z - 0.02), 0.08))
        w = kit["wiper"]
        for x in (-w * 0.52, w * 0.52):
            parts.append({"kind": "box", "mat": "wiper", "color": "#0c0c0e", "at": [x - 0.02, top(z) + 0.008, z], "size": [w, 0.010, 0.018], "yaw": 6, "pitch": -slope})
    if "fin" in kit:   # the aerial's shark fin
        z = kit["fin"]
        parts.append({"kind": "poly", "mat": spec["paint"]["roof"], "at": [0, top(z) - 0.012, z], "thick": 0.034, "pts": [[-0.10, 0.0], [0.02, 0.062], [0.055, 0.066], [0.07, 0.0]]})
    if "plates" in kit:   # [front height, rear height] on the skin; a recess for the rear one
        yf, yr = kit["plates"]
        if yr:
            w = kit.get("plate_well", 0.29)
            det.setdefault("openings", []).append({"name": "plate", "view": "rear", "mirror": True, "round": 0.02, "poly": [[-1.0, yr - 0.068], [w, yr - 0.068], [w + 0.015, yr + 0.068],
                                                   [-1.0, yr + 0.068]], "depth": 0.022, "floor": ["plate_well", "#1a1a1c"], "wall": [spec["paint"]["body"]], "plate": True})
        if yf:
            det.setdefault("on_skin", []).append({"end": -1, "y": yf})
        if yr:
            det.setdefault("on_skin", []).append({"end": 1, "y": yr, "in": 0.012})


def plates(spec, B, tree):
    """Number plates where the skin is."""
    mi = B.slot("plate", "#d8d4c4")
    ink = B.slot("plate_ink", "#1c2230")
    rng = random.Random(spec.get("seed", 1))
    for d in spec["detail"].get("on_skin", []):
        s, y = d["end"], d["y"]
        hit = tree.ray_cast(Vector((0, y, s * 5)), Vector((0, 0, -s)))
        if not hit[0]:
            continue
        z = hit[0].z + s * (0.007 - d.get("in", 0.0))
        soft_box(B, mi, (0, y, z), (0.46, 0.102, 0.010), 0, 0.004, 1)
        x = -0.17
        while x < 0.18:   # its writing, from afar
            w = rng.choice((0.028, 0.034, 0.040))
            soft_box(B, ink, (x + w / 2, y, z + s * 0.0055), (w, 0.056, 0.003), 0, 0.001, 1)
            x += w + (0.05 if rng.random() < 0.25 else 0.014)


# ----------------------------------------------------------------------------------------------------------- cutting


def cut_level(bm, fn, level, skip=()):
    """Cuts the faces along fn == level. Returns the vertices that lie on it."""
    bm.normal_update()
    val = {v: fn(v.co, v.normal) - level for v in bm.verts}
    on = set()
    for e in list(bm.edges):
        if e.link_faces and all(f.material_index in skip for f in e.link_faces):
            continue
        v0, v1 = e.verts
        a, b = val[v0], val[v1]
        if a * b > 0:
            continue
        if abs(a) < 1e-6:
            on.add(v0)
            continue
        if abs(b) < 1e-6:
            on.add(v1)
            continue
        lo, hi = 0.0, 1.0
        for _ in range(12):
            mid = (lo + hi) * 0.5
            nn = v0.normal.lerp(v1.normal, mid)
            m = fn(v0.co.lerp(v1.co, mid), nn.normalized() if nn.length > 1e-6 else v0.normal) - level
            if m * a > 0:
                lo = mid
            else:
                hi = mid
        at = (lo + hi) * 0.5
        length = (v1.co - v0.co).length
        if at * length < 0.0012:
            on.add(v0)
        elif (1 - at) * length < 0.0012:
            on.add(v1)
        else:
            _, v = bmesh.utils.edge_split(e, v0, at)
            val[v] = 0.0
            on.add(v)
    for f in list(bm.faces):
        if f.material_index in skip:
            continue
        ring = [v for v in f.verts if v in on]
        while len(ring) >= 2:
            # The two points whose chord runs along the level best (a face can be crossed more than once).
            best = None
            for i in range(len(ring)):
                for j in range(i + 1, len(ring)):
                    p, q = ring[i], ring[j]
                    if any(q in e.verts for e in p.link_edges):
                        continue
                    err = abs(fn((p.co + q.co) * 0.5, f.normal) - level)
                    if best is None or err < best[0]:
                        best = (err, p, q)
            if best is None or (len(ring) > 2 and best[0] > 0.02):
                break
            made = bmesh.utils.face_split(f, best[1], best[2])
            if not made or not made[0]:
                break
            rest = [v for v in ring if v not in best[1:]]
            other = made[0]
            if len([v for v in rest if v in other.verts]) > len([v for v in rest if v in f.verts]):
                f = other
            ring = [v for v in rest if v in f.verts]
    bm.normal_update()
    return on


def grid(bm, d, skip, size=0.04, inside=False):
    """Cuts the skin near an outline into cells of about "size", so that the outline has faces fine enough to run through
    (inside: the whole of it, for what is to bend)."""
    f, view = outline(d), d["view"]
    pts = d.get("poly") or [(d["circle"][0] + a * d["circle"][2] * 1.4, d["circle"][1] + b * d["circle"][2] * 1.4) for a in (-1, 1) for b in (-1, 1)]
    us, vs = [q[0] for q in pts], [q[1] for q in pts]
    u0, u1, v0, v1 = max(min(us), -1.0 if view == "side" else 0.0 if d.get("mirror") else -1.0) - size, max(us) + size, min(vs) - size, max(vs) + size
    if view == "side":
        u0 = min(us) - size
    axes = {"top": (Vector((1, 0, 0)), Vector((0, 0, 1))), "side": (Vector((0, 0, 1)), Vector((0, 1, 0)))}.get(view, (Vector((1, 0, 0)), Vector((0, 1, 0))))
    planes = []
    for ax, a, b, two in ((axes[0], u0, u1, d.get("mirror", False) and view != "side"), (axes[1], v0, v1, False)):
        n = max(1, int((b - a) / size))
        for i in range(n + 1):
            t = a + (b - a) * i / n
            planes.append((ax, t))
            if two and t > 0:
                planes.append((ax, -t))
    def close(x):
        v = [f(x.calc_center_median(), x.normal)] + [f(w.co, x.normal) for w in x.verts]
        v = min(v) if inside else min(v, key=abs)
        return v < size * 1.6 and (inside or v > -size * 1.6)
    pool = {x for x in bm.faces if x.material_index not in skip and close(x)}
    for ax, t in planes:
        k = 0 if ax.x else 1 if ax.y else 2
        near = []
        for x in pool:
            q = [v.co[k] for v in x.verts]
            if min(q) < t - 0.002 and max(q) > t + 0.002:
                near.append(x)
        if not near:
            continue
        geom = near + list({e for x in near for e in x.edges}) + list({v for x in near for v in x.verts})
        ret = bmesh.ops.bisect_plane(bm, geom=geom, dist=0.0008, plane_co=ax * t, plane_no=ax)
        new = {x for x in ret["geom"] if isinstance(x, bmesh.types.BMFace)}
        for x in new:
            x.normal_update()
        pool = {x for x in pool | new if x.is_valid}
        pool = {x for x in pool if x not in new or close(x)}
    bm.normal_update()


def plane_cuts(ob, regions, skip):
    """The straight edges of the coloured regions, cut before their faces are told apart."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    bm.normal_update()
    for r in regions:
        for key, ax in (("x", Vector((1, 0, 0))), ("y", Vector((0, 1, 0))), ("z", Vector((0, 0, 1)))):
            if key == "y" and "ragged" in r:
                continue
            for t in r.get(key, []):
                near = []
                for x in bm.faces:
                    if x.material_index in skip or ("up" in r and x.normal.y < r["up"] - 0.25) or ("side" in r and abs(x.normal.x) < r["side"] - 0.25):
                        continue
                    q = [v.co.dot(ax) for v in x.verts]
                    if min(q) < t - 0.002 and max(q) > t + 0.002 and all(max(v.co[i] for v in x.verts) > r[k][0] - 0.01 and min(v.co[i] for v in x.verts) < r[k][1] + 0.01
                                                                         for i, k in enumerate("xyz") if k in r):
                        near.append(x)
                if near:
                    geom = near + list({e for x in near for e in x.edges}) + list({v for x in near for v in x.verts})
                    bmesh.ops.bisect_plane(bm, geom=geom, dist=0.0008, plane_co=ax * t, plane_no=ax)
    bm.to_mesh(ob.data)
    bm.free()


def across(f, view):
    """The distance measured along the skin instead of in the view (a line on a slope would get broad)."""
    axes = {"top": (0, 2), "side": (2, 1)}.get(view, (0, 1))

    def g(c, n):
        v = f(c, n)
        if abs(v) > 0.05:
            return v
        d = [0.0, 0.0, 0.0]
        for k in axes:
            q = c.copy()
            q[k] += 0.001
            w = f(q, n)
            d[k] = (w - v) / 0.001 if abs(w) < 1 else 0.0
        d = Vector(d)
        t = (d - n * d.dot(n)).length
        return v / max(0.2, min(1.0, t))
    return g


def sharpen(bm, on):
    for v in on:
        if not v.is_valid:
            continue
        for e in v.link_edges:
            if e.other_vert(v) in on:
                e[crease_layer(bm)] = 1


def crease_layer(bm):
    return bm.edges.layers.int.get("gp_sharp") or bm.edges.layers.int.new("gp_sharp")


def smoothstep(a, b, x):
    t = max(0.0, min(1.0, (x - a) / (b - a)))
    return t * t * (3 - 2 * t)


# ------------------------------------------------------------------------------------------------------ pressed sheet


def shape(ob, spec, skip, slot=None):
    """Bulges, creases, domes and the arches' flares: the skin cut where the sheet bends, then moved."""
    det, wh = spec["detail"], spec["wheels"]
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    crease_layer(bm)
    # Nose and tail are caps with long thin faces: a grid of cuts gives them something to bend and cut along.
    for k in range(-3, 4):
        cut_level(bm, lambda c, n: c.x if abs(n.z) > 0.6 else FAR, k * 0.22, skip)
    tall = max(p[1] for p in spec["body"]["top"][-3:])
    for k in range(9 if tall < 1.3 else int((tall - 0.26) / 0.14)):
        cut_level(bm, lambda c, n: c.y if abs(n.z) > 0.6 else FAR, 0.26 + k * (0.07 if tall < 1.3 else 0.14), skip)
    for b in det.get("bulges", []):   # soft: a haunch, a hip
        bm.normal_update()
        for v in bm.verts:
            c = v.co
            if b.get("sx", 0) * c.x < 0:
                continue
            if b.get("axis", "x") == "x":
                k = math.exp(-((c.z - b["at"][0]) / b["r"][0]) ** 2 - ((c.y - b["at"][1]) / b["r"][1]) ** 2)
                w = smoothstep(0.15, 0.5, abs(c.x))
                c.x += math.copysign(b["h"] * k * w, c.x)
            else:
                k = math.exp(-((c.z - b["at"][1]) / b["r"][1]) ** 2 - ((abs(c.x) - b["at"][0]) / b["r"][0]) ** 2)
                if v.normal.y > 0.1:
                    c.y += b["h"] * k
    for d in det.get("creases", []):   # an edge along the flank: sharp on the line, running out above and below
        z0, z1 = d["line"][0][0], d["line"][-1][0]

        def f(c, n, d=d, z0=z0, z1=z1):
            return c.y - line_at(d["line"], c.z) if z0 <= c.z <= z1 and abs(n.x) > 0.25 else FAR
        on = cut_level(bm, f, 0.0, skip)
        sharpen(bm, on)
        cut_level(bm, f, d.get("up", 0.08), skip)
        for v in bm.verts:
            c = v.co
            if not (z0 <= c.z <= z1) or abs(v.normal.x) < 0.2:
                continue
            t = c.y - line_at(d["line"], c.z)
            ends = smoothstep(z0, z0 + d.get("fade", 0.4), c.z) * (1 - smoothstep(z1 - d.get("fade", 0.4), z1, c.z))
            k = max(0.0, 1 - t / d.get("up", 0.08)) if t >= 0 else max(0.0, 1 + t / d.get("down", 0.22)) ** 1.6
            c.x += math.copysign(d["h"] * k * ends, c.x)
    for d in det.get("domes", []):   # a raised (or sunk) panel: a power dome, a roof's channel
        f = outline(d)
        w = d.get("slope", 0.03)
        grid(bm, d, skip, 0.05)
        on = cut_level(bm, f, 0.0, skip)
        on2 = cut_level(bm, f, -w, skip)
        if d.get("sharp", True):
            sharpen(bm, on)
            sharpen(bm, on2)
        bm.normal_update()
        for v in [v for v in bm.verts if f(v.co, v.normal) < 0]:
            v.co.y += d["h"] * max(0.0, min(1.0, -f(v.co, v.normal) / w))   # an even slope: the grid's points on it lie flat
    fl = det.get("flare", {"h": 0.025, "w": 0.07})
    R = wh["r"] + wh["gap"]
    for z in wh["z"]:
        def f(c, n, z=z):
            return math.hypot(c.z - z, c.y - wh["r"]) - R if abs(c.x) > 0.45 and abs(n.x) > 0.2 else FAR
        cut_level(bm, f, 0.022, skip)
        sharpen(bm, cut_level(bm, f, fl["w"], skip))
        for v in bm.verts:
            c = v.co
            if abs(c.x) < 0.5 or abs(v.normal.x) < 0.05:
                continue
            t = math.hypot(c.z - z, c.y - wh["r"]) - R
            if -0.004 < t < fl["w"]:
                k = 1.0 if t < 0.023 else 1 - (t - 0.022) / (fl["w"] - 0.022)   # an even slope: every point the other cuts left lies on it
                c.x += math.copysign(fl["h"] * k * smoothstep(0.10, 0.3, c.y), c.x)
        if "mat" in fl:   # arches in black plastic
            mi = slot(*fl["mat"])
            for x in bm.faces:
                c = x.calc_center_median()
                if x.material_index not in skip and abs(c.x) > 0.45 and math.hypot(c.z - z, c.y - wh["r"]) - R < fl["w"] and abs(x.normal.x) > 0.12:
                    x.material_index = mi
    bm.normal_update()
    low = [f for f in bm.faces if f.normal.y < -0.93 and f.material_index not in skip]
    if low:
        vs = list({v for f in low for v in f.verts if all(x.normal.y < -0.93 for x in v.link_faces)})
        es = list({e for f in low for e in f.edges if len(e.link_faces) == 2 and all(x.normal.y < -0.93 for x in e.link_faces)})
        bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(4), verts=vs, edges=es, use_dissolve_boundaries=False, delimit={"MATERIAL"})
    bm.to_mesh(ob.data)
    bm.free()


def surface(ob):
    """The skin as it now is, for rays."""
    me = ob.data
    return BVHTree.FromPolygons([v.co[:] for v in me.vertices], [p.vertices[:] for p in me.polygons])


def side_x(tree, y, z):
    hit = tree.ray_cast(Vector((3, y, z)), Vector((-1, 0, 0)))
    return hit[0].x if hit[0] else 0.8


def patches(ob, spec, slot, skip):
    """Another colour on the skin inside an outline: rust with its brighter edge, a painted disc, a sticker."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    for d in spec["detail"].get("patches", []):
        for k, (mat, color) in enumerate([d["mat"]] + ([d["core"]] if "core" in d else [])):
            f = outline(d)
            level = -k * d.get("edge", 0.02)
            if k == 0 and ("circle" in d or "poly" in d and "of" not in d) and d.get("grid", True):
                grid(bm, d, skip, min(0.04, d["circle"][2] * 0.22) if "circle" in d else d.get("grid", 0.05), "circle" in d)
            cut_level(bm, f, level, skip)
            mi = slot(mat, color) if color else slot(mat)
            for face in bm.faces:
                if face.material_index not in skip and f(face.calc_center_median(), face.normal) < level:
                    face.material_index = mi
    bm.to_mesh(ob.data)
    bm.free()


def clean(ob, names, small=0.07):
    """What the cuts left over: crumbs of a shut line or of a pane's rim lying on their own in the paint take its colour."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    paint = {i for i, n in enumerate(names) if n.startswith("paint")}
    crumbs = {names.index(k) for k in ("shut", "rim") if k in names}

    def extent(vs):
        return max(max(v.co[k] for v in vs) - min(v.co[k] for v in vs) for k in range(3))

    def around(edges, own=()):
        """The paint that borders on these edges the longest."""
        have = {}
        for e in edges:
            for o in e.link_faces:
                if o not in own and o.material_index in paint:
                    have[o.material_index] = have.get(o.material_index, 0) + e.calc_length()
        return max(have, key=have.get) if have else None
    turned = 0
    for mi in sorted(crumbs):
        todo = {f for f in bm.faces if f.material_index == mi}
        while todo:
            grp, stack = set(), [todo.pop()]
            grp.add(stack[0])
            while stack:
                for v in stack.pop().verts:   # by corners too: a groove may hang together by points only
                    for o in v.link_faces:
                        if o in todo:
                            todo.discard(o)
                            grp.add(o)
                            stack.append(o)
            if extent([v for f in grp for v in f.verts]) < small:
                to = around({e for f in grp for e in f.edges}, grp)
                if to is not None:
                    turned += 1
                    for f in grp:
                        f.material_index = to
    print("  crumbs painted over:", turned)
    bm.normal_update()
    bm.to_mesh(ob.data)
    bm.free()


def tidy(ob, spec, angle=1.6):
    """Joins faces that lie in one plane again (what the grids left over), within one colour."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    lay = crease_layer(bm)
    keep = {e for e in bm.edges if e[lay]}
    es = [e for e in bm.edges if e not in keep]
    vs = [v for v in bm.verts if not any(e in keep for e in v.link_edges)]
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(angle), verts=vs, edges=es, use_dissolve_boundaries=False, delimit={"MATERIAL"})
    # Cells of a hand or two: a shadow baked into a corner must not run across the whole door.
    size = spec["detail"].get("cell", 0.24)
    for k in range(3):
        ax = Vector([1.0 if i == k else 0.0 for i in range(3)])
        for i in range(-13, 14):
            t = i * size + size * 0.37
            near = []
            for x in bm.faces:
                q = [v.co[k] for v in x.verts]
                if min(q) < t - 0.03 and max(q) > t + 0.03 and max(q) - min(q) > size * 1.2:
                    near.append(x)
            if near:
                bmesh.ops.bisect_plane(bm, geom=near + list({e for x in near for e in x.edges}) + list({v for x in near for v in x.verts}), dist=0.002, plane_co=ax * t, plane_no=ax)
    bm.to_mesh(ob.data)
    bm.free()


# ----------------------------------------------------------------------------------------------------- shut lines etc.


def seams(ob, spec, slot, skip):
    """Real shut lines: a groove a few millimetres wide along each outline."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    mi = slot("shut", spec["detail"].get("shut", "#060607"))
    for d in spec["detail"].get("seams", []):
        f = across(outline(d, spec["wheels"]), d["view"])
        w = d.get("w", 0.0045)
        cut_level(bm, f, -w, skip)
        cut_level(bm, f, w, skip)
        for face in bm.faces:
            if face.material_index in skip:
                continue
            v = f(face.calc_center_median(), face.normal)
            if abs(v) < w and all(abs(f(x.co, x.normal)) < w * 1.6 for x in face.verts):
                face.material_index = mi
    bm.to_mesh(ob.data)
    bm.free()


def openings(ob, spec, slot, skip, B, tree):
    """Recesses: the skin inside an outline goes in by "depth", its wall in "wall", its floor in "floor"; a cover
    ("lens", "lens_red") may close it flush with the skin; slats, tubes and lamps stand in it."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    for d in spec["detail"].get("openings", []):
        f = outline(d)
        grid(bm, d, skip, d.get("grid", 0.035))
        on = cut_level(bm, f, 0.0, skip)
        sharpen(bm, on)
        faces = [x for x in bm.faces if x.material_index not in skip and f(x.calc_center_median(), x.normal) < 0
                 and all(f(v.co, v.normal) < 0.004 or v in on for v in x.verts)]
        faces = islands(faces)[0] if faces and not d.get("islands") else faces
        if not faces:
            print("  opening without a face:", d.get("name", d["view"]))
            continue
        if "bezel" in d:
            r, mat = d["bezel"][0], d["bezel"][1:]
            fs = set(faces)
            edge = [e for x in faces for e in x.edges if sum(1 for o in e.link_faces if o in fs) == 1]
            for ring in chains(edge):
                pipe(B, B.slot(*mat), [v.co + v.normal * r * 0.25 for v in ring], r, 6, True)
        into = Vector(d.get("into", {"front": (0, 0, 1), "rear": (0, 0, -1), "top": (0, -1, 0)}.get(d["view"], (0, 0, 0))))
        cover = [[v.co.copy() for v in x.verts] for x in faces] if "cover" in d else []
        ret = bmesh.ops.extrude_face_region(bm, geom=faces)
        moved = [g for g in ret["geom"] if isinstance(g, bmesh.types.BMVert)]
        inner = [g for g in ret["geom"] if isinstance(g, bmesh.types.BMFace)]
        bmesh.ops.delete(bm, geom=[x for x in faces if x.is_valid], context="FACES_ONLY")
        mid = sum((v.co for v in moved), Vector()) / len(moved)
        ms = set(moved)
        for v in moved:
            go = into if into.length > 0 else Vector((-math.copysign(1, v.co.x), 0, 0))
            v.co += go * d.get("depth", 0.03)
            if d.get("taper") and not d.get("mirror"):
                v.co = mid + into * d.get("depth", 0.03) + (v.co - mid - into * d.get("depth", 0.03)) * (1 - d["taper"])
        wall, floor = slot(*d.get("wall", ["trim", "#0c0c0e"])), slot(*d.get("floor", ["pit", "#070708"]))
        for x in inner:
            x.material_index = floor
        for v in moved:
            for x in v.link_faces:
                if x not in inner and any(o not in ms for o in x.verts):
                    x.material_index = wall
        if cover:
            mi = B.slot(d["cover"], d.get("cover_color"))
            verts = {}
            for ring in cover:
                vs = []
                for p in ring:
                    key = tuple(round(q, 5) for q in p)
                    if key not in verts:
                        verts[key] = B.bm.verts.new(p)
                    vs.append(verts[key])
                try:
                    B.bm.faces.new(vs).material_index = mi
                except ValueError:
                    pass
        fill(d, f, B, tree)
    bm.normal_update()
    bm.to_mesh(ob.data)
    bm.free()


def chains(edges):
    """Closed rings of vertices along edges."""
    todo, out = set(edges), []
    while todo:
        e = todo.pop()
        ring = [e.verts[0], e.verts[1]]
        while True:
            nxt = next((x for x in ring[-1].link_edges if x in todo), None)
            if not nxt:
                break
            todo.discard(nxt)
            v = nxt.other_vert(ring[-1])
            if v is ring[0]:
                break
            ring.append(v)
        if len(ring) > 3:
            out.append([v for i, v in enumerate(ring) if i == 0 or (v.co - ring[i - 1].co).length > 0.003])
    return out


def fill(d, f, B, tree):
    """What stands in an opening: slats, a mesh of bars, lamp units, a light tube."""
    view = d["view"]
    if view not in ("front", "rear"):
        return
    s = -1 if view == "front" else 1
    n = Vector((0, 0, s))

    def skin(x, y):
        hit = tree.ray_cast(Vector((x, y, s * 4)), Vector((0, 0, -s)))
        return hit[0].z if hit[0] else None

    def at(x, y, inward):
        z = skin(x, y)
        return None if z is None else Vector((x, y, z - s * inward))

    def bar(pts, w, h, mi):
        """A ribbon with a square section along points (w along the view, h up)."""
        rings = []
        for i, p in enumerate(pts):
            q0, q1 = pts[max(0, i - 1)], pts[min(len(pts) - 1, i + 1)]
            t = (q1 - q0).normalized()
            up = n.cross(t).normalized()
            rings.append([B.bm.verts.new(p + up * a * h * 0.5 + n * b * w * 0.5) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
        for r0, r1 in zip(rings, rings[1:]):
            for k in range(4):
                B.bm.faces.new((r0[k], r0[(k + 1) % 4], r1[(k + 1) % 4], r1[k])).material_index = mi
        for r in (rings[0], rings[-1]):
            B.bm.faces.new(r).material_index = mi

    sides = (1, -1) if d.get("mirror") else (1,)
    for sl in d.get("slats", []):
        mi = B.slot(*sl.get("mat", ["chrome"]))
        poly = d["poly"]
        lo, hi = min(p[1] for p in poly), max(p[1] for p in poly)
        x0, x1 = min(p[0] for p in poly), max(p[0] for p in poly)
        up = sl.get("up", False)
        a0, a1, b0, b1 = (x0, x1, lo, hi) if up else (lo, hi, x0, x1)
        for i in range(sl["n"]):
            a = a0 + (a1 - a0) * (i + 1) / (sl["n"] + 1)
            run = []
            m = 6 if up else 22
            for k in range(m + 1):
                b = b0 + (b1 - b0) * k / m
                x, y = (a, b) if up else (b, a)
                z = Vector((x, y, 0))
                if f(Vector((x, y, s * 2)), n) < -0.002:
                    q = at(x, y, sl.get("in", 0.015))
                    if q:
                        run.append(q)
                elif len(run) > 1:
                    for sx in sides:
                        bar([Vector((sx * q.x, q.y, q.z)) for q in run], sl.get("w", 0.012), sl.get("h", 0.008), mi)
                    run = []
                else:
                    run = []
            if len(run) > 1:
                for sx in sides:
                    bar([Vector((sx * q.x, q.y, q.z)) for q in run], sl.get("w", 0.012), sl.get("h", 0.008), mi)
    for t in d.get("tubes", []):
        mi = B.slot(*t["mat"])
        pts = []
        for (xa, ya), (xb, yb) in zip(t["pts"], t["pts"][1:]):
            for k in range(6):
                q = at(xa + (xb - xa) * k / 6, ya + (yb - ya) * k / 6, t.get("in", 0.012))
                if q:
                    pts.append(q)
        q = at(*t["pts"][-1], t.get("in", 0.012))
        if q:
            pts.append(q)
        for sx in sides:
            bar([Vector((sx * q.x, q.y, q.z)) for q in pts], t.get("w", 0.01), t.get("h", 0.012), mi)
    for u in d.get("units", []):   # a projector: a chrome cup, the lens in it
        x, y, r = u["at"]
        p = at(x, y, u.get("in", d.get("depth", 0.03) * 0.75))
        if not p:
            continue
        cup, lens = B.slot(*u.get("cup", ["chrome"])), B.slot(*u.get("mat", ["light_head", "#f4f7ff"]))
        for sx in sides:
            o = Vector((sx * p.x, p.y, p.z))
            seg = 14
            prof = [(1.18, 0.0), (1.18, 0.35), (1.0, 0.35), (0.86, 0.02)]
            rings = [[B.bm.verts.new(o + Vector((math.cos(2 * math.pi * k / seg) * r * a, math.sin(2 * math.pi * k / seg) * r * a, s * r * b)))
                      for k in range(seg)] for a, b in prof]
            for r0, r1 in zip(rings, rings[1:]):
                for k in range(seg):
                    B.bm.faces.new((r0[k], r0[(k + 1) % seg], r1[(k + 1) % seg], r1[k])).material_index = cup
            ball = [[B.bm.verts.new(o + Vector((math.cos(2 * math.pi * k / seg) * r * a, math.sin(2 * math.pi * k / seg) * r * a, s * r * b)))
                     for k in range(seg)] for a, b in ((0.86, 0.02), (0.6, 0.26))]
            for k in range(seg):
                B.bm.faces.new((ball[0][k], ball[0][(k + 1) % seg], ball[1][(k + 1) % seg], ball[1][k])).material_index = lens
            B.bm.faces.new(ball[1]).material_index = lens


# -------------------------------------------------------------------------------------------------------------- glass


def islands(faces):
    """Faces grouped by touching edges, the largest group first (a mirrored outline keeps its twin of the same size)."""
    todo, out = set(faces), []
    while todo:
        seed = todo.pop()
        grp, stack = [seed], [seed]
        while stack:
            for e in stack.pop().edges:
                for o in e.link_faces:
                    if o in todo:
                        todo.discard(o)
                        grp.append(o)
                        stack.append(o)
        out.append(grp)
    out.sort(key=lambda g: -sum(f.calc_area() for f in g))
    big = sum(f.calc_area() for f in out[0])
    main = [f for g in out if sum(x.calc_area() for x in g) > 0.6 * big for f in g]
    return [main] + [g for g in out if sum(x.calc_area() for x in g) <= 0.6 * big]


def panes(ob, spec, slot, names, B):
    """Takes the panes out of the skin into B, leaving a black rim (the printed edge of a car's window)."""
    if "glass" not in names:
        return
    gi = names.index("glass")
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    faces = [f for f in bm.faces if f.material_index == gi]
    if faces:
        # Slivers the outline left over are no windows.
        back = slot(spec["paint"]["body"])
        for g in islands(faces)[1:]:
            if sum(f.calc_area() for f in g) < 0.03:
                for f in g:
                    f.material_index = back
        # The rim: what lies within a finger's breadth of the panes' edge.
        rim, wide = slot(*spec["detail"].get("rim_mat", ["rim", "#050506"])), spec["detail"].get("rim", 0.022)
        pts = []
        for e in bm.edges:
            k = sum(1 for f in e.link_faces if f.material_index == gi)
            if k == 1:
                u, v = e.verts[0].co, e.verts[1].co
                m = max(1, int((v - u).length / 0.006))
                pts += [u.lerp(v, i / m) for i in range(m + 1)]
        kd = KDTree(len(pts))
        for i, q in enumerate(pts):
            kd.insert(q, i)
        kd.balance()
        others = set(range(len(names))) - {gi}

        def near(c, n):
            return kd.find(c)[2]
        cut_level(bm, near, wide, others)
        for f in bm.faces:
            if f.material_index == gi and near(f.calc_center_median(), f.normal) < wide and all(near(v.co, v.normal) < wide * 1.05 for v in f.verts):
                f.material_index = rim
        faces = [f for f in bm.faces if f.material_index == gi]
        mi = B.slot("glass", spec["glass"].get("color"))
        verts = {}
        for f in faces:
            vs = []
            for v in f.verts:
                if v not in verts:
                    verts[v] = B.bm.verts.new(v.co)
                vs.append(verts[v])
            B.bm.faces.new(vs).material_index = mi
        bmesh.ops.delete(bm, geom=faces, context="FACES")
    bm.to_mesh(ob.data)
    bm.free()


# ------------------------------------------------------------------------------------------------------------- inside


def soft_box(B, mi, at, size, pitch=0.0, bevel=0.03, seg=2):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=size, verts=bm.verts[:])
    b = min(bevel, min(size) * 0.45)
    bmesh.ops.bevel(bm, geom=bm.edges[:], offset=b, segments=seg, profile=0.5, affect="EDGES", clamp_overlap=True)
    c, s = math.cos(math.radians(pitch)), math.sin(math.radians(pitch))
    for v in bm.verts:
        y, z = v.co.y * c - v.co.z * s, v.co.y * s + v.co.z * c
        v.co = Vector((v.co.x + at[0], y + at[1], z + at[2]))
    B.merge(bm, mi)
    bm.free()


def seat(B, cloth, x, z, floor, roof, wide=0.48):
    """A bucket seat, as high as the roof over it (a function of x and z) allows."""
    k = max(0.6, min(1.0, (roof(x, z + 0.38) - 0.03 - floor) / 0.96))
    soft_box(B, cloth, (x, floor + 0.20 * k, z), (wide, 0.16, 0.50), -6, 0.05)
    soft_box(B, cloth, (x, floor + 0.50 * k, z + 0.28), (wide, 0.60 * k, 0.14), 14, 0.05)
    for sx in (-1, 1):
        soft_box(B, cloth, (x + sx * wide * 0.43, floor + 0.46 * k, z + 0.23), (0.08, 0.42 * k, 0.18), 14, 0.03)
    soft_box(B, cloth, (x, floor + 0.86 * k, z + 0.36), (0.26, 0.17 * k, 0.09), 10, 0.035)


def facing(B, pts, mi, want):
    """A flat face through the points, its front towards the vector."""
    f = B.bm.faces.new([B.bm.verts.new(p) for p in pts])
    f.material_index = mi
    f.normal_update()
    if f.normal.dot(Vector(want)) < 0:
        f.normal_flip()
    return f


def cabin(ob, spec, body, B, tree):
    """What one sees through the panes: a tub, a dashboard with its wheel, seats, the lining of the roof."""
    it = spec["detail"].get("inside")
    if not it:
        return
    g = spec["glass"]
    dark, cloth = B.slot("inside", it.get("color", "#17171b")), B.slot("cloth", it.get("cloth", "#26262c"))
    soft = B.slot("inside_soft", it.get("soft", "#202026"))
    floor = it.get("floor", 0.30)
    z0, z1 = g["from"] + 0.04, g["to"] - 0.04

    def belt(z):
        return line_at(body.b["belt"], z)

    def under(x, z):   # just below the roof there
        hit = tree.ray_cast(Vector((x, 3, z)), Vector((0, -1, 0)))
        return (hit[0].y if hit[0] else line_at(body.b["top"], z)) - 0.055
    # The tub: floor and walls a hand inside the skin, up to just under the panes.
    rows = []
    steps = 9
    for i in range(steps + 1):
        z = z0 + (z1 - z0) * i / steps
        yb = belt(z) + 0.012
        w = max(0.3, side_x(tree, max(0.4, yb - 0.10), z) - 0.055)
        wt = max(0.3, side_x(tree, yb - 0.005, z) - 0.03)
        rows.append([B.bm.verts.new(p) for p in ((-wt, yb, z), (-w, yb - 0.12, z), (-w + 0.02, floor, z), (w - 0.02, floor, z),
                                                 (w, yb - 0.12, z), (wt, yb, z))])
    card = B.slot("card", it.get("soft", "#202026"))   # the walls go with a lost door (no "inside")
    for a, b in zip(rows, rows[1:]):
        for k in range(5):
            B.bm.faces.new((b[k], b[k + 1], a[k + 1], a[k])).material_index = dark if k == 2 else card   # (seen from inside)
    for r, want in ((rows[0], 1), (rows[-1], -1)):
        facing(B, [v.co.copy() for v in r], dark, (0, 0, want))
    door = losses(spec, body).get("door")
    if door:   # what frames the hole then: the sill from the floor to the skin, the pillars' faces before and behind
        lo, hi, d0, d1 = door[2], door[3], max(door[4], z0), min(door[5], z1)
        frame = B.slot("inside_frame", "#2c2c31")
        for sx in (-1, 1):
            def edge(y, z, less=0.012):
                return sx * (side_x(tree, y, z) - less)
            zs = [d0 + (d1 - d0) * i / 5 for i in range(6)]
            for a, b in zip(zs, zs[1:]):
                q = [(sx * 0.42, floor + 0.002, a), (edge(lo + 0.03, a), lo + 0.004, a), (edge(lo + 0.03, b), lo + 0.004, b), (sx * 0.42, floor + 0.002, b)]
                facing(B, q, frame, (0, 1, 0))
            for z, turn in ((d0 - 0.004, 1), (d1 + 0.004, -1)):
                ys = [lo + (hi - lo) * i / 4 for i in range(5)]
                q = [(edge(y, z), y, z) for y in ys] + [(edge(y, z, 0.16), y, z) for y in reversed(ys)]
                facing(B, q, frame, (0, 0, turn))
    # Dashboard, a binnacle with its glow, the console.
    dz = it.get("dash", g["roof"][0] - 0.18)
    top = belt(dz) + 0.005
    w = side_x(tree, top - 0.1, dz) - 0.06
    soft_box(B, soft, (0, top - 0.13, (z0 + dz) * 0.5), (2 * w, 0.26, max(0.2, dz - z0)), 3, 0.05)
    sx = it.get("driver", -0.38)
    soft_box(B, dark, (sx, top + 0.015, dz - 0.10), (0.36, 0.07, 0.20), 6, 0.03)
    soft_box(B, B.slot("light_dim_gauges", "#c84820"), (sx, top + 0.005, dz + 0.012), (0.24, 0.045, 0.012), 10, 0.004, 1)
    soft_box(B, B.slot("light_dim_screen", "#3c78a0"), (0.02, top - 0.03, dz + 0.012), (0.20, 0.09, 0.012), 8, 0.004, 1)
    seats = it.get("z", dz + 0.62)
    soft_box(B, dark, (0, floor + 0.15, (dz + seats) * 0.5 + 0.1), (0.20, 0.26, seats - dz + 0.5), 0, 0.04)
    soft_box(B, B.slot("chrome_knob"), (0, floor + 0.36, seats - 0.28), (0.035, 0.12, 0.035), 12, 0.015)
    # The steering wheel.
    c, tilt, R = Vector((sx, top - 0.02, dz + 0.17)), math.radians(24), 0.175
    u, v = Vector((1, 0, 0)), Vector((0, math.cos(tilt), -math.sin(tilt)))
    ax = u.cross(v)
    N, M = 20, 6
    ring = [[B.bm.verts.new(c + (u * math.cos(a) + v * math.sin(a)) * (R + 0.014 * math.cos(b)) + ax * 0.014 * math.sin(b))
             for b in (2 * math.pi * j / M for j in range(M))] for a in (2 * math.pi * i / N for i in range(N))]
    grip = B.slot("grip", "#0c0c0e")
    for i in range(N):
        for j in range(M):
            B.bm.faces.new((ring[i][j], ring[(i + 1) % N][j], ring[(i + 1) % N][(j + 1) % M], ring[i][(j + 1) % M])).material_index = grip
    for a in (0.0, math.pi, 1.5 * math.pi):
        d = u * math.cos(a) + v * math.sin(a)
        e = ax.cross(d) * 0.018
        B.bm.faces.new([B.bm.verts.new(q) for q in (c - e, c + e, c + d * R + e, c + d * R - e)]).material_index = grip
    if "wall" in it:   # what closes the cab of a van
        z = it["wall"]
        yt = under(0, z)
        ys = [floor + (yt - 0.10 - floor) * i / 9 for i in range(10)]
        half = [(side_x(tree, y, z) - 0.03, y) for y in ys]
        half.append((half[-1][0] * 0.80, yt))
        B.bm.faces.new([B.bm.verts.new((x, y, z)) for x, y in half] + [B.bm.verts.new((-x, y, z)) for x, y in reversed(half)]).material_index = dark
    curtains(B, it, tree, belt, lambda z: line_at(body.b["top"], z))
    # Seats.
    for x in (-0.38, 0.38) if it.get("front", 2) == 2 else (sx,):
        seat(B, cloth, x, seats, floor, under)
    for z in it.get("rows", []):
        soft_box(B, cloth, (0, floor + 0.20, z), (1.16, 0.16, 0.46), -6, 0.05)
        soft_box(B, cloth, (0, floor + 0.42, z + 0.25), (1.16, 0.40, 0.13), 16, 0.05)
    if it.get("shelf"):   # what is behind the last seats up to the rear window's foot
        a, b = it["shelf"]
        wb = min(side_x(tree, belt(z) + 0.01, z) for z in (a, b)) - 0.07
        soft_box(B, soft, (0, belt((a + b) / 2) - 0.03, (a + b) / 2), (2 * wb, 0.05, b - a), 0, 0.02, 1)
    if it.get("cage"):   # a roll bar behind the seats
        z = it["cage"]
        wt = side_x(tree, belt(z) - 0.05, z) - 0.10
        bar = B.slot("cage", it.get("cage_color", "#8c8f96"))
        a, b = wt * 0.74, wt * 0.55
        pts = [(-wt, floor, z), (-wt, belt(z) - 0.02, z), (-a, under(a, z), z), (-b, under(b, z), z), (0, under(0, z), z), (b, under(b, z), z), (a, under(a, z), z),
               (wt, belt(z) - 0.02, z), (wt, floor, z)]
        pipe(B, bar, pts, 0.02)
        pipe(B, bar, [(-wt, belt(z) - 0.05, z), (wt, belt(z) - 0.05, z)], 0.018)
        pipe(B, bar, [(-a, under(a, z), z), (wt, floor + 0.1, z)], 0.016)
    # The lining: the roof and the pillars once more, a little inside, dark.
    me = ob.data
    names = [m.name for m in me.materials]
    out = {names.index(k) for k in ("glass", "well", "shut", "rim") if k in names}
    verts = {}
    for p in me.polygons:
        c0 = p.center
        if p.material_index in out or not (z0 < c0.z < z1) or c0.y < belt(c0.z) + 0.03:
            continue
        vs = []
        for i in p.vertices:
            if i not in verts:
                # Inwards by the skin as it was before the cuts: where they crowd, a vertex's own normal may point
                # anywhere, and the lining would come out through the paint.
                co = me.vertices[i].co
                n = sum((q[1] for q in tree.find_nearest_range(co, 0.06)), Vector())
                verts[i] = B.bm.verts.new(co - (n.normalized() if n.length > 0.1 else me.vertices[i].normal) * 0.02)
            vs.append(verts[i])
        try:
            B.bm.faces.new(vs[::-1]).material_index = dark   # (seen from inside)
        except ValueError:
            pass


def pipe(B, mi, pts, r, sides=6, closed=False):
    pts = [Vector(p) for p in pts]
    rings, n = [], len(pts)
    for i, p in enumerate(pts):
        t = (pts[(i + 1) % n] - pts[i - 1] if closed else pts[min(n - 1, i + 1)] - pts[max(0, i - 1)]).normalized()
        a = t.cross(Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((0, 1, 0))).normalized()
        b = t.cross(a)
        rings.append([B.bm.verts.new(p + (a * math.cos(2 * math.pi * k / sides) + b * math.sin(2 * math.pi * k / sides)) * r) for k in range(sides)])
    for r0, r1 in zip(rings, rings[1:] + (rings[:1] if closed else [])):
        if not closed or r1 is not rings[0]:
            shift = 0
        else:   # the last ring may have turned against the first
            shift = min(range(sides), key=lambda q: (r0[0].co - r1[q].co).length)
        for k in range(sides):
            B.bm.faces.new((r0[k], r0[(k + 1) % sides], r1[(k + 1 + shift) % sides], r1[(k + shift) % sides])).material_index = mi


def curtains(B, it, tree, belt, top):
    """Pleated cloth behind the side panes, its lower half gathered to the pillars when "tied"."""
    for c in it.get("curtains", []):
        mi = B.slot("curtain", c.get("color", "#3a1a30"))
        a, b = c["z"]
        n, m = max(8, int((b - a) / 0.014)), 7
        for sx in (-1, 1):
            grid = []
            for j in range(m + 1):
                row = []
                for i in range(n + 1):
                    t = i / n
                    z = a + (b - a) * t
                    y0, y1 = belt(z) - 0.02, top(z) - c.get("under", 0.11)
                    y = y0 + (y1 - y0) * j / m
                    if c.get("tied"):   # drawn aside: the cloth narrows towards its ribbon
                        k = 1 - 0.72 * math.exp(-((j / m - 0.30) / 0.30) ** 2)
                        z = a + (b - a) * (t * k * 0.5 if t < 0.5 else 1 - (1 - t) * k * 0.5)
                    x = side_x(tree, y, z) - 0.045 - 0.011 * math.sin(i * 2 * math.pi / 5)
                    row.append(B.bm.verts.new((sx * x, y, z)))
                grid.append(row)
            for r0, r1 in zip(grid, grid[1:]):
                for k in range(n):
                    if c.get("tied") and k == n // 2:
                        continue
                    B.bm.faces.new((r0[k], r0[k + 1], r1[k + 1], r1[k])).material_index = mi


# ------------------------------------------------------------------------------------------------------- soft shadows


def losses(spec, body):
    """The panels that can come off (front and rear bumper, bonnet, left and right door, boot), as boxes in the car's
    space along the shut lines: half width in front and behind, lowest, highest, front, rear, innermost |x|, how far
    the panes above go with it. "kit" gives them; its key "loss" names what is different about a car."""
    kit, det = spec["detail"].get("kit", {}), spec["detail"]
    wh, b, L = spec["wheels"], body.b, spec["len"] / 2
    R = wh["r"] + wh["gap"]
    far = 9.0

    def belt(z):
        return line_at(b["belt"], z)
    yf, yr = kit.get("bumper", [None, None])
    zf, zr = min(wh["z"]) - R + 0.03, max(wh["z"]) + R - 0.03
    out = {"front": [far, far, -far, yf, -far, zf, 0, 0] if yf else [far, far, -far, 0.40, -far, -L + 0.32, 0, 0],
           "rear": [far, far, -far, yr, zr, far, 0, 0] if yr else [far, far, -far, 0.62, L - 0.13, far, 0, 0]}

    def lid(d):
        (z0, z1), k = d["z"], d.get("k", 0.81)
        return [k * min(body.half_width(z), d.get("wide", 9)) for z in (z0, z1)] + [min(belt(z0), belt(z1)) - 0.16, far, z0, z1, 0, 0]
    if "hood" in kit:
        out["bonnet"] = lid(kit["hood"])
    if "boot" in kit:
        out["boot"] = lid(kit["boot"])
    elif "hatch" in kit:
        h = kit["hatch"]
        w = min(q[0] for q in h[:2])
        out["boot"] = [w, w, h[0][1], h[1][1], L - 0.42, far, 0, 0.9]
    if kit.get("doors"):
        z0, z1 = kit["doors"][0]
        out["door"] = [far, far, kit.get("sill", 0.27), (belt(z0) + belt(z1)) / 2 - 0.004, z0 + 0.01, z1, 0.45 * body.half_width(z0), 0.6]
    out.update(kit.get("loss", {}))
    return out


def bays(spec, body, B, tree):
    """What lies under the panels until they are gone: the engine in its bay, the boot with something in it, a van's
    hold, the beam behind each bumper."""
    kit = spec["detail"].get("kit", {})
    box = losses(spec, body)
    wh, L = spec["wheels"], spec["len"] / 2
    arch = wh["r"] + wh["gap"]
    dark, steel, iron = B.slot("bay", "#26262a"), B.slot("bay_steel", "#7c8088"), B.slot("bay_iron", "#4a4c52")
    red, black, white = B.slot("bay_red", "#a02418"), B.slot("bay_black", "#121214"), B.slot("bay_white", "#c8c8c0")

    def skin(x, z, less):
        hit = tree.ray_cast(Vector((x, 4, z)), Vector((0, -1, 0)))
        return (hit[0].y if hit[0] else line_at(body.b["top"], z)) - less

    def disc(at, r, h, mi, up=Vector((0, 1, 0)), n=14):
        pipe(B, mi, [Vector(at) - up * h / 2, Vector(at) + up * h / 2], r, n)
        u = up.cross(Vector((1, 0, 0)) if abs(up.x) < 0.9 else Vector((0, 0, 1))).normalized()
        v = up.cross(u)
        for s in (-1, 1):
            f = B.bm.faces.new([B.bm.verts.new(Vector(at) + up * s * h / 2 + (u * math.cos(2 * math.pi * k / n) + v * math.sin(2 * math.pi * k / n)) * r) for k in range(n)])
            f.material_index = mi
            f.normal_update()
            if f.normal.dot(up) * s < 0:
                f.normal_flip()

    def tub(lid, wing):   # open on top: along the opening's edge, inner wings over the wheels, the floor between
        w0, w1, _, _, z0, z1 = lid[:6]
        z0, z1 = z0 + 0.03, z1 - 0.02
        rows, low = [], 9.0
        for i in range(5):
            t = i / 4
            z, w = z0 + (z1 - z0) * t, (w0 + (w1 - w0) * t) - 0.03
            q = min(0.40, w - 0.08) if wing else w - 0.03
            ye, floor = skin(w, z, 0.03), max(0.24, skin(0, z, 0.03) - 0.40)
            low = min(low, floor)
            half = [(w, ye), (w - 0.01, ye - 0.09), (q, ye - 0.11), (q - 0.01, floor)] if wing else [(w, ye), (w - 0.005, ye - 0.06), (q, floor + 0.05), (q - 0.03, floor)]
            rows.append([B.bm.verts.new((-x, y, z)) for x, y in half] + [B.bm.verts.new((x, y, z)) for x, y in reversed(half)])
        for a, b in zip(rows, rows[1:]):
            for k in range(7):
                B.bm.faces.new((a[k], a[k + 1], b[k + 1], b[k])).material_index = dark
        B.bm.faces.new(rows[0]).material_index = dark
        B.bm.faces.new(list(reversed(rows[-1]))).material_index = dark
        return z0, z1, low

    def engine(lid):
        z0, z1, floor = tub(lid, True)
        w = min(lid[0], lid[1])
        n = min(0.56, (z1 - z0) - 0.36)
        c = z1 - 0.12 - n / 2 if lid[4] < 0 else (z0 + z1) / 2
        top = min(skin(0, c - n / 2, 0.06), skin(0, c + n / 2, 0.06))
        e = min(0.34, top - floor)
        soft_box(B, iron, (0, floor + e * 0.36, c), (0.36, e * 0.72, n), 0, 0.02, 1)   # the block
        for s in (-1, 1):   # both banks with their red covers, the pipes to the plugs
            soft_box(B, iron, (s * 0.15, floor + e * 0.62, c), (0.17, e * 0.36, n * 0.96), 0, 0.02, 1)
            soft_box(B, red, (s * 0.165, floor + e * 0.80, c), (0.13, 0.05, n * 0.92), 0, 0.02, 2)
            for k in range(4):
                z = c + n * (k - 1.5) * 0.23
                pipe(B, black, [(s * 0.09, floor + e * 0.86, z), (s * 0.14, floor + e * 0.86 + 0.035, z), (s * 0.20, floor + e * 0.76, z)], 0.008, 4)
                pipe(B, steel, [(s * 0.23, floor + e * 0.60, z), (s * 0.31, floor + e * 0.50, z), (s * 0.33, floor + e * 0.16, z)], 0.022, 6)
        soft_box(B, steel, (0, floor + e * 0.80, c), (0.15, e * 0.18, n * 0.7), 0, 0.02, 1)   # the manifold, the air filter
        disc((0, floor + e * 0.94, c), 0.125, 0.055, steel, n=18)
        disc((0, floor + e * 0.94 + 0.030, c), 0.07, 0.012, black, n=14)
        front = c - n / 2 if lid[4] < 0 else c + n / 2
        d = -1 if lid[4] < 0 else 1
        disc((0, floor + e * 0.40, front + d * 0.035), 0.085, 0.03, black, Vector((0, 0, 1)))   # pulleys and a belt
        disc((0.11, floor + e * 0.62, front + d * 0.035), 0.045, 0.03, steel, Vector((0, 0, 1)))
        disc((-0.11, floor + e * 0.62, front + d * 0.035), 0.045, 0.03, steel, Vector((0, 0, 1)))
        if lid[4] < 0:   # the radiator with its hoses
            h = min(0.30, skin(0, z0 + 0.07, 0.05) - floor)
            soft_box(B, black, (0, floor + h / 2, z0 + 0.07), (min(0.72, 1.5 * w), h, 0.05), 0, 0.01, 1)
            soft_box(B, steel, (0, floor + h - 0.01, z0 + 0.07), (min(0.76, 1.56 * w), 0.03, 0.065), 0, 0.01, 1)
            pipe(B, black, [(0.20, floor + h - 0.05, z0 + 0.10), (0.22, floor + e * 0.72, (z0 + front) / 2), (0.10, floor + e * 0.74, front)], 0.024, 7)
        yw = skin(w - 0.1, z1 - 0.2, 0.0)
        if w > 0.55:   # on the inner wings: the battery, a bottle, the struts' tops
            q = (0.40 + w) / 2 - 0.02
            soft_box(B, black, (q, yw - 0.115, z1 - 0.17), (min(0.18, w - 0.44), 0.08, 0.22), 0, 0.01, 1)
            soft_box(B, white, (-q, yw - 0.115, z1 - 0.17), (min(0.13, w - 0.46), 0.08, 0.18), 0, 0.02, 1)
            for s in (-1, 1):
                disc((s * q, yw - 0.13, (z0 + z1) / 2), min(0.075, (w - 0.42) / 2), 0.03, iron)

    def luggage(at, floor, k):
        if k % 3 == 0:   # a spare wheel, lying
            ring = []
            for i in range(16):
                a = 2 * math.pi * i / 16
                ring.append(at + Vector((math.cos(a) * 0.20, floor + 0.075, math.sin(a) * 0.20)))
            pipe(B, black, ring, 0.075, 8, closed=True)
            disc((at.x, floor + 0.08, at.z), 0.13, 0.05, steel, n=16)
        elif k % 3 == 1:   # a canister and a tool box
            soft_box(B, red, (at.x - 0.15, floor + 0.11, at.z), (0.14, 0.22, 0.30), 0, 0.02, 1)
            soft_box(B, iron, (at.x + 0.12, floor + 0.07, at.z), (0.22, 0.13, 0.36), 0, 0.01, 1)
        else:   # a sack and a spade
            soft_box(B, white, (at.x, floor + 0.09, at.z), (0.40, 0.17, 0.28), 4, 0.07, 3)
            pipe(B, B.slot("bay_wood", "#7a5a34"), [(at.x - 0.34, floor + 0.05, at.z + 0.18), (at.x + 0.36, floor + 0.17, at.z + 0.16)], 0.014, 5)
    pick = sum(map(ord, str(spec.get("seed", 1)))) + int(spec["len"] * 10)
    rear = kit.get("engine") == "rear"
    if "bonnet" in box:
        if rear:
            z0, z1, floor = tub(box["bonnet"], True)
            luggage(Vector((0, 0, (z0 + z1) / 2)), floor, 0)
        else:
            engine(box["bonnet"])
    if "boot" in box and "hold" not in kit and (kit.get("boot") or kit.get("tub")):
        if rear:
            engine(box["boot"])
        else:
            z0, z1, floor = tub(box["boot"], False)
            luggage(Vector((0.08, 0, (z0 + z1) / 2)), floor, pick)
    elif "boot" in box:   # open at the back: a room behind a hatch or a van's doors: "hold" {from, floor, what}
        w, _, y0, y1 = box["boot"][:4]
        hold = kit.get("hold", {})
        z1, z0 = L - 0.10, hold.get("from", L - 0.80)
        y0, y1, w = hold.get("floor", y0 + 0.02), (y1 if y1 < 5 else line_at(body.b["top"], L - 0.3)) - 0.03, w + 0.01
        z1 = min(z1, side_x_rear(tree, 0, (y0 + y1) / 2) - 0.03)
        a, b = [[B.bm.verts.new(p) for p in ((-w, y0, z), (w, y0, z), (w, y1, z), (-w, y1, z))] for z in (z0, z1)]
        for k in range(4):
            B.bm.faces.new((a[k], b[k], b[(k + 1) % 4], a[(k + 1) % 4])).material_index = dark
        B.bm.faces.new(a).material_index = dark
        what = hold.get("what")
        if what == "stretcher":
            soft_box(B, steel, (0, y0 + 0.26, (z0 + z1) / 2), (0.56, 0.05, z1 - z0 - 0.3), 0, 0.02, 1)
            soft_box(B, white, (0, y0 + 0.36, (z0 + z1) / 2), (0.52, 0.16, z1 - z0 - 0.4), 0, 0.06, 2)
            soft_box(B, red, (0, y0 + 0.37, (z0 + z1) / 2 - 0.1), (0.53, 0.15, 0.10), 0, 0.03, 1)
            for s in (-1, 1):
                pipe(B, steel, [(s * 0.22, y0, z1 - 0.25), (s * 0.22, y0 + 0.24, z1 - 0.40)], 0.018)
                soft_box(B, white, (s * (w - 0.10), y1 - 0.30, (z0 + z1) / 2), (0.18, 0.42, z1 - z0 - 0.2), 0, 0.01, 1)
        elif what == "gold":
            gold = B.slot("bay_gold", "#c89a30")
            for r in range(3):
                for c in range(5 - r):
                    for q in range(2):
                        soft_box(B, gold, ((c - (4 - r) / 2) * 0.21, y0 + 0.05 + r * 0.095, z1 - 0.28 - q * 0.36), (0.18, 0.085, 0.32), 0, 0.012, 1)
            for s in (-1, 1):
                soft_box(B, white, (s * (w - 0.24), y0 + 0.14, z0 + 0.35), (0.38, 0.30, 0.36), 0, 0.10, 3)
        elif what == "freezer":
            for s in (-1, 1):
                soft_box(B, white, (s * (w - 0.24), y0 + 0.40, (z0 + z1) / 2), (0.44, 0.80, z1 - z0 - 0.2), 0, 0.02, 1)
                soft_box(B, steel, (s * (w - 0.24), y0 + 0.82, (z0 + z1) / 2), (0.45, 0.03, z1 - z0 - 0.18), 0, 0.01, 1)
            soft_box(B, red, (0.02, y0 + 0.10, z1 - 0.45), (0.24, 0.20, 0.24), 0, 0.02, 1)
        elif what != "none":
            luggage(Vector((0.05, 0, (z0 + z1) / 2 + 0.05)), y0, pick)
    for key, s, z in (("front", -1, -L), ("rear", 1, L)):   # behind the bumpers: a plate and its beam
        y1 = min(box[key][3], 1.0) - 0.02
        w = body.half_width(z * 0.94) * 0.80
        z = z - s * 0.24
        soft_box(B, dark, (0, (0.20 + y1) / 2, z), (2 * w, y1 - 0.20, 0.03), 0, 0.01, 1)
        soft_box(B, steel, (0, (0.24 + y1) / 2, z + s * 0.07), (1.9 * w, 0.10, 0.07), 0, 0.02, 1)
        for x in (-0.5, 0.5):
            soft_box(B, iron, (x * w * 1.3, (0.24 + y1) / 2, z + s * 0.03), (0.09, 0.13, 0.08), 0, 0.01, 1)


def side_x_rear(tree, x, y):
    """The skin's rear end at that height."""
    hit = tree.ray_cast(Vector((x, y, 9)), Vector((0, 0, -1)))
    return hit[0].z if hit[0] else 9.0


def shade(obs, spec, rays=40, reach=0.55):
    """Ambient occlusion into a vertex colour on every object: what lies in a corner, a groove, under the car or in the
    cabin gets less of the sky. The panes let the light through."""
    verts, polys = [], []
    for ob in obs:
        me = ob.data
        clear = {i for i, m in enumerate(me.materials) if m and m.name.startswith(("glass", "lens"))}
        n0 = len(verts)
        verts += [v.co[:] for v in me.vertices]
        polys += [[n0 + i for i in p.vertices] for p in me.polygons if p.material_index not in clear]
    for x in (() if spec.get("standing") else (-1, 1)):   # the wheels (a vehicle by the road has its own)
        w = spec["wheels"]
        for z in w["z"]:
            n0, seg = len(verts), 16
            for sx in (x * (w["x"] - w["w"] / 2), x * (w["x"] + w["w"] / 2)):
                verts += [(sx, w["r"] + w["r"] * math.sin(2 * math.pi * k / seg), z + w["r"] * math.cos(2 * math.pi * k / seg)) for k in range(seg)]
            polys += [[n0 + k, n0 + (k + 1) % seg, n0 + seg + (k + 1) % seg, n0 + seg + k] for k in range(seg)]
            polys += [[n0 + k for k in range(seg)], [n0 + seg + k for k in range(seg)]]
    n0 = len(verts)
    verts += [(-6, 0, -6), (6, 0, -6), (6, 0, 6), (-6, 0, 6)]
    polys.append([n0, n0 + 1, n0 + 2, n0 + 3])
    tree = BVHTree.FromPolygons(verts, polys)
    rng = random.Random(5)
    dirs = []
    while len(dirs) < rays:
        d = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))
        if 0.05 < d.length <= 1:
            dirs.append(d.normalized())
    for ob in obs:
        me = ob.data
        lift = 0.024 if ob is obs[0] else 0.004   # the skin: plates and letters on it cast no shadow across a panel
        lay = me.color_attributes.new("AO", "BYTE_COLOR", "CORNER")
        cache, n = {}, len(me.loops)
        vi, no, co = array("i", [0]) * n, array("f", [0.0]) * (3 * n), array("f", [0.0]) * (3 * len(me.vertices))
        me.loops.foreach_get("vertex_index", vi)
        me.corner_normals.foreach_get("vector", no)
        me.vertices.foreach_get("co", co)
        out = array("f", [1.0]) * (4 * n)
        for li in range(n):
            i, nx, ny, nz = vi[li], no[3 * li], no[3 * li + 1], no[3 * li + 2]
            key = (i, round(nx * 6), round(ny * 6), round(nz * 6))
            a = cache.get(key)
            if a is None:
                nn = Vector((nx, ny, nz))
                o = Vector((co[3 * i], co[3 * i + 1], co[3 * i + 2])) + nn * lift
                tot = got = 0.0
                for d in dirs:
                    c = d.dot(nn)
                    if c < 0:
                        d, c = -d, -c
                    if c < 0.08:
                        continue
                    c *= 0.6 + 0.4 * max(0.0, d.y)   # more light comes from above
                    tot += c
                    hit = tree.ray_cast(o, d, reach)
                    got += c * (1.0 if hit[0] is None else min(1.0, (hit[3] / reach)) ** 0.8)
                a = max(0.0, min(1.0, got / tot if tot else 1.0))
                a = cache[key] = 0.18 + 0.82 * min(1.0, a * 1.12)
            out[4 * li] = out[4 * li + 1] = out[4 * li + 2] = a
        lay.data.foreach_set("color_srgb", out)
        me.color_attributes.active_color = lay
