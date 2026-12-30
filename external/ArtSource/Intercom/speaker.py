"""LS-671 interior assembly on the existing mounting shelf.
Design space is in millimetres. +Y points out of the speaker, Z up.
Source arrays include just the radio artist's housing, rail, grille and controls.
No lead, coil, handset, live script, clip-on jaw or RF hardware is in the data.
"""

SPEAKER = "Speaker_LS671"
MX_DATA = globals().get("MX_DATA", ROOT.parent / "RT1523" / "Reforger" / "Data")
LS_REST = V((-86.0, 106.94, -244.67))
LS_INFO = {
    "i_headset": ((74.0, 55.25, -287.0), Y),
    "i_ls_switch": ((70.5, 45.55, -188.0), Y),
    "i_ls_volume": ((-10.35, 43.79, -287.0), Y),
    "i_ls_lamp": ((-7.0, 54.3, -178.0), Y),
    "i_cable": ((52.0, 12.0, -315.0), -Z),
    "i_handset": (LS_REST, Y),
}
MOVING[SPEAKER] = ("i_ls_switch", "i_ls_volume", "i_ls_lamp")
LS_KEYS = ("Speaker body",) + MOVING[SPEAKER]


def speaker_swatches():
    swatches.clear()
    swatches.update(
        {
            "od": [0.00341796875, 0.424560546875, 0.279296875, 0.12939453125],
            "dark": [0.49560546875, 0.123291015625, 0.291015625, 0.129150390625],
            "gun": [0.203857421875, 0.006103515625, 0.10107421875, 0.087646484375],
            "gasket": [0.00341796875, 0.0048828125, 0.193603515625, 0.0888671875],
            "insulator": [0.28955078125, 0.38671875, 0.068603515625, 0.061767578125],
            "steel": [0.213134765625, 0.26318359375, 0.14208984375, 0.1162109375],
            "blacksteel": [0.420166015625, 0.47412109375, 0.09912109375, 0.079833984375],
            "nick": [0.362060546875, 0.262451171875, 0.122314453125, 0.116943359375],
            "lsSerrate": [0.49609375, 0.01513671875, 0.11865234375, 0.0361328125],
            "lsFlute": [0.88525390625, 0.01611328125, 0.08544921875, 0.0322265625],
            "lsBraid": [0.62060546875, 0.01953125, 0.11083984375, 0.03173828125],
            "lsRidge": [0.95947265625, 0.654296875, 0.033203125, 0.0556640625],
            "lsCloth": [0.95947265625, 0.615234375, 0.0361328125, 0.033203125],
            "lsLED": [0.416015625, 0.70703125, 0.02685546875, 0.0244140625],
            "lsUnlit": [0.3857421875, 0.69287109375, 0.0185546875, 0.0185546875],
            "lsDot": [0.70361328125, 0.6669921875, 0.017578125, 0.01708984375],
            "lsJacket": [0.95947265625, 0.5908203125, 0.0302734375, 0.0185546875],
            "hex": [0.500244140625, 0.4375, 0.02978515625, 0.02978515625],
            "ph": [0.791748046875, 0.007568359375, 0.041259765625, 0.041259765625],
            "brass": [0.33154296875, 0.750244140625, 0.0595703125, 0.053466796875],
            "gold": [0.83984375, 0.010986328125, 0.037841796875, 0.037841796875],
            "pit": [0.900146484375, 0.27197265625, 0.064697265625, 0.05224609375],
            "blue": [0.604736328125, 0.313232421875, 0.073974609375, 0.066162109375],
            "rubber": [0.21240234375, 0.694580078125, 0.1123046875, 0.109130859375],
            "knurl": [0.74462890625, 0.04345703125, 0.040283203125, 0.072998046875],
            "lsGrille": [0.33203125, 0.69482421875, 0.0478515625, 0.0478515625],
            "lsBezel": [0.3984375, 0.75927734375, 0.0439453125, 0.0439453125],
            "lsOn": [0.3984375, 0.7373046875, 0.0322265625, 0.01611328125],
            "lsOff": [0.95947265625, 0.7158203125, 0.0341796875, 0.01611328125],
            "lsPower": [0.18701171875, 0.400390625, 0.0654296875, 0.01708984375],
            "lsVolume": [0.60498046875, 0.2744140625, 0.08984375, 0.03173828125],
            "lsJ2": [0.3857421875, 0.71728515625, 0.0244140625, 0.01416015625],
        }
    )
    for new, src in {
        "metal": "steel",
        "nickel": "nick",
        "shell": "gun",
        "bore": "pit",
        "index": "lsLED",
        "slot": "ph",
    }.items():
        swatches[new] = swatches[src]


