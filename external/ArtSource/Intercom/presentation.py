"""One-to-one presentation and library packaging. Production coordinates stay local."""

from mathutils import Euler, Matrix


def unpose(scene):
    for ob in scene.objects:
        if ob.parent and ob.parent.get("Display transform", False):
            ob.parent = None
            ob.matrix_basis = Matrix.Identity(4)
    bpy.context.view_layer.update()


def place(scene, model, xy, angles):
    items = scene.collection.children[model].objects
    holder = bpy.data.objects.new("Layout " + model, None)
    scene.collection.children[STUDIO].objects.link(holder)
    holder.empty_display_size = 0.012
    holder.hide_set(True)
    holder["Display transform"] = True
    holder.rotation_euler = Euler(tuple(radians(v) for v in angles), "XYZ")
    rot = holder.rotation_euler.to_matrix()
    live = items[model + "_LOD0"]
    vertices = np.array([rot @ v.co for v in live.data.vertices])
    lo, hi = vertices.min(0), vertices.max(0)
    holder.location = (
        xy[0] * 0.001 - (lo[0] + hi[0]) * 0.5,
        xy[1] * 0.001 - (lo[1] + hi[1]) * 0.5,
        0.00003 - lo[2],
    )
    for ob in items:
        if not ob.parent:
            ob.parent = holder
        ob.hide_render = ob != live
        ob.hide_set(ob.hide_render)
        if ob.type == "ARMATURE":
            ob.show_in_front = True
            ob.data.display_type = "STICK"
            ob.data.show_names = True
    print(
        "Layout",
        model,
        np.round(lo * 1000 + V(holder.location) * 1000, 1),
        np.round(hi * 1000 + V(holder.location) * 1000, 1),
    )


STUDIO = "IC Studio"
LIBRARY = "Intercom"
SHEETS = ("IC_C2298", "IC_C12357", "IC_AM1780", "IC_Dual", "IC_LS671")
LAYOUT = (
    (VIC1, (306, -102), (90, 0, 2)),
    (VIC3, (124, -103), (90, 0, -3)),
    (MASTER, (245, 71), (90, 0, 0)),
    (OUTLET, (59, 121), (90, 0, 0)),
    (DUAL, (55, 18), (90, 0, -3)),
    (SIX, (7, 16), (0, 0, -2)),
    (SPEAKER, (-140, -66), (90, 0, 2)),
    (TRAY, (-122, 139), (81, 0, -2)),
    (DROP, (-375, 2), (74, 0, 1)),
)


def overview(file=None, pixels=1860, samples=14):
    scene = setup()
    unpose(scene)
    target = V((-0.046, 0.005, 0.057))
    lights(target, 1.5)
    helpers = scene.collection.children[STUDIO]
    for o in helpers.objects:
        if o.type != "LIGHT":
            continue
        o.hide_set(True)
        if o.name.startswith("Silk"):
            o.location = (0.61, 0.14, 0.80)
            o.data.energy = 20
            o.data.size = 0.44
        elif o.name.startswith("Rim"):
            o.location = (-0.38, -0.43, 0.46)
            o.data.energy = 12.0
            o.data.size = 0.37
        elif o.name.startswith("Strip"):
            o.location = (-0.32, 0.54, 0.25)
            o.data.energy = 2.2
        else:
            o.location = (-0.53, 0.68, 0.56)
            o.data.energy = 4.2
        o.rotation_euler = (target - o.location).to_track_quat("-Z", "Y").to_euler()
    surf = bpy.data.meshes.new("Studio surface")
    surf.from_pydata([(-4, -4, 0), (4, -4, 0), (4, 4, 0), (-4, 4, 0)], [], [(0, 1, 2, 3)])
    table = bpy.data.objects.new("Studio surface", surf)
    helpers.objects.link(table)
    table.hide_set(True)
    mat = bpy.data.materials.get("Matte graphite") or bpy.data.materials.new("Matte graphite")
    mat.use_nodes = True
    bs = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    bs.inputs["Base Color"].default_value = (0.093, 0.106, 0.122, 1)
    bs.inputs["Roughness"].default_value = 0.88
    surf.materials.append(mat)
    for spec in LAYOUT:
        place(scene, *spec)
    cam = scene.camera
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = 0.986
    cam.data.clip_start = 0.005
    cam.data.clip_end = 25
    cam.location = target + V((0.016, 0.686, 1.86))
    cam.rotation_euler = (target - cam.location).to_track_quat("-Z", "Y").to_euler()
    cam.hide_set(True)
    bg = next(n for n in scene.world.node_tree.nodes if n.type == "BACKGROUND")
    bg.inputs[1].default_value = 0.35
    scene.render.resolution_x = pixels
    scene.render.resolution_y = round(pixels * 0.55)
    scene.render.filepath = str(file) if file else "//" + LIBRARY + ".png"
    scene.cycles.samples = samples
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = scene.objects[LAYOUT[0][0] + "_LOD0"]
    bpy.context.view_layer.update()
    if file:
        bpy.ops.render.render(write_still=True)
    return scene


