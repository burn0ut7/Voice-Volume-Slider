"""To-scale studio overview. Poses live on presentation empties, outside the FBX collections."""

from pathlib import Path
from mathutils import Euler, Matrix


def arrange(scene, name, offset, angles):
    group = scene.collection.children[name]
    holder = bpy.data.objects.new("Pose " + name, None)
    scene.collection.children["Studio"].objects.link(holder)
    holder.empty_display_size = 0.012
    holder.empty_display_type = "PLAIN_AXES"
    holder.hide_set(True)
    holder["Display transform"] = True
    active = group.objects[name + "_LOD0"]
    rot = Euler(tuple(radians(x) for x in angles), "XYZ")
    mat = rot.to_matrix()
    low = min((mat @ v.co).z for v in active.data.vertices)
    holder.rotation_euler = rot
    holder.location = (offset[0] * 0.001, offset[1] * 0.001, -low + 0.00008)
    for ob in group.objects:
        if ob.parent is None:
            ob.parent = holder
        ob.hide_render = ob != active
        ob.hide_set(ob.hide_render)
        if ob.type == "ARMATURE":
            ob.data.show_names = True
            ob.show_in_front = True
            ob.data.display_type = "STICK"


def backdrop(scene):
    mesh = bpy.data.meshes.new("Table")
    mesh.from_pydata(
        [(a * 3, b * 3, 0.0) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))], [], [(0, 1, 2, 3)]
    )
    ground = bpy.data.objects.new("Table", mesh)
    scene.collection.children["Studio"].objects.link(ground)
    ground.hide_set(True)
    mat = bpy.data.materials.get("Table linen") or bpy.data.materials.new("Table linen")
    mat.use_nodes = True
    bs = mat.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value = (0.139, 0.145, 0.145, 1.0)
    bs.inputs["Roughness"].default_value = 0.86
    mesh.materials.append(mat)


def drape(scene, name):
    """Bend the editable rig for the studio shot without changing its rest shape."""
    from mathutils import Quaternion

    n, pitch, _ = RUNS[name]
    rig = scene.collection.children[name].objects[name + "_Rig"]
    rig["Studio bend"] = True
    point = V((0, 0, 0))

    def angle(k):
        # Headings on the table. The return bend uses eight equal chords.
        if name == COLLAR:
            return pi / 2 + 0.13 * cos(2 * pi * k / (n - 1) + 0.96)
        return -pi / 2 + pi * min(1, max(0, (k - 21) / 8)) + 0.065 * sin(4 * pi * k / (n - 1))

    for k in range(n):
        bone = rig.pose.bones[f"i_run_{k}"]
        bone.rotation_mode = "QUATERNION"
        bone.rotation_quaternion = Quaternion(Z, angle(k))
        bone.location = (point - Y * k * pitch) * 0.001
        point += pitch * V((-sin(angle(k + 0.5)), cos(angle(k + 0.5)), 0))


def unpose(scene):
    # All authored objects have identity transforms at their model datum.
    # Moving the presentation helpers never changes mesh or socket space.
    for ob in scene.objects:
        if ob.parent and ob.parent.get("Display transform", False):
            if ob.get("Studio bend"):
                for bone in ob.pose.bones:
                    bone.matrix_basis = Matrix.Identity(4)
                del ob["Studio bend"]
            ob.parent = None
            ob.matrix_basis = Matrix.Identity(4)


