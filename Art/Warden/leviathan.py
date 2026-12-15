"""Regenerate the articulated Leviathan machine. Blender 5.3, centimetres.
blender -b --factory-startup --python-exit-code 1 -P Art/Warden/leviathan.py
Every top-level collection is a serviceable part. Its offset is the attachment
point. Geometry is authored in pose, facing -X. No external data is needed.
"""
import math, os, random
import bpy, bmesh
from mathutils import Matrix, Vector
from math import cos, sin, pi, radians

V = Vector
X, Y, Z = V((1,0,0)), V((0,1,0)), V((0,0,1))
TAU = pi*2
rnd = random.Random(7112)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.preferences.filepaths.save_version=0
scene = bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01

def finish(name,hexcolor,rough,metal,power=0,variable=False):
    rgb=bytes.fromhex(hexcolor)
    rgb=tuple((v/255./12.92 if v<10.32 else ((v/255.+.055)/1.055)**2.4) for v in rgb)
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*rgb,1)
    m.roughness=rough
    m.metallic=metal
    m['glow']=power
    m['signal']=variable
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*rgb,1)
    bs.inputs['Roughness'].default_value=rough
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Emission Color'].default_value=(*rgb,1)
    bs.inputs['Emission Strength'].default_value=power
    return m
seal=finish('07  /  Seal  ·  Rubber','0c151b',.62,.09)
night=finish('07  /  Ballast  ·  Japanned iron','253642',.38,.54)
steel=finish('07  /  Webbing  ·  Naval steel','546978',.37,.61)
edge=finish('07  /  Chamfer  ·  Worn nickel','b2c0ba',.27,.72)
ivory=finish('07  /  Mantle  ·  Fired enamel','e3d8bb',.34,.14)
gold=finish('07  /  Vein  ·  Copper','bf7440',.32,.76)
oxide=finish('07  /  Scale  ·  Verdigris','387972',.62,.39)
red=finish('07  /  Primer  ·  Oxblood','7d2616',.5,.24)
live=finish('07  /  Phase conductor','ff9639',.28,.1,1.6,True)

total=0
def begin(title,loc=(0,0,0),mirror=1):
    global col,vertices,faces,indices,palette,side,base
    col=bpy.data.collections.new('Warden'+title)
    scene.collection.children.link(col)
    base=V(loc)
    col.instance_offset=base
    side=mirror
    vertices,faces,indices,palette=[],[],[],[]

def ring(points):
    n=len(vertices)
    vertices.extend(points)
    return list(range(n,len(vertices)))

def face(loop,mat):
    if mat not in palette: palette.append(mat)
    faces.append(loop)
    indices.append(palette.index(mat))

def sew(a,b,mat):
    for i in range(len(a)):
        face([a[i-1],a[i],b[i],b[i-1]],mat)

def bake():
    global total
    mesh=bpy.data.meshes.new(col.name)
    pts=[(p[0],p[1]*side,p[2]) for p in vertices]
    mesh.from_pydata(pts,[],faces)
    for m in palette: mesh.materials.append(m)
    mesh.polygons.foreach_set('material_index',indices)
    mesh.validate()
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    for f in bm.faces: f.smooth=True
    for e in bm.edges:
        if e.is_manifold: e.smooth=e.calc_face_angle()<.62
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    ob=bpy.data.objects.new(col.name,mesh)
    ob.location=base
    col.objects.link(ob)
    mesh.calc_loop_triangles()
    t=len(mesh.loop_triangles)
    total+=t
    print('%-24s   %6i tris  %i coatings'%(col.name,t,len(palette)))
    assert 0<len(palette)<=9

def band(center,profile,mat,n=64,start=0,end=360,axis=X,lateral=Y):
    """Turn a closed meridian around a spindle, including edged rebates."""
    center=V(center)
    normal=V(axis).normalized()
    u=(V(lateral)-normal*V(lateral).dot(normal)).normalized()
    v=normal.cross(u)
    full=end-start==360
    for i in range(n+(0 if full else 1)):
        t=radians(start+(end-start)*i/n)
        d=u*cos(t)+v*sin(t)
        loop=ring([center+normal*a+d*r for a,r in profile])
        if i: sew(prev,loop,mat)
        else: first=loop
        prev=loop
    if full: sew(prev,first,mat)
    else: face(first,mat); face(prev,mat)

