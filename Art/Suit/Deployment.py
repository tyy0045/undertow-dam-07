"""Build the shield motion study. Nested output stays outside the UE batch.

blender -b --factory-startup -P Art/Suit/Deployment.py
"""
from pathlib import Path
from math import pi, radians
import bpy
from mathutils import Vector as V
root=Path(__file__).resolve().parent
out=root/'Review'
out.mkdir(exist_ok=True)
bpy.ops.wm.open_mainfile(filepath=str(root/'TideWall.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
for ob in list(s.collection.objects):
    if ob.instance_type=='COLLECTION': bpy.data.objects.remove(ob,do_unlink=True)
for col in list(s.collection.children):
    s.collection.children.unlink(col)
def group(name):
    c=bpy.data.collections.new(name); s.collection.children.link(c)
    return c
trucks=group('01 | Moving posts')
rails=group('02 | Sliding tracks')
optic=group('03 | Time lattice')
emitter=group('04 | Paired projectors')
stage=group('05 | Studio')
def asset(part,layer,name):
    o=bpy.data.objects.new(name,None)
    layer.objects.link(o)
    o.instance_type='COLLECTION';o.instance_collection=bpy.data.collections['SuitWall'+part]
    return o
def place(o,p,a=(0,0,0),sc=(1,1,1)):
    o.location=p; o.rotation_euler=a; o.scale=sc
    for k in ['location','rotation_euler','scale']:
        o.keyframe_insert(data_path=k,frame=frame)
def smooth(a,b,v):
    t=max(0,min((v-a)/(b-a),1))
    return t*t*(3-2*t)

walls={d:asset('',trucks,'Pylon') for d in (-1,1)}
halos={d:asset('Halo',trucks,'Latch') for d in (-1,1)}
wings={d:asset('Wing',emitter,'Transmitter') for d in (-1,1)}
beams={(i,j,k):asset('Beam',rails,'Track %d'%i) for i in range(4) for j in [-1,1] for k in [-1,1]}

# Separate optical guides preserve the unobstructed view through the plate.
signal=next(m for m in bpy.data.materials if m.get('signal',0))
grid={}
def wire(n,a,b,r):
    if n not in grid:
        d=bpy.data.curves.new(n,'CURVE')
        d.dimensions='3D';d.bevel_depth=r;d.bevel_resolution=2
        d.materials.append(signal)
        path=d.splines.new('POLY')
        path.points.add(1)
        path.points[0].co=(0,0,0,1);path.points[1].co=(0,0,1,1)
        grid[n]=bpy.data.objects.new(n,d)
        optic.objects.link(grid[n])
    vec=V(b)-V(a)
    place(grid[n],a,vec.to_track_quat('Z','X').to_euler(),(lit,lit,vec.length))

s.render.fps=24;s.frame_start=1;s.frame_end=72
for frame in range(1,73):
    opening=min(1,(frame-1)/28,(72-frame)/18)
    snap=.32+.68*smooth(0,.25,opening)
    h=85*snap
    e1=smooth(.04,.53,opening)
    e2=smooth(.26,.77,opening)
    e3=smooth(.48,1.,opening)
    stroke=[0,e1,e1+e2,e1+e2+e3]
    t=76+44*stroke[-1]
    unfold=smooth(0,.45,opening)
    lit=max(.0001,smooth(.18,.47,opening))
    dist=33*(unfold-1)
    for d in (-1,1):
        angle=0 if d>0 else pi
        place(walls[d],(dist,t*d,95),(angle,0,0),(1,1,snap))
        place(halos[d],(dist-15.3,t*d,95),(radians(d*(frame*2+168*unfold)),0,0),(.6+.4*snap,)*3)
        place(wings[d],(-62,9*d,14),(0,0,radians(d*(113-76*unfold))))
        for z in (-1,1):
            for i in range(4):
                place(beams[i,d,z],(dist-4.3*i,44*d*stroke[i],95+z*h),(angle,0,0))
        for i in range(-2,3):
            wire('Side %d %d'%(d,i),(dist,(t-45)*d,95+24*i*snap),(dist,(t-9)*d,95+24*i*snap),.41)
    u=t-14
    for i in range(-6,7):
        x=i*u/7
        wire('Return %d'%i,(dist,x,95-h+4),(dist,x,95-27*snap),.32)
        if abs(i)>3: wire('High %d'%i,(dist,x,95-27*snap),(dist,x,95+h-4),.32)
    for i in range(2):
        z=95-(27+27*i)*snap
        wire('Datum %d'%i,(dist,-u,z),(dist,u,z),.45)

s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.022,.046,.089,1)
s.world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.72
def area(name,p,q,w,r,c):
    d=bpy.data.lights.new(name,'AREA'); d.energy=w;d.color=c;d.shape='DISK';d.size=r
    o=bpy.data.objects.new(name,d);stage.objects.link(o);o.location=p
    o.rotation_euler=(V(q)-V(p)).to_track_quat('-Z','Y').to_euler()
area('cool',(-214,-181,232),(0,0,108),1410000,210,(.78,.91,1))
area('gold',(54,-30,251),(0,-4,90),1430000,102,(1,.56,.22))
area('blue',(-25,234,182),(0,70,99),972000,129,(.25,.72,1))
area('fill',(-166,104,82),(0,0,79),470000,146,(.67,.83,1))
bpy.ops.mesh.primitive_plane_add(size=2600,location=(0,0,-.11))
m=bpy.data.materials.new('slate');m.diffuse_color=(.016,.029,.046,1);m.use_nodes=True
m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.009,.014,.021,1)
bpy.context.object.data.materials.append(m)
cam=bpy.data.cameras.new('inspection');cam.type='ORTHO';cam.ortho_scale=469;cam.clip_end=3000
o=bpy.data.objects.new('review',cam);stage.objects.link(o)
o.location=(-655,224,261)
o.rotation_euler=(V((-22,0,92))-o.location).to_track_quat('-Z','Y').to_euler()
s.camera=o
s.render.engine='CYCLES';s.cycles.samples=12;s.cycles.max_bounces=3;s.cycles.use_denoising=True
s.render.resolution_x=1570;s.render.resolution_y=930;s.render.resolution_percentage=100
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.frame_set(36)
for name,i in [('Closed',1),('Travel',13),('Locked',29),('Release',54)]:s.timeline_markers.new(name,frame=i)
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        view=a.spaces.active
        view.region_3d.view_perspective='CAMERA'
        view.overlay.show_overlays=False
        view.shading.color_type='MATERIAL';view.clip_end=3000
        view.shading.show_cavity=True
s.render.filepath='//Deployment.png'
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Deployment.blend'),compress=True)
bpy.ops.render.render(write_still=True)

