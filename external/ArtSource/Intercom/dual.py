"""Two-way U-94 variant. Carries the original TP-120 seating dimensions and CW_Comms UVs."""

PATTERN = {
    "i_headset": ((-7.5, 0.0, 46.96), Z),
    "i_radio": ((-11.1, 0.0, -51.4), -Z),
    "i_radio_b": ((3.05, 0.0, -51.4), -Z),
    "i_key": ((20.6, 0.0, 13.6), Y),
    "i_key_b": ((20.6, 0.0, -13.6), Y),
}
TWIN = {k: ((-p[0], p[1], p[2]), d) for k, (p, d) in PATTERN.items()}
MOVING[DUAL] = ("i_key", "i_key_b")


def dual_swatches():
    # UV bounds from the CommsWear atlas, deliberately shared without repainting.
    swatches.clear()
    swatches.update(
        {
            "seal": (704, 0, 768, 352),
            "band": (704, 352, 768, 352),
            "poly": (0, 704, 512, 512),
            "rubber": (512, 704, 480, 420),
            "spring": (992, 704, 480, 320),
            "clip": (1472, 864, 576, 416),
            "slotted": (992, 1378, 288, 288),
            "inside": (384, 1600, 280, 256),
            "pad": (1344, 1280, 128, 320),
            "knurl": (1472, 1470, 576, 266),
            "wire": (0, 1856, 960, 192),
            "blackened": (1280, 1378, 64, 288),
        }
    )


def dual_socket(m):
    """Same lip, bore and seal as CommsWear/switch.py, for 19.84 mm insertion."""
    m.mark("Headset socket")
    p = V(PATTERN["i_headset"][0]) - Z * 29.96
    n = m.l(26, 16, 12, 8, 6)
    shell = [
        (6.48, 10.94),
        (12.35, 11.26),
        (16.62, 11.26),
        (18.12, 11.11),
        (27.89, 11.03),
        (28.61, 10.7),
        (28.95, 10.15),
        (28.95, 9.88),
        (29.74, 9.65),
        (29.96, 9.49),
        (29.96, 4.16),
        (29.8, 3.91),
        (29.0, 3.84),
        (7.7, 3.84),
        (6.48, 3.84),
    ]
    subset = m.l(
        range(15),
        [0, 2, 3, 4, 6, 8, 9, 10, 12, 13, 14],
        [0, 4, 9, 10, 12, 14],
        [0, 4, 9, 10, 14],
        [0, 4, 9, 10, 14],
    )
    r = max(3.84, 3.68 / cos(pi / n))
    m.turned(
        p,
        Z,
        [(shell[i][0], shell[i][1] + (r - 3.84 if i >= 10 else 0)) for i in subset],
        ["inside" if i >= 11 else "pad" if i >= 7 else "poly" for i in subset],
        n,
        closed=True,
    )
    if m.lod < 2:
        m.rod(p + Z * 6.89, p + Z * 7.72, 3.94, "inside", n)
    if not m.lod:
        m.turned(
            p,
            Z,
            [(29.84, 8.53), (30.02, 8.52), (30.04, 8.24), (29.83, 8.21)],
            "inside",
            n,
            closed=True,
        )
        m.turned(
            p,
            Z,
            [(28.83, 9.15), (28.94, 9.96), (29.23, 9.94), (29.32, 9.16)],
            "inside",
            n,
            closed=True,
        )