def rim(x,r,w,d,mat,n=64,b=1,c=(0,0,0),a=0,e=360,axis=X):
    b=min(b,d*.45,w*.45)
    l=x-d*.5; h=l+d
    u=r-w*.5; v=u+w
    shape=[(l,u+b),(l+b,u),(h-b,u),(h,u+b),(h,v-b),(h-b,v),(l+b,v),(l,v-b)] if b else [(l,u),(h,u),(h,v),(l,v)]
    band(c,shape,mat,n,a,e,axis)
    
def strut(a,b,r,mat,n=10,tip=None):
    a,b=V(a),V(b)
    d=(b-a).normalized()
    u=d.orthogonal().normalized()
    v=d.cross(u)
    if tip is None: tip=r
    dirs=[u*cos(i*TAU/n)+v*sin(i*TAU/n) for i in range(n)]
    first=ring([a+j*r for j in dirs])
    last=ring([b+j*tip for j in dirs])
    sew(first,last,mat)
    face(first,mat)
    face(last,mat)

def pipe(nodes,thick,mat,n=8,along=X):
    """Swept curve with a parallel transported radial axis."""
    P=list(map(V,nodes))
    u=V(along)
    for i,p in enumerate(P):
        d=(P[min(len(P)-1,i+1)]-P[max(0,i-1)]).normalized()
        if abs(d.dot(u))>.97: u=d.orthogonal().normalized()
        u=(u-d*u.dot(d)).normalized()
        v=d.cross(u)
        r=thick[i] if isinstance(thick,(tuple,list)) else thick
        pts=ring([p+(u*cos(j*TAU/n)+v*sin(j*TAU/n))*r for j in range(n)])
        if i: sew(prev,pts,mat)
        else: face(pts,mat)
        prev=pts
    face(prev,mat)

def cat(path,m=3):
    path=list(map(V,path))
    result=[]
    for i in range(len(path)-1):
        a,b,c,d=path[max(0,i-1)],path[i],path[i+1],path[min(i+2,len(path)-1)]
        for j in range(m):
            t=j/m
            result.append(b+((c-a)+((a*2-b*5+c*4-d)+(b*3-c*3+d-a)*t)*t)*(.5*t))
    return result+[path[-1]]

def shell(sections,mat,bevel=.28):
    """Eight-sided tapered stations in Z. X is depth, Y is width."""
    B=1-bevel
    profile=((-1,-B),(-B,-1),(B,-1),(1,-B),(1,B),(B,1),(-B,1),(-1,B))
    for i,(z,x,y,rx,ry) in enumerate(sections):
        loop=ring([(x+a*rx,y+b*ry,z) for a,b in profile])
        if i: sew(prev,loop,mat)
        else: face(loop,mat)
        prev=loop
    face(prev,mat)

def rail(x,r,theta,dx,dr,dw,mat,skew=0):
    t=radians(theta)
    s=radians(theta+skew)
    y=Y*cos(s)+Z*sin(s)
    z=Z*cos(s)-Y*sin(s)
    p=X*x+(Y*cos(t)+Z*sin(t))*r
    for h in (-1,1):
        loop=ring([p+X*(h*dx*.5)+y*(a*dr*.5)+z*(b*dw*.5) for a,b in ((1,1),(-1,1),(-1,-1),(1,-1))])
        if h==1: sew(first,loop,mat)
        else: first=loop
        face(loop,mat)

def stud(x,r,deg,size=4,mat=edge):
    t=radians(deg)
    p=V((x,r*cos(t),r*sin(t)))
    strut(p-X*.3*size,p+X*.45*size,size*1.44,seal,10)
    strut(p-X*.7*size,p+X*.45*size,size,mat,6)
    strut(p-X*.8*size,p-X*.6*size,size*.52,night,6)

