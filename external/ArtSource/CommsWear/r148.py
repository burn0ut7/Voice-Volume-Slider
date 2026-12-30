"""Single left receiver, cheek contact microphone and captive R-148 manipulator.
CW_R148 is shared by these two meshes only. Units here are millimetres.
"""

RECEIVER = "Headset_R148"
SELECTOR = "PTT_R148"


@contextmanager
def malysh():
    global SIZE, MARGIN, ATLAS, swatches
    old = SIZE, MARGIN, ATLAS, swatches
    SIZE, MARGIN, ATLAS = 1024, 8, "CW_R148"
    swatches = {
        "cover": (0, 0, 464, 720, (88, 85, 47), 128, 0, 0.053),
        "bezel": (464, 0, 392, 392, (32, 32, 27), 88, 0, 0.044),
        "zinc": (856, 0, 168, 194, (134, 133, 120), 140, 199, 0.069),
        "oxide": (856, 194, 168, 198, (89, 84, 61), 113, 182, 0.053),
        "enamel": (464, 392, 560, 328, (88, 84, 48), 128, 0, 0.063),
        "send": (0, 720, 512, 152, (87, 78, 48), 127, 23, 0.064),
        "tone": (0, 872, 280, 152, (87, 78, 48), 127, 23, 0.064),
        "ebonite": (280, 872, 232, 152, (31, 31, 26), 91, 0, 0.05),
        "elastic": (512, 720, 512, 104, (34, 34, 33), 192, 0, 0.14),
        "gasket": (512, 824, 360, 200, (39, 40, 38), 140, 0, 0.074),
        "diaphragm": (872, 824, 152, 200, (16, 16, 16), 186, 0, 0.082),
    }
    try:
        yield
    finally:
        SIZE, MARGIN, ATLAS, swatches = old


