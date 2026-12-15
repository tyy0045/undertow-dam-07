import math, random
from math import pi, sin, cos, radians, tau
from pathlib import Path
from collections import defaultdict
import bpy, bmesh
from mathutils import Vector as V, Matrix as M

bpy.ops.wm.read_factory_settings(use_empty=True)
context = bpy.context
scene = context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=0.01
scene.unit_settings.length_unit='CENTIMETERS'
context.preferences.filepaths.save_version=0
rng = random.Random(704)
X,Y,Z = V((1,0,0)),V((0,1,0)),V((0,0,1))
I = M.Identity(3)
rx=lambda d: M.Rotation(radians(d),3,'X')
ry=lambda d: M.Rotation(radians(d),3,'Y')
rz=lambda d: M.Rotation(radians(d),3,'Z')
TAU=tau
sides=(-1,1)

def enamel(title,col,rough,metal,glow=0,signal=False):
    a=bpy.data.materials.new(title)
    def lin(c):
        v=c/255
        return v/12.92 if v < .04045 else ((v+.055)/1.055)**2.4
    a.diffuse_color=(*[lin(col>>i&255) for i in (16,8,0)],1)
    a.roughness=rough
    a.metallic=metal
    a['glow']=glow
    if signal: a['signal']=True
    a.use_nodes=True
    bsdf=a.node_tree.nodes.get("Principled BSDF")
    for prop,value in [('Base Color',a.diffuse_color),('Metallic',metal),('Roughness',rough),('Emission Color',a.diffuse_color),('Emission Strength',glow)]:
        bsdf.inputs[prop].default_value=value
    return a

rubber = enamel('NBR • soot',0x101C22,.75,.09)
steel = enamel('Pickled blue steel',0x304654,.43,.52)
paint = enamel('Baked enamel • petroleum',0x406879,.40,.36)
edge = enamel('Machined nickel',0x98B0B6,.32,.69)
chalk = enamel('Warm porcelain',0xE6E2CD,.45,.17)
rust = enamel('Annealed copper',0xB0633F,.46,.5)
saffron = enamel('Saffron paint',0xF19E32,.47,.32)
wear = enamel('Flaked primer',0x734638,.78,.23)
light = enamel('Frosted glass',0xC6F4FF,.31,.14,1.55)
bulb = enamel('Wolfram lamp',0xFFD498,.24,.09,1.45)
caution = enamel('Industrial red',0xC44B2B,.58,.16)
hue = enamel('Insulated panels',0x295770,.55,.26,0,True)
signal = enamel('Live line',0xFFA652,.27,.08,1.6,True)
enclosure = enamel('Enamel • putty',0xABB8B7,.58,.18)
deck = enamel('Parkerised steel',0x4C6574,.58,.44)
stone = enamel('Quartz tile',0x9FAEB0,.65,.14)

def module(name,location):
    global col,offset,g
    col=bpy.data.collections.new('Station'+name)
    scene.collection.children.link(col)
    offset=V(location)
    col.instance_offset=offset
    g=defaultdict(lambda: ([],[]))

def finish():
    subtotal=0
    for m,(v,f) in g.items():
        mesh=bpy.data.meshes.new(col.name+' / '+m.name)
        mesh.from_pydata(v,[],f)
        mesh.validate(verbose=False)
        mesh.materials.append(m)
        mesh.update()
        # Harden planar faces. Preserve the continuous sweep around bends.
        mesh.set_sharp_from_angle(angle=radians(39))
        mesh.shade_smooth()
        ob=bpy.data.objects.new(mesh.name,mesh)
        col.objects.link(ob)
        ob.location=offset
        wm=ob.modifiers.new('Face weighted chamfers','WEIGHTED_NORMAL')
        wm.keep_sharp=True
        wm.weight=42
        subtotal+=sum(len(poly)-2 for poly in f)
    print(col.name,len(g),'alloys',subtotal,'triangles',flush=True)

def add(m,verts,faces):
    v,f=g[m]
    n=len(v)
    v.extend(verts)
    f.extend(tuple(n+i for i in face) for face in faces)

def transformed(m,v,f,p,r=I):
    sign=r.determinant()<0
    add(m,[V(p)+r@V(pt) for pt in v],[tuple(reversed(a)) for a in f] if sign else f)

