"""C-12357/VRC. Read a clockwise bearing from 12 o'clock on the front face.
Plate coordinates below run right/up. Mesh points use Blender X left, Y out, Z up.
"""

C3 = {
    "i_work": ((20.6, 66.6, 11.45), Y),
    "i_monitor": ((-20.6, 66.6, 11.45), Y),
    "i_volume": ((20.6, 66.6, -19.65), Y),
    "i_intercom": ((-20.6, 66.6, -19.65), Y),
    "i_headset": ((19.05, 33.5, -63.5), -Z),
    "i_ptt": ((-19.05, 33.5, -63.5), -Z),
    "i_bus_l": ((60.325, 33.5, -20.25), X),
    "i_bus_r": ((-60.325, 33.5, -20.25), -X),
    "i_address": ((0.0, 19.0, -49.38), -Z),
    "i_cover": ((0.0, 19.0, -51.05), -Z),
}
BEARINGS = {"i_work": -120, "i_monitor": -120, "i_volume": -60, "i_intercom": -135}
TRAVEL = {"i_work": (0, 180), "i_monitor": (0, 210), "i_volume": (-90, 210), "i_intercom": (0, 90)}
STOPS = (
    (-28.34, 9.27),
    (-7.74, 20.98),
    (12.49, 9.69),
    (32.62, 14.17),
    (14.53, -0.69),
    (13.6, -24.24),
)


def modern_plate(layout, legend, roundbox, segment, ink, shadow, grid, smooth):
    layout(84.0, 70.0)
    x, y, aa = grid()
    cx, cy = -20.6, -12.65
    d = np.hypot(x - cx, y - cy)
    a = np.degrees(np.arctan2(x - cx, y - cy))
    annulus = smooth((14.8 - d) * aa + 0.5) * smooth((d - 12.0) * aa + 0.5)
    for fr, to, hue in [
        (-143, 56, (33, 120, 64)),
        (62, 87, (238, 166, 18)),
        (93, 148, (213, 29, 41)),
    ]:
        ink(annulus * smooth((a - fr) * 3.86 + 0.5) * smooth((to - a) * 3.86 + 0.5), hue, 0.27, 122)
    for u, v in STOPS:
        ink(roundbox(u, v, 4.71, 4.71, 2.355), (98, 99, 92), -0.16, 126, 132)
        ink(roundbox(u, v, 4.49, 4.49, 2.245), (9, 12, 11), -0.34, 183)
        shadow(u, v, 1.69)
    ink(roundbox(-20.64, -25.24, 9.78, 4.45, 2.22), (101, 100, 91), -0.14, 126, 139)
    ink(roundbox(-20.64, -25.24, 9.48, 4.18, 2.09), (9, 12, 11), -0.28, 175)
    for key in BEARINGS:
        (x0, _, y0), _ = C3[key]
        shadow(-x0, y0 + 7, 10.33)

    def label(string, x, y, w, h, a=0):
        legend(string, x, y, w, h, a, weight=0.34, tone=(235, 231, 213), depth=0.173, rough=130)

    for x0, title in [(-20.6, "INT"), (20.6, "WK")]:
        for n, c in enumerate("ABCDEF"):
            t = radians(-90 + n * 30)
            label(
                c,
                x0 + (15.52 if c == "F" else 14.76) * sin(t),
                18.45 + (15.52 if c == "F" else 14.76) * cos(t),
                1.86 if c in "ABCD" else 1.67,
                2.48,
            )
        t = radians(-120)
        r = 17.39 if title == "INT" else 16.96
        label(
            title, x0 + r * sin(t), 18.45 + r * cos(t) + 0.31, 5.93 if title == "INT" else 4.55, 2.43
        )
    label("ALL", 38.08, 18.26, 5.68, 2.46)
    for word, x0, y0, w in [
        ("WORK", -20.6, 4.52, 9.91),
        ("MONITOR", 20.6, 5.05, 15.98),
        ("VOLUME", -20.49, -29.16, 14.22),
        ("INTERCOM", 20.53, -29.16, 18.99),
        ("PTT", 7.48, -23.91, 6.21),
        ("LIVE", 3.21, -16.78, 8.3),
        ("VOX", 3.95, -8.38, 6.17),
        ("O/R", 7.12, -0.78, 6.02),
    ]:
        label(word, x0, y0, w, 2.37)
    label("HEADSET", -19.05, -33.4, 11.79, 1.71)
    label("VEHICLE  PTT", 19.05, -33.4, 18.43, 1.71)
    for side in (-1, 1):
        label("STATION", side * 39.39, -12.83, 12.18, 1.74, -90 * side)


