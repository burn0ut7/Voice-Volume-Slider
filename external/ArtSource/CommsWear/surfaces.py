"""CommsWear. PBR trim sheets and markings made within Blender 5.3.
UV rectangles are pixel edges in a top-down image. All base colors are sRGB.
Heights are in texels. The packed DirectX normal stores -dH/dx and -dH/dy.
"""

from math import pi, sin, cos, radians, sqrt
import struct
import zlib

import bpy
import blf
import imbuf
import numpy as np

OUT = ROOT / "Reforger"
DATA = OUT / "Data"
DATA.mkdir(exist_ok=True, parents=True)
ATLAS = "CW_Comms"
SIZE = 2048
# x, y, width, height, color, roughness, metalness, tooth
swatches = {
    "shell": (0, 0, 704, 704, (72, 67, 51), 145, 0, 0.097),
    "seal": (704, 0, 768, 352, (21, 21, 23), 79, 0, 0.065),
    "band": (704, 352, 768, 352, (28, 27, 28), 173, 0, 0.127),
    "cloth": (1472, 0, 576, 432, (36, 36, 37), 205, 0, 0.20),
    "foam": (1472, 432, 576, 432, (25, 25, 29), 236, 0, 0.41),
    "poly": (0, 704, 512, 512, (40, 41, 43), 137, 0, 0.085),
    "rubber": (512, 704, 480, 420, (35, 35, 38), 161, 0, 0.064),
    "spring": (992, 704, 480, 320, (184, 178, 165), 88, 245, 0.03),
    "clip": (1472, 864, 576, 416, (161, 163, 166), 103, 242, 0.075),
    "battery": (0, 1216, 512, 208, (55, 53, 53), 163, 0, 0.076),
    "brand": (0, 1424, 512, 104, (72, 67, 51), 145, 0, 0.095),
    "sticker": (0, 1528, 384, 184, (210, 206, 193), 138, 0, 0.022),
    "talk": (0, 1712, 384, 144, (39, 40, 43), 153, 0, 0.065),
    "jack": (512, 1124, 448, 476, (39, 39, 41), 137, 0, 0.075),
    "logo": (992, 1024, 352, 152, (39, 39, 41), 139, 0, 0.085),
    "yoke": (992, 1176, 352, 202, (133, 121, 97), 117, 226, 0.047),
    "slotted": (992, 1378, 288, 288, (188, 188, 184), 92, 241, 0.032),
    "inside": (384, 1600, 280, 256, (15, 15, 17), 184, 0, 0.107),
    "lip": (664, 1600, 296, 256, (58, 35, 35), 85, 0, 0.038),
    "pad": (1344, 1280, 128, 320, (25, 25, 28), 91, 0, 0.049),
    "inline": (1472, 1280, 576, 190, (205, 202, 194), 135, 0, 0.025),
    "knurl": (1472, 1470, 576, 266, (33, 34, 36), 133, 0, 0.075),
    "contacts": (1472, 1736, 576, 312, (206, 202, 196), 61, 253, 0.035),
    "resin": (960, 1666, 512, 382, (65, 58, 39), 99, 0, 0.035),
    "wire": (0, 1856, 960, 192, (38, 38, 40), 136, 0, 0.055),
    "bakelite": (1344, 1024, 128, 256, (65, 58, 39), 99, 0, 0.035),
    "blackened": (1280, 1378, 64, 288, (67, 61, 52), 113, 188, 0.054),
}
MARGIN = 12


def uv(name, u, v):
    x, y, w, h = swatches[name][:4]
    return (
        (x + MARGIN + u * (w - 2 * MARGIN)) / SIZE,
        1 - (y + MARGIN + (1 - v) * (h - 2 * MARGIN)) / SIZE,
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
        (a[j, i] * (1 - u) + a[j, i + 1] * u) * (1 - v) + (a[j + 1, i] * (1 - u) + a[j + 1, i + 1] * u) * v
    ).astype("f")