def r148_finish(
    name,
    u,
    v,
    X,
    Y,
    rng,
    pores,
    brush,
    waves,
    noise,
    gloss,
    ao,
    dye,
    bump,
    metallic,
    textmask,
    smooth,
    blur,
):
    """Lettering, worn lacquer, cast control legends, ribbed tape, tapped metal."""
    H, W = u.shape
    edge = np.minimum(np.minimum(u, 1 - u) * W, np.minimum(v, 1 - v) * H)
    if name in ("cover", "enamel", "send", "tone"):
        # Broken rolled enamel edge. Occasional bright zinc instead of bare black corners.
        chips = smooth((3.6 + brush * 2.46 + pores * 1.75 + waves * 0.5 - edge) * 0.69)
        dye += chips * 58 + brush * 1.65 + waves * 3.5
        metallic[:] = np.maximum(metallic, chips * 229)
        bump += waves * 0.23 - chips * 0.59
        gloss += brush * 4 - chips * 19
    if name in ("ebonite", "bezel", "gasket"):
        gloss += waves * 6
        dye += brush * 1.3 + waves * 1.6
        bump += waves * 0.26
        # Fine, short rubs from handling. Concentrate them on the exposed rim.
        for i in range(24):
            x0 = rng.uniform(0, W)
            y0 = rng.uniform(0, H)
            a = rng.uniform(-pi, pi)
            x = (X - x0) * cos(a) + (Y - y0) * sin(a)
            y = (Y - y0) * cos(a) - (X - x0) * sin(a)
            m = np.exp(-np.square(x / 9) - np.square(y / 0.48)) * (0.72 + 0.22 * pores)
            dye += m * 17
            bump -= m * 0.38
            gloss += m * 14
    if name in ("zinc", "oxide"):
        blot = smooth((brush * 0.4 + waves * 0.6 - 0.6) * 2)
        dye += noise * 2.1 + brush * 1.5 - blot * 27
        bump += blot * 0.3
        gloss += blot * 22
        metallic -= blot * 56
    if name == "elastic":
        pick = np.cos(X * pi * 0.57 + np.sin(Y * pi / 5.8) * 0.45)
        weft = np.cos(Y * pi * 0.65 + np.sin(X * pi * 0.24) * 1.4)
        fluting = np.cos(Y * 2 * pi / 11 + 0.06 * brush)
        strand = pick * 0.6 + weft * 0.56 + fluting * 0.95
        stitch = np.exp(-(((np.minimum(v, 1 - v) - 0.089) / 0.018) ** 2))
        selvage = stitch * ((X % 14) < 9)
        dye += strand * 8 + selvage * 21
        bump += strand * 0.31 + selvage * 0.78
        ao -= smooth((0.14 - strand) * 0.58) * 32
    if name == "diaphragm":
        pits = np.hypot((X % 9) - 4.5, ((Y + np.floor(X / 9) * 4.5) % 9) - 4.5)
        m = smooth(3.25 - pits)
        dye -= m * 10
        bump -= m * 0.98
        ao -= m * 95
    if name in ("cover", "bezel", "send", "tone"):
        if name == "cover":
            mark = textmask("ПРИ  ЗАГОРАНИИ", 0.064, 0.035, 0.845, 0.047)
            mark += textmask("СМЕНИ  БАТАРЕЮ", 0.086, 0.136, 0.84, 0.052)
            mark += textmask("НАЖАТЬ  ДО  УПОРА", 0.065, 0.231, 0.866, 0.048)

            def line(x1, y1, x2, y2, w=1.9):
                a, b = (x2 - x1) * W, (y2 - y1) * H
                dx, dy = (u - x1) * W, (v - y1) * H
                t = np.clip((a * dx + b * dy) / (a * a + b * b), 0.0, 1.0)
                return smooth(w + 0.86 - np.hypot(dx - a * t, dy - b * t))

            path = [(0.052, 0.104), (0.941, 0.104), (0.941, 0.028)]
            mark += (
                line(0.950, 0.223, 0.077, 0.223)
                + line(0.077, 0.223, 0.044, 0.235)
                + line(0.044, 0.235, 0.044, 0.944)
            )
            mark += (
                line(0.044, 0.944, 0.075, 0.967)
                + line(0.075, 0.967, 0.925, 0.967)
                + line(0.925, 0.967, 0.954, 0.944)
            )
            mark += (
                line(0.954, 0.944, 0.954, 0.34)
                + line(0.954, 0.34, 0.929, 0.32)
                + line(0.929, 0.32, 0.067, 0.32)
            )
            for a, b in zip(path, path[1:]):
                mark += line(*a, *b)
            mark += (
                line(0.066, 0.299, 0.258, 0.299)
                + line(0.066, 0.299, 0.105, 0.289)
                + line(0.066, 0.299, 0.105, 0.309)
            )
            mark += line(0.941, 0.029, 0.926, 0.057) + line(0.941, 0.029, 0.956, 0.057)
            distance = np.hypot((u - 0.5) * 48.0, (0.5 - v) * 78 + 10.8)
            ao -= np.exp(-(((distance - 19.9) / 1.2) ** 2)) * 69
            dye -= np.exp(-(((distance - 19.9) / 0.87) ** 2)) * 17
        elif name == "bezel":
            mark = np.zeros_like(u)

            # Each glyph is tangent to its detent on the outer Bakelite ring.
            def arc(label, angle, space):
                for i, s in enumerate(label):
                    a = radians(angle + space * (i - (len(label) - 1) * 0.5))
                    tx = (u - 0.5) * cos(a) + (v - 0.5) * sin(a)
                    ty = -(u - 0.5) * sin(a) + (v - 0.5) * cos(a) + 0.404
                    mask = _lettering(s, 34, 48)
                    j = np.clip(((ty / 0.081 + 0.5) * 48).astype(int), 0, 47)
                    k = np.clip(((tx / 0.052 + 0.5) * 34).astype(int), 0, 33)
                    mark[:] += mask[j, k] * ((abs(tx) < 0.026) & (abs(ty) < 0.0405))

            arc("ШП", -49, 10)
            arc("ВКЛ", 0, 10)
            arc("ВЫКЛ", 52, 9)
            fading = smooth((np.hypot(u - 0.5, v - 0.5) - 0.43) * 16)
            gloss -= fading * 6
            dye += fading * 2
        elif name == "send":
            mark = textmask("ПЕРЕДАЧА", 0.105, 0.194, 0.814, 0.62)
        else:
            mark = textmask("ТОН", 0.255, 0.206, 0.564, 0.575)
        relief = blur(np.minimum(1.0, mark), 3)
        # Tiny shadow at the base of the raised cast lettering.
        skirt = np.maximum(0, blur(relief, 10) - relief)
        bump += relief * 2.28 - skirt * 0.61
        dye += relief * (9.8 if name == "bezel" else 13.5) - skirt * 41
        ao -= skirt * 135
        gloss -= relief * 14


