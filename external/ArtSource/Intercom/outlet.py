"""Unmarked insulated five-contact outlet for remote crew positions.
Its plate is an original gameplay fitting. The socket uses the VIC-1 geometry.
"""

OUTLET = "Outlet_Audio"
JACK = {"i_audio": ((0.0, 17.62, 0.0), Y)}
MOVING[OUTLET] = ()


def outlet_frame(m):
    """Single annular moulding. Broad vertical sides surround a deep open throat."""
    k = m.l(64, 36, 20, 12, 8)
    angles = [i * 2 * pi / k for i in range(k)]
    if k >= 20:
        na, nc, nb = m.l((4, 7, 5), (2, 4, 3), (1, 2, 2))
        # Allocate vertices at the corner tangencies, including the front roll.
        a = atan2(15.45, 23.0)
        b = atan2(20.0, 18.45)
        first = [a * i / na for i in range(na)]
        first.extend(
            [
                atan2(15.45 + 4.55 * sin(i * pi / 2 / nc), 18.45 + 4.55 * cos(i * pi / 2 / nc))
                for i in range(nc)
            ]
        )
        first.extend([b + (pi / 2 - b) * i / nb for i in range(nb)])
        half = first + [pi / 2] + [pi - t for t in first[-1:0:-1]]
        angles = half + [a + pi for a in half]
        assert len(angles) == k
    if k == 8:
        angles = [0, 0.71, pi / 2, pi - 0.71, pi, pi + 0.71, pi * 1.5, pi * 2 - 0.71]

    def square(h, b):
        # Intersect each radial cut with the straight sides or the corner arc.
        row = []
        for t in angles:
            x, y = cos(t), sin(t)
            w, l = 23.0 - b, 20.0 - b
            r = 4.55 - b
            if k == 8:
                r = 0.45
            c, d = w - r, l - r
            sx, sy = abs(x), abs(y)
            a = min(w / max(sx, 1e-8), l / max(sy, 1e-8))
            if a * sx > c and a * sy > d:
                u = c * sx + d * sy
                a = u + sqrt(max(0, u * u - c * c - d * d + r * r))
            row.append(V((-a * x, h, a * y)))
        return row

    def circle(h, r):
        return [Y * h + (-X * cos(t) + Z * sin(t)) * r for t in angles]

    m.mark("Rear insulator")
    m.pad(
        (0.0, 1.23, 0.0),
        Y,
        -X,
        45.76,
        39.76,
        2.46,
        4.42,
        "gasket",
        edge=0.48,
        k=m.l(5, 3, 1, 1, 0),
        face="plastic",
    )
    m.mark("Recessed surround")
    if m.lod < 2:
        profiles = [
            square(1.6, 0.72),
            square(2.54, 0),
            square(3.93, 0),
            square(4.26, 0.54),
            square(15.68, 1.03),
            square(17.1, 1.44),
            square(17.82, 2.16),
            circle(17.82, 14.98),
            circle(18.18, 14.66),
            circle(18.85, 14.4),
            circle(18.85, 13.79),
            circle(18.29, 13.33),
            circle(3.42, 13.05),
            circle(1.6, 13.05),
        ]
        mats = [
            "gasket",
            "gasket",
            "plastic",
            "plastic",
            "plastic",
            "plastic",
            "plastic",
            "gasket",
            "gasket",
            "plastic",
            "plastic",
            "gasket",
            "gasket",
            "gasket",
        ]
        if m.lod == 1:
            keep = (0, 1, 3, 4, 6, 7, 9, 10, 11, 13)
            profiles = [profiles[i] for i in keep]
            mats = [mats[i] for i in keep]
    else:
        profiles = [
            square(1.56, 0),
            square(16.87, 0.74),
            square(18.33, 1.72),
            circle(18.33, 13.91),
            circle(2.04, 13.31),
        ]
        mats = ["plastic", "plastic", "plastic", "gasket", "gasket"]
        if m.lod >= 3:
            profiles = [profiles[0], profiles[2], profiles[3], profiles[4]]
            mats = ["plastic", "plastic", "gasket", "gasket"]
    ease = steps([row[0] for row in profiles] + [profiles[0][0]])
    outer = steps(profiles[0] + [profiles[0][0]])
    start = len(m.faces)
    start_uv = len(m.texture)
    m.skin(profiles, mats, closed=True, along=ease, around=outer)
    # Give each side wall its own full-resolution panel to control grain scale.
    wall = m.l(3, 2, 0, 0, 0)
    flat = m.l(6, 4, 2, 1, 1)
    for j in range(wall * k, flat * k):
        verts = [m.vertices[i] for i in m.faces[start + j]]
        q = sum(verts, V()) * 0.25
        centre = atan2(q.z, -q.x)
        turn = round(centre / (pi * 0.5)) * (pi * 0.5)
        tangent = X * sin(turn) + Z * cos(turn)
        for h, point in enumerate(verts):
            m.texture[start_uv + 4 * j + h] = uv(
                "plastic", 0.5 + tangent.dot(point) / 48.0, point.y / 19.0
            )
    # Project the flat face directly across the sheet to preserve grain density.
    for j in range(flat * k, (flat + 1) * k):
        for h, idx in enumerate(m.faces[start + j]):
            q = m.vertices[idx]
            m.texture[start_uv + 4 * j + h] = uv("plastic", 0.5 - q.x / 46.0, 0.5 + q.z / 40.0)
    if m.lod < 3:
        m.mark("Fasteners")
        for sign in (-1, 1):
            q = X * (17.58 * sign) + Y * 17.82
            n = m.l(20, 12, 7)
            if m.lod < 2:
                m.turned(
                    q,
                    Y,
                    [
                        (-0.34, 2.89),
                        (0.04, 3.08),
                        (0.42, 2.95),
                        (0.57, 2.73),
                        (0.51, 2.49),
                        (0.18, 2.33),
                    ],
                    "gasket",
                    n,
                    cap="bore",
                )
                m.turned(
                    q,
                    Y,
                    [(0.09, 2.22), (0.44, 2.22), (0.61, 1.94)],
                    "nickel",
                    n,
                    cap="slot",
                    rot=sign * 0.58 + 0.14,
                )
            else:
                m.rod(
                    q - Y * 0.13, q + Y * 0.74, 2.34, "nickel", n, cap="slot", rot=sign * 0.58 + 0.14
                )


def outlet(m):
    outlet_frame(m)
    start = len(m.vertices)
    socket(m, (0.0, 0.0, -17.62), 5)
    # Rotate the actual bottom socket to the plate normal, preserving its keyway.
    for i in range(start, len(m.vertices)):
        x, y, z = m.vertices[i]
        m.vertices[i] = V((x, -z, y))
    m.tags[:] = ["J1" if name == "J802" else name for name in m.tags]
