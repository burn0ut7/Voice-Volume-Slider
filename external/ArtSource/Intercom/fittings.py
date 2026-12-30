"""Blender coordinates in mm. +Y faces the player. ±X buses leave the casting sideways."""

MOVING = {
    VIC1: ("i_monitor", "i_volume"),
    VIC3: ("i_work", "i_monitor", "i_volume", "i_intercom", "i_address", "i_cover"),
    SIX: (),
}


def cap_screw(m, point, axis, r=2.7, metal="nickel", hexagon=False, phase=0):
    n = m.l(14, 9, 6, 4, 4)
    p = V(point)
    z = V(axis).normalized()
    m.turned(
        p,
        z,
        [(-0.45, r), (0.17, r), (0.5, r * 0.83)] if m.lod < 2 else [(-0.4, r), (0.42, r)],
        metal,
        n,
        cap=metal if hexagon else "slot",
        rot=phase,
    )
    if hexagon and m.lod < 2:
        m.rod(p + 0.38 * z, p + 0.54 * z, r * 0.59, "bore", 6, rot=phase)


def slot_shell(m, origin, axis, hint, depth, rod, bore):
    """Thin barrel with three open return slots in the bayonet, including the inner wall."""
    x, y, z = basis(axis, hint)
    p = V(origin)
    if m.lod > 0:
        n = m.l(30, 18, 12, 8, 6)
        m.turned(
            p,
            z,
            [(0.0, rod), (depth, rod), (depth, bore), (0, bore)],
            ["nickel", "metal", "shell", "shell"],
            n,
            closed=True,
        )
        if m.lod == 1:
            for i in range(3):
                a = radians(90 + 120 * i)
                d = x * cos(a) + y * sin(a)
                m.pad(
                    p + d * (rod - 0.08) + z * (depth - 1.25), d, z, 2.6, 1.78, 0.31, 0, "bore", k=0
                )
        return
    cuts = [0, 13, 23, 31, 39, 47, 55, 63, 71, 79, 87, 95, 103, 111]
    t = [radians(90 - 6.5 + q + 120 * i) for i in range(3) for q in cuts]
    d = [x * cos(v) + y * sin(v) for v in t]
    grid = [0.0, depth - 3.65, depth - 2.9, depth - 1.71, depth - 1.16, depth]
    radii = (bore, rod)
    count = len(d)
    lut = {}

    def vid(n, h, r):
        k = n % count, h, r
        if k not in lut:
            t = n % len(cuts)
            y0 = grid[h]
            if t == 0 and h == 1:
                y0 += 0.33
            if t == 3 and h == 1:
                y0 += 0.48
            if t in (2, 3) and h == 4:
                y0 -= 0.24
            if t == 1 and h == 3:
                y0 += 0.32
            if t in (0, 1) and h == 5:
                y0 -= 0.12
            lut[k] = m.vert(p + z * y0 + d[k[0]] * radii[r])
        return lut[k]

    def solid(i, j):
        if j < 0 or j >= len(grid) - 1:
            return False
        k = i % len(cuts)
        return not ((k == 0 and j >= 1) or (k == 1 and j in (1, 2)) or (k == 2 and j in (1, 2, 3)))

    for i in range(count):
        for j in range(len(grid) - 1):
            if not solid(i, j):
                continue
            for r in (0, 1):
                nodes = [vid(i, j, r), vid(i + 1, j, r), vid(i + 1, j + 1, r), vid(i, j + 1, r)]
                st = [
                    (i / count, grid[j] / depth),
                    ((i + 1) / count, grid[j] / depth),
                    ((i + 1) / count, grid[j + 1] / depth),
                    (i / count, grid[j + 1] / depth),
                ]
                m.face(nodes if r else nodes[::-1], st if r else st[::-1], "nickel" if r else "shell")
            # Perimeter walls join the two cylindrical grids at the open boundaries.
            for a, b, other in [
                ((i, j), (i + 1, j), (i, j - 1)),
                ((i + 1, j), (i + 1, j + 1), (i + 1, j)),
                ((i + 1, j + 1), (i, j + 1), (i, j + 1)),
                ((i, j + 1), (i, j), (i - 1, j)),
            ]:
                if solid(*other):
                    continue
                poly = [vid(*a, 1), vid(*a, 0), vid(*b, 0), vid(*b, 1)]
                m.face(
                    poly,
                    [(0, 0), (0, 0.2), (0.3, 0.2), (0.3, 0)],
                    "metal" if a[1] == b[1] else "shell",
                    True,
                )


