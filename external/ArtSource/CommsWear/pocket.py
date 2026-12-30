"""Open-top 72 x 43 mm (clear) short radio pocket.
A rounded, continuous fabric bag, separate PALS tapes, binding, and mounting straps.
"""

from contextlib import contextmanager

POCKET = "Pocket_Field"
WEB = "CW_Webbing"


@contextmanager
def textiles():
    global SIZE, MARGIN, ATLAS, swatches
    old = (SIZE, MARGIN, ATLAS, swatches)
    SIZE, MARGIN, ATLAS = 1024, 7, WEB
    swatches = {
        "bag": (0, 0, 1024, 468, (77, 81, 56), 0.24),
        "tape": (0, 468, 1024, 144, (83, 87, 63), 0.27),
        "rim": (0, 612, 1024, 76, (76, 78, 51), 0.28),
        "loop": (0, 688, 132, 336, (84, 88, 64), 0.24),
        "inset": (132, 688, 592, 336, (60, 64, 46), 0.19),
        "piping": (724, 688, 152, 336, (73, 74, 51), 0.24),
        "stud": (876, 688, 148, 172, (66, 60, 51), 0.063),
        "hole": (876, 860, 148, 164, (22, 22, 19), 0.06),
    }
    try:
        yield
    finally:
        SIZE, MARGIN, ATLAS, swatches = old


def weft(key, row, seed):
    x, y, w, h, col, amp = row
    inset = MARGIN
    w -= 2 * inset
    h -= 2 * inset
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:h, 0:w].astype("f")
    u, v = xx / (w - 1), yy / (h - 1)
    noise = rng.standard_normal((h, w)).astype("f")
    cloud = _grain(rng, h, w, 39)
    tuft = _grain(rng, h, w, 2)
    haze = _grain(rng, h, w, 11)
    wave = np.sin
    tau = 2 * pi

    def pulse(a, rate, shift=0):
        return np.cos((a + shift) * tau / rate)

    def notch(field, mean, sigma):
        return np.exp(-(((field - mean) / sigma) ** 2))

    thread = key not in ("stud", "hole")
    base = 179 if thread else 109
    metal = np.full_like(u, 0 if thread else 202)
    rough = base + noise * 4 + tuft * 5 + cloud * 6
    occlusion = np.full_like(u, 252.0)
    light = cloud * 2.1 + noise * 2.3 + haze * 1.7 + tuft * 1.75
    bump = noise * amp * 0.53 + cloud * 0.7 + tuft * amp * 0.26
    if key == "stud":
        r = np.hypot(u - 0.5, v - 0.5)
        light += notch(r, 0.441, 0.039) * (haze * 12 + 35)
        rough += notch(r, 0.441, 0.05) * 15 + tuft * 4.0
        bump += notch(r, 0.452, 0.021) * 0.47
    if thread:
        # Alternating warp and weft, with longitudinal ribs in the load-bearing tapes.
        a, b = (yy, xx) if key in ("loop", "piping") else (xx, yy)
        rib = key not in ("bag", "inset")
        twill = pulse(a, 4.2 if rib else 3.6, tuft * 0.075 + 0.38 * wave(b * tau / 6))
        cross = pulse(b, 3.1 if rib else 3.6, tuft * 0.064 + 0.44 * wave(a * tau / 7))
        ridge = (twill * 0.68 + cross * 0.44) + np.minimum(twill, cross) * 0.26
        if rib:
            ridge = ridge + 0.56 * pulse(a, 10.1, haze * 0.084)
        light += ridge * 9.3 + tuft * 1.75
        rough += ridge * 4.2
        bump += ridge * amp
        occlusion += np.minimum(ridge, 0) * 16
        # Sun-faded bound edges and a few long displaced threads.
        if key in ("loop", "piping"):
            sel = np.minimum(xx, w - 1 - xx)
        else:
            sel = np.minimum(yy, h - 1 - yy)
        light += np.exp(-sel / 6.1) * (9 + haze * 3)
        bump += 0.56 * notch(sel, 4.2, 3.2)

        def stitch(dx, along, period, weight=1):
            groove = notch(dx, 0.0, 1.72)
            progress = along % period
            cord = notch(dx, 0.2, 0.89) * np.clip(
                1.66 - np.abs(progress - period * 0.5) / (0.34 * period), 0, 1
            )
            return (cord * 1.13 - groove * 0.45) * weight, (cord * 59 - groove * 21) * weight

        def sew(dx, along, period, weight=1):
            h, d = stitch(dx + 0.17 * haze, along, period, weight)
            bump[:] += h
            light[:] += d

        if key == "bag":
            sew(np.minimum(yy, h - yy) - 14, xx, 12)
            for start in (0.009, 0.326, 0.501, 0.825):
                sew((u - start) * w, yy, 12, 0.91)
            # Folded corner tension, never used for bulk shaping.
            for off in (0.003, 0.32, 0.50, 0.825):
                tip = (u - off) * w
                ridge = notch(tip, 0, 13) * np.sin(yy * 0.068 + tip * 0.26 + cloud * 0.6)
                bump += ridge * 1.5
                light += ridge * 6
            for line in (0.196, 0.421, 0.689, 0.925):
                occlusion -= notch(v, line, 0.031) * 31
        elif key == "tape":
            sew(sel - 8, xx, 12, 0.91)
            for x in (0.0, 0.166, 0.33, 0.5, 0.665, 0.835, 1.0):
                # Bar-tacks clamp the centre of each channel and the two corners.
                dx = (u - x) * w
                sew(dx - 2.6, yy, 9)
                sew(dx + 2.6, yy, 9, 0.79)
                sew(dx + 2.61 * wave(yy * 0.81), yy, 9, 0.73)
                light -= notch(dx, 0, 4.5) * 11
                bump -= notch(dx, 0, 6.7) * 1.42
        elif key == "rim":
            sew(yy - 15.0, xx, 13)
            sew(yy - 44.0, xx, 13, 0.79)
        elif key == "loop":
            sew(sel - 8, yy, 12)
            for i in (12, 26, h - 8, h - 52):
                sew(yy - i, xx, 11, 0.91)
        elif key == "piping":
            sew(xx - w * 0.23, yy, 9, 1.2)
            sew(xx - w * 0.72, yy, 9, 1.3)
        elif key == "inset":
            light -= v * 23.0
            occlusion -= v * 41.0

    def u8(a):
        return np.clip(np.rint(a), 0, 255).astype("B")

    def pad(a):
        return np.pad(a, ((inset, inset), (inset, inset), (0, 0)), mode="edge")

    gy, gx = np.gradient(
        (bump * 4 + np.roll(bump, 1, 0) + np.roll(bump, -1, 0) + np.roll(bump, 1, 1) + np.roll(bump, -1, 1))
        / 8
    )
    n = 127.4 / np.sqrt(1 + gx * gx + gy * gy)
    base = np.array(col, dtype="f") + light[:, :, None]
    return pad(u8(np.dstack((base, rough)))), pad(
        u8(np.dstack((127.5 - gx * n, 127.5 - gy * n, metal, occlusion)))
    )