def stitch_grille(a, b, c, d, t):
    """Split six chords where the stamped slots meet a long boundary edge.
    Corner UVs and normals are interpolated on that same edge."""
    counts = Counter(
        tuple(sorted((int(u), int(v)))) for f in b[2718:3578] for u, v in zip(f, f[[1, 2, 0]])
    )
    open_edges = {key for key, num in counts.items() if num == 1}
    ring = np.array(sorted({i for edge in open_edges for i in edge}))
    extra = []
    for k in range(2718, 3578):
        f = b[k].copy()
        for n in range(3):
            p, q, r = n, (n + 1) % 3, (n + 2) % 3
            i, j = f[p], f[q]
            if tuple(sorted((i, j))) not in open_edges:
                continue
            w = a[j] - a[i]
            if w @ w < 400:
                continue
            h = a[ring] - a[i]
            s = (h @ w) / (w @ w)
            on = np.flatnonzero(
                (s > 0.00001) & (s < 0.99999) & (np.linalg.norm(h - s[:, None] * w, axis=1) < 0.00015)
            )
            if not len(on):
                continue
            chain = [(0.0, i)] + [(s[x], ring[x]) for x in on[np.argsort(s[on])]] + [(1.0, j)]
            tex = c[3 * k : 3 * k + 3].copy()
            normal = d[3 * k : 3 * k + 3].copy()

            def sub(values, lo, hi):
                left, right = values[p], values[q]
                return [left * (1.0 - lo) + right * lo, left * (1.0 - hi) + right * hi, values[r]]

            for n1, ((lo, u), (hi, v)) in enumerate(zip(chain, chain[1:])):
                face = [u, v, f[r]]
                mat = sub(tex, lo, hi)
                nor = sub(normal, lo, hi)
                if n1 == 0:
                    b[k] = face
                    c[3 * k : 3 * k + 3] = mat
                    d[3 * k : 3 * k + 3] = nor
                else:
                    extra.append((face, mat, nor))
            break
    assert len(extra) == 112
    faces, tex, nor = zip(*extra)
    return (
        np.vstack((b, faces)),
        np.vstack((c, np.concatenate(tex))),
        np.vstack((d, np.concatenate(nor))),
        np.r_[t, np.zeros(len(faces), dtype=t.dtype)],
    )


def ls_far_body(m):
    m.mark("Speaker body")
    contour = [
        (-57.0, -57.0),
        (-47.0, -68.0),
        (47.0, -68.0),
        (57.0, -57.0),
        (57.0, 46.0),
        (52.0, 63.0),
        (46.0, 70.0),
        (-46.0, 70.0),
        (-52.0, 63.0),
        (-57.0, 46.0),
    ]
    m.panel((32.0, 2.925, -235.0), Y, -X, contour, 74.15, "od")
    if m.lod > 2:
        for direction in (-1.0, 1.0):
            x = 32.0 + direction * 54.5
            m.rod((x, 34.0, -211.0), (x, 63.85, -211.0), 8.42, "od", m.l(0, 0, 0, 6, 4))


def ls_returns(m):
    """Back the four pressed guards into the housing, following the actual fold.
    Recess the support land behind the front plane so the pressed steel still
    reads as a separate layer, including at the pilot and handset connection.
    """
    if m.lod > 2:
        return
    m.mark("Corner returns")
    upper = [
        (61.79, -167.37),
        (70.84, -163.82),
        (78.27, -163.81),
        (82.4, -165.24),
        (86.53, -169.18),
        (87.97, -173.55),
        (87.97, -181.9),
        (76.0, -181.65),
        (62.0, -178.0),
    ]
    lower = [
        (88.62, -272.82),
        (91.75, -278.99),
        (92.66, -285.37),
        (91.29, -290.84),
        (79.51, -303.57),
        (74.35, -305.37),
        (65.9, -304.24),
        (59.85, -302.18),
        (60.25, -280.0),
        (72.0, -275.0),
    ]
    if m.lod == 2:
        upper = [upper[i] for i in (0, 2, 4, 6, 8)]
        lower = [lower[i] for i in (0, 2, 3, 4, 5, 7, 9)]
    for sign in (-1.0, 1.0):
        if m.lod == 2:
            for lip, tip in (
                (
                    [
                        (62.0, -167.2),
                        (77.9, -163.65),
                        (87.8, -170.4),
                        (88.0, -182.0),
                        (85.7, -182.0),
                        (85.55, -171.4),
                        (77.38, -166.0),
                        (62.0, -169.45),
                    ],
                    55.67,
                ),
                (
                    [
                        (88.95, -273.0),
                        (92.85, -285.82),
                        (91.17, -291.0),
                        (79.47, -303.6),
                        (73.98, -305.41),
                        (60.0, -302.07),
                        (60.48, -299.99),
                        (73.82, -303.07),
                        (78.21, -301.81),
                        (89.18, -289.94),
                        (90.41, -285.72),
                        (86.82, -273.7),
                    ],
                    61.2,
                ),
            ):
                m.panel(
                    (32.0, (tip + 38.7) / 2, 0.0),
                    Y,
                    -X,
                    [(sign * (x - 32.0), z) for x, z in lip],
                    tip - 38.7,
                    "od",
                )
        for shape in (upper, lower):
            # The front face of the land is at 39.57. Guard roots start at 39.09.
            m.panel((32.0, 38.29, 0.0), Y, -X, [(sign * (x - 32.0), z) for x, z in shape], 2.56, "od")


