"""Independently driven cable stations along Blender +Y (Enfusion +Z).

The bound rest position is already included in each i_run_N pivot. Runtime
offsets are relative to that rest position. No ring is parented to another.
"""

COLLAR = "Cord_Collar"
PATCH = "Cord_Patch"
RUNS = {COLLAR: (13, 20.0, 2.1), PATCH: (45, 12.0, 2.4)}


def cable_surface(m, count, pitch, radius):
    # Circumferential sample 0 is model +X. Each closed band shares positions
    # with its neighbours, including where the jacket UV repeat turns over.
    sides = m.l(8, 6, 5, 4, 3)
    stride = m.l(1, 1, 1, 2, 2)
    stations = list(range(0, count, stride))
    assert stations[-1] == count - 1
    turns = [(cos(2 * pi * k / sides), -sin(2 * pi * k / sides)) for k in range(sides)]
    rings = []
    m.mark("Rubber jacket")
    for k in stations:
        rings.append([m.vert((radius * x, k * pitch, radius * z)) for x, z in turns])
    repeat = 2 if pitch == 20.0 else 4
    span = 2 * pi * radius / (pitch * repeat) * (420 - 2 * MARGIN) / (480 - 2 * MARGIN)
    for i, (a, b) in enumerate(zip(rings, rings[1:])):
        v0 = stations[i] % repeat / repeat
        v1 = v0 + stride / repeat
        assert v1 <= 1.0
        for j in range(sides):
            h = (j + 1) % sides
            u0 = 0.5 + span * (j / sides - 0.5)
            u1 = 0.5 + span * ((j + 1) / sides - 0.5)
            # Emit the final triangles before setting custom normals. Retessellating
            # quads in the FBX writer changes the normal frame on end rings.
            m.face([a[j], a[h], b[h]], [(u0, v0), (u1, v0), (u1, v1)], "rubber")
            m.face([a[j], b[h], b[j]], [(u0, v0), (u1, v1), (u0, v1)], "rubber")
    # End triangles reuse the same weighted ring. No extra centre vertices.
    for end in (0, -1):
        m.mark("Tail face" if end else "Seat face")
        for k in range(1, sides - 1):
            ids = [0, k, k + 1] if end else [0, k + 1, k]
            m.face(
                [rings[end][j] for j in ids],
                [(0.5 + turns[j][0] * 0.35, 0.5 - turns[j][1] * 0.35) for j in ids],
                "rubber",
                True,
            )


def cable_rig(name):
    count, pitch, radius = RUNS[name]
    group = bpy.context.scene.collection.children[name]
    controls = {f"i_run_{k}": ((0, pitch * k, 0), Y) for k in range(count)}
    rig = attach(name, controls)
    for k in range(count):
        b = rig.data.bones[f"i_run_{k}"]
        assert b.parent.name == "i_root"
        assert (b.head_local - Y * (pitch * 0.001 * k)).length < 1e-6
        assert b.matrix_local.to_3x3() == Matrix.Identity(3)
    for ob in group.objects:
        if ob.type != "MESH":
            continue
        ob.vertex_groups.remove(ob.vertex_groups["i_root"])
        m = ob.data
        sets = [[] for _ in range(count)]
        normals = []
        for v in m.vertices:
            k = int(round(v.co.y * 1000.0 / pitch))
            axis = Y * (k * pitch * 0.001)
            delta = v.co - axis
            assert abs(delta.y) < 1.0e-7 and abs(delta.length - 0.001 * radius) < 1.0e-7
            sets[k].append(v.index)
            normals.append(V((delta.x, 0, delta.z)).normalized())
        for k, indices in enumerate(sets):
            g = ob.vertex_groups.new(name=f"i_run_{k}")
            if indices:
                g.add(indices, 1.0, "REPLACE")
        assert all(len(v.groups) == 1 and v.groups[0].weight == 1.0 for v in m.vertices)
        # Preserve radial shading at the four- and three-sided distances too.
        for edge in m.edges:
            u, v = (m.vertices[i].co.y for i in edge.vertices)
            edge.use_edge_sharp = abs(u - v) < 1.0e-7 and (
                u < 1.0e-7 or abs(u - (count - 1) * pitch * 0.001) < 1.0e-7
            )
        loopnorm = [None] * len(m.loops)
        for face in m.polygons:
            cap = abs(face.normal.y) > 0.9999
            face.use_smooth = not cap
            for li in face.loop_indices:
                j = m.loops[li].vertex_index
                loopnorm[li] = (Y if m.vertices[j].co.y > 0 else -Y) if cap else normals[j]
        m.normals_split_custom_set(loopnorm)
        m.update()
        assert max((v.vector - loopnorm[idx]).length for idx, v in enumerate(m.corner_normals)) < 0.0005
        assert len(sets[0]) == len(sets[-1])
    return rig


def assemble_cord(name):
    build(name, lambda m: cable_surface(m, *RUNS[name]))
    cable_rig(name)
    export_model(name)
    check_cord(name)


def check_cord(name):
    count, pitch, radius = RUNS[name]
    for lod, nsides in enumerate((8, 6, 5, 4, 3)):
        model = bpy.data.objects[f"{name}_LOD{lod}"]
        mesh = model.data
        stride = 2 if lod >= 3 else 1
        used = list(range(0, count, stride))
        assert len(mesh.vertices) == nsides * len(used)
        assert len(mesh.loop_triangles) == 2 * nsides * (len(used) - 1) + 2 * (nsides - 2)
        assert all(0 < t < 1 for q in mesh.uv_layers.active.data for t in q.uv)
        assert len(mesh.materials) == 1 and mesh.materials[0].name == "CW_Comms"
        for i, k in enumerate(used):
            for j in range(nsides):
                v = mesh.vertices[i * nsides + j]
                assert model.vertex_groups[v.groups[0].group].name == f"i_run_{k}"
                assert abs(v.co.y - k * pitch * 0.001) < 1e-7
    print(name, count, "independent rings", pitch, "mm pitch", radius, "mm radius")
