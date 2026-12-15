"""Build the Undertow shift suit in Blender, in centimetres.

    blender -b --factory-startup -P Art/Suit/MakeSuit.py
    blender -b --factory-startup -P Art/Suit/MakeSuit.py -- wall
    blender -b --factory-startup -P Art/Suit/MakeSuit.py -- liner

Collection origins are the motion sockets. The neutral arrangement is the
inspection pose, not an animation pose. Nothing is read from outside the file.
"""
from pathlib import Path
import math, bpy, bmesh
from math import pi, sin, cos, radians as rad
from mathutils import Vector as V, Euler, Matrix

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.film_transparent=False
scene.render.engine='CYCLES'
scene.cycles.samples=6
root=Path(__file__).resolve().parent

def mat(name, rgb, rough, metal=0, glow=0, signal=False):
    def lin(c):
        v=c/255
        return v/12.92 if v<.04045 else ((v+.055)/1.055)**2.4
    col=tuple(lin((rgb>>i)&255) for i in (16,8,0))+(1,)
    m=bpy.data.materials.new(name)
    m.diffuse_color=col
    m.roughness=rough
    m.metallic=metal
    m.use_nodes=True
    bs=m.node_tree.nodes.get("Principled BSDF")
    for k,v in [('Base Color',col),('Roughness',rough),('Metallic',metal),('Emission Color',col),('Emission Strength',glow)]:
        bs.inputs[k].default_value=v
    if glow:
        m['glow']=glow
    if signal:
        m['signal']=True
    return m

fabric=mat('11 | dry weave',0x253943,.84)
rubber=mat('12 | seal graphite',0x111C26,.61)
graphite=mat('14 | graphite oxide',0x263D4C,.37,.37)
teal=mat('26 | deep sea enamel',0x366070,.3,.3)
brass=mat('27 | worn copper',0xBE8247,.31,.77)
nickel=mat('29 | nickel',0x97ABB3,.33,.75)
bone=mat('31 | slip white',0xD6DBCC,.35,.07)
orange=mat('34 | rescue lacquer',0xF26928,.29,.21)
glass=mat('36 | smoked visor',0x0C2736,.12,.55)
signal=mat('37 | tide direction',0xFF8B21,.28,.03,2.55,True)

def part(key,center):
    global col,base
    col=bpy.data.collections.new('Suit'+key)
    scene.collection.children.link(col)
    base=V(center)
    col.instance_offset=base

def link(name,d,m,pos=(0,0,0),rot=None):
    ob=bpy.data.objects.new(name,d)
    col.objects.link(ob)
    ob.location=base+V(pos)
    if rot:
        ob.rotation_euler=rot if isinstance(rot,Euler) else Euler(tuple(map(rad,rot)))
    ob.data.materials.append(m)
    return ob

def mesh(name,vs,fs,m,pos=(0,0,0),rot=None,smooth=False,bevel=0):
    d=bpy.data.meshes.new(name)
    d.from_pydata(vs,[],fs)
    d.update()
    if smooth:
        for f in d.polygons: f.use_smooth=True
    ob=link(name,d,m,pos,rot)
    if bevel:
        bv=ob.modifiers.new('rolled edge','BEVEL')
        bv.segments=3 if bevel>=.3 else 2
        bv.width=bevel
        bv.harden_normals=True
        bv.limit_method='ANGLE'
        norm=ob.modifiers.new('polished panels','WEIGHTED_NORMAL')
        norm.keep_sharp=True
    return ob

def box(n,p,d,m,b=.1,r=None):
    x,y,z=[v/2 for v in d]
    vs=[(i*x,j*y,k*z) for k in (-1,1) for i,j in ((-1,-1),(1,-1),(1,1),(-1,1))]
    fs=[(3,2,1,0),(4,5,6,7)]+[(i,(i+1)%4,4+(i+1)%4,4+i) for i in range(4)]
    return mesh(n,vs,fs,m,p,r,True,min(b,min(d)*.48))

def span(n,a,b,width,m,r=.14):
    a,b=V(a),V(b)
    return box(n,(a+b)/2,(width,width,(b-a).length),m,r,(b-a).to_track_quat('Z','Y').to_euler())

def loft(n,profile,m,p=(0,0,0),rot=None,N=28,b=.0,t=1):
    # Height, X radius, Y radius, X and Y offsets, superellipse exponent.
    vs=[]; fs=[]
    for i,row in enumerate(profile):
        z,x,y,*off=row
        dx,dy=(off+[0,0])[:2]
        def curve(k): return math.copysign(abs(k)**t,k)
        for j in range(N):
            a=2*pi*j/N
            vs.append((dx+x*curve(cos(a)),dy+y*curve(sin(a)),z))
            if i:
                k=(i-1)*N+j; q=(i-1)*N+(j+1)%N
                fs.append((k,q,q+N,k+N))
    fs+=[tuple(range(N-1,-1,-1)),tuple(range(len(vs)-N,len(vs)))]
    ob=mesh(n,vs,fs,m,p,rot,True,b)
    for f in ob.data.polygons[-2:]: f.use_smooth=False
    return ob

