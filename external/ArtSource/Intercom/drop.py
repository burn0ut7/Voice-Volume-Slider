"""LAV commander drop tray, one static mesh. Station face z=0 in game.
The vehicle and stock panel are measurement datums, never exported geometry.
"""

DROP = "Bracket_Drop"


def _drop_basis():
    # Work in vehicle +Y up until the final conversion to Blender.
    n = V((-0.652, 0.608, -0.45)).normalized()
    tx = Y.cross(n).normalized()
    ty = n.cross(tx)
    d = V((447.59, 2040.44, -626.94))

    def local(v):
        return V((v.dot(tx), v.dot(n), v.dot(ty)))

    old = local(V((520.0, 2152.0, -537.0)) - d)
    sx = local(Z)
    sz = local(V((-0.918, -0.395, 0)).normalized())
    sy = sx.cross(sz)
    return old, sx, sy, sz


def _drop_sheet(m, p, normal, right, outline, gauge, count, trim="cast"):
    # Cut the steel outline and break both free edges. Insets use edge bisectors.
    a, b, c = basis(normal, right)
    xy = [V((u, v, 0.0)) for u, v in outline]
    if sum(p1.cross(p2).z for p1, p2 in zip(xy, xy[1:] + xy[:1])) < 0:
        xy.reverse()
    dirs = [(q - r).normalized() for r, q in zip(xy, xy[1:] + xy[:1])]
    inner = []
    for j, u in enumerate(dirs):
        inward = Z.cross(u)
        bisector = Z.cross(u + dirs[j - 1])
        inner.append(bisector / bisector.dot(inward))
    bevel = min(0.36, gauge * 0.34)
    profile = [(-gauge / 2, 0.0), (gauge / 2, 0.0)]
    if count:
        profile = []
        for side in (-1, 1):
            for i in range(count + 1):
                t = (1 - i / count if side < 0 else i / count) * pi * 0.5
                profile.append((side * (gauge / 2 - bevel + bevel * sin(t)), bevel * (1.0 - cos(t))))
    rings = []
    for h, inset in profile:
        ring = [q + w * inset for q, w in zip(xy, inner)]
        rings.append([p + a * u.x + b * u.y + c * h for u in ring])
    ids = m.skin(rings, trim, around=steps(rings[0] + [rings[0][0]]), flat=not count)
    plane = [(x.x, x.y) for x in ring]
    lo, hi = np.min(plane, axis=0), np.max(plane, axis=0)
    st = [tuple((q - lo) / (hi - lo)) for q in plane]
    for tri in tessellate_polygon([ring]):
        for side, idx in [(0, list(tri[::-1])), (-1, list(tri))]:
            m.face([ids[side][i] for i in idx], [st[i] for i in idx], trim, True)


def _drop_web(m):
    # 32 mm strap, 2 mm stock. A small weld allowance penetrates the hidden faces.
    axis = V((0.8291, 0, 0.5591)).normalized()
    up = axis.cross(Y)
    base = V((18.8617, -14.6348, 121.7256))
    _, _, _, sz = _drop_basis()
    points = [
        base - 0.085 * sz,
        V((22.0738, -29.5677, 116.9619)) - 0.085 * sz,
        V((77.3393, -2.915, 35.0)),
        V((86.2844, -2.915, 21.734)),
    ]

    # Work in the plane normal to the width. Radius concentric on each side.
    def proj(p):
        return V((p.dot(up), -p.y, 0.0))

    pts = [proj(p - base) for p in points]
    d = [(b - a).normalized() for a, b in zip(pts, pts[1:])]
    k = m.l(7, 4, 2, 1, 0)

    def edge(r):
        side = [pts[0] + r * Z.cross(d[0])]
        for j in (1, 2):
            a, b = d[j - 1], d[j]
            turn = atan2(a.cross(b).z, a.dot(b))
            if not k:
                side.append(pts[j] + Z.cross(a + b) * (r / (1.0 + a.dot(b))))
                continue
            rad = 3.88
            sign = 1 if turn > 0 else -1
            q = pts[j] - a * (rad * math.tan(abs(turn) * 0.5))
            ctr = q + Z.cross(a) * (rad * sign)
            for i in range(k + 1):
                side.append(
                    ctr + Matrix.Rotation(turn * i / k, 3, "Z") @ Z.cross(a) * (r - rad * sign)
                )
        side.append(pts[-1] + r * Z.cross(d[-1]))
        return side

    strip = [(q.x, q.y) for q in edge(1.0) + edge(-1.0)[::-1]]
    m.mark("Folded drop support")
    m.panel(base, axis, up, strip, 32.0, "cast")