def ls_slot_shadow(m):
    """Carry LOD0 slot width and taper through the first transition.
    Use small closed insets in the opaque backing, sharing the dark well UV.
    """
    if m.lod not in (1, 2):
        return
    m.mark("Grille slot shadow")
    for j in range(-5, 6):
        x = 32.0 + 6.65 * j
        for sign in (-1.0, 1.0):

            def slot(a, b):
                m.pad(
                    (x, 56.80, -229.0 + sign * (a + b) / 2), Y, -X, 1.78, b - a, 0.33, 0.0, "pit", k=0
                )

            slot(1.44, 17.99)
            if abs(j) < 5:
                slot(21.47, (38.0, 37.0, 35.0, 32.0, 26.0)[abs(j)])


def ls_seat_rail(a, b, lod):
    """Fit the archived speaker carrier onto the existing receiver shelf.

    The original combined geometry put both steel sheets in the same plane.
    The bare shelf has a front edge at -38.0 and upper face at -237.98.
    The two outer holes are at +/-100,-54. The middle bore is at -47,-67.
    Offset by two micrometres at bearing surfaces to keep the solids distinct.
    """

    def ids(start, end):
        return np.unique(b[start:end])

    if lod == 2:
        a[ids(84, 96), 1] += 3.972
        return
    if lod > 2:
        return
    back, rail, feet, ears = (852, 4522, 4590, 5070) if lod == 0 else (564, 1592, 1620, 1764)
    # Keep the recessed rear plate just under the seat and preserve the rack datum.
    q = ids(back, 920 if not lod else 592)
    a[q[a[q, 1] < -37.0], 1] += 3.16
    a[ids(rail, feet), 1] += 3.192
    a[ids(feet, ears), 2] += 3.312
    row = 160 if not lod else 48
    for j in range(3):
        base = feet + j * row
        pad = ids(base, base + (68 if not lod else 28))
        # Extend the front bend until it meets the upright rail.
        a[pad[a[pad, 1] > -45.0], 1] += 2.09
        if j == 1:
            fastener = ids(base + (68 if not lod else 28), base + row)
            a[fastener, 1] -= 13.0
    upright = ids(ears, 5550 if not lod else 1908)
    a[upright, 1] += 3.192
    a[upright[a[upright, 2] < -234.0], 2] += 0.62