def dual_boot(m, key):
    m.mark("Primary strain relief" if key == "i_radio" else "Secondary strain relief")
    base = V(PATTERN[key][0]) + Z * 51.4
    n = m.l(16, 10, 8, 6, 5)
    if m.lod >= 2:
        profile = (
            [(28.82, 7.12), (34.32, 7.22), (43.7, 5.37), (51.4, 4.06)]
            if m.lod == 2
            else [(28.79, 7.22), (51.4, 4.21)]
        )
        m.turned(base, -Z, profile, "rubber", n, cap="inside")
        return
    rings = []
    # Alternate webs relieve the two boots on orthogonal sides.
    for h, r, k in [
        (28.5, 6.96, -1),
        (31.5, 7.52, -1),
        (32.15, 7.53, -1),
        (33.41, 7.22, -1),
        (33.77, 7.16, 0),
        (35.77, 6.98, 0),
        (36.18, 6.94, -1),
        (37.65, 6.69, -1),
        (38.18, 6.56, 1),
        (40.12, 6.26, 1),
        (40.48, 6.21, -1),
        (41.95, 5.95, -1),
        (42.29, 5.84, 0),
        (44.38, 5.60, 0),
        (44.72, 5.57, -1),
        (46.34, 5.15, -1),
        (46.67, 5.09, 1),
        (48.4, 4.86, 1),
        (48.74, 4.77, -1),
        (50.74, 4.6, -1),
        (51.4, 4.02, -1),
    ]:
        if m.lod == 1 and h in (31.5, 33.41, 37.65, 41.95, 46.34, 50.74):
            continue
        ring = []
        for i in range(n):
            t = i * 2 * pi / n
            g = abs(sin(t) if k == 0 else cos(t))
            radius = r - min(2.37, r - 3.08) if k >= 0 and g > 0.40 else r
            ring.append(base + V((radius * cos(t), -radius * sin(t), -h)))
        rings.append(ring)
    ids = m.skin(rings, "rubber")
    m.cap(ids[0], "rubber", back=True)
    m.cap(ids[-1], "inside")
    if not m.lod:
        m.turned(
            base,
            -Z,
            [(50.92, 3.43), (51.36, 3.57), (51.43, 3.25), (51.43, 2.76), (51.0, 2.76)],
            "pad",
            14,
            closed=True,
        )


def twin_key(m, key):
    m.mark("Key bezels")
    p = V(PATTERN[key][0]) - X * 20.6
    n = m.l(28, 16, 12, 8, 6)
    if m.lod < 2:
        m.turned(
            p,
            X,
            [
                (6.74, 12.67),
                (9.26, 12.38),
                (10.78, 12.12),
                (11.68, 11.74),
                (12.08, 11.13),
                (12.08, 10.21),
                (12.94, 10.21),
            ]
            if not m.lod
            else [(7.33, 12.49), (11.78, 11.6), (12.97, 10.21)],
            "poly",
            n,
        )
        bezel = [
            (12.81, 10.28),
            (13.29, 10.82),
            (15.76, 10.82),
            (16.25, 10.54),
            (17.21, 9.29),
            (17.44, 8.28),
            (17.43, 7.53),
            (17.12, 7.07),
            (16.65, 6.87),
            (12.93, 6.87),
        ]
        m.turned(
            p,
            X,
            bezel if m.lod == 0 else [bezel[i] for i in (0, 1, 2, 4, 6, 8, 9)],
            "poly",
            n,
            closed=True,
        )
        m.turned(
            p,
            X,
            [(12.85, 7.22), (16.99, 7.22), (17.12, 6.69), (17.01, 6.33), (12.86, 6.31)],
            "pad",
            n,
            closed=True,
        )
        # Raised scallops around the metal retaining collar.
        for i in range(8 if not m.lod else 0):
            a = radians(22.5 + i * 45)
            side = Y * cos(a) + Z * sin(a)
            m.pad(
                p + side * 10.67 + X * 14.57,
                side,
                X,
                2.64,
                1.75,
                0.92,
                0.68,
                "rubber",
                edge=0.29,
                k=1,
            )
    elif m.lod == 2:
        m.turned(
            p,
            X,
            [
                (8.86, 11.38),
                (12.06, 11.38),
                (12.34, 10.52),
                (16.33, 10.52),
                (17.33, 9.11),
                (17.35, 6.43),
                (11.0, 6.43),
            ],
            "poly",
            n,
            closed=True,
        )
        m.rod(p + X * 8.84, p + X * 12.66, 8.37, "inside", n)
    else:
        m.turned(
            p,
            X,
            [(8.77, 11.35), (16.87, 9.97), (17.09, 6.34), (10.0, 6.34)],
            "rubber",
            n,
            closed=True,
        )
        m.rod(p + X * 8.92, p + X * 11.88, 8.22, "inside", n)
    m.mark(key)
    profile = m.l(
        [
            (10.76, 5.45),
            (15.88, 5.95),
            (17.54, 5.95),
            (18.33, 5.81),
            (19.25, 5.03),
            (20.11, 3.52),
            (20.5, 1.94),
            (20.6, 1.01),
        ],
        [(10.73, 5.47), (17.99, 5.97), (19.29, 4.99), (20.28, 2.82), (20.6, 1.59)],
        [(10.73, 5.35), (18.02, 5.87), (20.6, 3.11)],
        [(10.62, 5.14), (18.59, 5.39), (20.60, 2.8)],
    )
    m.turned(p, X, profile, "pad", m.l(22, 16, 10, 7, 6))


