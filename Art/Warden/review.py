"""Create an artist-facing rig for reviewing the UE hinge travel offline.
blender -b Art/Warden/Leviathan.blend -P Art/Warden/review.py
The nested review file is excluded from the runtime importer on purpose.
"""
from pathlib import Path
import bpy, math
from mathutils import Vector
from math import sin, cos, pi, radians
D=Path(__file__).resolve().parent
exec((D/'dry_dock.py').read_text(encoding='utf8'))
scene.name='VII    /    The tidekeeper'
scene.frame_start=1
scene.frame_end=192
scene.render.fps=24
scene.render.resolution_percentage=75
for mark,frame in [('Idle',1),('Port contact',49),('Shut',97),('Starboard contact',145)]:
    scene.timeline_markers.new(mark,frame=frame)
def control(name,pt,parent=None):
    o=bpy.data.objects.new(name,None)
    scene.collection.objects.link(o)
    o.empty_display_type='ARROWS'
    o.empty_display_size=96
    o.location=pt
    o.parent=parent
    return o
def attach(o,p):
    bpy.context.view_layer.update()
    xf=o.matrix_world.copy()
    o.parent=p
    o.matrix_world=xf
    return o
def key(o,f,channels=('location','rotation_euler')):
    for ch in channels:
        o.keyframe_insert(data_path=ch,frame=f)

head=control('01    Mantle',(0,0,0))
spindle=control('02    Aperture',(0,0,0),head)
ratchet=control('03    Ring',(0,0,0),head)
for name in ('Mantle','Iris'): attach(find(name),head)
attach(find('Ratchet'),ratchet)
attach(find('Undertow'),head)
shutters=[]
for o in list(scene.objects):
    if o.name.startswith('WardenShutter'):
        attach(o,spindle)
        shutters.append((o,o.location.copy(),o.rotation_euler.x))
    if o.name.startswith(('Status','Pupil')) and abs(o.location.y)<60: attach(o,head)
rig=[]
for sign,letter in ((1,'R'),(-1,'L')):
    zero=Vector((62,296*sign,35))
    joint=control('04    Hinge  /  '+letter,zero,head)
    flap=control('05    Fan  /  '+letter,(31,66*sign,52),joint)
    attach(find('Wing'+letter),joint)
    attach(find('Fan'+letter),flap)
    for ob in scene.objects:
        if ob.name.startswith(('WardenBearing','Status')) and sign*ob.location.y>170:
            attach(ob,joint)
    rig.append((joint,flap,sign,zero))

for frame in range(1,194,3):
    t=(frame-1)*2*pi/192
    active=sin(t)**4
    tint=(1-active*.81,.28+active*.51,.064+.936*active,1)
    lamp.diffuse_color=tint
    lamp.keyframe_insert(data_path='diffuse_color',frame=frame)
    for socket in ('Base Color','Emission Color'):
        input_socket=lamp.node_tree.nodes.get('Principled BSDF').inputs[socket]
        input_socket.default_value=tint
        input_socket.keyframe_insert(data_path='default_value',frame=frame)
    head.location.z=9*sin(t*2)
    head.rotation_euler.y=radians(-3-3*sin(2*t))
    spindle.rotation_euler.x=.82*sin(t)
    ratchet.rotation_euler.x=-2.3*sin(t)
    for ob in (head,spindle,ratchet): key(ob,frame)
    for ob,rest,angle in shutters:
        ob.location=rest*(1+.72*active)
        ob.rotation_euler.x=angle-.51*active
        key(ob,frame)
    for joint,flap,sign,zero in rig:
        v=max(sign*sin(t),0)**3
        joint.location=zero+Vector((0,sign*v*56,v*17))
        joint.rotation_euler.x=radians(-sign*(v*34+3*sin(2*t+sign)))
        flap.rotation_euler.x=radians(-sign*(7*sin(3*t)+14*v))
        key(joint,frame)
        key(flap,frame)
    wheel=find('Tidewheel')
    wheel.rotation_euler.x=.71*sin(t)
    key(wheel,frame)
    track=find('Undertow')
    track.rotation_euler.x=-1.53*sin(t)
    key(track,frame)
scene.frame_set(1)
bpy.context.preferences.filepaths.save_version=0
scene.camera.data.lens=51
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active=head
head.select_set(True)
out=D/'Review'
out.mkdir(exist_ok=True)
bpy.ops.wm.save_as_mainfile(filepath=str(out/'Leviathan_Rig.blend'),compress=True)

