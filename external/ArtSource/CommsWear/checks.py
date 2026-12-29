"""Static checks on actual Blender geometry, in mm. Run from Blender MCP."""

from mathutils.bvhtree import BVHTree
from collections import Counter, defaultdict
import bmesh


def audit(ob, touch=False):
    mesh = ob.data
    p = [v.co * 1000 for v in mesh.vertices]
    f = [list(face.vertices) for face in mesh.polygons]
    names = ob["Part names"].split(" | ")
    tag = [names[i.value] for i in mesh.attributes["Part"].data]
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bad = [e for e in bm.edges if not e.is_manifold or not e.is_contiguous]
    bad_names = Counter(tag[f.index] for e in bad for f in e.link_faces)
    bm.free()
    uvmap = mesh.uv_layers.active.data
    tiny = Counter()
    tex = Counter()
    min_area = 1e10
    for tri in mesh.loop_triangles:
        a, b, c = (p[t] for t in tri.vertices)
        area = (b - a).cross(c - a).length * 0.5
        min_area = min(min_area, area)
        if area < 0.0001:
            tiny[tag[tri.polygon_index]] += 1
        a, b, c = (uvmap[t].uv for t in tri.loops)
        if abs((b - a).cross(c - a)) < 0.0000000001:
            tex[tag[tri.polygon_index]] += 1
    key = list(range(len(p)))

    def parent(i):
        while key[i] != i:
            key[i] = key[key[i]]
            i = key[i]
        return i

    def merge(a, b):
        key[parent(a)] = parent(b)

    for a, b in [e.vertices[:] for e in mesh.edges]:
        merge(a, b)
    chunks = defaultdict(list)
    for i, t in enumerate(f):
        chunks[parent(t[0])].append(i)
    inside = Counter()
    items = []
    for idx, faces in chunks.items():
        # Offset to the actual part's origin for small signed-volume checks.
        vol = 0
        origin = p[idx]
        for i in faces:
            a, *verts = [p[q] - origin for q in f[i]]
            for b, c in zip(verts, verts[1:]):
                vol += a.dot(b.cross(c)) / 6
        if vol <= 0:
            inside[tag[faces[0]]] += 1
        if touch:
            vert = sorted(set(j for i in faces for j in f[i]))
            inv = {j: k for k, j in enumerate(vert)}
            pts = [p[i] for i in vert]
            faces_ = [[inv[x] for x in f[i]] for i in faces]
            bvh = BVHTree.FromPolygons(pts, faces_, epsilon=0.01)
            items.append((idx, tag[faces[0]], bvh, np.min(pts, axis=0), np.max(pts, axis=0), pts))
    if touch:
        for ix, (idx, n, bvh, lo, hi, pts) in enumerate(items):
            for j, other, bvh2, lo2, hi2, pts2 in items[:ix]:
                if parent(idx) == parent(j):
                    continue
                if np.any(lo > hi2 + 0.015) or np.any(hi < lo2 - 0.015):
                    continue
                if bvh.overlap(bvh2):
                    merge(idx, j)
        sets = defaultdict(list)
        for idx, n, _, lo, hi, _ in items:
            sets[parent(idx)].append((n, tuple(float(round(x, 2)) for x in (lo + hi) * 0.5)))
        if len(sets) > 1:
            print(
                "Parts outside main mesh:",
                [r[:2] for r in sorted(sets.values(), key=len, reverse=True)[1:]][:16],
            )
    print(
        ob.name,
        len(mesh.loop_triangles),
        len(chunks),
        round(min_area, 6),
        dict(bad_names),
        dict(tiny),
        dict(tex),
        dict(inside),
    )
    return not (bad_names or tiny or tex or inside or (touch and len(sets) != 1))


def collisions(o):
    me = o.data
    pts = [v.co * 1000 for v in me.vertices]
    t = [list(p.vertices) for p in me.loop_triangles]
    tree = BVHTree.FromPolygons(pts, t, all_triangles=True)
    # Only check within a single connected solid. Fasteners, trims and mechanical
    # joints are intended to overlap the part that captures them.
    parent = list(range(len(pts)))

    def connected(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for v0, v1 in [e.vertices[:] for e in me.edges]:
        parent[connected(v1)] = connected(v0)
    conflicts = []
    for i, j in tree.overlap(tree):
        if i >= j or set(t[i]).intersection(t[j]) or connected(t[i][0]) != connected(t[j][0]):
            continue
        conflicts.append((i, j))
    key = o["Part names"].split(" | ")
    if conflicts:
        print(
            o.name,
            Counter(
                key[me.attributes["Part"].data[me.loop_triangles[i].polygon_index].value]
                for i, j in conflicts
            ),
        )
    return conflicts


def clear_case(name):
    for lod in range(5):
        obj = bpy.data.objects[name + "_LOD" + str(lod)]
        mesh = obj.data
        pv = [v.co * 1000 for v in mesh.vertices]
        b = BVHTree.FromPolygons(pv, [tuple(t.vertices) for t in mesh.loop_triangles], all_triangles=True)
        for w, d in ((72.0, 43.0), (70.0, 41.0), (67.0, 39.0)):
            box = [
                V((x * w * 0.5, y * d * 0.5, h))
                for h in (4.2, 207.0)
                for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))
            ]
            faces = [(0, 3, 2, 1), (4, 5, 6, 7)] + [
                (i, (i + 1) % 4, 4 + (i + 1) % 4, 4 + i) for i in range(4)
            ]
            hit = b.overlap(BVHTree.FromPolygons(box, faces))
            inside = [v for v in pv if abs(v.x) < w / 2 and abs(v.y) < d / 2 and v.z > 4.2]
            if hit or inside:
                print(
                    lod,
                    "case obstructed",
                    w,
                    d,
                    len(hit),
                    len(inside),
                    [(round(p.x, 2), round(p.y, 2), round(p.z, 2)) for p in inside[:3]],
                )
            assert not (hit or inside)
    print("Case fit passed at all five levels")