def ls_shell(m):
    """Use original split corner normals except where an island has been closed."""
    lod = m.lod
    with np.load(globals().get("SOURCE", ROOT) / "SpeakerShell.npz", allow_pickle=False) as archive:
        a, b, c, d, t = [
            archive[s + str(lod)] for s in ("vertices", "triangles", "uv", "normals", "tags")
        ]
    ls_seat_rail(a, b, lod)
    if lod == 0:
        b, c, d, t = stitch_grille(a, b, c, d, t)
        # Seat the original washers against the angle below the shelf.
        for idx in (4658, 4818, 4978):
            a[np.unique(b[idx : idx + 92]), 2] -= 0.16
    if lod < 2:
        for idx in (4094, 4274) if lod == 0 else (1420, 1492):
            a[np.unique(b[idx : idx + (56 if lod == 0 else 20)]), 1] -= 0.18
    if lod < 3:
        # Supersede only the small grey thumb heads. Keep the long tubes.
        # Reindex the body after removing both whole, disjoint islands.
        mask = np.ones(len(b), dtype=bool)
        if lod == 0:
            mask[1244:1412] = False
            mask[1908:2076] = False
        elif lod == 1:
            # Flat face of the grille. Curved border normals must not spill
            # across the whole stamped surface in oblique light.
            front = np.flatnonzero(np.all(a[b, 1] > 56.835, axis=1))
            front = front[(front >= 1078) & (front < 1200)]
            assert len(front) == 19, len(front)
            for ix in front:
                d[ix * 3 : ix * 3 + 3] = [0.0, 1.0, 0.0]
                for j, point in enumerate(a[b[ix]]):
                    c[ix * 3 + j] = uv(
                        "od", 0.5 + (point[0] - 32.0) / 100.0, 0.5 + (point[2] + 229.0) / 100.0
                    )
            # Shade the green lens as a shallow dome after removing its bevel.
            for ix in range(2108, 2140):
                pts = a[b[ix]]
                if np.all(pts[:, 1] > 55.1):
                    for j, q in enumerate(pts):
                        v = V(((q[0] + 7.0) * 0.112, 1.0, (q[2] + 178.0) * 0.112))
                        d[ix * 3 + j] = v.normalized()
            mask[624:684] = False
            mask[828:888] = False
        elif lod == 2:
            for ix in range(48, 84):
                if np.all(a[b[ix], 1] > 56.82):
                    for j, q in enumerate(a[b[ix]]):
                        c[3 * ix + j] = uv(
                            "od", 0.5 + (q[0] - 32.0) / 102.0, 0.5 + (q[2] + 229.0) / 102.0
                        )
            mask[:12] = False
        keep, idx = np.unique(b[mask].ravel(), return_inverse=True)
        a, b, t = a[keep], idx.reshape((-1, 3)), t[mask]
        c, d = c[np.repeat(mask, 3)], d[np.repeat(mask, 3)]
        m.vertices = [V(p) for p in a]
        m.faces = [tuple(int(i) for i in f) for f in b]
        m.texture = list(map(tuple, c))
        m.archived_normals = d
        m.flat = [True] * len(b)
        m.tags = [LS_KEYS[k] for k in t]
        m.surface_names = ["MX12275"] * len(b)
        if lod < 2:
            # Front printing is made solid, backed into the enamel.
            start = m.l(2248 - 336, 1000 - 120)
            for j in range(start, start + 10, 2):
                top = [*m.faces[j], m.faces[j + 1][2]]
                low = [m.vert(m.vertices[k] - Y * 0.32) for k in top]
                for k in range(4):
                    ids = [low[k - 1], low[k], top[k], top[k - 1]]
                    m.mark("Legend edge")
                    m.face(ids, [(0, 0), (1, 0), (1, 1), (0, 1)], "od", True)
                m.cap(low, "od", back=True)
        else:
            # Connect the coarse front controls and rail to their mounting.
            ls_far_body(m)
            for sign in (-1.0, 1.0):
                q = V((32.0 + 54.5 * sign, 0.0, -211.0))
                m.mark("Captive thumb screw")
                m.rod(q - Y * 31.0, q + Y * 58.0, 6.6, "od", 8)
                m.rod(q + Y * 57.65, q + Y * 64.12, 9.27, "od", 8)
                m.mark("Grille feet")
                m.pad((32.0 + 19.25 * sign, 48.0, -289.5), Y, -X, 13.03, 28.76, 16.99, 0.0, "od", k=0)
            m.pad((32.0, 47.0, -295.95), Y, -X, 30.0, 16.0, 15.79, 0.0, "od", k=0)
            for x, z in ((32.0, -180.0), (32.0, -278.3), (-19.0, -229.0), (83.0, -229.0)):
                m.rod((x, 39.74, z), (x, 56.9, z), 6.1, "od", 7, cap="dark")
            m.mark("Bezel")
            m.turned(
                (-7.0, 39.56, -178.0),
                Y,
                [(-0.22, 7.44), (16.05, 7.44), (16.05, 4.28), (-0.22, 4.28)],
                "blacksteel",
                9,
                closed=True,
            )
            m.rod((-7.0, 53.29, -178.0), (-7.0, 55.12, -178.0), 4.62, "lsUnlit", 9)
            m.rod((70.5, 39.5, -188.0), (70.5, 46.0, -188.0), 4.11, "gun", 6)
            m.rod((-10.35, 39.6, -287.0), (-10.35, 49.12, -287.0), 6.2, "gun", 7)
        sw = V(LS_INFO["i_ls_switch"][0])
        off = Matrix.Rotation(radians(-25), 3, X)
        swivel = {int(i) for f, k in zip(b, t) if k == 1 for i in f}
        for j in swivel:
            m.vertices[j] = sw + off @ (m.vertices[j] - sw)
        d[np.repeat(t == 1, 3)] = d[np.repeat(t == 1, 3)] @ np.asarray(off).T
        # The pilot's moving core stays captured behind the front lens.
        # A dark shaft keeps the core physically supported in both positions.
        m.mark("i_ls_lamp")
        m.rod((-7.0, 38.1, -178.0), (-7.0, 52.61, -178.0), 2.41, "blacksteel", m.l(12, 7, 5))
        return

    # Restore the common panel plane at every distance. The combined installation's
    # original two far boxes extended 9 mm forward into the controls.
    m.mark("Speaker body")
    ls_far_body(m)
    m.rod(
        (32.0, 39.0, -229.0), (32.0, 56.85, -229.0), 49.0, "dark", m.l(0, 0, 0, 9, 6), cap="lsGrille"
    )
    m.pad((2.0, -35.938, -230.0), Y, -X, 216.0, 44.0, 4.12, 0.0, "dark", k=0)
    for title, p, tip, r, jacket, cover in [
        (
            "i_ls_volume",
            (-10.35, 44.18, -287.0),
            (-10.35, 57.58, -287.0),
            8.87,
            "lsSerrate",
            "rubber",
        ),
        ("i_ls_lamp", (-7.0, 40.0, -178.0), (-7.0, 54.31, -178.0), 4.24, "blacksteel", "lsLED"),
        ("i_ls_switch", (70.5, 44.0, -188.0), (70.5, 55.6, -192.71), 2.21, "nick", "nick"),
    ]:
        m.mark(title)
        m.rod(p, tip, r, jacket, m.l(0, 0, 0, 6, 4), cap=cover)
    m.mark("Bezel")
    m.rod((70.5, 39.0, -188.0), (70.5, 46.0, -188.0), 5.6, "gun", 5)
    m.turned(
        (-7.0, 39.0, -178.0),
        Y,
        [(0.0, 7.1), (15.91, 7.1), (16.04, 4.11)],
        "blacksteel",
        6,
        cap="lsUnlit",
    )
    m.rod((-10.35, 39.0, -287.0), (-10.35, 48.0, -287.0), 6.31, "gun", 5)


