"""Lit assembly check. Units in centimetres, camera looks along Unreal +X.
blender -b --factory-startup -t 8 -P Art/Station/foundry.py
"""
from pathlib import Path
import bpy
from math import radians
from mathutils import Vector as V, Matrix as M, Euler
root=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(root/'Dam07.blend'),load_ui=False,use_scripts=False)
s=bpy.context.scene
for col in list(s.collection.children): s.collection.children.unlink(col)
s.world=bpy.data.worlds.new('Powerhouse')
s.world.use_nodes=True
s.world.node_tree.nodes.get('Background').inputs['Color'].default_value=(.043,.067,.084,1)
s.world.node_tree.nodes.get('Background').inputs['Strength'].default_value=.72
s.render.engine='CYCLES'
s.cycles.samples=14
s.cycles.max_bounces=4
s.cycles.use_denoising=True
s.render.resolution_x=1728
s.render.resolution_y=1050
s.render.resolution_percentage=100
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
def part(name,x,y,z,scale=1,angle=0):
    inst=bpy.data.objects.new(name,None)
    s.collection.objects.link(inst)
    inst.instance_type='COLLECTION'
    inst.instance_collection=bpy.data.collections['Station'+name]
    inst.location=V((x,-y,z))
    if isinstance(scale,(int,float)): scale=(scale,)*3
    # Convert Unreal's +Y-right coordinate convention for the inspection camera.
    inst.scale=V((scale[0],-scale[1],scale[2]))
    inst.rotation_euler=(0,0,-radians(angle))
    return inst
def area(title,p,q,w,span,c):
    d=bpy.data.lights.new(title,'AREA'); d.energy=w;d.color=c;d.shape='DISK';d.size=span
    ob=bpy.data.objects.new(title,d);s.collection.objects.link(ob);ob.location=p
    ob.rotation_euler=(V(q)-V(p)).to_track_quat('-Z','Y').to_euler()
for j in range(-5,6):
    for i in range(-3,2): part('Deck',i*309,j*294,0)
for i in (-1,0,1):
    part('Truss',223,936*i,982)
    part('Truss',-560,936*i,994)
for i in range(-5,6):
    part('Penstock',445,310*i,567,1.13)
part("Stator",216,190,424,.585)
part("Impeller",216,190,424,.585)
part('Transformer',164,950,1,1.22)
part('Fan',293,854,728,1.1)
part('Gate',50,-713,0,1.21)
for j in range(2):
    part('Gauge',27,-348+j*200,0,1.04)
part('Relay',-195,-574,173,1)
part('Scout',-297,-428,652,1.17)
for side in (-1,1):
    part('Rotor',-297,-428+106*side*1.17,656.68,1.17)
part('Steam',-521,575,0,1.2,-25)
part('Steam',-242,739,0,1.39,55)
area('Top',(-187,130,947),(40,-22,180),7778100,500,(.81,.92,1))
area('Amber grille',(-216,1180,468),(73,313,244),18350000,330,(1,.36,.1))
area('Cool edge',(-244,-1180,663),(0,0,242),22610000,270,(.13,.68,1))
area('Key',(-1324,203,638),(0,83,301),9959000,400,(.59,.79,1))
area('Rim',(-341,-632,180),(0,-554,433),1219000,108,(1,.48,.18))
area('Service',(-821,323,77),(-320,378,0),1437000,175,(.22,.65,.98))
cam=bpy.data.cameras.new('Assembly')
cam.lens=36;cam.clip_end=20000;cam.clip_start=1
o=bpy.data.objects.new('Inspection',cam);s.collection.objects.link(o)
o.location=(-1950,616,529)
o.rotation_euler=(V((0,-23,391))-o.location).to_track_quat('-Z','Y').to_euler()
s.camera=o
s.render.filepath=str(root/'Powerhouse.png')
bpy.ops.render.render(write_still=True)