# The two captive glands sit together on top. The thicker, transmit-lever
# side goes to the radio. Both point up with the inscription upright.
SELECTOR_ATTACH = {
    "i_headset": ((-6.35, 1.55, 40.56), Z),
    "i_radio": ((6.35, 1.55, 40.56), Z),
    "i_key": ((26.30, 1.05, 18.9), Y),
}


def selector(m):
    l, L = m.l, m.lod

    def cover(depth, front, roll, material, legends=False):
        """Die-cast case, slightly wider at the waist, rolled into a fine back lip."""
        edge = l(4, 2, 1, 1, 0)
        cross = [(front - depth, roll), (front - depth + roll, 0), (front - roll, 0), (front, roll)]
        if L == 0 and roll > 0.48:
            cross.insert(1, (front - depth + roll * 0.32, roll * 0.3))
            cross.insert(-1, (front - 0.32 * roll, 0.3 * roll))
        if L > 1:
            cross = [(front - depth, 0), (front, 0)]
        loops = []
        for pos, cut in cross:
            outline = rect(48.8 - cut * 2, 80.0 - cut * 2, 2.14 - cut, edge)
            points = []
            for (a, b), (c, d) in zip(outline, outline[1:] + outline[:1]):
                count = l(8, 5, 3, 2, 1) if abs(d - b) > 60 else l(3, 2, 1)
                for j in range(count):
                    t = j / count
                    x, z = a + (c - a) * t, b + (d - b) * t
                    x *= 1.0 - 0.095 * (z / 40.0) ** 2
                    z *= 1.0 - 0.014 * (x / 24.4) ** 2
                    if front < 0:
                        x *= 1.012
                    points.append(V((-x, pos, z)))
            loops.append(points)
        ids = m.skin(loops, material, around=steps(loops[0] + [loops[0][0]]), flat=L >= 4)
        m.cap(ids[0], material, back=True, st=[(0.5 - p.x / 48.8, 0.5 + p.z / 80.0) for p in loops[0]])
        m.cap(
            ids[-1],
            "cover" if legends else material,
            st=[(0.5 - p.x / (48.8 - 2 * cut), 0.5 + p.z / (80 - 2 * cut)) for p in loops[-1]],
        )

    m.mark("Cast selector housing")
    if L < 2:
        cover(2.22, -8.58, 0.43, "enamel")
        m.pad((0, -8.37, 0), Y, -X, 47.1, 79.1, 0.77, 1.86, "oxide", edge=0.12, k=l(2, 1))
    cover(18.87 if L < 2 else 21.6, 10.8, 0.94, "enamel", True)
    if L < 3:
        m.mark("Lanyard slot")
        m.panel(
            (0, -9.6, 0),
            Y,
            -X,
            [
                (-15, 38),
                (-15, 45.4),
                (-14, 46.4),
                (14, 46.4),
                (15, 45.4),
                (15, 38),
                (12, 38),
                (12, 43.65),
                (-12, 43.65),
                (-12, 38),
            ],
            2.35,
            "enamel",
        )
        if L < 2:
            m.pad((0, -10.6, 0), -Y, X, 43.2, 75.6, 0.73, 2.2, "enamel", edge=0.27)
            for x in (-18.8, 18.8):
                for z in (-34.4, 34.4):
                    m.rod((x, -10.69, z), (x, -11.44, z), 1.94, "oxide", l(12, 8), bevel=0.18)
                    if L == 0:
                        m.pad(
                            (x, -11.42, z),
                            -Y,
                            (0.72, 0, x * 0.036),
                            3.15,
                            0.5,
                            0.22,
                            0.12,
                            "diaphragm",
                            edge=0.08,
                            k=1,
                        )
    m.mark("Flush lead ferrules")
    for key, r in [("i_headset", 3.23), ("i_radio", 3.88)]:
        pt, axis = SELECTOR_ATTACH[key]
        n = l(24, 16, 10, 7, 5)
        if L < 2:
            m.turned(
                pt,
                axis,
                [
                    (-2.0, r + 1.89),
                    (-0.55, r + 1.87),
                    (-0.32, r + 1.6),
                    (-0.31, r + 0.44),
                    (-1.8, r + 0.46),
                ],
                "oxide",
                n,
                closed=True,
            )
        prof = [
            (-2.24, r + 0.85),
            (-0.61, r + 0.97),
            (-0.12, r + 0.71),
            (0, r + 0.43),
            (0, r - 0.03),
            (-0.34, r - 0.23),
            (-1.6, r - 0.28),
        ]
        if L < 2:
            m.turned(pt, axis, prof, "gasket", n, closed=True)
            m.turned(pt, axis, [(-1.94, r), (-0.52, r)], "ebonite", n, cap="diaphragm")
        else:
            m.turned(pt, axis, [(-2.0, r + 1.48), (0, r + 0.46)], "gasket", n, cap="diaphragm")
    m.mark("Rotary mode switch")
    q = V((0, 10.8, -10.8))
    n = l(44, 28, 16, 10, 8)
    rim = [
        (-0.7, 19.3),
        (-0.03, 20.35),
        (0.57, 20.51),
        (1.76, 20.31),
        (2.32, 19.89),
        (2.62, 19.06),
        (2.73, 14.55),
        (2.43, 14.24),
        (1.66, 13.95),
        (1.61, 13.52),
        (-0.75, 13.35),
    ]
    take = l(list(range(len(rim))), [0, 1, 3, 5, 6, 8, 10], [0, 3, 5, 6, 10], [0, 5, 6, 10], [0, 5, 6, 10])
    if L < 3:
        offset = len(m.texture)
        start = len(m.faces)
        m.turned(q, Y, [rim[j] for j in take], "ebonite", n, hint=-X, closed=True)
        # Project the scale on the two front-facing sloped annuli.
        for k, idx in enumerate(take):
            if idx < 3 or idx >= 7:
                continue
            for j in range(n):
                face = start + k * n + j
                m.surface_names[face] = "bezel"
                uv0 = offset + (face - start) * 4
                for i, vi in enumerate(m.faces[face]):
                    p = m.vertices[vi] - q
                    m.texture[uv0 + i] = uv("bezel", 0.5 - p.x / 41.1, 0.5 + p.z / 41.1)
        m.turned(
            q,
            Y,
            [(0.4, 13.69), (2.99, 13.72), (3.56, 13.03)] if L < 2 else [(-0.3, 14.1), (3.48, 13.12)],
            "ebonite",
            n,
        )
    else:
        m.turned(q, Y, [(-0.3, 20.35), (2.83, 20.2)], "ebonite", n, cap="bezel", hint=-X)
    m.pad(q + Y * 5.83, Y, -X, 7.35, 26.1, 6.88, 1.33, "ebonite", edge=0.76, slope=0.49, k=l(3, 2, 1, 0, 0))
    m.mark("Side control apertures")
    if L < 3:
        for sign, z, length in ((1, 18.7, 39.2), (-1, 27.35, 19.75)):
            m.pad(
                (sign * 22.10, 0.95, z),
                sign * X,
                -Z,
                length + 1.59,
                10.93,
                5.31,
                2.18,
                "diaphragm",
                edge=0.37,
                k=l(2, 1, 1),
                warp=lambda u, v: (-0.00145 * (z - u) ** 2),
            )
    m.mark("Key plunger")
    m.pad(
        (25.08, 1.05, 18.9),
        X,
        -Z,
        40.14,
        9.34,
        5.65,
        1.9,
        "oxide",
        edge=0.45,
        face="send",
        k=l(4, 2, 1, 0, 0),
        warp=lambda u, v: -0.00137 * (18.9 - u) ** 2,
    )
    if L < 2:
        m.rod((25.09, 1.25, 37.08), (26.12, 1.25, 37.08), 0.78, "diaphragm", l(10, 7), bevel=0.14)
    if L < 4:
        m.mark("Call tone")
        m.pad(
            (-24.73, 1.08, 28.11),
            -X,
            -Z,
            19.7,
            9.25,
            5.59,
            4.41,
            "oxide",
            edge=0.46,
            face="tone",
            k=l(4, 2, 1, 0),
            warp=lambda u, v: -0.00142 * (28.11 - u) ** 2,
        )
        if L == 0:
            m.rod((-24.09, 1.1, 36.3), (-25.79, 1.1, 36.3), 0.79, "diaphragm", 10, bevel=0.11)
    if L < 3:
        m.mark("Signal jewel")
        o = V((23.36, 0.95, -17.7))
        m.turned(o, X, [(-1.15, 5.2), (1.25, 5.3), (2.37, 4.54)], "oxide", l(22, 12, 8))
        m.turned(
            o,
            X,
            [(1.88, 4.27), (2.32, 4.27), (2.71, 3.82), (2.86, 2.79)]
            if L == 0
            else [(1.99, 4.16), (2.81, 3.87)],
            "ebonite",
            l(24, 12, 8),
        )