def ffcs_knob(m, key):
    p = V(C3[key][0])
    a = radians(BEARINGS[key])
    along = -X * sin(a) + Z * cos(a)
    # Keep the selected letter clear when seen from a seated, close viewpoint.
    end = 14.34 if key == "i_volume" else 13.43 if key == "i_intercom" else 12.18
    n = m.l(36, 18, 12, 8, 6)
    m.mark("Bearing")
    if m.lod < 3:
        m.turned(
            p,
            Y,
            [(-0.43, 7.97), (0.62, 8.39), (0.95, 8.04)]
            if m.lod < 2
            else [(-0.5, 7.68), (0.85, 7.68)],
            "gasket",
            n,
        )
    m.mark(key)
    if m.lod < 2:
        # Sloped annular skirt with a genuinely recessed retaining screw.
        m.turned(
            p,
            Y,
            [
                (0.57, 9.71),
                (0.82, 10.19),
                (1.43, 10.29),
                (2.37, 10.24),
                (2.72, 9.81),
                (4.16, 5.18),
                (4.55, 4.86),
                (11.36, 4.34),
                (11.68, 4.02),
                (11.68, 3.34),
                (11.25, 3.11),
                (9.75, 3.11),
            ],
            ["dial"] * 9 + ["plastic", "shell"],
            n,
            cap="shell",
        )
        m.turned(
            p,
            Y,
            [(9.63, 2.46), (12.71, 2.46), (13.08, 2.13), (13.09, 1.51), (12.80, 1.36), (11.04, 1.36)],
            ["nickel", "metal", "metal", "nickel", "shell"],
            m.l(18, 12),
            cap="bore",
        )
        # Hexagonal socket insert inside the countersink.
        m.turned(
            p,
            Y,
            [(12.67, 1.83), (13.12, 1.83), (13.13, 1.39), (11.68, 1.39), (11.68, 1.59)],
            ["nickel", "metal", "shell", "shell", "metal"],
            6,
            closed=True,
            rot=0.23,
        )
        m.rod(p + Y * 11.07, p + Y * 11.93, 1.51, "nickel", 6, rot=0.23)
        for sign in (-1, 1):
            u = along * sign
            # Slightly flared at the root, downturned ends, cast radii on each edge.
            ctr = p + u * ((end + 3.45) * 0.5) + Y * 6.84
            m.pad(ctr, Y, u, end - 3.45, 4.78, 9.37, 1.18, "dial", edge=0.47, k=m.l(4, 1), slope=0.48)
            if sign == 1:
                m.pad(
                    p + u * ((end + 6.24) * 0.5) + Y * 11.50,
                    Y,
                    u,
                    end - 7.21,
                    1.76,
                    0.32,
                    0.69,
                    "white",
                    k=m.l(3, 1),
                    edge=0.14,
                )
                m.pad(
                    p + u * (end - 0.24) + Y * 7.04,
                    u,
                    Y,
                    8.49,
                    1.61,
                    0.27,
                    0.47,
                    "white",
                    k=m.l(2, 1),
                    edge=0.09,
                )
    elif m.lod == 2:
        m.turned(p, Y, [(0.61, 10.3), (2.41, 10.26), (4.25, 5.07), (11.55, 4.32)], "dial", n)
        m.rod(p + Y * 11.41, p + Y * 13.04, 2.21, "metal", 8, cap="shell")
        m.pad(p + Y * 6.86, Y, along, 2 * end - 0.31, 4.65, 9.35, 1.05, "dial", k=1, edge=0.31)
        m.pad(
            p + along * ((end + 6.74) * 0.5) + Y * 11.49,
            Y,
            along,
            end - 6.9,
            1.7,
            0.35,
            0,
            "white",
            k=0,
        )
    else:
        m.turned(
            p,
            Y,
            [(-0.51, 10.21), (2.48, 10.21), (4.25, 4.8), (11.76, 4.31)]
            if m.lod == 3
            else [(-0.47, 10.23), (3.85, 9.51)],
            "dial",
            n,
        )
        m.pad(p + Y * 6.93, Y, along, 2 * end - 0.4, 4.62, 9.3, 0, "dial", k=0)
        m.pad(
            p + along * ((end + 6.74) * 0.5) + Y * 11.51,
            Y,
            along,
            end - 6.9,
            1.94,
            0.41,
            0,
            "white",
            k=0,
        )