def dual_case(m):
    """Two mould halves, a keyed divider, two sealed fasteners and a raised TEY mark."""
    m.mark("Injection moulding")
    k = m.l(6, 4, 2, 1, 0)
    center = -4.54
    base = V((-7.5, 0, 0))
    points = []
    # The top exit is bored through the upper cover, clear of the TP-120 contact.
    for h, b in m.l(
        [
            (-30.84, 2.72),
            (-30.42, 1.28),
            (-29.68, 0.49),
            (-28.01, 0.0),
            (27.57, 0.0),
            (29.5, 0.64),
            (30.48, 1.68),
            (30.86, 2.79),
        ],
        [(-30.84, 2.77), (-29.95, 0.79), (-28.09, 0.0), (27.57, 0.0), (29.36, 0.58), (30.84, 2.66)],
        [(-30.84, 2.4), (-28.09, 0.0), (27.57, 0.0), (30.84, 2.4)],
        [(-30.8, 0.0), (30.84, 0.0)],
    ):
        points.append(
            [V((center + x, y, h)) for x, y in rect(30.6 - b * 2, 23.74 - b * 2, 5.32 - b, k)]
        )
    dirs = [V((v.x + 7.5, v.y, 0)).normalized() for v in points[-1]]
    for h in (points[-1][0].z, 20.0):
        points.append([base + h * Z + v * 5.82 for v in dirs])
    # The last two rings turn down to a recessed floor below the contact tip.
    sides = points[1] + [points[1][0]]
    ids = m.skin(
        points, "poly", around=steps(sides), along=steps([c[0] for c in points]), flat=k == 0
    )
    m.cap(ids[0], "poly", back=True)
    m.cap(ids[-1], "inside")
    if m.lod < 3:
        m.pad((center, 0.0, -3.42), Y, Z, 54.94, 30.68, 0.49, 3.56, "pad", k=m.l(4, 2, 1), edge=0.12)
    # Slight ridge where the two button recesses meet.
    m.mark("Thumb divider")
    profile = [
        (8.82, 20.76, 3.92),
        (11.35, 20.6, 3.47),
        (15.72, 17.66, 2.71),
        (18.3, 13.44, 2.17),
        (19.86, 8.22, 1.72),
        (20.24, 4.78, 1.21),
    ]
    if m.lod == 1:
        profile = [profile[i] for i in (0, 2, 3, 5)]
    if m.lod >= 2:
        profile = [profile[0], profile[2], profile[-1]]
    rings = [
        [V((h, y, z)) for y, z in rect(w, t, t * 0.36, m.l(2, 1, 0, 0, 0))] for h, w, t in profile
    ]
    ids = m.skin(rings, "poly")
    m.cap(ids[0], "poly", back=True)
    m.cap(ids[-1], "poly")
    if m.lod < 3:
        for sign in (-1, 1):
            p = V((-3.02, 11.76, sign * 20.86))
            m.mark("Sealed fasteners")
            m.turned(
                p,
                Y,
                [(-0.16, 3.63), (0.21, 3.75), (0.62, 3.64), (0.88, 3.31)]
                if m.lod < 2
                else [(-0.14, 3.56), (0.8, 3.56)],
                "pad",
                m.l(15, 9, 7),
            )
            if m.lod < 2:
                m.turned(p, Y, [(0.66, 3.15), (1.27, 3.12), (1.43, 2.76)], "poly", m.l(14, 8))
    if m.lod < 2:
        m.mark("Mould legend")

        # Embossed, fictional counterpart. The letters read down the cover.
        def mark(letter, x0, z0, w, h, thick=0.49):
            poly = {
                "T": [
                    (0, 1),
                    (1, 1),
                    (1, 0.77),
                    (0.635, 0.747),
                    (0.635, 0),
                    (0.365, 0),
                    (0.365, 0.747),
                    (0, 0.77),
                ],
                "E": [
                    (0, 1),
                    (1, 1),
                    (1, 0.76),
                    (0.29, 0.76),
                    (0.29, 0.62),
                    (0.86, 0.62),
                    (0.86, 0.39),
                    (0.29, 0.39),
                    (0.29, 0.24),
                    (1, 0.24),
                    (1, 0),
                    (0, 0),
                ],
                "Y": [
                    (0, 1),
                    (0.318, 1),
                    (0.5, 0.655),
                    (0.685, 1),
                    (1, 1),
                    (0.64, 0.419),
                    (0.64, 0),
                    (0.36, 0),
                    (0.36, 0.419),
                ],
            }[letter]
            m.panel(
                (x0, 11.82 + thick / 2, z0),
                Y,
                -Z,
                [(u * w, (0.5 - v) * h) for u, v in poly],
                thick,
                "poly",
            )

        for i, c in enumerate("TEY"):
            mark(c, -2.76, 14.42 - i * 9.86, 9.20, 10.5)
        if not m.lod:
            # Cast secondary legend. Individual strokes are kept in the same mould.
            paths = {
                "H": [[[0, 0], [0, 1]], [[0, 0.5], [0.94, 0.5]], [[0.94, 0], [0.94, 1]]],
                "E": [[[1, 0], [0, 0], [0, 1], [1, 1]], [[0, 0.5], [0.83, 0.5]]],
                "A": [[[0, 0], [0.44, 1], [0.56, 1], [1, 0]], [[0.17, 0.38], [0.83, 0.38]]],
                "D": [[[0, 0], [0, 1], [0.62, 1], [1, 0.8], [1, 0.2], [0.62, 0], [0, 0]]],
                "S": [
                    [
                        [1, 0.89],
                        [0.77, 1],
                        [0.21, 1],
                        [0, 0.86],
                        [0, 0.64],
                        [0.22, 0.53],
                        [0.83, 0.46],
                        [1, 0.35],
                        [1, 0.14],
                        [0.76, 0],
                        [0.21, 0],
                        [0, 0.1],
                    ]
                ],
                "T": [[[0, 1], [1, 1]], [[0.5, 1], [0.5, 0]]],
            }
            for j, letter in enumerate("HEADSETS"):
                for coords in paths[letter]:
                    for i, ((u, v), (u1, v1)) in enumerate(zip(coords, coords[1:])):
                        a = V((-13.66 + v * 3.41, 11.959, 16.92 - j * 4.42 - u * 2.46))
                        b = V((-13.66 + v1 * 3.41, 11.959, 16.92 - j * 4.42 - u1 * 2.46))
                        m.rod(
                            a - (b - a).normalized() * 0.13,
                            b + (b - a).normalized() * 0.13,
                            0.271,
                            "poly",
                            5,
                        )


