"""Draw the radio legends and pack original physical material maps.

Run inside Blender with numpy and Pillow available. Axis u is from the operator's
left to right. Each key face uses a separate patch for close-up legibility.
"""
import math
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

SIZE = 2048
PAINT = (78, 82, 55, 161)
PARK = (58, 65, 48, 166)
EDGE = (91, 94, 66, 147)
CASE = (67, 74, 51, 153)
DARK = (36, 39, 31, 175)
RUBBER = (39, 42, 38, 192)
LIGHT = (218, 216, 188, 170)
BEZEL = (130, 132, 117, 135)
BRASS = (179, 149, 81, 100)
STEEL = (167, 164, 143, 111)
GUN = (80, 81, 75, 132)
BLUE = (46, 63, 75, 165)
RED = (147, 55, 34, 145)
BLK = (20, 23, 20, 143)
SWITCH = (46, 49, 42, 134)
OLIVE = (90, 93, 65, 161)
PALETTE = [PAINT, PARK, EDGE, CASE, DARK, RUBBER, LIGHT, BEZEL, BRASS,
           STEEL, GUN, BLUE, RED, BLK, SWITCH, OLIVE]
INK = (232, 228, 202, 170)
PANEL = (32, 34, 28, 180)
WITNESS = (242, 238, 209, 150)
# Keep a mip-safe strip of material samples below the printed plates.
TILE = {c: (x % 8 * 126 + 11, x // 8 * 75 + 1899, 108, 56)
        for x, c in enumerate(PALETTE)}
KDU = (1036, 760, 986, 968)
WEBBING = (650, 1692, 328, 156)
FASCIA = (16, 14, 2016, 704)
MOUNT = (18, 748, 984, 540)
LABEL = (1180, 1816, 670, 176)
# The close model has the lettering in the geometry. At a distance the
# small printed regions alone carry the legends, without extra materials.
FAR = {FASCIA:(16,1312,984,344), MOUNT:(16,1674,364,199), KDU:(400,1674,209,205)}
KDU_X = [66.5, 55.5, 44.5, 33.5, 22.5, 11.5]
KDU_Y = [-3, -14.5, -26]
KEYS = [[0, 1, 2, 3, 10, 11], [14, 4, 5, 6, 12, 29], [15, 7, 8, 9, 13, 30]]
CAPTIONS = [('0', ''), ('1 ABC', 'CALL'), ('2 DEF', 'LT'), ('3 GHI', 'MODE'),
            ('4 JKL', 'SQ'), ('5 MNO', 'ZERO'), ('6 PQR', '^'),
            ('7 STU', 'OPT'), ('8 VWX', 'PGM'), ('9 YZ', 'v')]
FONT = 'C:/Windows/Fonts/arialbd.ttf'
NARROW = 'C:/Windows/Fonts/impact.ttf'
ITALIC = 'C:/Windows/Fonts/arialbi.ttf'


class Plate:
    def __init__(self, base, tile, centre, w, h, color):
        self.base, self.tile, self.centre = base, tile, centre
        self.w, self.h, self.fill = w, h, color
        self.scale = (tile[2] / w, tile[3] / h)
        self.draw = ImageDraw.Draw(base)
        x, y, tw, th = tile
        self.draw.rectangle((x-6, y-6, x+tw+6, y+th+6), fill=color)

    def xy(self, x, y):
        return (self.tile[0] + (0.5 - (x-self.centre[0])/self.w) * self.tile[2],
                self.tile[1] + (0.5 - (y-self.centre[1])/self.h) * self.tile[3])

    def text(self, x, y, label, height, width=0, ink=INK, font=FONT):
        if self.tile in FAR and 'lettering' in self.base.info:
            assert width>0
            self.base.info['lettering'].append((self.tile,x,y,label,height,width,ink,font))
            return
        face = ImageFont.truetype(font, 98)
        left, top, right, bottom = face.getbbox(label)
        mask = Image.new('L', (right-left, bottom-top))
        ImageDraw.Draw(mask).text((-left, -top), label, fill=255, font=face)
        # The silkscreen is part of the paint. Keep edge antialiasing in
        # roughness too. Don't use diffuse alpha as texture opacity.
        th = round(height * self.scale[1])
        tw = round(width * self.scale[0]) if width else round(th * mask.width/mask.height)
        stamp = mask.resize((tw, th), Image.Resampling.LANCZOS)
        u, v = self.xy(x, y)
        self.base.paste(ink, (round(u-tw/2), round(v-th/2), round(u-tw/2)+tw, round(v-th/2)+th), stamp)

    def box(self, x, y, w, h, radius, color, outline=None, stroke=.35):
        self.draw.rounded_rectangle((self.xy(x+w/2, y+h/2), self.xy(x-w/2, y-h/2)),
                                    radius * self.scale[0], color, outline,
                                    max(1, round(stroke * self.scale[0])))

    def dot(self, x, y, r, color, border=None, stroke=.3):
        self.draw.ellipse((self.xy(x+r,y+r), self.xy(x-r,y-r)), fill=color,
                          outline=border, width=max(1, round(stroke * self.scale[0])))

    def line(self, points, size=.35, ink=INK):
        self.draw.line([self.xy(*v) for v in points], ink, max(1,round(size*self.scale[0])), joint='curve')

    def arrow(self, x, y, direction, size=1.7):
        a = math.radians(direction)
        points = [(0,1.05), (1,-.52), (-1,-.52)]
        self.draw.polygon([self.xy(x + size*(u*math.cos(a)-v*math.sin(a)),
                                   y + size*(u*math.sin(a)+v*math.cos(a))) for u,v in points], INK)


def print_falcon(base):
    p = Plate(base, FASCIA, (0,0), 236, 81, PAINT)
    for x,y,w,h in [(99,0,35,76),(-17,0,34,76),(-55,20,39,36),(-55,-19,39,37),(-96,0,39,76)]:
        p.box(x, y, w, h, 3, PAINT, DARK, .55)
    for x,y,label,w in [(95.8,34,'AUDIO/DATA/FILL',20.6), (112,6.2,'GPS',6.6), (98,-3.65,'DATA',11),
                        (-17,34,'VHF LOW',21), (-94,34,'VHF HI / UHF',24),
                        (-55,32,'RT-1796 (P) (C) / PRC',34), (-55,17,'RECEIVER/',21),
                        (-55,12,'TRANSMITTER',27), (-55,-5.6,'ACCESSORY',23)]:
        p.text(x, y, label, 2.7 if w>15 else 2.3, w)
    for x,y,n in [(87,29,1),(105.5,.6,2),(87,-32,3),(-30,28.5,5),(-70,-32,6),(-108,28,8)]:
        p.text(x, y, 'J'+str(n), 2.1, 3.7)
    for i,(a,title) in enumerate(zip([-48,0,48,82,113,144,180,225],
                                      ['OFF','PT','CT','TD','RV','LD','Z-ALL','CLR'])):
        t = math.radians(a)
        x, y = -17-13.3*math.sin(t), -15.3+14*math.cos(t)
        if i in (1,6,7):
            p.box(x,y,2.02*len(title)+1.6,4.1,.3,INK)
        p.text(x,y,title,2.25,1.85*len(title),PANEL if i in (1,6,7) else INK)
        p.dot(-17-9.45*math.sin(t),-15.3+9.45*math.cos(t),.72,INK)
    p = Plate(base, KDU, (39,0), 78, 79, CASE)
    p.box(39,20,61,20,2.4,DARK,BEZEL,.26)
    p.text(39,6.95,'HARRUS',3.65,25,INK,ITALIC)
    p.text(39,-34.85,'FALKON  II',2.4,20,INK,ITALIC)
    for row, ids in enumerate(KEYS):
        for col,key in enumerate(ids):
            x,y=KDU_X[col],KDU_Y[row]
            if col in (0,5) and row>0:
                if row==2:
                    continue
                p.box(x,-20.25,9.4,21.9,4.6,RUBBER,BEZEL,.52)
                p.text(x,-20.25,'PRE' if col==5 else 'VOL',2.1,6.5)
                p.line([(x+1.42,-13.8),(x-1.42,-13.8)],.45)
                p.line([(x,-12.38),(x,-15.22)],.45)
                p.line([(x+1.42,-26.55),(x-1.42,-26.55)],.45)
                continue
            p.dot(x,y,4.65,RUBBER,BEZEL,.54)
            if key==0:
                p.text(x+1.7,y+1.0,'0',2.65,2)
                arc=[(x-.64+1.9*math.cos(a*.08),y-.25+1.9*math.sin(a*.08)) for a in range(-34,23)]
                p.line(arc,.44)
                p.arrow(x-1,y+1.67,90,1.05)
            elif key<10:
                tag,cmd=CAPTIONS[key]
                p.text(x+2.02,y+1.28,tag[0],2.12,1.65)
                p.text(x-1.3,y+1.14,tag[2:],1.18,3.4)
                if key in (6,9):
                    p.arrow(x,y-1.45,0 if key==6 else 180,1.55)
                else:
                    p.text(x,y-1.64,cmd,1.53,min(6,len(cmd)*1.56))
            elif key in (10,11):
                p.arrow(x,y,-90 if key==10 else 90,2.25)
            else:
                p.text(x,y,'CLR' if key==12 else 'ENT',2.18,6.25)
    # The installed adapter carries a separate identification plate.
    p = Plate(base,MOUNT,(0,-82),320,75,CASE)
    p.text(128,-73,'POWER',3.4,20)
    p.text(128,-79,'ON',2.8,7)
    p.text(-77,-68,'AMPLIFIER, RADIO FREQUENCY',3,66)
    p.text(-77,-75,'AM-7588A / VRC-103 (V)2',3.8,64)
    p.text(-77,-85,'INPUT 26 VDC',2.9,26)
    p.text(0,-101,'DANGER    HIGH RF POWER',2.6,49)


def print_rt841(base):
    p = Plate(base,FASCIA,(0,0),268,101,PARK)
    for x,y,caption,w in [(104,10,'POWER',17),(70,44,'ANT',10),(102,-6.7,'ANT',11),
                          (-88,45.85,'AUDIO',14.7),(9.7,30.8,'PRESET',16),(-47.5,30.8,'PRESET',16),
                          (-19.2,27,'REC-TRANS',24),(-19.2,22.8,'FREQUENCY',24),
                          (44,8,'53-75',13),(74.6,-28.6,'30-52',13.2),(44,-42.25,'BAND',12),
                          (-92,-11.5,'VOLUME',19),(-74.7,-18.2,'LITE',9.75),
                          (-65,-26,'RETRANS',20),(-65,-34.8,'SQUELCH',20),
                          (-79.4,-42.1,'ON',6),(-92,-45,'OFF',10)]:
        p.text(x,y,caption,2.94,w)
    for i in range(11):
        a=math.radians(-133+i*26.6)
        x,y=-92-11.78*math.sin(a),4+11.78*math.cos(a)
        p.dot(x,y,.82,INK)
        if i in (0,5,10):
            r=14.5 if i==5 else 15.45
            p.text(-92-r*math.sin(a),4+r*math.cos(a),str(i),2.5,2.1*len(str(i)))
    for a in [180,210,240,270,300]:
        t=math.radians(a)
        p.dot(-92-11*math.sin(t),-23+11*math.cos(t),.76,INK)
    for x in [10,-47.5]:
        p.line([(x+10,-43),(x+10,-46),(x-10,-46),(x-10,-43)],.52)
        p.text(x,-39,'MC' if x>0 else 'KC',2.6,6)
    # AM-2060 face to the left of the slide-in RT. Army ST 24-18-1 fig. 3-6.
    p=Plate(base,MOUNT,(184,-2),86,144,PARK)
    p.text(204,57.5,'ANT FREQ CONTROL',2.85,36)
    p.text(158,57,'SET POWER',3.0,22)
    p.text(204,17.5,'MCS',2.35,7.5)
    for i,label in enumerate(('30','33','37','42','47.5','53','56','60','65','70.5','76')):
        a=math.radians(-142+i*28.4)
        p.line([(204-math.sin(a)*r,33+math.cos(a)*r) for r in (10,14)],.5,INK)
        p.text(204-math.sin(a)*17.5,33+math.cos(a)*17.5,label,2.45,len(label)*1.27)
    p.text(207,10,'SPKR',3.4,11)
    p.text(207,4,'ON',2.6,6)
    p.text(207,-22,'OFF',2.6,7.5)
    p.text(207,-31,'PWR',3.35,10)
    p.text(207,-36,'ON',2.65,6)
    p.text(207,-60,'OFF',2.65,7.5)
    p.text(167,-59,'AM-2060 / GRC',3,32)
    p=Plate(base,KDU,(0,0),70,69,PARK)
    for i in range(60):
        a=math.tau*i/60
        p.line([(r*math.cos(a),r*math.sin(a)) for r in [27,31 if i%5==0 else 29]],.52,OLIVE)
    p.dot(0,0,21,CASE,DARK,1)
    p.dot(0,0,18,EDGE,PARK,.7)


def maps(name, dest):
    fal = name=='RT1796'
    base = Image.new('RGBA', (SIZE,SIZE), PAINT)
    for color,(x,y,w,h) in TILE.items():
        ImageDraw.Draw(base).rectangle((x-6,y-6,x+w+6,y+h+6),color)
    draw=print_falcon if fal else print_rt841
    printed=Image.new('RGBA',(SIZE,SIZE), PAINT)
    draw(printed)
    for (x,y,w,h), (rx,ry,rw,rh) in FAR.items():
        region=printed.crop((x,y,x+w,y+h)).resize((rw,rh),Image.Resampling.LANCZOS)
        # Repeat the background right up to the next 8x8 compression block.
        ImageDraw.Draw(base).rectangle((rx-6,ry-6,rx+rw+6,ry+rh+6),region.getpixel((1,1)))
        base.paste(region,(rx,ry))
    base.info['lettering']=[]
    draw(base)
    p=Plate(base,LABEL,(0,0),91,24,DARK)
    p.box(0,0,88,22,1,DARK,BEZEL,.4)
    p.text(0,6.5,'RECEIVER - TRANSMITTER, RADIO',2.6,69)
    p.text(0,.2,'RT-1796 / PRC-117F' if fal else 'RT-841 / PRC-77',4.4,57)
    p.text(0,-6.8,'SER  045912    MFR  14390    U.S.',2.3,66)
    for x in [-41,41]:
        for y in [-8,8]:
            p.dot(x,y,.95,GUN,BEZEL)
    # Heterogeneous grain, phosphate finish and subtle variations in paint.
    # All four channels are independent. No display shading is baked into RGB.
    raw=np.array(base,dtype=np.float32)
    rng=np.random.default_rng(941 if fal else 519)
    def noise(n):
        a=rng.standard_normal((n,n),dtype=np.float32)
        if n!=SIZE:
            return np.asarray(Image.fromarray(a).resize((SIZE,SIZE),Image.Resampling.BICUBIC))
        return a
    fine=noise(SIZE)
    middle=noise(361)
    cloud=noise(38)
    rub=noise(151)
    gloss=raw[:,:,3]
    metal=(gloss<134).astype(np.float32)
    paint=(raw[:,:,0]<108)&(gloss>=140)
    d=fine*2.9+middle*2.1+cloud*1.95+rub*.83
    raw[:,:,:3]+=d[:,:,None]
    raw[:,:,3]+=fine*4+middle*4+cloud*4
    # Scratches are local to the finish. Worn points have a smoother lobe.
    wear=(rub>2.48)&paint&(fine>-.4)
    raw[wear,:3]+=20
    raw[wear,3]-=21
    depth=middle*.029+fine*.032+wear*.19
    if not fal:
        # Reserve a padded piece of the RT-841 atlas for the webbing.
        # Lengthwise ribs and a lighter selvage at the two woven edges.
        x,y,w,h=WEBBING
        Y,X=np.mgrid[-8:h+8,-8:w+8]
        tie=(slice(y-8,y+h+8),slice(x-8,x+w+8))
        weave=np.sin(X*math.pi/1.65)*np.cos(Y*math.pi/3.9)
        seam=np.minimum(Y,h-Y)
        edge=((seam>=4)&(seam<=12)).astype(np.float32)
        stitch=(((seam==15)|(seam==16)) & (X%9<6)).astype(np.float32)
        detail=weave*6+edge*8+stitch*21+fine[tie]*4+cloud[tie]*3
        raw[tie][:,:,:3]=np.array([85,83,57])+detail[:,:,None]
        raw[tie][:,:,3]=210+detail
        metal[tie]=0
        depth[tie]=weave*.13+edge*.26+stitch*.22+fine[tie]*.043
    dy,dx=np.gradient(depth)
    normal=np.empty_like(raw)
    normal[:,:,0]=127.5-127.5*dx
    normal[:,:,1]=127.5-127.5*dy
    normal[:,:,2]=metal*220
    normal[:,:,3]=255
    dest=Path(dest)
    dest.mkdir(exist_ok=True,parents=True)
    for suffix,mapdata in [('BCR',raw),('NMO',normal)]:
        rgba=Image.fromarray(np.uint8(np.clip(np.round(mapdata),0,255)))
        assert max(rgba.size)<=2048
        rgba.save(dest/(name+'_'+suffix+'.tif'),compression='raw')
        if suffix=='BCR':
            # Preview for the local Blender material. Excluded from game imports.
            rgba.convert('RGB').save(dest/(name+'_check.png'))
    print(name, 'BCR/NMO', raw.shape)
