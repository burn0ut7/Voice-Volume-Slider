"""Intercom parts and legends. Build three PBR sheets in Blender through MCP.
Coordinates in the layout tables denote top-down pixel rectangles. Material
colors are sRGB. Roughness, metalness and occlusion are stored as linear bytes.
"""

from pathlib import Path
from math import pi, sin, cos, radians, sqrt, atan2
import struct
import zlib

import bpy
import blf
import imbuf
import numpy as np

OUT = ROOT / "Reforger"
DATA = OUT / "Data"
DATA.mkdir(exist_ok=True, parents=True)
VIC1 = "Intercom_C2298"
VIC3 = "Intercom_C12357"
SIX = "Plug_U329"
DUAL = "PTT_Dual"
COMMS_DATA = globals().get("COMMS_DATA", ROOT.parent / "CommsWear" / "Reforger" / "Data")
SIZE = 2048
MARGIN = 12
ATLAS = "IC_C2298"
swatches = {}


def select_sheet(model):
    global ATLAS
    if model == globals().get("SPEAKER"):
        ATLAS = "IC_LS671"
        speaker_swatches()
        return
    if model == DUAL:
        ATLAS = "IC_Dual"
        dual_swatches()
        return
    if model == globals().get("MASTER"):
        ATLAS = "IC_AM1780"
        master_swatches()
        return
    modern = model in (VIC3, SIX, globals().get("TRAY"))
    ATLAS = "IC_C12357" if modern else "IC_C2298"
    green = (78, 87, 67) if modern else (57, 65, 53)
    plate = (27, 28, 28) if modern else (52, 60, 49)
    swatches.clear()
    swatches.update(
        {
            # x, y, w, h, colour, roughness, metalness, relief
            "face": (0, 0, 1456, 1336, plate, 151, 0, 0.054),
            "cast": (0, 1336, 900, 712, green, 157, 0, 0.107),
            "ridge": (900, 1336, 556, 240, green, 139, 0, 0.096),
            "metal": (900, 1576, 556, 272, (155, 152, 142), 133, 227, 0.036),
            "nickel": (900, 1848, 556, 200, (137, 135, 133), 149, 214, 0.044),
            "left": (1456, 0, 296, 400, green, 155, 0, 0.095),
            "right": (1752, 0, 296, 400, green, 155, 0, 0.095),
            "id": (1456, 400, 592, 306, (40, 42, 41), 136, 110, 0.044),
            "blue": (1456, 706, 192, 169, (24, 44, 69), 129, 0, 0.045),
            "glass": (1648, 706, 220, 169, (63, 105, 108), 100, 0, 0.036),
            "gold": (1868, 706, 180, 169, (222, 172, 92), 72, 245, 0.029),
            "gasket": (1456, 875, 356, 244, (21, 23, 22), 162, 0, 0.09),
            "bore": (1812, 875, 236, 244, (11, 12, 12), 196, 0, 0.068),
            "white": (
                1456,
                1119,
                195,
                217,
                (241, 229, 169) if modern else (225, 221, 204),
                135,
                0,
                0.06,
            ),
            "band": (1651, 1119, 165, 217, (244, 194, 35), 141, 0, 0.055),
            "index": (1816, 1119, 232, 217, (203, 76, 19), 144, 0, 0.045),
            "dial": (
                1456,
                1336,
                336,
                296,
                (103, 103, 86) if modern else (55, 63, 54),
                137 if modern else 131,
                0,
                0.107 if modern else 0.063,
            ),
            "slot": (1792, 1336, 256, 296, (180, 175, 154), 89, 221, 0.033),
            "plastic": (1456, 1632, 340, 224, (46, 49, 46), 158, 0, 0.096),
            "shell": (1796, 1632, 252, 224, (68, 70, 65), 121, 185, 0.063),
            "knurl": (
                1456,
                1856,
                592,
                192,
                (178, 175, 158) if modern else green,
                126,
                222 if modern else 0,
                0.066,
            ),
        }
    )
    if modern:
        swatches["ridge"] = (*swatches["ridge"][:4], green, 151, 0, 0.071)


select_sheet(VIC1)