def arcwire(x,r,start,end,thick,mat,n=24):
    pipe([(x,r*cos(radians(start+(end-start)*i/n)),r*sin(radians(start+(end-start)*i/n))) for i in range(n+1)],thick,mat,7)

# The four pieces share a spindle. A mantle like a ray's carapace hides
# the bearings and six bundles of copper capillaries feed its gills.
begin('Mantle')
band((0,0,0),[(37,66),(64,40),(258,43),(289,78),(291,112),(268,164),(212,190),(150,204),(93,194),(54,168)],night,80)
for x,r,w,d,m in [(39,175,33,31,seal),(22,166,26,18,steel),(16,154,9,22,gold),(13,164,4,5,edge),(65,188,18,9,gold),(90,192,19,26,seal),(154,209,14,13,steel),(202,201,14,19,night),(247,175,17,24,steel),(292,110,15,22,seal)]:
    rim(x,r,w,d,m,72,1.85)
for i in range(48):
    t=i*7.5
    rail(128,200,t,69,13,11,steel if i%4 else gold,12)
    if i%4==0:
        rail(128,213,t,88,13,15,night)
        rail(98,220,t,15,4,16,oxide)
for s in (-1,1):
    # Wide brows slope towards a swept-back split keel.
    def half(points,mat):
        shell([(z,x,y*s,w,h) for z,x,y,w,h in points],mat)
    half([(-177,137,114,34,21),(-137,125,163,71,38),(-58,110,192,95,53),(46,106,192,126,74),(116,119,163,132,92),(184,140,132,129,104),(218,160,105,113,92),(251,192,79,100,60),(290,221,53,65,36),(351,307,28,11,9)],steel)
    half([(32,14,210,12,28),(76,-4,205,25,49),(137,-9,173,40,64),(186,11,131,43,77),(214,31,100,46,68),(244,72,75,51,53),(263,110,65,36,38),(274,137,59,12,14)],ivory)
    half([(110,-38,183,11,33),(142,-45,165,15,39),(186,-25,125,16,51),(218,-1,80,15,28),(237,36,53,8,16)],steel)
    half([(82,-20,243,11,6),(141,-29,220,19,12),(193,-4,170,16,12),(222,23,135,12,8),(252,83,100,11,7)],gold)
    # Dorsal fins cut a forked negative space above the main aperture.
    half([(104,151,173,51,47),(181,162,185,71,40),(240,151,197,61,33),(312,126,206,35,21),(388,93,199,12,9),(417,68,185,1,2)],night)
    half([(150,93,173,23,25),(180,84,184,26,29),(226,82,204,18,27),(313,92,206,11,16),(383,81,196,5,4)],ivory)
    half([(164,174,198,16,30),(245,200,195,12,22),(312,163,205,10,12),(386,108,200,1,4)],gold)
    for j in range(5):
        z=148-j*48
        half([(z-74,62,208,19,24),(z-47,45,214,53,44),(z,12,222,62,49),(z+8,-2,230,28,36)],night)
        half([(z-50,11,227,10,36),(z-9,-47,219,12,47),(z-3,-49,218,8,46)],edge if j==0 else steel)
        half([(z-7,-54,211,9,31),(z-5,-55,215,9,39),(z,-51,217,6,40)],gold)
    for j in range(4):
        p=cat([(192,j*11*s,157),(152,(105+9*j)*s,265+17*j),(63,(176+6*j)*s,193+9*j),(62,(263+6*j)*s,102),(79,(227+10*j)*s,-60),(41,(180+j*12)*s,-120),(73,(101+j*9)*s,-153)],4)
        pipe(p,6.7,seal if j!=2 else gold)
        for i in (2,5,12,16):
            strut(p[i],p[i].lerp(p[i+1],.35),8.6,steel,8)
    # Lower jaw, a pair of mandibles and a braided trailing hose.
    half([(-226,87,116,10,16),(-191,38,143,57,53),(-149,19,185,63,62),(-67,31,209,60,45),(-21,93,209,32,29)],night)
    half([(-201,-59,94,7,9),(-182,-40,142,19,45),(-135,-38,169,31,41),(-77,-45,184,19,37),(-57,-33,191,9,21)],ivory)
    half([(-237,-115,69,1,1),(-204,-91,105,15,18),(-173,-69,145,13,32),(-109,-70,176,11,20),(-95,-67,180,7,14)],gold)
    for j in range(4):
        p=cat([(125,189*s,-85),(70,(203+19*j)*s,-163),(94,(227+23*j)*s,-221),(188,(286+24*j)*s,-235+8*j),(268,(312+9*j)*s,-207),(235,(279+7*j)*s,-135),(171,157*s,-43)],4)
        pipe(p,7 if j%2 else 5,gold if j==0 else seal)
        for i in range(5,23,3):
            strut(p[i],p[i].lerp(p[i+1],.37),8.4,steel,8)