X=(0,90,0); Y=(-90,0,0)
def drum(n,p,r,h,m,a=None,b=.09,N=24):
    return loft(n,[(-h/2,r,r),(h/2,r,r)],m,p,a,N,b)
def arc(n,p,r,h,depth,m,rot=None,start=0,end=360,N=48,bevel=.05):
    vs=[];fs=[]
    for j in range(N+1):
        a=rad(start+(end-start)*j/N)
        for rr,z in [(r-h/2,-depth/2),(r+h/2,-depth/2),(r+h/2,depth/2),(r-h/2,depth/2)]:
            vs.append((rr*cos(a),rr*sin(a),z))
        if j:
            for i in range(4):
                a=(j-1)*4+i; b=(j-1)*4+(i+1)%4
                fs.append((a,b,b+4,a+4))
    if end-start<359:
        fs+=[(0,1,2,3),tuple(range(len(vs)-1,len(vs)-5,-1))]
    return mesh(n,vs,fs,m,p,rot,True,bevel)
def hose(n,points,r,m,N=8,steps=5):
    q=[V(x) for x in points]
    path=[]
    for i in range(len(q)-1):
        a,b,c,d=q[max(i-1,0)],q[i],q[i+1],q[min(i+2,len(q)-1)]
        for j in range(steps):
            u=j/steps
            path.append((2*b+(c-a)*u+(2*a-5*b+4*c-d)*u*u+(-a+3*b-3*c+d)*u*u*u)*.5)
    path.append(q[-1])
    last=V((0,1,0))
    vs=[];fs=[]
    for i,v in enumerate(path):
        f=(path[min(i+1,len(path)-1)]-path[max(i-1,0)]).normalized()
        if abs(last.dot(f))>.98: last=V((0,0,1)) if abs(f.z)<.9 else V((1,0,0))
        y=f.cross(last).normalized(); last=y.cross(f).normalized()
        for j in range(N):
            a=2*pi*j/N
            vs.append(v+r*(last*cos(a)+y*sin(a)))
            if i:
                k=(i-1)*N+j;l=(i-1)*N+(j+1)%N
                fs.append((k,l,l+N,k+N))
    fs+=[tuple(range(N-1,-1,-1)),tuple(range(len(vs)-N,len(vs)))]
    mesh(n,vs,fs,m,smooth=True)
def label(n,p,txt,size,m,side=-1):
    # Local baseline faces out from one side of a panel.
    d=bpy.data.curves.new(n,'FONT')
    d.body=txt; d.size=size; d.align_x='CENTER'; d.align_y='CENTER'
    d.extrude=.034;d.resolution_u=3
    link(n,d,m,p,(90,0,90*side))

def cap(x,y,z,side=-1):
    drum('stud',(x,y,z),.48,.17,nickel,X,.03,8)
    box('key',(x+.10*side,y,z),(.075,.6,.105),rubber,.0,(29,0,0))