def package(scene, destination):
    """Pack exactly the selected scene and its maps. No other scenes or scripts."""
    target = Path(destination)
    names = [v[0] for v in LAYOUT]
    assert scene.name == LIBRARY and len(set(names)) == len(names)
    assert {c.name for c in scene.collection.children} == set(names) | {STUDIO}
    meshes = [
        o for name in names for o in scene.collection.children[name].objects if o.type == "MESH"
    ]
    assert len(meshes) == 5 * len(names)
    assert {o.name for o in meshes if not o.hide_render} == {name + "_LOD0" for name in names}
    for name in names:
        c = scene.collection.children[name]
        c.color_tag = (
            "COLOR_04"
            if name.startswith("Intercom_")
            else "COLOR_05"
            if name.startswith("Bracket_")
            else "COLOR_03"
        )
    scene.collection.children[STUDIO].color_tag = "COLOR_08"
    images = {
        n.image
        for ob in meshes
        for n in ob.data.materials[0].node_tree.nodes
        if n.type == "TEX_IMAGE"
    }
    expected = {a + "_" + b + ".tif" for a in SHEETS for b in ("BCR", "NMO")}
    assert {im.name for im in images} == expected
    for im in images:
        path = Path(bpy.path.abspath(im.filepath))
        if not im.packed_file:
            im.pack()
        assert im.packed_file and im.packed_file.size > 0
        if path.is_file():
            assert bytes(im.packed_file.data) == path.read_bytes(), im.name
        if im.name.startswith("IC_Dual_"):
            im.filepath = "//../CommsWear/Reforger/Data/" + im.name.replace("IC_Dual", "CW_Comms")
        elif im.name.startswith("IC_LS671_"):
            im.filepath = "//../RT1523/Reforger/Data/" + im.name.replace("IC_LS671", "MX12275")
        else:
            im.filepath = "//Reforger/Data/" + im.name
    scene.render.filepath = "//" + LIBRARY + ".png"
    scene.render.resolution_x = 2560
    scene.render.resolution_y = 1408
    scene.cycles.samples = 36
    scene["Units"] = "Metres in Blender. Game coordinates are X, Z, Y."
    scene["Editing"] = (
        "Edit the LOD0 mesh or its rig in each collection. Studio parents position the display only."
    )
    scene["Export"] = (
        "Use unpose(scene) before exporting an edited collection. See README.md for the rebuild path."
    )
    bpy.context.view_layer.update()
    bpy.data.libraries.write(str(target), {scene}, fake_user=True, compress=True, path_remap="NONE")
    with bpy.data.libraries.load(str(target)) as (source, dest):
        assert set(source.scenes) == {LIBRARY}
        assert set(source.images) == expected
        assert len(source.armatures) == sum(name in MOVING for name in names)
        assert not source.texts and not getattr(source, "libraries", [])
        assert set(source.meshes) == {o.data.name for o in meshes} | {"Studio surface"}
    print("Archive", target.name, target.stat().st_size, len(meshes), len(images))
