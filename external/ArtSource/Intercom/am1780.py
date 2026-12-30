"""Thin operable face fitted to the recessed LAV intercom master.
The existing vehicle supplies the full enclosure and cab harness.
Design units are millimetres. Marking coordinates increase screen right.
"""

MASTER = "Intercom_AM1780"
AM = {
    "i_power": ((74.5, 5.0, 34.0), Y),
    "i_accent": ((4.5, 5.0, 34.0), Y),
    "i_transmit": ((-84.5, 5.0, 34.0), Y),
    "i_breaker": ((84.0, 10.1, -3.0), Y),
}
MOVING[MASTER] = tuple(AM)
AM_ANGLES = {"i_power": (-135, -90, -45), "i_accent": (-110, -70), "i_transmit": (-135, -90, -45)}
AM_NAMES = {
    "i_power": ("OFF", "INT ONLY", "NORM"),
    "i_accent": ("OFF", "ON"),
    "i_transmit": ("LISTENING SILENCE", "CDR ONLY", "CDR+CREW"),
}


def master_swatches():
    swatches.clear()
    swatches.update(
        {
            "face": (0, 0, 1664, 1024, (60, 65, 45), 152, 0, 0.062),
            "cast": (1664, 0, 384, 204, (61, 66, 46), 156, 0, 0.084),
            "dial": (1664, 204, 250, 204, (62, 66, 49), 133, 0, 0.065),
            "white": (1914, 204, 134, 204, (215, 207, 183), 147, 0, 0.048),
            "metal": (1664, 408, 199, 191, (165, 160, 139), 127, 245, 0.037),
            "nickel": (1863, 408, 185, 191, (145, 140, 121), 148, 240, 0.038),
            "slot": (1664, 599, 192, 182, (150, 144, 122), 114, 235, 0.027),
            "gasket": (1856, 599, 192, 182, (30, 32, 30), 162, 0, 0.063),
            "bore": (1664, 781, 109, 243, (17, 18, 17), 197, 0, 0.028),
            "blue": (1773, 781, 119, 243, (16, 73, 95), 69, 0, 0.015),
            "shell": (1892, 781, 156, 243, (74, 73, 62), 132, 215, 0.051),
        }
    )


def master_plate(layout, legend, roundbox, segment, ink, shadow, coords, smooth):
    layout(250.8, 143.8)
    x, y, aa = coords()
    for center, title, w in [
        (-74.5, "MAIN PWR", 36),
        (-4.5, "INT ACCENT", 42.5),
        (84.5, "RADIO TRANS", 48),
    ]:
        legend(title, center, 62.4, w, 5.25, weight=0.18)
        shadow(center, 34.0, 10.2)

    def ticks(cx, cy, angles, r, run=4.6):
        for a in angles:
            t = radians(a)
            dx, dy = sin(t), cos(t)
            a, b = cx + dx * r, cy + dy * r
            ink(segment(cx + dx * (r - 5.2), cy + dy * (r - 5.2), a, b, 0.78))
            ink(segment(a, b, a - run, b, 0.78))

    ticks(-74.5, 34, AM_ANGLES["i_power"], 19.7)
    # The straight middle leaders stop early to clear the switch legend.
    ticks(-4.5, 34, AM_ANGLES["i_accent"], 20.2)
    ticks(84.5, 34, AM_ANGLES["i_transmit"], 19.9)
    for line, cx, cy, w in [
        ("NORM", -104.35, 48.0, 19.0),
        ("INT", -106.8, 37.0, 10.6),
        ("ONLY", -108.0, 30.6, 16.1),
        ("OFF", -100.65, 20.0, 12.5),
        ("ON", -34.1, 41.0, 9.5),
        ("OFF", -35.65, 27.0, 12.23),
        ("CDR+", 52.7, 51.1, 17.95),
        ("CREW", 51.87, 44.9, 19.6),
        ("CDR", 31.4, 34.0, 13.14),
        ("ONLY", 49.1, 34.0, 16.67),
        ("LISTENING", 45.29, 23.26, 35.37),
        ("SILENCE", 47.9, 17.09, 27.72),
        ("ON", -84, 9.87, 9.11),
        ("OFF", -84, -18.16, 13.3),
        ("POWER", -53.6, -1.05, 23.12),
        ("CKT BKR", -50.87, -7.49, 28.6),
        ("POWER", -89, -64.75, 24.53),
        ("INT ONLY", 54.53, -33.23, 26.7),
        ("OTHER", 53.79, -40.0, 18.09),
        ("RETRANS", 53.98, -46.77, 25.73),
        ("INSTALLATION", 89.13, -56.1, 46.38),
        ("SWITCH", 89.13, -62.43, 23.53),
    ]:
        legend(line, cx, cy, w, 4.65, weight=0.15)
    ticks(84, -40, (-120, -90, -60), 13.55, 4.4)
    shadow(-84, -3, 7.45)
    shadow(84, -40, 7.1)
    shadow(-89, -50, 9.9)
    # Fictional maintenance plate. No scanned text or manufacturer emblem.
    ink(roundbox(-44.6, -26.1, 43.5, 17.6, 0.7), (185, 181, 159), 0.035)
    ink(roundbox(-44.6, -26.1, 42.33, 16.43, 0.5), (27, 29, 27), 0.065)
    for label, cy, w in [
        ("AMPLIFIER AUDIO FREQUENCY", -20.82, 39.5),
        ("AM 1780 / VRC", -24.25, 27.0),
        ("SERIAL NO   07981", -27.86, 30.07),
        ("BOWMONT ARMY DEPOT", -31.35, 33.65),
    ]:
        legend(label, -44.6, cy, w, 2.22, tone=(211, 202, 174), depth=-0.04, weight=0.17)
    # Terminal strip sits between two shallow pressed returns.
    ink(roundbox(-10.0, -56.0, 92.0, 31.83, 2.97), (34, 36, 27), -0.18, 172)
    ink(roundbox(-10.0, -56.75, 88.27, 29.75, 2.31), (49, 53, 40), -0.11, 151)
    legend("AUDIO INPUT", -33.0, -46.49, 33.8, 3.64)
    legend("LINE", 15.0, -46.49, 13.6, 3.64)
    for cx in (-43.0, -23.0, 5.0, 25.0):
        shadow(cx, -58.22, 6.3)


