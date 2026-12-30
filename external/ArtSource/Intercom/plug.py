"""Six-contact audio coupling. Dimensions in mm, datum = face of J2.
Two grip bands, bayonet returns, six sealed gold contacts, gland and variable-pitch spring.
"""

TAIL = 73.6
U329 = {"i_headset": ((0, 0, 0), -Y), "i_cable": ((0, TAIL, 0), Y)}


def collar(m):
    m.mark("Coupling")
    n = m.l(48, 30, 16, 8, 6)
    p = V()
    if m.lod >= 3:
        bore = 8.35 if m.lod == 3 else 9.64
        shape = [(0.22, bore), (-5.6, bore), (-5.6, 10.3)]
        if m.lod == 3:
            m.turned(
                p,
                Y,
                shape + [(27.62, 10.26), (27.72, 9.1), (37.1, 9.03)],
                ["shell", "metal", "metal", "nickel", "shell"],
                n,
                start="bore",
                cap="plastic",
            )
        else:
            m.turned(p, Y, shape + [(36.65, 9.74)], "nickel", n, start="bore", cap="plastic")
        return
    if m.lod == 0:
        profile = [
            (-5.6, 9.83),
            (-5.34, 10.16),
            (-4.77, 10.57),
            (6.81, 10.57),
            (7.46, 10.24),
            (7.72, 9.78),
            (7.72, 9.05),
            (8.1, 8.82),
            (13.16, 8.82),
            (13.42, 9.05),
            (13.42, 9.83),
            (14.05, 10.57),
            (26.85, 10.57),
            (27.62, 9.82),
            (27.62, 7.91),
            (-5.11, 7.91),
            (-5.6, 8.57),
        ]
        mats = [
            "nickel",
            "metal",
            "knurl",
            "metal",
            "nickel",
            "metal",
            "nickel",
            "nickel",
            "metal",
            "metal",
            "nickel",
            "knurl",
            "metal",
            "shell",
            "nickel",
            "metal",
            "nickel",
        ]
    elif m.lod == 1:
        profile = [
            (-5.6, 9.86),
            (-5.03, 10.57),
            (7.3, 10.57),
            (7.61, 8.93),
            (13.42, 8.93),
            (13.79, 10.57),
            (27.07, 10.57),
            (27.62, 9.91),
            (27.62, 7.94),
            (-5.6, 7.94),
        ]
        mats = [
            "nickel",
            "knurl",
            "metal",
            "nickel",
            "metal",
            "knurl",
            "metal",
            "shell",
            "nickel",
            "nickel",
        ]
    else:
        profile = [
            (-5.6, 10.5),
            (7.6, 10.5),
            (7.6, 8.9),
            (13.4, 8.9),
            (13.4, 10.5),
            (27.62, 10.5),
            (27.62, 8.01),
            (-5.6, 8.01),
        ]
        mats = ["knurl", "metal", "nickel", "metal", "knurl", "shell", "nickel", "nickel"]
    # Single longitudinal flat. The full radius is relieved by 0.32 mm.
    rings = []
    for h, r in profile:
        rings.append(
            [
                Y * h + X * r * cos(2 * pi * k / n) + Z * min(10.25, r * sin(-2 * pi * k / n))
                for k in range(n)
            ]
        )
    m.skin(rings, mats, closed=True, fn=lambda v, i, j: (j / n, i % 2))
    if m.lod:
        return
    for angle in (0, pi * 2 / 3, pi * 4 / 3):
        a = angle + radians(110.47)
        side = -X * cos(a) + Z * sin(a)
        axis = -Y * 2.33
        # A locating stud engages the return in the station slot.
        m.rod(axis + side * 7.04, axis + side * 8.16, 0.372, "metal", m.l(10, 7, 5), m.l(0.08, 0))
        if m.lod == 0:
            m.rod(axis + side * 9.7, axis + side * 10.665, 0.686, "nickel", 12, 0.13)


