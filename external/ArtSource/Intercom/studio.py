"""Studio and export helpers. Run from Blender MCP with an isolated working scene."""

import os
import bpy
from mathutils import Vector, Matrix


def setup():
    scene = bpy.data.scenes.get("Intercom") or bpy.data.scenes.new("Intercom")
    bpy.context.window.scene = scene
    scene["Source"] = "VoiceVolumeSliderDev / Intercom"
    scene.unit_settings.system = "METRIC"
    if scene.world is None:
        scene.world = bpy.data.worlds.new("Intercom neutral")
    scene.world.use_nodes = True
    world = scene.world.node_tree
    bg = next(n for n in world.nodes if n.type == "BACKGROUND")
    bg.inputs[0].default_value = (0.69, 0.75, 0.824, 1)
    bg.inputs[1].default_value = 0.60
    scene.render.film_transparent = False
    try:
        scene.render.engine = "CYCLES"
    except TypeError as e:
        print(e)
    scene.cycles.samples = 12
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 5
    scene.cycles.diffuse_bounces = 2
    scene.cycles.glossy_bounces = 3
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 8
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGB"
    scene.render.image_settings.color_depth = "8"
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.view_settings.exposure = 0.035
    if not scene.camera:
        o = bpy.data.objects.new("Intercom view", bpy.data.cameras.new("Intercom view"))
        scene.collection.objects.link(o)
        scene.camera = o
    return scene


def clean(collection):
    for o in list(collection.objects):
        data = o.data
        bpy.data.objects.remove(o, do_unlink=True)
        if data and not data.users:
            if isinstance(data, bpy.types.Mesh):
                bpy.data.meshes.remove(data)
            elif isinstance(data, bpy.types.Armature):
                bpy.data.armatures.remove(data)
            elif isinstance(data, bpy.types.Light):
                bpy.data.lights.remove(data)


def group(name):
    scene = bpy.context.scene
    coll = scene.collection.children.get(name)
    if not coll:
        coll = bpy.data.collections.new(name)
        scene.collection.children.link(coll)
    else:
        clean(coll)
    return coll


def build(name, fn, levels=range(5)):
    scene = setup()
    c = group(name)
    mat = surface()
    for lod in levels:
        m = Parts(lod)
        fn(m)
        ob = m.materialize(c, name + "_LOD" + str(lod), mat)
        ob.hide_render = lod != 0
        ob.hide_set(lod != 0)
        print(name, lod, len(ob.data.loop_triangles))
    return c


def lights(center, scale):
    c = group("IC Studio")
    for key, xyz, power, size, rgb in [
        ("Silk", (-0.46, 0.35, 0.58), 8.8, 0.54, (1, 0.94, 0.86)),
        ("Bounce", (0.5, 0.38, 0.21), 4.2, 0.42, (0.83, 0.9, 1)),
        ("Rim", (-0.13, -0.54, 0.39), 11.0, 0.37, (0.88, 0.94, 1)),
        ("Strip", (0.04, 0.2, -0.47), 1.25, 0.36, (1, 0.9, 0.79)),
    ]:
        l = bpy.data.lights.new(key, "AREA")
        l.energy = power * scale**2
        l.shape = "DISK"
        l.size = size * scale
        l.color = rgb
        o = bpy.data.objects.new(key, l)
        c.objects.link(o)
        o.location = V(xyz) * scale + center
        o.rotation_euler = (center - o.location).to_track_quat("-Z", "Y").to_euler()


def view(
    name,
    eye,
    aim=(0, 16, 36),
    width=174,
    lod=0,
    px=890,
    py=None,
    lens=75,
    light=1,
    samples=9,
    save_to=None,
):
    s = bpy.context.scene
    assert s.name == "Intercom"
    c = s.camera
    active = name + "_LOD" + str(lod)
    assert s.objects.get(active)
    for o in s.objects:
        if o.type == "MESH":
            o.hide_render = o.name != active
            o.hide_set(o.hide_render)
    center = V(aim) * 0.001
    lights(center, light)
    c.data.type = "ORTHO" if not lens else "PERSP"
    c.data.ortho_scale = width * 0.001
    c.data.lens = lens or 80
    c.data.clip_start = 0.001
    c.data.clip_end = 60
    c.location = V(eye).normalized() * ((lens or 80) / 36 * width * 0.001) + center
    c.rotation_euler = (center - c.location).to_track_quat("-Z", "Y").to_euler()
    s.render.resolution_x = px
    s.render.resolution_y = py or px
    s.cycles.samples = samples
    bpy.context.view_layer.update()
    if save_to:
        s.render.filepath = str(save_to)
        bpy.ops.render.render(write_still=True)
        print("Frame", active, s.render.filepath)
