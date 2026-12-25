"""Models the cars' wheels in Blender (assets/cars/wheel_<style>.glb): a tyre with its tread and round shoulders, a rim
with real spokes, the brake disc behind them. Unit size: radius 1, width 1 along x, the outer side at +x; the game
scales them to the wheel's spot and turns the left ones round. What is white takes the car's rim colour.

    "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --python-exit-code 1 -P tools/cars3d/make_wheels.py
"""
import math
import os
import sys

import bpy
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import detail  # noqa: E402

SEG = 36
COL = {"tyre": (0.020, 0.020, 0.022), "tread": (0.009, 0.009, 0.010), "letters": (0.55, 0.55, 0.52), "white": (0.80, 0.79, 0.74), "rim": (1, 1, 1),
       "rim_dark": (0.22, 0.22, 0.23), "disc": (0.20, 0.20, 0.21), "caliper": (0.45, 0.02, 0.02), "hole": (0.004, 0.004, 0.005), "cap": (0.85, 0.85, 0.85)}


class Mesh:
    def __init__(self):
        self.v, self.f, self.m, self.names = [], [], [], []

    def mat(self, n):
        if n not in self.names:
            self.names.append(n)
        return self.names.index(n)

    def add(self, pts):
        self.v += [tuple(p) for p in pts]
        return list(range(len(self.v) - len(pts), len(self.v)))

    def lathe(self, prof, mat, seg=SEG, off=0.0):
        """Rings about x through (x, r) points; mat a name, or one a strip, or a function (strip, segment) -> name."""
        rings = [self.add([(x, r * math.cos(2 * math.pi * (k + off) / seg), r * math.sin(2 * math.pi * (k + off) / seg)) for k in range(seg)]) for x, r in prof]
        for i, (a, b) in enumerate(zip(rings, rings[1:])):
            for k in range(seg):
                k1 = (k + 1) % seg
                self.f.append((a[k], a[k1], b[k1], b[k]))
                self.m.append(self.mat(mat(i, k) if callable(mat) else mat if isinstance(mat, str) else mat[i]))
        return rings

    def disc(self, x, r, mat, seg=SEG):
        self.f.append(tuple(self.add([(x, r * math.cos(2 * math.pi * k / seg), r * math.sin(2 * math.pi * k / seg)) for k in range(seg)])))
        self.m.append(self.mat(mat))

    def spoke(self, ang, rows, mat, back=0.10):
        """A spoke: rows of (radius, half width, x of its face); its sides run back by back."""
        c, s = math.cos(ang), math.sin(ang)

        def at(r, w, x):
            return (x, r * c - w * s, r * s + w * c)
        rr = [self.add([at(r, -w, x - back), at(r, -w * 0.72, x), at(r, w * 0.72, x), at(r, w, x - back)]) for r, w, x in rows]
        for a, b in zip(rr, rr[1:]):
            for k in range(3):
                self.f.append((a[k], a[k + 1], b[k + 1], b[k]))
                self.m.append(self.mat(mat))


def tyre(M, bead, white=False, blocks=False):
    """The tyre: tread with grooves, shoulders, sidewalls down to the bead."""
    side = [(0.30, 1.0), (0.40, 0.985), (0.47, 0.945), (0.50, 0.88), (0.49, 0.80), (0.44, bead)]

    def sidewall(i, k):
        return "white" if white and i == 3 else "tread" if blocks and i < 2 and k % 3 == 0 else "tyre"
    M.lathe(side, sidewall)
    M.lathe([(-x, r) for x, r in reversed(side)], "tyre")
    g = [(0.30, 1.0), (0.275, 0.972), (0.225, 0.972), (0.20, 1.0), (0.03, 1.0), (0.02, 0.972), (-0.02, 0.972), (-0.03, 1.0), (-0.20, 1.0), (-0.225, 0.972),
         (-0.275, 0.972), (-0.30, 1.0)]

    def tread(i, k):
        return "tread" if i in (0, 1, 2, 4, 5, 6, 8, 9, 10) or (k % 3 == 0 and blocks) else "tyre"
    M.lathe(g, tread)