def _paint(name, row, seed):
    x0, y0, W, H, color, rgh, metal, amp = row
    rng = np.random.default_rng(seed)
    p = MARGIN
    W, H = W - 2 * p, H - 2 * p
    Y, X = np.mgrid[0:H, 0:W].astype("f")
    u, v = (X + 0.5) / W, (Y + 0.5) / H
    noise = rng.standard_normal((H, W)).astype("f")
    pores, brush, waves = (_grain(rng, H, W, i) for i in (2.3, 12, 85))
    gloss = np.full((H, W), rgh, "f") + noise * 3 + pores * 3 + brush * 2 + waves * 3
    ao = np.full((H, W), 255, "f")
    dye = noise * 1.4 + pores * 1.35 + brush * 0.65 + waves * 0.95
    bump = amp * (noise * 0.45 + pores * 0.88 + brush * 0.7)
    metallic = np.full((H, W), metal, "f")

    def textmask(letters, x, y, w, h):
        m = np.zeros_like(u)
        i, j, dx, dy = round(W * x), round(H * y), round(W * w), round(H * h)
        m[j : j + dy, i : i + dx] = _lettering(letters, dx, dy)
        return m

    def smooth(t):
        t = np.clip(t, 0.0, 1.0)
        return t * t * (3.0 - 2 * t)

    def blur(m, n=2):
        for k in range(n):
            m = (m * 4 + np.roll(m, 1, 0) + np.roll(m, -1, 0) + np.roll(m, 1, 1) + np.roll(m, -1, 1)) / 8
        return m

    if name == "shell":
        # Mold gate and the shadow where the removable battery door meets its sill.
        dx, dz = (u - 0.5) * 82, (0.5 - v) * 108
        r = np.hypot(dx, dz + 3.6)
        dye -= smooth((2.52 - r) * 1.7) * 7 + smooth((0.71 - r) * 5) * 28
        bump -= smooth((2.6 - r) * 0.63) * 2.3 + smooth((0.74 - r) * 3.2) * 1.04
        ao -= smooth((2.2 - r) * 0.73) * 25
        outer = np.maximum(np.abs(dx) - 24.0, np.abs(dz - 25.2) - 10.0)
        ao -= np.exp(-(outer**2) / 7.5) * 38
    if name == "seal":
        # Heat-sealed polyurethane. Sparse pleats on the sidewall.
        for x0 in rng.uniform(0.01, 0.99, 90):
            d = (u - x0 + (0.45 - v) * rng.normal(0, 0.013)) / 0.003
            f = np.exp(-d * d * 2.0) * np.maximum(0, abs(v - 0.5) - 0.10)
            bump -= f * 2.4
            dye -= f * 7.0
        gloss += np.cos(v * 30 + brush * 0.48) * 6 + waves * 6
        bump += waves * 1.4 + pores * 0.029
    elif name == "band":
        # Flat seams, rolled binding and two lines of thread on the leather.
        bump += 0.18 * np.sin(u * 134 + waves * 1.2) * np.exp(-(((v - 0.47) / 0.43) ** 2))
        seam = np.minimum(v, 1 - v)
        run = np.exp(-(((seam - 0.067) / 0.009) ** 2))
        stitch = run * (((X + 1) % 13) > 3)
        dye += stitch * 20 - run * 7
        bump += stitch * 1.15 - run * 0.36 + np.sin(v * 35) * 1.45
        gloss += pores * 6
    elif name == "cloth":
        a = np.cos(X * 2 * pi / 14 + np.sin(Y * pi / 7) * 0.29)
        b = np.cos((Y + np.cos(X * pi / 14) * 3.4) * 2 * pi / 10)
        mat = np.minimum(1 - a, 1 - b)
        dye += (mat - 0.65) * 20
        bump += mat * 0.46
        ao -= smooth((0.45 - mat) * 2) * 47
    elif name == "foam":
        holes = np.minimum(0, pores + 0.16)
        dye += np.clip(noise * 3.4 + pores * 5.6, -17, 26)
        bump += holes * 0.77
        ao += holes * 38
    elif name in ("spring", "clip", "contacts", "yoke", "blackened", "slotted"):
        scratch = rng.standard_normal((H, 1)).astype("f") * rng.uniform(0.15, 1.0, (1, W))
        dye += scratch * 4.1 + brush * 1.4
        gloss += scratch * 8 + pores * 3
        bump += scratch * 0.043
    if name == "yoke":
        oxide = smooth((brush * 0.57 + waves * 0.57 - 0.37) * 2)
        dye -= oxide * 31 + np.maximum(0.0, pores) * 9.3
        bump += oxide * 0.33
        gloss += oxide * 35
        metallic -= oxide * 70
    if name in ("resin", "bakelite"):
        gloss += waves * 2 + brush * 1.4
        bump += waves * 0.23 + brush * 0.035
        dye *= 0.75
        if name == "resin":
            stamp = textmask("ASTRACOM", 0.395, 0.276, 0.21, 0.038)
            m = blur(stamp, 2)
            bump += m * 1.22
            ao -= m * 16
            dye += m * 4.0
            gloss -= m * 15.0
    if name == "wire":
        coil = (np.cos((X - Y * 0.065) * 2 * pi / 8) + 1) / 2
        bump += coil * 0.72
        dye += coil * 3.8
    if name == "knurl":
        bump += np.cos(u * pi * 88) * 0.64
        dye += np.cos(u * pi * 88) * 4.2
    if name == "jack":
        # Project the ink into the same UV plane on the contoured jack and flat panel.
        mark = textmask("NEXIS", 0.347, 0.401, 0.306, 0.048)
        mark += textmask("U-94A/U", 0.287, 0.716, 0.426, 0.05)
        mark += textmask("M9177/5-2", 0.244, 0.790, 0.512, 0.048)
        m = blur(mark, 2)
        dye += m * 5.65
        bump += m * 1.36
        gloss -= m * 9
    if name in ("brand", "logo", "battery"):
        if name == "brand":
            mark = -textmask("PELTAR", 0.16, 0.16, 0.68, 0.68)
        elif name == "logo":
            mark = textmask("NEXIS", 0.10, 0.19, 0.80, 0.62)
        else:
            # Raised polarities and locking direction on the battery door.
            mark = np.zeros_like(u)
            for sign in (-1, 1):
                a = sign * (u - 0.5)
                hoop = abs(np.hypot((a - 0.31) * 2.8, v - 0.5) - 0.202) < 0.020
                arrow = (abs(v - 0.5) < 0.038) & (abs(a - 0.38) < 0.024)
                mark += ((hoop & (a < 0.371)) | arrow).astype("f")
            mark += ((abs(u - 0.5) < 0.227) & (abs(v - 0.59) < 0.019)).astype("f")
            mark += textmask("+", 0.156, 0.417, 0.055, 0.145) + textmask("−", 0.789, 0.477, 0.055, 0.04)
            mark *= -0.72
        m = blur(mark, 4)
        ao += np.minimum(0, m) * 52
        bump += m * 1.65
        dye += m * 7.8
        gloss -= abs(m) * 10
    elif name == "slotted":
        d = abs(v - 0.50)
        slot = smooth((0.068 - d) * 190)
        bump -= slot * 2.2
        dye -= slot * 108
        ao -= slot * 115
        gloss += slot * 40
    elif name in ("sticker", "inline", "talk"):
        if name == "sticker":
            mark = textmask("4N   PELTAR", 0.07, 0.08, 0.69, 0.235)
            mark += textmask("TYPE   88063–B", 0.07, 0.381, 0.84, 0.20)
            mark += textmask("No.  07216314", 0.07, 0.66, 0.72, 0.2)
        elif name == "inline":
            mark = textmask("SORLIN   •   TX", 0.14, 0.12, 0.72, 0.28) + textmask(
                "78601-32-S", 0.19, 0.57, 0.62, 0.28
            )
        else:
            mark = textmask("TALK  ➜", 0.07, 0.24, 0.87, 0.52)
        mark = np.clip(mark, 0, 1)
        dye += (165 if name == "talk" else -181) * mark
        bump += mark * 0.075
        gloss -= mark * 10
    if ATLAS == "CW_R148":
        r148_finish(
            name,
            u,
            v,
            X,
            Y,
            rng,
            pores,
            brush,
            waves,
            noise,
            gloss,
            ao,
            dye,
            bump,
            metallic,
            textmask,
            smooth,
            blur,
        )

    def u8(x):
        return np.clip(np.rint(x), 0, 255).astype("B")

    def pad(a):
        return np.pad(a, ((p, p), (p, p), (0, 0)), mode="edge")

    rgb = np.array(color, dtype="f") + dye[:, :, None]
    gy, gx = np.gradient(blur(bump, 1))
    norm = 127.48 / np.sqrt(1.0 + gx * gx + gy * gy)
    return pad(u8(np.dstack((rgb, gloss)))), pad(
        u8(np.dstack((127.5 - gx * norm, 127.5 - gy * norm, metallic, ao)))
    )


def paint():
    bcr = np.full((SIZE, SIZE, 4), (33, 34, 37, 140), dtype="B")
    nmo = np.full((SIZE, SIZE, 4), (128, 128, 0, 255), dtype="B")
    used = np.zeros((SIZE, SIZE), dtype="B")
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
        tex = node("TexImage", -1040, y)
        path = DATA / f"{ATLAS}_{mode}.tif"
        im = bpy.data.images.get(path.name)
        if im is None:
            im = bpy.data.images.load(str(path))
        else:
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
    s = node("SeparateColor", -705, -108)
    link(n.outputs[0], s.inputs[0])
    y = node("Math", -510, -240)
    y.operation = "SUBTRACT"
    y.inputs[0].default_value = 1
    link(s.outputs[1], y.inputs[1])
    c = node("CombineColor", -268, -92)
    c.inputs[2].default_value = 1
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
