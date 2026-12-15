"""Turbine well. One service bay repeated radially, and a separate pressure arc."""
import math,bpy,random
from pathlib import Path
from mathutils import Vector, Matrix
from math import pi,cos,sin
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
def coat(name,c,metal=.63,rough=.37,light=0):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*c,1)
    m.metallic,m.roughness=metal,rough
    m['glow']=light
    if light: m['signal']=True
    return m
iron=coat("Manganese steel",(.071,.093,.104))
deep=coat("Baffles",(.014,.026,.031),.4,.51)
grey=coat("Ash ceramic",(.22,.27,.28),.14)
copper=coat("Busbar",(.42,.162,.054))
silver=coat("Bearings",(.41,.53,.61),.78)
led=coat("Strip | charge",(.73,.35,.143),.2,.27,1.67)
glint=coat("Pilot | return",(.3,.59,.68),.4,.35,.71)
frost=coat("Quench ice",(.18,.59,.72),.12,.29)

def assembly(name,centre):
    global group
    group=bpy.data.collections.new(name)
    group.instance_offset=centre
    sc.collection.children.link(group)
def surface(o,name,material,bevel=0):
    for c in list(o.users_collection): c.objects.unlink(o)
    group.objects.link(o)
    o.location+=group.instance_offset
    o.name=name
    o.data.materials.append(material)
    if bevel:
        b=o.modifiers.new("Edge fillet","BEVEL");b.width=bevel;b.segments=2;b.limit_method='ANGLE'
        b.angle_limit=.46
        o.modifiers.new("Planar normals","WEIGHTED_NORMAL")
    return o
def box(name,x,r,a,d,mat,b=0,rake=0):
    bpy.ops.mesh.primitive_cube_add(size=1)
    o=bpy.context.object
    o.dimensions=d
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler=(a,0,rake)
    o.location=(x,r*cos(a),r*sin(a))
    return surface(o,name,mat,b)
def hoop(name,x,rin,rout,depth,angle,mat,start=0,steps=12,b=1.):
    verts,faces=[],[]
    for j in range(steps+1):
        a=start+angle*(j/steps-.5)
        for u,r in ((-1,rin),(1,rin),(1,rout),(-1,rout)):
            verts.append((x+u*depth*.5,r*cos(a),r*sin(a)))
        if j>0:
            for l in range(4):
                i=(j-1)*4
                t=i+l
                k=i+(l+1)%4
                faces.append((t,k,k+4,t+4))
    faces.append((3,2,1,0))
    v=4*steps; faces.append((v,v+1,v+2,v+3))
    m=bpy.data.meshes.new(name)
    m.from_pydata(verts,[],faces)
    m.update()
    return surface(bpy.data.objects.new(name,m),name,mat,b)
assembly('VaultBay',(0,0,0))
# One fifteenth of the annular enclosure, with maintenance access plates,
# a ceiling baffle, two ducts and a continuous strip under the coping.
arc=pi*2/15
hoop("Arch",74,1350,1760,188,arc-.002,deep,b=3)
hoop("Main drum",10,1320,1366,288,arc,iron,b=3)
hoop("Trim",-130,1321,1346,22,arc-.004,copper,b=2)
hoop("Signal",-142,1327,1332,5,arc-.012,led,b=.65)
hoop("Service track",-42,1730,1786,142,arc,iron,b=3)
hoop("Low beacon",-116,1748,1759,8,arc-.006,glint,b=1.4)
for sign in (-1,1):
    a=sign*(arc*.5-.027)
    box('Divider',-57,1550,a,(113,423,59),iron,6)
    box('Access panel',-124,1548,a,(29,278,37),grey,3)
    box('Recess',-140,1548,a,(7,209,26),deep,1)
    for r in (1410,1686):
        bpy.ops.mesh.primitive_cylinder_add(vertices=12,radius=12,depth=20,location=(-146,r*cos(a),r*sin(a)),rotation=(0,pi*.5,0))
        surface(bpy.context.object,"Pin",silver,1)
for i in range(11):
    a=(i-5)*.0273
    box('Inlet',-68,1555,a,(91,308,19),iron if i%3 else copper,2,.19)
    box('Inlet return',-112,1516,a,(12,146 if i%2 else 229,7),deep,1,.19)
for j in range(9):
    a=(j-4)*.036
    box("Bearing notch",-53,1378,a,(95,23,32),silver,1.7)
    if j%2==0: box("Notch return",-101,1378,a,(4,9,17),led,.7)
assembly('VaultShutter',(338,0,0))
hoop('Extraction louvre',-52,1044,1279,70,arc*.95,iron,b=3)
hoop('Wing case',-97,1102,1264,58,arc*.96,deep,b=5)
hoop('Glazed edge',-132,1211,1230,16,arc*.93,copper,b=1)
hoop('Conduit',-143,1216,1224,8,arc*.86,glint,b=.5)
for j in range(6):
    a=(j-2.5)*.052
    box('Anticavitation fins',-94,1065,a,(111,119,36),grey,2,.33)
    box('Lining',-152,1084,a,(18,64,25),iron,2,.33)
assembly('IceShelf',(0,-425,0))
random.seed(321)
for j in range(6):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1,location=(random.uniform(-6,6),j*11-25,-6))
    o=bpy.context.object
    for v in o.data.vertices:
        v.co.x*=random.uniform(9,18)
        v.co.y*=random.uniform(6,11)
        v.co.z*=random.uniform(4,16)
    surface(o,'Fractured lip',frost,.46)
assembly('IceSplint',(102,-425,0))
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1)
o=bpy.context.object
for v in o.data.vertices:
    v.co.z*=random.uniform(14,37)
    v.co.x*=random.uniform(5,10)
    v.co.y*=random.uniform(4,9)
surface(o,"Needle ice",frost,.5)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('Annulus.blend')),compress=True)