def dual_clip(m):
    m.mark("Blackened spring clip")
    l = m.l
    n = l(16, 10, 7, 5, 4)
    # Spring-steel rear clip. Pivot is horizontal, with the jaws toward the boots.
    p = V((-4.6, -18.32, 4.62))
    mat = "pad"
    if m.lod < 3:
        m.pad((-4.6, -12.32, -0.48), -Y, X, 20.06, 45.42, 1.54, 1.84, mat, k=l(3, 2, 1), edge=0.27)
        for s in (-1, 1):
            m.panel(
                p + X * s * 8.46,
                X,
                Y,
                [(6.29, -10.08), (-1.68, -2.87), (-2.9, 0.0), (-1.9, 2.7), (6.31, 7.95)],
                1.18,
                mat,
            )
            m.panel(
                p + X * s * 9.62,
                X,
                Y,
                [
                    (-4.69, -12.75),
                    (0.71, -2.79),
                    (2.51, -1.42),
                    (2.62, 1.03),
                    (2.07, 2.68),
                    (-9.25, 11.14),
                ],
                1.04,
                mat,
            )
        m.rod(p - X * 11.21, p + X * 11.21, 1.75, "spring", n, l(0.32, 0.2, 0))
        if m.lod == 0:
            path = [
                p + V((-6.35 + i * 0.199, 3.03 * cos(i * pi * 0.25), 3.03 * sin(i * pi * 0.25)))
                for i in range(65)
            ]
            m.pipe(path, 0.733, "blackened", 5)
            m.rod(path[0], path[0] + V((0.0, 3.24, -12.12)), 0.68, mat, 7)
            m.rod(path[-1], path[-1] + V((0.0, -10.44, 8.42)), 0.68, mat, 7)
        else:
            m.rod(p - X * 6.45, p + X * 6.45, 3.53, mat, n)
    else:
        m.pad((-4.6, -16.91, -1.52), -Y, X, 15.3, 17.1, 12.88, 0, mat, k=0)
    outside = V((0, -0.975, -0.223)).normalized()
    m.pad(
        (-4.6, -24.42, -1.04), outside, X, 20.44, 50.8, 1.62, 1.97, mat, k=l(3, 2, 1, 0, 0), edge=0.33
    )
    if m.lod < 3:
        m.pad((-4.6, -15.54, -22.48), Y, X, 20.13, 3.05, 7.39, 0.54, mat, k=l(2, 1, 1), edge=0.16)
        teeth = [(-9.9, 2.29), (9.9, 2.29)]
        teeth += [
            (9.9 - 19.8 * i / 14, (-0.94 if i % 2 else -2.34) + 0.004 * (i - 7) ** 2)
            for i in range(15)
        ]
        m.panel((-4.6, -16.69, -24.12), Z, X, teeth, 1.59, mat)
        if m.lod < 2:
            for i in range(4):
                h = 13.97 + 2.31 * i
                m.pad(
                    V((-4.6, -24.42, -1.04)) + outside * 1.017 + outside.cross(X) * h,
                    outside,
                    X,
                    16.3,
                    1.16,
                    0.84,
                    0.51,
                    mat,
                    k=l(1, 0),
                    edge=0.18,
                )
    else:
        m.pad((-4.6, -15.38, -22.48), Y, X, 20.13, 3.65, 8.77, 0, mat, k=0)


def dual(m):
    dual_case(m)
    dual_socket(m)
    for lead in ("i_radio", "i_radio_b"):
        dual_boot(m, lead)
    for key in MOVING[DUAL]:
        twin_key(m, key)
    dual_clip(m)
    # Turn the reference casting over to the right-key version. Mould legends
    # run down the finished face, with the top of every letter at viewer right.
    for p in m.vertices:
        p.x = -p.x
    offset = 0
    for i, face in enumerate(m.faces):
        m.faces[i] = face[::-1]
        count = len(face)
        m.texture[offset : offset + count] = m.texture[offset : offset + count][::-1]
        offset += count
