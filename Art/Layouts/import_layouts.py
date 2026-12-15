"""Unpack the UE survey into self-contained Blender scene files.
blender -b --factory-startup --python-exit-code 1 -P Art/Layouts/import_layouts.py
"""
from pathlib import Path
import sys, bpy, time
sys.path.insert(0,str(Path(__file__).resolve().parent))
from layout_common import *

def build(stage,destination):
    start=time.time()
    with (STAGES/(stage+'.csv')).open('r',encoding='utf-8-sig',newline='') as f:
        rows=[r for r in csv.reader(f) if r]
    if not rows: raise ValueError(f'Empty stage {stage}')
    requested={r[0] for r in rows}
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.name=stage+'  '+VIEWS[stage][0]
    s['Stage']=stage
    s['LayoutFormat']=1
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    s.unit_settings.length_unit='CENTIMETERS'
    bpy.context.preferences.filepaths.save_version=0
    # Keep station kits as packed collection instances so repeated generators
    # remain one editable asset, not thousands of duplicates of every fastener.
    sources={}
    for path in [STOCK,*sorted(STATION.glob('*.blend'))]:
        with bpy.data.libraries.load(str(path),link=False) as (a,b):
            b.collections=[c for c in a.collections if c in requested]
        for c in b.collections:
            if c.name in sources: raise ValueError('Ambiguous kit '+c.name)
            sources[c.name]=c
    missing=requested-set(sources)
    if missing: raise ValueError('Missing models: '+str(sorted(missing)))
    stock={}; stock_collections=[]
    for name in STOCK_IDS:
        if name not in sources: continue
        c=sources[name]
        s.collection.children.link(c)
        stock_collections.append(c)
    graph=bpy.context.evaluated_depsgraph_get()
    for c in stock_collections:
        ob,=list(c.all_objects)
        ev=ob.evaluated_get(graph)
        data=bpy.data.meshes.new_from_object(ev,depsgraph=graph)
        data.transform(Matrix.Translation(-c.instance_offset)@ev.matrix_world)
        data.name=c.name+' / formed'
        stock[c.name]=data
    for c in stock_collections: s.collection.children.unlink(c)
    palette={}
    variants={}
    groups={}
    def group(section):
        if section not in groups:
            c=bpy.data.collections.new(stage+'  •  '+section)
            groups[section]=c
            s.collection.children.link(c)
        return groups[section]
    def finish(rgb,glow,kind,source=None):
        k=rgb,glow,kind,source
        if k not in palette:
            mat=source.copy() if source else bpy.data.materials.new('surface')
            rgba=components(rgb)
            mat.name=f'{("Steel","Water","Rime")[kind]} / {rgb:06X} / {glow:g}'
            mat.diffuse_color=rgba
            if source is None:
                mat.metallic=(.39,.02,.035)[kind]
                mat.roughness=(.49,.19,.24)[kind]
            mat.use_nodes=True
            bs=mat.node_tree.nodes.get('Principled BSDF')
            if bs:
                for attr,value in [('Base Color',rgba),('Emission Color',rgba),('Emission Strength',glow),
                                    ('Roughness',mat.roughness),('Metallic',mat.metallic)]:
                    bs.inputs[attr].default_value=value
            palette[k]=mat
        return palette[k]
    def variant(name,rgb):
        if not rgb: return sources[name]
        if (name,rgb) not in variants:
            original=sources[name]
            if not any(m and m.get('signal') for x in original.all_objects for m in x.data.materials):
                return original
            copy=bpy.data.collections.new(f'{name} / {rgb:06X}')
            copy.instance_offset=original.instance_offset
            for item in original.all_objects:
                obj=item.copy()
                for slot in obj.material_slots:
                    m=slot.material
                    if m and m.get('signal'):
                        slot.link='OBJECT'
                        slot.material=finish(rgb,float(m.get('glow',0)),0,m)
                copy.objects.link(obj)
            variants[name,rgb]=copy
        return variants[name,rgb]

    for idx,row in enumerate(rows):
        name,x,q,d,rgb,glow,kind=read(row)
        real=name not in stock
        title=f'{name} / {idx+1:05}'
        obj=bpy.data.objects.new(title,None if real else stock[name])
        if real:
            obj.instance_type='COLLECTION'
            obj.instance_collection=variant(name,rgb)
            obj.empty_display_type='CUBE'
            obj.empty_display_size=24
        else:
            slot=obj.material_slots[0]
            slot.link='OBJECT'
            slot.material=finish(rgb,glow,kind)
        obj.rotation_mode='QUATERNION'
        obj.location=x; obj.scale=d; obj.rotation_quaternion=q
        obj['Part']=name
        obj['RGB']=rgb; obj['Glow']=glow; obj['Surface']=kind
        obj['Row']=idx+1
        obj['SourceRow']=','.join(row)
        section=('09 医院外景' if x.y>12500 else '01 '+name[7:] if real else
                 '02 水面和冰' if kind else '03 光源和指示' if glow>=.7 else
                 '04 管路' if name=='StockBarrel' else '05 大型结构' if max(d)>6 else
                 '06 地面与走道' if abs(x.z)<114 else '07 附件')
        group(section).objects.link(obj)

    bpy.context.view_layer.update()
    view(s,stage)
    bpy.ops.wm.save_as_mainfile(filepath=str(destination),compress=True,check_existing=False)
    print('UT_LAYOUT_BUILT',stage,len(rows),'instances',len(requested),'models',round(time.time()-start,1),'s',flush=True)

if __name__=='__main__':
    a=args()
    SCENES.mkdir(exist_ok=True,parents=True)
    for stage in a.stage:
        dst=SCENES/(stage+'.blend')
        if dst.exists() and not a.force:
            print('UT_LAYOUT_KEEP',dst,'already exists. Use --force to rebuild.',flush=True)
            continue
        build(stage,dst)