def coupling_face(m):
    """The station pins meet six sealed contact faces inside the plug."""
    m.mark("Insulating insert")
    if m.lod >= 3:
        return
    n = m.l(36, 22, 14)
    m.turned(V(), Y, [(1.42, 7.59), (1.94, 8.03), (9.1, 8.03)], "gasket", n)
    m.turned(V(), Y, [(0.71, 5.88), (1.05, 6.22), (1.98, 6.22)], "blue", n)
    if m.lod == 0:
        m.turned(
            V(),
            Y,
            [(0.24, 7.64), (0.38, 7.98), (1.87, 7.93), (1.73, 6.44), (0.33, 6.44)],
            "metal",
            32,
            closed=True,
        )
        m.turned(
            V(),
            Y,
            [(-4.47, 8.03), (-3.62, 8.05), (-3.74, 7.72), (-4.17, 7.66), (-4.48, 7.73)],
            "gasket",
            40,
            closed=True,
        )
    for i in range(6):
        t = radians(90 + 72 * i)
        a = (-X * cos(t) + Z * sin(t)) * (3.84 if i < 5 else 0.0)
        if m.lod < 2:
            m.turned(a, Y, [(0.42, 1.41), (0.66, 1.53), (0.93, 1.45)], "gasket", m.l(14, 9))
            m.turned(
                a, Y, [(-0.68, 0.89), (-0.56, 1.19), (-0.31, 1.29), (0.76, 1.29)], "gold", m.l(14, 9)
            )
        else:
            m.rod(a - Y * 0.57, a + Y * 1.11, 1.25, "gold", 7)


def relief(m):
    p = V()
    m.mark("Cord gland")
    if m.lod < 3:
        m.turned(
            p,
            Y,
            [(27.18, 9.12), (27.88, 9.91), (36.11, 9.91), (36.84, 9.12)]
            if m.lod < 2
            else [(27.2, 9.91), (36.84, 9.91)],
            "plastic",
            8,
            rot=pi / 8,
        )
        m.turned(p, Y, [(36.52, 6.33), (40.96, 6.33)], "shell", m.l(24, 16, 10))
        if m.lod == 0:
            for h in [37.41, 38.76, 40.11]:
                m.turned(
                    p, Y, [(h - 0.41, 6.21), (h, 6.78), (h + 0.41, 6.21)], "metal", 22, closed=True
                )
        m.turned(
            p,
            Y,
            [(40.52, 7.72), (41.03, 8.15), (42.66, 8.15), (43.12, 7.62)]
            if m.lod < 2
            else [(40.52, 8.15), (43.12, 8.15)],
            "shell",
            8,
            rot=pi / 8,
        )
    else:
        m.rod(Y * 36.1, Y * 43.05, 7.47, "plastic", m.l(8, 7, 6, 6, 5))
    m.mark("Rubber core")
    if m.lod < 2:
        m.turned(
            p,
            Y,
            [(42.89, 3.78), (45.11, 3.78), (46.09, 3.18), (71.39, 3.18), (72.58, 3.18), (73.6, 2.42)],
            "gasket",
            m.l(18, 12),
        )
        m.mark("Wire spring")
        sections = [(42.93, 0), (53.13, 6), (69.97, 10), (72.84, 12)]
        path = []
        for (y0, r0), (y1, r1) in zip(sections, sections[1:]):
            count = (r1 - r0) * m.l(16, 10)
            for j in range(count):
                f = j / count
                a = 2 * pi * (r0 + f * (r1 - r0))
                path.append(Y * (y0 + (y1 - y0) * f) + (X * cos(a) + Z * sin(a)) * 4.071)
        path.append(Y * 72.84 + X * 4.071)
        m.pipe(path, 0.705, "shell", m.l(7, 5), hint=Y)
    elif m.lod == 2:
        m.turned(
            p,
            Y,
            [(42.84, 4.51), (53.03, 4.55), (53.16, 3.55), (72.48, 3.55), (73.6, 2.42)],
            ["shell", "shell", "gasket", "gasket"],
            10,
        )
        for y in [55.5, 59.8, 64.1, 68.4, 71.8]:
            m.turned(
                p,
                Y,
                [(y - 0.75, 3.44), (y - 0.49, 4.74), (y + 0.71, 4.74), (y + 0.70, 3.42)],
                "shell",
                8,
                closed=True,
            )
    else:
        m.turned(
            p,
            Y,
            [(42.74, 4.76), (71.89, 4.2), (73.6, 2.4)]
            if m.lod == 3
            else [(42.81, 4.38), (73.6, 3.02)],
            "shell",
            m.l(7, 7, 7, 7, 5),
            cap="gasket",
        )


def six(m):
    collar(m)
    coupling_face(m)
    relief(m)
