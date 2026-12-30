from contextlib import contextmanager, nullcontext


@contextmanager
def triangle_copy(objects):
    """Triangulate a temporary copy and restore its split normals by loop ID.

    The FBX exporter's automatic triangulation can change the tangent basis in
    which Blender encodes a custom normal. Preserve the editable quads and
    transfer the decoded vectors after the final topology change.
    """
    from bmesh import new, ops

    swaps = []
    try:
        for obj in objects:
            if obj.type != "MESH":
                continue
            original = obj.data
            temp = original.copy()
            swaps.append((obj, original, temp))
            reference = np.empty((len(original.loops), 3), dtype="f")
            original.corner_normals.foreach_get("vector", reference.ravel())
            uvnum = temp.attributes.new("ExportLoop", "INT", "CORNER")
            uvnum.data.foreach_set("value", np.arange(len(temp.loops), dtype=np.int32))
            bm = new()
            try:
                bm.from_mesh(temp)
                ops.triangulate(bm, faces=list(bm.faces), quad_method="BEAUTY", ngon_method="BEAUTY")
                bm.to_mesh(temp)
            finally:
                bm.free()
            src = temp.attributes["ExportLoop"]
            indices = np.empty(len(temp.loops), dtype=np.int32)
            src.data.foreach_get("value", indices)
            temp.attributes.remove(src)
            temp.update()
            source_ids = np.empty(len(original.loops), dtype=np.int32)
            new_ids = np.empty(len(temp.loops), dtype=np.int32)
            original.loops.foreach_get("vertex_index", source_ids)
            temp.loops.foreach_get("vertex_index", new_ids)
            assert np.array_equal(source_ids[indices], new_ids), obj.name
            normals = reference[indices]
            if temp.attributes.get("custom_normal"):
                temp.attributes.remove(temp.attributes["custom_normal"])
            temp.normals_split_custom_set(normals.tolist())
            temp.update()
            after = np.empty_like(normals)
            temp.corner_normals.foreach_get("vector", after.ravel())
            residual = np.linalg.norm(after - normals, axis=1).max()
            # Blender quantizes custom loop normals, especially near the pole.
            # Bound the worst angular deviation on the final triangle basis.
            assert residual < 2 * sin(radians(0.2) * 0.5), (obj.name, residual)
            obj.data = temp
            assert len(temp.vertices) == len(original.vertices)
            assert len(temp.polygons) == len(original.loop_triangles)
            assert len(temp.loops) == 3 * len(temp.polygons)
        bpy.context.view_layer.update()
        yield
    finally:
        for obj, original, temp in swaps:
            obj.data = original
            bpy.data.meshes.remove(temp)
        bpy.context.view_layer.update()


"""One local-space rigid attachment per FBX. Each asset owns its five mesh levels."""


def attach(name, sockets):
    group = bpy.context.scene.collection.children[name]
    rig = bpy.data.armatures.new(name + "_Skeleton")
    arm = bpy.data.objects.new(name + "_Rig", rig)
    group.objects.link(arm)
    bpy.ops.object.select_all(action="DESELECT")
    arm.select_set(True)
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="EDIT")
    root = rig.edit_bones.new("i_root")
    root.head = V((0, 0, 0))
    root.tail = 0.015 * Y
    root.align_roll(Z)
    for key, (point, direction) in sockets.items():
        bone = rig.edit_bones.new(key)
        bone.head = V(point) * 0.001
        out = V(direction).normalized()
        bone.tail = bone.head + out * 0.007
        bone.align_roll(-X if key == "i_key" else Z if abs(out.z) < 0.9 else -Y if out.z > 0 else Y)
        bone.parent = root
    bpy.ops.object.mode_set(mode="OBJECT")
    for o in group.objects:
        if o.type != "MESH":
            continue
        assert not o.parent
        o.parent = arm
        slot = o.vertex_groups.new(name="i_root")
        slot.add(list(range(len(o.data.vertices))), 1.0, "REPLACE")
        if "i_key" in sockets:
            key_id = o["Part names"].split(" | ").index("Key plunger")
            part = o.data.attributes["Part"].data
            verts = sorted(
                {j for p in o.data.polygons if part[p.index].value == key_id for j in p.vertices}
            )
            assert verts and max(o.data.vertices[i].co.x for i in verts) > 0.027
            slot.remove(verts)
            o.vertex_groups.new(name="i_key").add(verts, 1.0, "REPLACE")
        if "i_band" in sockets:
            # Whole rigid parts fold out of sight inside a helmet. No mesh bridges
            # the controls, so scaling the band cannot stretch a cushion or socket.
            labels = o["Part names"].split(" | ")
            ids = {
                i
                for i, s in enumerate(labels)
                if s.endswith(("Crown sleeve", "Upper springs", "Headband interconnect"))
            }
            part = o.data.attributes["Part"].data
            verts = sorted({j for p in o.data.polygons if part[p.index].value in ids for j in p.vertices})
            assert verts and all(o.data.vertices[i].co.z > -0.014 for i in verts)
            slot.remove(verts)
            o.vertex_groups.new(name="i_band").add(verts, 1.0, "REPLACE")
        assert all(len(v.groups) == 1 and v.groups[0].weight == 1 for v in o.data.vertices)
        mod = o.modifiers.new("Rigid assembly", "ARMATURE")
        mod.object = arm
    arm.hide_render = True
    arm.hide_set(True)
    return arm


def export_model(name, sockets=None):
    group = bpy.context.scene.collection.children[name]
    assert not any(o.parent and o.parent.get("Display transform") for o in group.objects), (
        "Call unpose(scene) before export"
    )
    if sockets is not None and not group.objects.get(name + "_Rig"):
        attach(name, sockets)
    bpy.ops.object.select_all(action="DESELECT")
    for ob in group.objects:
        ob.hide_set(False)
        ob.select_set(True)
        if ob.type == "MESH":
            assert audit(ob, True)
            assert not collisions(ob)
    bpy.context.view_layer.objects.active = group.objects[name + "_LOD0"]
    bpy.context.view_layer.update()
    file = OUT / (name + ".fbx")
    preserve = name in PANEL_SWITCHES
    with triangle_copy(group.objects) if preserve else nullcontext():
        bpy.ops.export_scene.fbx(
            filepath=str(file),
            check_existing=False,
            use_selection=True,
            apply_unit_scale=True,
            global_scale=1,
            axis_forward="-Z",
            axis_up="Y",
            use_mesh_modifiers=False,
            mesh_smooth_type="FACE",
            use_tspace=True,
            use_triangles=not preserve,
            add_leaf_bones=False,
            armature_nodetype="NULL",
            primary_bone_axis="Y",
            secondary_bone_axis="X",
            bake_anim=False,
            use_custom_props=False,
            object_types={"MESH", "ARMATURE"},
            path_mode="STRIP",
        )
    for ob in group.objects:
        ob.select_set(False)
        ob.hide_set(not ob.name.endswith("_LOD0"))
    print(file.name, file.stat().st_size)