EAR_OUT = V((-0.062, 0.415, -0.908)).normalized()
EAR_EXIT = V((-102.2, 17.82, -38.98))
RECEIVER_ATTACH = {"i_cable": (EAR_EXIT, EAR_OUT), "i_band": ((0, 0, 0), Y)}

# Closed path in the worn state. Rise over the brow and the other ear, then
# come down at the nape to hold the contact pad on the cheek.
STRAP_ROUTE = [
    (-107.89, -12.0, 2.65),
    (-107.37, 10.0, 6.45),
    (-102.0, 27.0, 15.7),
    (-85.0, 52.0, 31.8),
    (-69.0, 71.0, 43.5),
    (-51.0, 91.4, 50.0),
    (-28.0, 105.38, 54.2),
    (0.5, 110.45, 56.0),
    (27.0, 106.1, 54.7),
    (52.0, 91.8, 50.7),
    (67.0, 71.2, 47.5),
    (73.9, 41.3, 45.5),
    (76.2, 13.0, 43.5),
    (76.1, -11.0, 38.5),
    (70.4, -38.4, 33.5),
    (56.2, -62.1, 27.0),
    (30.5, -79.2, 20.5),
    (-1.5, -83.0, 14.6),
    (-32.2, -77.8, 9.8),
    (-61.0, -64.2, 5.5),
    (-85.0, -45.6, 3.2),
    (-105.38, -25.9, 2.0),
]


