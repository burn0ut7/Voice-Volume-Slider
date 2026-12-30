"""Closed, UV-mapped parts in design millimetres. Blender axes X viewer left, Y toward viewer, Z up."""

import json
import math
from mathutils import Vector, Matrix
from mathutils.geometry import tessellate_polygon

V = Vector
X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))


def basis(axis, hint=None):
    z = V(axis).normalized()
    if hint is None:
        hint = X if abs(z.x) < 0.85 else Y
    y = z.cross(V(hint)).normalized()
    x = y.cross(z).normalized()
    return x, y, z


def steps(values):
    d = [0.0]
    for x, y in zip(values, values[1:]):
        d.append(d[-1] + (V(y) - V(x)).length)
    return [x / d[-1] for x in d]


def curve(ctrl, resolution):
    if resolution == 1:
        return [V(p) for p in ctrl]
    a = [V(ctrl[0])] + [V(p) for p in ctrl] + [V(ctrl[-1])]
    points = []
    for i in range(1, len(a) - 2):
        p, q, r, s = a[i - 1 : i + 3]
        for j in range(resolution):
            t = j / resolution
            points.append(
                q
                + 0.5
                * t
                * ((r - p) + t * ((2 * p - 5 * q + 4 * r - s) + t * (-p + 3 * q - 3 * r + s)))
            )
    return points + [V(ctrl[-1])]


def rect(w, h, r, k):
    w, h = w * 0.5, h * 0.5
    if k == 0 or r <= 0:
        return [(w, h), (-w, h), (-w, -h), (w, -h)]
    r = min(r, w * 0.998, h * 0.998)
    out = []
    for i, (x, y) in enumerate(((w - r, h - r), (-w + r, h - r), (-w + r, -h + r), (w - r, -h + r))):
        for j in range(k + 1):
            a = (i + j / k) * pi / 2
            out.append((x + r * cos(a), y + r * sin(a)))
    return out


def finish_normals(me, planar):
    """Set split normals before export. Keep the broad panels flat and carry
    their tangent plane into bevels. Equal facets of a tube stay radial.
    """
    # set_sharp_from_angle resets the per-face flat flags. Read the smooth
    # fans first and then use authored cap flags when computing their normals.
    me.set_sharp_from_angle(angle=radians(51))
    me.update()
    count = len(me.loops)
    vid = np.empty(count, dtype=np.int32)
    xyz = np.empty((len(me.vertices), 3), dtype="f")
    normal = np.empty((len(me.polygons), 3), dtype="f")
    existing = np.empty((count, 3), dtype="f")
    me.loops.foreach_get("vertex_index", vid)
    me.vertices.foreach_get("co", xyz.ravel())
    me.polygons.foreach_get("normal", normal.ravel())
    me.corner_normals.foreach_get("vector", existing.ravel())
    table = np.array([(p.loop_start, p.loop_total, p.area) for p in me.polygons], dtype="d")
    sizes = table[:, 1].astype(np.int32)
    face = np.repeat(np.arange(len(sizes)), sizes)
    first = table[:, 0].astype(np.int32)[face]
    cur = np.arange(count) - first
    a = xyz[vid[first + (cur - 1) % sizes[face]]] - xyz[vid]
    b = xyz[vid[first + (cur + 1) % sizes[face]]] - xyz[vid]
    angles = np.arctan2(np.linalg.norm(np.cross(a, b), axis=1), (a * b).sum(axis=1))
    # A vertex may touch several distinct smoothing fans. Never average over a crease.
    key = np.column_stack((vid, np.rint(existing * 10000).astype(np.int32)))
    groups, index = np.unique(key, axis=0, return_inverse=True)
    index = index.ravel()
    area = table[face, 2]
    cap = np.asarray(planar, dtype=bool)[face]
    support = np.zeros(len(groups), dtype="d")
    np.maximum.at(support, index, area)
    ratio = area / support[index]
    # Suppress numerical drift between equally-sized facets on round parts.
    ratio[ratio > 0.95] = 1
    has_cap = np.zeros(len(groups), dtype=bool)
    np.logical_or.at(has_cap, index, cap)
    w = angles * np.where(has_cap[index], cap, ratio**2.6)
    combined = np.zeros((len(groups), 3), dtype="d")
    np.add.at(combined, index, w[:, None] * normal[face])
    lens = np.linalg.norm(combined, axis=1)
    assert np.all(lens > 1e-12)
    out = (combined / lens[:, None])[index]
    out[cap] = normal[face[cap]]
    assert np.isfinite(out).all()
    me.normals_split_custom_set(out.tolist())
    me.update()


