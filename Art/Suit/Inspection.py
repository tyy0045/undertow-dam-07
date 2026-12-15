"""Render an inspection plate of the authored meshes using Cycles."""
import bpy
from math import pi
from mathutils import Vector as V, Euler
from pathlib import Path
root=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(root/'Diver.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
# The physical package stores die cuts in UE's left-handed reading order.
for ob in s.objects:
    if ob.get('ue_reading',False):
        ob.scale.x*=-1
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.017,.032,.047,1)
s.world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.55
s.render.engine='CYCLES'; s.cycles.samples=18
s.cycles.max_bounces=3
s.cycles.use_denoising=True
s.render.resolution_x=1500;s.render.resolution_y=1160;s.render.resolution_percentage=100
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
for ob in list(s.collection.objects):
    if ob.instance_type=='COLLECTION': ob.hide_render=True
for col in list(s.collection.children): s.collection.children.unlink(col)

def instance(name,p=(0,0,0),angle=0,d=(0,0,0),scale=1):
    inst=bpy.data.objects.new('display',None);s.collection.objects.link(inst)
    inst.instance_type='COLLECTION'; inst.instance_collection=bpy.data.collections['Suit'+name]
    inst.rotation_euler=(0,0,angle)
    inst.location=V(p)+inst.rotation_euler.to_matrix()@(inst.instance_collection.instance_offset+V(d))*scale
    inst.scale=(scale,)*3
    return inst
with bpy.data.libraries.load(str(root/'Liner.blend'),link=False) as (src,dst):
    dst.collections=[n for n in src.collections if n.startswith('SuitLiner')]
def suit(p,angle):
    turn=bpy.data.objects.new('Presentation pivot',None)
    turn.location=p
    s.collection.objects.link(turn)
    pieces=set(s.collection.objects)
    def liner(part,at,scale=(1,1,1),rx=0):
        o=instance('Liner'+part)
        turn=Euler((0,0,angle)).to_matrix()
        o.location=V(p)+turn@V(at)
        o.scale=scale;o.rotation_euler=(rx,0,angle)
    liner('Seat',(0,0,95))
    liner('Spine',(0,0,95))
    liner('Cowl',(0,0,145),(1,1,1.32))
    for d in [-1,1]:
        liner('Shoulder',(0,0,143),rx=-d*pi/2)
        for y,z,h,r in [(23,109,34,.82),(26,80,29,.69),(11,51,44,1.06),(11,7,44,.78)]:
            liner('Sleeve',(0,d*y,z),(r,r,h/40))
        for y,z,r in [(23,143,.86),(24.5,109,.69),(26,80,.51),(11,95,1.04),(11,51,.82),(11,7,.67)]:
            liner('Bellows',(0,d*y,z),(r,)*3)
    for name in ['GloveR','GloveL','Dome','Vest','Pack','Rotor','Belt','Arm','Cuff','Leg','Shin','Boot']:
        inst=instance(name,p,angle)
        if name in ['Arm','Cuff','Leg','Shin','Boot']:
            instance(name,p,angle,(0,-inst.instance_collection.instance_offset.y*2,0))
    bpy.context.view_layer.update()
    for ob in set(s.collection.objects)-pieces:
        ob.parent=turn
        ob.matrix_parent_inverse=turn.matrix_world.inverted()
        if ob.instance_collection.name=='SuitRotor':
            ob.keyframe_insert(data_path='rotation_euler',index=0,frame=1)
            ob.rotation_euler.x=pi*6
            ob.keyframe_insert(data_path='rotation_euler',index=0,frame=145)
    turn.keyframe_insert(data_path='rotation_euler',index=2,frame=1)
    turn.rotation_euler.z=2*pi
    turn.keyframe_insert(data_path='rotation_euler',index=2,frame=145)
    s.frame_set(1)
suit((0,79,0),.4)
suit((0,1,0),pi+.45)
for name,p,rot,sc in [('Projector',(0,-66,138),(.1,-.1,-2.1),1.39),('Bottle',(1,-84,59),(0,.25,-.36),1.71)]:
    inst=instance(name,scale=sc)
    inst.location=p
    inst.rotation_euler=rot

def area(name,p,q,w,r,c):
    d=bpy.data.lights.new(name,'AREA'); d.energy=w;d.color=c;d.shape='DISK';d.size=r
    o=bpy.data.objects.new(name,d);s.collection.objects.link(o);o.location=p
    o.rotation_euler=(V(q)-V(p)).to_track_quat('-Z','Y').to_euler()
area('key',(-199,-166,243),(0,0,105),960000,212,(.83,.92,1))
area('strip',(48,-12,234),(0,-4,109),780000,103,(1,.59,.34))
area('door',(-21,233,195),(0,69,109),870000,110,(.23,.69,1))
area('return',(-129,80,67),(0,0,60),260000,96,(.63,.8,1))
bpy.ops.mesh.primitive_plane_add(size=4000,location=(0,0,-.59))
m=bpy.data.materials.new('slate');m.diffuse_color=(.016,.029,.046,1);m.use_nodes=True;m.node_tree.nodes.get('Principled BSDF').inputs['Base Color'].default_value=(.009,.014,.021,1)
bpy.context.object.data.materials.append(m)
cam=bpy.data.cameras.new('inspection');cam.type='ORTHO';cam.ortho_scale=272;cam.clip_end=3000
o=bpy.data.objects.new('review',cam);s.collection.objects.link(o)
o.location=(-412,-9,152)
o.rotation_euler=(V((0,-9,95))-o.location).to_track_quat('-Z','Y').to_euler()
s.camera=o
s.render.fps=24;s.frame_start=1;s.frame_end=144
s.frame_set(1)
for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        view=a.spaces.active
        view.region_3d.view_perspective='CAMERA'
        view.overlay.show_overlays=False
        view.shading.color_type='MATERIAL';view.clip_end=3000
        view.shading.show_cavity=True
review=root/'Review'
review.mkdir(exist_ok=True)
bpy.context.preferences.filepaths.save_version=0
s.render.filepath='//Assembly_'
bpy.ops.wm.save_as_mainfile(filepath=str(review/'Assembly.blend'),compress=True)
s.render.filepath=str(root/'Inspection.png')
bpy.ops.render.render(write_still=True)

