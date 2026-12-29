"""Peltar CT-3. A headband headset in its worn position. No external lead."""

FIELD = "Headset_CT3"
FIELD_SOCKET = (-100.0, -18.0, -54.0)
FIELD_ATTACH = {"i_cable": (FIELD_SOCKET, (-0.10, -0.23, -0.968)), "i_band": ((0, 0, 0), Y)}


def field(m):
    l, L = m.l, m.lod

    # Ring definitions run from the inside of the cushion to the battery box.
    # The cap bulges more below the pin. This leaves a low crown under a helmet.
    def ear(s):
        sign = "L " if s < 0 else "R "

        def pos(x, y, z):
            return V((s * x, y - 0.053 * z, z))

        def ring(n, x, w, h, z0=0.0, rise=0.0, fold=0.0):
            row = []
            for j in range(n):
                a = j * 2 * pi / n
                c, t = cos(a), sin(a)
                y = w * c * (1 - 0.065 * t)
                z = z0 + h * t
                # Rounded triangular taper and small puckers at the gel heat seam.
                ripple = fold * (sin(19 * a) + 0.58 * cos(23 * a) + 0.35 * cos(29 * a))
                row.append(pos(x + rise * (0.5 - 0.5 * t) + ripple, y, z))
            return row

        n = l(40, 28, 18, 12, 9)
        m.mark(sign + "Cushion")
        gel = [
            (84, 37.8, 51.4),
            (82, 39.1, 52.3),
            (78.5, 39.9, 52.9),
            (74.7, 39.6, 52.5),
            (71.2, 37.8, 51.4),
            (69.4, 34.1, 48.2),
            (69.0, 30.1, 43.8),
            (69.9, 25.9, 39.3),
            (72.4, 22.0, 36.0),
            (76.0, 20.9, 34.0),
            (82.0, 20.3, 33.1),
            (86.4, 20.2, 32.8),
            (86.0, 35.1, 49.0),
        ]
        keep = l(
            range(13),
            [0, 2, 4, 5, 6, 8, 9, 11, 12],
            [0, 2, 4, 6, 8, 11, 12],
            [0, 3, 6, 9, 11],
            [0, 4, 7, 11],
        )
        r = [ring(n, *gel[i], fold=0.115 if L == 0 and i in [2, 3, 4, 7, 8] else 0.0) for i in keep]
        m.skin(r, "seal", closed=True, reverse=s > 0)
        m.mark(sign + "Acoustic fabric")
        if L < 3:
            a = [ring(n, 85.5, 22.6, 35.6), ring(n, 90.3, 22.5, 35.7)]
            ids = m.skin(a, "inside", reverse=s < 0)
            m.cap(ids[0], "cloth", back=s > 0)
            m.cap(ids[-1], "inside", back=s < 0)
        m.mark(sign + "Housing")
        # Cross-sections at the battery, acoustic pockets, pin and mould gate.
        # Each row gives height and depth on the sagittal midline in mm.
        sections = [
            (-52.42, 89.45),
            (-51.7, 92.8),
            (-49, 97.7),
            (-46.0, 102.6),
            (-42.0, 108.6),
            (-38.6, 113.7),
            (-37.0, 115.4),
            (-36.2, 116.6),
            (-34.6, 117.15),
            (-30.5, 117.2),
            (-24.8, 117.25),
            (-19.0, 117.45),
            (-15.4, 117.52),
            (-14.2, 117.27),
            (-13.0, 115.83),
            (-11.0, 113.63),
            (-8.8, 110.12),
            (-6.0, 107.85),
            (-1.0, 105.46),
            (1.4, 104.64),
            (2.3, 104.27),
            (3.6, 103.74),
            (4.9, 103.24),
            (5.9, 102.93),
            (11.0, 101.0),
            (19.0, 98.85),
            (29.0, 97.6),
            (39.0, 96.45),
            (46.0, 95.4),
            (50.0, 94.0),
            (52.0, 91.9),
            (52.44, 89.2),
        ]
        take = l(
            range(len(sections)),
            [0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 21, 24, 26, 27, 28, 29, 31],
            [0, 2, 5, 8, 11, 13, 16, 21, 25, 27, 29, 31],
            [0, 3, 7, 12, 17, 24, 27, 30],
            [1, 6, 13, 18, 26, 30],
        )
        fracs = l(
            [0, 0.21, 0.39, 0.51, 0.575, 0.636, 0.682, 0.765, 0.853, 0.925, 0.968, 0.994, 1],
            [0, 0.28, 0.51, 0.62, 0.72, 0.84, 0.95, 0.992, 1],
            [0, 0.48, 0.65, 0.835, 0.957, 1],
            [0, 0.62, 0.9, 1],
            [0, 0.72, 1],
        )
        rowdef = [-x for x in fracs[:0:-1]] + fracs
        shape = []
        for i in take:
            z, x = sections[i]
            w = 39.1 * sqrt(max(0, 1 - (z / 52.5) ** 2)) * (1 - 0.065 * z / 52.5)
            loop = []
            for f in rowdef:
                y = w * f
                v = abs(y)
                # The earcup shoulders flatten into a broad plinth for the battery.
                landing = max(0.0, min(1.0, (z + 45) / 7.0, (-z - 6.0) / 7.0))
                f0 = abs(f)
                power = 3.35 + 0.65 * max(0.0, min(1.0, (z + 23) / 18.0))
                height = 88.1 + (x - 88.1) * sqrt(max(0, 1 - f0**power))
                if landing:
                    inset = max(0.0, min(1.0, (v - 22.3) / 5.4))
                    angular = 1 - inset * inset * (3 - 2 * inset)
                    height += angular * landing * (x - height)
                if z < -36 and z >= -47:
                    height += (x - height) * max(0, 1 - (v / 16.5) ** 3)
                # Triangular shoulders frame recessed environmental and radio ports.
                side = max(0.0, min(1.0, (v - 18.3) / 6.8)) * min(1.0, (1 - f0) * 7.0)
                bowl = math.exp(-(((z + 14.5) / 11.7) ** 6))
                height -= side * bowl * (7.4 if y > 0 else 6.25)
                height += side * math.exp(-(((z + 27.5) / 3.5) ** 2)) * 1.7
                # Let the battery cassette sit on a continuous moulded plinth.
                if -36.7 < z < -12.9 and v < 26.1 and L < 2:
                    edge = max(0.0, min(1.0, (26.1 - v) / 3.24))
                    height -= edge * min(1.0, (z + 36.7) / 2.1, (-12.9 - z) / 2.2) * 0.77
                loop.append(pos(height, y, z))
            # The inner return closes behind the woven baffle.
            for f, depth in (
                [(1, 83.65), (0.83, 82.7), (0.64, 91.8), (-0.64, 91.8), (-0.83, 82.7), (-1, 83.65)]
                if L < 2
                else [(1, 83.5), (0.73, 90.0), (-0.73, 90.0), (-1, 83.5)]
            ):
                # Close the inner return before the outer wall contracts at the poles.
                if i == take[0] or i == take[-1]:
                    depth = 83.18 + 0.96 * f * f
                elif abs(f) < 0.8:
                    depth = min(depth, 86.78 + max(0.0, 41.5 - abs(z)) * 0.66)
                loop.append(pos(depth, f * w * 0.973, z))
            shape.append(loop)
        # Front projection reserves the circular injection mark on the shell itself.
        # UV gutters along the back use the same trim in a narrow wrap.
        count = len(shape[0])

        def shell_uv(p, a, b):
            i = b % count
            if i < len(rowdef):
                return (0.5 + (p.y + 0.053 * p.z) * s / 82.0, 0.5 + p.z / 108.0)
            return (0.95 - 0.9 * (i - len(rowdef) + 1) / (count - len(rowdef) + 1), 0.5 + p.z / 108.0)

        ids = m.skin(shape, "shell", fn=shell_uv, reverse=s < 0)
        m.cap(ids[0], "shell", back=s > 0, flat=False)
        m.cap(ids[-1], "shell", back=s < 0, flat=False)
        if L < 2:
            # A compressed gasket is visible between the two injection mouldings.
            gasket = []
            for t in np.linspace(0.0, 2 * pi, l(45, 27), endpoint=False):
                gasket.append(
                    [
                        pos(
                            86.35 + 0.235 * cos(a),
                            (38.92 + 0.235 * sin(a)) * cos(t) * (1 - 0.065 * sin(t)),
                            (52.3 + 0.235 * sin(a)) * sin(t),
                        )
                        for a in np.linspace(0.0, 2 * pi, l(5, 4), endpoint=False)
                    ]
                )
            m.skin(gasket, "rubber", closed=True, reverse=s < 0)
        m.mark(sign + "Battery cassette")
        # Local +U reads from rear to front on the right shell, opposite on the left.
        face = V((s, 0, 0.032)).normalized()
        across = Y * s
        base = pos(113.0, 0, -25.2)
        if L < 3:
            m.pad(
                base - face * 1.32, face, across, 49.8, 21.96, 11.94, 4.5, "shell", edge=1.74, k=l(3, 2, 1)
            )
            if L < 2:
                m.pad(
                    base + face * 4.63 - Z * 1.8,
                    face,
                    across,
                    47.5,
                    16.45,
                    1.2,
                    3.1,
                    "lip",
                    edge=0.3,
                    k=l(3, 1),
                )
                m.pad(
                    base + face * 4.66 + Z * 8.23,
                    face,
                    across,
                    22.2,
                    4.06,
                    0.20,
                    0.48,
                    "shell",
                    edge=0.10,
                    k=1,
                    face="brand",
                )
            m.pad(
                base + face * 5.96 - Z * 1.8,
                face,
                across,
                47.0,
                15.8,
                3.9,
                3.05,
                "rubber",
                edge=1.2,
                k=l(3, 2, 1),
                face="battery",
            )
            if L < 2:
                for a in (-1, 1):
                    pin = base + Y * a * 23.6 + face * 4.5 - Z * 1.7
                    m.rod(pin - face * 1.65, pin + face * 0.63, 1.96, "shell", l(10, 6), 0.25)
        else:
            m.pad(base + face * 2.0, face, across, 45.0, 16.0, 11.0, 2.0, "rubber", k=0)
        if L < 2:
            top = pos(108.65, 1, -42.11)
            m.pad(top, (s * 0.552, 0, -0.834), across, 21, 8.4, 0.59, 1.12, "sticker", edge=0.10, k=l(2, 1))
        m.mark(sign + "Ambient port")
        mic = pos(101.0, 30.0, -14.1)
        d = V((s * 0.84, 0.5, -0.04)).normalized()
        m.turned(
            mic,
            d,
            l(
                [(-5, 9.6), (1, 10.1), (3, 10.2), (5.1, 9.6), (6.8, 8.4), (7.8, 6.4), (8.5, 3.8)],
                [(-4, 9.7), (3, 10.1), (7, 8.3), (8, 5.0)],
                [(-4, 9.5), (4, 9.6), (7.8, 6.9)],
                [(-4, 9.8), (7, 8.8)],
            ),
            "foam",
            l(20, 12, 9, 6, 4),
        )
        # Rear two-pin audio port, terminated on the boom side only.
        if L < 3:
            m.mark(sign + "Auxiliary jack")
            p = pos(98.6, -29.35, -14.3)
            d = V((s * 0.53, -0.84, -0.06)).normalized()
            # Lift the open port clear of the recessed housing wall.
            p += d * (2.55 if s > 0 else 2.33)
            # The raised triangular landing is swept toward the battery. The
            # round metal connector sits within the rounded inner return.
            if L < 2:
                u, v, _ = basis(d, (0.84, s * 0.53, 0))
                sides = l(24, 14)
                rings = []
                for h, r, flare in [
                    (-4.9, 12.58, 1.0),
                    (2.82, 12.39, 0.94),
                    (3.69, 11.81, 0.91),
                    (3.98, 11.3, 0.84),
                    (4.03, 9.91, 0.12),
                    (3.55, 9.44, 0),
                    (0.1, 8.76, 0),
                ]:
                    row = []
                    for j in range(sides):
                        a = j * 2 * pi / sides
                        c, t = cos(a), sin(a)
                        spread = max(0.0, s * c)
                        w = spread**1.28 * flare
                        r0 = r + flare * (1.42 * abs(t) ** 2 * spread - 0.49 * max(0.0, -s * c))
                        row.append(
                            p + d * (h - w * 2.47) + u * (c * r0 + s * 4.61 * w) + v * (t * r0 - 0.58 * w)
                        )
                    rings.append(row)
                m.skin(
                    rings,
                    "shell",
                    closed=True,
                    fn=lambda p, i, j: (0.1 + 0.24 * j / sides, 0.64 + 0.23 * i / len(rings)),
                )
            m.turned(
                p, d, [(-6, 8.75), (2.0, 9.2), (3.8, 8.7), (4.0, 7.95)], "poly", l(18, 12, 7), cap="inside"
            )
            m.pad(
                p + d * 4.1,
                d,
                (s * 0.84, 0.53, 0),
                9.9,
                13.3,
                2.44,
                2.38,
                "rubber",
                k=l(3, 2, 1),
                edge=0.58,
            )
            if s > 0 and L < 2:
                for a in (-1, 1):
                    q = p + d * 5.52 + (Z - d * d.z).normalized() * (a * 3.0)
                    m.turned(
                        q,
                        d,
                        [(-0.66, 1.62), (0.19, 1.62), (0.35, 1.16), (-0.24, 1.12)],
                        ["rubber", "rubber", "inside", "inside"],
                        l(12, 8),
                        closed=True,
                    )
                    m.rod(q - d * 0.42, q - d * 0.105, 1.19, "inside", l(12, 8))
                    q += V((-0.84, -0.53, 0)) * 2.72
                    m.pad(q, d, Z, 1.48, 1.42, 0.61, 0.18, "inside", k=0)
            if s < 0:
                m.pad(p + d * 6.93, d, (0.84, -0.53, 0), 10.4, 14.0, 6.1, 2.7, "poly", k=l(2, 1, 1))
                if L == 0:
                    m.turned(
                        p + d * 7.0,
                        Z,
                        [(4, 4.0), (8, 4.0), (9.6, 3.45), (11, 3.45), (13.0, 2.75), (15, 2.3)],
                        "rubber",
                        10,
                    )
                    for z in (8.9, 11.4, 13.8):
                        m.rod(
                            p + d * 7.0 + Z * z,
                            p + d * 7.0 + Z * (z + 0.82),
                            4.5 - (z - 8) * 0.23,
                            "poly",
                            9,
                        )
                if L < 2:
                    # Captive jumper between rear jack and boom pivot. No hanging lead.
                    m.pipe(
                        [
                            p + d * 7.0 + Z * 7.0,
                            p + d * 7.0 + Z * 14.0,
                            pos(102, -37, 5),
                            pos(99, -41, 6),
                            pos(96, -43, -4),
                            pos(96, -41, -19),
                            pos(94, -35, -32),
                            pos(91.4, -27, -42),
                            pos(90.6, -16, -49.2),
                            pos(91.6, -3, -52.9),
                            pos(93, 9, -51.6),
                            pos(95, 25, -45),
                            pos(97, 36, -32),
                            pos(90, 43, -18),
                        ],
                        1.52,
                        "rubber",
                        l(8, 5),
                        k=l(2, 1),
                    )
        for a in (-1, 1):
            m.mark(sign + "Slider forks")
            pin = pos(89.4, a * 39.74, 6.7)
            bottom = pos(90.0, a * 39.7, -8.0)
            top = pos(103.7, a * 33.8, 37.0)
            if L < 3:
                m.rod(
                    pos(89.4, a * 35.0, 6.7),
                    pos(89.4, a * 42.97, 6.7),
                    7.74,
                    "poly",
                    l(16, 10, 7),
                    0.55 if L == 0 else 0,
                )
                m.turned(
                    pin,
                    Y * a,
                    l(
                        [(2.8, 5.9), (3.65, 6.0), (4.4, 5.45), (4.92, 4.45), (5.11, 3.0)],
                        [(2.8, 5.9), (4.0, 5.8), (5.0, 4.1)],
                        [(2.82, 5.9), (4.8, 5.55)],
                    ),
                    "shell",
                    l(16, 10, 6),
                )
                m.rod(pin, pos(94.7, a * 39.0, 4.2), 4.35, "poly", l(10, 7, 5))
            if L < 4:
                axis = (top - bottom).normalized()
                m.rod(bottom, top, 3.04, "poly", l(10, 7, 5, 4), 0.41 if L == 0 else 0)
                if L < 2:
                    m.turned(
                        top,
                        axis,
                        [(-7.55, 3.12), (-6.7, 4.17), (-0.65, 4.22), (0.36, 3.62), (0.68, 2.8)],
                        "poly",
                        l(12, 7),
                    )
                    m.rod(bottom - axis * 0.23, bottom + axis * 0.46, 2.0, "inside", 8)
            m.mark(sign + "Upper springs")
            stem = pos(92.0, a * 14.0, 55.6)
            bends = [
                top - axis * 2 if L < 4 else bottom,
                pos(106.1, a * 32.0, 44.0),
                pos(106.4, a * 30.0, 46.0),
                pos(102.0, a * 23.0, 50.4),
                pos(96.0, a * 18.0, 53.8),
                stem,
            ]
            if L > 1:
                bends = [bends[0], bends[1], stem]
            m.pipe(
                bends, 1.37 if L < 4 else 2.4, "spring" if L < 4 else "poly", l(7, 5, 4, 3, 3), k=l(2, 1)
            )
            if L < 2:
                m.rod(stem - Y * a * 4.0, stem + Y * a * 4.6, 2.25, "spring", l(10, 6))
        if L < 3:
            m.pipe(
                [
                    pos(92, -14, 55.6),
                    pos(95, -7, 55.1),
                    pos(96, -4, 61),
                    pos(96, 0, 64.7),
                    pos(96, 4, 61),
                    pos(95, 7, 55.1),
                    pos(92, 14, 55.6),
                ],
                1.25,
                "spring",
                l(7, 5, 4),
                k=l(3, 1),
            )
        m.mark(sign + "Headband interconnect")
        if L < 4:
            m.pipe(
                [
                    pos(90.0, -14.0, 58.0),
                    pos(97.0, -28.0, 62.0),
                    pos(104.5, -49.0, 65.5),
                    pos(106.5, -55.0, 61.0),
                    pos(107.0, -52.0, 54.0),
                    pos(102.0, -39.0, 50.0),
                    pos(96, -23.0, 48.0),
                    pos(92, -18, 45.0),
                ],
                2.2,
                "rubber",
                l(8, 6, 5, 4),
                k=l(2, 1, 1, 1),
            )
            if L < 2:
                m.rod(pos(91, -15.8, 44.0), pos(97.4, -25.0, 49.2), 3.38, "poly", l(10, 7), 0.54)

    ear(-1)
    ear(1)
    m.mark("Crown sleeve")
    across = l(36, 23, 15, 11, 8)
    section = rect(42.0, 8.0, 3.85, l(3, 2, 1, 0, 0))
    ribs = []
    for i in range(across + 1):
        a = pi * (i / across)
        # Cubic crown is broad at the temples and almost flat across the centre.
        point = V((92 * cos(a), -3.1 + 5 * sin(a), 56.2 + 73.2 * sin(a) + 3.6 * sin(2 * a) ** 2))
        normal = V((73.2 * cos(a) + 7.2 * sin(4 * a), 0, 92 * sin(a))).normalized()
        ribs.append(
            [
                point
                - Y * u
                + normal
                * (v + 0.65 * cos(u / 20 * pi * 0.5) + (0.14 * sin(32 * a + u * 0.26) if L < 2 else 0))
                for u, v in section
            ]
        )
    # Local -Y cross normal points along this arc.
    ids = m.skin(ribs, "band", around=steps(ribs[0] + [ribs[0][0]]), swap=True, reverse=False)
    m.cap(ids[0], "poly", back=True)
    m.cap(ids[-1], "poly")
    if L < 2:
        for sign in (-1, 1):
            trim = [r[l(1, 1) if sign < 0 else 2 * (l(3, 2) + 1) + l(1, 1)] for r in ribs]
            m.pipe(trim, 1.72, "band", l(5, 3))
    m.mark("Boom articulation")
    elbow = V((-90, 41.5, -17.4))
    m.rod((-91, 38.7, -3.8), elbow - Z * 2.0, 4.95, "poly", l(14, 10, 6, 5, 4), l(0.6, 0.5, 0))
    if L < 3:
        m.turned(
            elbow, Y, [(-6, 5.65), (5, 5.8), (8, 5.25), (10.4, 4.2), (13.0, 4.1)], "poly", l(14, 10, 7)
        )
        m.rod(elbow - X * 5.85, elbow - X * 3.9, 3.04, "poly", l(12, 8, 5), 0.36)
    # Boom runs below the cheek and then turns inward toward the lips.
    m.mark("Gooseneck")
    path = [
        (-90, 46, -17.4),
        (-89, 57, -19.6),
        (-86, 72, -25.7),
        (-79, 89, -32.7),
        (-68.5, 107.0, -38.4),
        (-55.0, 121.5, -41.3),
        (-41.5, 133.3, -42.3),
        (-30.0, 140.8, -42),
    ]
    if L > 2:
        path = [path[i] for i in [0, 2, 4, 7]]
    m.pipe(path, 3.05, "wire", l(10, 8, 6, 5, 4), k=l(3, 2, 1, 1), swap=True)
    tip = V(path[-1])
    d = V((0.888, 0.457, 0.037)).normalized()
    if L < 3:
        m.turned(
            tip,
            d,
            [(-12.0, 3.21), (-11.2, 3.61), (-0.7, 3.63), (1, 4.54), (3.0, 5.43)],
            "poly",
            l(14, 10, 6),
        )
        if L == 0:
            m.pad(
                tip - d * 6 + V((-0.457, 0.888, 0)) * 3.41,
                (-0.457, 0.888, 0),
                -d,
                10.1,
                3.0,
                0.35,
                0.27,
                "talk",
                edge=0.05,
                k=1,
                flip=False,
            )
    m.mark("Windshield")
    m.turned(
        tip,
        d,
        l(
            [
                (1.0, 4.8),
                (2.2, 8.65),
                (3.4, 9.67),
                (6.5, 9.83),
                (8.1, 8.69),
                (9.0, 7.65),
                (12.0, 7.62),
                (13.0, 9.7),
                (15.0, 10.85),
                (19.0, 11.41),
                (24.0, 11.12),
                (28.0, 10.2),
                (31.5, 7.75),
                (33.4, 4.5),
                (34.0, 1.7),
            ],
            [
                (1.0, 5.0),
                (3.0, 9.3),
                (7.0, 9.6),
                (9.0, 7.85),
                (12.0, 7.85),
                (15.0, 10.9),
                (23.0, 11.3),
                (29.0, 9.6),
                (33.5, 4.4),
            ],
            [(1.0, 5.0), (4.0, 9.0), (10.0, 8.0), (16.0, 11.3), (26.0, 11.1), (33.0, 6.0)],
            [(0, 6.0), (5.0, 9.5), (23.0, 11.3), (32.0, 7.0)],
            [(0.0, 7.6), (18.0, 11.45), (32.0, 9.3)],
        ),
        "foam",
        l(16, 12, 9, 6, 5),
    )
    if L < 2:
        m.rod(tip + d * 8.4, tip + d * 12.3, 8.84, "pad", l(18, 10), l(0.44, 0))
    m.mark("Downlead termination")
    d = V(FIELD_ATTACH["i_cable"][1]).normalized()
    m.turned(
        FIELD_SOCKET,
        d,
        l(
            [
                (-12, 6.0),
                (-9.0, 6.9),
                (-7.0, 7.3),
                (-5.0, 7.25),
                (-4.0, 6.3),
                (-3.6, 4.21),
                (-0.35, 4.08),
                (0.0, 3.67),
            ],
            [(-12.0, 6.0), (-5.0, 6.9), (-3.0, 4.0), (0, 3.7)],
            [(-12, 5.8), (-4.0, 6.1), (0, 3.5)],
        ),
        "rubber",
        l(16, 10, 8, 6, 4),
        cap="inside",
    )