cache={}
def box(m,p,dim,b=0,r=I):
    key=(*dim,b)
    if key not in cache:
        bm=bmesh.new()
        bmesh.ops.create_cube(bm,size=1)
        for vt in bm.verts: vt.co=V(tuple(c*d for c,d in zip(vt.co,dim)))
        if b:
            bmesh.ops.bevel(bm,geom=list(bm.edges),offset=min(b,min(dim)*.44),segments=2 if b>1 else 1,profile=.5,affect='EDGES')
        bm.verts.index_update()
        cache[key]=([v.co.copy() for v in bm.verts],[tuple(v.index for v in face.verts) for face in bm.faces])
        bm.free()
    transformed(m,*cache[key],p,r)

def skin(m,rows,wrap=True,cap=False):
    n=len(rows[0]); h=len(rows)
    faces=[]
    for k in range(h-1):
        for j in range(n if wrap else n-1):
            a,b=k*n+j,k*n+(j+1)%n
            faces.append((a,b,b+n,a+n))
    if cap:
        faces.extend((list(reversed(range(n))),list(range((h-1)*n,h*n))))
    add(m,[v for row in rows for v in row],faces)

# Revolved parts, specified back to front in axial section. Local x is the shaft.
def revolve(m,p,profile,n=48,r=I,cap=False,arc=360,phase=0):
    full=arc==360
    axes=[r@(Y*cos(radians(phase+arc*j/n))+Z*sin(radians(phase+arc*j/n))) for j in range(n+(not full))]
    skin(m,[[V(p)+r@(X*x)+axis*d for axis in axes] for x,d in profile],full,cap)

def disc(m,p,d,length,n=36,b=.5,r=I):
    h=length*.5; q=min(b,h*.6,d*.4)
    revolve(m,p,[(-h,d-q),(-h+q,d),(h-q,d),(h,d-q)] if q else [(-h,d),(h,d)],n,r,True)
def ring(m,p,d,w,h,n=64,r=I,b=.7,arc=360,phase=0):
    a=d-w; h/=2; q=min(h*.6,b,w*.33)
    profile=[(-h,a+q),(-h,d-q),(-h+q,d),(h-q,d),(h,d-q),(h,a+q),(h-q,a),(-h+q,a),(-h,a+q)]
    revolve(m,p,profile,n,r,False,arc,phase)
def pipe(m,pts,d,n=10,bend=0):
    pts=list(map(V,pts))
    path=[pts[0]]
    for a,b,c in zip(pts,pts[1:],pts[2:]):
        if bend:
            d0,d1=a-b,c-b
            radius=min(bend,.46*d0.length,.46*d1.length)
            u,v=b+d0.normalized()*radius,b+d1.normalized()*radius
            for j in range(6):
                t=j/5
                path.append(u.lerp(b,t).lerp(b.lerp(v,t),t))
        else: path.append(b)
    path.append(pts[-1])
    rows=[]
    h=(path[1]-path[0]).orthogonal().normalized()
    for i,p in enumerate(path):
        axis=(path[min(len(path)-1,i+1)]-path[max(0,i-1)]).normalized()
        h=(h-axis*h.dot(axis)).normalized()
        v=axis.cross(h)
        rows.append([p+d*(h*cos(j*tau/n)+v*sin(j*tau/n)) for j in range(n)])
    skin(m,rows,True,True)
def bolt(p,size=2,r=I):
    disc(rubber,p,size*1.39,size*.50,10,0,r)
    disc(edge,V(p)-r@X*(size*.45),size,size*.94,6,size*.14,r)
def halo(m,p,rad,n,fn):
    for j in range(n):
        R=rx(j*360/n)
        fn(m,V(p)+R@Y*rad,R,j)

def label(m,p,body,size,orient=I):
    # In the engine a viewer looking along +X sees +Y on the right.
    cv=bpy.data.curves.new('Mark','FONT')
    cv.body=body
    cv.size=size
    cv.resolution_u=3
    cv.align_x='CENTER'; cv.align_y='CENTER'
    temp=bpy.data.objects.new('Stencil',cv)
    col.objects.link(temp)
    src=bpy.data.meshes.new_from_object(temp.evaluated_get(context.evaluated_depsgraph_get()))
    transformed(m,[a.co for a in src.vertices],[tuple(a.vertices) for a in src.polygons],p,orient@M((Y,Z,-X)).transposed())
    bpy.data.objects.remove(temp,do_unlink=True)
    bpy.data.meshes.remove(src)
    bpy.data.curves.remove(cv)
def chips(m,p,width,height,n):
    p=V(p)
    for j in range(n):
        a=p+Y*rng.uniform(-width/2,width/2)+Z*rng.uniform(-height/2,height/2)
        l=rng.uniform(2,7)
        add(m,[a,a+Z*rng.uniform(.1,.96),a+Y*l+Z*rng.uniform(-1,1)],[(0,1,2)])