# A broken central keel.
shell([(121,5,0,56,74),(190,8,0,68,62),(241,77,0,108,43),(286,147,0,98,33),(319,238,0,60,26),(358,308,0,23,14),(389,343,0,4,3)],night)
shell([(175,-42,0,24,33),(227,-45,0,21,24),(262,28,0,12,18),(300,133,0,11,10)],gold)
for i in range(9):
    t=70+i*5
    stud(-43,174,t,3)
bake()

begin('Ratchet')
band((0,0,0),[(-16,112),(-24,119),(-22,132),(-5,155),(9,161),(38,149),(42,121),(33,113)],steel,80)
rim(-21,121,10,8,seal,80)
rim(-26,119,3,5,gold,80)
rim(-17,155,5,14,night,80)
for i in range(16):
    t=i*22.5
    band((0,0,0),[(-33,127),(-37,136),(-35,156),(-26,164),(-16,165),(6,151),(2,129)],ivory if i%4==0 else steel,6,t+1,t+21.5)
    rim(-36,141,13,7,seal,5,1,a=t+3,e=t+20)
    rim(-40,141,6,3,live if i%4==0 else gold,5,.6,a=t+4,e=t+15)
    for k in (3,19):
        stud(-35,154,t+k,2.9)
    for k in range(3):
        rail(-29,163,t+6+4.5*k,9,13,5,night,12)
bake()

begin('Iris')
band((0,0,0),[(-24,46),(-39,78),(-36,98),(-31,104),(10,120),(35,91),(42,35),(14,22)],seal,72)
rim(-34,104,15,12,night,72,2)
rim(-41,107,3,3,edge,72)
rim(-43,99,6,4,gold,72)
rim(-42,91,7,6,live,72)
for i in range(18):
    t=i*20
    band((0,0,0),[(-43,101),(-47,105),(-46,112),(-37,115),(-35,105)],night if i%3 else gold,4,t+1,t+19)
    rail(-47,109,t+10,4,5,11,edge)
bake()

begin('Shutter',(0,84,0))
# Overlapping crescent leaves on a parallax track.
for i in range(12):
    d=i/11.
    t=radians(-9+44*d)
    u=Y*cos(t)+Z*sin(t)
    a=22+56*d
    b=103-11*d
    x=-55+9*d
    loop=ring([u*r+X*(x+s)-Y*84 for r,s in [(a,1),(a+3,-2),(b-3,-2),(b,1),(b,5),(a,6)]])
    if i: sew(prev,loop,night if i<10 else steel)
    else: face(loop,night)
    prev=loop
face(prev,steel)
pipe([V((-58+8*i/9,(25+6*i)*cos(radians(-9+4*i))-84,(25+6*i)*sin(radians(-9+4*i)))) for i in range(10)],1.65,gold)
bake()

