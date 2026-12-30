"""Rebuild the short or vehicle H-250 cord with Blender 5.3, running in a clean, background session.
Pass -- [--vehicle] followed by the destination FBX.
"""

import os
import sys
from math import cos, pi, sin, sqrt

import bpy

if (
    not bpy.app.background
    or "--" not in sys.argv
    or not sys.argv[-1].lower().endswith(".fbx")
):
    raise SystemExit(
        "Use Blender in background mode with -- followed by the output .fbx path"
    )

# Keep the same rig and the same cost per pose for the extended length.
# Each pair of guides interpolates two turns on the vehicle variant.
VEHICLE = "--vehicle" in sys.argv[sys.argv.index("--") + 1 :]
NAME = "Cord_H250_Long" if VEHICLE else "Cord_H250"
REVOLUTIONS = 2 if VEHICLE else 1
BAYS, TAIL = 46, 6
TURNS = BAYS * REVOLUTIONS
LAST = 2 * TAIL + BAYS
TIP, BODY = 0.095, 0.249 * REVOLUTIONS
MAJOR, MINOR = 0.0077, 0.00221
SKEW = 0.76
slope = BODY / (2 * pi * MAJOR * TURNS)
# Depth correction used in GRAY_LeadCoil.Draw. The tube is already
# skewed in the rest pose, so an increase in pitch need not stretch it.
HEIGHT = sqrt(1 + slope * slope) - SKEW * slope


def distance(j):
    if j < TAIL:
        return j * TIP / TAIL
    if j > LAST - TAIL:
        return TIP + BODY + (j - LAST + TAIL) * TIP / TAIL
    return TIP + (j - TAIL) * BODY / BAYS


def ease(t):
    t = max(0, min(1, t))
    return t * t * (3 - 2 * t)


bpy.ops.wm.read_factory_settings(use_empty=True)
link = bpy.context.scene.collection.objects.link
rig = bpy.data.armatures.new(NAME + "_Rig")
arm = bpy.data.objects.new(rig.name, rig)
link(arm)
arm.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode="EDIT")


def joint(name, z, parent=None):
    b = rig.edit_bones.new(name)
    b.head = (0, z, 0)
    b.tail = (0, z + 0.0045, 0)
    b.parent = parent
    b.roll = 0
    return b


root = joint("i_root", 0)
for i in range(LAST + 1):
    joint("i_arc_" + str(i), distance(i), root)
    if TAIL <= i <= LAST - TAIL:
        joint("i_wall_" + str(i), distance(i), root)
bpy.ops.object.mode_set(mode="OBJECT")
mat = bpy.data.materials.new("Lead_Jacket")


# The weight of each guide comes from the turn centre, never the
# longitudinal position of the tube surface. Inner and outer guides can
# change winding radius independently of jacket width with four weights.
def model(lod, samples, sides):
    name = NAME + "_LOD" + str(lod)
    vertices, weights, faces, texture = [], [], [], []
    rows = TAIL * 2 + BAYS * samples
    # The rubber ferrule seats inside the microphone housing. Bind all its
    # rings to the final guide so animation interpolation never opens the seam.
    ferrule = [
        (0, 0.00324),
        (0.002, 0.00395),
        (0.004, 0.00395),
        (0.005, 0.0036),
        (0.012, 0.0036),
    ]
    for i in range(rows + len(ferrule)):
        bay = (i - TAIL) / samples
        j = TAIL + bay
        u = bay * REVOLUTIONS
        if i < TAIL:
            j = i
            u = 0
        elif i > rows - TAIL:
            j = LAST - rows + i
            u = TURNS
        if i >= rows:
            j = LAST
        local = min(u, TURNS - u)
        fade = ease(local / 1.05)
        phase = 2 * pi * u
        x, z = cos(phase), sin(phase)
        r = MAJOR * fade
        radius = MINOR
        if i == 0:
            radius = 0.0032
        elif i in [1, rows - 1]:
            radius = 0.00257
        end_offset = 0
        if i >= rows:
            end_offset, radius = ferrule[i - rows]
        for h in range(sides):
            alpha = 2 * pi * h / sides
            c, s = cos(alpha), sin(alpha)
            radial = r + radius * c
            tangent = radius * s * (1 + (SKEW - 1) * fade)
            depth = -radius * s * HEIGHT * fade
            if lod >= 3:
                radial = 0.0035 * c
                tangent = 0.0035 * s
                depth = 0
                x, z = 1, 0
            vertices.append(
                (
                    radial * x - tangent * z,
                    distance(j) + depth + end_offset,
                    radial * z + tangent * x,
                )
            )
            texture.append((h / sides, i / rows))
            weight = (MAJOR + MINOR) * (1 + c) / (2 * (MAJOR + MINOR * c))
            blend = 1 - (1 - weight) * fade
            if lod >= 3:
                blend = 1
            group = {}
            base = min(int(j), LAST - 1)
            for guide, portion in [(base, base + 1 - j), (base + 1, j - base)]:
                if portion < 0.00001:
                    continue
                if not TAIL <= guide <= LAST - TAIL:
                    group["i_arc_" + str(guide)] = portion
                    continue
                for stem, amount in (("arc", blend), ("wall", 1 - blend)):
                    if amount * portion > 0.00001:
                        group[f"i_{stem}_{guide}"] = amount * portion
            weights.append(group)
            if i > 0:
                a = (i - 1) * sides + h
                b = (i - 1) * sides + (h + 1) % sides
                faces.append((a, a + sides, b + sides, b))
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    link(obj)
    obj.parent = arm
    obj.data.materials.append(mat)
    uv = mesh.uv_layers.new()
    for poly in mesh.polygons:
        poly.use_smooth = True
        seam = (poly.index + 1) % sides == 0
        for loop in poly.loop_indices:
            idx = mesh.loops[loop].vertex_index
            a, b = texture[idx]
            uv.data[loop].uv = (1 if (seam and a == 0) else a, b)
    groups = {
        key: obj.vertex_groups.new(name=key)
        for key in sorted(set().union(*(w.keys() for w in weights)))
    }
    for idx, row in enumerate(weights):
        for key, w in row.items():
            groups[key].add([idx], w, "REPLACE")
    mod = obj.modifiers.new("Armature", "ARMATURE")
    mod.object = arm
    assert len(vertices) == (rows + len(ferrule)) * sides
    assert max(map(len, weights)) <= 4
    assert all(abs(sum(row.values()) - 1) < 0.0001 for row in weights)
    assert all(set(row).issubset(rig.bones.keys()) for row in weights)
    print(name, len(vertices), len(faces) * 2, max(map(len, weights)))


levels = [(20, 8), (12, 6), (7, 4), (1, 5), (1, 3)]
if VEHICLE:
    levels[:3] = [(32, 7), (20, 5), (12, 4)]
for level, info in enumerate(levels):
    model(level, *info)
bpy.ops.export_scene.fbx(
    filepath=os.path.abspath(sys.argv[-1]),
    use_selection=False,
    apply_unit_scale=True,
    axis_forward="-Z",
    axis_up="Y",
    mesh_smooth_type="FACE",
    use_mesh_modifiers=False,
    use_tspace=True,
    add_leaf_bones=False,
    armature_nodetype="NULL",
    bake_anim=False,
    use_custom_props=False,
    object_types={"ARMATURE", "MESH"},
    path_mode="STRIP",
)