def barrel(M, bead, lip=0.46, well=-0.30, mat="rim"):
    M.lathe([(0.44, bead), (lip, bead - 0.005), (lip, bead - 0.03), (lip - 0.05, bead - 0.055), (well, bead - 0.10)], [mat, mat, mat, "rim_dark"])


def brake(M, r=0.52):
    M.disc(0.02, r, "disc", 24)
    M.lathe([(0.02, r), (-0.05, r)], "disc", 24)
    M.disc(0.05, 0.20, "rim_dark", 12)
    a = [math.radians(d) for d in (62, 76, 90, 104, 118)]
    face = [M.add([(x, q * math.cos(t), q * math.sin(t)) for t in a for q in (r * 0.66, r * 1.08)]) for x in (0.11, -0.02)]
    for f in face[:1]:
        for i in range(4):
            M.f.append((f[2 * i], f[2 * i + 1], f[2 * i + 3], f[2 * i + 2]))
            M.m.append(M.mat("caliper"))
    for i in range(4):
        for j in (0, 1):
            M.f.append((face[0][2 * i + j], face[0][2 * i + 2 + j], face[1][2 * i + 2 + j], face[1][2 * i + j]))
            M.m.append(M.mat("caliper"))
    M.disc(-0.31, 0.70, "hole", 20)


def hub(M, x, r=0.10, nuts=5, mat="cap", ring=0.17):
    M.lathe([(x - 0.05, r), (x, r * 0.92), (x + 0.012, r * 0.6)], mat, 14)
    M.disc(x + 0.012, r * 0.6, mat, 14)
    for i in range(nuts):
        a = 2 * math.pi * (i + 0.5) / nuts
        o = M.add([(x - 0.012, ring * math.cos(a) + 0.022 * math.cos(b), ring * math.sin(a) + 0.022 * math.sin(b)) for b in (2 * math.pi * k / 6 for k in range(6))])
        M.f.append(tuple(o))
        M.m.append(M.mat("hole"))


def alloy(M):   # ten slim spokes in pairs, a current alloy
    tyre(M, 0.755)
    barrel(M, 0.755)
    brake(M, 0.55)
    for i in range(5):
        for d in (-0.17, 0.17):
            M.spoke(2 * math.pi * i / 5 + d, [(0.12, 0.055, 0.30), (0.40, 0.042, 0.33), (0.70, 0.048, 0.42)], "rim")
    M.lathe([(0.20, 0.215), (0.30, 0.205)], "rim", 20)
    M.disc(0.30, 0.205, "rim", 20)
    hub(M, 0.335, 0.075)


def muscle(M):   # five broad spokes, deep in a polished lip
    tyre(M, 0.72, blocks=True)
    barrel(M, 0.72, 0.48)
    brake(M, 0.50)
    for i in range(5):
        M.spoke(2 * math.pi * i / 5, [(0.10, 0.10, 0.24), (0.34, 0.088, 0.22), (0.52, 0.105, 0.17), (0.66, 0.15, 0.14)], "rim", 0.12)
    M.lathe([(0.10, 0.25), (0.23, 0.235)], "rim", 20)
    M.disc(0.23, 0.235, "rim", 20)
    hub(M, 0.32, 0.095)
    M.lathe([(0.23, 0.10), (0.32, 0.095)], "cap", 14)


def steel(M):   # a pressed steel wheel with its holes
    tyre(M, 0.68, blocks=True)
    barrel(M, 0.68, 0.45)
    M.disc(-0.31, 0.62, "hole", 20)

    def face(i, k):
        return "hole" if i == 1 and k % 4 in (1, 2) else "rim"
    M.lathe([(0.24, 0.63), (0.20, 0.56), (0.24, 0.44), (0.30, 0.36), (0.22, 0.26), (0.24, 0.12)], face, 32)
    hub(M, 0.27, 0.125)


def hubcap(M):   # a full chrome cap in a white wall: hearses and limousines
    tyre(M, 0.70, white=True)
    barrel(M, 0.70, 0.46)
    M.lathe([(0.40, 0.665), (0.43, 0.60), (0.40, 0.52), (0.42, 0.44)], ["rim", "rim_dark", "rim"])

    def fins(i, k):
        return "rim" if k % 2 else "rim_dark"
    M.lathe([(0.42, 0.44), (0.40, 0.22)], fins)
    M.lathe([(0.40, 0.22), (0.47, 0.18), (0.50, 0.08)], "cap", 20)
    M.disc(0.50, 0.08, "cap", 20)
    M.disc(-0.31, 0.64, "hole", 20)