# A common pivot carries a vertebral leading edge and a separate fan.
# Left/right meshes are baked separately so reflection never reverses culling.
for s,name in ((1,'R'),(-1,'L')):
    begin('Wing'+name,(62,296*s,35),s)
    shell([(-190,77,-12,4,8),(-151,65,-11,28,22),(-73,36,0,39,44),(61,23,0,54,57),(131,23,0,62,56),(233,31,2,59,54),(328,38,5,49,57),(410,60,36,27,42),(497,95,79,14,27),(556,114,123,4,6)],night)
    # Elegant outboard sweep and concertina copper vents.
    shell([(17,42,36,21,19),(78,32,66,40,34),(194,31,77,46,43),(274,46,110,39,35),(366,69,191,24,29),(418,98,261,5,13)],steel)
    shell([(71,-17,47,17,11),(131,-21,69,17,22),(193,-25,70,17,29),(278,0,101,17,24),(343,34,163,12,12),(390,69,225,4,7)],ivory)
    shell([(120,-37,61,7,5),(191,-38,64,9,8),(267,-16,97,7,8),(338,19,157,3,4)],gold)
    for j in range(9):
        z=115+17*j
        x=-21+max(0,j-4)*4
        y=80+j*5
        shell([(z-35,x+34,y,9,24),(z-8,x,y+21,17,21),(z,x-9,y+27,9,12)],night)
        shell([(z-6,x-12,y+25,6,12),(z,x-20,y+30,4,12)],edge if j%3==0 else gold)
    # Recessed indicator track. The live eight armor cells fit inside it.
    shell([(28,-17,0,28,41),(77,-33,0,27,55),(237,-26,0,36,48),(292,-18,0,28,45),(345,-6,8,21,41),(422,39,29,10,26),(514,80,99,2,5)],ivory)
    shell([(52,-57,0,12,27),(79,-56,0,17,32),(269,-56,0,17,32),(311,-44,6,10,27),(340,-29,11,3,14)],steel)
    shell([(64,-73,0,2,23),(73,-74,0,4,25),(271,-74,0,4,25),(286,-69,0,2,20)],seal)
    for k in (-1,1):
        strut((-75,26*k,83),(-75,26*k,274),2.5,gold)
        for j in range(9):
            p=V((-78,29*k,76+24*j))
            strut(p-X*2,p+X*10,3.4,edge,6)
    shell([(283,-46,15,12,19),(369,-8,20,19,30),(451,39,53,16,27),(527,87,100,6,15),(596,161,195,1,2)],steel)
    shell([(338,-32,22,9,7),(380,-12,23,10,16),(447,21,47,8,15),(530,83,106,5,12),(583,149,174,1,2)],gold)
    shell([(337,-45,22,3,3),(379,-24,23,5,6),(447,12,49,5,7),(505,57,82,2,4)],live)
    # Counterweight projects below each hinge.
    shell([(-221,35,1,4,4),(-178,0,-22,21,22),(-91,-26,-21,38,39),(-34,-5,-11,27,42),(28,20,-7,21,30)],steel)
    shell([(-189,8,-24,8,9),(-170,-21,-23,8,17),(-100,-52,-29,16,24),(-62,-39,-21,19,31),(-31,-23,-6,6,16)],ivory)
    for j in range(3):
        p=cat([(8+16*j,9,-24),(7+9*j,-81,-17),(3+9*j,-87,62),(18+4*j,-74,196),(46+3*j,-66,311),(67+6*j,-20,384),(73+6*j,59,413)])
        pipe(p,7,gold if not j else seal,9)
        for i in range(2,len(p)-1,3):
            strut(p[i],p[i].lerp(p[i+1],.27),10,steel,9)
    # Ceramic inlay, oxidised chips and colored witness marks.
    for j in range(13):
        z=98+13*j
        y=34+5*sin(j*17)
        strut((-46,y,z),(-33,y+8,z+6),1.8,oxide if j%3 else red,5)
    bake()
    begin('Fan'+name,(100,365*s,102),s)
    for j in range(4):
        y=16+j*18; h=360-j*51; reach=181+j*38
        shell([(-44,0,y,14,10),(0,-11,y,28,18),(h*.35,-2,y+29,37,26),(h*.72,23,y+reach*.43,22,35),(h*.94,62,y+reach*.78,9,23),(h,81,reach+y,1,4)],night)
        shell([(7,-8,y,16,13),(h*.35,-29,y+30,22,21),(h*.68,-1,y+reach*.4,18,32),(h*.89,40,y+reach*.71,8,24),(h*.985,71,y+reach*.954,1,6)],ivory if j==0 else steel)
        shell([(h*.23,-47,y+25,3,4),(h*.35,-52,y+30,5,8),(h*.68,-20,y+reach*.4,5,11),(h*.88,30,y+reach*.7,3,5)],seal)
        shell([(h*.42,-48,y+43,4,4),(h*.59,-31,y+reach*.33,4,4),(h*.76,0,y+reach*.52,3,3)],gold if j%2 else live)
        for k in range(4):
            z=24+k*17
            shell([(z,-27,y+3,12,12),(z+12,-44,y+10,10,21)],gold if k%2 else night)
    for j in range(3):
        n=j*7
        p=cat([(93,58,-29),(47,160,-7+n),(40,263,19+n),(58,336,87+n*2),(88,413,116+n*3),(163,453,93+n*2)],3)
        pipe(p,[6.2-5.6*i/(len(p)-1) for i in range(len(p))],gold if not j else steel,8)
    bake()

