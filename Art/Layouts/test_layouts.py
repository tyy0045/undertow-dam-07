"""Read-only fidelity and movement test. Run with the same Blender CLI as the exporter."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from export_layouts import collect, export_row
from layout_common import *
import bpy
from mathutils import Euler

def verify(stage):
    lines=collect(stage).splitlines()
    survey=(STAGES/(stage+'.csv')).read_text(encoding='utf-8-sig').splitlines()
    published=(OUTPUT/(stage+'.csv')).read_text(encoding='utf-8-sig').splitlines()
    if lines!=published: raise AssertionError(f'{stage}: changes in blender have not been published')
    if lines!=survey: print(stage,'DIFFERS_FROM_INITIAL_SURVEY')
    parts=[o for o in bpy.context.scene.objects if 'Part' in o]
    def sample(o):
        name,x,q,sc,rgb,glow,kind=read(export_row(o).split(','))
        if name in STOCK_IDS:
            assert o.type=='MESH' and len(o.data.vertices)>0
            assert o.active_material
            if kind==0: assert all(abs(a-b)<1e-4 for a,b in zip(o.active_material.diffuse_color,components(rgb)))
        else:
            assert o.instance_collection and o.instance_collection.all_objects
    for ob in parts: sample(ob)
    # Do not commit these changes. Deliberately move both a primitive and a
    # collection instance, then exercise the exact code used when publishing.
    for stock in (True,False):
        ob=next(o for o in parts if (o['Part'] in STOCK_IDS)==stock)
        ob.location=(8.75,-876.1,42)
        ob.rotation_quaternion=Euler((.313,-.71,.114)).to_quaternion()
        ob.scale=(.71,4.04,.19)
        ob['RGB']=0xC95319; ob['Glow']=1.47; ob['Surface']=1
        bpy.context.view_layer.update()
        _,x,q,sc,rgb,glow,k=read(export_row(ob).split(','))
        assert (x-ob.location).length<1e-4 and abs(abs(q.dot(ob.rotation_quaternion))-1)<1e-6
        assert (sc-ob.scale).length<1e-4 and rgb==0xC95319 and abs(glow-1.47)<1.e-5 and k==1
    print('UT_LAYOUT_ROUNDTRIP',stage,len(parts),'kit, stock, quaternion, finish PASS',flush=True)
    return len(parts)

if __name__=='__main__':
    print('UT_LAYOUT_OK',sum(verify(stage) for stage in args().stage))