def truck(M):   # a deep dish with eight nuts and coarse blocks
    tyre(M, 0.62, blocks=True)
    barrel(M, 0.62, 0.46)
    M.disc(-0.31, 0.56, "hole", 20)

    def face(i, k):
        return "hole" if i == 1 and k % 4 == 0 else "rim"
    M.lathe([(0.12, 0.57), (0.05, 0.50), (0.05, 0.36), (0.12, 0.30), (0.30, 0.24)], face, 32)
    M.disc(0.30, 0.24, "rim", 32)
    hub(M, 0.40, 0.12, 8, ring=0.19)


def main():
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    out = argv[0] if argv else os.path.join(root, "assets", "cars")
    for name, make in {"alloy": alloy, "muscle": muscle, "steel": steel, "cap": hubcap, "truck": truck}.items():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        M = Mesh()
        make(M)
        me = bpy.data.meshes.new(name)
        me.from_pydata(M.v, [], M.f)
        for n in M.names:
            m = bpy.data.materials.new(("chrome_" if n in ("rim", "cap", "rim_dark") else "") + n)
            m.use_nodes = True
            m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*COL[n], 1)
            me.materials.append(m)
        for p, k in zip(me.polygons, M.m):
            p.material_index = k
        ob = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(ob)
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts[:], dist=1e-5)
        # Outwards: away from the axle, or along it for the faces.
        bm.normal_update()
        for f in bm.faces:
            c = f.calc_center_median()
            r = Vector((0, c.y, c.z))
            if abs(f.normal.x) > 0.5:
                if f.normal.x * (1 if c.x > -0.32 else -1) < 0:
                    f.normal_flip()
            elif f.normal.dot(r) < 0 and r.length > 0.8:
                f.normal_flip()
            elif f.normal.dot(r) > 0 and 0.58 < r.length < 0.77 and M.names[f.material_index].startswith("rim"):
                f.normal_flip()
        bm.to_mesh(me)
        bm.free()
        me.shade_smooth()
        me.set_sharp_from_angle(angle=math.radians(35))
        shade(ob)
        me.transform(Matrix.Rotation(math.pi / 2, 4, "X"))
        print("wheel_%s: %d faces" % (name, sum(len(p.vertices) - 2 for p in me.polygons)))
        bpy.ops.export_scene.gltf(filepath=os.path.join(out, "wheel_%s.glb" % name), export_format="GLB", export_yup=True, export_apply=True, export_normals=True,
                                  export_texcoords=False, export_materials="EXPORT", export_cameras=False, export_lights=False, export_vertex_color="ACTIVE")


def shade(ob):
    """Soft shadows between the spokes: the wheel alone, no ground, the same light from all sides."""
    me = ob.data
    tree = detail.BVHTree.FromPolygons([v.co[:] for v in me.vertices], [p.vertices[:] for p in me.polygons])
    import random
    rng, dirs = random.Random(3), []
    while len(dirs) < 40:
        d = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1)))
        if 0.05 < d.length <= 1:
            dirs.append(d.normalized())
    lay, cache = me.color_attributes.new("AO", "BYTE_COLOR", "CORNER"), {}
    for i, loop in enumerate(me.loops):
        n = Vector(me.corner_normals[i].vector)
        key = (loop.vertex_index, round(n.x * 6), round(n.y * 6), round(n.z * 6))
        if key not in cache:
            o, tot, got = me.vertices[loop.vertex_index].co + n * 0.01, 0.0, 0.0
            for d in dirs:
                c = d.dot(n)
                if c < 0:
                    d, c = -d, -c
                tot += c
                hit = tree.ray_cast(o, d, 0.9)
                got += c * (1.0 if hit[0] is None else hit[3] / 0.9)
            cache[key] = 0.22 + 0.78 * min(1.0, got / tot * 1.1)
        a = cache[key]
        lay.data[i].color_srgb = (a, a, a, 1)
    me.color_attributes.active_color = lay


main()
