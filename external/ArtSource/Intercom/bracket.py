"""Folded stand-off for the LAV troop bay. Datum is the FFCS rear centre.
The folded outer flanges follow the measured 0.698 slope. The remote jack
mounting centre is 104 mm to the operator's left along the face.
"""

TRAY = "Bracket_Slope"
BOLT_Y = 5.14


def bracket(m):
    m.mark("Folded steel")
    k = m.l(8, 5, 3, 1, 0)

    # Parallel front and rear folds joined by the tapered return. Form the
    # entire constant-gauge section in one piece with no coincident faces.
    def cross(z):
        rear = 0.698 * z - 42.0

        def edge(inside):
            t = 2.0 if inside else 0.0
            b = t * sqrt(1 + 0.698**2)
            if not k:
                return [(104.0 - t, rear + b), (104.0 - t, -t)]
            pts = [(89.0, rear + b)]
            for i in range(k + 1):
                a = pi * 0.5 * i / k
                pts.append((100.22 + (3.78 - t) * sin(a), rear + 3.78 - (3.78 - b) * cos(a)))
            for i in range(k + 1):
                a = pi * 0.5 * i / k
                pts.append((100.22 + (3.78 - t) * cos(a), -3.78 + (3.78 - t) * sin(a)))
            return pts

        def arc(inner):
            r = edge(inner)
            return r + [(-x, y) for x, y in reversed(r)]

        shape = arc(False) + arc(True)[::-1]
        return [V((x + 28.0, y, z)) for x, y in shape]

    levels = [cross(q) for q in (-48.0, 48.0)]
    ids = [[m.vert(p) for p in row] for row in levels]
    n = len(ids[0])
    for i in range(n):
        j = (i + 1) % n
        loop = [ids[0][i], ids[0][j], ids[1][j], ids[1][i]]
        verts = [m.vertices[v] for v in loop]
        # Planar stock coordinates on the web and both returns. Corners
        # project to their longest local direction to avoid degenerate UVs.
        d = verts[1] - verts[0]

        def coord(q):
            u = (q.x - 28.0) / 211.0 if abs(d.x) > abs(d.y) else (q.y + 38.0) / 133.0
            return (0.5 + u, 0.5 + q.z / 129.0)

        m.face(loop, [coord(q) for q in verts], "cast", flat=not k)
    for side in range(2):
        verts = levels[side]
        triangles = tessellate_polygon([[V((q.x, q.y, 0)) for q in verts]])
        for tri in triangles:
            order = list(tri if side else tri[::-1])
            m.face(
                [ids[side][j] for j in order],
                [
                    (0.5 + (verts[j].x - 28.0) / 211.0, 0.5 + (verts[j].y + 38.0) / 136.0)
                    for j in order
                ],
                "cast",
                True,
            )
    fork_bolts(m)


def fork_bolts(m):
    if m.lod == 4:
        return
    for sign in (-1, 1):
        m.mark("Fork fasteners")
        p = V((sign * 68.10, 0.0, BOLT_Y))
        if m.lod < 3:
            # M8 shank, narrow thrust washer, spring washer and a 13 mm hex.
            m.rod(p - Y * 0.11, p + Y * 8.22, 3.89, "shell", m.l(16, 10, 7))
            m.turned(
                p,
                Y,
                [(8.09, 7.46), (8.21, 7.60), (9.39, 7.60), (9.55, 7.41)]
                if m.lod < 2
                else [(8.09, 7.58), (9.55, 7.58)],
                "nickel",
                m.l(28, 16, 9),
            )
            if m.lod < 2:
                m.turned(p, Y, [(9.5, 6.42), (10.03, 6.42), (10.15, 6.29)], "shell", m.l(22, 14))
        if m.lod < 2:
            head = [(10.04, 7.49), (14.60, 7.49), (15.22, 6.45)]
        elif m.lod == 2:
            head = [(9.51, 7.49), (15.2, 7.49)]
        else:
            head = [(-0.10, 3.92), (8.19, 3.92), (8.19, 7.61), (15.2, 7.32)]
        m.turned(p, Y, head, "nickel", 6, rot=0.29 + sign * 0.48)
        if m.lod == 0:
            for a in (0.0, 2 * pi / 3, 4 * pi / 3):
                v = V((cos(a + 0.29 + sign * 0.48), 0, sin(a + 0.29 + sign * 0.48)))
                m.pad(p + Y * 15.26 + v * 4.61, Y, v, 1.94, 0.47, 0.18, 0.19, "metal", edge=0.04, k=2)