def presentation(file=None, pixels=1400, samples=14):
    s = setup()
    unpose(s)
    centre = V((0.004, 0.021, 0.057))
    lights(centre, 1.65)
    studio = s.collection.children["Studio"]
    for o in studio.objects:
        if o.type != "LIGHT":
            continue
        o.hide_set(True)
        if o.name == "Silk":
            o.data.energy = 28
            o.location = (0.54, 0.18, 0.78)
            o.data.size = 0.455
        elif o.name == "Rim":
            o.data.energy = 13.4
            o.location = (-0.42, -0.48, 0.51)
            o.data.size = 0.31
        elif o.name == "Strip":
            o.data.energy = 1.6
            o.location = (-0.2, 0.42, 0.19)
        else:
            o.location = (-0.62, 0.65, 0.45)
            o.data.energy = 4.0
        o.rotation_euler = (centre - o.location).to_track_quat("-Z", "Y").to_euler()
    backdrop(s)
    for data in [
        (FIELD, (196, -114), (-0.45, 0.6, -49)),
        (CREW, (-178, -122), (-4.125, 5.35, -45)),
        (POCKET, (7, -43), (0, 0, -18)),
        (KEY, (235, 151), (90, -5.85, 53)),
        (PLUG, (133, 168), (90.3, 0, 22)),
        (BOOT, (81, 143), (0, 0, 22)),
        (SELECTOR, (0, 151), (90, 0, -17)),
        (RECEIVER, (-182, 153), (4.875, 18.775, -31)),
    ]:
        arrange(s, *data)
    for name, offset in ((PATCH, (-19, 213)), (COLLAR, (154, 242))):
        arrange(s, name, offset, (0, 0, 0))
        drape(s, name)
    c = s.camera
    c.data.type = "PERSP"
    c.data.lens = 102

    c.data.clip_start = 0.003
    c.data.clip_end = 40.0
    c.location = centre + V((0, 1.61, 1.244))
    c.rotation_euler = (centre - c.location).to_track_quat("-Z", "Y").to_euler()
    c.hide_set(True)
    bg = next(n for n in s.world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[1].default_value = 0.31
    s.render.resolution_x = pixels
    s.render.resolution_y = round(pixels * 0.694)
    s.render.filepath = str(file) if file else "//CommsWear.png"
    s.cycles.samples = samples
    bpy.context.view_layer.update()
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = s.objects[FIELD + "_LOD0"]
    if file:
        bpy.ops.render.render(write_still=True)
        print("Rendered", file)
    return s


def package(scene, filepath):
    """Write only the product scene, with six original texture sources packed."""
    target = Path(filepath)
    names = (FIELD, CREW, RECEIVER, KEY, SELECTOR, PLUG, BOOT, POCKET, *RUNS)
    assert scene.name == "CommsWear"
    assert {c.name for c in scene.collection.children} == set(names) | {"Studio"}
    meshes = [o for name in names for o in scene.collection.children[name].objects if o.type == "MESH"]
    assert len(meshes) == 5 * len(names)
    assert len([o for o in meshes if not o.hide_render]) == len(names)
    for name in names:
        child = scene.collection.children[name]
        child.color_tag = (
            "COLOR_04"
            if name.startswith("Headset")
            else "COLOR_05"
            if name.startswith("PTT")
            else "COLOR_03"
        )
    scene.collection.children["Studio"].color_tag = "COLOR_08"
    images = {
        node.image
        for o in meshes
        for node in o.data.materials[0].node_tree.nodes
        if node.type == "TEX_IMAGE"
    }
    expected = {
        f"{atlas}_{mode}.tif" for atlas in ("CW_Comms", "CW_Webbing", "CW_R148") for mode in ("BCR", "NMO")
    }
    assert {i.name for i in images} == expected
    for image in images:
        source = DATA / image.name
        if not image.packed_file:
            image.pack()
        assert bytes(image.packed_file.data) == source.read_bytes(), image.name
        image.filepath = "//Reforger/Data/" + image.name
    scene.render.filepath = "//CommsWear.png"
    scene.render.resolution_x = 2520
    scene.render.resolution_y = 1749
    scene.cycles.samples = 40
    scene["Source"] = "VoiceVolumeSliderDev / CommsWear"
    scene["Units"] = "Metres, +Y forward and +Z up in Blender"
    scene["Editing"] = (
        "Use the LOD0 mesh in each collection. Pose empties and cord bends are for display only."
    )
    scene["Export"] = (
        "Remove display poses and straighten leads with unpose(scene) before exporting. See STATUS.md."
    )
    bpy.context.view_layer.update()
    # Writing this scene as a library excludes measuring templates and unrelated
    # work that may be present in separate scenes of the MCP session.
    bpy.data.libraries.write(str(target), {scene}, fake_user=True, compress=True, path_remap="NONE")
    with bpy.data.libraries.load(str(target)) as (source, destination):
        assert set(source.scenes) == {scene.name}
        assert set(source.images) == expected
        assert len(source.armatures) == len(names) - 1
        assert not source.texts and not getattr(source, "libraries", [])
        assert set(source.meshes) == {o.data.name for o in meshes} | {"Table"}
    print("Packed", target.name, target.stat().st_size)