def socket(m, seat, ncontacts):
    """Panel jack. Datum is the mouth of the metal shell. Local up points to the key."""
    tip = V(seat)
    z = -Z
    p = tip - 15.25 * z
    n = m.l(32, 20, 12, 8, 6)
    m.mark("J2" if ncontacts == 6 else "J803" if p.x > 0 else "J802")
    if m.lod >= 3:
        profile = (
            [(-0.7, 11.8), (3.2, 11.8), (3.2, 7.52), (15.25, 7.52)]
            if m.lod == 3
            else [(-0.8, 9.3), (15.25, 7.52)]
        )
        m.turned(p, z, profile, "nickel", n, cap="blue")
        return
    if m.lod < 2:
        m.turned(p, z, [(-0.71, 11.7), (0.26, 12.05), (1.05, 12.05), (1.19, 11.4)], "gasket", n)
        m.turned(p, z, [(0.95, 11.88), (1.38, 12.18), (3.24, 12.18), (3.58, 11.84)], "nickel", n)
        # Four recessed wrench seats and the red paint index.
        for k in range(4):
            a = radians(90 * k + 16)
            side = -X * cos(a) + Y * sin(a)
            m.pad(p + side * 11.02 + z * 3.56, z, side, 2.19, 2.34, 0.13, 0, "shell", k=0)
        m.turned(
            p, z, [(3.45, 9.65), (4.3, 9.65), (4.3, 8.31), (7.74, 8.31), (8.72, 7.45)], "metal", n
        )
        m.pad(p + z * 6.33 + Y * 8.31, Y, -X, 1.5, 2.27, 0.17, 0.18, "index", k=1)
        if not m.lod:
            for h in [4.95, 5.82, 6.69, 7.56]:
                m.turned(
                    p, z, [(h - 0.19, 8.24), (h, 8.376), (h + 0.18, 8.24)], "nickel", 28, closed=True
                )
    else:
        m.turned(p, z, [(-0.62, 12.0), (3.5, 12.0), (3.5, 8.2), (8.75, 7.6)], "metal", n)
    slot_shell(m, p + z * 8.33, z, -X, 6.92, 7.52, 6.49)
    m.turned(p, z, [(8.2, 6.55), (11.07, 6.55), (11.27, 6.29)], "gasket", n)
    if m.lod < 2:
        m.turned(
            p, z, [(11.04, 6.51), (11.64, 6.51), (11.7, 5.84), (11.23, 5.84)], "index", n, closed=True
        )
    m.rod(p + z * 11.08, p + z * 11.43, 6.03, "blue", n)
    for k in range(ncontacts):
        a = radians(90 + k * 72)
        pos = p + (-X * cos(a) + Y * sin(a)) * (3.84 if k < 5 else 0.0)
        if m.lod < 2:
            m.turned(pos, z, [(11.32, 1.35), (11.57, 1.35), (11.73, 1.09)], "shell", m.l(10, 7))
        m.turned(
            pos,
            z,
            [(11.38, 1.021), (13.85, 1.021), (14.34, 0.75), (14.48, 0.46)]
            if not m.lod
            else [(11.31, 1.04), (14.35, 0.88)],
            "gold",
            m.l(10, 7, 5),
        )


def fork(m, sign, start, end, height, thickness, depth, offset=0, slot=4.5):
    """Two open-sided mounting ears for the vehicle rails."""
    m.mark("Mounting lugs")
    k = m.l(10, 6, 4, 2, 0)
    w = end - start
    h = height / 2
    if k == 0:
        m.pad((sign * (start + w / 2), depth, offset), Y, -X, w, height, thickness, 0, "cast", k=0)
        return
    c = w * 0.55
    poly = [(0.0, -h), (w - 2.0, -h), (w, -h + 1.55), (w, -slot - 1.2), (w - 1.2, -slot)]
    poly.extend([(c - slot * cos(a), slot * sin(a)) for a in np.linspace(-pi / 2, pi / 2, k + 1)])
    poly += [(w - 1.2, slot), (w, slot + 1.2), (w, h - 1.55), (w - 2, h), (0, h)]
    m.panel((sign * start, depth, offset), Y, X * sign, poly, thickness, "cast")


