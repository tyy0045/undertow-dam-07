"""Blender 5.3, evaluated Blender collections -> UE import data. Units in cm."""
from pathlib import Path
from collections import Counter
import bpy, math, struct, sys, json, re
from mathutils import Vector

ROOT=Path(__file__).resolve().parent.parent
DEST=ROOT/'Saved'/'Forge'
DEST.mkdir(parents=True,exist_ok=True)
def surface(m):
    if not m:
        return (0x718999, 148, 63, 0, 0)
    def srgb(c):
        s=c*12.92 if c<.0031308 else 1.055*c**(1./2.4)-.055
        return min(255, max(0,round(255*s)))
    r,g,b=[srgb(v) for v in m.diffuse_color[:3]]
    return ((r<<16)|(g<<8)|b,round(m.roughness*255),round(m.metallic*255),
            max(0,min(2000,round(100*m.get('glow',0.)))), int(bool(m.get('signal',False))))

def export(c):
    assert re.fullmatch('[a-zA-Z][a-zA-Z0-9_]+',c.name), c.name
    graph=bpy.context.evaluated_depsgraph_get()
    pts=bytearray()
    tris=bytearray()
    palette={}
    info={}
    v=f=0
    for obj in c.all_objects:
        if obj.type not in ('MESH','CURVE','FONT','SURFACE') or obj.hide_render: continue
        eo=obj.evaluated_get(graph)
        data=eo.to_mesh()
        if not data or not data.polygons:
            eo.to_mesh_clear()
            continue
        xf=eo.matrix_world.copy()
        xf.translation-=c.instance_offset
        # Blender's visible winding is opposite to UE's with identical coordinates.
        mirror=xf.to_3x3().determinant()<0
        data.transform(xf)
        if mirror: data.flip_normals()
        data.calc_loop_triangles()
        base=v
        vertex=data.vertices
        for p in vertex:
            pts.extend(struct.pack('<3f',*p.co))
        v+=len(vertex)
        uv=data.uv_layers.active.data if data.uv_layers.active else None
        slotidx={}
        norms=data.corner_normals
        # Retain split normals from custom bevel / weighted normal modifiers.
        cache={}
        for t in data.loop_triangles:
            if t.area<1e-7: continue
            mid=t.material_index
            if mid not in slotidx:
                mat=eo.material_slots[mid].material if mid<len(eo.material_slots) else None
                key=surface(mat)
                slotidx[mid]=palette.setdefault(key,len(palette))
                info[mat.name if mat else 'unpainted']=key
            tris.extend(struct.pack('<I',slotidx[mid]))
            coords=t.vertices
            for i in (0,2,1):
                lid=t.loops[i]
                if lid not in cache:
                    idx=coords[i]
                    n=norms[lid].vector
                    u,w=uv[lid].uv if uv else (0.,0.)
                    p=vertex[idx].co
                    if not uv or (u==0. and w==0.):
                        u,w=(p.x+p.z*.471)*.01,(p.y+p.z*.387)*.01
                    cache[lid]=struct.pack('<I5f',base+idx,*n,u,1-w)
                tris.extend(cache[lid])
            f+=1
        eo.to_mesh_clear()
    if not f: return
    out=DEST/(c.name+'.utb')
    binary=b'UTB7'+struct.pack('<III',len(palette),v,f)+b''.join(struct.pack('<5I',*m) for m in palette)+pts+tris
    if not out.exists() or out.read_bytes()!=binary: out.write_bytes(binary)
    print('UT_FORGE',c.name,v,f,len(palette),flush=True)
    return {'part':c.name,'vertices':v,'triangles':f,'materials':info}

files=[Path(x).resolve() for x in sys.argv[sys.argv.index('--')+1:]] if '--' in sys.argv else sorted((ROOT/'Art').glob('*/*.blend'))
for file in files:
    bpy.ops.wm.open_mainfile(filepath=str(file),load_ui=False,use_scripts=False)
    results=[]
    for col in bpy.context.scene.collection.children:
        item=export(col)
        if item: results.append(item)
    assert results, file
    file.with_suffix('.json').write_text(json.dumps(results,indent=2,ensure_ascii=False),encoding='utf8')
