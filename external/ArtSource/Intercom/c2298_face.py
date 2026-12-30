"""C-2298/VRC operating face for an existing case. Run in factory background Blender.
Pass an empty result path, then optionally the original Intercom source directory.
Reuses the existing station helpers and atlas. Does not rebuild the full station.
"""
import sys
from pathlib import Path
import bpy


def rim(m):
    # A single closed backing and continuous rolled perimeter. Leave the original
    # casting, side connectors and underneath fittings in their native positions.
    m.mark("Monitor face")
    k = m.l(5, 3, 2, 1, 0)
    profile = [(0, -0.36, 0), (0, 2.75, 0), (1.96, 2.75, .9), (1.96, 1.2, .9)]
    if m.lod <= 1:
        profile = [(0.21, -.36, 0), (0, -.15, 0), (0, 2.40, 0), (.35, 2.75, 0),
                   (1.58, 2.75, .71), (1.96, 2.37, .9), (1.96, 1.2, .9)]
    rings = []
    for inset, depth, rise in profile:
        outline = rect(105.1 - 2*inset, 88.8 - 2*(inset+rise), 3.8-inset, k)
        rings.append([V((-x, depth, z+rise)) for x,z in outline])
    ids = m.skin(rings, "cast", around=steps(rings[0]+[rings[0][0]]), flat=not k)
    m.cap(ids[0], "cast", back=True)
    # Uniform 0.9 scale for the printed detents and pointer sweep. Register
    # against the original atlas spindle at artwork (-26.3,-20.5) mm.
    st = [(.5+(-p.x+.33)/104.4, .5+(p.z-1.45)/84.6) for p in rings[-1]]
    assert all(0 < x < 1 for pair in st for x in pair)
    m.cap(ids[-1], "face", st=st)
    m.mark("Volume bridge")
    m.pad((0, -12.82, -43.94), Y, -X, 23, 2.02, 27.75, .65, "cast",
          edge=.17, k=m.l(2,1,0,0,0))
    m.pad((0, 2.92, -41.35), Y, -X, 48.4, 6.7, 1.88, .88, "cast",
          face="ridge", edge=.16, k=m.l(3,2,1,0,0))
    m.mark("Travel stops")
    stops = [(0,2.27),(6.52,2.27),(6.95,1.98)] if m.lod<3 else [(0,2.27),(6.95,2.16)]
    for x,z in ((41.685,18.082), (-12.288,-33.722)):
        m.turned((x,1.04,z), Y, stops, "dial", m.l(16,10,6,5,4))


def controls(m):
    # Reuse the original moving lever and indexed grip, scaled about each
    # shaft. Preserve all finish IDs and split normals at the pointer stripe.
    first = len(m.vertices)
    monitor1(m)
    o = V(C1["i_monitor"][0])
    # Keep both bright end faces visible through the last transition.
    # A shallow closed ferrule replaces the detailed recess on distant LODs.
    if m.lod>=3:
        m.mark("i_monitor")
        m.turned(o,Y,[(13.32,4.68),(14.64,3.68)],"bore",m.l(6,6,6,6,5),cap="slot",rot=.64)
    for i in range(first, len(m.vertices)):
        m.vertices[i] = o + (m.vertices[i]-o)*.90
    first = len(m.vertices)
    c1_volume(m)
    o = V(C1["i_volume"][0])
    if m.lod>=3:
        m.mark("i_volume")
        m.turned(o,-Z,[(17.86,3.17),(18.84,2.41)],"bore",m.l(5,5,5,5,4),cap="slot",rot=pi/2)
    for i in range(first, len(m.vertices)):
        v = m.vertices[i]-o
        # The stock post occupies centre -19, radius 5 down to -65.
        # Keep the cap at least 1 mm below it even at the coarsest level.
        m.vertices[i] = o + V((v.x*1.07, v.y*1.07, v.z*1.225))