def elastic_band(m):
    l, L = m.l, m.lod
    m.mark("Elastic Crown sleeve")
    path = STRAP_ROUTE
    if L < 2:
        k = l(4, 2)
        line = curve(path[-1:] + path + path[:2], k)[k : -k - 1]
    elif L == 2:
        line = list(map(V, path))
    else:
        line = [
            V(path[i])
            for i in l(
                [],
                [],
                [],
                [0, 2, 4, 5, 7, 9, 10, 12, 14, 16, 17, 19, 21],
                [0, 2, 4, 5, 7, 9, 10, 12, 14, 16, 18, 20, 21],
            )
        ]
    shape = rect(14.2, 1.84, 0.53, 1 if L == 0 else 0)
    rings = []
    for i, p in enumerate(line):
        d = line[(i + 1) % len(line)] - line[i - 1]
        x, y, _ = basis(d, Z)
        rings.append([p + x * u + y * v for u, v in shape])
    # Tile by seam-bounded length so woven ribs remain visible around the curve.
    ids = [list(map(m.vert, r)) for r in rings]
    for i in range(len(line)):
        j = (i + 1) % len(line)
        n = len(shape)
        a = (i % l(11, 6, 3, 2, 2)) / l(11, 6, 3, 2, 2)
        b = a + 1 / l(11, 6, 3, 2, 2)
        for k in range(n):
            h = (k + 1) % n
            u, v = 0.5 + shape[k][0] / 14.2, 0.5 + shape[h][0] / 14.2
            if abs(u - v) < 0.002:
                u, v = 0.02, 0.11
            m.face(
                [ids[i][k], ids[i][h], ids[j][h], ids[j][k]],
                [(a, u), (a, v), (b, v), (b, u)],
                "elastic",
                L > 0,
            )
    if L < 3:
        # Two little oxidised wire adjusters and a doubled length of woven tape.
        def slide(p, d, half):
            x, y, z = basis(d, Z)
            corners = rect(18.1, half * 2, 2.25, l(4, 2, 1))
            rings = []
            for i, (a, b) in enumerate(corners):
                pt = V(p) + x * a + z * b
                c, e = corners[(i + 1) % len(corners)]
                f, g = corners[i - 1]
                u, w, _ = basis(x * (c - f) + z * (e - g), y)
                rings.append(
                    [
                        pt + (u * cos(t * 2 * pi / l(7, 5, 4)) + w * sin(t * 2 * pi / l(7, 5, 4))) * 1.03
                        for t in range(l(7, 5, 4))
                    ]
                )
            m.skin(rings, "oxide", closed=True)
            m.rod(V(p) + x * 9.39 - y * 0.11, V(p) - x * 9.39 - y * 0.11, 1.13, "zinc", l(9, 6, 4))

        a, b = V(path[19]), V(path[20])
        up0, n0, d0 = basis(V(path[20]) - V(path[18]), Z)
        up1, n1, d1 = basis(V(path[21]) - V(path[19]), Z)
        slide(b - n1 * 1.39, d1, 6.83)
        if L < 2:
            slide(a - n0 * 1.33, d0, 5.65)
            # Return over the centre bars and tuck between them and the end
            # rails. The longer rear run is the loaded side of the adjuster.
            ribbon(
                m,
                [
                    a - d0 * 3.39 + n0 * 0.35,
                    a - d0 * 3.28 - n0 * 2.25,
                    a - n0 * 3.59,
                    a + d0 * 3.11 - n0 * 2.86,
                    a + d0 * 5.56 - n0 * 0.28,
                    a + d0 * 8.57 - n0 * 1.76,
                    (a + b) * 0.5 - (n0 + n1) * 1.34,
                    b - d1 * 8.98 - n1 * 1.81,
                    b - d1 * 6.88 - n1 * 0.26,
                    b - d1 * 3.99 - n1 * 2.52,
                    b - n1 * 3.76,
                    b + d1 * 3.26 - n1 * 2.63,
                    b + d1 * 3.67 + n1 * 0.22,
                ],
                Z,
                13.3,
                1.49,
                "elastic",
                k=l(3, 2),
            )


