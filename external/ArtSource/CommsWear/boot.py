"""A generic miniature cable gland. Metal seating plane at Y=0 in Blender."""

BOOT = "Boot_12"
BOOT_ATTACH = {"i_cable": ((0, 22, 0), Y)}


def boot(m):
    l, L = m.l, m.lod
    # Matched 12 mm shoulder and short black tapered relief. The lead emerges
    # through a recessed 4.9 mm bore. Its flat bottom obscures the radio interior.
    seat = [
        (0.0, 5.56),
        (0.18, 5.89),
        (0.34, 6.0),
        (2.57, 6.0),
        (2.74, 5.88),
        (2.82, 5.52),
        (2.94, 5.44),
        (3.37, 5.44),
        (3.5, 5.62),
    ]
    body = [(3.52, 5.69), (3.78, 5.86), (4.2, 5.92), (7.03, 5.76), (7.51, 5.63), (8.0, 5.27), (8.42, 4.91)]
    n = l(20, 12, 8, 6, 5)
    m.mark("Crimp seat and tapered relief")
    if L == 0:
        profile = [seat[i] for i in [0, 2, 3, 4, 6, 8]] + [body[i] for i in [1, 2, 3, 4, 6]]
        for i in range(4):
            p = 8.42 + 2.89 * i
            r = 4.91 - 0.353 * i
            profile.extend(
                [
                    (p + 0.29, 3.06),
                    (p + 1.35, 3.05),
                    (p + 1.49, r - 0.245),
                    (p + 1.63, r - 0.14),
                    (p + 2.89, r - 0.353),
                ]
            )
        profile.extend(
            [(21.58, 3.37), (21.94, 3.16), (22.0, 2.86), (22.0, 2.54), (21.9, 2.445), (20.6, 2.445)]
        )
    elif L == 1:
        profile = [seat[i] for i in [0, 2, 3, 6, 8]] + [body[i] for i in [2, 3, 6]]
        for i in range(4):
            p = 8.42 + 2.89 * i
            r = 4.91 - 0.353 * i
            profile.extend([(p + 0.51, 3.05), (p + 1.3, 3.06), (p + 1.57, r - 0.14), (p + 2.89, r - 0.353)])
        profile.extend([(22.0, 3.15), (22.0, 2.50), (21.0, 2.50)])
    elif L == 2:
        profile = [
            (0, 6),
            (2.78, 6),
            (3.5, 5.62),
            (4, 5.86),
            (7.8, 5.31),
            (8.9, 3.49),
            (10, 4.67),
            (13.0, 4.28),
            (14.0, 3.22),
            (15.0, 4.13),
            (19.0, 3.55),
            (22.0, 3.15),
        ]
    elif L == 3:
        profile = [(0, 6), (3.4, 6.0), (7.8, 5.66), (10.0, 4.76), (22.0, 3.16)]
    else:
        profile = [(0, 6), (3.5, 6.0), (22.0, 3.17)]
    trims = []
    for (q, r), (q1, r1) in zip(profile, profile[1:]):
        if q < 3.38:
            material = "clip"
        elif q1 < q or q >= 22.0:
            material = "inside"
        elif q < 7.5:
            material = "poly"
        else:
            material = "rubber"
        trims.append(material)
    if L >= 2:
        m.turned((0, 0, 0), Y, profile, trims, n, cap="inside")
        return
    # Each cut leaves two webs. Adjacent pairs alternate by 90 degrees.
    rings = []
    for h, r in profile:
        ring = []
        for j in range(n):
            a = 2 * pi * j / n
            radius = r
            if 8.42 < h < 19.9 and r < 3.12:
                cut = int((h - 8.42) / 2.89)
                gap = abs(sin(a + cut * pi / 2))
                exterior = 4.91 - 0.122 * (h - 8.42)
                if gap < 0.52:
                    radius = exterior - min(0.15, max(0.0, gap - 0.06) * 0.45)
                elif gap < 0.64:
                    # A small radius softens the return of each moulded slot.
                    radius = min(exterior - 0.12, r + 0.19)
            ring.append(V((radius * cos(a), h, -radius * sin(a))))
        rings.append(ring)
    ids = m.skin(rings, trims, along=steps(profile))
    m.cap(ids[0], "clip", back=True)
    m.cap(ids[-1], "inside")
