"""Nexis U-94A/U and TP-120 in vertical service orientation.
Local Z is up in Blender. After FBX conversion this becomes the game's Y axis.
The switch is read with its female jack to the right, hence U is Z and V is X.
"""

KEY = "PTT_U94"
PLUG = "Plug_TP120"
BARREL = -16.12
KEY_ATTACH = {
    "i_headset": ((BARREL, 0, 29.96), Z),
    "i_radio": ((BARREL, 0, -60.9), -Z),
    "i_key": ((27.38, 0, 0), Y),
}
PLUG_ATTACH = {
    "i_headset": ((0, 0, 0), -Z),
    "i_cable": ((0, 0, 46.7), Z),
}


def switch(m):
    l, L = m.l, m.lod
    # Reference dimensions across the button, barrel and clip were 2 5/32,
    # 2 23/64 and 1 5/8 inches. A working mould split runs along the centre.
    a = V((BARREL, 0, 0))
    m.mark("Inline jack and moulded boot seat")
    n = l(32, 24, 12, 8, 6)
    # Recessed barrel with 21 mm of clear insertion depth.
    shell = [
        (-29.97, 7.05),
        (-29.61, 8.34),
        (-28.86, 8.85),
        (-20.55, 11.09),
        (-17.7, 11.26),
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
        (-29.97, 3.84),
    ]
    choose = l(
        range(18),
        [0, 2, 3, 6, 7, 9, 11, 12, 13, 15, 16, 17],
        [0, 3, 7, 12, 13, 15, 17],
        [0, 3, 7, 12, 13, 17],
        [0, 3, 7, 12, 13, 17],
    )
    # Preserve clear bore across flats even on the coarse six-sided outline.
    open_r = max(3.84, 3.68 / cos(pi / n))
    profile = [(shell[i][0], shell[i][1] + (open_r - 3.84 if i >= 13 else 0)) for i in choose]
    mats = ["inside" if i >= 14 else "pad" if i >= 10 else "poly" for i in choose]
    m.turned(a, Z, profile, mats, n, closed=True)
    if L < 2:
        m.rod(a + Z * 6.92, a + Z * 7.72, 3.94, "inside", n)
        if L == 0:
            m.turned(
                a, Z, [(29.84, 8.53), (30.02, 8.52), (30.04, 8.24), (29.83, 8.21)], "inside", n, closed=True
            )
        if L == 0:
            m.turned(
                a, Z, [(28.83, 9.15), (28.94, 9.96), (29.23, 9.94), (29.32, 9.16)], "inside", n, closed=True
            )
    m.mark("Split injection housing")
    # Back and central web stop short of the front so the screws have actual wells.
    m.pad((5.21, -1.8, 0), Y, Z, 30.14, 33.6, 19.5, 2.1, "poly", edge=1.25, k=l(3, 2, 1, 1, 0))
    if L < 3:
        m.pad((5.25, 0.15, 0), Y, Z, 30.32, 33.69, 0.46, 2.15, "poly", edge=0.14, k=l(2, 1, 1))
    if L < 2:
        # Counterbore cut-outs open onto the side of the block.
        loops = []
        for f, b in [(7.14, 0), (10.65, 0), (11.37, 0.29), (11.76, 1.05)]:
            col = []
            for sign in (-1, 1):
                wall = 15.07 - b
                top = 22.06 - b
                points = [
                    (0, top),
                    (wall - 2, top),
                    (wall - 0.69, top - 0.38),
                    (wall - 0.16, top - 1.02),
                    (wall, top - 2.0),
                    (wall, 1.73),
                    (wall - 0.2, 1.03),
                    (wall - 0.84, 0.58),
                ]
                p0 = (12.7, -3.5)
                p1 = (7.66, -7.14)
                radius = 4.06 + b * 0.33
                da = math.atan2(5.04, -3.64)
                for i in range(l(5, 3)):
                    t = pi / 2 + (da - pi / 2) * i / l(5, 3)
                    points.append((p0[0] + radius * cos(t), p0[1] + radius * sin(t)))
                for i in range(l(13, 7)):
                    t = da + pi * i / l(12, 6)
                    points.append((p1[0] + radius * cos(t), p1[1] + radius * sin(t)))
                points.extend([(13.32, -8.13 - b * 0.29), (wall, -8.28 - b * 0.32), (wall, -12.35)])
                if sign > 0:
                    points = points[::-1]
                if sign > 0:
                    points = points[:-1]
                col.extend([(u * sign, v) for u, v in points])
            if sum(u * t - v * s for (u, v), (s, t) in zip(col, col[1:] + col[:1])) < 0:
                col.reverse()
            loops.append([V((v, f, u)) for u, v in col])
        cut = next(i for i, p in enumerate(loops[0]) if abs(p.x + 12.35) < 0.0001 and p.z < 0)
        assert abs(loops[0][cut + 1].x + 12.35) < 0.0001
        ids = m.skin(loops, "poly", around=steps(loops[0] + loops[0][:1]), open_at=cut)

        def projection(point):
            return (0.5 + point.z / 32, (point.x + 27) / 47.0)

        for side in (0, -1):
            p = [V((q.z, q.x, 0)) for q in loops[side]]
            triangles = tessellate_polygon([p])
            for tri in triangles:
                face = tri if side else tri[::-1]
                m.face(
                    [ids[side][j] for j in face],
                    [projection(loops[side][j]) for j in face],
                    "jack" if side else "poly",
                    flat=True,
                )
        # Continue the last flat edge tangentially onto the barrel. All markings
        # share one projected chart and do not sit on separate decal planes.
        edge = []
        # The round side follows the barrel's exact longitude samples. Turning
        # the bevel radially avoids a sawtooth split at the jack's end collars.
        samples = [-i * 2 * pi / n for i in range(n // 4 - 2, -1, -1)]
        for j, t in enumerate(samples):
            radial = V((sin(t), cos(t), 0))
            p = V((BARREL, 0.0, 0.0)) + radial * (11.26 + min(0.49, 0.14 + j * 0.18))
            edge.append(
                [
                    p + radial * q + Z * z
                    for q, z in [
                        (-0.91, -15.07),
                        (-0.21, -14.78),
                        (0.0, -14.02),
                        (0.0, 14.02),
                        (-0.21, 14.78),
                        (-0.91, 15.07),
                        (-3.2, 15.07),
                        (-3.2, -15.07),
                    ]
                ]
            )
        for x, y in [(-14.12, 11.758)]:
            edge.append(
                [
                    V((x, y - 0.91, -15.07)),
                    V((x, y - 0.21, -14.78)),
                    V((x, y, -14.02)),
                    V((x, y, 14.02)),
                    V((x, y - 0.21, 14.78)),
                    V((x, y - 0.91, 15.07)),
                    V((x, y - 3.2, 15.07)),
                    V((x, y - 3.2, -15.07)),
                ]
            )
        seam = [
            ids[j][cut + i] for j, i in ((1, 0), (2, 0), (3, 0), (3, 1), (2, 1), (1, 1), (0, 1), (0, 0))
        ]
        edge.append([m.vertices[i] for i in seam])
        rings = m.skin(
            edge,
            "jack",
            end_indices=seam,
            fn=lambda point, a, b: projection(point)
            if b in (1, 2, 3, 4)
            else ([0.01, 0, 0, 0, 0, 0.99, 0.94, 0.06, 0.01][b], (point.x + 27) / 47.0),
        )
        m.cap(rings[0], "poly", back=True)
    else:
        m.pad((3.1, 9.35, 0), Y, Z, 30.12, 37.89, 4.59, 1.85, "poly", edge=0.84, k=l(1, 1, 1, 0))
    m.mark("Switch and bezel")
    m.turned(
        (0, 0, 0),
        X,
        l(
            [(21.2, 6.01), (22.19, 6.44), (22.6, 6.34), (22.99, 5.84), (22.99, 5.14), (22.71, 4.93)],
            [(21.6, 6.4), (22.75, 6.35), (22.89, 5.23)],
            [(21.5, 6.2), (23.0, 6.2)],
        ),
        "pad",
        l(22, 16, 10, 6, 5),
        cap="inside",
    )
    m.mark("Key plunger")
    m.turned(
        (0, 0, 0),
        X,
        l(
            [(22.32, 4.49), (26.74, 4.49), (27.15, 4.44), (27.38, 4.04)],
            [(22.32, 4.48), (26.99, 4.48), (27.38, 4.05)],
            [(22.32, 4.48), (27.38, 4.48)],
        ),
        "pad",
        l(24, 16, 10, 7, 5),
    )
    m.mark("Switch and bezel")
    if L == 0:
        for z in (-11.6, 11.6):
            for y in (-2.8, 2.8):
                m.rod((21.77, y, z), (22.11, y, z), 0.46, "inside", 7)
    if L < 3:
        m.mark("Grip ridges")
        for x in (18.23, 13.78, 9.26, 4.82):
            m.pad((x, 11.77, 0), Y, Z, 23.27, 1.79, 1.34, 0.84, "poly", edge=0.54, k=l(2, 1, 0))
        m.mark("Pairs of slotted screws")
        for sign in (-1, 1):
            for i, (u, v) in enumerate(((12.7, -3.5), (7.66, -7.14))):
                pos = V((v, 0, u * sign))
                if L < 2:
                    m.rod(pos + Y * 7.81, pos + Y * 8.58, 2.71, "inside", l(16, 10))
                # Screw slots are normal relief and occlusion on the cap.
                end = l(10.34, 10.34, 11.97) if i else l(10.02, 10.02, 11.98)
                m.turned(
                    pos,
                    Y,
                    l(
                        [(8.27, 2.18), (end - 0.62, 2.18), (end - 0.31, 2.11), (end, 1.89)],
                        [(8.0, 2.22), (end - 0.3, 2.2), (end, 1.95)],
                        [(10.55, 2.2), (end, 2.12)],
                    ),
                    "spring",
                    l(16, 10, 7),
                    cap="slotted",
                    hint=(0.35 + sign * 0.92, -0.01, 1.0 - i * 0.74),
                )
    m.mark("Strain relief")
    # Orthogonal cuts alternate. Leave a round core where the moving lead starts.
    if L < 2:
        zs = [(29.5, 6.41, -1), (30.34, 7.18, -1), (33.3, 7.12, -1), (36.5, 5.67, -1)]
        for i in range(5):
            z = 38.23 + 4.39 * i
            r = 5.65 - 0.264 * i
            zs.extend(
                [
                    (z, r, -1),
                    (z + 0.36, r - 0.04, i % 2),
                    (z + 1.82, r - 0.12, i % 2),
                    (z + 2.14, r - 0.15, -1),
                ]
            )
        zs.extend([(60.28, 4.11, -1), (60.9, 3.62, -1)])
        # The mould has alternating side relief cuts and solid connecting webs.
        sides = l(16, 10)
        loops = []
        for z, r, slit in zs:
            ring = []
            for j in range(sides):
                t = 2 * pi * j / sides
                g = abs(cos(t) if slit == 1 else sin(t))
                q = r - (1.71 if slit != -1 and g > 0.45 else 0.0)
                ring.append(a + V((cos(t) * q, -sin(t) * q, -z)))
            loops.append(ring)
        ids = m.skin(loops, "rubber")
        m.cap(ids[0], "rubber", back=True)
        m.cap(ids[-1], "inside")
    else:
        m.turned(a, -Z, [(29.5, 7.1), (34.0, 7.15), (37.0, 5.63), (60.9, 3.85)], "rubber", l(10, 7, 6))
    m.mark("Spring clip")
    # Two formed plates. The top lever slopes away from the body to open the jaw.
    if L < 3:
        m.pad((-1.21, -11.79, 0), Y, Z, 20.12, 40.4, 1.37, 0.95, "clip", edge=0.26, k=l(2, 1, 0))
        m.pad((-21.1, -17.72, 0), X, Z, 20.14, 12.33, 1.18, 0.62, "clip", edge=0.18, k=l(2, 1, 0))
    lever = V((1.86, -27.04, 0))
    outside = V((-0.113, -0.9936, 0)).normalized()
    m.pad(lever, outside, Z, 20.2, 40.45, 1.49, 1.04, "clip", edge=l(0.24, 0.18, 0), k=l(2, 1, 0))
    if L < 2:
        m.pad(
            lever + outside * 0.77,
            outside,
            X,
            27.6,
            8.8,
            0.115,
            0.91,
            "clip",
            edge=0.03,
            k=l(2, 1),
            face="inline",
        )
    if L < 3:
        for s in (-1, 1):
            # Flanged cheeks and a pinned spring boss.
            m.panel(
                (0, 0, s * 9.53),
                Z,
                X,
                [(-9, -26), (-7, -22.4), (-2.2, -16.75), (1.42, -15.5), (4.34, -16.51), (12.25, -27.88)],
                0.92,
                "clip",
            )
            m.panel(
                (0, 0, s * 8.44),
                Z,
                X,
                [(-6, -12.45), (-1, -21.3), (1.4, -22.3), (4.3, -20.6), (8.4, -12.43)],
                1.03,
                "spring",
            )
        m.rod((1.6, -18.8, -10.68), (1.6, -18.8, 10.68), 1.82, "spring", l(14, 10, 6), l(0.22, 0))
        if L == 0:
            turns = [
                (1.6 + 3.06 * cos(i * 2 * pi / 9), -18.8 + 3.06 * sin(i * 2 * pi / 9), -6.7 + i * 0.161)
                for i in range(84)
            ]
            m.pipe(turns, 0.69, "spring", 5)
            for s in (-1, 1):
                m.rod((1.6, -18.8, s * 6.6), (-10, -17 + s * 4, s * 6.6), 0.66, "spring", 6)
        elif L == 1:
            m.rod((1.6, -18.8, -6.86), (1.6, -18.8, 6.86), 3.51, "spring", 10)
    if L < 2:
        m.pad((-20.24, -23.42, 0), Y, Z, 20.04, 2.51, 1.14, 0.36, "clip", k=1, edge=0.09)
        edge = [(-9.92, -25.85), (9.92, -25.85)]
        for i in range(15):
            edge.append((9.92 - i * 19.84 / 14, -24.54 if i % 2 else -23.15))
        m.panel((-18.79, 0, 0), -X, Z, edge, 1.23, "clip")
        m.pad((-17.74, -24.71, 0), -Y, Z, 20.12, 3.45, 1.15, 0.33, "clip", k=1, edge=0.16)
    else:
        m.pad((-16.84, -17.53, 0), X, Z, 20.0, 17.66, 2.24, 0.6, "clip", k=0)


def plug(m):
    l, L = m.l, m.lod
    # Datum at the face. Positions converted from the TP-120 sectional drawing.
    m.mark("Four conductor stack")
    if L < 3:
        # Tinned contact lands separated by recessed insulators.
        shoulders = [0.0, 0.186 * 25.4, 0.326 * 25.4, 0.437 * 25.4]
        ends = [0.227 * 25.4, 0.363 * 25.4, 0.472 * 25.4, 0.761 * 25.4]
        contour = [(-0.12, 3.55)]
        mats = []

        def seg(z, r, mat="contacts"):
            contour.append((z, r))
            mats.append(mat)

        for i in range(3):
            x = shoulders[i + 1]
            if L == 0:
                seg(x - 0.085, 3.565)
            seg(x, 3.49)
            seg(ends[i], 3.49, "pad")
            if L == 0:
                seg(ends[i] + 0.085, 3.565)
        for z, r in [
            (13.43, 3.55),
            (13.78, 3.45),
            (14.29, 2.96),
            (14.9, 2.57),
            (15.51, 2.42),
            (16.16, 2.62),
            (16.73, 2.98),
            (17.67, 3.17),
            (18.52, 2.96),
            (19.13, 2.28),
            (19.63, 1.31),
            (19.84, 0.48),
        ]:
            if L < 2 or z in (13.43, 14.9, 17.67, 19.84):
                seg(z, r)
        m.turned((0, 0, 0), -Z, contour, mats, l(20, 12, 8))
    else:
        m.turned(
            (0, 0, 0), -Z, [(-0.1, 3.55), (14.0, 3.55), (17.0, 2.77), (19.84, 2.0)], "contacts", l(6, 5)
        )
    m.mark("Moulded handle")
    # Exterior overmould and ribbed relief as fitted to the single downlead.
    grip = l(
        [
            (0, 5.92),
            (0.22, 6.31),
            (0.61, 6.48),
            (2.1, 6.48),
            (10.2, 6.41),
            (19.9, 6.25),
            (22.7, 6.37),
            (24.7, 6.02),
            (27.1, 5.32),
            (28.57, 5.24),
        ],
        [(0.0, 6.25), (0.54, 6.5), (21.0, 6.5), (25.0, 6.05), (28.57, 5.23)],
        [(0.0, 6.46), (22.0, 6.46), (28.57, 5.24)],
    )
    m.turned((0, 0, 0), Z, grip, "rubber", l(22, 14, 10, 8, 5))
    if L < 2:
        m.pad((0, 6.28, 14.8), Y, Z, 9.9, 3.96, 0.36, 0.77, "rubber", edge=0.1, k=2, face="logo")
    m.mark("Cable collet")
    relief = [(28.1, 5.1)]
    if L < 2:
        for i in range(5):
            z, r = 28.74 + 3.18 * i, 5.22 - i * 0.34
            relief.extend(
                [
                    (z, r),
                    (z + 0.22, r - 1.08),
                    (z + 1.18, r - 1.16),
                    (z + 1.41, r - 0.18),
                    (z + 3.11, r - 0.33),
                ]
            )
    relief.extend([(46.33, 3.34), (46.7, 3.12)])
    m.turned((0, 0, 0), Z, relief, "rubber", l(14, 10, 8, 6, 5), cap="inside")