def bus(m, tip, sign, modern=False):
    n = m.l(32, 20, 12, 8, 6)
    p = V(tip)
    axis = X * sign
    tangent = Y * sign
    if modern:
        r = 7.58
        base = 14.1
    else:
        r = 16.16
        base = 7.05
    m.mark(("J1" if sign > 0 else "J4") if modern else ("J804" if sign > 0 else "J801"))
    if m.lod >= 3:
        m.turned(
            p,
            axis,
            [(-base - 0.74, r + 1.5), (-0.3, r)],
            "shell",
            n,
            cap="bore" if modern else "glass",
        )
        return
    if modern:
        m.turned(
            p, axis, [(-base - 1.04, 10.3), (-base + 1.37, 10.3), (-base + 1.98, 9.66)], "metal", 6
        )
        m.turned(p, axis, [(-base + 1.21, 8.7), (-base + 3.37, 8.7)], "shell", n)
        if m.lod == 0:
            for i in range(3):
                a = radians(i * 120 + 30)
                d = Z * cos(a) + tangent * sin(a)
                m.rod(p - axis * 3.04 + d * 6.77, p - axis * 3.04 + d * 8.65, 1.0, "nickel", 10, 0.18)
    else:
        m.turned(
            p,
            axis,
            [(-base - 1.12, r + 2.66), (-base + 1.98, r + 2.66), (-base + 2.43, r + 2.2)],
            "cast",
            n,
        )
        m.turned(p, axis, [(-base + 2.2, r + 1.33), (-base + 3.71, r + 1.33)], "metal", n)
        if m.lod < 2:
            for j in range(4):
                a = radians(j * 90 + 44)
                side = Z * cos(a) + tangent * sin(a)
                origin = p + side * (r + 1.25) - axis * (base - 2.72)
                m.pad(origin, axis, side, 4.4, 7.26, 4.56, 1.1, "shell", edge=0.3, k=m.l(2, 1))
                if m.lod == 0:
                    cap_screw(m, origin + axis * 2.24, axis, 1.68, "metal", phase=0.72 * j)
    start = -base + (2.6 if modern else 2.98)
    inside = r - 1.31
    front = -5.55 if modern else -1.28
    m.turned(
        p,
        axis,
        [(start, r), (-0.47, r), (0.0, r - 0.44), (0.0, inside), (start, inside)],
        ["shell", "metal", "metal", "shell", "shell"],
        n,
        closed=True,
    )
    m.turned(
        p,
        axis,
        [(start - 0.06, inside + 0.25), (front, inside + 0.25)],
        "bore",
        n,
        cap="bore" if modern else "glass",
    )
    if m.lod >= 2:
        return
    # Key in the shell, and contact wells in the insulating insert.
    m.pad(p + axis * (front * 0.55) + Z * inside, Z, axis, -front + 1.18, 2.7, 1.39, 0, "shell", k=0)
    rows = (
        [
            (-3.55, (0.0,)),
            (-1.775, (-3.07, 3.07)),
            (0.0, (0.0,)),
            (1.775, (-3.07, 3.07)),
            (3.55, (0.0,)),
        ]
        if modern
        else [
            (-9.1, (-4.72, 0, 4.72)),
            (-4.53, (-7.08, -2.36, 2.36, 7.08)),
            (0.0, (-9.44, -4.72, 0, 4.72, 9.44)),
            (4.54, (-7.08, -2.36, 2.36, 7.08)),
            (9.08, (-2.36, 2.36)),
        ]
    )
    for dy, cols in rows:
        for dx in cols:
            pt = p + tangent * dx + Z * dy + axis * front
            if modern:
                m.rod(pt - axis * 0.22, pt + axis * 4.22, 0.71, "gold", m.l(9, 6), 0.19)
            elif m.lod == 0:
                m.turned(
                    pt,
                    axis,
                    [(-0.21, 1.33), (0.18, 1.33), (0.22, 1.08), (0.18, 0.88)],
                    ["shell", "metal", "shell"],
                    9,
                    cap="bore",
                )
            else:
                m.rod(pt - axis * 0.18, pt + axis * 0.12, 1.14, "bore", 6)


def recessed_cover(m, normal, hint, pos, w, h, stamp):
    m.mark("Identification plate")
    k = m.l(2, 1, 0, 0, 0)
    n = V(normal)
    m.pad(pos, n, hint, w, h, 0.68, 0.74, "nickel", face=stamp, edge=0.13, k=k)
    if m.lod < 2:
        for direction in (-1, 1):
            cap_screw(
                m,
                V(pos) + V(hint) * direction * (w * 0.5 - 1.6) + n * 0.31,
                n,
                1.17,
                "metal",
                phase=1.11 * direction,
            )