def paint_webbing():
    bcr = np.zeros((SIZE, SIZE, 4), dtype="B")
    nmo = np.zeros_like(bcr)
    for i, (key, row) in enumerate(swatches.items()):
        x, y, w, h = row[:4]
        dst = np.s_[y : y + h, x : x + w]
        bcr[dst], nmo[dst] = weft(key, row, 8400 + i)
    assert bcr[:, :, 3].min() > 1
    for mode, a in (("BCR", bcr), ("NMO", nmo)):
        _save_rgba(DATA / f"{ATLAS}_{mode}.tif", a)


def pocket(m):
    L, l = m.lod, m.l

    def corners(w, h, r):
        # CCW, starting at the right edge by the top-right corner.
        k = l(5, 3, 2, 1, 1)
        a = rect(w, h, min(r, 2.47) if L >= 3 else r, k)
        pts = []
        for i, q in enumerate(a):
            pts.append(q)
            if i % (k + 1) == k:
                p = a[(i + 1) % len(a)]
                num = l(7, 5, 3, 1, 0) if abs(p[0] - q[0]) > w * 0.45 else l(4, 2, 1, 0, 0)
                for j in range(1, num + 1):
                    t = j / (num + 1)
                    pts.append(((1 - t) * q[0] + t * p[0], (1 - t) * q[1] + t * p[1]))
        return pts

    def row(z, w, h, r, fuzz=1.0, offset=0.0, belt=False):
        points = []
        for x, y in corners(w, h, r):
            f, g = x / (w * 0.5), y / (h * 0.5)
            d = sin(4.3 * f + 1.62 * g + 0.13 * offset) + 0.36 * sin(9.3 * f - 3.16 * g + 0.2 * offset)
            wrinkle = (sin(8.4 * g + z * 0.244 + 1.1 * f) + sin(3.1 * f + g * 3.6 - z * 0.35) * 0.38) * fuzz
            edge = (f**6 + g**6) * 0.41
            dx = (0.42 * wrinkle + 0.13 * d * fuzz) * f**3
            dy = (0.29 * wrinkle + 0.15 * d * fuzz) * g**3
            dz = fuzz * (d * 0.55 + 0.27 * sin(3.2 * g + 1.6 * f + offset * 0.12))
            if belt:
                bulge = sin(pi * 1.05 * f) ** 2
                dy += g**3 * (
                    1.28 * bulge - 0.74 * abs(f) ** 5 - 0.24 + 0.39 * sin(z * 0.15 + g * 1.9 + f) * bulge
                )
                dx += f**3 * 0.96 * (1 - g * g)
                dz += fuzz * 0.81 * sin(4.4 * f + g) + 0.52 * (1 - bulge)
            if not belt and w > 75 and 4 < z < 99:
                # Cloth relaxes between stitches. The corner fold is limited to
                # outer plies so the radio still has its full clearance.
                k = math.exp(-(((z - 9.5) / 8.0) ** 2))
                line = math.exp(-(((abs(f) - 0.84) / 0.093) ** 2))
                dy += g**3 * (
                    1.22 * sin(5.42 * f + z * 0.16) * k
                    + 0.52 * sin(f * 7.5 + z * 0.12) * line
                    - 0.49 * line
                )
                dx += f**3 * (0.8 * sin(7.2 * g - z * 0.2) * k + 0.53 * cos(5.0 * g + z * 0.21) * edge)
                dz += k * min(1.0, abs(f) ** 4) * (0.97 - 0.63 * cos(g * 4.0))
            if not belt and w >= 70 and h >= 42 and z < 13 and (w > 74 or z < 2):
                # Tucked bottom darts lift only the exterior return. Separate
                # ridges run into the first webbing seam at the two front corners.
                fold = math.exp(-(((z - 4.3) / 6.0) ** 2))
                side = math.exp(-(((abs(f) - 0.90 + 0.032 * (z / 8.0)) / 0.102) ** 2))
                tip = math.exp(-(((abs(g) - 0.82) / 0.18) ** 2))
                if z >= 3:
                    dy += g**3 * fold * (1.53 * side + 0.21 * sin(8.2 * f))
                    dx += f**3 * fold * (1.55 * tip + 0.48)
                dz += fold * min(1.0, abs(f) ** 4) * abs(g) ** 3 * (1.42 + 0.21 * f * g)
            x += dx
            y += dy
            zpoint = z + dz
            if not belt and w > 75 and offset == 0:
                # Preserve a layer of cloth around the crisp inside corners.
                # Restrict only the outer return, leaving broad faces free to bow.
                sx = abs(x) - 32.55
                sy = abs(y) - 18.05
                r = math.hypot(max(sx, 0.0), max(sy, 0.0))
                if 0.0001 < r < 6.55:
                    gain = (6.55 - r) / r * max(0.0, min(1.0, (min(sx, sy) + 3.5) / 4.0))
                    x += math.copysign(max(sx, 0.0) * gain, x)
                    y += math.copysign(max(sy, 0.0) * gain, y)
                if z < 4.0:
                    zpoint = min(3.22, zpoint)
            points.append(V((x, y, zpoint)))
        return points

    m.mark("Cordura shell and lining")
    # Recessed base tray, body, turn at lip and the real hollow interior.
    profiles = [
        (0.56, 61, 36, 7, 0),
        (0.68, 70, 42, 7, 0.27),
        (3.1, 76.15, 47.1, 4.91, 0.53),
        (6.7, 77.35, 48.34, 5.72, 1.1),
        (10.7, 77.7, 48.3, 6.1, 1.5),
        (15.0, 77.3, 48.0, 6.25, 1.0),
        (27.0, 77.35, 47.8, 5.4, 0.6),
        (37.0, 77.1, 48.0, 5.8, 1.0),
        (45.0, 78.0, 49.2, 6.1, 1.53),
        (54.0, 78.65, 48.8, 6.7, 1.1),
        (61.0, 77.7, 48.0, 5.7, 0.9),
        (72.0, 77.6, 47.8, 5.6, 0.9),
        (81.8, 77.3, 47.75, 5.6, 0.84),
        (89.0, 78.25, 49.1, 6.1, 1.21),
        (96.0, 78.1, 49.3, 6.1, 1.3),
        (102.4, 77.2, 48.1, 5.2, 0.63),
        (104.4, 77.32, 48.35, 3.08, 0.39),
        (104.62, 74.45, 45.45, 2.26, 0.16),
        (101.6, 73.55, 44.55, 1.05, 0.08),
        (95.0, 73.35, 44.35, 0.94, 0.06),
        (50.0, 73.3, 44.3, 0.9, 0.05),
        (6.0, 73.29, 44.29, 0.94, 0.04),
        (3.65, 73.25, 44.25, 0.92, 0.03),
    ]
    take = l(
        range(len(profiles)),
        [0, 2, 4, 6, 7, 8, 10, 12, 13, 15, 17, 18, 20, 22],
        [0, 2, 3, 7, 9, 12, 15, 17, 18, 22],
        [0, 2, 12, 16, 18, 22],
        [1, 2, 16, 18, 22],
    )
    rings = [row(*profiles[i]) for i in take]
    if L >= 3:
        for point in rings[0]:
            point.z = 0.0
    mats = ["bag" if i < 16 else "inset" for i in take[:-1]]
    circum = steps(rings[7 if L < 2 else 1] + [rings[7 if L < 2 else 1][0]])
    ids = m.skin(rings, mats, around=circum, along=[(profiles[i][0] - 0.85) / 104 for i in take])
    for j in (0, -1):
        st = [(0.5 + p.x / 81.0, 0.5 + p.y / 52.0) for p in rings[j]]
        m.cap(ids[j], "inset" if j else "bag", back=j == 0, st=st)
    m.mark("Folded top binding")

    def surround(profile, trim, z, belt=False):
        rows = [row(z + height, w, h, r, t, z, belt) for height, w, h, r, t in profile]
        strips = m.skin(
            rows,
            trim,
            closed=True,
            around=steps(rows[0] + [rows[0][0]]),
            along=steps([tuple(v[0]) for v in rows] + [tuple(rows[0][0])]),
        )

        # With fewer wall samples, the bottom fold can enter the lower tape.
        # Move only its exposed ply, leaving the stitched return and UVs in place.
        if belt and L:
            lift = l(0, 0.31, 0.49, 0.19, 0.36) if z < 50 else l(0, 0, 0, 0.05, 0.14)
            for section in strips[1:-1]:
                for index in section:
                    v = m.vertices[index]
                    v.y += math.copysign(lift * min(abs(v.y) / 24.0, 1.0), v.y)

    if L < 3:
        lip = [
            (-7.5, 77.2, 48.5, 5.5, 0.56),
            (-6.5, 80.3, 50.3, 5.86, 0.82),
            (-0.89, 80.1, 50.2, 5.96, 0.7),
            (0.02, 78.87, 49.24, 5.8, 0.7),
            (0.36, 75.71, 46.81, 3.21, 0.51),
            (-0.46, 73.55, 44.55, 1.32, 0.13),
            (-6.6, 73.54, 44.54, 1.37, 0.09),
        ]
        if L >= 1:
            lip = [lip[i] for i in (0, 1, 3, 5, 6)]
        surround(lip, "rim", 104.65)
    # Two usable rows at a nominal 50.8 mm pitch. Nothing crosses the opening.
    for idx, mid in enumerate((23.65, 74.45)):
        m.mark("Horizontal webbing " + str(idx + 1))
        p = [
            (-11.96, 77.2, 47.31, 5.7, 0.65),
            (-12.44, 79.08, 49.2, 6.0, 0.7),
            (-11.93, 80.48, 50.6, 6.11, 0.7),
            (-9.1, 80.55, 50.65, 6.1, 0.65),
            (3.0, 80.47, 50.7, 6.13, 0.7),
            (11.7, 80.62, 50.64, 6.16, 0.74),
            (12.4, 79.21, 49.12, 6.11, 0.69),
            (11.85, 76.65, 47.09, 5.28, 0.62),
        ]
        pick = l(range(8), [0, 2, 4, 5, 7], [0, 2, 5, 7], [0, 2, 5, 7], [0, 2, 5, 7])
        surround([p[i] for i in pick], "tape", mid, True)
    if L < 3:
        m.mark("Rear channels and bound corners")
        for sign in (-1, 1):
            x = sign * 36.7
            # Vertical edges sewn into the backing on either side of the PALS ladder.
            m.pad((x, -24.94, 53.0), -Y, X, 7.24, 101.8, 3.68, 2.12, "piping", k=l(3, 2, 1), edge=1.22)
            if L == 0:
                m.pipe(
                    [
                        (x + sign * 1.71, -25.87, 3.0),
                        (x + sign * 1.48, -26.23, 29.3),
                        (x + sign * 1.94, -26.3, 53.6),
                        (x + sign * 1.8, -26.25, 74.0),
                        (x + sign * 1.4, -25.9, 102.7),
                    ],
                    0.79,
                    "piping",
                    7,
                    k=2,
                )
    if L < 4:
        for sign in (-1, 1):
            m.mark("Folded carrier tab")
            x = sign * 16.8
            p = [
                (6.91, -25.07),
                (8.3, -26.41),
                (11.13, -27.31),
                (25.0, -27.69),
                (42.0, -28.86),
                (67.0, -28.48),
                (85.0, -27.72),
                (98.35, -27.41),
                (100.96, -26.68),
                (102.25, -24.65),
                (102.3, -23.25),
            ]
            pick = l(range(len(p)), [0, 2, 3, 5, 7, 9, 10], [0, 2, 5, 8, 10], [0, 3, 7, 10])
            tabs = []
            for i in pick:
                z, y = p[i]
                tabs.append(
                    [
                        V((x + a, y + b + 0.35 * cos(a * 0.21 + 0.06 * z), z))
                        for a, b in rect(24.1, 2.9, 1.37, l(2, 1, 0))
                    ]
                )
            span = steps(tabs[0] + [tabs[0][0]])
            perp = [0.5 - 0.49 * cos(2 * pi * ((val + 0.025) % 1)) for val in span]
            ids = m.skin(tabs, "loop", around=perp, along=steps([tuple(d[0]) for d in tabs]))
            m.cap(ids[0], "loop", back=True)
            m.cap(ids[-1], "loop")
            if L < 2:
                m.pad(
                    (x, -29.57, 90.75),
                    -Y,
                    X,
                    22.75,
                    6.1,
                    0.85,
                    0.74,
                    "loop",
                    edge=0.31,
                    k=l(2, 1),
                    face_rect=(0.015, 0.897, 0.985, 0.991),
                    warp=lambda u, v: 0.18 * cos(u * 0.24 + v * 0.29),
                )
                if L == 0:
                    for end in (-1, 1):
                        a = x + end * 10.1
                        m.pipe(
                            [
                                (a, -29.77, 88.11),
                                (a + 0.1, -30.18, 89.03),
                                (a - 0.1, -30.15, 92.53),
                                (a, -29.49, 93.74),
                            ],
                            0.25,
                            "loop",
                            5,
                        )
            m.mark("Press stud")
            if L < 3:
                m.turned(
                    (x, -28.5, 16.8),
                    -Y,
                    l(
                        [
                            (-2.33, 6.28),
                            (0.16, 6.66),
                            (1.04, 6.31),
                            (1.85, 5.68),
                            (2.34, 4.2),
                            (2.73, 2.17),
                        ],
                        [(-2.26, 6.2), (1.38, 6.39), (2.56, 4.4)],
                        [(-1.97, 6.0), (2.2, 5.8)],
                    ),
                    "stud",
                    l(20, 12, 8),
                )
    else:
        m.mark("Folded carrier tab")
        for sign in (-1, 1):
            m.pad((16.8 * sign, -27.0, 54.0), -Y, X, 24.1, 94.0, 7.18, 1.3, "loop", k=0)
    m.mark("Drain eyelet")
    if L < 3:
        m.turned(
            (0, 0, 0),
            Z,
            l(
                [
                    (0, 4.65),
                    (0.24, 5.45),
                    (1.19, 5.55),
                    (1.64, 5.31),
                    (1.66, 3.31),
                    (0.38, 3.29),
                    (0.04, 3.58),
                ],
                [(0, 5.16), (1.57, 5.5), (1.57, 3.3), (0.04, 3.47)],
            ),
            "stud",
            l(24, 14, 8),
            closed=True,
        )
        m.rod((0, 0, 0.25), (0, 0, 3.81), 3.59, "hole", l(14, 10, 6))
        if L == 0:
            m.turned(
                (0, 0, 0),
                Z,
                [(3.47, 4.76), (3.8, 4.96), (3.96, 4.67), (3.96, 3.53), (3.51, 3.43)],
                "stud",
                16,
                closed=True,
            )