def master_rotary(m, key):
    o = V(AM[key][0])
    d = radians(AM_ANGLES[key][0])
    r = -X * sin(d) + Z * cos(d)
    k = m.l(3, 2, 1, 0, 0)
    n = m.l(28, 17, 11, 8, 6)
    if m.lod < 3:
        m.mark("Spindle")
        m.turned(o, Y, [(-0.46, 10.14), (0.55, 10.14), (0.87, 9.62)], "shell", n)
        m.mark("Stops")
        # Pegs sit to either side of the projecting wing's swept arc.
        for sign in (-1, 1):
            a = radians(16.0 * sign)
            p = o - X * (sin(a) * 14.7) + sign * Z * (cos(a) * 14.7)
            if sign < 0:
                p.x = o.x - 4.32
            m.turned(p, Y, [(-0.42, 2.25), (6.74, 2.25), (7.15, 1.91)], "dial", m.l(14, 9, 6))
    m.mark(key)
    if m.lod < 2:
        m.turned(
            o,
            Y,
            [(0.62, 9.62), (1.39, 10.28), (7.35, 9.89), (9.48, 7.37), (13.7, 5.67), (14.14, 5.31)],
            "dial",
            n,
        )
    else:
        m.turned(
            o,
            Y,
            [(-0.32, 10.13), (7.41, 9.47), (13.88, 5.46)]
            if m.lod < 4
            else [(-0.35, 8.3), (13.8, 6.02)],
            "dial",
            n,
        )
    # Short reference index at one side, longer thumb wing opposite.
    m.pad(
        o + Y * 9.02 - r * 3.53,
        Y,
        r,
        34.22,
        7.36,
        7.62,
        1.31,
        "dial",
        edge=m.l(0.57, 0.53, 0.22, 0, 0),
        k=k,
    )
    if m.lod <= 2:
        m.pad(o + Y * 12.862 + r * 8.85, Y, r, 9.36, 1.44, 0.25, 0.31, "white", edge=0.074, k=k)
        m.pad(o + Y * 10.4 + r * 13.594, r, Y, 5.04, 1.39, 0.26, 0.34, "white", edge=0.08, k=1)
        m.rod(o + Y * 13.5, o + Y * 14.32, 3.74, "bore", m.l(18, 13, 8))
        cap_screw(m, o + Y * 14.44, Y, 2.97, "nickel", phase=0.56)
    elif m.lod == 3:
        m.pad(o + Y * 12.886 + r * 8.85, Y, r, 9.36, 1.44, 0.26, 0, "white", edge=0, k=0)


def master_breaker(m):
    o = V(AM["i_breaker"][0])
    n = m.l(25, 16, 12, 8, 5)
    k = m.l(2, 1, 1, 0, 0)
    m.mark("Breaker hinge")
    if m.lod <= 2:
        m.turned(
            o,
            Y,
            [(-5.5, 8.76), (-4.11, 8.76), (-4.1, 7.7), (-1.05, 7.64), (-0.45, 6.9)],
            "shell",
            6,
            cap="metal",
        )
        m.turned(o, Y, [(-1, 5.97), (0.5, 5.32), (1.02, 4.48)], "bore", n)
    else:
        m.turned(o, Y, [(-5.4, 8.72), (1.0, 5.79)], "nickel", 6, cap="bore")
    m.mark("Breaker ears")
    if m.lod < 4:
        for sign in (-1, 1):
            m.pad(
                o + X * sign * 13.62 + Y * 1.68,
                X * sign,
                Y,
                14.33,
                13.75,
                2.52,
                2.11,
                "cast",
                edge=0.43,
                k=k,
            )
            if m.lod == 0:
                m.pad(
                    o + X * sign * 13.62 + Y * 8.81,
                    Y,
                    X,
                    2.07,
                    9.21,
                    0.25,
                    0.35,
                    "metal",
                    edge=0.084,
                    k=1,
                )
    m.mark("i_breaker")
    axis = Y * cos(pi / 6) - Z * 0.5
    profile = (
        [(-1.1, 2.94), (2.15, 2.81), (3.31, 2.09), (13.36, 2.89), (14.63, 2.4), (15.46, 1.25)]
        if m.lod < 2
        else [(-1, 2.64), (14.92, 2.55)]
    )
    m.turned(o, axis, profile, "nickel", m.l(18, 12, 9, 7, 5))


