"""Banded H-161 family set. All measurements in millimetres.
The worn ear centres and the positive-forward convention match Headset_CT3.
"""

CREW = "Headset_H161"
CREW_SOCKET = (-111.3, -11.18, -52.2)
CREW_ATTACH = {"i_cable": (CREW_SOCKET, (-0.035, -0.277, -0.960)), "i_band": ((0, 0, 0), Y)}


def ribbon(m, path, normal, width, thickness, trim, k=1):
    """A bent strip of sheet metal with its width along a fixed axis."""
    line = curve(path, k)
    ribs = []
    for i, p in enumerate(line):
        d = line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]
        x, y, _ = basis(d, normal)
        section = rect(width, thickness, 0.23, 1 if m.lod == 0 else 0)
        ribs.append([p + x * u + y * v for u, v in section])
    rings = m.skin(ribs, trim, along=steps(line), around=steps(ribs[0] + [ribs[0][0]]), swap=True)
    m.cap(rings[0], trim, back=True)
    m.cap(rings[-1], trim)


def crew(m):
    l, L = m.l, m.lod
    for s in (-1, 1):
        label = "L " if s < 0 else "R "

        def pos(x, y, z):
            return V((s * x, y - 0.057 * z, z))

        def ring(n, x, w, h, z0=0, shape=2.0, tuck=0.0, fade=0.0, mould=False):
            out = []
            for i in range(n):
                a = 2 * pi * i / n

                def oval(t):
                    return math.copysign(abs(t) ** (2.0 / shape), t)

                top = oval(sin(a))
                front = oval(cos(a))
                z = z0 + h * top
                bulge = 1 - 0.028 * top - 0.006 * top**2
                y = front * w * bulge
                # The ear seal creases at its lower corners when the wearer spreads the band.
                wear = (
                    math.sin(5 * a + 1.7 * s) * 0.86
                    + math.cos(8 * a + 0.7 * s) * 0.38
                    + math.sin(3 * a) * 0.6
                )
                wrinkle = (
                    math.exp(-(((a - 4.25) / 0.165) ** 2))
                    + math.exp(-(((a - 5.42) / 0.14) ** 2))
                    + 0.38 * math.exp(-(((a - 1.95) / 0.17) ** 2))
                    + 0.66 * math.exp(-(((a - 0.52) / 0.12) ** 2))
                )
                y += tuck * front * (wear - 1.62 * wrinkle)
                z += tuck * top * (wear + 1.36 * wrinkle)
                depth = x + tuck * (0.95 * wear + 2.5 * wrinkle) - fade * max(top, 0)
                if mould:
                    # Diagonal shoulders taper from the hinge blocks to the eyelets.
                    shoulder = math.exp(-(((abs(y) - 34.8 + 0.402 * z) / 3.25) ** 2))
                    fadeout = min(1.0, max(0.0, (z + 10) / 9.0), max(0.0, (38.0 - z) / 9.0))
                    depth += shoulder * fadeout * min(3.6, max(0.0, (x - 88.5) * 0.86))
                    depth += (
                        1.86 * math.exp(-(((z + 2.5) / 3.9) ** 2)) * math.exp(-(((abs(y) - 35) / 6.4) ** 2))
                    )
                out.append(pos(depth, y, z))
            return out

        n = l(40, 24, 18, 12, 8)
        axis = X * s
        horiz = Y * s
        m.mark(label + "Sealed ear cushion")
        pads = [
            (88.0, 41.2, 54.65, 0, 2.1),
            (86.0, 42.48, 55.9, 0, 2.12, 0.08),
            (84.69, 42.76, 56.19),
            (83.42, 41.27, 54.86),
            (82.61, 42.96, 56.35),
            (81.3, 42.67, 56.09, 0, 2.16, 0.16),
            (76.3, 42.35, 55.55, 0, 2.12, 0.45),
            (72.5, 41.6, 54.6, 0, 2.2, 0.68),
            (69.91, 39.5, 52.1, 0, 2.16, 1.12),
            (68.74, 36.46, 49.5, 0, 2.05, 1.41),
            (68.67, 31.55, 44.4, 0.32, 2.08, 1.67),
            (68.93, 27.1, 38.74, 0.25, 2, 1.72),
            (70.3, 23.38, 34.12, 0.2, 2, 1.94),
            (74, 21.53, 31.28, 0.06, 2, 1.65),
            (80.5, 20.75, 30.59, 0, 2, 1.12),
            (87.02, 20.93, 30.5),
            (88.8, 22.65, 33.83),
            (89.5, 37.8, 50.51),
        ]
        pick = l(
            range(len(pads)),
            [0, 1, 3, 4, 6, 8, 9, 11, 12, 13, 15, 17],
            [0, 1, 6, 8, 10, 12, 14, 15, 17],
            [0, 5, 9, 12, 15, 17],
            [0, 7, 10, 15, 17],
        )
        shell = [ring(n, *pads[i]) for i in pick]
        m.skin(shell, "pad", closed=True, reverse=s > 0)
        if L < 3:
            m.mark(label + "Inner acoustic screen")
            rows = [ring(n, 85.02, 26.9, 39.9), ring(n, 88.1, 26.0, 37.2)]
            ids = m.skin(rows, "inside", reverse=s < 0)
            m.cap(ids[0], "cloth", back=s > 0)
            m.cap(ids[1], "inside", back=s < 0)
            if L == 0:
                # The dark lower plate stops at the flat step in the tan lining.
                outline = [(-27.0, 7.2), (27.0, 7.2)] + [
                    (26.41 * cos(a), 36.74 * sin(a)) for a in np.linspace(0.0, -pi, l(17, 11))
                ]
                m.panel(pos(85.06, 0, 0), -axis, -horiz, outline, 1.28, "poly")
                arc = [(25.84 * cos(a), 36.2 * sin(a)) for a in np.linspace(0.0, pi, l(16, 10))]
                m.panel(pos(85.35, 0, 0), -axis, -horiz, arc, 1.56, "bakelite")
            d = pos(84.39, 0.12, -15.8)
            m.turned(
                d,
                -axis,
                [(-1.26, 9.15), (0.8, 9.12), (1.56, 8.38), (1.7, 6.9), (0.43, 6.1)],
                "rubber",
                l(20, 14, 8),
                cap="inside",
            )
            if L == 0:
                m.rod(d - axis * 2.0, d + axis * 1.0, 2.20, "blackened", 10, 0.22)
        m.mark(label + "Shallow moulded earphone")
        # Follow the nearly flush upper half, then roll forward to the squared
        # transformer bulge low on each housing. Its front face is almost flat.
        shell = [
            (86.2, 40.0, 52.8, -0.52, 2.1),
            (87.8, 41.2, 53.2, -0.5, 2.19),
            (89.3, 41.14, 53.03, -0.48, 2.21),
            (89.61, 40.23, 52.14, -0.47, 2.2),
            (91.1, 39.93, 51.84, -0.5, 2.17, 0, 0.63),
            (92.32, 38.45, 50.5, -0.96, 2.19, 0, 1.31),
            (93.46, 36.0, 48.34, -1.66, 2.18, 0, 2.15),
            (94.77, 34.0, 46.79, -2.3, 2.19, 0, 2.4),
            (96.38, 32.9, 44.2, -3.2, 2.18, 0, 2.36),
            (98.93, 31.03, 37.5, -7.91, 2.28, 0, 2.96),
            (102.2, 29.16, 29.69, -13.94, 2.4, 0, 3.26),
            (106.0, 27.43, 21.65, -20.82, 2.43, 0, 1.45),
            (108.82, 25.38, 17.92, -23.15, 2.38, 0, 0.26),
            (109.98, 23.56, 16.85, -23.45, 2.45),
            (110.35, 21.54, 15.95, -23.45, 2.45),
        ]
        pick = l(
            range(len(shell)),
            [0, 2, 3, 5, 7, 9, 10, 11, 12, 14],
            [0, 2, 5, 8, 10, 12, 14],
            [0, 3, 9, 12, 14],
            [0, 6, 13],
        )

        def projected(p, a, b):
            return (0.5 + s * (p.y + 0.057 * p.z) / 90.0, 0.5 + p.z / 112.0)

        shape = [ring(n, *shell[i], mould=True) for i in pick]
        start_face = len(m.faces)
        trims = ["rubber" if i < 3 else "resin" for i in pick[:-1]]
        ids = m.skin(shape, trims, fn=projected, reverse=s < 0)
        m.cap(ids[0], "inside", back=s > 0)
        m.cap(ids[-1], "bakelite", back=s < 0)
        if L < 2:
            # Spring anchor bosses at the top of the moulding.
            surface = BVHTree.FromPolygons(m.vertices, m.faces[start_face:])
            for a in (-1, 1):
                # Project each ring onto the non-planar shoulder. The rim follows
                # the mould and the dark centre sits just below its rolled edge.
                origin = pos(130.0, 20.17 * a, 35.51)

                def seat(u, v):
                    q, norm, _, _ = surface.ray_cast(origin + horiz * u + Z * v, -axis)
                    assert q is not None and norm.dot(axis) > 0.18
                    return q

                corners = l(16, 9)
                contour = [(-1.02, 2.26), (0.48, 2.21), (0.61, 1.78), (0.46, 1.45)]
                eyes = [
                    [
                        seat(r * cos(2 * pi * j / corners), r * sin(2 * pi * j / corners)) + axis * h
                        for j in range(corners)
                    ]
                    for h, r in contour
                ]
                eye = m.skin(eyes, ["bakelite", "yoke", "blackened"])
                m.cap(eye[0], "bakelite", back=True, center=seat(0, 0) - axis * 0.9)
                m.cap(eye[-1], "inside", center=seat(0, 0) + axis * 0.43, flat=False)
        if L < 3:
            m.mark(label + "Cord entry and terminal plate")
            p = pos(110.33, -7.07, -23.56)
            m.pad(p, axis, horiz, 17.71, 25.65, 1.81, 4.3, "poly", k=l(3, 2, 1), edge=0.54)
            if L < 2:
                m.rod(p + axis * 0.43, p + axis * 1.43, 2.12, "blackened", l(14, 8), 0.19)
                m.pad(p + axis * 1.39, axis, (0, 0.62, 0.78), 3.47, 0.5, 0.22, 0.11, "inside", k=0)
                pin = pos(109.7, -6.91, -10.02)
                m.pad(pin, axis, horiz, 6.65, 5.1, 3.9, 2.27, "rubber", edge=1.0, k=l(2, 1))
        m.mark(label + "Yoke sockets")
        for a in (-1, 1):
            if L < 3:
                p = pos(91.4, 39.0 * a, -2.5)
                m.pad(
                    p + axis * 1.22,
                    axis,
                    horiz,
                    8.04,
                    8.93,
                    11.45,
                    2.24,
                    "bakelite",
                    edge=1.58,
                    k=l(2, 1, 0),
                    slope=0.6,
                )
                if L < 2:
                    m.pad(
                        p - Y * a * 3.4 + axis * 0.45,
                        axis,
                        horiz,
                        11.87,
                        10.02,
                        9.44,
                        3.12,
                        "bakelite",
                        k=l(1, 0),
                        edge=1.37,
                        slope=1.2,
                    )
                m.rod(p, p + Y * (a * 8.46), 2.74, "blackened", l(12, 8, 5), 0.26)
                if L < 2:
                    m.rod(p + Y * a * 6.61, p + Y * a * 8.55, 3.65, "blackened", l(10, 7), 0.34)
        # Stamped yoke, slide stop and inter-ear jumper fold away with the crown.
        m.mark(label + "Upper springs")
        trace = [
            (91.4, -43.2, -2.5),
            (91.4, -47.2, -2.5),
            (91.4, -47.6, -0.31),
            (91.4, -46.8, 11.6),
            (91.2, -40.8, 27.2),
            (90.1, -30.2, 43.14),
            (89.2, -19.7, 51.57),
            (88.8, -9.5, 56.51),
            (88.64, 0, 57.78),
        ]
        trace += [(x, -y, z) for x, y, z in trace[-2::-1]]
        if L > 0:
            trace = [
                trace[i]
                for i in l(
                    [],
                    [0, 1, 3, 5, 7, 8, 9, 11, 13, 15, 16],
                    [0, 1, 4, 6, 8, 10, 12, 15, 16],
                    [0, 4, 8, 12, 16],
                    [0, 4, 8, 12, 16],
                )
            ]
        path = [pos(*p) for p in trace]
        if not L:
            path = path[:2] + curve(path[2:-2], 2) + path[-2:]
        ribbon(m, path, X, 5.41 if L < 3 else 6.0, 1.18 if L < 2 else 2.05, "yoke")
        stem = pos(88.6, 0, 58.1)
        m.pad(stem + V((0, 0, 8.56)), axis, horiz, 11.7, 20.75, 2.52, 0.77, "yoke", edge=0.48, k=l(2, 1, 0))
        if L < 2:
            m.pad(
                stem - axis * 1.69 + Z * 11.25,
                axis,
                horiz,
                10.71,
                14.36,
                1.34,
                0.44,
                "spring",
                edge=0.28,
                k=l(2, 1),
            )
            m.pad(stem + axis * 0.54 + Z * 11.76, axis, horiz, 15.65, 3.2, 3.42, 0.71, "yoke", k=l(2, 1))
        if L < 2:
            m.pad(
                stem + axis * 0.49 + Z * 7.57, axis, horiz, 15.47, 3.2, 3.28, 0.58, "blackened", k=l(2, 1)
            )
            m.rod(stem - Z * 1.77, stem + Z * 2.45, 3.72, "blackened", l(12, 8), 0.54)
        if L < 3:
            m.mark(label + "Headband interconnect")
            path = [
                (109.46, -6.9, -11.1),
                (112.2, -6.9, -7.6),
                (112.8, -10.2, -1.3),
                (112.12, -19.0, 5.44),
                (108.2, -32.0, 14.25),
                (105.7, -42.6, 25.6),
                (102.75, -44.7, 37.61),
                (98.19, -40.1, 48.04),
                (94.4, -29.2, 56.7),
                (89.1, -18.35, 62.4),
                (87.62, -6.2, 75.64),
            ]
            if L > 0:
                path = [path[i] for i in [0, 1, 3, 5, 6, 8, 10]]
            m.pipe([pos(*p) for p in path], 1.97, "rubber", l(8, 5, 4), k=l(2, 1, 1))

    # The thin vinyl sleeve folds around a sprung strip, forming scallops on the underside.
    m.mark("Crown sleeve")
    count = l(54, 29, 18, 12, 8)
    rings = []
    for i in range(count + 1):
        a = pi * i / count
        sine = sin(a)
        point = V((88.5 * cos(a), -3.25 + 4.7 * sine, 73.65 + 57.97 * sine))
        normal = V((57.97 * cos(a), 0, 88.5 * sine)).normalized()
        h = 4.7 + 1.7 * sine
        row = []
        for u, v in rect(24.0 + 1.59 * sine, h, 2.24, l(2, 1, 1, 0, 0)):
            wrinkles = (0.21 * cos(a * 17.2 + u * 0.22) + 0.23 * sin(a * 13.45 + u * 0.087)) if L < 2 else 0
            fold = (0.5 + 0.5 * cos(a * 17.45 + u * 0.099)) ** 2 if L < 2 else 0.0
            v = v + wrinkles - (0.16 if v > 0 else 2.66) * fold
            row.append(point - Y * u + normal * v)
        rings.append(row)
    ids = m.skin(rings, "pad", around=steps(rings[0] + [rings[0][0]]), swap=True)
    m.cap(ids[0], "inside", back=True)
    m.cap(ids[-1], "inside")
    if L < 2:
        for i in (-1, 1):
            trim = [q[0 if i < 0 else len(q) // 2] for q in rings]
            m.pipe(trim, 0.67, "rubber", l(4, 3))

    # Two mounting screws clamp the wishbone to the bottom of the left shell.
    m.mark("Boom cradle")
    pivot = V((-106.8, 1.2, -63.25))
    if L < 3:
        for sign in (-1, 1):
            boss = V((-96.4, 3.2 + sign * 18.22, -46.12))
            m.pad(boss, -X, Y, 12.7, 13.54, 14.82, 2.71, "bakelite", k=l(2, 1, 1), edge=1.7)
            m.pad(boss - X * 8.3, -X, Y, 12.02, 8.58, 3.5, 2.35, "blackened", k=l(2, 0, 0))
            end = boss - X * 10
            m.rod(end + X * 0.88, end - X * 3.53, 4.19, "blackened", l(16, 10, 6), 0.31)
            if L < 2:
                m.pad(end - X * 3.52, -X, (0, 0.27 * sign, 1), 7.51, 1.24, 0.33, 0.35, "inside", k=l(1, 0))
            ribbon(
                m,
                [
                    boss - X * 8.57,
                    boss - X * 8.83 + V((0, -sign * 2.0, -4.22)),
                    V((-104.33, 1.4 + sign * 8.21, -54.05)),
                    pivot + X * 2.4,
                ],
                X,
                3.33,
                6.64,
                "blackened",
            )
    else:
        m.rod((-94.0, 2.2, -36.0), pivot, 6.7, "bakelite", l(10, 8, 6, 5, 4))
    m.turned(
        pivot,
        -X,
        l(
            [
                (-6.0, 9.64),
                (-5.0, 10.54),
                (-2.9, 10.5),
                (-2.35, 8.66),
                (-0.4, 8.26),
                (0.0, 9.32),
                (0.63, 9.89),
                (5.61, 9.74),
                (6.23, 9.17),
                (6.23, 5.41),
                (5.67, 4.5),
            ],
            [(-5.0, 9.9), (-2.63, 10.38), (-1.34, 8.11), (0.62, 9.81), (6.22, 9.22)],
            [(-5.0, 10.21), (6.0, 9.61)],
        ),
        "knurl",
        l(24, 16, 10, 7, 5),
        cap="poly",
    )
    if L < 2:
        m.rod(pivot - X * 5.41, pivot - X * 6.412, 4.31, "blackened", l(16, 12), 0.2)
        m.pad(pivot - X * 6.41, -X, (0, -0.27, 1), 7.63, 1.07, 0.18, 0.2, "inside", k=0)
        spring = [
            pivot + X * 1.64 + V((0, 9.98 * cos(t), 9.98 * sin(t)))
            for t in np.linspace(-2.72, 2.0, l(21, 13))
        ]
        m.pipe(spring, 0.93, "yoke", l(5, 4))

    # Sliding parallel rods end in a hinge before the curved microphone support.
    m.mark("Twin boom")
    joint = V((-86.45, 90.6, -48.96))
    travel = (joint - pivot).normalized()
    axis = V((-0.972, 0.232, 0)).normalized()
    off = travel.cross(axis).normalized()
    start = pivot + X * 1.31
    if L < 4:
        for s in (-1, 1):
            path = [
                start + off * s * 7.62,
                start + travel * 7.26 + off * s * 7.92,
                start + travel * 13.57 + off * s * 5.78,
                joint - travel * 7.38 + off * s * 5.84,
                joint + off * s * 4.72,
            ]
            if L >= 2:
                path = path[::2]
            m.pipe(path, l(0.97, 0.99, 1.16, 1.53), "blackened", l(9, 7, 5, 4))
    else:
        m.rod(start, joint, 2.44, "blackened", 4)
    m.mark("Locking saddle")
    m.pad(joint, axis, travel, 18.66, 14.19, 6.54, 3.97, "blackened", k=l(3, 2, 1, 0), edge=1.36)
    if L < 2:
        for s in (-1, 1):
            q = joint + axis * 2.54 + off * s * 3.67
            m.rod(q, q + axis * 1.87, 1.75, "blackened", l(12, 8), 0.23)
            m.pad(q + axis * 1.87, axis, travel, 2.83, 0.58, 0.18, 0.11, "inside", k=0)

    m.mark("Curved microphone neck")
    path = [
        joint - travel * 2,
        (-83.23, 98.36, -47.96),
        (-77.0, 107.11, -46.52),
        (-68.52, 115.89, -45.38),
        (-54.81, 126.54, -44.48),
        (-43.86, 132.5, -43.84),
        (-35.12, 136.47, -43.7),
    ]
    if L > 1:
        path = [path[i] for i in (0, 2, 4, 6)]
    ribbon(m, path, Z, 12.2, 5.5, "bakelite", l(3, 2, 1))
    if L < 2:
        m.pipe([V(p) - Z * 5.42 for p in path], 1.51, "rubber", l(8, 5), k=l(2, 1))
        m.rod((-39.1, 134.98, -51.68), (-39.1, 134.98, -36.42), 3.89, "blackened", l(14, 9), 0.45)
        m.rod((-39.1, 134.98, -36.8), (-39.1, 134.98, -35.19), 2.47, "yoke", l(12, 8), 0.26)

    # The microphone is the slim, hard perforated pattern, without a foam windscreen.
    m.mark("Noise cancelling microphone")
    mic = V((-16.91, 140.12, -43.53))
    d = V((-0.195, 0.976, 0.083)).normalized()
    u, v, d = basis(d, -X)
    # Outline traced as a flattened, radiused lozenge with a small hinge tongue.
    outline = [
        (-19.0, -0.8),
        (-18.6, -5.57),
        (-15.84, -9.21),
        (-12.0, -11.07),
        (-7.21, -11.32),
        (2.44, -10.36),
        (9.47, -8.61),
        (15.66, -7.72),
        (19.34, -7.77),
        (21.21, -6.91),
        (21.21, 6.91),
        (19.34, 7.77),
        (15.66, 7.72),
        (9.47, 8.61),
        (2.44, 10.36),
        (-7.21, 11.32),
        (-12.0, 11.07),
        (-15.84, 9.21),
        (-18.6, 5.57),
    ]
    keep = l(
        range(len(outline)),
        [0, 1, 3, 5, 8, 9, 10, 11, 13, 15, 16, 18],
        [0, 2, 4, 9, 10, 15, 17],
        [1, 3, 9, 10, 15, 18],
        [2, 9, 10, 17],
    )
    layers = l(
        [
            (-7.48, 0.91),
            (-7.15, 0.953),
            (-6.02, 0.995),
            (-0.5, 1),
            (0.25, 0.975),
            (0.69, 1),
            (5.81, 0.978),
            (6.81, 0.946),
            (7.12, 0.872),
        ],
        [(-7.32, 0.9), (-6.11, 1), (0.6, 0.988), (5.5, 0.98), (7.12, 0.91)],
        [(-7.36, 0.96), (5.81, 1), (7.1, 0.91)],
        [(-7.3, 1), (7.1, 1)],
    )
    rings = [
        [mic + d * h + (u * outline[i][0] + v * outline[i][1]) * size for i in keep] for h, size in layers
    ]
    ids = m.skin(rings, "bakelite", around=steps(rings[0] + [rings[0][0]]))
    m.cap(ids[0], "bakelite", back=True)
    m.cap(ids[-1], "bakelite")
    if L == 0:
        for face in (-1, 1):
            p = mic - u * 7.25 + d * (7.12 if face > 0 else -7.48)
            for i in range(9):
                a = pi * i / 4
                r = 5.15 if i < 8 else 0.0
                q = p + (u * cos(a) + v * sin(a)) * r
                m.rod(q - d * (0.43 * face), q + d * (0.055 * face), 1.06, "inside", l(7, 5), 0)
        for t in (-1, 1):
            p = mic + u * 9.8 + d * 7.06 + v * t * 3.7
            m.rod(p - d * 0.54, p + d * 0.39, 1.17, "yoke", l(9, 6), 0.21)
    m.mark("Headset lead relief")
    m.turned(
        CREW_SOCKET,
        CREW_ATTACH["i_cable"][1],
        l(
            [
                (-17.7, 2.93),
                (-13.45, 3.17),
                (-12.95, 2.78),
                (-10.65, 2.72),
                (-9.74, 2.39),
                (-1.0, 2.39),
                (0.0, 2.08),
            ],
            [(-18.0, 3.0), (-10.0, 2.71), (0.0, 2.36)],
            [(-19.0, 3.21), (0.0, 2.52)],
        ),
        "rubber",
        l(12, 9, 7, 5, 4),
        cap="inside",
    )
