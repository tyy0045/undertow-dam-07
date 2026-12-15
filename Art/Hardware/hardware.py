"""General stock used for remaining moving assemblies and structural members."""
import bpy,math,os
from pathlib import Path
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.01
mat=bpy.data.materials.new("Galvanised | base")
mat.diffuse_color=(.15,.228,.274,1)
mat.roughness=.39
mat.metallic=.63

def piece(name,loc,width,segments=1):
    ob=bpy.context.object
    c=bpy.data.collections.new(name)
    s.collection.children.link(c)
    for g in list(ob.users_collection): g.objects.unlink(ob)
    c.objects.link(ob)
    ob.location=loc
    c.instance_offset=loc
    ob.name=name
    ob.data.materials.append(mat)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if width:
        b=ob.modifiers.new("Cold rolled edge","BEVEL")
        b.width=width
        b.segments=segments
        b.harden_normals=True
        b.limit_method='ANGLE'
        b.angle_limit=.55
        wt=ob.modifiers.new("Weighted planar faces","WEIGHTED_NORMAL")
        wt.keep_sharp=True
    return ob
bpy.ops.mesh.primitive_cube_add(size=100)
piece('StockPanel',(0,0,0),.59)
bpy.ops.mesh.primitive_cylinder_add(vertices=36,radius=50,depth=100)
o=piece('StockBarrel',(138,0,0),1.05,2)
for f in o.data.polygons: f.use_smooth=len(f.vertices)==4
bpy.ops.mesh.primitive_uv_sphere_add(segments=30,ring_count=18,radius=50)
o=piece('StockDome',(276,0,0),0)
for f in o.data.polygons: f.use_smooth=True
bpy.ops.mesh.primitive_cube_add(size=100)
piece('StockFlush',(0,140,0),0)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('Stock.blend')),compress=True)