def uv(name, u, v):
    if ATLAS == "IC_LS671":
        x, y, w, h = swatches[name]
        return (x + w * u, y + h * v)
    x, y, w, h = swatches[name][:4]
    return (
        (x + MARGIN + u * (w - 2 * MARGIN)) / SIZE,
        1 - (y + MARGIN + (1 - v) * (h - 2 * MARGIN)) / (1024 if ATLAS == "IC_AM1780" else SIZE),
    )


def _save_rgba(path, pixels):
    """8-bit deflate TIFF with unassociated alpha. Never premultiply packed roughness."""
    height, width, n = pixels.shape
    assert n == 4 and pixels.dtype == np.uint8
    raw = zlib.compress(pixels.tobytes(), 6)
    tags = [
        (256, 4, 1, width),
        (257, 4, 1, height),
        (258, 3, 4, 0),
        (259, 3, 1, 8),
        (262, 3, 1, 2),
        (273, 4, 1, 0),
        (277, 3, 1, 4),
        (278, 4, 1, height),
        (279, 4, 1, len(raw)),
        (284, 3, 1, 1),
        (338, 3, 1, 2),
    ]
    end = 8 + 2 + len(tags) * 12 + 4
    with path.open("wb") as f:
        f.write(struct.pack("<2sHIH", b"II", 42, 8, len(tags)))
        for t, typ, n, value in tags:
            val = end if t == 258 else end + 8 if t == 273 else value
            f.write(struct.pack("<HHII", t, typ, n, val))
        f.write(struct.pack("<I4H", 0, 8, 8, 8, 8))
        f.write(raw)


def _lettering(text, w, h):
    """Render the active Blender font and fit the inked bounds."""
    blf.size(0, 116)
    width = int(blf.dimensions(0, text)[0]) + 48
    im = imbuf.new((width, 224))
    with blf.bind_imbuf(0, im):
        blf.position(0, 18, 56, 0)
        blf.color(0, 1, 1, 1, 1)
        blf.draw_buffer(0, text)
    with im.with_buffer() as buf:
        ink = np.array(buf)[::-1, :, 3].astype("f") / 255
    im.free()
    iy, ix = np.where(ink > 0.1)
    ink = ink[iy.min() : iy.max() + 1, ix.min() : ix.max() + 1]
    # Area filter via oversampling for fine labels.
    x = np.linspace(0, ink.shape[1] - 1, w * 4).astype(int)
    y = np.linspace(0, ink.shape[0] - 1, h * 4).astype(int)
    return ink[y[:, None], x[None, :]].reshape(h, 4, w, 4).mean((1, 3))


def _grain(rng, H, W, pitch):
    nw, nh = int(W / pitch) + 2, int(H / pitch) + 2
    a = rng.standard_normal((nh, nw)).astype("f")
    x = np.arange(W, dtype="f")[None, :] / pitch
    y = np.arange(H, dtype="f")[:, None] / pitch
    i, j = x.astype(int), y.astype(int)
    u, v = x - i, y - j
    u = u * u * (3 - 2 * u)
    v = v * v * (3 - 2 * v)
    return (
        (a[j, i] * (1 - u) + a[j, i + 1] * u) * (1 - v)
        + (a[j + 1, i] * (1 - u) + a[j + 1, i + 1] * u) * v
    ).astype("f")


