"""Rounded figures out of distance fields: bodies grown together from capsules, eggs, blocks and robes, drawn over with a net of
even triangles (surface nets), their colours and the shade in their folds baked into the corners. Pure numpy, no Blender.

A Figure collects parts; every part has a colour, may be smoothly joined (k), cut out (cut=True) or roughened. write() saves a
GLB the game's `part shell of=NAME` reads: corners' colours over a white material.
"""
import json, math, os, struct
import numpy as np

def _rot(yaw=0.0, pitch=0.0, roll=0.0):
    """Turn: clockwise from above, nose up, right side down (degrees), like the forge's rot, pitch, roll."""
    a, b, c = (math.radians(v) for v in (yaw, pitch, roll))
    ry = np.array([[math.cos(a), 0, -math.sin(a)], [0, 1, 0], [math.sin(a), 0, math.cos(a)]])
    rx = np.array([[1, 0, 0], [0, math.cos(b), -math.sin(b)], [0, math.sin(b), math.cos(b)]])
    rz = np.array([[math.cos(c), math.sin(c), 0], [-math.sin(c), math.cos(c), 0], [0, 0, 1]])
    return ry @ rx @ rz

def _hash(i, j, k, s):
    h = (i * 374761393 + j * 668265263 + k * 2147483647 % 4294967291 + s * 1274126177) & 0xFFFFFFFF
    h = ((h ^ (h >> 13)) * 1103515245) & 0xFFFFFFFF
    return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0

def noise(p, freq=1.0, seed=1):
    """Smooth value noise, 0..1, for points (n, 3)."""
    q = p * freq; i = np.floor(q).astype(np.int64); f = q - i; f = f * f * (3 - 2 * f); out = 0.0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                w = (f[:, 0] if a else 1 - f[:, 0]) * (f[:, 1] if b else 1 - f[:, 1]) * (f[:, 2] if c else 1 - f[:, 2])
                out = out + w * _hash(i[:, 0] + a, i[:, 1] + b, i[:, 2] + c, seed)
    return out

PAINT = {"paint0": 10, "paint1": 11, "paint2": 12}   # the colours `shell` is given: color=, col2=, col3=
SHINE = {"": 255, "paint": 1, "glass": 2, "metal": 4}

def rgb(c):
    if c in PAINT: return np.ones(3)
    if isinstance(c, str): c = tuple(int(c[k:k + 2], 16) for k in (1, 3, 5))
    return np.array(c, float) / 255.0

