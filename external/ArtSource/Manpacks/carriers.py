"""LC-2 frame and cargo shelf. See TM 11-5820-667-12 figs. 6-17 and 6-18.

Loaded by manpacks.py. Coordinates below are (across, height, rearward)
in mm from the top of the installed RT-841, before the Blender axis swap.
"""

def frame(s, worn):
    l=s.level
    if l==4:
        s.box((0,-219,-65),(277,449,18),CASE)
        s.box((0,-268,0),(278,13,122),PARK)
        return
    # The battery rests directly on the flanged shelf, keeping the controls
    # and both handles clear. The waist belt hangs below the radio.
    s.box((0,-265,-5),(276,6,132),PARK,2,.8)
    s.box((0,-272,60),(276,16,4),CASE,1.5,.4)
    s.box((0,-275,-66),(287,46,6),CASE,2,.7)
    s.box((0,-443,-66),(284,45,5),CASE,2,.8)
    s.box((0,-409,-88),(294,65,22),OLIVE,9,4)
    s.box((0,-410,-75),(300,36,4.6),OLIVE,3,.35,face=(WEBBING,(0,-410,300,36)))
    # One continuous top bow and a central spine.
    if l<=2:
        arc=[(-136,-454,-65),(-136,-272,-65),(-136,-120,-65),
             (-141,-57,-72),(-138,-28,-76),(-130,-15,-80),(-112,-10,-81),
             (112,-10,-81),(130,-15,-80),(138,-28,-76),(141,-57,-72),
             (136,-120,-65),(136,-272,-65),(136,-454,-65)]
        s.pipe(arc,8.35,PARK,18)
        s.box((0,-222,-67),(33,422,9),CASE,4,.85)
    else:
        s.box((0,-12,-74),(285,14,16),PARK)
    for side in (-1,1):
        if l>=3:
            s.box((side*136,-235,-65),(15,440,15),PARK)
            continue
        s.box((side*72,-354,-63),(25,226,5.5),PARK,3,.6,angle=-38*side)
        s.box((side*134,-270,-6),(6,19,129),CASE,1,.5)
        s.box((side*134,-280,-65),(29,55,10),EDGE,3,.8)
        s.box((side*85,-457,-62),(42,7,3),DARK,1,.4)
        # Pad and sewn loops over the top bar.
        if not worn:
            shoulder_pad(s,side)
        s.box((side*55,-23,-80),(27,47,19),OLIVE,4,1.1)
        s.box((side*55,-32,-68),(30,15,6),GUN,2,.7)
        s.box((side*55,-33,-64.5),(24,7,3),OLIVE,1,.3)
        s.box((side*142,-390,-85),(28,47,9),OLIVE,4,1)
        if l<=1:
            for target in [-446,-285,-269]:
                s.disk(side*135,target,-58,3.5,3.8,STEEL,12)
            s.box((side*88,-268,63),(31,4.1,1),DARK,1,.2)
            s.box((side*91,-249,-60),(72,9,7),RUBBER,2,.5)
            s.box((side*91,-37,-59),(72,11,9),RUBBER,2,.5)
    for h in (-72,-162):
        cargo_tie(s,h)
    if l==0:
        for side in (-1,1):
            for dx in (18,60,101):
                # Stamped recesses in the return of the support shelf.
                s.disk(side*dx,-272,62.1,4.5,.65,PARK,20)
                s.disk(side*dx,-272,62.77,3.15,.38,DARK,18)
            s.box((side*61,-445,-62.6),(72,3.2,1.8),EDGE,1,.3)
            s.box((side*110,-412,-73),(5.2,41,3.6),CASE,1,.1)
            for yy in (-436,-386):
                s.box((side*75,yy,-76),(134,2.7,2.8),EDGE,1,.25)

def shoulder_pad(s,side):
    # Fold the loose straps against the frame for the ground model.
    front=Matrix.Rotation(math.pi,3,'Y')
    def strip(x,y,h,d,w,z,col=OLIVE,r=2,angle=0):
        s.box((side*x,y,z),(w,h,d),col,r,min(d*.2,1.2),angle=angle*side,orient=front)
    strip(58,-127,220,16,49,-97,PAINT,9,-3.6)
    strip(55,-46,58,6,26,-100)
    strip(66,-210,95,5.2,24,-107)
    strip(89,-313.5,166,5.2,23,-104,OLIVE,2,-18.2)
    strip(111,-390,54,8,28,-98,OLIVE,3,-13)
    if s.level==2:
        return
    for offset in (-20,20):
        strip(58+offset,-120,181,3,2,-105,PARK,.75,-3.6)
    strip(60,-125,175,2.5,20,-106,OLIVE,1,-3.6)
    for y,x in [(-47,54),(-156,61),(-247,67),(-366,106)]:
        # Blackened friction buckle with a webbing keeper.
        strip(x,y,22,5.4,31,-109,SWITCH,2)
        strip(x,y,15,4,24,-112,DARK,1)
        strip(x,y,5,4.5,27,-114,GUN,1)
        strip(x,y-6,6,3.1,20,-114,EDGE,1)
        if s.level==0:
            for v in (-1,1):
                strip(x+v*12.7,y,17,2.6,2.9,-112,GUN,.8)
    strip(76,-271,53,4.3,20,-115,PAINT,2,-14)
    strip(121,-421,19,6,34,-101,CASE,2)
    strip(67,-402,19,5,146,-101,PAINT,1.6)
    strip(70,-404,24,3,6,-104,PARK,1)
    strip(11,-402,26,10,18,-106,SWITCH,2)
    if s.level==0:
        for y in (-91,-102,-185,-194):
            strip(60,y,1.75,1.2,23,-108,EDGE,.55,-4)


