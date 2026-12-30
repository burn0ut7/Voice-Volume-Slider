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
        # These two separate fixtures bolt to the parent shelf. Both must
        # be individually connected and no loose third islands are allowed.
        anchors = [
            {part for part, _ in group} & {"Holder bridge", "Speaker body"} for group in sets.values()
        ]
        two_mounts = (
            ob.name.startswith("Speaker_LS671_LOD")
            and len(anchors) == 2
            and {"Speaker body"} in anchors
            and {"Holder bridge"} in anchors
        )
        if len(sets) > 1 and not two_mounts:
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
    return not (bad_names or tiny or tex or inside or (touch and len(sets) != 1 and not two_mounts))


def filter_mesh(ob, selected):
    me = ob.data
    names = ob["Part names"].split(" | ")
    ids = me.attributes["Part"].data
    faces = [
        list(t.vertices) for t in me.loop_triangles if selected(names[ids[t.polygon_index].value])
    ]
    return [v.co * 1000 for v in me.vertices], faces


def sweep(name, joint, info, angles, avoid):
    """Check every moving part against its guard, stops and neighbouring fittings."""
    pivot, axis = info[joint]
    for lod in range(5):
        ob = bpy.data.objects[name + "_LOD" + str(lod)]
        pts, faces = filter_mesh(ob, lambda s: s == joint)
        fixed, base = filter_mesh(ob, avoid)
        if not base:
            continue
        root = V(pivot)
        mb = BVHTree.FromPolygons(fixed, base, all_triangles=True)
        moving = sorted(set(i for face in faces for i in face))
        index = {old: new for new, old in enumerate(moving)}
        rotfaces = [[index[i] for i in f] for f in faces]
        for a in angles:
            mat = Matrix.Rotation(radians(a), 3, axis)
            verts = [mat @ (pts[i] - root) + root for i in moving]
            hits = BVHTree.FromPolygons(verts, rotfaces, all_triangles=True).overlap(mb)
            if hits:
                labels = ob["Part names"].split(" | ")
                parts = ob.data.attributes["Part"].data
                lookup = [
                    labels[parts[t.polygon_index].value]
                    for t in ob.data.loop_triangles
                    if avoid(labels[parts[t.polygon_index].value])
                ]
                raise AssertionError((name, joint, lod, a, Counter(lookup[n] for j, n in hits)))
    print("Travel", name, joint, "clear at", len(angles), "angles x 5 LODs")


def validate_legacy():
    sweep(
        VIC1,
        "i_monitor",
        C1,
        range(-60, 61, 2),
        lambda tag: tag not in ("Bearing", "i_monitor", "Monitor face", "Cast alloy enclosure"),
    )
    sweep(
        VIC1,
        "i_volume",
        C1,
        range(-135, 136, 9),
        lambda tag: tag in ["J802", "J803", "Audio designation", "i_monitor", "Notched front guard"],
    )


def validate_modern():
    for key, (lo, hi) in TRAVEL.items():
        sweep(
            VIC3,
            key,
            C3,
            range(-hi, -lo + 1, 3),
            lambda tag: tag not in ("Bearing", key, "Information panel", "Cast cabin"),
        )
    sweep(
        VIC3,
        "i_address",
        C3,
        range(0, -316, -45),
        lambda tag: tag not in ("i_address", "Switch bezel", "Cast cabin"),
    )
    sweep(VIC3, "i_cover", C3, range(0, 361, 12), lambda tag: tag not in ("i_cover", "Switch bezel"))


def coupling_clearance():
    for lod in range(5):
        jack = bpy.data.objects[VIC3 + "_LOD" + str(lod)]
        plug = bpy.data.objects[SIX + "_LOD" + str(lod)]
        a, af = filter_mesh(jack, lambda tag: True)
        b, bf = filter_mesh(plug, lambda tag: True)
        seat = V(C3["i_headset"][0])
        b = [seat + V((q.x, q.z, -q.y)) for q in b]
        tree = BVHTree.FromPolygons(a, af, all_triangles=True)
        other = BVHTree.FromPolygons(b, bf, all_triangles=True)
        hits = tree.overlap(other)
        assert not hits, (lod, len(hits))
        print("Seated J2, clear at LOD", lod)


