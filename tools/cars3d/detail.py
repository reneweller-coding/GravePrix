"""The finer work on a car's body for make_car.py (description key "detail"): flared wheel arches, creases and domes
pressed into the skin, real shut lines, recessed grilles and lamps behind their covers, panes with a black rim, a cabin
to look into, and soft shadows in the corners baked into the vertex colours.

Every outline is a signed distance (negative inside) in one of four views: "top" (x, z), "side" (z, y), "front" and
"rear" (x, y). The skin is cut along its levels, so borders are as smooth as the skin itself.
"""
import math
import random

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
        if "circle" in d:
            cx, cy, cr = d["circle"]
            v = math.hypot(p[0] - cx, p[1] - cy) - cr
        elif "line" in d:
            v = p[1] - line_at(d["line"], p[0])
        else:
            v = poly_distance(p, poly) - r
        if wheels and view == "side" and d.get("arches", True):
            for z in wheels["z"]:
                v = max(v, wheels["r"] + wheels["gap"] + d.get("clear", 0.07) - math.hypot(c.z - z, c.y - wheels["r"]))
        return v
    return f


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


def shape(ob, spec, skip):
    """Bulges, creases, domes and the arches' flares: the skin cut where the sheet bends, then moved."""
    det, wh = spec["detail"], spec["wheels"]
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    crease_layer(bm)
    # Nose and tail are caps with long thin faces: a grid of cuts gives them something to bend and cut along.
    for k in range(-3, 4):
        cut_level(bm, lambda c, n: c.x if abs(n.z) > 0.6 else FAR, k * 0.22, skip)
    for k in range(9):
        cut_level(bm, lambda c, n: c.y if abs(n.z) > 0.6 else FAR, 0.26 + k * 0.07, skip)
    for b in det.get("bulges", []):   # soft: a haunch, a hip
        bm.normal_update()
        for v in bm.verts:
            c = v.co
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
        on = cut_level(bm, f, 0.0, skip)
        on2 = cut_level(bm, f, -w, skip)
        if d.get("sharp", True):
            sharpen(bm, on)
            sharpen(bm, on2)
        bm.normal_update()
        for v in [v for v in bm.verts if f(v.co, v.normal) < 0]:
            v.co.y += d["h"] * smoothstep(0, w, -f(v.co, v.normal))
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
                k = 1.0 if t < 0.023 else 1 - smoothstep(0.022, fl["w"], t)
                c.x += math.copysign(fl["h"] * k * smoothstep(0.10, 0.3, c.y), c.x)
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


# ----------------------------------------------------------------------------------------------------- shut lines etc.


def seams(ob, spec, slot, skip):
    """Real shut lines: a groove a few millimetres wide along each outline."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    mi = slot("shut", spec["detail"].get("shut", "#060607"))
    for d in spec["detail"].get("seams", []):
        f = outline(d, spec["wheels"])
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
        on = cut_level(bm, f, 0.0, skip)
        sharpen(bm, on)
        faces = [x for x in bm.faces if x.material_index not in skip and f(x.calc_center_median(), x.normal) < 0
                 and all(f(v.co, v.normal) < 0.004 or v in on for v in x.verts)]
        faces = islands(faces)[0] if faces and not d.get("islands") else faces
        if not faces:
            print("  opening without a face:", d.get("name", d["view"]))
            continue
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
        rim, wide = slot("rim", "#050506"), spec["detail"].get("rim", 0.022)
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
    for a, b in zip(rows, rows[1:]):
        for k in range(5):
            B.bm.faces.new((a[k], a[k + 1], b[k + 1], b[k])).material_index = soft if k in (0, 4) else dark
    for r in (rows[0], rows[-1]):
        B.bm.faces.new(r).material_index = dark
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
                w = me.vertices[i]
                verts[i] = B.bm.verts.new(w.co - w.normal * 0.02)
            vs.append(verts[i])
        try:
            B.bm.faces.new(vs).material_index = dark
        except ValueError:
            pass


def pipe(B, mi, pts, r, sides=6):
    pts = [Vector(p) for p in pts]
    rings = []
    for i, p in enumerate(pts):
        t = (pts[min(len(pts) - 1, i + 1)] - pts[max(0, i - 1)]).normalized()
        a = t.cross(Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((0, 1, 0))).normalized()
        b = t.cross(a)
        rings.append([B.bm.verts.new(p + (a * math.cos(2 * math.pi * k / sides) + b * math.sin(2 * math.pi * k / sides)) * r) for k in range(sides)])
    for r0, r1 in zip(rings, rings[1:]):
        for k in range(sides):
            B.bm.faces.new((r0[k], r0[(k + 1) % sides], r1[(k + 1) % sides], r1[k])).material_index = mi


# ------------------------------------------------------------------------------------------------------- soft shadows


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
    for x in (-1, 1):   # the wheels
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
        lay = me.color_attributes.new("AO", "BYTE_COLOR", "CORNER")
        cache = {}
        normals = me.corner_normals
        for li, loop in enumerate(me.loops):
            n = Vector(normals[li].vector)
            key = (loop.vertex_index, round(n.x * 6), round(n.y * 6), round(n.z * 6))
            if key not in cache:
                o = me.vertices[loop.vertex_index].co + n * 0.004
                tot = got = 0.0
                for d in dirs:
                    c = d.dot(n)
                    if c < 0:
                        d, c = -d, -c
                    if c < 0.08:
                        continue
                    c *= 0.6 + 0.4 * max(0.0, d.y)   # more light comes from above
                    tot += c
                    hit = tree.ray_cast(o, d, reach)
                    got += c * (1.0 if hit[0] is None else min(1.0, (hit[3] / reach)) ** 0.8)
                cache[key] = max(0.0, min(1.0, got / tot if tot else 1.0))
            a = cache[key]
            a = 0.18 + 0.82 * min(1.0, a * 1.12)
            lay.data[li].color_srgb = (a, a, a, 1.0)
        me.color_attributes.active_color = lay