class Parts:
    def __init__(self, lod):
        self.lod = lod
        self.vertices = []
        self.faces = []
        self.texture = []
        self.tags = []
        self.label = "Assembly"
        self.flat = []
        self.surface_names = []

    def l(self, *data):
        return data[min(self.lod, len(data) - 1)]

    def mark(self, name):
        self.label = name

    def vert(self, point):
        self.vertices.append(V(point))
        return len(self.vertices) - 1

    def face(self, ids, st, trim, flat=False):
        assert len(ids) in (3, 4) and len(ids) == len(st)
        self.faces.append(tuple(ids))
        self.texture.extend(uv(trim, *p) for p in st)
        self.tags.append(self.label)
        self.surface_names.append(trim)
        self.flat.append(flat)

    def skin(
        self,
        rings,
        trim,
        *,
        reverse=False,
        closed=False,
        along=None,
        around=None,
        flip=False,
        swap=False,
        fn=None,
        flat=False,
        open_at=None,
        end_indices=None,
    ):
        # An optional open column and matching row allow a curved extension
        # to share its boundary vertices and shading with a second panel.
        sections = [list(map(self.vert, r)) for r in (rings if end_indices is None else rings[:-1])]
        if end_indices is not None:
            assert all((self.vertices[i] - p).length < 0.0001 for i, p in zip(end_indices, rings[-1]))
            sections.append(end_indices)
        h, w = len(sections), len(sections[0])
        assert all(len(x) == w for x in sections)
        end = h if closed else h - 1
        if along is None:
            along = [i / end for i in range(end + 1)]
        if around is None:
            around = [j / w for j in range(w + 1)]
        for i in range(end):
            tile = trim if isinstance(trim, str) else trim[i]
            for j in range(w):
                if j == open_at:
                    continue
                loop = [(i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)]
                if reverse:
                    loop.reverse()
                ids = [sections[a % h][b % w] for a, b in loop]
                coords = []
                for idx, (a, b) in zip(ids, loop):
                    if fn:
                        u, v = fn(self.vertices[idx], a, b)
                    else:
                        u, v = around[b], along[a]
                    if flip:
                        u = 1 - u
                    if swap:
                        u, v = v, u
                    coords.append((u, v))
                self.face(ids, coords, tile, flat)
        return sections

    def cap(self, ids, trim, *, back=False, st=None, flat=True, center=None):
        # A fan gives a stable tangent frame on small non-planar profile ends.
        if st is None:
            st = [
                (0.5 + 0.48 * cos(2 * pi * i / len(ids)), 0.5 + 0.48 * sin(2 * pi * i / len(ids)))
                for i in range(len(ids))
            ]
        if center is None:
            center = sum((self.vertices[i] for i in ids), V()) / len(ids)
        if len(ids) == 4 and flat:
            self.face(ids[::-1] if back else ids, st[::-1] if back else st, trim, True)
            return
        ci = self.vert(center)
        for i in range(len(ids)):
            a, b = (i, i - 1) if back else (i - 1, i)
            self.face((ids[a], ids[b], ci), (st[a], st[b], (0.5, 0.5)), trim, flat)

    def turned(
        self,
        orig,
        axis,
        profile,
        trim="cast",
        sides=None,
        *,
        cap=None,
        start=None,
        hint=None,
        closed=False,
        rot=0,
        swap=False,
    ):
        """Lathe an axial/radial contour. A closed profile makes an actual socket bore."""
        sides = sides or self.l(16, 12, 8, 6, 5)
        x, y, z = basis(axis, hint)
        ang = [2 * pi * i / sides + rot for i in range(sides)]
        ray = [x * cos(t) + y * sin(t) for t in ang]
        rings = [[V(orig) + z * h + d * r for d in ray] for h, r in profile]
        along = steps(profile + ([profile[0]] if closed else []))
        ids = self.skin(rings, trim, closed=closed, along=along, swap=swap)
        if not closed:
            first = trim if isinstance(trim, str) else trim[0]
            last = trim if isinstance(trim, str) else trim[-1]
            self.cap(ids[0], start or first, back=True)
            self.cap(ids[-1], cap or last)
        return ids

    def rod(self, p, q, r, trim="cast", sides=None, bevel=0, **kw):
        d = V(q) - V(p)
        b = min(bevel, d.length * 0.45, r * 0.5)
        profile = (
            [(0, r - b), (b, r), (d.length - b, r), (d.length, r - b)]
            if b
            else [(0, r), (d.length, r)]
        )
        return self.turned(p, d, profile, trim, sides, **kw)

    def pipe(
        self, path, r, trim="cast", sides=None, *, k=1, swap=False, hint=None, ellipse=1, flip=False
    ):
        """Parallel transport prevents rolling seams on the mic and yokes."""
        path = curve(path, k)
        sides = sides or self.l(10, 7, 5, 4, 3)
        along = steps(path)
        rings = []
        for i, p in enumerate(path):
            d = path[min(len(path) - 1, i + 1)] - path[max(0, i - 1)]
            x, y, z = basis(d, hint)
            hint = x
            radius = r(along[i]) if callable(r) else r
            rings.append(
                [
                    p + radius * (x * cos(j * 2 * pi / sides) + ellipse * y * sin(j * 2 * pi / sides))
                    for j in range(sides)
                ]
            )
        ids = self.skin(rings, trim, along=along, swap=swap, flip=flip)
        self.cap(ids[0], trim, back=True)
        self.cap(ids[-1], trim)

    def pad(
        self,
        origin,
        normal,
        hint,
        w,
        h,
        depth,
        radius,
        trim="cast",
        *,
        edge=0.35,
        k=None,
        face=None,
        back=None,
        flip=False,
        warp=None,
        slope=0,
        face_rect=None,
    ):
        # Rectangular pad with true corner radii, rolled edge and optional conformal bend.
        if k is None:
            k = self.l(3, 2, 1, 0, 0)
        bx, by, bz = basis(normal, hint)
        e = min(edge, depth * 0.44, radius * 0.88) if k else 0.0
        sections = [(-depth / 2, 0.0), (depth / 2, 0.0)]
        if e:
            sections = [(-depth / 2, e), (-depth / 2 + e, 0.0), (depth / 2 - e, 0.0), (depth / 2, e)]
            if k >= 3 and e > 0.58:
                sections.insert(1, (-depth / 2 + 0.293 * e, 0.293 * e))
                sections.insert(-1, (depth / 2 - 0.293 * e, 0.293 * e))
        loops = []
        for z, shrink in sections:
            inset = shrink + slope * (z / depth + 0.5)
            contour = rect(w - 2 * inset, h - 2 * inset, radius - inset, k)
            loops.append(
                [
                    V(origin) + bx * u + by * v + bz * (z + (warp(u, v) if warp else 0))
                    for u, v in contour
                ]
            )
        st = [
            (
                0.5 + u / (w - 2 * e - 2 * slope) * (-1 if flip else 1),
                0.5 + v / (h - 2 * e - 2 * slope),
            )
            for u, v in contour
        ]
        perimeter = steps(loops[0] + [loops[0][0]])
        first = len(self.texture)
        ids = self.skin(loops, trim, around=perimeter, flat=k == 0)
        back_uv = None
        if trim in ("cast", "gasket", "plastic"):
            # The rolled back of a rectangular part needs a planar projection,
            # otherwise a radial cap distributes the paint grain in four wedges.
            back_uv = [
                (0.5 + (point - V(origin)).dot(bx) / w, 0.5 + (point - V(origin)).dot(by) / h)
                for point in loops[0]
            ]
            # Keep grain close to isotropic on a long return. Give each wall a
            # full run through the paint swatch rather than wrapping all four.
            section = steps([row[0] for row in loops])
            span = len(ids[0])
            count = span // 4
            run = sum((q - p).length for p, q in zip(loops[0], loops[0][1:] + loops[0][:1]))
            tw, th = swatches[trim][2:4]
            for j in range(span):
                before = (j // count) * count
                scale = perimeter[before + count] - perimeter[before]
                du = min(1.0, scale * run * (th - 2 * MARGIN) / ((tw - 2 * MARGIN) * depth))
                dv = min(1.0, depth * (tw - 2 * MARGIN) / ((th - 2 * MARGIN) * scale * run))
                for a in range(len(loops) - 1):
                    start = first + 4 * (a * span + j)
                    for b, (row, col) in enumerate(((a, j), (a, j + 1), (a + 1, j + 1), (a + 1, j))):
                        u = (perimeter[col] - perimeter[before]) / scale
                        v = section[row]
                        self.texture[start + b] = uv(trim, 0.5 + (u - 0.5) * du, 0.5 + (v - 0.5) * dv)
        # Curved cap fans need a point on the arc at u=v=0.
        base = V(origin) + bz * (warp(0, 0) if warp else 0.0)
        self.cap(ids[0], back or trim, back=True, st=back_uv, center=base - bz * depth * 0.5)
        start = len(self.texture)
        self.cap(ids[-1], face or trim, st=st, flat=not warp, center=base + bz * depth * 0.5)
        if face_rect:
            # Sample a strip of webbing at the same texel density as its carrier.
            u0, v0, u1, v1 = face_rect
            x0, y0 = uv(face or trim, 0, 0)
            x1, y1 = uv(face or trim, 1, 1)
            self.texture[start:] = [
                uv(
                    face or trim,
                    u0 + (u1 - u0) * (u - x0) / (x1 - x0),
                    v0 + (v1 - v0) * (v - y0) / (y1 - y0),
                )
                for u, v in self.texture[start:]
            ]

    def panel(self, origin, normal, hint, poly, depth, trim):
        """Extrude a shaped plate. Points are counter-clockwise in the local plane."""
        bx, by, bz = basis(normal, hint)
        area = sum(x * y2 - x2 * y for (x, y), (x2, y2) in zip(poly, poly[1:] + poly[:1]))
        if area < 0:
            poly = poly[::-1]
        loops = [
            [V(origin) + bx * u + by * v + bz * q for u, v in poly] for q in [-depth / 2, depth / 2]
        ]
        ids = self.skin(loops, trim, around=steps(loops[0] + [loops[0][0]]), flat=True)
        lo, hi = np.min(poly, axis=0), np.max(poly, axis=0)
        st = [tuple((p - lo) / (hi - lo)) for p in poly]
        tris = tessellate_polygon([[V((a, b, 0)) for a, b in poly]])
        for side in (0, 1):
            for tri in tris:
                k = list(tri) if side else list(tri[::-1])
                self.face([ids[side][j] for j in k], [st[j] for j in k], trim, flat=True)

    def materialize(self, collection, name, material):
        me = bpy.data.meshes.new(name)
        me.from_pydata([p * 0.001 for p in self.vertices], [], self.faces)
        me.update()
        assert not me.validate(verbose=True), name
        layer = me.uv_layers.new(name="Surface")
        layer.data.foreach_set("uv", np.asarray(self.texture, dtype="f").ravel())
        finish_normals(me, self.flat)
        if hasattr(self, "archived_normals"):
            src = self.archived_normals
            normals = np.empty((len(me.loops), 3), dtype="f")
            me.corner_normals.foreach_get("vector", normals.ravel())
            normals[: len(src)] = src
            me.normals_split_custom_set(normals.tolist())
            me.update()
        ob = bpy.data.objects.new(name, me)
        collection.objects.link(ob)
        me.materials.append(material)
        for prop, values in [("Part", self.tags), ("Finish", self.surface_names)]:
            keys = list(dict.fromkeys(values))
            a = me.attributes.new(prop, "INT", "FACE")
            a.data.foreach_set("value", np.array([keys.index(q) for q in values], dtype=np.int32))
            ob[prop + " names"] = " | ".join(keys)
        return ob