def ffcs_ptt(m):
    """Three-contact bayonet. The separate vehicle key itself is outside this set."""
    m.mark("J3")
    p = V(C3["i_ptt"][0])
    n = m.l(26, 18, 12, 8, 6)
    v = -Z
    if m.lod >= 3:
        m.turned(p, v, [(-16.48, 9.01), (-0.2, 6.85)], "metal", n, cap="bore")
        return
    m.turned(p, v, [(-16.0, 10.7), (-13.59, 10.7), (-13.15, 10.22)], "metal", 6)
    if m.lod < 2:
        m.turned(p, v, [(-13.64, 8.97), (-12.91, 8.97), (-12.74, 8.24), (-11.42, 8.24)], "nickel", n)
        for a in [0.0, 2 * pi / 3, 4 * pi / 3]:
            arm = X * cos(a) + Y * sin(a)
            m.rod(
                p - v * 3.31 + arm * 6.76,
                p - v * 3.31 + arm * 8.0,
                0.87,
                "nickel",
                m.l(9, 6),
                m.l(0.15, 0),
            )
    m.turned(
        p,
        v,
        [(-13.41, 7.11), (-0.33, 7.11), (0.0, 6.83), (0.0, 5.97), (-12.0, 5.97)],
        ["nickel", "metal", "metal", "shell", "metal"],
        n,
        closed=True,
    )
    m.rod(p - v * 12.02, p - v * 5.26, 6.04, "bore", n)
    if m.lod < 2:
        m.pad(p - v * 3.0 + Y * 5.81, Y, -X, 2.12, 5.5, 1.08, 0, "shell", k=0)
        for a in [0.0, 2 * pi / 3, 4 * pi / 3]:
            origin = p + (X * sin(a) + Y * cos(a)) * 3.36
            m.rod(origin - v * 5.58, origin - v * 1.15, 0.82, "gold", m.l(9, 6), m.l(0.18, 0))


def ffcs_service(m):
    p = V(C3["i_address"][0])
    z = -Z
    n = m.l(24, 14, 9, 6, 5)
    m.mark("Switch bezel")
    if m.lod < 3:
        m.turned(
            p,
            z,
            [(-1.77, 6.71), (0.47, 6.71), (0.81, 6.25), (0.81, 4.56), (-1.68, 4.56)],
            "cast",
            n,
            closed=True,
        )
        m.turned(
            p, z, [(-1.46, 4.67), (0.42, 4.67), (0.42, 3.59), (-1.51, 3.59)], "metal", 8, closed=True
        )
    else:
        m.turned(
            p, z, [(-1.46, 6.53), (0.86, 6.53), (0.86, 4.61), (-1.47, 4.61)], "cast", n, closed=True
        )
    m.mark("i_address")
    m.turned(p, z, [(-1.59, 3.17), (0.51, 3.17)], "nickel", n, cap="slot", rot=pi * 0.5)
    m.mark("i_cover")
    if m.lod < 3:
        m.turned(
            p,
            z,
            [
                (0.65, 5.99),
                (1.16, 6.59),
                (3.45, 6.59),
                (3.85, 6.22),
                (3.85, 5.11),
                (1.08, 5.11),
                (1.08, 5.84),
            ],
            "gasket",
            n,
            closed=True,
        )
        m.rod(p + z * 2.98, p + z * 4.07, 5.44, "gasket", n)
        slot = -X * cos(0.35) + Y * sin(0.35)
        m.pad(p + z * 4.03, z, slot, 9.62, 1.4, 0.24, 0.51, "bore", edge=0.06, k=1)
    else:
        m.rod(p + z * 0.65, p + z * 4.07, 6.54, "gasket", n)