def ls_plate(m, origin, axis, hint, outline, holes, d, trim="bracket", wall=None):
    """Solid sheet with punched through-bores. Rings share the cap boundary."""
    ex, ey, ez = basis(axis, hint)
    org = V(origin)
    coords, edges = [], []
    planar = []
    for i, ring in enumerate([outline] + list(holes)):
        contour = ring if i == 0 else ring[::-1]
        levels = [[org + ex * x + ey * y + ez * t for x, y in contour] for t in (-d / 2.0, d / 2.0)]
        indices = m.skin(
            levels, wall if wall and i else trim, around=steps(levels[0] + [levels[0][0]])
        )
        coords.extend(contour)
        edges.append(indices)
        planar.append([V((x, y, 0.0)) for x, y in contour])
    lo = np.min(coords, axis=0)
    hi = np.max(coords, axis=0)
    uvlocal = [tuple((p - lo) / (hi - lo)) for p in coords]
    faces = tessellate_polygon(planar)
    for side in range(2):
        ids = [j for group in edges for j in group[side]]
        for tri in faces:
            a, b, c = [V(coords[j]) for j in tri]
            order = tri if ((b - a).cross(c - a) > 0) == bool(side) else tri[::-1]
            m.face([ids[t] for t in order], [uvlocal[t] for t in order], trim, True)


def ls_holder(m):
    # Bridge rises to the underside of the handset hinge. Inside cheek span
    # clears the existing 19.44 mm pin and leaves the spring behind the lip.
    m.mark("Holder bridge")
    target = LS_REST + V((0.0, -15.65, 21.94))
    if m.lod < 3:
        # Radius the two punched bends without closing the spring slot.
        k = m.l(6, 4, 2)

        def bend(r):
            return [
                (9.54 + r * cos(j * pi / (2 * k)), -2.05 + r * sin(j * pi / (2 * k)))
                for j in range(k + 1)
            ]

        outer = bend(3.05)
        inner = bend(1.05)
        ring = outer + [(-x, y) for x, y in outer[::-1]] + [(-x, y) for x, y in inner] + inner[::-1]
        m.panel(target, Z, X, ring, 35.88, "od")
    else:
        m.pad(target, Y, -X, 24.78, 35.88, 2.0, 0.0, "od", edge=0.0, k=0)
    contour = m.l(
        [
            (23.44, -151.14),
            (23.44, -155.2),
            (24.32, -165.49),
            (31.85, -206.24),
            (33.46, -215.63),
            (36.68, -224.7),
            (42.01, -232.72),
            (49.83, -238.03),
            (57.49, -240.67),
            (91.19, -240.67),
            (91.19, -204.79),
            (80.28, -204.79),
            (71.7, -204.21),
            (64.1, -201.77),
            (57.43, -197.46),
            (52.15, -191.38),
            (48.21, -183.35),
            (38.4, -160.52),
            (38.4, -151.14),
        ],
        [
            (23.44, -151.14),
            (24.32, -165.49),
            (33.46, -215.63),
            (38.81, -228.14),
            (49.83, -238.03),
            (57.49, -240.67),
            (91.19, -240.67),
            (91.19, -204.79),
            (73.37, -204.79),
            (61.52, -200.27),
            (50.7, -189.34),
            (38.4, -160.52),
            (38.4, -151.14),
        ],
        [
            (23.44, -151.14),
            (33.46, -215.63),
            (49.83, -238.03),
            (91.19, -240.67),
            (91.19, -204.79),
            (67.37, -204.79),
            (50.7, -189.34),
            (38.4, -151.14),
        ],
        [
            (23.44, -151.14),
            (41.0, -238.03),
            (91.19, -240.67),
            (91.19, -204.79),
            (55.0, -199.3),
            (38.4, -151.14),
        ],
    )
    if m.lod < 3:
        contour = [(min(y, 89.46), z) for y, z in contour]
    for s in (-1.0, 1.0):
        m.mark("Bent return")
        m.panel((-86.0 + s * 11.49, 0.0, 0.0), X, Y, contour, 2.21, "od")
        # Mounting ears are below the shelf return, flat heads above.
        x = -86.0 + s * 22.0
        p = V((x, 32.33, -150.613))
        m.mark("Mounting feet")
        if m.lod < 2:
            outline = rect(21.2, 14.85, 1.41, m.l(3, 2))
            n = m.l(19, 11)
            hole = [
                (3.46 * cos(j * 2 * pi / n + 0.45), 3.46 * sin(j * 2 * pi / n + 0.45))
                for j in range(n)
            ]
            ls_plate(m, p, Z, X, outline, [hole], 2.52, "od", "dark")
            m.turned(
                p,
                Z,
                [(-11.31, 2.87), (-10.82, 3.16), (3.76, 3.16), (5.93, 6.17), (6.03, 5.79)],
                "steel",
                n,
                cap="ph",
            )
            m.turned(
                p,
                -Z,
                [(1.23, 6.91), (2.66, 6.91), (2.78, 6.43), (2.78, 3.04), (1.23, 3.04)],
                "dark",
                n,
                closed=True,
            )
            m.turned(
                p,
                -Z,
                [(2.66, 5.79), (2.95, 6.26), (8.24, 6.26), (8.77, 5.61), (8.77, 2.98), (2.66, 2.98)],
                "steel",
                6,
                closed=True,
            )
        else:
            m.pad(p, Z, X, 21.95, 14.9, 2.52, 0.0, "od", k=0)
            if m.lod == 2:
                m.rod(p - Z * 10.22, p + Z * 6.07, 5.63, "steel", 6, cap="ph")