import sys
wall='wall' in sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else False
liner='liner' in sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else False
if liner:
    # Replace every visible underlayer. Proportions are in centimetres, with
    # joint envelopes sized to overlap in full stride, kneeling and ADS.
    seam=mat('45 | seam tape',0x203741,.61)
    twill=mat('48 | twill',0x334954,.8)
    def ribs(name,z,x,y,h,mat,offset=0):
        loft(name,[(z-h,x-.36,y-.36,offset),(z-h*.57,x,y,offset),
                   (z+h*.57,x,y,offset),(z+h,x-.36,y-.36,offset)],mat,N=24,t=.94)
    part('LinerSpine',(0,0,95))
    loft('pressure vest',[(-4,10.4,13.7),(3,13.2,16.34),(10,13.4,16.55),
            (17,11.83,15.38),(23,12.5,15.75),(28,13.12,17.1,1.13),
            (34,14.32,18.16,1.32),(39,13.75,18.3,1),(44,11.5,16.27,1),
            (50,9.16,13.1)],fabric,t=.87,N=36)
    for j in range(8):
        z=13+j*2.38
        x=12.1+abs(2.5-j)*.39
        ribs('accordion band',z,x+.94,16.53+abs(2.5-j)*.39,.96,rubber if j%3 else seam)
    for j in [-1,1]:
        hose('bonded seam',[(-4,16*j,5),(-5,16*j,14),(-5.66,16.3*j,23),(-4,18.3*j,34),(-3,17.6*j,42)],.66,twill)
        hose('gusset binding',[(11.1,7.2*j,23),(11.7,8.2*j,35),(11.1,9.5*j,42),(3.4,10.6*j,49)],.51,twill)
        for i in range(9):
            box('seam stitch',(-5.83,16.47*j,12.8+i*1.29),(.54,.38,.71),seam,.0,(0,-17,0))

    part('LinerSeat',(0,0,95))
    loft('saddle',[(-11,6.2,7.6),(-8.6,10.26,14.6,-.9),(-5.78,13.1,18.31,-1.48),
            (1,14,20.5,-.93),(6,13.26,19.8,-.48),(10.4,11.17,16.62)],fabric,t=.8)
    for j in [-1,1]:
        hose('reinforcement seam',[(-9.9,1.8*j,-8),(-14.08,5.2*j,-3),(-13.93,10.63*j,1),(-10.2,15.77*j,6)],.64,rubber)
        hose('saddle welt',[(-12.4,1.52*j,-5.34),(-14.84,5.53*j,-1.56),(-13.4,11.24*j,2.73),(-10,15.19*j,7.48)],.43,twill)
    part('LinerCowl',(0,0,151))
    loft('hood',[(-4,9.91,10.17),(1,9.37,9.83),(8,8.12,8.67),
            (13,8.83,8.36),(19,9.19,9.32),(22,8.01,8.93)],fabric)
    for i in range(7):
        r=9.02+.19*abs(i-3)
        ribs('watertight bellows',1.62+i*2.67,r+.5,r,.93,rubber)
    part('LinerShoulder',(0,45,133))
    loft('shoulder gusset',[(-3,11.35,12.7),(3,11.6,12),(9,10.57,11.74),
            (15,9.55,10.23),(22,8.34,9.22),(26,5.4,6.7)],fabric,N=24)
    for j in range(4):
        z=10+j*2.8
        ribs('underarm pleat',z,11.21-j*.48,11.8-j*.51,.96,seam)
    # The same flexible joints are instanced at the ankle, wrist, knee, hip,
    # elbow and shoulder. Their axes bisect the two animation segments.
    part('LinerBellows',(0,43,103))
    loft('stretch joint',[(-10.1,3.54,3.39),(-8.4,6.72,6.33),(-6,8.5,8.5),
            (-3,9.47,9.47),(0,9.78,9.78),(3,9.5,9.5),(6,8.58,8.58),
            (8.4,6.79,6.79),(10.1,3.54,3.54)],rubber,N=20)
    for j in range(-2,3):
        r=10.37-.42*abs(j)
        ribs('knitted ring',j*2.67,r,r,.9,seam if j else twill)
    # Interior fabric spans the entire socket-to-socket length of each
    # articulated limb. Smooth, tapered ends share the knuckle envelopes.
    part('LinerSleeve',(0,43,51))
    loft('sealed sleeve',[(-3,5.39,5.39),(0,7.18,7.18),(6,7.75,7.7),(13,8.64,8.57),
            (24,9.45,9.34),(31,9.66,9.6),(37,9.15,9.08),(43,7,7)],fabric,N=20)
    for j in range(3):
        ribs('needle fold',5+j*1.75,8.15+j*.19,8.14+j*.18,.67,twill)
    for sign in [-1,1]:
        hose('sleeve seam',[(0,7.15*sign,0),(-.8,8.25*sign,9),(-1.42,9.26*sign,22),
            (0,9.52*sign,32),(.53,8.53*sign,38)],.36,seam)
