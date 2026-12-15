"""Inspect the assembled gatekeeper without changing the exported rig.
blender -b Art/Warden/Leviathan.blend -P Art/Warden/dry_dock.py -o //DryDock -f 1
"""
import bpy, math
from mathutils import Vector, Matrix
from math import radians

scene=bpy.context.scene
find=lambda title: bpy.data.objects['Warden'+title]
for name in ('Rosette','Splinter','Quill','Actuator'):
    find(name).hide_render=True
    find(name).hide_viewport=True

def link(name,xyz):
    duplicate=find(name).copy()
    duplicate.location=xyz
    scene.collection.objects.link(duplicate)
    return duplicate
link('Bearing',(62,296,35))
for i in range(1,9):
    t=radians(i*40)
    leaf=link('Shutter',(0,84*math.cos(t),84*math.sin(t)))
    leaf.rotation_euler.x=t

lamp=next(m for m in bpy.data.materials if m.get('signal'))
def light(p,extent):
    bpy.ops.mesh.primitive_cube_add(size=1,location=p)
    case=bpy.context.object
    case.name='Status'
    case.dimensions=extent
    case.data.materials.append(lamp)
    return case
for sign,letter in ((1,'R'),(-1,'L')):
    zero=Vector((62,296*sign,35))
    t=Matrix.Translation(zero) @ Matrix.Rotation(radians(-10*sign),4,'X') @ Matrix.Translation(-zero)
    for ob in [find('Wing'+letter),find('Fan'+letter)]+[light(zero+Vector((-81,0,88+24*i)),(5,36,14)) for i in range(8)]:
        ob.matrix_world=t@ob.matrix_world
bpy.ops.mesh.primitive_uv_sphere_add(segments=48,ring_count=24,radius=1,location=(-60,0,0))
eye=bpy.context.object
eye.name='Pupil'
eye.scale=(16,24,24)
eye.data.materials.append(lamp)
light((-77,0,0),(5,7,42))
scene.world.use_nodes=True
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.006,.015,.026,1)
scene.world.node_tree.nodes.get('Background').inputs[1].default_value=.88
scene.view_settings.look='AgX - Medium High Contrast'
scene.camera.data.lens=57
scene.cycles.samples=16