def ls_j2(m):
    """Panel jack for the existing six-bore U-229. The outer ring slips
    between the plug's 6.81 mm insert and 8.71 mm inner diameter jacket.
    The contact face is recessed more than the 4.87 mm ferrules."""
    o = V(LS_INFO["i_headset"][0])
    m.mark("J2 handset")
    k = m.l(36, 23, 14, 10, 7)
    if m.lod < 3:
        m.pad(
            o - Y * 13.93,
            Y,
            (-1.0, 0.0, 1.0),
            22.84,
            22.84,
            3.23,
            1.65,
            "steel",
            edge=0.42,
            k=m.l(3, 2, 1),
        )
    if m.lod < 2:
        m.turned(o, Y, [(-12.47, 11.95), (-11.81, 12.32), (-10.08, 12.32), (-9.59, 11.74)], "nick", k)
        m.turned(
            o, Y, [(-9.77, 9.42), (-9.11, 9.42), (-8.86, 8.38), (-6.6, 8.25), (-6.24, 7.95)], "gun", k
        )
        for j in range(4):
            d = X * cos(pi * j / 2 + 0.25) + Z * sin(pi * j / 2 + 0.25)
            m.pad(o + d * 11.27 - Y * 9.57, Y, d, 1.87, 2.26, 0.33, 0.0, "blacksteel", k=0)
        if m.lod == 0:
            for depth in (-8.45, -7.62, -6.81):
                m.turned(
                    o,
                    Y,
                    [(depth - 0.19, 8.16), (depth, 8.38), (depth + 0.2, 8.16)],
                    "nick",
                    30,
                    closed=True,
                )
    elif m.lod == 2:
        m.turned(o, Y, [(-12.68, 11.62), (-9.55, 11.62), (-9.54, 8.24), (-6.35, 7.93)], "gun", k)
    else:
        m.turned(
            o,
            Y,
            [(-15.47, 11.62), (-6.35, 8.13), (0.0, 7.83), (-0.74, 5.37)],
            ["gun", "gun", "blacksteel"],
            k,
            cap="blue",
        )
        return
    slot_shell(m, o - Y * 6.68, Y, -X, 6.68, 7.91, 7.09)
    m.turned(o, Y, [(-6.99, 7.18), (-5.63, 7.18), (-5.47, 6.73)], "gasket", k, cap="blue")
    for j in range(6):
        angle = pi / 2 + 2 * pi * j / 5
        at = o + (-X * cos(angle) + Z * sin(angle)) * (3.92 if j < 5 else 0.0)
        shape = [
            (-5.63, 0.94),
            (-5.18, 0.99),
            (-4.96, 0.89),
            (-1.64, 0.89),
            (-1.21, 0.71),
            (-1.06, 0.45),
        ]
        if m.lod > 0:
            shape = [(-5.67, 0.91), (-1.77, 0.89), (-1.12, 0.54)]
        m.turned(at, Y, shape, "gold", m.l(12, 8, 5))