elif wall:
    # Looking from the wearer toward +X. Only one copy of each piece is
    # baked. In the full barrier, two end trucks ride on four independent
    # nested quarter rails, driven by the portable phase instrument.
    part('Wall',(0,208,95))
    box('outer backbone',(0,0,0),(12,10.4,129),graphite,2.6)
    box('tension spine',(0,6,0),(8.6,4.7,106),nickel,1.44)
    for j in [-1,1]:
        box('dampener',(0,0,j*40),(15.6,15.7,29),teal,3.25)
        box('return slide',(-7.85,0,j*40),(2.47,11,26.22),rubber,1.16)
        box('tide strip',(-9.52,0,j*40),(1.4,3.36,23.3),signal,.31)
        for i in [-1,1]:
            box('brace collar',(0,0,j*40+i*12),(16,17,3.1),orange,.76)
            box('marker',(-9,i*5,j*40),(2.2,1.72,15.52),bone,.41)
        # The chamfer protects sightlines and registers against the top rail.
        span('head casting',(0,0,j*63),(0,-22,j*85),13.1,teal,2.4)
        span('chamfer tracer',(-7,0,j*63),(-7,-22,j*85),2.64,signal,.57)
        span('inner stay',(-2,-6,j*47),(-2,-38,j*82),4.9,nickel,.72)
        span('stay marker',(-4.6,-11,j*52),(-4.6,-31,j*74),2.3,orange,.22)
        box('corner guide',(0,-26,j*85),(15.32,22.64,12.7),graphite,2.1)
        box('edge guard',(-7.5,-27,j*85),(1.17,17.3,4.87),bone,.41)
        for k in range(3):
            box('recess',(-8.27,-21-k*4.4,j*85),(.5,2.31,4.36),graphite,.1,(j*19,0,0))
        for x,r,h,m in [(0,8.66,16,rubber),(-8,7.19,2.46,nickel),(-9.28,5.83,2.1,teal),(-10.36,3.32,1.8,orange),(-11.27,2.5,.69,signal)]:
            drum('elbow',(x,0,j*62),r,h,m,X,.32)
        hose('jumper',[(0,7,j*8),(1,11,j*21),(1,11,j*45),(0,10,j*58),(0,4,j*63)],1.62,rubber)
        for i in range(4):
            box('contact row',(-2,6,j*(28+i*3.8)),(10,11,1.54),graphite,.31)
    for x,r,h,m in [(0,15.25,20,rubber),(-10,14.4,2.9,nickel),(-12,12.7,3.57,graphite),(-14.1,7.2,2.45,teal),(-15.51,5.6,.87,signal),(-15.9,3.98,1.6,graphite)]:
        drum('tide coupler',(x,0,0),r,h,m,X,.52,36)
    for i in range(8):
        a=pi*i/4
        cap(-12,13.33*cos(a),13.33*sin(a))
    # Six-spoke detent, independent from its housing.
    part('WallHalo',(-15.3,208,95))
    for j in range(3):
        arc('latch',(0,0,0),10.46,3.56,1.9,signal,X,j*120+9,j*120+94,18,.28)
        arc('spacer',(0,0,0),10.46,3.62,2.1,nickel,X,j*120+95,j*120+124,8,.22)
    # A telescoping 54 cm carbon shoe. Three slides overlap in depth.
    part('WallBeam',(0,0,180))
    box('runner',(0,27,0),(3.6,54,7.7),graphite,1.04)
    box('tide slot',(-1.91,24,0),(.77,45,2.11),signal,.27)
    box('rib',(0,27,3.31),(3.78,53,1.46),nickel,.44)
    box('return stop',(-.14,50,.25),(4.5,6.89,8.25),teal,1.02)
    for z in [-1,1]:
        cap(-2.66,49.9,2.52*z)
    for j in range(3):
        box('witness',(-2.36,41-j*4.52,.12),(.42,2.16,5.9),orange,.08,(19,0,0))
    # The handheld clock gains a pair of hinged induction arcs during deployment.
    part('WallWing',(0,0,90))
    for y,r,h,m in [(0,3.52,7.32,graphite),(-3.5,2.74,1.91,nickel),(-4.66,1.87,.55,signal)]:
        drum('outrigger joint',(0,y,0),r,h,m,Y,.2)
    box('fork',(7.1,0,0),(15.9,4.88,5.9),teal,1.1)
    box('fork insert',(8.08,-2.11,0),(10.8,1.3,2.62),signal,.22)
    for j in [-1,1]:
        span('wishbone',(12.6,0,0),(16.8,0,5.9*j),3.7,orange,.84)
        span('tine',(16.8,0,5.9*j),(26.3,0,6.3*j),3.1,nickel,.68)
        drum('end contact',(26.7,0,6.3*j),2.51,5,graphite,X,.36)
        drum('status',(29.01,0,6.3*j),1.85,1.54,signal,X,.26)
    arc('iris',(23.44,0,0),4.18,1.62,2.1,signal,X,N=20,bevel=.22)
    # Instances only assemble the display pose in Blender, outside export groups.
    def display(name,p,a=0):
        o=bpy.data.objects.new(name+' display',None)
        scene.collection.objects.link(o)
        o.instance_type='COLLECTION';o.instance_collection=bpy.data.collections['Suit'+name]
        o.location=p;o.rotation_euler=(a,0,0)
    display('Wall',(0,-208,95),pi)
    display('WallHalo',(-15.3,-208,95),pi)
    for i in range(4):
        for j in [-1,1]:
            for k in [-1,1]:
                if i==0 and j==1 and k==1: continue
                display('WallBeam',(-i*4.3,j*44*i,95+k*85),0 if j>0 else pi)