def checks(name, group):
    sweep(name, "i_monitor", C1, range(-60,61),
          lambda s:s not in ("i_monitor", "Bearing", "Monitor face"))
    sweep(name, "i_volume", C1, range(-135,136,3),
          lambda s:s not in ("i_volume", "Volume collar", "Volume bridge"))
    records = []
    for ob in group.objects:
        if ob.type != "MESH":
            continue
        assert audit(ob,True)
        assert len(ob.data.materials)==1 and ob.data.materials[0].name=="IC_C2298"
        assert {"slot","white","ridge","face","dial"} <= set(ob["Finish names"].split(" | "))
        tr = len(ob.data.loop_triangles)
        assert not records or tr < records[-1]["triangles"]
        pts,faces = filter_mesh(ob,lambda s:s=="i_volume")
        # Test cover of the measured 10 mm stock stem, including its end.
        tree = BVHTree.FromPolygons(pts,faces,all_triangles=True)
        margin = 100
        for h in (3,5,9,14,18,20,21):
            for i in range(96):
                a = pi*i/48
                ray = X*cos(a)+Y*sin(a)
                hit,normal,_,d = tree.ray_cast(V((0,-19,-44-h)),ray)
                assert hit and normal.dot(ray) > 0 and d > 5, (ob.name,h,i,d)
                margin = min(margin,d-5)
        solids = {}
        for tag in ("Monitor face","i_monitor","i_volume","Volume bridge"):
            p,f = filter_mesh(ob,lambda t:t==tag)
            selected = [p[j] for j in {i for face in f for i in face}]
            solids[tag] = [[round(float(func(v[k] for v in selected)),4) for k in (0,2,1)]
                           for func in (min,max)]
        assert solids["i_volume"][0][1] < -66
        assert solids["Monitor face"][0] == [-52.55,-44.4,-.36]
        assert solids["Monitor face"][1] == [52.55,44.4,2.75]
        records.append(dict(mesh=ob.name,triangles=tr,vertices=len(ob.data.vertices),
                            finish_ids=ob["Finish names"], game_bounds_mm=solids,
                            min_stem_cover_mm=round(margin,3)))
    assert len(records)==5
    return records


def rebuild(output, source):
    assert bpy.app.background and not bpy.data.filepath and not bpy.data.is_dirty
    assert not bpy.data.scenes.get("C2298 panel")
    global ROOT, DATA, C1
    ROOT = Path(output).resolve()
    src = Path(source).resolve()
    if ROOT==src or ROOT.is_relative_to(src) or (ROOT.exists() and any(ROOT.iterdir())):
        raise ValueError("Choose an empty output directory outside the source")
    for module in "coatings mesh fittings c2298 tests export".split():
        path = src/(module+".py")
        exec(compile(path.read_text(encoding="utf8"), str(path), "exec"), globals())
    DATA = src/"Reforger"/"Data"
    name = "Intercom_C2298_Face"
    C1 = {"i_monitor":((24,1.2,-17),Y), "i_volume":((0,-19,-44),-Z)}
    MOVING[name] = tuple(C1)
    select_sheet(VIC1)
    scene = bpy.data.scenes.new("C2298 panel")
    bpy.context.window.scene = scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.length_unit = "MILLIMETERS"
    scene["Datum"] = "Centre of front guard, +Y faces operator in Blender, +Z in game"
    c = bpy.data.collections.new(name)
    scene.collection.children.link(c)
    mat = surface()
    for lod in range(5):
        m = Parts(lod)
        rim(m)
        controls(m)
        obj = m.materialize(c, name+"_LOD"+str(lod), mat)
        obj.hide_render = lod != 0
    records = checks(name, c)
    export_model(name,C1)
    for suffix in ("BCR","NMO"):
        im = bpy.data.images["IC_C2298_"+suffix+".tif"]
        im.pack()
        im.filepath = "//Reforger/Data/"+im.name
        assert im.packed_file
    bpy.context.view_layer.objects.active = c.objects[name+"_LOD0"]
    c.objects[name+"_LOD0"].select_set(True)
    bpy.data.libraries.write(str(ROOT/(name+".blend")), {scene}, compress=True, fake_user=True)
    (ROOT/"audit.json").write_text(json.dumps(records,indent=2),encoding="utf8")
    print("OK", [r["triangles"] for r in records], flush=True)


if __name__=="__main__":
    args=sys.argv[sys.argv.index("--")+1:]
    rebuild(args[0], args[1] if len(args)>1 else Path(__file__).resolve().parent)