def ls_clamps(m):
    """Paired serrated, slotted thumb screws on the long mounting sleeves."""
    if m.lod >= 2:
        return
    for index, s in enumerate((-1.0, 1.0)):
        m.mark("Captive thumb screw")
        p = V((32.0 + 54.5 * s, 0.0, -211.0))
        m.turned(p, Y, [(49.43, 5.87), (55.72, 5.87), (56.0, 5.55)], "od", m.l(18, 10))
        # Move the enlarged head in front of the grille flange.
        m.turned(p, Y, [(55.32, 4.77), (57.28, 4.97), (58.32, 8.57)], "blacksteel", m.l(16, 9))
        n = m.l(72, 20)
        profile = m.l(
            [(57.94, 8.64), (58.52, 9.27), (62.73, 9.27), (63.07, 8.94)],
            [(57.94, 9.13), (62.7, 9.13)],
        )
        rows = [
            [
                p
                + Y * d
                + (-X * cos(2 * pi * j / n) + Z * sin(2 * pi * j / n))
                * (r - (0.39 if m.lod == 0 and j % 2 and r > 9.1 else 0))
                for j in range(n)
            ]
            for d, r in profile
        ]
        ids = m.skin(rows, "od", along=steps(profile))
        m.cap(ids[0], "od", back=True)
        m.cap(ids[-1], "blacksteel")
        axis = Matrix.Rotation(radians(-16.3 + s * 25.7), 3, Y) @ (-X)
        N = m.l(18, 9)
        for side in (-1.0, 1.0):
            half = [
                (
                    8.91 * cos(0.117 + (pi - 0.234) * j / N),
                    side * 8.91 * sin(0.117 + (pi - 0.234) * j / N),
                )
                for j in range(N + 1)
            ]
            m.panel(p + Y * m.l(63.48, 63.11), Y, axis, half, 1.31, "od")


def ls_legend(m):
    """Reuse individual glyphs from the existing adapter's lettering on the
    same UV sheet. Nothing is sampled from a photograph. Serial is fictional."""
    if m.lod > 1:
        return
    m.mark("Identification plaque")
    p = V((m.l(-26.24, -25.02), 6.0, -275.01))
    m.pad(p, -X, -Y, 53.6, 18.02, 0.48, 1.54, "lsDot", edge=0.12, k=m.l(4, 2))
    m.pad(p - X * 0.235, -X, -Y, 51.35, 16.55, 0.21, 1.19, "pit", edge=0.07, k=m.l(3, 1))
    if m.lod:
        return
    rects = {
        "A": (43, 1381, 56, 1394),
        "D": (58, 1381, 69, 1394),
        "P": (84, 1381, 94, 1394),
        "T": (95, 1381, 106, 1394),
        "E": (107, 1381, 117, 1394),
        "R": (119, 1381, 131, 1394),
        "O": (154, 1381, 167, 1394),
        "W": (168, 1381, 185, 1394),
        "S": (216, 1381, 227, 1395),
        "U": (229, 1381, 240, 1395),
        "L": (101, 1317, 116, 1338),
        "I": (371, 1381, 374, 1394),
        "C": (383, 1321, 395, 1333),
        "M": (274, 1321, 287, 1333),
        "N": (180, 109, 195, 127),
        "V": (1297, 1424, 1319, 1448),
        "K": (1289, 1458, 1307, 1478),
        "G": (281, 1438, 297, 1451),
        "H": (135, 1317, 153, 1338),
        "F": (174, 322, 186, 339),
        "B": (274, 215, 289, 233),
        "1": (306.3, 1321, 312.3, 1333),
        "2": (315, 1321, 324, 1333),
        "3": (118, 1317, 132, 1338),
        "4": (893, 659, 906, 674),
        "5": (345, 1321, 353, 1333),
        "6": (469, 659, 481, 674),
        "7": (335, 1321, 344, 1333),
        "8": (96, 659, 108, 674),
        "9": (364, 1438, 375, 1451),
        "0": (326, 1438, 336, 1451),
        "/": (314, 1381, 319, 1394),
        "-": (300, 1321, 305, 1333),
    }
    lines = [
        " LOUDSPEAKER-CONTROL ",
        "   UNIT LS-671/VRC   ",
        "  CONTR NO    SER NO ",
        "  8613294     12687  ",
        "  MFR 54738    U S   ",
    ]
    cols = 21
    assert all(len(s) == cols for s in lines), list(map(len, lines))

    def tile(char):
        if char == " ":
            return (0.149, 0.275, 0.159, 0.281)
        x, y, X1, Y1 = rects[char]
        pad = {
            "1": 0.65,
            "I": 1.21,
            "/": 2.5,
            "-": 0.54,
            "L": 0.7,
            "D": 0.61,
            "S": 0.71,
            "U": 0.69,
            "C": 0.42,
            "K": 1.15,
        }.get(char, 0.66)
        return (
            (x - pad) / 2048,
            1.0 - (Y1 + 1.62) / 2048,
            (X1 + pad) / 2048,
            1.0 - (y - 1.62) / 2048,
        )

    # Watertight paired grids, sharing all edges. The rear sits within the plate.
    nx, ny = cols, len(lines)
    grids = []
    for depth in (0.298, 0.427):
        grid = [
            [
                m.vert(p - X * depth - Y * ((i / nx - 0.5) * 48.8) + Z * ((j / ny - 0.5) * 14.95))
                for i in range(nx + 1)
            ]
            for j in range(ny + 1)
        ]
        grids.append(grid)
        for j in range(ny):
            for i in range(nx):
                ids = [grid[j][i], grid[j][i + 1], grid[j + 1][i + 1], grid[j + 1][i]]
                if len(grids) == 1:
                    m.face(ids[::-1], [(0, 0), (1, 0), (1, 1), (0, 1)], "pit", True)
                else:
                    u, v, u1, v1 = tile(lines[ny - j - 1][i])
                    m.face(ids, [(0, 0), (1, 0), (1, 1), (0, 1)], "pit", True)
                    m.texture[-4:] = [(u, v), (u1, v), (u1, v1), (u, v1)]

    def edge(q):
        return q[0][:-1] + [r[-1] for r in q[:-1]] + q[-1][:0:-1] + [r[0] for r in q[:0:-1]]

    a, b = map(edge, grids)
    for k in range(len(a)):
        m.face([a[k - 1], a[k], b[k], b[k - 1]], [(0, 0), (1, 0), (1, 1), (0, 1)], "pit", True)