def drop(m):
    # Same bolt centres, mounting plane, outlet and panel limits as Bracket_Slope.
    # A 12 x 30 mm relief at the viewer-right upper corner clears the ring.
    m.mark("Station tray")
    front = [(-132, -48), (76, -48), (76, 18), (64, 48), (-132, 48)]
    if m.lod < 3:
        front = [
            (-132, -44),
            (-128, -48),
            (72, -48),
            (76, -44),
            (76, 18),
            (64, 48),
            (-128, 48),
            (-132, 44),
        ]
    _drop_sheet(m, -Y, Y, -X, front, 2.0, m.l(3, 2, 1, 0, 0))
    fork_bolts(m)
    _drop_web(m)
    # A rounded blank with a lower tongue over the cast-in volume control.
    # Bracket feet bear only on the front of this cover and behind the tray.
    o, sx, sy, sz = _drop_basis()
    m.mark("Selector cover")
    cap = [
        (-59, 49),
        (-59, -49),
        (-16, -49.51),
        (-16, -68),
        (16, -68),
        (16, -49.51),
        (59, -49),
        (59, 49),
    ]
    if m.lod < 2:
        cap = [
            (-59, 47),
            (-59, -47),
            (-57, -49),
            (-18, -49.51),
            (-16, -51),
            (-16, -65),
            (-13, -68),
            (13, -68),
            (16, -65),
            (16, -51),
            (18, -49.51),
            (57, -49),
            (59, -47),
            (59, 47),
            (57, 49),
            (-57, 49),
        ]
    _drop_sheet(m, o + sz * 19.0, sz, -sx, cap, 2.0, m.l(3, 2, 1, 0, 0))
    # Relief over both side cable paths, open underside behind the tongue.
    m.mark("Edge returns")
    k = m.l(3, 1, 0, 0, 0)
    m.pad(o + sy * 47.94 + sz * 8.11, sy, -sx, 114.24, 20.22, 2.0, 0.67, "cast", k=k, edge=0.24)
    for sign in (-1.0, 1.0):
        m.pad(
            o - sy * 47.94 + sx * 36.77 * sign + sz * 8.11,
            -sy,
            sx,
            40.76,
            20.22,
            2.0,
            0.67,
            "cast",
            k=k,
            edge=0.24,
        )
        edge = [
            (-47.0, 18.19),
            (-47.0, -2.0),
            (-12.0, -2.0),
            (-12.0, 7.0),
            (24.0, 7.0),
            (24.0, -2.0),
            (47.0, -2.0),
            (47.0, 18.19),
        ]
        if m.lod < 2:
            edge = [
                (-47.0, 18.18),
                (-47.0, -2.0),
                (-13.0, -2.0),
                (-12.0, -1.0),
                (-12.0, 6.0),
                (-11.0, 7.0),
                (23.0, 7.0),
                (24.0, 6.0),
                (24.0, -1.0),
                (25.0, -2.0),
                (47.0, -2.0),
                (47.0, 18.18),
            ]
        _drop_sheet(m, o + sx * 57.94 * sign, -sx, sy, edge, 2.0, m.l(2, 1, 0, 0, 0))
    if m.lod < 4:
        m.mark("Hidden rim spacers")
        for x in (-46.0, 46.0):
            for z in (-40.0, 40.0):
                m.pad(
                    o + sx * x + sy * z + sz * 8.48,
                    sz,
                    -sx,
                    7.0,
                    8.0,
                    19.42,
                    0.59,
                    "cast",
                    k=m.l(2, 1, 0),
                    edge=0.2,
                )
    if m.lod < 3:
        m.mark("Spot welds")
        for u in (-46.0, 46.0):
            for v in (38.0, -38.0):
                p = o + sx * u + sy * v + sz * 20.0
                m.turned(
                    p,
                    sz,
                    [(-0.23, 3.86), (0.31, 3.7), (0.43, 3.34)]
                    if m.lod == 0
                    else [(-0.23, 3.65), (0.43, 3.51)],
                    "cast",
                    m.l(16, 10, 6),
                )


def validate_drop():
    for lod in range(5):
        ob = bpy.data.objects[DROP + "_LOD" + str(lod)]
        p, f = filter_mesh(ob, lambda tag: True)
        wall = BVHTree.FromPolygons(p, f, all_triangles=True)
        tray, faces = filter_mesh(ob, lambda t: t == "Station tray")
        test = [tray[i] for i in {v for face in faces for v in face}]
        assert np.allclose(np.min(test, axis=0), [-76.0, -2.0, -48.0], atol=0.001)
        assert np.allclose(np.max(test, axis=0), [132.0, 0.0, 48.0], atol=0.001)
        for key in (VIC1, OUTLET):
            for j in range(5):
                guest = bpy.data.objects[key + "_LOD" + str(j)]
                pts, fs = filter_mesh(guest, lambda t: t != "Mounting lugs" or j != 4)
                q = [
                    v + (V((0.0, 1.66, 4.14)) if key == VIC1 else V((104.0, 0.01, 0.0))) for v in pts
                ]
                hits = wall.overlap(BVHTree.FromPolygons(q, fs, all_triangles=True))
                assert not hits, (lod, key, j, len(hits))
    print("Drop tray and installed devices passed 50 assembly checks")