def plug_fits():
    # Test every combination of distances. The much smaller plug can already
    # be at a different LOD when the switch is still showing its well detail.
    def geometry(name, L, offset):
        o = bpy.data.objects[name + "_LOD" + str(L)]
        me = o.data
        pts = [v.co * 1000 + V(offset) for v in me.vertices]
        tree = BVHTree.FromPolygons(pts, [list(t.vertices) for t in me.loop_triangles], all_triangles=True)
        parts = o["Part names"].split(" | ")
        names = [parts[me.attributes["Part"].data[t.polygon_index].value] for t in me.loop_triangles]
        return tree, names

    errors = []
    male = [geometry(PLUG, k, (BARREL, 0, 29.965)) for k in range(5)]
    for lod in range(5):
        body, parts = geometry(KEY, lod, (0, 0, 0))
        for k, (plug, labels) in enumerate(male):
            hit = body.overlap(plug)
            if hit:
                errors.append((lod, k, dict(Counter(parts[i] for i, j in hit))))
    if errors:
        print("Mating issues", len(errors), errors[::2])
    else:
        print("PTT clearance passed all 25 LOD combinations")
    return not errors


def outlet_clearance(name, socket, lod, radius=2.4):
    """Probe the first 32 mm along the cable axis for obstructions."""
    ob = bpy.data.objects[name + "_LOD" + str(lod)]
    me = ob.data
    pts = [v.co * 1000 for v in me.vertices]
    b = BVHTree.FromPolygons(pts, [list(t.vertices) for t in me.loop_triangles], all_triangles=True)
    p, d = socket
    x, y, z = basis(d)
    hits = []
    parts = ob["Part names"].split(" | ")
    for angle in np.linspace(0.0, 2 * pi, 24, endpoint=False):
        q = V(p) + (x * cos(angle) + y * sin(angle)) * radius + z * 0.2
        pos, _, i, t = b.ray_cast(q, z, 32.0)
        if pos is not None:
            hits.append(
                (parts[me.attributes["Part"].data[me.loop_triangles[i].polygon_index].value], round(t, 2))
            )
    if hits:
        print(name, lod, "axis hits", len(hits), hits[:4])
    return not hits


def validate_set():
    """Check the assembled meshes and all distance combinations at the junctions."""
    for name, sockets in (
        (FIELD, FIELD_ATTACH),
        (CREW, CREW_ATTACH),
        (KEY, KEY_ATTACH),
        (PLUG, PLUG_ATTACH),
        (BOOT, BOOT_ATTACH),
        (POCKET, None),
        (RECEIVER, RECEIVER_ATTACH),
        (SELECTOR, SELECTOR_ATTACH),
    ):
        counts = []
        for i in range(5):
            ob = bpy.data.objects[name + "_LOD" + str(i)]
            counts.append(len(ob.data.loop_triangles))
            assert not collisions(ob), ob.name
            if sockets:
                exits = {"i_radio" if name in (KEY, SELECTOR) else "i_cable"}
                if name == SELECTOR:
                    exits.add("i_headset")
                for port in exits:
                    radius = (
                        3.88
                        if port == "i_radio" and name == SELECTOR
                        else 3.23
                        if name in (RECEIVER, SELECTOR)
                        else 2.4
                    )
                    assert outlet_clearance(name, sockets[port], i, radius), ob.name
                for bone in ("i_key", "i_band"):
                    if bone in sockets:
                        assert ob.vertex_groups.get(bone), ob.name
                        assert any(
                            v.groups[0].group == ob.vertex_groups[bone].index for v in ob.data.vertices
                        )
            assert len(ob.data.materials) == 1
            assert all(0.0 < a < 1.0 for t in ob.data.uv_layers.active.data for a in t.uv)
        assert len(counts) == 5 and all(a > b for a, b in zip(counts, counts[1:])), (name, counts)
        print("Passed", name, counts)
    clear_case(POCKET)
    assert plug_fits()