class Figure:
    def __init__(self, cell=0.05, color="#8a8a86", k=0.04):
        self.cell, self.color, self.k, self.parts, self.rough, self.stains, self.mats = cell, color, k, [], None, None, {}

    # ---- the parts: f(points) -> distance; lo, hi: the box they fill
    def _add(self, f, lo, hi, color=None, k=None, cut=False, mirror=False, mat=""):
        code = PAINT.get(color or self.color, SHINE[mat])
        self.parts.append(dict(f=f, lo=np.array(lo, float), hi=np.array(hi, float), c=rgb(color or self.color), k=self.k if k is None else k, cut=cut, code=code))
        if mirror:
            self.parts.append(dict(f=lambda p, g=f: g(p * [-1, 1, 1]), lo=np.array([-hi[0], lo[1], lo[2]], float), hi=np.array([-lo[0], hi[1], hi[2]], float), c=rgb(color or self.color), k=self.k if k is None else k, cut=cut, code=code))
        return self

    def limb(self, a, b, ra, rb=None, flat=1.0, **kw):
        """A round cone from a to b."""
        rb = ra if rb is None else rb; a, b = np.array(a, float), np.array(b, float); d = b - a; dd = max(1e-9, float(d @ d)); m = max(ra, rb)
        def f(p):
            q = p - a; t = np.clip(q @ d / dd, 0, 1); return np.linalg.norm(q - t[:, None] * d, axis=1) - (ra + (rb - ra) * t)
        return self._add(f, np.minimum(a, b) - m, np.maximum(a, b) + m, **kw)

    def chain(self, pts, rs, **kw):
        """Limbs through points, a radius at each."""
        for i in range(len(pts) - 1): self.limb(pts[i], pts[i + 1], rs[i], rs[i + 1], **kw)
        return self

    def egg(self, at, r, rot=(0, 0, 0), **kw):
        at, r = np.array(at, float), np.array(r if hasattr(r, "__len__") else (r, r, r), float); R = _rot(*rot); m = r.max()
        def f(p):
            q = (p - at) @ R; k0 = np.linalg.norm(q / r, axis=1); k1 = np.linalg.norm(q / (r * r), axis=1); return np.where(k0 < 1e-6, -r.min(), k0 * (k0 - 1) / np.maximum(k1, 1e-9))
        return self._add(f, at - m, at + m, **kw)

    def block(self, at, size, rnd=0.02, rot=(0, 0, 0), **kw):
        at, h = np.array(at, float), np.array(size, float) / 2 - rnd; R = _rot(*rot); m = np.linalg.norm(h) + rnd
        def f(p):
            q = np.abs((p - at) @ R) - h; return np.linalg.norm(np.maximum(q, 0), axis=1) + np.minimum(q.max(axis=1), 0) - rnd
        return self._add(f, at - m, at + m, **kw)

    def ring(self, at, r, t, rot=(0, 0, 0), **kw):
        at = np.array(at, float); R = _rot(*rot); m = r + t
        def f(p):
            q = (p - at) @ R; return np.hypot(np.hypot(q[:, 0], q[:, 2]) - r, q[:, 1]) - t
        return self._add(f, at - m, at + m, **kw)

    def turned(self, prof, at=(0, 0, 0), folds=0, deep=0.0, twist=0.0, sx=1.0, sz=1.0, rot=(0, 0, 0), wander=0.0, seed=1, **kw):
        """A body of revolution through (radius, height) points; folds= pleats round it, deep= how deep at its foot (they fade
        towards the top), twist= how far they turn, wander= how uneven they are."""
        at = np.array(at, float); R = _rot(*rot); pr = np.array(prof, float); r, h = pr[:, 0], pr[:, 1]; m = max(r.max() * max(sx, sz) * (1 + deep), h.max() - min(0, h.min())) * 1.1
        def f(p):
            q = (p - at) @ R; y = np.clip(q[:, 1], h[0], h[-1]); x, z = q[:, 0] / sx, q[:, 2] / sz
            w = np.interp(y, h, r); rho = np.hypot(x, z)
            if folds:
                t = (y - h[0]) / (h[-1] - h[0]); a = np.arctan2(z, x) + twist * t
                n = noise(np.stack([np.cos(a) * 1.7 + 5, y * 0.9 / max(1e-3, h[-1] - h[0]) + 3, np.sin(a) * 1.7 + 5], 1), 1.0, seed) if wander else 0.5
                w = w * (1 + deep * (1 - 0.75 * t) * np.sin(folds * a + wander * 9 * (n - 0.5)) * (0.55 + 0.9 * (n if wander else 0.5)))
            d = (rho - w) * min(sx, sz) * 0.85; e = np.maximum(h[0] - q[:, 1], q[:, 1] - h[-1]); return np.maximum(d, e)
        return self._add(f, at - m, at + m, **kw)

    def slab(self, at, size, bend=0.0, rot=(0, 0, 0), rnd=0.01, **kw):
        """A thin block bent along its length (z): a tail, a cloth, a wing."""
        at, h = np.array(at, float), np.array(size, float) / 2 - rnd; R = _rot(*rot); m = np.linalg.norm(h) + rnd + abs(bend) * h[2] ** 2
        def f(p):
            q = (p - at) @ R; q = q.copy(); q[:, 1] -= bend * q[:, 2] ** 2; e = np.abs(q) - h; return (np.linalg.norm(np.maximum(e, 0), axis=1) + np.minimum(e.max(axis=1), 0) - rnd) * 0.8
        return self._add(f, at - m, at + m, **kw)

    def weather(self, amount=0.01, freq=6.0, seed=3): self.rough = (amount, freq, seed); return self
    def stain(self, color, where, amount=1.0): self.stains = (self.stains or []) + [(rgb(color), where, amount)]; return self

    # ---- the field
    def field(self, p, col=False):
        d = np.full(len(p), 9.0); c = np.tile(self.parts[0]["c"], (len(p), 1)) if col else None; code = np.full(len(p), self.parts[0]["code"]) if col else None
        for q in self.parts:
            k = q["k"]; pad = max(k * 1.5, self.cell * 3) + 0.02
            on = np.all((p > q["lo"] - pad) & (p < q["hi"] + pad), axis=1)
            if not on.any(): continue
            e = q["f"](p[on]); cur = d[on]
            if q["cut"]:
                h = np.clip(0.5 - 0.5 * (cur + e) / max(k, 1e-6), 0, 1); new = cur + (-e - cur) * h + k * h * (1 - h)
                if col: c[on] = np.where((h > 0.4)[:, None], q["c"], c[on]); code[on] = np.where(h > 0.4, q["code"], code[on])
            else:
                h = np.clip(0.5 + 0.5 * (cur - e) / max(k, 1e-6), 0, 1); new = cur + (e - cur) * h - k * h * (1 - h)
                if col: w = np.clip((h - 0.5) * 4 + 0.5, 0, 1)[:, None]; c[on] = c[on] * (1 - w) + q["c"] * w; code[on] = np.where(w[:, 0] > 0.5, q["code"], code[on])
            d[on] = new
        if self.rough: d = d + self.rough[0] * (noise(p, self.rough[1], self.rough[2]) + 0.5 * noise(p, self.rough[1] * 2.3, self.rough[2] + 1) - 0.75)
        return (d, c, code) if col else d

    def mesh(self):
        s = self.cell; lo = np.min([q["lo"] for q in self.parts if not q["cut"]], axis=0) - 2.5 * s; hi = np.max([q["hi"] for q in self.parts if not q["cut"]], axis=0) + 2.5 * s
        n = np.ceil((hi - lo) / s).astype(int) + 1; g = np.stack(np.meshgrid(*[np.arange(v) for v in n], indexing="ij"), -1).reshape(-1, 3)
        d = np.concatenate([self.field(lo + part * s) for part in np.array_split(g, max(1, len(g) // 400000))]).reshape(n); inside = d < 0
        # one point in every cell the skin crosses: the middle of the crossings on its edges
        cn = n - 1; acc = np.zeros((*cn, 3)); cnt = np.zeros(cn)
        for ax in range(3):
            a = [slice(None)] * 3; b = [slice(None)] * 3; a[ax] = slice(0, -1); b[ax] = slice(1, None); da, db = d[tuple(a)], d[tuple(b)]; cross = (da < 0) != (db < 0); t = np.where(cross, da / np.where(cross, da - db, 1), 0)
            o1, o2 = [k for k in range(3) if k != ax]
            for u in (0, 1):
                for v in (0, 1):
                    sl = [slice(None)] * 3; sl[o1] = slice(u, u + cn[o1]); sl[o2] = slice(v, v + cn[o2]); cr, tt = cross[tuple(sl)], t[tuple(sl)]
                    acc[..., ax] += np.where(cr, tt, 0); acc[..., o1] += np.where(cr, u, 0); acc[..., o2] += np.where(cr, v, 0); cnt += cr
        use = cnt > 0; ids = np.full(cn, -1); ids[use] = np.arange(use.sum()); cell = np.stack(np.nonzero(use), 1); pos = lo + (cell + acc[use] / cnt[use][:, None]) * s
        faces = []
        for ax in range(3):
            o1, o2 = (ax + 1) % 3, (ax + 2) % 3; a = [slice(None)] * 3; b = [slice(None)] * 3; a[ax] = slice(0, -1); b[ax] = slice(1, None); ia, ib = inside[tuple(a)], inside[tuple(b)]; e = np.stack(np.nonzero(ia != ib), 1)
            e = e[(e[:, o1] > 0) & (e[:, o2] > 0) & (e[:, o1] < cn[o1]) & (e[:, o2] < cn[o2])]
            def at(u, v): q = e.copy(); q[:, o1] -= u; q[:, o2] -= v; return ids[q[:, 0], q[:, 1], q[:, 2]]
            quad = np.stack([at(1, 1), at(0, 1), at(0, 0), at(1, 0)], 1); flip = ~ia[e[:, 0], e[:, 1], e[:, 2]]; quad[flip] = quad[flip][:, ::-1]; faces.append(quad)
        q = np.concatenate(faces); q = q[(q >= 0).all(1)]
        # onto the skin itself, and the normals from the field
        def grad(p, h): return np.stack([self.field(p + np.eye(3)[k] * h) - self.field(p - np.eye(3)[k] * h) for k in range(3)], 1) / (2 * h)
        for _ in range(2):
            nn = grad(pos, s * 0.35); l = np.maximum(np.linalg.norm(nn, axis=1), 1e-6); pos -= nn / l[:, None] * np.clip(self.field(pos) / np.maximum(l, 0.4), -0.5 * s, 0.5 * s)[:, None]
        nn = grad(pos, s * 0.45); nn /= np.maximum(np.linalg.norm(nn, axis=1), 1e-6)[:, None]
        # the shorter diagonal
        a, b, c, e = (pos[q[:, k]] for k in range(4)); sh = np.linalg.norm(a - c, axis=1) <= np.linalg.norm(b - e, axis=1)
        tri = np.concatenate([q[sh][:, [0, 1, 2]], q[sh][:, [0, 2, 3]], q[~sh][:, [0, 1, 3]], q[~sh][:, [1, 2, 3]]])
        ok = np.linalg.norm(np.cross(pos[tri[:, 1]] - pos[tri[:, 0]], pos[tri[:, 2]] - pos[tri[:, 0]]), axis=1) > 1e-9; return pos, nn, tri[ok]

    def shade(self, pos, nn):
        """The corners' colours: the parts' own, darker where the skin around closes in, lighter on the edges that wear."""
        _, c, code = self.field(pos, True); size = float((pos.max(0) - pos.min(0)).max()); ao = 0.0; w = 0.0
        for i, h in enumerate((0.012, 0.03, 0.06, 0.11)):
            h *= size; f = 0.8 ** i; ao = ao + f * np.clip((h - self.field(pos + nn * h)) / h, 0, 1); w += f
        shade = np.clip(1 - 1.25 * ao / w, 0.22, 1) * (0.86 + 0.14 * np.clip(nn[:, 1] * 0.5 + 0.8, 0, 1)); e = 0.012 * size; edge = np.clip((self.field(pos - nn * e) + e) / e, 0, 1) if self.rough else 0
        c = c * (1 + 0.5 * np.asarray(edge))[..., None] if self.rough else c
        for col, where, amount in self.stains or []: k = np.clip(where(pos, nn), 0, 1)[:, None] * amount; c = c * (1 - k) + col * k
        return np.concatenate([np.clip(c * shade[:, None], 0, 1), code[:, None] / 255.0], 1)

    def write(self, path):
        pos, nn, tri = self.mesh(); col = self.shade(pos, nn); glb(path, pos, nn, col, tri); return len(tri)

def glb(path, pos, nn, col, tri):
    """One material `bake`: the colours (sRGB bytes) in COLOR_0, its alpha 255 or what a corner is (a colour of `shell`, a shine)."""
    pos, nn = pos.astype("<f4"), nn.astype("<f4"); c = np.round(col * 255).astype("u1"); idx = tri.astype("<u4").reshape(-1); blob, views = b"", []
    for data, target in ((pos.tobytes(), 34962), (nn.tobytes(), 34962), (c.tobytes(), 34962), (idx.tobytes(), 34963)):
        views.append(dict(buffer=0, byteOffset=len(blob), byteLength=len(data), target=target)); blob += data + b"\0" * (-len(data) % 4)
    j = dict(asset=dict(version="2.0", generator="props3d"), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0)], materials=[dict(name="bake", pbrMetallicRoughness=dict(baseColorFactor=[1, 1, 1, 1]))],
             meshes=[dict(primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, COLOR_0=2), indices=3, material=0)])], buffers=[dict(byteLength=len(blob))], bufferViews=views,
             accessors=[dict(bufferView=0, componentType=5126, count=len(pos), type="VEC3", min=pos.min(0).tolist(), max=pos.max(0).tolist()), dict(bufferView=1, componentType=5126, count=len(nn), type="VEC3"),
                        dict(bufferView=2, componentType=5121, normalized=True, count=len(c), type="VEC4"), dict(bufferView=3, componentType=5125, count=len(idx), type="SCALAR")])
    t = json.dumps(j, separators=(",", ":")).encode(); t += b" " * (-len(t) % 4); os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f: f.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(t) + 8 + len(blob)) + struct.pack("<II", len(t), 0x4E4F534A) + t + struct.pack("<II", len(blob), 0x004E4942) + blob)
