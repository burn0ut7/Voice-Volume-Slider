"""C-2298/VRC. Distances in mm. The gasketed rear cover sits at Y=0."""

AUDIO1 = 36.5
C1 = {
    "i_monitor": ((26.3, 65.14, -20.5), Y),
    "i_volume": ((0, 55.3, -49.2), -Z),
    "i_headset": ((-AUDIO1, 32.2, -64.45), -Z),
    "i_intercom": ((AUDIO1, 32.2, -64.45), -Z),
    "i_bus_l": ((67.1, 36.7, 2.4), X),
    "i_bus_r": ((-67.1, 36.7, 2.4), -X),
}
MONITOR1 = (-15.0, 15.0, 45.0, 75.0, 105.0)
C1_VOLUME = 0.0


def c1_guard(m):
    """Raised guard with full-depth side arcs and two lower finger clearances."""
    m.mark("Notched front guard")
    k = m.l(8, 6, 2, 1, 1)
    e = m.l(0.42, 0.36, 0.0, 0.0, 0.0)

    # The horizontal ledges drop at the two service cutouts. The corner run
    # shares its vertices with the flats, so the lip stays closed in every LOD.
    def outline(shrink, back, roll):
        w, h = 60.05 - shrink, 49.2 - shrink
        r = 7.15 - shrink
        loop = []

        def v(x, z, depth=82.55):
            loop.append(V((-x, 63.1 if back else depth - roll, z)))

        for i in range(4):
            if i in (0, 2):
                sign = 1 if i == 0 else -1
                half = 21.45 if i == 0 else 28.05
                for j, d in [
                    (half + 1.8, 82.55),
                    (half + 0.7, 81.92),
                    (half, 76.0),
                    (half - 1.0, 75.5),
                ]:
                    v(sign * j, sign * h, d)
                for j, d in [
                    (half - 1.0, 75.5),
                    (half, 76.0),
                    (half + 0.7, 81.92),
                    (half + 1.8, 82.55),
                ]:
                    v(-sign * j, sign * h, d)
            joint = (i + 1) % 4
            dx, dz = [(1, 1), (-1, 1), (-1, -1), (1, -1)][joint]
            for j in range(k + 1):
                a = pi * 0.5 * (joint + j / k)
                v(dx * (w - r) + r * cos(a), dz * (h - r) + r * sin(a))
        return loop

    profile = [(0.0, True, 0.0), (0.0, False, e)]
    if e:
        profile.extend([(e, False, 0.0), (2.24 - e, False, 0.0)])
    profile += [(2.24, False, e), (2.24, True, 0.0)]
    rings = [outline(*row) for row in profile]
    if m.lod > 1:
        m.skin(rings, "cast", closed=True, around=steps(rings[0] + [rings[0][0]]))
        return

    # Four radial drain holes. The outer and inner wall patches share their
    # boundary with the guard and are connected by the open cylindrical bore.
    def at_depth(shrink, y):
        return [V((p.x, y, p.z)) for p in outline(shrink, True, 0)]

    rings[1:1] = [at_depth(0, 65.72), at_depth(0, 71.92)]
    rings[-1:-1] = [at_depth(2.24, 71.92), at_depth(2.24, 65.72)]
    w = len(rings[0])
    h = len(rings)
    ids = [[m.vert(v) for v in path] for path in rings]
    patches = []
    for corner, start in enumerate([8, 8 + (k + 1), 16 + 2 * (k + 1), 16 + 3 * (k + 1)]):
        offset = 0 if corner % 2 == 0 else k - 6
        patches.append((start + offset, start + offset + 6))
    lengths = steps(rings[0] + [rings[0][0]])
    for i in range(h):
        for j in range(w):
            if i in (1, h - 3) and any(a <= j < b for a, b in patches):
                continue
            loop = [(i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)]
            m.face(
                [ids[u % h][v % w] for u, v in loop], [(lengths[v], u / h) for u, v in loop], "cast"
            )
    for a, b in patches:
        outlines = []
        for inner, low, high in [(0, 1, 2), (2.24, h - 2, h - 3)]:
            rect_ids = ids[low][a : b + 1] + ids[high][a : b + 1][::-1]
            origin = rings[low][(a + b) // 2].copy()
            origin.y = 68.82
            axis = V((math.copysign(52.9, origin.x), origin.y, math.copysign(42.05, origin.z)))
            c = (origin - axis).normalized()
            direction = Y.cross(c)
            radial = []
            # Square patch endpoints angle outwards around the circular hole.
            r = 7.15 - inner
            for n in range(len(rect_ids)):
                a1 = -pi / 2 + (n - 3) * pi / 7
                d = 1.96 * cos(a1)
                radial.append(
                    m.vert(axis + c * sqrt(r * r - d * d) + direction * d + Y * (1.96 * sin(a1)))
                )
            outlines.append(radial)
            for j in range(len(rect_ids)):
                q = [rect_ids[j - 1], rect_ids[j], radial[j], radial[j - 1]]
                if inner:
                    q = q[::-1]
                m.face(q, [(0.1, 0.1), (0.2, 0.1), (0.2, 0.2), (0.1, 0.2)], "cast")
        upper, lower = outlines
        for j in range(len(upper)):
            m.face(
                [upper[j - 1], upper[j], lower[j], lower[j - 1]],
                [(0.1, 0.1), (0.2, 0.1), (0.2, 0.3), (0.1, 0.3)],
                "cast",
            )


def c1_shell(m):
    m.mark("Cast alloy enclosure")
    k = m.l(5, 3, 2, 1, 0)
    b = m.l(1.1, 0.56, 0.2, 0.0, 0.0)
    if m.lod < 3:
        m.pad((0.0, 6.82, 0.0), Y, -X, 120.44, 98.6, 10.08, 7.3, "cast", edge=b, k=k)
        m.pad((0.0, 1.16, 0.0), Y, -X, 98.0, 81.0, 2.32, 4.12, "cast", edge=0.31, k=k)
        m.pad((0.0, 12.08, 0.0), Y, -X, 119.55, 97.95, 1.19, 7.0, "gasket", edge=0.21, k=k)
        m.pad((0.0, 38.47, 0.0), Y, -X, 119.92, 98.21, 52.29, 7.06, "cast", edge=0.42, k=k)
    else:
        m.pad((0.0, 32.3, 0.0), Y, -X, 119.92, 98.21, 64.6, 7.15, "cast", edge=0, k=k)
    m.mark("Monitor face")
    m.pad((0, 64.62, 0), Y, -X, 116.16, 94.16, 1.04, 5.56, "cast", face="face", edge=0.08, k=k)
    if m.lod < 4:
        c1_guard(m)
    else:
        for sign in (-1, 1):
            m.pad((sign * 58.65, 72.15, 0.0), X * sign, Y, 20.8, 98.45, 2.9, 0, "cast", k=0)
            m.pad((0.0, 69.32, sign * 47.87), Z * sign, X, 116.1, 12.4, 2.66, 0, "cast", k=0)
    m.mark("Volume bridge")
    m.pad(
        (0, 75.56, -45.44),
        Y,
        -X,
        53.6,
        7.55,
        1.31,
        0.86,
        "cast",
        face="ridge",
        edge=0.11,
        k=m.l(2, 1, 0, 0, 0),
    )
    if m.lod < 4:
        m.pad((0, 69.8, -45.24), Y, -X, 53.35, 7.07, 11.7, 0.7, "cast", edge=0.19, k=m.l(1, 1, 0, 0))
    for sign in (1, -1):
        fork(m, sign, 55.45, 73.025, 19.45, 6.42, 3.21, 1.0, 4.61)
        bus(m, C1["i_bus_l" if sign > 0 else "i_bus_r"][0], sign)
        if m.lod < 3:
            for vertical in (-1, 1):
                m.mark("Captive rear screws")
                m.rod(
                    (sign * 54.12, 2.08, vertical * 43.13),
                    (sign * 54.12, 0.56, vertical * 43.13),
                    3.66,
                    "nickel",
                    m.l(16, 10, 7),
                    0.19,
                )
                if m.lod < 2:
                    cap_screw(
                        m,
                        (sign * 54.12, 0.51, vertical * 43.13),
                        -Y,
                        3.17,
                        "metal",
                        phase=0.48 * sign,
                    )
        if m.lod < 2:
            recessed_cover(m, X * sign, Y * sign, (60.24 * sign, 36.35, -32.8), 42.65, 19.12, "id")
    if m.lod < 3:
        m.mark("Cast reinforcement")
        m.pad((0, 33.72, -49.38), -Z, -X, 4.5, 48.12, 1.59, 0.64, "cast", edge=0.31, k=1)
        for xx, zz in [(45.95, 18.48), (-14.02, -39.08)]:
            m.mark("Travel stops")
            m.turned(
                (xx, 64.82, zz), Y, [(0, 2.54), (7.75, 2.54), (8.2, 2.24)], "dial", m.l(16, 10, 6)
            )
    for sign in (1, -1):
        if m.lod < 3:
            m.mark("Audio designation")
            m.pad(
                (sign * AUDIO1, 37.32, -49.19),
                -Z,
                -X,
                30.9,
                40.5,
                1.21,
                4.2,
                "cast",
                face="left" if sign == 1 else "right",
                k=m.l(4, 2, 1),
                edge=0.24,
            )
        socket(m, C1["i_intercom" if sign > 0 else "i_headset"][0], 5)
    m.mark("Intercom key stripe")
    m.pad(
        (AUDIO1, 69.96, -49.24),
        -Z,
        -X,
        6.94,
        24.86,
        0.52,
        0.4,
        "band",
        edge=0.11,
        k=m.l(2, 1, 0, 0, 0),
    )
    m.pad((AUDIO1, 82.45, -48.24), Y, -X, 6.92, 2.42, 0.53, 0, "band", k=0)


def monitor1(m):
    o = V(C1["i_monitor"][0])
    d = radians(MONITOR1[2])
    r = -X * sin(d) + Z * cos(d)
    sides = m.l(36, 24, 14, 10, 7)
    m.mark("Bearing")
    if m.lod < 3:
        m.turned(o, Y, [(-0.5, 9.2), (0.38, 9.2), (0.54, 8.8)], "gasket", sides)
    m.mark("i_monitor")
    if m.lod <= 1:
        m.turned(
            o,
            Y,
            [
                (0.21, 11.32),
                (0.62, 11.7),
                (1.49, 11.65),
                (3.14, 6.89),
                (3.81, 6.48),
                (13.31, 6.48),
                (13.98, 5.9),
            ],
            "dial",
            sides,
        )
    else:
        m.turned(o, Y, [(-0.3, 11.1), (2.93, 7.1), (13.72, 6.32)], "dial", sides)
    k = m.l(3, 2, 1, 0, 0)
    m.pad(
        o + Y * 8.49 + r * 18.41,
        Y,
        r,
        64.68,
        5.54,
        10.79,
        0.85,
        "dial",
        edge=m.l(0.62, 0.36, 0.18, 0, 0),
        k=k,
    )
    m.pad(o + Y * 13.91 + r * 28.72, Y, r, 43.98, 1.46, 0.32, 0.69, "white", edge=0.09, k=k)
    if m.lod < 3:
        m.pad(o + Y * 11.91 + r * 50.76, r, Y, 4.26, 1.5, 0.29, 0.22, "white", edge=0.09, k=1)
        m.rod(o + Y * 13.52, o + Y * 14.15, 4.75, "bore", m.l(26, 16, 10))
        cap_screw(m, o + Y * 14.14, Y, 3.86, "metal", phase=0.64)


def c1_volume(m):
    m.mark("Volume collar")
    p = V(C1["i_volume"][0])
    if m.lod < 3:
        m.turned(p, -Z, [(-0.62, 8.65), (0.72, 8.65), (1.11, 7.32)], "gasket", m.l(28, 18, 12))
    m.mark("i_volume")
    if not m.lod:
        rings = []
        for h, rad in [
            (0.57, 8.38),
            (1.12, 8.56),
            (1.7, 7.18),
            (3.0, 6.75),
            (17.66, 6.75),
            (18.36, 6.11),
        ]:
            row = []
            for j in range(96):
                a = 2 * pi * j / 96
                rr = rad - (0.64 if j % 3 == 0 and h in (3.0, 17.66) else 0.0)
                row.append(p - Z * h + (-X * cos(a) + Y * sin(a)) * rr)
            rings.append(row)
        ids = m.skin(rings, "dial", along=[0, 0.07, 0.12, 0.18, 0.96, 1.0])
        m.cap(ids[0], "dial", back=True)
        m.cap(ids[-1], "dial")
    else:
        prof = (
            [(0.33, 8.52), (1.43, 8.52), (2.84, 6.78), (17.7, 6.78), (18.26, 6.23)]
            if m.lod <= 2
            else [(-0.45, 7.6), (18.23, 6.6)]
        )
        m.turned(p, -Z, prof, "knurl" if m.lod <= 2 else "dial", m.l(36, 24, 14, 9, 6), cap="dial")
    if m.lod < 3:
        m.rod(p - Z * 17.78, p - Z * 18.49, 3.17, "bore", m.l(18, 12, 8))
        cap_screw(m, p - Z * 18.34, -Z, 2.68, "metal", phase=pi / 2)


def legacy(m):
    c1_shell(m)
    monitor1(m)
    c1_volume(m)