begin('Bearing',(62,-296,35))
strut((-83,0,0),(57,0,0),67,night,48)
for x,r,w,d,m in [(-40,71,16,36,steel),(-76,67,17,19,seal),(-85,65,7,8,edge),(-88,54,13,13,gold),(-94,46,9,8,live),(-94,27,27,19,steel),(-102,21,11,13,seal),(-95,13,17,7,gold)]:
    rim(x,r,w,d,m,36,1.7)
for i in range(12):
    a=i*30
    stud(-93,56,a,3.5)
    rail(-78,68,a+15,21,10,11,steel)
bake()

begin('Actuator',(90,0,-126))
# Tangent direction is +X. Both ends are pivoted in-engine.
for x0,x1,r,mat in [(0,100,5,edge),(7,57,8,seal),(12,48,9,gold),(17,44,10,steel),(1,6,10,night),(90,99,9,steel),(52,57,9.1,gold)]:
    strut((x0,0,0),(x1,0,0),r,mat,15)
for i in range(5):
    rim(21+i*4,10,3,2,night,14,0)
pipe([(2,0,3),(19,0,19),(38,0,24),(47,0,24),(63,0,14),(74,0,6)],1.6,seal,7,Y)
bake()

# The annular tidal gauge. Its ebonite bolts break the circle in silhouette.
begin('Tidewheel',(513,0,97))
band((0,0,0),[(-58,537),(-47,520),(21,520),(48,548),(62,583),(33,625),(-31,625),(-63,599)],night,120)
for x,r,w,d,m in [(-49,557,38,37,seal),(-53,518,12,14,gold),(-65,591,15,19,steel),(-67,550,8,7,edge),(-59,576,6,5,gold),(-18,632,22,39,steel)]:
    rim(x,r,w,d,m,120,1.75)
for i in range(30):
    t=i*12
    rim(-59,581,65,23,night if i%3 else steel,4,6,a=t+.3,e=t+11.7)
    rim(-69,592,22,9,seal,4,2,a=t+2,e=t+10)
    rim(-72,563,7,6,gold if i%3 else oxide,3,1,a=t+1,e=t+11)
    for j in range(3):
        rail(-76,592,t+2.9+j*2.85,9,11,17,live if i%5==0 else steel)
        rail(-54,538,t+1+j*4,27,41,17,night,17)
    if i%3==0:
        rail(-17,627,t,168,146,72,night)
        rail(-106,612,t,33,132,73,steel)
        rail(-123,618,t,18,113,55,seal)
        rail(-133,628,t,6,53,14,edge)
        rail(-37,689,t,139,24,80,gold)
        stud(-135,581,t,9)
        for j in (-1,1):
            rail(-59,609,t+j*5.5,56,98,19,steel,21*j)
bake()