def ffcs_shell(m):
    """Stepped casting with top rails and the pronounced shallow side shields."""
    k = m.l(6, 3, 2, 1, 0)
    n = m.l(24, 12, 8, 6, 4)
    m.mark("Back shell")
    if m.lod < 3:
        m.pad((0, 3.39, -6.09), Y, -X, 104.2, 89.42, 6.78, 7.66, "cast", k=k, edge=1.34)
        m.pad(
            (0, 6.83, -6.09), Y, -X, 102.88, 88.29, 0.64, 7.2, "plastic", k=m.l(4, 2, 1), edge=0.095
        )
        m.pad((0, 9.36, -6.09), Y, -X, 103.87, 89.38, 4.72, 7.5, "cast", k=k, edge=0.69)
    else:
        m.pad((0, 5.85, -6.09), Y, -X, 104.2, 89.42, 11.70, 7.66, "cast", k=k, edge=0.0)
    for sign in (-1, 1):
        fork(m, sign, 50.65, 73.025, 23.91, 7.68, 4.25, 5.14, slot=4.87)
        if m.lod < 3:
            for px, pz in [(54.49, 30.74), (34.11, -52.63)]:
                p = V((sign * px, 0.0, pz))
                m.mark("Lug seats")
                m.turned(
                    p,
                    Y,
                    [(0.0, 6.97), (0.63, 7.39), (10.74, 7.39), (11.72, 6.81)]
                    if not m.lod
                    else [
                        (0.0, 6.98),
                        (0.62, 7.49),
                        (6.44, 7.49),
                        (6.76, 7.21),
                        (7.08, 7.22),
                        (7.41, 7.49),
                        (10.94, 7.49),
                        (11.72, 6.8),
                    ],
                    "cast",
                    n,
                )
                m.rod(p + Y * 11.57, p + Y * 11.80, 3.82, "bore", n)
                cap_screw(m, p + Y * 11.87, Y, 3.17, "shell", True)
    m.mark("Cast cabin")
    m.pad((0.0, 37.91, -6.56), Y, -X, 94.0, 83.42, 55.87, 4.71, "cast", k=k, edge=1.18)
    m.pad(
        (0.0, 65.45, -6.59), Y, -X, 91.43, 81.55, 1.91, 3.04, "cast", k=m.l(4, 3, 1, 1, 0), edge=0.38
    )
    for sign in (-1, 1):
        m.mark("Reinforced shoulders")
        m.pad(
            (41.63 * sign, 44.42, 41.16),
            Y,
            -X,
            10.72,
            19.28,
            88.84,
            2.04,
            "cast",
            k=m.l(5, 3, 1, 1, 0),
            edge=0.62,
        )
        if m.lod < 3:
            m.pad(
                (43.01 * sign, 5.86, 39.52),
                Y,
                -X,
                15.17,
                20.45,
                11.52,
                3.84,
                "cast",
                k=m.l(4, 2, 1),
                edge=0.86,
            )
        if m.lod < 2:
            m.rod(
                (40.82 * sign, 82.33, 50.71),
                (40.82 * sign, 82.33, 50.814),
                3.71,
                "cast",
                n,
                bevel=0.07,
            )
            m.pad(
                (46.58 * sign, 25.97, 33.99),
                X * sign,
                Y,
                24.7,
                19.03,
                3.98,
                3.42,
                "cast",
                k=m.l(4, 2),
                edge=0.78,
            )
            m.rod((47.69 * sign, 25.96, 34.1), (48.72 * sign, 25.96, 34.1), 3.98, "plastic", n)
            cap_screw(m, (48.7 * sign, 25.96, 34.1), X * sign, 3.32, "metal", True)
        m.mark("Side shields")
        r = m.l(4.04, 3.22, 2.0, 0.0, 0.0)
        # Smooth, rising cheek plate. Its front corners wrap past both outer knobs.
        m.pad(
            (45.5 * sign, 75.46, -6.61),
            X * sign,
            Y * sign,
            26.88,
            82.96,
            3.07,
            r,
            "cast",
            edge=0.47,
            k=m.l(7, 5, 3, 1, 0),
        )
    m.mark("Upper bridge")
    m.pad(
        (0.0, 49.16, 35.34),
        Z,
        -X,
        87.4,
        78.95,
        2.61,
        1.33,
        "cast",
        k=m.l(4, 2, 1, 0, 0),
        edge=0.51,
        face="ridge",
    )
    if m.lod < 4:
        m.pad(
            (0.0, 26.75, 36.88),
            Z,
            -X,
            63.5,
            21.5,
            0.71,
            1.67,
            "nickel",
            k=m.l(4, 2, 1, 0),
            face="id",
            edge=0.17,
        )
    m.mark("Information panel")
    m.pad(
        (0.0, 66.385, -7.0),
        Y,
        -X,
        84.22,
        70.22,
        0.43,
        1.93,
        "metal",
        k=m.l(6, 4, 2, 1, 0),
        face="face",
        edge=0.11,
    )
    if m.lod < 3:
        m.panel(
            (0.0, 66.59, -42.11),
            Y,
            -X,
            [(-1.77, -0.16), (1.77, -0.16), (0.29, 2.31), (-0.06, 2.59)],
            0.19,
            "cast",
        )
    m.mark("Stops")
    if m.lod < 3:
        for sx, sz in STOPS:
            p = V((-sx, 66.51, sz - 7.0))
            m.turned(
                p,
                Y,
                [(0.0, 1.64), (1.40, 1.64), (1.76, 1.38)]
                if m.lod < 2
                else [(0.0, 1.67), (1.64, 1.67)],
                "cast",
                m.l(16, 10, 6),
            )
        m.pad(
            (20.64, 67.26, -32.24), Y, -X, 8.61, 3.31, 1.74, 1.56, "cast", k=m.l(5, 3, 1), edge=0.31
        )


def modern(m):
    ffcs_shell(m)
    for key in BEARINGS:
        ffcs_knob(m, key)
    socket(m, C3["i_headset"][0], 6)
    ffcs_ptt(m)
    for sign in (-1, 1):
        bus(m, C3["i_bus_l" if sign > 0 else "i_bus_r"][0], sign, True)
    ffcs_service(m)