def validate_dual():
    # From the TP-120 section in the adjoining package. Check every visible
    # corner of the insertion bore even at the six-sided final distance.
    for level in range(5):
        ob = bpy.data.objects[DUAL + "_LOD" + str(level)]
        pts, base = filter_mesh(ob, lambda t: t not in MOVING[DUAL])
        fixed = BVHTree.FromPolygons(pts, base, all_triangles=True)
        shoulder = V(TWIN["i_headset"][0]) + Z * 0.005  # allow coplanar seat contact
        for level2 in range(5):
            tp = bpy.data.objects.get("Plug_TP120_LOD" + str(level2))
            if tp and tp.type == "MESH":
                pp = [v.co * 1000 + shoulder for v in tp.data.vertices]
                faces = [list(t.vertices) for t in tp.data.loop_triangles]
            else:
                n = (20, 12, 8, 6, 5)[level2]
                pp = [
                    shoulder + V((3.57 * cos(i * 2 * pi / n), 3.57 * sin(i * 2 * pi / n), z))
                    for z in (-19.84, 0.01)
                    for i in range(n)
                ]
                faces = [
                    t
                    for i in range(n)
                    for t in [(i, (i + 1) % n, i + n), ((i + 1) % n, (i + 1) % n + n, i + n)]
                ]
            hits = BVHTree.FromPolygons(pp, faces, all_triangles=True).overlap(fixed)
            assert not hits, (level, level2, len(hits))
        for k in MOVING[DUAL]:
            p, faces = filter_mesh(ob, lambda t: t == k)
            q, base = filter_mesh(ob, lambda t: t not in (k, "Key bezels", "Injection moulding"))
            check = BVHTree.FromPolygons(q, base, all_triangles=True)
            moving = sorted({i for tri in faces for i in tri})
            ix = {j: i for i, j in enumerate(moving)}
            trans = [[ix[j] for j in tri] for tri in faces]
            assert abs(min(p[j].x for j in moving) + 20.6) < 1e-4
            for travel in [0, 0.5, 1.0, 1.5, 2.0]:
                plunger = BVHTree.FromPolygons(
                    [p[i] + X * travel for i in moving], trans, all_triangles=True
                )
                assert not plunger.overlap(check), (k, travel, level)
                # Only the concealed retainer is inside the fixed barrel.
                for i, j in plunger.overlap(fixed):
                    assert min(-p[t].x - travel for t in faces[i]) <= 13.0, (k, travel, level)
    print("Dual checked 25 plug pairings, 2 switches at 5 positions x 5 levels")


def outlet_fit():
    """The jacket must enter the shroud to full seating depth without clipping it."""
    p = V(JACK["i_audio"][0])
    n = 60
    pts = [
        p + Y * h + (-X * cos(i * 2 * pi / n) + Z * sin(i * 2 * pi / n)) * 11.72
        for h in (-5.8, 7.2)
        for i in range(n)
    ]
    faces = [
        t for i in range(n) for t in [(i, (i + 1) % n, i + n), ((i + 1) % n, (i + 1) % n + n, i + n)]
    ]
    gauge = BVHTree.FromPolygons(pts, faces, all_triangles=True)
    for lod in range(5):
        ob = bpy.data.objects[OUTLET + "_LOD" + str(lod)]
        points, mesh = filter_mesh(ob, lambda tag: tag != "J1")
        housing = BVHTree.FromPolygons(points, mesh, all_triangles=True)
        assert not gauge.overlap(housing), lod
        assert max(v.y for v in points) <= 19.0 and min(v.y for v in points) > -1e-5
    print("U-229 envelope and mounting plane clear at all five levels")


def mounted_fit():
    """Verify the two mating devices against all fasteners and the wall.
    The last FFCS LOD fills the slots inside the washers. That hidden overlap
    is deliberately allowed for that simplified model only.
    """
    for i in range(5):
        tray = bpy.data.objects[TRAY + "_LOD" + str(i)]
        a, af = filter_mesh(tray, lambda t: True)
        lower = np.min(a, axis=0)
        upper = np.max(a, axis=0)
        assert np.allclose(lower, (-76.0, -75.504, -48.0), atol=0.0001)
        assert abs(upper[0] - 132.0) < 0.0001 and abs(upper[2] - 48.0) < 0.0001
        assert min(p.y - 0.698 * p.z + 42 for p in a) > -0.0001
        bvh = BVHTree.FromPolygons(a, af, all_triangles=True)
        for key in (VIC3, OUTLET):
            for j in range(5):
                ob = bpy.data.objects[key + "_LOD" + str(j)]
                pts, f = filter_mesh(ob, lambda t: t != "Mounting lugs" or j != 4)
                # The mounting face and washer touch opposite sides of the casting.
                # Separate those planes by 0.01 mm in the collision query only.
                q = [
                    p + V((104.0 if key == OUTLET else 0.0, 0.01 if p.y < 4.0 else -0.01, 0.0))
                    for p in pts
                ]
                fitted = BVHTree.FromPolygons(q, f, all_triangles=True)
                hits = bvh.overlap(fitted)
                assert not hits, (i, key, j, len(hits))
    print("Rear slope and station, outlet checks, all five levels")


def legacy_fit():
    for i in range(5):
        tray = bpy.data.objects[TRAY + "_LOD" + str(i)]
        a, af = filter_mesh(tray, lambda n: True)
        bvh = BVHTree.FromPolygons(a, af, all_triangles=True)
        for j in range(5):
            ob = bpy.data.objects[VIC1 + "_LOD" + str(j)]
            pts, f = filter_mesh(ob, lambda t: t != "Mounting lugs" or j != 4)
            q = [p + V((0.0, 1.66, 4.14)) for p in pts]
            hits = bvh.overlap(BVHTree.FromPolygons(q, f, all_triangles=True))
            assert not hits, (i, j, len(hits))
    print("C-2298 fork offsets passed 25 fit checks")