def master_jewel(m):
    o = V((89.0, 5.0, -50.0))
    m.mark("Lamp")
    n = m.l(34, 22, 14, 8, 6)
    if m.lod < 3:
        m.turned(o, Y, [(-0.35, 9.5), (1.28, 9.5), (2.1, 8.57)], "gasket", n)
        m.turned(o, Y, [(1.5, 10.48), (4.96, 10.48), (5.38, 9.91)], "nickel", 6)
        m.turned(
            o,
            Y,
            [(4.67, 8.16), (9.37, 8.68), (10.08, 8.16), (10.1, 6.16), (9.42, 5.76), (8.16, 5.7)],
            "metal",
            n,
        )
        m.turned(o, Y, [(8.06, 5.93), (10.26, 5.92), (11.31, 4.34), (11.66, 2.72)], "blue", n)
    else:
        m.turned(
            o,
            Y,
            [(-0.32, 9.91), (9.89, 8.13), (10.1, 5.86), (11.24, 5.29)],
            ["nickel", "metal", "blue"],
            n,
            cap="blue",
        )


def master_fixed(m):
    o = V((-84.0, 5.0, -40.0))
    m.mark("Installation switch")
    n = m.l(20, 13, 9, 6, 4)
    if m.lod < 3:
        m.turned(o, Y, [(-0.33, 8.7), (1.06, 8.46)], "gasket", n)
        m.turned(o, Y, [(0.87, 8.44), (4.21, 8.44)], "nickel", 6)
        m.turned(o, Y, [(3.49, 6.61), (6.6, 6.23), (7.24, 5.73)], "shell", n)
        cap_screw(m, o + Y * 7.19, Y, 4.23, "metal", phase=0.0)
    else:
        m.turned(o, Y, [(-0.3, 8.13), (7.53, 6.19)], "shell", n, cap="slot")
    m.mark("Terminal strip returns")
    for side in (1, -1):
        if m.lod < 3:
            m.pad(
                (10.0 + side * 44.54, 9.13, -56.17),
                X * side,
                Y,
                9.29,
                29.18,
                1.87,
                1.33,
                "cast",
                k=m.l(3, 1, 1),
            )
    m.mark("Line and input posts")
    for cx in (-43.0, -23.0, 5.0, 25.0):
        t = V((-cx, 5.0, -58.22))
        if m.lod < 2:
            m.turned(t, Y, [(-0.29, 6.48), (2.33, 6.48), (2.78, 5.64)], "gasket", n)
            m.turned(t, Y, [(2.16, 3.4), (7.17, 3.42)], "nickel", n)
            m.turned(t, Y, [(5.54, 5.07), (6.23, 5.89), (14.34, 5.88), (15.17, 5.3)], "gasket", n)
            cap_screw(m, t + Y * 15.14, Y, 2.45, "nickel", phase=0.26 * cx)
        else:
            m.turned(t, Y, [(-0.39, 5.87), (15.0, 5.61)], "gasket", n)


def master(m):
    m.mark("Backing")
    m.pad(
        (0.0, 2.5, 0.0),
        Y,
        -X,
        252.0,
        145.0,
        5.0,
        4.21,
        "cast",
        edge=0.6,
        k=m.l(6, 4, 2, 1, 0),
        face="face",
    )
    if m.lod < 3:
        # Very low rolled rim so the original cabinet lip is still visible.
        m.mark("Pressed edging")
        rings = []
        for d, s in [
            (4.48, 0.25),
            (5.41, 0.25),
            (5.84, 0.77),
            (5.84, 1.68),
            (5.41, 2.17),
            (4.79, 2.17),
        ]:
            rings.append(
                [V((-x, d, z)) for x, z in rect(252.0 - 2 * s, 145.0 - 2 * s, 4.21 - s, m.l(5, 3, 1))]
            )
        m.skin(rings, "cast", closed=True, around=steps(rings[0] + [rings[0][0]]))
    for key in AM_ANGLES:
        master_rotary(m, key)
    master_breaker(m)
    master_jewel(m)
    master_fixed(m)


def validate_master():
    for key, angles in AM_ANGLES.items():
        sweep(
            MASTER,
            key,
            AM,
            range(0, -(angles[-1] - angles[0]) - 1, -2),
            lambda tag: tag not in ("Spindle", "Backing", key),
        )
    sweep(
        MASTER,
        "i_breaker",
        {"i_breaker": (AM["i_breaker"][0], X)},
        range(0, 61, 2),
        lambda tag: tag not in ("Breaker hinge", "i_breaker"),
    )