def receiver(m):
    l, L = m.l, m.lod
    ear = V((-95.7, -0.15, 1.8))
    out = V((-0.993, 0.115, -0.022)).normalized()
    n = l(40, 28, 18, 12, 8)
    m.mark("Soft receiver seal")
    pad = [
        (-22.12, 22.91),
        (-22.5, 25.48),
        (-22.07, 28.58),
        (-20.7, 30.65),
        (-18.65, 32.63),
        (-15.61, 34.12),
        (-12.87, 34.56),
        (-10.5, 34.4),
        (-9.87, 34.04),
        (-9.71, 34.33),
        (-6.7, 33.33),
        (-4.7, 31.98),
        (-3.25, 29.72),
        (-2.45, 27.81),
        (-2.4, 22.21),
        (-3.9, 18.93),
        (-7.33, 17.17),
        (-11.99, 16.87),
        (-16.36, 17.52),
        (-19.42, 19.25),
        (-21.3, 20.97),
    ]
    take = l(
        range(len(pad)),
        [0, 2, 4, 6, 7, 10, 12, 14, 16, 17, 18, 19],
        [0, 2, 6, 11, 14, 17, 19],
        [0, 2, 6, 12, 14, 18],
        [0, 2, 6, 12, 17],
    )
    m.turned(ear, out, [pad[i] for i in take], "gasket", n, closed=True)
    m.mark("Single magnetic receiver")
    shell = [
        (-6.3, 22.76),
        (-4.8, 26.83),
        (-2.91, 27.8),
        (-1.07, 27.5),
        (-0.15, 27.24),
        (0.06, 26.16),
        (0.64, 26.27),
        (1.28, 26.74),
        (3.31, 26.34),
        (5.78, 24.9),
        (6.81, 22.27),
        (7.29, 18.85),
        (7.88, 15.1),
        (8.12, 9.14),
    ]
    which = l(range(14), [0, 2, 4, 5, 7, 9, 11, 13], [0, 2, 8, 11, 13], [0, 3, 10, 13], [0, 3, 10, 13])
    m.turned(ear, out, [shell[i] for i in which], "ebonite", n, start="diaphragm")
    if L < 3:
        m.mark("Receiver grille")
        m.turned(
            ear,
            out,
            [(-8.21, 14.96), (-7.79, 15.88), (-5.84, 16.24)],
            "ebonite",
            l(32, 20, 12),
            start="diaphragm",
        )
        if L < 2:
            m.turned(
                ear,
                out,
                [(-8.61, 15.44), (-8.02, 15.91), (-7.86, 14.42), (-8.58, 14.7)],
                "gasket",
                l(32, 20),
                closed=True,
            )
    m.mark("Receiver keeper")
    # Low bridge molded into the outer shell captures the tape.
    m.pad(
        (-109.14, -1.0, 4.51),
        -X,
        (0, -1, -0.18),
        25.5,
        19.1,
        2.12,
        1.52,
        "ebonite",
        edge=0.69,
        k=l(3, 2, 1, 0),
    )
    for h in (-1, 1):
        m.pad(
            (-105.13, -1.0 - h * 1.52, 4.41 + h * 8.27),
            -X,
            (0, -1, -0.18),
            23.22,
            2.62,
            7.61,
            1.4,
            "ebonite",
            edge=0.34,
            k=l(2, 1, 0),
        )
    m.mark("Short cheek arm")
    arm = [
        (-92.6, 20.0, -5.2),
        (-92.0, 29.4, -8.53),
        (-88.89, 36.74, -11.78),
        (-83.76, 45.6, -15.08),
        (-80.34, 52.44, -17.44),
        (-78.9, 58.3, -19.51),
    ]
    if L > 2:
        arm = arm[::2] + arm[-1:]
    pts = curve(arm, l(4, 2, 1))
    loops = []
    for j, p in enumerate(pts):
        a = j / (len(pts) - 1)
        x, y, _ = basis(pts[min(j + 1, len(pts) - 1)] - pts[max(j - 1, 0)], Z)
        w = 14.5 + 5.85 * (1 - a) ** 3 + 1.47 * a
        h = 10.29 + 5.38 * (1 - a) ** 2 + 0.68 * a
        loops.append([p + x * u + y * v for u, v in rect(w, h, 3.3, l(3, 1, 1, 0))])
    ids = m.skin(loops, "gasket", along=steps(pts), flat=L >= 3)
    m.cap(ids[0], "gasket", back=True)
    m.cap(ids[-1], "gasket")
    if L == 0:
        m.pad(
            (-84.07, 45.37, -14.95),
            (0.484, 0.802, -0.339),
            Z,
            16.84,
            11.75,
            1.39,
            3.41,
            "ebonite",
            k=3,
            edge=0.46,
        )
    m.mark("Cheek contact microphone")
    contact = V((-76.42, 63.85, -21.92))
    toward = V((0.968, -0.206, 0.151)).normalized()
    n = l(32, 20, 14, 10, 7)
    housing = [
        (-9.8, 7.96),
        (-9.5, 10.08),
        (-8.55, 11.36),
        (-7.33, 12.28),
        (-5.37, 12.57),
        (1.61, 12.57),
        (3.73, 12.19),
        (4.09, 10.54),
        (4.72, 10.68),
        (5.32, 12.06),
        (8.98, 12.38),
        (10.8, 11.63),
        (11.74, 10.11),
    ]
    which = l(range(13), [0, 2, 4, 6, 7, 9, 11, 12], [0, 3, 6, 10, 12], [0, 3, 10, 12], [0, 3, 12])
    m.turned(contact, toward, [housing[j] for j in which], "ebonite", n, cap="diaphragm")
    if L < 3:
        lip = [(10.96, 10.76), (12.09, 10.74), (13.62, 9.29), (13.83, 7.96), (12.58, 6.79), (10.98, 6.67)]
        if L == 2:
            lip = lip[::2]
        m.turned(contact, toward, lip, "gasket", n, closed=True)
        if L < 2:
            m.turned(contact, toward, [(11.22, 6.72), (12.6, 6.51), (12.86, 5.45)], "gasket", n)
            m.turned(contact, toward, [(12.09, 2.1), (13.21, 1.78)], "oxide", l(16, 10))
            m.turned(contact, toward, [(-10.34, 7.64), (-10.16, 9.06), (-9.21, 9.84)], "gasket", n)
    m.mark("Cable neck and crimp")
    o, d = EAR_EXIT, EAR_OUT
    stem = [
        (-24.5, 5.57),
        (-18.9, 5.83),
        (-13.45, 4.43),
        (-5.1, 4.32),
        (-4.0, 4.04),
        (-0.86, 3.76),
        (0.0, 3.55),
    ]
    course = l(range(7), [0, 1, 2, 3, 5, 6], [0, 2, 6], [0, 6])
    m.turned(o, d, [stem[i] for i in course], "gasket", l(18, 12, 9, 6, 4), cap="diaphragm")
    if L < 3:
        m.turned(
            o,
            d,
            [(-13.31, 4.16), (-12.97, 4.97), (-6.47, 4.96), (-6.02, 4.21)]
            if L == 0
            else [(-13.18, 4.96), (-6.43, 4.92)],
            "zinc",
            l(14, 10, 7),
        )
        if L == 0:
            for dy in (-12.1, -7.29):
                m.turned(
                    o,
                    d,
                    [(dy - 0.42, 4.71), (dy - 0.3, 5.06), (dy + 0.3, 5.06), (dy + 0.4, 4.71)],
                    "oxide",
                    14,
                    closed=True,
                )
    elastic_band(m)