def speaker(m):
    ls_shell(m)
    ls_returns(m)
    if m.lod >= 2:
        # Keep the three rigid contacts even when the shelf drops its bolt holes.
        m.mark("Rear mounting tabs")
        for x in (-100.0, -47.0, 100.0):
            m.pad((x, -58.80, -236.208), Z, X, 24.20, 42.63, 3.54, 0.0, "od", k=0)
    ls_slot_shadow(m)
    ls_j2(m)
    ls_clamps(m)
    ls_legend(m)
    m.mark("J1 lower fitting")
    d = V((52.0, 12.0, -299.0))
    if m.lod < 2:
        m.turned(
            d, -Z, [(-2.11, 12.46), (0.13, 13.2), (5.96, 13.2), (6.39, 12.66)], "gun", m.l(21, 11)
        )
        m.turned(
            d,
            -Z,
            [(5.31, 12.04), (5.93, 12.16), (12.63, 12.16), (13.0, 11.7)],
            "lsFlute",
            m.l(22, 11),
        )
        m.turned(d, -Z, [(11.86, 7.21), (15.41, 7.21), (16.0, 6.81)], "rubber", m.l(16, 9), cap="pit")
    else:
        m.turned(
            d, -Z, [(-1.21, 12.0), (12.7, 12.0), (16.0, 6.81)], "gun", m.l(0, 0, 8, 6, 4), cap="pit"
        )
    ls_holder(m)


def validate_speaker():
    """Sweep control envelopes against the actual housing. Exclude only
    their own bearing, captive shaft and internal on/off colour shutter."""
    tests = [
        ("i_ls_switch", X, range(0, 51, 1), [0.0], 7.78),
        ("i_ls_volume", Y, range(-135, 136, 5), [0.0, 1.65, 3.3], 9.4),
    ]
    for key, axis, angles, stops, seat in tests:
        pivot = V(LS_INFO[key][0])
        for lod in range(5):
            ob = bpy.data.objects[SPEAKER + "_LOD" + str(lod)]
            vertices, moving = filter_mesh(ob, lambda tag: tag == key)
            _, fixed = filter_mesh(ob, lambda tag: tag != key)

            def bearing(f):
                return all(
                    (vertices[i] - pivot).xz.length < seat and vertices[i].y < pivot.y + 6.32
                    for i in f
                )

            mount = [f for f in fixed if not bearing(f)]
            obstacle = BVHTree.FromPolygons(vertices, mount, all_triangles=True)
            ids = list({i for f in moving for i in f})
            table = {v: i for i, v in enumerate(ids)}
            faces = [[table[i] for i in f] for f in moving]
            for travel in stops:
                for a in angles:
                    spin = Matrix.Rotation(radians(a), 3, axis)
                    points = [spin @ (vertices[i] - pivot) + pivot + Y * travel for i in ids]
                    hits = BVHTree.FromPolygons(points, faces, all_triangles=True).overlap(obstacle)
                    if hits:
                        q = [
                            tuple(round(coord, 2) for coord in vertices[v]) for v in mount[hits[0][1]]
                        ]
                        raise AssertionError((key, lod, travel, a, len(hits), q))
        print(key, len(stops) * len(angles) * 5, "poses clear")