def _paint(name, row, seed):
    x0, y0, W, H, color, rgh, metal, amp = row
    rng = np.random.default_rng(seed)
    p = MARGIN
    W, H = W - 2 * p, H - 2 * p
    row, col = np.mgrid[0:H, 0:W].astype("f")
    u, v = (col + 0.5) / W, (row + 0.5) / H
    noise = rng.standard_normal((H, W)).astype("f")
    pores, brush, waves = (_grain(rng, H, W, i) for i in (2.2, 10, 73))
    gloss = np.full((H, W), rgh, "f") + noise * 3 + pores * 3 + brush * 2 + waves * 4
    ao = np.full((H, W), 255, "f")
    dye = noise * 1.35 + pores * 1.45 + brush * 0.85 + waves * 1.12
    bump = amp * (noise * 0.48 + pores * 0.93 + brush * 0.68)
    metallic = np.full((H, W), metal, "f")
    rgb = np.zeros((H, W, 3), "f") + np.array(color, "f")

    def smooth(t):
        t = np.clip(t, 0.0, 1.0)
        return t * t * (3.0 - 2 * t)

    def blur(m, n=2):
        for k in range(n):
            m = (
                m * 4 + np.roll(m, 1, 0) + np.roll(m, -1, 0) + np.roll(m, 1, 1) + np.roll(m, -1, 1)
            ) / 8
        return m

    def ink(m, tone=(229, 222, 198), depth=-0.21, rough=148, met=0):
        m = np.clip(m, 0.0, 1.0).astype("f")
        rgb[:] += m[:, :, None] * (np.array(tone, "f") - rgb)
        bump[:] += blur(m, 2) * depth
        gloss[:] += (rough - gloss) * m
        metallic[:] += (met - metallic) * m

    def layout(width, height):
        nonlocal x, y, aa
        x, y = (u - 0.5) * width, (0.5 - v) * height
        aa = min(W / width, H / height)

    x = y = aa = None

    def legend(label, cx, cy, w, h, angle=0, weight=None, **kw):
        # Track uppercase letters around a shaft or use a straight baseline.
        pitch = 1.0 / aa
        scale = 3 * aa

        def glyph(ch, width):
            return _lettering(ch, max(3, round(width * scale)), max(3, round(h * scale)))

        sizes = [
            0.70
            if c == "1" and ATLAS == "IC_AM1780"
            else 0.36
            if c in "I1"
            else 0.49
            if c in " ."
            else 1.24
            if c in "MW"
            else 0.94
            for c in label
        ]
        gap = 0.20 if weight is None else weight
        unit = w / (sum(sizes) + gap * (len(sizes) - 1))
        mask = np.zeros_like(u)
        offset = -w * 0.5
        theta = radians(angle)
        dx, dy = x - cx, y - cy
        localx = dx * cos(theta) - dy * sin(theta)
        localy = dx * sin(theta) + dy * cos(theta)
        for c, f in zip(label, sizes):
            ww = f * unit
            if ATLAS == "IC_C12357" and name == "id" and c in ",-":
                ink(
                    roundbox(
                        cx + offset + 0.5 * ww,
                        cy - (0.45 * h if c == "," else 0),
                        0.32 * ww if c == "," else 0.98 * ww,
                        0.29 * h if c == "," else 0.13 * h,
                        0.05,
                    )
                )
            elif c != " ":
                m = glyph(c, ww)
                ix = (localx - offset) / ww * m.shape[1]
                iy = (0.5 - localy / h) * m.shape[0]
                good = (ix >= 0) & (ix < m.shape[1]) & (iy >= 0) & (iy < m.shape[0])
                mask[good] = m[iy[good].astype(int), ix[good].astype(int)]
            offset += ww + gap * unit
        ink(blur(mask, 1), **kw)

    def roundbox(cx, cy, w, h, r):
        dx, dy = np.abs(x - cx) - w / 2 + r, np.abs(y - cy) - h / 2 + r
        d = (
            np.hypot(np.maximum(dx, 0.0), np.maximum(dy, 0.0))
            + np.minimum(np.maximum(dx, dy), 0.0)
            - r
        )
        return smooth(0.5 - d * aa)

    def segment(ax, ay, bx, by, t):
        dx, dy = bx - ax, by - ay
        k = np.clip(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0, 1.0)
        return smooth(0.5 + (t * 0.5 - np.hypot(x - ax - k * dx, y - ay - k * dy)) * aa)

    def shadow(cx, cy, r):
        d = np.hypot(x - cx, y - cy)
        ao[:] -= np.exp(-np.maximum(0, d - r) * 0.58) * 65

    modern = ATLAS == "IC_C12357"
    if name in ("cast", "left", "right", "face", "ridge", "dial"):
        # Small islands of enamel burnished at the high edges. All wear generated here.
        metal_edge = np.minimum(np.minimum(u, 1 - u) * W, np.minimum(v, 1 - v) * H)
        rub = smooth((4.3 - metal_edge + brush * 3.7 + waves * 1.2) * 0.37)
        speck = smooth((pores + brush * 0.45 + noise * 0.38 - 1.96) * 2.65)
        m = smooth((rub * 0.47 + speck * 0.69 - 0.61) * 3.4)
        if name in ("face", "cast"):
            m = np.maximum(m, smooth((noise * 0.68 + pores * 0.44 + waves * 0.42 - 2.51) * 3.0))
        ink(m, (129, 128, 111), -0.29, 93, 165)
        dye += waves * 1.2 + pores * 0.8 + brush * 0.75
    if name == "face":
        edge = np.minimum(np.minimum(u, 1 - u) * W, np.minimum(v, 1 - v) * H)
        ao -= np.exp(-edge * 0.051) * 78
        if ATLAS == "IC_AM1780":
            master_plate(layout, legend, roundbox, segment, ink, shadow, lambda: (x, y, aa), smooth)
        elif not modern:
            layout(116.0, 94.0)
            cx, cy = -26.3, -20.5
            shadow(cx, cy, 11.7)
            for heading in [-15, 15, 45, 75, 105]:
                a = radians(heading)
                t = 58.6 if heading == 15 else 53.6 if heading != -15 else 55.1
                inner = 42.8
                xe, ye = cx + t * sin(a), cy + t * cos(a)
                ink(segment(cx + inner * sin(a), cy + inner * cos(a), xe, ye, 0.56))
                if heading == 15:
                    ink(segment(xe, ye, xe + 3.1, ye, 0.56))
            for xx, yy in [(2.35, 36.2), (35.3, -5.05), (35.3, -32.6)]:
                ink(roundbox(xx, yy, 20.9, 11.1, 0.8), (27, 30, 25), -0.44, 164)
                ink(roundbox(xx, yy, 20.25, 10.46, 0.59), (227, 226, 218), 0.77, 103)
            for s, px, py, w in [
                ("ALL", -40.6, 38.8, 17.8),
                ("A", 18.3, 36.4, 5.13),
                ("INT", 15.7, 25.4, 14),
                ("ONLY", 28, 15.7, 24.4),
                ("B", 44.1, 5.52, 4.55),
                ("C", 44.1, -22.55, 4.8),
            ]:
                legend(s, px, py, w, 6.42)
            for c, a in zip("MONITOR", (-20.5, -5.25, 9.0, 20.0, 30.0, 44.0, 58.0)):
                t = radians(a)
                legend(
                    c,
                    cx + 25.35 * sin(t),
                    cy + 25.35 * cos(t),
                    1.23 if c == "I" else 6.45 if c == "M" else 5.28,
                    6.1,
                    a,
                )
            for px, py in [(-46.0, 18.4), (14.2, -39.3)]:
                shadow(px, py, 2.3)
        else:
            modern_plate(layout, legend, roundbox, segment, ink, shadow, lambda: (x, y, aa), smooth)
    elif name in ("left", "right") and not modern:
        layout(30.4, 40.0)
        legend("INT" if name == "left" else "RAD", 0, 16.17, 10.4, 3.25)
        legend("J803" if name == "left" else "J802", 0, 11.54, 14.82, 3.27)
        shadow(0, -5.12, 12.2)
    elif name == "ridge" and not modern:
        layout(53.4, 7.68)
        legend("VOLUME", 0, 0, 39.7, 5.36)
    elif name == "ridge" and modern:
        layout(86.0, 77.24)
        legend(
            "CARC", 0, -25.66, 41.75, 11.6, tone=(22, 23, 24), depth=0.074, rough=141, weight=0.095
        )
    elif name == "id" and modern:
        layout(63.5, 21.5)
        ink(roundbox(0, 0, 63.42, 21.48, 1.42), (169, 170, 161), -0.04, 108, 171)
        ink(roundbox(0, 0, 62.45, 20.53, 1.1), (22, 24, 23), 0.14)
        legend("CONTROL, INTERCOMMUNICATION SET", 0, 7.85, 57.1, 2.0)
        legend("C-12357/VRC", 0, 4.92, 19.6, 2.0)
        legend("CONTRACT NO", -18.2, 1.6, 20.8, 1.9)
        ink(roundbox(10.7, 1.65, 33.2, 2.28, 0.06), (167, 168, 162), 0.04, 143, 162)
        legend("MFR   CHELTAN", -17.3, -1.35, 22.4, 1.91)
        legend("DSGN ACT 80063", 14.37, -1.38, 24.3, 1.95)
        legend("PN  A3205746   SN W", -12.58, -4.33, 31.9, 1.94)
        ink(roundbox(15.5, -4.28, 22.2, 2.05, 0.05), (176, 177, 172), 0.04, 126, 150)
        legend("US  ARMY      NSN   5830-01-382-3218", -1.55, -7.43, 54.0, 1.96)
    elif name == "id":
        layout(46.0, 22.0)
        ink(roundbox(0, 0, 45.5, 21.48, 0.75), (168, 167, 157), -0.12, 115, 149)
        ink(roundbox(0, 0, 44.4, 20.38, 0.36), (26, 31, 29), 0.1)
        legend("CONTROL INTERCOMMUNICATION SET", 0, 7.48, 40, 2.08)
        legend("C-12357/VRC" if modern else "C-2298/VRC", 0, 3.62, 26.7, 3.36)
        legend("VIS    AN/VIC-3" if modern else "AN/VIC-1     TYPE 1", 0, -0.08, 27.3, 2.1)
        legend("CHELTAN" if modern else "TACTICOMM", -6.9, -4.32, 16.75, 2.65)
        ink(roundbox(10.35, -4.52, 11.85, 3.95, 0.28), (193, 193, 179), -0.4)
        legend("015782", 10.35, -4.43, 9.84, 2.36, tone=(39, 42, 41))
        legend("COMMUNICATIONS    USA", 0, -8.25, 34.0, 1.92)
    elif name == "slot":
        d = abs(v - 0.50)
        m = smooth((0.061 - d) * 105)
        bump -= m * 3.7
        ao -= m * 109
        dye -= m * 132
        gloss += m * 54
    elif name == "knurl":
        f = np.cos(2 * pi * (56 if modern else 32) * u)
        if modern:
            # Glenair 151-015, sheet 24. Straight axial ridges on a three-degree
            # pitch interrupted by the single smooth flat on top.
            f = np.cos(2 * pi * 120 * u) * smooth((np.abs(u - 0.75) - 0.0405) * 172.0)
        bump += np.minimum(0.32, f) * 1.8
        dye += f * 7.2
    elif name in ("metal", "nickel", "gold", "shell"):
        dye += brush * 2.3 + waves * 2.3
        gloss += np.sin(row * 3.2 + pores * 0.13) * 6 + brush * 4.2
        bump += np.sin(row * 2.45 + waves * 1.13) * 0.03

    def u8(x):
        return np.clip(np.rint(x), 0, 255).astype("B")

    def pad(a):
        return np.pad(a, ((p, p), (p, p), (0, 0)), mode="edge")

    rgb = rgb + dye[:, :, None]
    gy, gx = np.gradient(blur(bump, 1))
    norm = 127.48 / np.sqrt(1.0 + gx * gx + gy * gy)
    return pad(u8(np.dstack((rgb, gloss)))), pad(
        u8(np.dstack((127.5 - gx * norm, 127.5 - gy * norm, metallic, ao)))
    )