def cargo_tie(s,h):
    l=s.level
    s.box((0,h,51.9),(253,26,3.8),OLIVE,2,.5,face=(WEBBING,(0,h,253,26)))
    for side in (-1,1):
        s.box((side*128,h,2),(4,26,99),OLIVE,1,.4)
        if l<=2:
            s.box((side*131,h,-51),(5,26,30),OLIVE,1,.4,
                  orient=Matrix.Rotation(-side*.23,3,'Y'))
            s.box((side*125.5,h,50.5),(7,26,5.5),OLIVE,1.5,.4,
                  orient=Matrix.Rotation(-side*.68,3,'Y'))
            s.box((side*103,h,-68),(72,27,4),OLIVE,1,.2)
    s.box((0,h,55),(42,29,6),CASE,3,.6)
    if l>=3:
        return
    s.box((0,h,58),(34.5,22,3.9),DARK,2,.5)
    s.box((-9,h,60),(15,27,4.2),GUN,2.1,.65)
    s.box((6.5,h,61),(16,23,4),PARK,2,1)
    s.box((26,h,57),(20,25,5.5),OLIVE,2,.8)
    s.box((40,h-11.6,64),(24,46,3.8),OLIVE,2,.6,
          angle=14,orient=Matrix.Rotation(-.25,3,'X'))
    s.box((49,h,55.7),(9,30,6),CASE,2,.7)
    if l==0:
        for sign in (-1,1):
            s.disk(-11,h+sign*9,61.7,1.95,1.6,STEEL,12)
            s.box((6,h+sign*11.5,61.9),(18,2,2.75),GUN,.7,.3)
            s.box((-30,h+sign*9,54),(16,1.1,1.5),OLIVE,.38,.14)
        s.box((6,h,63),(8,17,2.2),CASE,1.1,.4)
        for n in range(-2,3):
            s.box((6+n*1.33,h,64.5),(.53,15.5,.6),GUN)


def shoulder_webbing(shell, skin, limit):
    # Reuse just the existing body-fitted shoulder webbing. Its attachment
    # points sit at the top bow and the centre brace of the LC-2.
    mesh=skin.data
    remap={}
    for v in mesh.vertices:
        if v.index>=limit:
            remap[v.index]=len(shell.vertices)
            shell.vertices.append(skin.matrix_world@v.co)
    layer=mesh.uv_layers.active.data
    for f in mesh.polygons:
        if f.vertices[0]<limit:
            continue
        shell.faces.append(tuple(remap[i] for i in f.vertices))
        for i in f.loop_indices:
            u,v=layer[i].uv
            shell.coords.append(uvrect(WEBBING,u,v))
        shell.smooth.append(f.use_smooth)


def pack_frame(stem,rig,skin,ground,worn,origin):
    out=[]
    for mesh in skin:
        if mesh.type!='MESH':
            continue
        if mesh.name.startswith('UBX_'):
            hull=Shell('UBX_'+stem,4)
            hull.box((0,-229,-16),(286,467,160),PARK)
            obj=construct(rig,hull,material('fabric_1mm_D9FC388632D4ECC8'),True)
        else:
            level=int(mesh.name.split('_LOD')[1][0])
            shell=Shell(stem+'_LOD'+str(level),level)
            frame(shell,worn)
            if worn:
                shell.vertices=[point+origin for point in shell.vertices]
                base=next(o for o in ground if o.name.startswith('Carrier_ASIP_LOD'+str(level)))
                shoulder_webbing(shell,mesh,len(base.data.vertices))
                shell.groups={'Spine5':list(range(len(shell.vertices)))}
            obj=construct(rig,shell,material('RT841'))
            print(obj.name,len(obj.data.polygons),'triangles')
        obj.matrix_parent_inverse=rig.matrix_world.inverted()
        out.append(obj)
    assert len(out)==(5 if worn else 6)
    return out


def open_top(mesh,base):
    """The J5 antenna leaves through the top, directly in the old flap's path."""
    import bmesh
    removable={g.index for g in base.vertex_groups if g.name in ('i_flap','i_clip_l','i_clip_r')}
    indices=[v.index for v in base.data.vertices if any(g.group in removable and g.weight>.1 for g in v.groups)]
    if not indices:
        return
    bm=bmesh.new()
    bm.from_mesh(mesh.data)
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm,geom=[bm.verts[i]for i in indices],context='VERTS')
    assert all(e.is_manifold and e.is_contiguous for e in bm.edges)
    bm.to_mesh(mesh.data)
    bm.free()
    mesh.data.update()