begin('Undertow',(533,0,97))
rim(0,452,42,37,night,100,5)
rim(-22,448,5,7,oxide,90,1)
rim(-21,474,9,7,gold,90,1)
for j in range(60):
    a=j*6
    rail(-12,486,a,86,56,26,steel if j%3 else gold,23)
    rail(-48,463,a,28,46,17,night,23)
    rail(-67,458,a,11,26,9,edge if j%3 else live,23)
bake()

# Smaller hollow sockets are used for both the crown and the paired hearts.
begin('Rosette',(24,401,86))
band((0,0,0),[(0,69),(-2,97),(26,109),(74,102),(112,77),(123,54),(119,29),(55,4),(18,5)],night,48)
for x,r,w,d,m in [(77,94,16,19,seal),(61,99,12,13,gold),(26,108,11,15,steel),(-1,96,15,18,edge),(-9,83,13,20,seal),(-18,77,3,6,gold)]:
    rim(x,r,w,d,m,48,1.75)
for j in range(12):
    a=j*30
    rim(-9,100,22,33,steel if j%2 else night,4,3,a=a+1,e=a+29)
    rail(58,106,a,44,17,30,steel,27)
    rail(64,114,a,19,6,21,oxide)
    stud(-25,101,a+15,4)
bake()

begin('Quill',(4,512,86))
shell([(-19,17,0,21,19),(-11,8,0,28,25),(7,8,0,26,29),(21,20,0,17,24),(31,41,0,3,8)],night)
shell([(-17,-21,0,4,14),(-7,-23,0,9,19),(14,-19,0,13,21),(24,-8,0,4,17)],steel)
shell([(-9,-33,0,2,11),(9,-34,0,3,17),(15,-30,0,3,15)],seal)
bake()

begin('Splinter',(100,500,-150))
shell([(-19,9,-16,10,11),(-12,2,-4,17,18),(2,0,5,21,29),(16,-3,0,27,28),(23,-11,7,9,14)],night)
shell([(-23,-11,-18,4,7),(1,-22,1,7,21),(18,-27,4,4,21),(22,-31,19,2,4)],steel)
strut((-31,0,-8),(-33,1,24),4,gold,8)
bake()

# A small turntable stage for inspecting the engineering assembly.
def look(obj,target):
    obj.rotation_euler=(V(target)-obj.location).to_track_quat('-Z','Y').to_euler()
cam=bpy.data.cameras.new('Survey')
cam.clip_end=16000
cam.clip_start=8
cam.lens=60
obj=bpy.data.objects.new('Survey',cam)
scene.collection.objects.link(obj)
obj.location=(-3420,481,310)
look(obj,(100,0,98))
scene.camera=obj
for i,(p,color,strength,diameter) in enumerate([
    ((-1090,670,1150),(1,.86,.7),30e6,760),
    ((-1310,-524,50),(.49,.65,.83),16e6,790),
    ((270,-164,1060),(.35,.88,1),39e6,570),
    ((300,610,131),(1,.35,.15),9e6,400)]):
    data=bpy.data.lights.new('Soft box',type='AREA')
    data.energy=strength
    data.color=color
    data.shape='DISK'
    data.size=diameter
    ob=bpy.data.objects.new('Soft box',data)
    ob.location=p
    look(ob,(0,0,0))
    scene.collection.objects.link(ob)
scene.world=bpy.data.worlds.new('Dry dock')
scene.world.color=(.012,.025,.043)
scene.render.resolution_x=1760
scene.render.resolution_y=1276
scene.render.resolution_percentage=100
scene.render.engine='CYCLES'
scene.cycles.samples=12
scene.cycles.use_denoising=True
scene.cycles.max_bounces=3
scene.view_settings.view_transform='AgX'
for scr in bpy.data.screens:
    for area in scr.areas:
        if area.type=='VIEW_3D':
            space=area.spaces.active
            space.overlay.show_overlays=False
            space.clip_start=1
            space.clip_end=28000
            space.region_3d.view_perspective='CAMERA'
            space.region_3d.view_distance=2630
            space.shading.color_type='MATERIAL'
            space.shading.show_cavity=True
print('Leviathan tri budget',total)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(os.path.dirname(__file__),'Leviathan.blend'),compress=True)