def paint():
    assert ATLAS in ("IC_C2298", "IC_C12357", "IC_AM1780")
    height = 1024 if ATLAS == "IC_AM1780" else SIZE
    bcr = np.full((height, SIZE, 4), (33, 34, 37, 140), dtype="B")
    nmo = np.full((height, SIZE, 4), (128, 128, 0, 255), dtype="B")
    used = np.zeros((height, SIZE), dtype="B")
    for i, (key, data) in enumerate(swatches.items()):
        left, top, width, height = data[:4]
        region = np.s_[top : top + height, left : left + width]
        assert not used[region].max(), key
        bcr[region], nmo[region] = _paint(key, data, 7734 + i)
        used[region] = 1
    for mode, a in (("BCR", bcr), ("NMO", nmo)):
        _save_rgba(DATA / f"{ATLAS}_{mode}.tif", a)
    print("PBR", SIZE, "Coverage including gutters", round(used.mean(), 3))


def surface():
    mat = bpy.data.materials.get(ATLAS) or bpy.data.materials.new(ATLAS)
    mat.use_nodes = True
    tree = mat.node_tree
    tree.nodes.clear()

    def node(kind, x, y):
        n = tree.nodes.new("ShaderNode" + kind)
        n.location = (x, y)
        return n

    link = tree.links.new

    def image(mode, y):
        tex = node("TexImage", -2130, y)
        alias = f"{ATLAS}_{mode}.tif"
        path = COMMS_DATA / f"CW_Comms_{mode}.tif" if ATLAS == "IC_Dual" else DATA / alias
        if ATLAS == "IC_LS671":
            path = MX_DATA / f"MX12275_{mode}.tif"
        im = bpy.data.images.get(alias)
        if im is None:
            im = bpy.data.images.load(str(path), check_existing=False)
            im.name = alias
        else:
            if not (ATLAS in ("IC_Dual", "IC_LS671") and im.packed_file and not path.is_file()):
                if im.packed_file:
                    im.unpack(method="REMOVE")
                im.filepath = str(path)
                im.reload()
        im.alpha_mode = "CHANNEL_PACKED"
        im.colorspace_settings.name = "sRGB" if mode == "BCR" else "Non-Color"
        tex.image = im
        tex.label = mode
        return tex

    b = image("BCR", 415)
    n = image("NMO", 0)
    s = node("SeparateColor", -1790, -108)
    link(n.outputs[0], s.inputs[0])
    y = node("Math", -860, -200)
    y.operation = "SUBTRACT"
    y.inputs[0].default_value = 1
    link(s.outputs[1], y.inputs[1])
    c = node("CombineColor", -240, -122)

    # Enfusion stores only tangent X and inverted Y, both remapped to [0,1].
    # Recover encoded Z as .5 + sqrt(.25-(R-.5)^2-(G-.5)^2).
    def math_node(op, a, b, px, py):
        t = node("Math", px, py)
        t.operation = op
        for i, input_value in enumerate([a, b]):
            if input_value is None:
                continue
            if isinstance(input_value, (float, int)):
                t.inputs[i].default_value = input_value
            else:
                link(input_value, t.inputs[i])
        return t.outputs[0]

    dx = math_node("SUBTRACT", s.outputs[0], 0.5, -1590, -492)
    dy = math_node("SUBTRACT", s.outputs[1], 0.5, -1590, -709)
    dx2 = math_node("MULTIPLY", dx, dx, -1400, -492)
    dy2 = math_node("MULTIPLY", dy, dy, -1400, -709)
    sum2 = math_node("ADD", dx2, dy2, -1210, -580)
    rem = math_node("SUBTRACT", 0.25, sum2, -1020, -580)
    sat = math_node("MAXIMUM", rem, 0, -830, -580)
    dz = math_node("SQRT", sat, None, -640, -580)
    z = math_node("ADD", dz, 0.5, -450, -580)
    link(z, c.inputs[2])
    link(s.outputs[0], c.inputs[0])
    link(y.outputs[0], c.inputs[1])
    normals = node("NormalMap", -50, -150)
    link(c.outputs[0], normals.inputs["Color"])
    ao = node("MixRGB", -420, 402)
    ao.blend_type = "MULTIPLY"
    ao.inputs[0].default_value = 0.75
    link(b.outputs[0], ao.inputs[1])
    link(n.outputs[1], ao.inputs[2])
    bs = node("BsdfPrincipled", 180, 340)
    link(ao.outputs[0], bs.inputs["Base Color"])
    link(b.outputs[1], bs.inputs["Roughness"])
    link(s.outputs[2], bs.inputs["Metallic"])
    link(normals.outputs[0], bs.inputs["Normal"])
    dest = node("OutputMaterial", 490, 335)
    link(bs.outputs[0], dest.inputs[0])
    return mat
