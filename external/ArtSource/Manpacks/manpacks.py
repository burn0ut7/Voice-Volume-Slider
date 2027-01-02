"""Original RT-1796, RT-841, amplifier and antenna meshes for Blender 5.3.

Run from Blender with a clean scene. Dimensions are in millimetres in the
equipment frame (+X to operator's left, +Y up, +Z toward the operator).
"""
import math
import os
from pathlib import Path
import runpy

import bpy
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parent
OUT = ROOT / 'Reforger'
OUT.mkdir(parents=True, exist_ok=True)
globals().update({k: v for k, v in runpy.run_path(str(ROOT / 'faceplates.py')).items()
                  if not k.startswith('_')})
TAU = math.tau
ROOT_JOINT = 'i_root'
TILE[WITNESS] = TILE[LIGHT]


def xyz(p):
    return Vector((p[0]*.001, p[2]*.001, p[1]*.001))


def uvrect(tile, x, y):
    u, v, w, h = tile
    return ((u + x*w)/SIZE, 1-(v+y*h)/SIZE)


def plateuv(face, point):
    tile, (cx, cy, w, h) = face
    x,y,_=point
    return uvrect(tile, .5-(x-cx)/w, .5-(y-cy)/h)


def rectangle(w, h, r=0, seg=3):
    if r <= .01 or seg==0:
        return [(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
    r=min(r,w*.49,h*.49)
    result=[]
    for i in range(4):
        signx,signy=[(1,1),(-1,1),(-1,-1),(1,-1)][i]
        for j in range(seg+1):
            a=TAU*.25*(i+j/seg)
            result.append(((w*.5-r)*signx+r*math.cos(a),(h*.5-r)*signy+r*math.sin(a)))
    return result


class Shell:
    """Closed lofts. Side strips and end caps use separate UV projections."""
    def __init__(self, name, level):
        self.name,self.level=name,level
        self.vertices=[]
        self.faces=[]
        self.coords=[]
        self.groups={}
        self.smooth=[]
        self.frame={}
        self.lcd=None
        self.ink_begin=None

    def detail(self, full=32):
        return [full, max(8,full//2), max(6,full//4),6,4][self.level]

    def joint(self, name, point, parent=ROOT_JOINT):
        self.frame[name] = (xyz(point), parent)
        return name

    def add(self, v, bone):
        i=len(self.vertices)
        self.vertices.append(xyz(v))
        if bone:
            self.groups.setdefault(bone,[]).append(i)
        return i

    def poly(self, ids, uv, smooth=False):
        self.faces.append(tuple(reversed(ids)))
        self.coords.extend(reversed(uv))
        self.smooth.append(smooth)

    def solid(self, sections, color, bone, face=None, smooth=False, end=None):
        n=len(sections[0])
        swatch=TILE[color]
        old=None
        for i,ring in enumerate(sections):
            ids=[self.add(p,bone) for p in ring]
            if i==0:
                first=ids
            if old is not None:
                lo=(i-1)/(len(sections)-1)
                hi=i/(len(sections)-1)
                for j in range(n):
                    k=(j+1)%n
                    l,r=j/n,(j+1)/n
                    uv=[uvrect(swatch,a,b) for a,b in [(l,lo),(r,lo),(r,hi),(l,hi)]]
                    self.poly([old[j],old[k],ids[k],ids[j]],uv,smooth)
            old=ids
        for backside,ids,ring in [(True,first,sections[0]),(False,ids,sections[-1])]:
            if face and not backside:
                if self.level>0 and face[0] in FAR:
                    face=(FAR[face[0]],face[1])
                uv=[plateuv(face,(-p[0],p[1],p[2]) if face[0]==LABEL else p) for p in ring]
            else:
                # Use a planar end-cap projection independent of facet count.
                tile=TILE[end] if end and not backside else swatch
                uv=[uvrect(tile,.5+.485*math.cos(TAU*j/n),.5+.485*math.sin(TAU*j/n))for j in range(n)]
            if backside:
                ids=ids[::-1]
                uv=uv[::-1]
            self.poly(ids,uv)

    def box(self, centre, size, color, r=0, bevel=0, bone=ROOT_JOINT, face=None, angle=0, orient=None):
        x,y,z=centre
        w,h,d=size
        seg=[3,2,1,0,0][self.level] if r else 0
        if self.level>=2:
            bevel=0
        b=min(bevel,d*.42,w*.33,h*.33)
        profile=[(0,-d/2),(0,d/2)]
        if b>.01:
            profile=[(b,-d/2),(0,b-d/2),(0,d/2-b),(b,d/2)]
        cs,sn=math.cos(math.radians(angle)),math.sin(math.radians(angle))
        rings=[]
        for inset,depth in profile:
            ring=[]
            for u,v in rectangle(w-inset*2,h-inset*2,max(r-inset,.15),seg):
                p=(u*cs-v*sn,v*cs+u*sn,depth)
                if orient:
                    p=orient@Vector(p)
                ring.append((x+p[0],y+p[1],z+p[2]))
            rings.append(ring)
        self.solid(rings,color,bone,face)

    def wheel(self, centre, rings, color, n=32, bone=ROOT_JOINT, face=None, knurl=0, flat=False, end=None):
        x,y,z=centre
        sides=self.detail(n)
        sections=[]
        for depth,r in rings:
            pts=[]
            for j in range(sides):
                a=TAU*j/sides
                rr=r
                if self.level==0 and knurl and j%2:
                    rr-=knurl
                pts.append((x+math.cos(a)*rr,y+math.sin(a)*rr,z+depth))
            sections.append(pts)
        self.solid(sections,color,bone,face,not flat and not knurl,end)

    def disk(self, x,y,z,r,d,color,n=24,bone=ROOT_JOINT,face=None,flat=False):
        self.wheel((x,y,z),[(0,r),(d,r)],color,n,bone,face,flat=flat)

    def pipe(self, vertices, radius, color, n=12, bone=ROOT_JOINT):
        path=[Vector(p)for p in vertices]
        sides=self.detail(n)
        last=None
        rings=[]
        for i,p in enumerate(path):
            vec=(path[min(i+1,len(path)-1)]-path[max(i-1,0)]).normalized()
            if last is None:
                last=vec.orthogonal()
            cross=vec.cross(last).normalized()
            u=cross.cross(vec).normalized()
            last=u
            rings.append([p+radius*(math.cos(j*TAU/sides)*u+math.sin(j*TAU/sides)*cross)for j in range(sides)])
        self.solid(rings,color,bone,smooth=True)

    def screw(self,x,y,z,r=1.94,bone=ROOT_JOINT):
        if self.level>=2:
            return
        self.disk(x,y,z,r,.84,GUN,16,bone)
        if self.level==0:
            a=(x*1.31+y*4.9)%160
            for ang in [a,a+90]:
                self.box((x,y,z+.85),(r*1.32,r*.27,.12),BLK,angle=ang,bone=bone)

    def glass(self, x,y,z,w,h):
        self.lcd=([(x+w/2,y+h/2,z),(x+w/2,y-h/2,z),(x-w/2,y-h/2,z),(x-w/2,y+h/2,z)],
                  [(0,1),(0,0),(1,0),(1,1)])

    def collar(self,x,y,z,start,stop,section,metal):
        """Loft a closed section about the socket axis, leaving the J slots open."""
        sections=[]
        n=max(2,round((stop-start)*self.detail(52)/360))
        for i in range(n+1):
            a=math.radians(start+(stop-start)*i/n)
            sections.append([(x+r*math.cos(a),y+r*math.sin(a),z+d) for r,d in section])
        self.solid(sections,metal,ROOT_JOINT)

    def audio(self,x,y,z,six=False):
        """J-slot U-183 style receptacle. The spring contacts are not open holes.
        A-E share the same circle. A sixth pad, when fitted, is central.
        """
        if self.level>=3:
            return
        # Glenair 151-003 (/9, /10) front and side views, catalog page 22.
        # 0.958" jam nut, 0.592" mating shell. Four wrench recesses in the
        # nut are separate from the three smaller keyed bayonet slots.
        self.disk(x,y,z,12.16,1.69,GUN,48)
        if self.level==2:
            self.disk(x,y,z+1.65,8.0,11.8,BEZEL,32)
            self.disk(x,y,z+13.45,6.28,.1,DARK,32)
            return
        self.wheel((x,y,z+1.66),[(0,10.45),(1.2,10.45),(1.4,9.57),
                   (2.44,9.57),(2.55,8.04),(6.16,8.04),(7.23,7.52)],GUN,44)
        for i in range(4):
            a=-13+90*i
            self.collar(x,y,z,a+8,a+82,[(10.35,1.65),(10.35,3.24),
                        (11.88,3.24),(12.16,2.95),(12.16,1.65)],BEZEL)
        self.disk(x,y,z+8.85,7.52,.94,BEZEL,48)
        self.disk(x,y,z+9.76,6.67,.22,BLK,48)
        self.disk(x,y,z+9.97,5.74,.63,BLUE,48)
        for i in range(3):
            a=51+120*i
            # Turn into the latch after the straight entrance, leaving a
            # solid wall behind the lip. No mating-thread ridges on the nose.
            self.collar(x,y,z,a+5.4,a+114.6,[(6.63,11.1),(6.63,13.2),
                        (6.78,13.45),(7.23,13.45),(7.52,13.12),(7.52,11.1)],BEZEL)
            self.collar(x,y,z,a+5.4,a+104,[(6.63,9.76),(6.63,11.1),
                        (7.52,11.1),(7.52,9.76)],BEZEL)
        if self.level==0:
            for j in range(2):
                self.wheel((x,y,z+3.22+j*.49),[(0,9.5),(.21,9.74),(.39,9.5)],BEZEL,40)
            self.pipe([(x,y+7.82,z+6.4),(x,y+8.07,z+6.4)],.66,RED,10)
        for i in range(6 if six else 5):
            a=math.radians(90+72*i)
            r=3.58 if i<5 else 0
            u,v=x+r*math.cos(a),y+r*math.sin(a)
            if self.level==0:
                self.disk(u,v,z+10.57,1.32,.19,BLK,16)
                self.disk(u,v,z+10.74,1.16,1.12,GUN,16)
                self.wheel((u,v,z+11.84),[(0,.95),(.86,.95),(1.05,.77)],
                           BRASS,16)
            else:
                self.disk(u,v,z+10.59,1.03,2.27,BRASS,12)

    def connector(self,x,y,z,r,pins=0,rf=False):
        if self.level>=3:
            return
        self.disk(x,y,z,r*1.14,2.25,DARK,24)
        self.disk(x,y,z+1.8,r*1.07,2.6,STEEL if rf else GUN,6,flat=True)
        if self.level==2:
            self.disk(x,y,z+4.4,r*.92,9,STEEL if rf else GUN,24)
            return
        self.wheel((x,y,z+4),[(0,r),(1,r),(1.65,r*.88),(10,r*.88),(11,r*.8)],STEEL if rf else GUN,36,end=GUN)
        if self.level==0:
            for i in range(5):
                self.disk(x,y,z+6+i*1.5,r*.909,.59,STEEL if rf else BEZEL,32)
        self.disk(x,y,z+15,r*.707,.12,BLK,32)
        if rf:
            self.disk(x,y,z+15.07,r*.53,.2,LIGHT,28)
            self.disk(x,y,z+15.25,r*.195,.48,BRASS)
            self.disk(x,y,z+15.72,r*.094,.03,BLK,16)
            for i in (-1,1):
                self.box((x+i*r*.94,y,z+9.5),(r*.23,3.5,4),STEEL,.7,.4)
        elif pins:
            self.disk(x,y,z+15.08,r*.635,.17,RUBBER,32)
            if self.level==0:
                for p in range(pins):
                    if pins>9:
                        count,ring,idx=(12,.5,p) if p<12 else (6,.275,p-12)
                        if p==18:
                            ring=0
                    else:
                        count,ring,idx=pins,.438,p
                    a=TAU*idx/count+math.pi*.5
                    u,v=x+math.cos(a)*r*ring,y+math.sin(a)*r*ring
                    self.disk(u,v,z+15.22,r*(.10 if pins<10 else .066),.72,BRASS,10)
                    self.disk(u,v,z+15.94,r*(.051 if pins<10 else .032),.06,DARK,8)
        else:
            self.disk(x,y,z+15.02,r*.68,.2,DARK,24)
            self.disk(x,y,z+15.19,r*.24,.34,BRASS,18)


def body(s, fal):
    w,h,d = (235,80,321) if fal else (252,100,262)
    w2=w*.5
    platewidth=236 if fal else 268
    plateheight=81 if fal else 101
    l=s.level
    if l==4:
        s.box((0,0,-d/2),(w,h,d),CASE)
        return
    cut=224 if fal else 190
    color=PAINT if fal else PARK
    s.box((0,0,(-cut-6)/2),(w-3,h-3,cut-6),CASE,6,1.6)
    s.box((0,0,(-d-cut)/2),(w-2,h-2,d-cut),color,6,2.5)
    s.box((0,0,-cut),(w+.4,h+.3,5),DARK,5,.7)
    s.box((0,0,-4),(platewidth,plateheight,9),color,6,.75,face=(FASCIA,(0,0,platewidth,plateheight)))
    if l==3:
        return
    s.box((0,0,-10),(w+.5,h+.1,4),DARK,5,.6)
    s.box((0,0,-cut+5),(w+1.2,h+.4,6),EDGE,6,.8)
    s.box((0,0,-d+3),(w-.6,h-1,6),CASE,6,1)
    for side in [-1,1]:
        a=side*(117.3 if fal else 131.5)
        delta=side*(13.1 if fal else 5.8)
        y=32.7 if fal else 44
        s.pipe([(a-side*8,y,-6),(a,y,2),(a+delta*.7,y,12),(a+delta,y-4,19),
                (a+delta,y-10,21),(a+delta,-y+10,21),(a+delta,-y+4,19),
                (a+delta*.7,-y,12),(a,-y,2),(a-side*8,-y,-6)],3.25 if fal else 3.75,DARK if fal else CASE,16)
        if l<2:
            for y1 in [-y,y]:
                s.disk(a-side*4.5,y1,.3,4.6,1.1,GUN,20)
            # Raised side rails and the two over-centre battery catches.
            for sign in (-1,1):
                s.box((side*(w2-1),sign*(h/2-6),-cut/2-4),(5,7,cut-17),PARK,1.8,.65)
            s.box((side*(w2+1),0,-cut+1),(4.8,25,55),GUN,2,1)
            s.box((side*(w2+4),0,-cut+8),(3.1,18,32),PARK,1,.75)
            for j in (-1,1):
                s.pipe([(side*(w2+2),j*7,-cut+12),(side*(w2+6),j*9,-cut-3),(side*(w2+4),j*9,-cut-18)],1.5,GUN,10)
    if l>=2:
        return
    for sign in (-1,1):
        for k in range(5 if fal else 4):
            # Pressed reinforcing beads. Long shallow forms catch grazing light.
            depth=-37-k*(36 if fal else 34)
            s.box((0,sign*(h/2-1.6),depth),(w-49,4.8,11),color,2.25,1.35)
        s.box((0,sign*(h/2-1.2),-d+29),(w-31,4.6,15),CASE,2,1.3)
        for x in [-w2+8,w2-8]:
            s.box((x,sign*(h/2-1.9),-d/2),(8,4.65,d-17),color,1.8,1.2)
    s.box((0,0,-d-.76),(92,25,1.7),GUN,1.8,.3,
          face=(LABEL,(0,0,92,25)),orient=Matrix.Rotation(math.pi,3,'Y'))
    # Rear panel connectors to battery box and vents on the casting.
    for sign in [-1,1]:
        s.disk(103*sign,0,-d-2.9,5.3,3.1,GUN,24)
        s.disk(103*sign,0,-d-3.1,2,1,DARK,12)
        if l==0:
            for j in range(3):
                s.box((sign*(w2-1.4),0,-28-j*8),(3.6,36,4),PARK,1.3,.8)


def falcon(s):
    body(s,True)
    l=s.level
    if l==4:
        return
    plate=(KDU,(39,0,78,79))
    s.box((39,0,2.05),(80,80,4.1),DARK,4,.7)
    s.box((39,0,9),(78,79,11.8),CASE,3.4,.84,face=plate)
    s.box((39,20,15.1),(60.3,19.6,1.25),RUBBER,2.2,.35)
    s.glass(39,20,15.79,57.6,16.5)
    s.joint('i_display',(39,20,15.79))
    s.joint('i_antenna',(-17,18,15.5))
    s.joint('i_uhf',(-96,18,15.5))
    s.joint('i_audio',(99.6,17.3,13.94))
    if l==3:
        return
    s.audio(99.6,17.3,.49,six=True)
    s.connector(99.6,-18.5,.45,11.8,19)
    s.connector(112.5,0,.5,4.15,0)
    s.connector(-55,-20,.48,11.75,19)
    s.connector(-17,18,.45,11,rf=True)
    s.connector(-96,18,.45,11,rf=True)
    s.disk(-17,-15.3,.42,8.5,1.88,GUN,28)
    selector=s.joint('i_selector',(-17,-15.3,2))
    s.wheel((-17,-15.3,2),[(0,7.8),(12,7.85),(16.5,6.4)],SWITCH,24,selector,knurl=.6)
    s.box((-17,-10.8,18.61),(1.3,5.5,.39),WITNESS,.4,.14,selector)
    s.screw(-17,-15.3,18.6,1.65,selector)
    if l==2:
        return
    for x in [74.8,3.2]:
        for y in [-36.45,36.45]:
            s.disk(x,y,14.8,2.42,.58,DARK,16)
            s.screw(x,y,15.35,1.6)
    s.box((39,39.5,7.9),(28,2,8),GUN,.9,.55)
    for x in [28,50]:
        s.box((x,40.2,8),(3,2.1,8.3),DARK,.85,.45)
    for row,ids in enumerate(KEYS):
        for col,k in enumerate(ids):
            x,y=KDU_X[col],KDU_Y[row]
            if col in (0,5) and row>0:
                if row==2:
                    continue
                # One spring rocker shaft. Both halves address the same joint.
                y=-20.25
                b=s.joint('i_vol' if col==0 else 'i_pre',(x,y,15.1))
                s.box((x,y,16.25),(9.7,22,3.55),BEZEL,4.2,.46,b,plate)
            else:
                b=s.joint('i_key_'+str(k),(x,y,14.4))
                s.wheel((x,y,14.4),[(0,4.86),(2.54,4.78),(3.13,4.42)],
                        BEZEL,28,b,plate)


def rt841(s):
    body(s,False)
    l=s.level
    if l==4:
        return
    s.disk(-19,-5,0,17.5,2,GUN,28)
    s.disk(-19,-5,2,15.1,2.15,CASE,28)
    s.box((-19,-5,4.75),(22.8,10.4,1.6),BLK,1.7,.45)
    s.glass(-19,-5,5.63,20.5,8.1)
    s.joint('i_display',(-19,-5,5.63))
    s.joint('i_antenna',(101,-26,13.6))
    s.joint('i_audio',(-104,31.1,15.03))
    if l==3:
        return
    # U-317/U bridging cap on the battery set. The mating CX-4655
    # backshell fully covers the crown on the vehicle set.
    s.disk(102,27,.37,13.65,1.7,DARK,32)
    s.disk(102,27,2,13.26,3.3,GUN,6,flat=True)
    s.wheel((102,27,5.16),[(0,10.3),(3.5,10.3),(4.2,11.78),(11.5,11.78),
            (12.8,10.9),(13.1,9.5),(14.2,8.7)],PARK,48,knurl=.48)
    s.disk(102,27,19.3,7.38,.79,CASE,28)
    if not l:
        s.disk(102,27,20.04,2.5,.55,GUN,16)
        s.box((102,27,20.64),(3.3,.68,.12),BLK,angle=29)
        s.pipe([(104,40,3.7),(104,42,8),(104,42.6,13),(104,41.5,16),(104,38,17)],.72,GUN,8)
    # The coax connector above the whip socket is a BNC jack.
    s.disk(73,31,.47,7.63,1.82,GUN,12)
    s.disk(73,31,2.26,6.42,3,BEZEL,6,flat=True)
    s.wheel((73,31,5.2),[(0,5.36),(1.3,5.36),(2.3,4.9),(9.1,4.9),(9.42,4.6)],STEEL,32,end=BLK)
    s.disk(73,31,14.63,3.68,.15,LIGHT,32)
    s.disk(73,31,14.77,1.39,.2,BRASS,24)
    s.disk(73,31,14.96,.84,.02,DARK,14)
    if l<2:
        s.pipe([(66.98,31,10.4),(79.02,31,10.4)],1.01,STEEL,12)
    # The two AUDIO jacks share a figure-eight mounting plate.
    s.box((-88,31.1,1.03),(34,19,1.15),CASE,2,.34)
    for x in (-72,-104):
        s.wheel((x,31.1,.49),[(0,14.43),(.78,14.43),(1.12,14.09)],CASE,52)
        s.audio(x,31.1,1.58)
    s.box((101,-26,2),(34,34,3.7),GUN,3,.78)
    s.wheel((101,-26,3.6),[(0,12.55),(4.6,11.3),(6.6,9.3),(10,8.8)],PARK,32)
    s.disk(101,-26,13.5,4.4,.25,DARK,20)
    s.disk(101,-26,13.72,2.2,.36,BRASS,20)
    for a in [-1,1]:
        for b in [-1,1]:
            s.screw(101+a*13.25,-26+b*13.26,3.76,2.55)
    for x,n in [(10,'mhz'),(-47.5,'khz')]:
        b=s.joint('i_'+n,(x,-5,1))
        s.disk(x,-5,.4,16.5,2,GUN,32)
        if l==0:
            s.wheel((x,-5,2.2),[(0,15.1),(7.1,15.1)],CASE,96,b,knurl=.62)
            s.disk(x,-5,9.3,13.55,.9,DARK,36,b)
        s.wheel((x,-5,10 if l==0 else 2.3),[(0,16.1),(8.85 if l==0 else 16.55,16.1),
                (10 if l==0 else 17.7,15.1)],EDGE,112,b,(KDU,(x,-5,35.8,35.8)),knurl=.88)
        s.disk(x,-5,20,4.8,2.4,GUN,24,b)
        s.disk(x,-5,22.4,2.3,4.75,STEEL,16,b)
        for side in [-1,1]:
            s.box((x+side*5,-5,24.1),(7.9,2.47,6.5),GUN,.94,.66,b,orient=Matrix.Rotation(-side*.41,3,'Y'))
        s.box((x,16.2,3.3),(18.5,7,6.5),CASE,1.2,.56)
        s.screw(x-6,15,6.33,1.94)
        s.screw(x+6,15,6.33,1.94)
        lever=s.joint('i_'+n+'_stop',(x,16,5.65))
        s.box((x,18.5,9.95),(5.5,10.8,8.9),SWITCH,1.6,.69,lever)
        if not l:
            for i in range(5):
                s.box((x,17+i*1.3,14.46),(5.4,.54,.55),BEZEL,.15,.14,lever)
    band=s.joint('i_band',(44,-21,1.9))
    s.disk(44,-21,.4,10,2.5,GUN)
    s.disk(44,-21,2.9,7,6.9,PARK,24,band)
    s.box((48,-21,11),(40,4.89,6.2),CASE,1.3,.8,band)
    s.box((65,-21,14.1),(5.5,1.32,.55),WITNESS,.3,.15,band)
    s.screw(44,-21,14.1,2.35,band)
    for y,n in [(4,'level'),(-23,'selector')]:
        b=s.joint('i_'+n,(-92,y,1.5))
        s.disk(-92,y,.4,8.2,1.8,GUN)
        s.wheel((-92,y,2.2),[(0,7.85),(9,7.7),(10,6.8)],PARK,40,b,knurl=.55)
        s.box((-92,y+3,13.75),(4.28,15.2,4.5),SWITCH,1.28,.52,b)
        s.box((-92,y+7,16.03),(1.1,4.64,.25),WITNESS,.14,0,b)
        s.screw(-92,y,15.97,1.9,b)


def toggle(s, x, y, name):
    bone=s.joint(name,(x,y,5.5))
    s.disk(x,y,.25,8.5,2.2,DARK,24)
    s.disk(x,y,2.45,6.4,3.5,STEEL,6,flat=True)
    s.wheel((x,y,5.1),[(0,4.6),(2.9,4.6),(4.6,2.7),(13.35,2.8),(14.5,2.1)],
            STEEL,24,bone,end=LIGHT)
    if not s.level:
        s.disk(x,y,9.1,3.16,3.2,GUN,16,bone)


def shock_mount(s, x, y, w, d):
    s.box((x,y,-d/2),(w,7,d),PARK,2,.85)
    if s.level>=3:
        return
    s.box((x,y-17,-d/2),(w+7,5,d+6),CASE,2,.85)
    for side in (-1,1):
        a=x+side*(w/2-22)
        for z in (-27,-d+27):
            s.pipe([(a,y-16,z),(a,y,z)],14.5,RUBBER,24)
            if s.level<2:
                s.pipe([(a,y-16,z),(a,y-14,z)],15.9,STEEL,24)
                s.pipe([(a,y-4,z),(a,y,z)],15.9,GUN,24)
        s.box((x+side*(w/2-4),y+9,-d/2),(8,14,d),GUN,1,.7)


def vrc103(s):
    l=s.level
    if l==4:
        s.box((0,-80,-171),(320,81,342),PARK)
        return
    shock_mount(s,0,-124,324,362)
    s.box((0,-82,-174),(319,74,335),CASE,4.4,1.8)
    s.box((0,-82,-4),(320,75,9),CASE,4,.52,face=(MOUNT,(0,-82,320,75)))
    s.box((0,25,-348),(320,140,29),PARK,4,1.5)
    for side in (-1,1):
        s.box((side*152,-4,-174),(7,95,333),CASE,3,.56)
    if l>=3:
        return
    toggle(s,128,-91,'i_breaker')
    for side in (-1,1):
        s.box((side*119,-44,-164),(14,7,300),GUN,1,.45)
        s.box((side*91,-44,1),(41,11,17),DARK,2,.7)
        s.disk(side*91,-44,9,5.8,9,GUN,20)
        for y in [-54,-109]:
            s.screw(side*148,y,.29,3.5)
        if l<2:
            for z in range(10):
                s.box((side*155,-12,-80-z*18),(2.8,47,6.25),DARK,1,.57)
            for y in [-53,-110]:
                s.screw(side*45,y,.32,2.75)
    s.connector(132,71,-334,13.5,9)
    for x in (-51,-78,-105,-132):
        s.connector(x,71,-334,9,rf=True)
    if l<=1:
        for side,x,rear in ((1,-17,-78),(-1,-96,-132)):
            s.wheel((x,18,12),[(0,9),(8,9),(15,7.1),(20,6)],STEEL,24,knurl=.48)
            s.disk(x,18,32,5.95,6,RUBBER,16)
            s.disk(rear,71,-322,8.1,16,STEEL,20)
            s.pipe([(x,18,37),(x,18,40),(x-4,23,46),(x-10,34,48),
                    (x-14,48,42),(x-18,55,29),(x-19,59,12),
                    (x-21,59,-43),(rear,53,-220),(rear,54,-275),
                    (rear,61,-293),(rear,70,-301),(rear,71,-307)],3.45,BLK,12)
        s.disk(103,-91,.4,4.6,1.6,GUN,20)
        s.disk(103,-91,1.97,3.71,1.3,RED,20)
        for x in [7,30,53,76]:
            s.disk(x,-68,.3,5.4,2.2,SWITCH,20)
        for x in range(9):
            s.box((-114+x*8,-101,.3),(3.82,12.5,.72),RUBBER,.96,.18)


def vrc64(s):
    l=s.level
    if l==4:
        s.box((184,-2,-142),(86,144,284),CASE)
        s.box((0,-63,-142),(282,25,284),PARK)
        return
    shock_mount(s,41,-79,375,303)
    s.box((184,-2,-144),(85,143,277),CASE,3,1.3)
    s.box((184,-2,-3),(86,144,7),PARK,2,.5,face=(MOUNT,(184,-2,86,144)))
    s.box((0,-65,-142),(284,23,282),PARK,4,1.2)
    s.box((0,0,-276),(282,110,21),GUN,3,1)
    if l>=3:
        return
    toggle(s,207,-9,'i_ls_switch')
    toggle(s,207,-48,'i_breaker')
    tuner=s.joint('i_match',(204,33,2))
    s.disk(204,33,.39,8.7,2.2,GUN,28)
    s.wheel((204,33,2.25),[(0,7.4),(6.25,7.4),(8.3,6.45)],SWITCH,40,tuner,knurl=.56)
    s.box((204,39,11.04),(1.65,7.4,1.1),LIGHT,.6,.26,tuner)
    s.screw(204,33,10.52,1.8,tuner)
    s.connector(156.5,33,.48,10.93,9)
    for x in (-50,50):
        s.box((x,-56,0),(23,20,8.6),CASE,1.4,.86)
        s.pipe([(x-6,-51,1),(x-6,-51,9),(x-6,-60,14),(x-6,-74,16),
                (x,-81,16),(x+6,-74,16),(x+6,-60,14),(x+6,-51,9),(x+6,-51,1)],2.4,GUN)
    s.box((166,-18,1),(39,61,2.4),DARK,4,.45)
    if l<2:
        for i in range(14):
            y=-45+i*4.14
            s.box((166,y,2.51),(36,1.95,1.4),CASE,.65,.25)
        for i in range(7):
            s.box((151+i*5,-18,2.69),(1.2,59,1.4),PARK,.43,.18)
        for x in [146,221]:
            for y in [-68,64]:
                s.screw(x,y,.44,2.8)
        for x in [-90,90]:
            s.box((x,-51,-139),(12,6.4,269),PARK,2,.5)
    # CX-4655. Both ends remain on this removable radio's rack.
    for x,y in [(156.5,33),(102,27)]:
        s.wheel((x,y,9),[(0,12.23),(8,12.23),(12.8,10.3),(15.7,8.9),(24,7.8)],GUN,40,knurl=.45)
        s.disk(x,y,33,6.1,7,RUBBER,22)
    # The loop hangs below the matching dial. Its boots exit axially and
    # the bend clears the guard and the amplifier's speaker switch.
    s.pipe([(156.5,33,37),(156.5,33,44),(156.2,30,50),(155.2,24,54),
            (153,16,57),(149,9,59),(143,4,61),(136,1,62),(128,0,62),
            (119,1,61),(112,5,59),(107,11,57),(104,18,54),(102.5,24,50),
            (102,27,44),(102,27,37)],4.05,DARK,16)


def antenna(s, tip, rod=False):
    l=s.level
    if l<3:
        s.wheel((0,0,-3),[(0,8.7),(7,9.5),(17,9.5),(20,8),(24,7.5)],GUN,32,knurl=.58)
        s.wheel((0,0,20),[(0,7.48),(7,8),(25,8),(34,6.65)],RUBBER if rod else CASE,22)
        if l==0:
            for a in range(4):
                s.disk(0,0,30+a*4.5,8.42,1.5,DARK,20)
    else:
        s.disk(0,0,-3,8.4,57,DARK,12)
    link=ROOT_JOINT
    for i in range(10):
        z=53+i*14
        link=s.joint('i_flex_%02d'%(i+1),(0,0,z),link)
        if rod:
            s.wheel((0,0,z),[(-1.6,6.6-0.27*i),(14.6,6.33-0.27*i)],RUBBER,18,link)
        else:
            s.wheel((0,0,z),[(-1.25,6.8),(14.85,6.8)],DARK,18,link)
            if not l:
                for k in range(3):
                    s.disk(0,0,z+4.4*k,7.25,2.1,PARK,20,link)
    if rod:
        s.wheel((0,0,192),[(0,3.88),(tip-192,3.25)],RUBBER,16,link)
        if l<=2:
            s.disk(0,0,tip-10,3.78,10,BLK,16,link)
    else:
        if l<3:
            s.wheel((0,0,192),[(0,7.33),(22,7.6),(30,6.7)],CASE,24,link)
        s.box((0,0,(tip+191)/2),(15.6,2.85,tip-191),PARK,1.37,.52,link)
        if l<2:
            s.box((0,0,tip-7),(16.9,4.15,14.6),RUBBER,1.78,.89,link)
            s.box((0,0,(tip+225)/2),(9.8,3.64,tip-232),CASE,1,.69,link)


def sectional(s):
    # AT-271A with AB-591 spring. Seven nesting ferrules on the long whip.
    s.wheel((0,0,-3),[(0,8.7),(8,11.3),(18,11.3),(23,7.6)],GUN,32,knurl=.54)
    s.disk(0,0,20,7.5,33,PARK,20)
    link=ROOT_JOINT
    for i in range(10):
        z=53+i*14
        link=s.joint('i_flex_%02d'%(i+1),(0,0,z),link)
        s.disk(0,0,z-1,7.48,16,DARK,18,link)
        if not s.level:
            for k in range(3):
                s.disk(0,0,z+4.4*k,8.2,2.3,GUN,18,link)
    for i in range(7):
        z=192+408*i
        radius=6.8-i*.71
        s.wheel((0,0,z),[(0,radius),(408,radius-.71)],PARK,16,link)
        if s.level<3:
            s.disk(0,0,z,radius+1,37,CASE,16,link)
            s.disk(0,0,z+37,radius+.64,6,GUN,16,link)
    s.disk(0,0,3040,4.4,8,RUBBER,16,link)


# Vehicle installation. Origin is at the centre of the upper mounting flange
# on the right rear fender. Coordinates use the vehicle frame, not radio yaw.
def vehicle_whip(s, height, family):
    l=s.level
    legacy=family=='1729'
    wide=family=='390'
    # A folded plate, fore and aft braces, and an outboard spring base.
    s.box((-32,-6,0),(227,12,170),PARK,7,1.6)
    if l<3:
        s.box((-142,-101,0),(11,204,168),PARK,4,1)
        for side in [-1,1]:
            z=side*68
            s.pipe([(-134,-174,z),(40,-10,z)],11,CASE,6)
            if l<2:
                s.box((-47,-20,z),(190,23,6),CASE,1.4,.87)
                for y in (-41,-170):
                    s.pipe([(-138,y,z),(-126,y,z)],9.8,GUN,6)
    # Matching unit on the AS-1729, broadband bases on the other sets.
    radius=71 if legacy else 57
    stem=193 if legacy else (129 if wide else 152)
    if l<3:
        s.pipe([(0,0,0),(0,10,0)],78,PARK,32)
        s.pipe([(0,10,0),(0,stem,0)],radius,CASE,36)
        s.pipe([(0,stem-7,0),(0,stem+8,0)],radius+2,PARK,36)
        if l<=1:
            for y in [23,stem-15]:
                s.pipe([(0,y,0),(0,y+4,0)],radius+1.5,EDGE,32)
            for i in range(4):
                a=TAU*(i+.5)/4
                x=math.cos(a)*83
                z=math.sin(a)*83
                s.pipe([(x,0,z),(x,13,z)],8,SWITCH,6)
            for z in ([0] if not wide else [-15,15]):
                s.pipe([(-radius+5,35,z),(-69,35,z)],10,GUN,8)
                s.pipe([(-66,35,z),(-79,35,z)],7,BEZEL,16)
                s.pipe([(-79,35,z),(-84,35,z)],4.45,RUBBER,12)
            s.box((0,stem*.45,radius), (61,32,2),SWITCH,2,.6)
            for i in range(4):
                s.box((-6,stem*.45+9-i*6,radius+1.32),(41-4*i,1.14,.74),BEZEL)
            if legacy:
                s.box((0,stem*.72,radius+4),(58,42,8),PARK,3,1)
                s.disk(0,stem*.72,radius+7,15,10,DARK,24)
                s.box((0,stem*.72,radius+20),(6,29,7),SWITCH,1,.7,angle=19)
            if wide:
                s.pipe([(0,stem,0),(0,stem+24,0)],39,DARK,24)
    else:
        s.pipe([(0,0,0),(0,stem,0)],radius,CASE,8)
    foot=stem+18
    joint=foot+(143 if legacy else 112)
    s.pipe([(0,stem,0),(0,foot,0)],37,PARK,24)
    s.pipe([(0,foot-1,0),(0,joint,0)],23,SWITCH,24)
    if l<2:
        # Coiled leaf support. One continuous spring is cheaper than a
        # stack of individually capped rings.
        steps=156 if not l else 84
        coil=[]
        for k in range(steps+1):
            a=TAU*11*k/steps
            coil.append((22.6*math.sin(a),foot+5+(joint-foot-10)*k/steps,22.6*math.cos(a)))
        s.pipe(coil,4.55,GUN if legacy else PARK,7)
    s.pipe([(0,joint-3,0),(0,joint+16,0)],27,CASE,16)
    s.pipe([(0,joint+15,0),(0,joint+98,0)],15,BLK,18)
    middle=(height+joint)/2
    s.pipe([(0,joint+96,0),(0,middle,0)],11 if wide else 8.8,CASE,14)
    s.pipe([(0,middle-2,0),(0,height-18,0)],6.25 if wide else 5.45,PARK,14)
    s.pipe([(0,height-24,0),(0,height,0)],9.6,RUBBER,12)
    if l<=2:
        s.pipe([(0,middle-41,0),(0,middle+15,0)],12.5,GUN,16)
        s.pipe([(0,middle-66,0),(0,middle-40,0)],12,DARK,16)
        s.pipe([(0,joint+98,0),(0,joint+165,0)],13,EDGE,16)
        if wide:
            s.pipe([(0,joint+160,0),(0,joint+289,0)],14,CASE,16)


def coax(s, family):
    # CG-1773/U and station leads follow the rack. The fixed whip and
    # pedestal remain with the test vehicle when its radio is withdrawn.
    if s.level>=3:
        if family==77:
            s.pipe([(73,31,8),(73,46,45),(103,79,-53),(221,82,-75),(307,43,-25),(386,-37,112)],3.3,RUBBER,5)
        elif family==119:
            s.pipe([(46,15,12),(46,19,54),(79,48,15),(156,28,-84),(278,-53,-6),(346,-84,118)],3.72,BLK,5)
        else:
            s.pipe([(-51,71,-322),(92,62,-260),(204,9,-184),(268,-72,-44),(331,-82,83)],3.53,DARK,5)
        return
    if family==77:
        s.wheel((73,31,5.3),[(0,8),(7,8),(11,7.61),(12,6.2),(19,5.4)],BEZEL,28,knurl=.52)
        s.disk(73,31,24.1,4.84,10,RUBBER,16)
        s.pipe([(73,31,32),(73.3,31.1,39),(74,34,46),(75,39,49),
                (76,45,49),(77,55,44),(78,65,30),(82,73,6),
                (90,77,-30),(116,79,-59),(144,81,-75),(174,81,-81),
                (210,82,-79),(253,78,-67),(302,58,-32),(345,8,17),
                (372,-25,54),(382,-35,82),(386,-37,96),(386,-37,112)],3.3,RUBBER,12)
        # Control lead from the rear of the AM-2060 to the matching unit.
        s.pipe([(227,-39,-251),(247,-39,-250),(305,-51,-191),(349,-45,-91),
                (376,-16,13),(384,-3,78),(386,-3,121)],4.72,SWITCH,12)
        s.pipe([(386,-3,109),(386,-3,136)],8.8,GUN,14)
    elif family==119:
        s.wheel((46.01,14.62,12),[(0,9.5),(11,9.5),(13,8.9),(19,6.65),(23,6.65)],BEZEL,32,knurl=.5)
        s.disk(46.01,14.62,34.6,5.65,12,RUBBER,16)
        s.pipe([(46.01,14.62,44),(46,15,53),(46,19,58),(48,25,61),
                (54,35,60),(65,41,51),(76,46,30),(89,47,3),
                (121,43,-56),(156,28,-84),(195,7,-77),(233,-18,-46),
                (278,-53,-6),(312,-78,37),(337,-84,70),(346,-84,96),
                (346,-84,118)],3.72,BLK,12)
    else:
        for index,x in enumerate([-51,-105]):
            a=361 if index else 331
            s.disk(x,71,-323,8,16,STEEL,20)
            s.disk(x,71,-307,5.6,16,RUBBER,16)
            s.pipe([(x,71,-295),(x,72,-281),(x+11,72,-271),
                    (x+43,74,-268+10*index),(92,62,-260+10*index),
                    (158,41,-241+12*index),(204,9,-184+9*index),
                    (255,-32,-124+7*index),(a-64,-71,-43),(a-16,-82,19),
                    (a,-82,52),(a,-82,83)],3.53,DARK,12)


def material(name, check=False):
    mat=bpy.data.materials.get(name)
    if mat and not check:
        return mat
    if mat is None:
        mat=bpy.data.materials.new(name)
    if check:
        mat.use_nodes=True
        nodes=mat.node_tree.nodes
        bs=nodes.get('Principled BSDF')
        tex=nodes.get('PackAtlas') or nodes.new('ShaderNodeTexImage')
        tex.name='PackAtlas'
        path=OUT/'Data'/(name+'_check.png')
        tex.image=bpy.data.images.load(str(path),check_existing=True)
        tex.image.reload()
        bs.inputs['Roughness'].default_value=.63
        mat.node_tree.links.new(tex.outputs['Color'],bs.inputs['Base Color'])
    return mat


def restore_selection(scene, old_scene):
    for obj in list(scene.objects):
        bpy.data.objects.remove(obj,do_unlink=True)
    bpy.context.window.scene=old_scene
    bpy.data.scenes.remove(scene)


def rig_for(name, frame):
    data=bpy.data.armatures.new(name)
    arm=bpy.data.objects.new(name+'_Rig',data)
    bpy.context.scene.collection.objects.link(arm)
    bpy.context.view_layer.objects.active=arm
    arm.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for joint,(node,parent) in {ROOT_JOINT:(Vector(),None),**frame}.items():
        b=data.edit_bones.new(joint)
        b.head=node
        b.tail=node+Vector((0,-.010,0))
        if parent:
            b.parent=data.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    return arm


def legends(s, family, adapter):
    """One-sided 75 micron ink islands on LOD0. Planar lettering keeps a
    clean silhouette in the operator's view without a large diffuse map.
    Hold the keys' labels on their actual joints rather than on the case.
    """
    artwork=Image.new('RGBA',(1,1))
    artwork.info['lettering']=[]
    (print_falcon if family=='RT1796' else print_rt841)(artwork)
    curve=bpy.data.curves.new('Equipment type',type='FONT')
    pen=bpy.data.objects.new('Print master',curve)
    bpy.context.scene.collection.objects.link(pen)
    curve.resolution_u=2
    curve.dimensions='2D'
    curve.fill_mode='FRONT'
    ink_begin=len(s.vertices)
    s.ink_begin=ink_begin
    loaded={}
    try:
        for tile,x,y,label,h,w,ink,path in artwork.info['lettering']:
            if (tile==MOUNT)!=adapter:
                continue
            z=.5
            joint=ROOT_JOINT
            if tile==KDU:
                z=14.9
                if -31<y<3:
                    col=min(range(6),key=lambda j:abs(KDU_X[j]-x))
                    row=min(range(3),key=lambda i:abs(KDU_Y[i]-y))
                    if row>0 and col in (0,5):
                        joint='i_vol' if col==0 else 'i_pre'
                        z=18.025
                    else:
                        joint='i_key_'+str(KEYS[row][col])
                        z=17.53
            if path not in loaded:
                loaded[path]=bpy.data.fonts.load(path)
            curve.font=loaded[path]
            curve.body=label
            bpy.context.view_layer.update()
            mesh=pen.to_mesh()
            verts=[p.co.copy() for p in mesh.vertices]
            left=min(p.x for p in verts)
            bot=min(p.y for p in verts)
            width=max(p.x for p in verts)-left
            height=max(p.y for p in verts)-bot
            assert width and height
            coords=[]
            ids=[]
            swatch=TILE[LIGHT if ink==INK else BLK]
            for p in verts:
                u=(p.x-left)/width
                v=(p.y-bot)/height
                ids.append(s.add((x+w*(.5-u),y+h*(v-.5),z+.075),joint))
                coords.append(uvrect(swatch,.18+.64*u,.8-.6*v))
            mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                if tri.area*w*h/(width*height)<0.00000008:
                    continue
                order=list(tri.vertices)
                if tri.normal.z>0:
                    order.reverse()
                s.poly([ids[j] for j in order],[coords[j]for j in order])
            pen.to_mesh_clear()
    finally:
        bpy.data.objects.remove(pen,do_unlink=True)
        bpy.data.curves.remove(curve)
        for font in loaded.values():
            if not font.users:
                bpy.data.fonts.remove(font)


def construct(arm, data, mat, collision=False):
    import bmesh
    mesh=bpy.data.meshes.new(data.name)
    mesh.from_pydata(data.vertices,[],data.faces)
    assert len(mesh.loops)==len(data.coords)
    mesh.materials.append(mat)
    layer=mesh.uv_layers.new(name='UVMap')
    layer.data.foreach_set('uv',[v for p in data.coords for v in p])
    mesh.polygons.foreach_set('use_smooth',data.smooth)
    obj=bpy.data.objects.new(data.name,mesh)
    bpy.context.scene.collection.objects.link(obj)
    obj.parent=arm
    if collision:
        obj['usage']='ItemFireView'
        obj.hide_render=True
    else:
        assert sum(len(row) for row in data.groups.values())==len(mesh.vertices)
        for g,ids in data.groups.items():
            assert arm.data.bones.get(g), g
            obj.vertex_groups.new(name=g).add(ids,1,'REPLACE')
        obj.modifiers.new(arm.name,'ARMATURE').object=arm
    bm=bmesh.new()
    bm.from_mesh(mesh)
    if '_LCD_' not in data.name:
        if data.ink_begin is None:
            assert all(e.is_manifold and e.is_contiguous for e in bm.edges),data.name
        else:
            # Painted glyphs are intentional open surfaces. All other
            # shells must be closed and the printing must face the viewer.
            bm.verts.index_update()
            bm.normal_update()
            assert all(e.is_manifold and e.is_contiguous for e in bm.edges
                       if e.verts[0].index<data.ink_begin),data.name
            assert all(f.normal.y>.999 for f in bm.faces if f.verts[0].index>=data.ink_begin),data.name
    bmesh.ops.triangulate(bm,faces=list(bm.faces),quad_method='SHORT_EDGE',ngon_method='BEAUTY')
    if '_LCD_' not in data.name:
        assert bm.calc_volume(signed=True)>0, data.name
    assert min(f.calc_area() for f in bm.faces)>1e-14, data.name
    bm.to_mesh(mesh)
    bm.free()
    assert not mesh.validate(verbose=True)
    mesh.update()
    obj.hide_render=collision or data.level>0
    obj.select_set(True)
    return obj


# Family, mesh routine and optional (centre, size) for static collision.
PARTS={
    'Whip_AS1729':('RT841',lambda s:vehicle_whip(s,3124,'1729'),None),
    'Whip_RF390':('RT1796',lambda s:vehicle_whip(s,2800,'390'),None),
    'Whip_AS3900A':('RT1796',lambda s:vehicle_whip(s,2794,'3900'),None),
    'Lead_VRC64':('RT841',lambda s:coax(s,77),None),
    'Lead_VRC103':('RT1796',lambda s:coax(s,117),None),
    'Lead_MX12275':('RT1796',lambda s:coax(s,119),None),
    'Radio_RT1796':('RT1796',falcon,((0,0,-158),(235,80,324))),
    'Radio_RT841':('RT841',rt841,((0,0,-129),(257,101,267))),
    'Mount_VRC103':('RT1796',vrc103,None),
    'Mount_VRC64':('RT841',vrc64,None),
    'Antenna_J5':('RT1796',lambda s:antenna(s,1219),((0,0,25),(18,18,55))),
    'Antenna_J8':('RT1796',lambda s:antenna(s,330,True),((0,0,25),(18,18,55))),
    'Antenna_AT271A':('RT841',sectional,((0,0,25),(18,18,55))),
    'Antenna_AT892':('RT841',lambda s:antenna(s,914),((0,0,25),(18,18,55))),
}


def build(part, check=False):
    family,generate,bounds=PARTS[part]
    mat=material(family,check)
    if not check:
        mat.use_nodes=False
    models=[]
    counts=[]
    for level in range(5):
        shell=Shell(part+'_LOD'+str(level),level)
        generate(shell)
        if not level and part.startswith(('Radio_','Mount_')):
            legends(shell,family,part.startswith('Mount_'))
        if not level:
            arm=rig_for(part,shell.frame)
            models.append(arm)
        mesh=construct(arm,shell,mat)
        models.append(mesh)
        counts.append(len(mesh.data.polygons))
        if shell.lcd:
            glass=Shell(part+'_LCD_LOD'+str(level),level)
            points,coords=shell.lcd
            glass.poly([glass.add(p,ROOT_JOINT)for p in reversed(points)],list(reversed(coords)))
            display=construct(arm,glass,material('LCD1523'))
            assert display.data.polygons[0].normal.y>.999
            models.append(display)
    if bounds:
        hit=Shell('UBX_'+part,4)
        hit.box(*bounds,CASE,bone=None)
        models.append(construct(arm,hit,material('gadget_metal_D7AE19B4708E0F3D'),True))
    print(part,'LOD triangles',counts,'bones',len(arm.data.bones))
    return models


def export_models(part, objects):
    bpy.ops.object.select_all(action='DESELECT')
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active=objects[0]
    bpy.context.view_layer.update()
    result=bpy.ops.export_scene.fbx(
        filepath=str(OUT/(part+'.fbx')),use_selection=True,apply_unit_scale=True,
        axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_mesh_modifiers=False,
        use_tspace=True,add_leaf_bones=False,armature_nodetype='NULL',bake_anim=False,
        use_custom_props=True,object_types={'ARMATURE','MESH'},path_mode='STRIP')
    assert 'FINISHED' in result


def export(parts=None):
    for part in parts or PARTS:
        old=bpy.context.window.scene
        scene=bpy.data.scenes.new('Equipment export')
        bpy.context.window.scene=scene
        try:
            export_models(part,build(part))
        finally:
            restore_selection(scene,old)


def carrier(family, worn, source):
    """Refit Slider's existing canvas pocket around the larger receiver.
    Both variants have the same first n vertices. The worn FBX adds webbing
    after this block. Keep that webbing and the character skeleton unchanged.
    """
    stem='Carrier_'+family+('_Worn' if worn else '')
    old=bpy.context.window.scene
    scene=bpy.data.scenes.new('Carrier export')
    bpy.context.window.scene=scene
    try:
        key='Carrier_ASIP'
        def read(name):
            bpy.ops.import_scene.fbx(filepath=str(source/(name+'.fbx')),use_custom_props=True)
            return list(bpy.context.selected_objects)
        ground=read(key)
        skin=read(key+'_Worn') if worn else ground
        rig=next(o for o in skin if o.type=='ARMATURE')
        if not worn:
            rig.name=stem+'_Rig'
        parts=[rig]
        origin=Vector((0,.253,1.442)) if worn else Vector()
        # The large cases ride higher than the ASIP pouch. Keep the receiver
        # slot and cloth aligned in the 5.68 degree spine5 frame.
        anchor=origin+Vector((0,.019,.107)) if worn else origin
        fx=runpy.run_path(str(ROOT/'carriers.py'),init_globals=globals())
        if family=='RT841':
            parts.extend(fx['pack_frame'](stem,rig,skin,ground,worn,anchor))
            export_models(stem,parts)
            return
        size=Vector((1.811,1.022,1.464))
        for mesh in skin:
            if mesh.type!='MESH':
                continue
            collider=mesh.name.startswith('UBX_')
            if collider:
                mesh.name='UBX_'+stem
                mesh['usage']='ItemFireView'
                mesh.data.materials[0]=material('fabric_1mm_D9FC388632D4ECC8')
            else:
                lod=mesh.name.split('_LOD')[1][0]
                base=next(o for o in ground if o.name.startswith(key+'_LOD'+lod))
                mesh.name=stem+'_LOD'+lod
                mesh.data.materials[0]=material('Pouch')
            xform=mesh.matrix_world.copy()
            inv=xform.inverted()
            for v in mesh.data.vertices:
                if worn and v.index>=len(base.data.vertices):
                    continue
                pos=xform@v.co-origin
                if worn:
                    assert (pos-base.matrix_world@base.data.vertices[v.index].co).length<.0002
                # The rim and open end retain their local heights and pivots.
                pos.x*=size.x
                pos.y*=size.y
                if pos.z<-.017:
                    pos.z=(pos.z+.017)*size.z-.017
                v.co=inv@(pos+anchor)
            if not collider:
                fx['open_top'](mesh,base)
            mesh.data.update()
            parts.append(mesh)
        assert len(parts)==(6 if worn else 7)
        if not worn:
            bpy.context.view_layer.objects.active=rig
            rig.select_set(True)
            bpy.ops.object.mode_set(mode='EDIT')
            for bone in rig.data.edit_bones:
                if bone.name not in ('i_flap','i_clip_l','i_clip_r'):
                    continue
                for pt in (bone.head,bone.tail):
                    pt.x*=size.x
                    pt.y*=size.y
            bpy.ops.object.mode_set(mode='OBJECT')
        export_models(stem,parts)
    finally:
        restore_selection(scene,old)


def carriers(source=ROOT.parent/'RT1523'/'ASIP'):
    for family in ['RT1796','RT841']:
        for worn in (False,True):
            carrier(family,worn,source)


if __name__=='__main__':
    for family in ['RT1796','RT841']:
        maps(family,OUT/'Data')
    export()
    carriers()