else:
    # Helmet, viewplate and rear nitrogen seal.
    part('Dome',(0,0,175))
    loft('compression hood',[(-16,8.8,8,-.7),(-11,12,10.5),(-7,13.6,11.9),(2,14,12.1),(7,12.7,11.3),(11,9,8.9),(14,4,4)],rubber,N=36)
    loft('brow casting',[(-8.2,12.5,11.1,-1),(-4,13.8,12,-.7),(3,14.1,12.55,-.35),(8.4,12.6,11.6),(11.5,9.6,9.05),(14,5.85,5.6),(14.55,2,2.2)],teal,N=40)
    loft('polarised viewplate',[(-8,8.5,9.4,6),(-5,9.8,11.95,5.2),(-2,10.5,12.44,5.15),(3.4,10.6,12.25,4.7),(6.5,9.5,11,4),(7.5,8.6,10,4)],glass,N=44,t=.84)
    for s in [-1,1]:
        hose('visor lip',[(s1,j*s,z) for s1,j,z in [(14.7,0,5.5),(13.5,6.6,5.9),(10,10.5,5.2),(1.4,12.1,3),(-3,12,2.8)]],.74,nickel)
        hose('cheek brake',[(15,0,-6),(14,6*s,-6.1),(9,10.7*s,-5.1),(0,11.9*s,-4.7)],.84,orange)
        hose('temple loom',[(-11,0,-11),(-11.9,s*8,-11.5),(-9,11.8*s,-5),(-6,12*s,0)],.89,rubber)
        hose('reflective tape',[(-11,6.9*s,-1),(-11.2,6.8*s,6),(-7,6.7*s,10.8),(-.7,6.1*s,13.6),(6.9,6.7*s,10.5),(8.6,6*s,8.4)],.68,bone)
        for dy,r,d,m in [(11.7,6,3.5,rubber),(13.6,5.1,1.8,orange),(14.5,4.4,1.25,nickel),(15.1,3.95,.72,graphite),(15.7,1.45,.6,signal)]:
            drum('diver comm',(-1.6,dy*s,-1.6),r,d,m,Y,.14,28)
        for j in range(5):
            a=j*pi*.4
            drum('port',(-1.6+cos(a)*2.82,15.5*s,-1.6+sin(a)*2.82),.39,.12,rubber,Y,.0,8)
        for i in range(3):
            box('pressure ribs',(-11.8-i*.55,6*s,-6.7+i*1.68),(2.9,6.2,1),graphite,.32,(0,0,-s*24))
    box('respirator',(11,0,-10),(6.5,15,6.8),graphite,1.8,(0,-12,0))
    for j in range(-3,4): box('carbon filter',(14.25,j*1.45,-9.9),(.6,.65,3.8),rubber,.2,(0,-12,0))
    box('rear sight',(-14,0,1.4),(2.2,14.8,6.4),rubber,1.06)
    box('rear marker',(-15.2,0,2),(.34,11.5,1.2),signal)
    label('cowl number',(-15.14,0,-.1),'S 07',2.3,bone)
    for i in range(4):
        box('hood creases',(-13.1,0,-4.1-i*1.26),(2.2,6,.83),nickel if i==0 else rubber,.25)

    # Backplate, dry manifold, two side bottles and a moving tide gauge.
    part('Pack',(-16,0,134))
    box('soft mount',(2,0,0),(10,33,43),rubber,3.9)
    loft('pressure shell',[(-23,3.8,8,-2),(-20,6,13.2,-3),(-15,7,15.3,-2.8),(12,7.45,15.8,-3.1),(18,6,12.1,-2),(21,4.5,9,-2)],graphite,t=.45)
    box('top service plate',(-4,0,17.2),(11.4,21.4,7.85),teal,1.8)
    box('lift socket',(-10,0,17.3),(1.3,17.7,3.3),rubber,.48)
    label('unit ID',(-10.7,0,17.4),'T I D E   /   0 7',2.77,bone)
    for s in [-1,1]:
        p=(-2,s*15,0)
        loft('auxiliary tank',[(-18,1.3,1.3),(-16,3.4,3.4),(-14,4.1,4.1),(13,4.1,4.1),(15,3.6,3.6),(17,1.65,1.65)],bone,p,N=18)
        for z in (-14,10,13.5): drum('steel band',(-2,15*s,z),4.25,1.6,orange if z==10 else graphite,b=.18,N=18)
        box('tank shield',(-6.25,s*15.1,-.3),(3.9,6.7,28.9),teal,.98)
        box('luminous gauge recess',(-8.35,s*15,4),(1,3.2,16.5),rubber,.44)
        for j in range(6):
            box('tide line',(-8.97,s*15,10-j*2.44),(.38,1.49,1.6),signal if j<4 else nickel)
        for z in [-11,-7.9,13.2]: cap(-8.3,s*15,z)
        hose('coolant line',[(-3,15*s,17),(-1,14*s,21.1),(2,8*s,21.8),(8,8*s,18.3),(11,9*s,14)],1.22,rubber)
        drum('union',(-2,15*s,16.8),2.44,2.15,brass,b=.26)
        for j in range(3): box('lower louvre',(-9.5,s*9.15,-13.6-j*1.77),(3,4.9,1),nickel,.13,(0,-20,0))
        hose('skid',[(-.9,15*s,-16),(-1.1,14*s,-20),(-5,9*s,-22),(-8,5*s,-21.6),(-8.2,4.75*s,-19)],1.02,orange)
        for z in (-6,12.5): cap(-10.7,s*11,z)
    for x,r,h,m in [(-10.1,12.35,3.9,rubber),(-12.2,11.7,1.5,nickel),(-13.1,10.85,1.3,graphite),(-13.9,8.47,.68,rubber),(-14.2,4.25,.8,teal),(-14.7,3.32,.61,signal),(-15.1,2.29,.8,graphite),(-15.5,1.36,.31,nickel)]:
        drum('tide gauge',(x,0,3.9),r,h,m,X,.14,48)
    for i in range(36):
        a=i*pi/18
        box('dial notch',(-13.84,9.98*sin(a),3.9+9.98*cos(a)),(.24,.27,1.07 if i%3==0 else .56),bone if i%3==0 else nickel,.0,(-i*10,0,0))
    box('lower panel',(-10,0,-13.78),(2.2,12,9.72),rubber,.88)
    label('dam stencil',(-11.16,0,-13.53),'07',9.4,bone)
    part('Rotor',(-30.61,0,137.9))
    for i in [0,180]:
        arc('sweep',(0,0,0),7.35,1.86,.55,signal,X,i+12,i+156,28,.1)
        arc('timing mark',(0,0,0),5.66,.5,.57,nickel,X,i+47,i+166,22,.04)
        arc('pointer',(0,0,0),7.35,1.87,.56,orange,X,i+159,i+174,6,.08)

    part('Vest',(0,0,134))
    loft('vest',[(-23,10.8,14,3),(-12,13.1,16.5,2),(-2,16.6,19.5,1.7),(6,15.5,20,2.4),(12,11,20,2),(17,9,13,1)],fabric,t=.87)
    for i in [-1,1]:
        box('thorax insert',(14,8.7*i,1),(8.7,15.6,23.8),teal,3.32,(7*i,0,15*i))
        hose('shoulder belt',[(-10,11*i,6),(-7,12*i,16.5),(2,12*i,17.8),(10,13*i,14),(17.5,13*i,4),(17,12*i,-7)],2.45,graphite)
        box('shoulder buckle',(18.6,13*i,1),(4,5.6,7),orange,.64)
        for z in [-3,4]: box('keeper',(18.8,13*i,z),(4.1,6.1,1.46),nickel,.3)
        for j in range(3):
            box('floating rib',(10-j,8*i,-10-j*4.8),(8,13,4.5),graphite,1.32,(0,0,21*i))
    box('zip',(17,0,.1),(4.1,4,24),rubber,1.1)
    for j in range(7): box('fastener',(19,0,9-j*3),(.6,2,.86),nickel)
    box('nameplate',(19,-6,5),(2.8,8.3,5.65),graphite,.42)
    label('squad mark',(20.5,-6,5),'07',5.8,bone,1)
    for z in range(4): drum('neck seal',(1,0,16+2*z),10.2,1.64,rubber,b=.16)
    drum('neck gaiter',(0,0,20.4),8.92,15.3,rubber,b=.73)

    part('Belt',(0,0,104))
    loft('trousers',[(-18,10.5,13),(-14,13.5,18),(-5,14.3,18.5),(6,12.4,17.1)],fabric)
    loft('webbing',[(-8,14.7,17),(-5,15.3,19.8),(6,15.4,19),(9,12.1,17.8)],rubber,t=.86)
    for s in [-1,1]:
        for x in [-6.4,6]:
            box('hip capsule',(x,18*s,0),(10.5,6,14),graphite,1.6,(0,0,22*s*x/6))
            box('belt tab',(x,21*s,2),(4.5,2,6.4),nickel,.4)
        box('spool pocket',(-13.4,s*8.18,.2),(8,12,13),teal,1.2,(0,0,-s*11))
        box('pocket closure',(-17,s*8,.4),(2.5,4.1,8),rubber,.53)
        box('clip',(-18.4,s*8,-.4),(1.48,4.2,3.7),orange,.22)
    box('buckle',(15,0,0),(4.47,10.4,9),nickel,.77)
    box('buckle inset',(17,0,0),(2,6,6),graphite,.64)
    box('strap',(-15.7,0,0),(4.4,4.4,9.7),nickel,.53)

    # Local z runs from distal to proximal, z=0 at proximal socket.
    for name,dx,z0,L,ra,rb in [('Arm',23,143,34,8.93,7),('Cuff',26,109,29,7.82,5.89),
                                ('Leg',11,95,44,11.84,8.72),('Shin',11,51,44,9,6.2)]:
        part(name,(0,dx,z0))
        loft('baselayer',[(-L+1,rb*.96,rb*.98),(-.61*L,ra*.96,.94*ra),(-.31*L,ra,ra),(-.1*L,.95*ra,.98*ra),(-.045*L,.77*ra,.8*ra)],fabric)
        for j in range(4):
            z=-(L-2.1-j*1.86)
            drum('reinforcement',(0,0,z),rb+.42+j*.27,1.34,rubber,b=.21,N=20)
        for pos in [.23,.66]:
            drum('sling',(0,0,-L*pos),ra+(.34 if pos<.5 else -.19),2.38,graphite,b=.25)
        if name=='Arm':
            loft('pauldron',[(-17,9.6,8.38),(-12,10.2,9.7),(-4,10,9.8),(1,9.5,9.4),(5.5,7,6),(7,4,3.9)],teal,t=.81)
            drum('rank',(0,0,-11.4),10.09,2.33,orange,b=.19)
            for side in [-1,1]:
                box('epaulette',(0,side*9,-3),(11,3.15,10),graphite,.94)
                drum('crest',(0,side*10.5,-3),4.17,1.05,bone,Y,.24)
                drum('crest',(0,side*11.07,-3),3.39,.41,teal,Y)
                for x in [-1.3,1.3]: box('grade',(x,side*11.34,-3),(1.5,.4,4.13),bone,.06,(0,14,0))
        if name=='Cuff':
            drum('elbow',(0,0,0),6.5,9.7,rubber,b=1.7)
            loft('wrist casting',[(-26,6.64,6.36),(-20,7.1,7.25),(-9,8.44,8.44),(-6,7.72,7.79)],graphite,t=.8)
            for z,r,m in [(-7,8.67,orange),(-20,7.54,nickel),(-24,7.32,signal)]:
                drum('seal',(0,0,z),r,1.53,m,b=.21)
            for side in [-1,1]:
                box('wrist pad',(0,side*7,-14),(8.44,4,11.5),teal,.84)
                for j in range(4):
                    box('charge',(0,side*9,-10.3-2.4*j),(5,.43,1.2),signal if j<3 else rubber,.16)
        if name=='Leg':
            for side in [-1,1]:
                box('leg runner',(5.4,side*8.65,-19),(7,6.1,20),teal,1.7,(0,8,0))
                box('strap clip',(4.4,side*11.4,-18.7),(5.77,1.78,7.1),graphite,.51)
            for j in range(3):
                box('groove',(-10.4+j*.36,0,-14-j*3),(4.27,12.1-j,2.89),graphite,.67)
        if name=='Shin':
            box('patella',(6.43,0,-1),(12.55,16.6,16.4),graphite,3.18)
            box('patella shell',(11.21,0,-.3),(6.62,14.5,11.77),teal,2.29)
            for side in [-1,1]:
                drum('pivot',(1,9*side,-.48),4.8,2.4,nickel,Y,.38)
                drum('joint',(1,10.4*side,-.48),3.36,1.1,graphite,Y)
            box('gaiter',(7.1,0,-20.5),(5.4,11.9,25.4),graphite,1.7,(0,6,0))
            box('rear splint',(-7.47,0,-19),(4.6,10.8,20),graphite,1.48,(0,-5,0))
            for j in range(4):
                box('gaiter rib',(-9.97+j*.23,0,-13.9-j*3.36),(1.6,6,1.89),orange if j==0 else teal,.4)
        # A second neutral-pose instance, deliberately outside the export collection.
        instance=bpy.data.objects.new('Inspect L '+name,None)
        scene.collection.objects.link(instance)
        instance.instance_type='COLLECTION';instance.instance_collection=col
        instance.location=(0,-dx,z0)

    for s in [-1,1]:
        part('GloveL' if s<0 else 'GloveR',(0,26*s,80))
        loft('insulated glove',[(-11,4.7,3.7),(-9,5.63,4.21),(-3,5.26,4.71),(1,4.53,3.7)],rubber,t=.7)
        box('ridged palm',(0,3.94*s,-5.2),(8,2.24,7.35),graphite,.86)
        for j in range(3):
            box('raised seam',(2.18-j*2.3,5.18*s,-5.2),(1.13,.39,4.67),teal,.16)
        hose('thumb',[(3,0,-4),(5.65,-1.1*s,-7),(5.81,-2.5*s,-10),(5,-3.19*s,-11.5)],1.8,rubber)
        for j in range(4):
            x=3.57-j*2.4
            d=[7,8,7,5.7][j]
            hose('ribbed finger',[(x,0,-9),(x,-.43*s,-10-d*.36),(x,-1.2*s,-10-d*.76),(x,-3.26*s,-9-d)],1.22,rubber)
            box('knuckle',(x,2.58*s,-9.15),(2.2,1.6,2.2),teal,.43)

    part('Boot',(0,11,7))
    loft('shoe',[(-6.6,15.2,6.8,6),(-2.2,16.4,7.84,6.4),(2.65,14.7,7.4,5.36),(5.3,11.1,7.4,3.9),(8.3,7.4,6.7,1)],rubber,t=.7)
    box('sole',(6,0,-4.95),(32.8,15.6,3.55),graphite,1.5)
    box('toe cap',(17,0,-.18),(11.34,15.8,8.65),teal,1.71,(0,10,0))
    box('heel',(-7.28,0,-.3),(6.12,14.39,8.46),graphite,1.45)
    box('reflector',(-10.29,0,1.06),(1,8,1.9),orange,.3)
    for j in range(8): box('tread',(-7+3.94*j,0,-6.46),(2.7,14.8,2.08),rubber,.32)
    instance=bpy.data.objects.new('Inspect L Boot',None)
    scene.collection.objects.link(instance)
    instance.instance_type='COLLECTION';instance.instance_collection=col
    instance.location=(0,-11,7)

    # Industrial clock instrument. The free-floating vane is its readout.
    part('Projector',(0,61,88))
    box('grip',(0,0,0),(6,5.1,17.4),rubber,1.62,(0,9,0))
    box('casing',(4,0,9),(21.31,12.9,14.25),teal,2.83)
    box('yoke',(1,0,13),(15,13.8,8.31),bone,1.62)
    box('dial recess',(-5.47,0,10),(4.16,10.54,10.32),graphite,.87)
    label('serial',(-7.59,0,10),'07',6.3,bone)
    for s in [-1,1]:
        box('bus',(14,s*5.32,7),(20.6,4.25,9.68),graphite,1.43)
        for i in range(5):
            box('wafer',(10+i*2.8,s*7.48,7.62),(1.5,.55,5.42),signal if i<4 else orange,.2,(0,-11,0))
        arc('split halo',(32,.12*s,8),11.6,3.1,9.88,teal,X,90*s-69,90*s+69,24,.57)
        arc('optical circuit',(32,0,8),9.48,1.17,7.55,signal,X,90*s-67,90*s+67,24,.23)
        box('stator',(24.83,s*9.09,8),(9.62,7.64,8.52),orange,1.41)
        drum('coil',(27,10.8*s,8),4.2,7.91,nickel,Y,.42)
        drum('status',(27,14.74*s,8),3,1.27,signal,Y,.18)
    arc('coupler',(19.5,0,8),7.75,1.99,3.88,nickel,X,N=36)
    drum('pulse',(25,0,8),4.11,12.35,signal,X,.49)
    arc('aperture',(32,0,8),6.63,1.41,1.48,brass,X)
    part('Bottle',(0,56,49))
    loft('vial',[(-14,3.86,3.86),(-13,6,6),(-10,6.5,6.5),(7,6.5,6.5),(12,3,3),(17,3,3)],teal)
    drum('phase gel',(0,0,0),6.7,12.4,signal,b=.32)
    for z,r in [(-12,6.83),(7,7),(14,3.44),(17,3.77)]: drum('seal',(0,0,z),r,2.32,graphite)
    for i in range(4):
        a=i*pi*.5
        box('rail',(cos(a)*6.61,sin(a)*6.61,-2),(1.22,2,22),nickel,.39,(0,0,90*i))
    label('capacity',(-6.19,0,-8),'07',3,bone)


# Freeze modifiers and raised lettering. UVs are authored in the export step.
scene.world=bpy.data.worlds.new('North pier')
scene.world.color=(.06,.09,.12)
bpy.context.view_layer.update()
deps=bpy.context.evaluated_depsgraph_get()
stat=0
for c in scene.collection.children:
    count=0
    for ob in list(c.objects):
        if ob.modifiers or ob.type!='MESH':
            d=bpy.data.meshes.new_from_object(ob.evaluated_get(deps))
            if ob.type!='MESH':
                new=bpy.data.objects.new(ob.name+'.relief',d)
                new.matrix_world=ob.matrix_world.copy()
                # Keep the local text baseline readable after a coordinate-
                # preserving right- to left-handed conversion into Unreal.
                new.scale.x*=-1
                new['ue_reading']=True
                c.objects.link(new)
                bpy.data.objects.remove(ob,do_unlink=True)
                ob=new
            else:
                ob.modifiers.clear()
                ob.data=d
        count+=sum(len(p.vertices)-2 for p in ob.data.polygons)
    print(c.name,count,flush=True);stat+=count
print('SUIT TOTAL',stat,flush=True)
bpy.ops.outliner.orphans_purge(do_recursive=True)
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        s=a.spaces.active
        s.region_3d.view_location=(0,3,95)
        s.region_3d.view_distance=380 if wall else 275
        s.region_3d.view_rotation=V((1,-.56,-.08)).to_track_quat('-Z','Y')
        s.overlay.show_overlays=False
        s.shading.color_type='MATERIAL'
        s.clip_end=2500
        s.shading.show_cavity=True
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/('Liner.blend' if liner else 'TideWall.blend' if wall else 'Diver.blend')),compress=True)

