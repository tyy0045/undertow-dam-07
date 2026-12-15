"""Export the transforms of placed kit parts to the UE runtime.
blender -b --factory-startup --python-exit-code 1 -P Art/Layouts/export_layouts.py -- --stage C1A --force
"""
from pathlib import Path
import bpy, sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from layout_common import *

def delta(a,b):
    return max(abs(x-y) for row1,row2 in zip(a,b) for x,y in zip(row1,row2))

def export_row(ob):
    row=ob['SourceRow'].split(',')
    name,pos,rot,scale,rgb,glow,surface=read(row)
    # Blender's matrix is single precision. Preserve the original UE digits
    # on unedited axes instead of accumulating drift over repeated saves.
    matrix=ob.matrix_world
    x,q,d=matrix.decompose()
    if delta(matrix,Matrix.LocRotScale(x,q,d))>max(1e-4,1e-5*max(abs(n) for n in d)):
        raise ValueError(f'{ob.name}: sheared transform cannot be stored in UE')
    if tuple(pos)!=tuple(x): row[1:4]=[f'{n:.6f}' for n in x]
    source=Matrix.LocRotScale(pos,rot,scale)
    # Discard the translation component for this comparison.
    if delta(matrix.to_3x3(),source.to_3x3())>max(1.e-6,2.e-6*max(abs(n) for n in scale)):
        row[4:8]=[f'{n:.9f}' for n in q.normalized()]
        row[8:11]=[f'{n:.8f}' for n in d]
    if name!=ob['Part']:
        raise ValueError(f'{ob.name}: duplicate an existing kit object to change its type')
    if rgb!=ob['RGB']: row[11]=str(int(ob['RGB']))
    if abs(glow-ob['Glow'])>1e-6: row[12]=f"{ob['Glow']:.4f}"
    if surface!=ob['Surface']: row[13]=str(int(ob['Surface']))
    read(row)
    return ','.join(row)

def collect(stage):
    src=SCENES/(stage+'.blend')
    bpy.ops.wm.open_mainfile(filepath=str(src),load_ui=False,use_scripts=False)
    s=bpy.context.scene
    if s.get('Stage')!=stage or s.get('LayoutFormat')!=1:
        raise ValueError('Unexpected scene '+s.name)
    bpy.context.view_layer.update()
    objs=sorted((ob for ob in s.objects if 'Part' in ob),key=lambda ob:(ob['Row'],ob.name))
    if not objs: raise ValueError('Cannot export an empty room')
    data=''.join(export_row(ob)+'\n' for ob in objs)
    print('UT_LAYOUT_EXPORTED',stage,len(objs),'parts',flush=True)
    return data

if __name__=='__main__':
    a=args()
    OUTPUT.mkdir(exist_ok=True,parents=True)
    pending={}
    for stage in a.stage:
        output=OUTPUT/(stage+'.csv')
        if output.exists() and not a.force:
            print('UT_LAYOUT_KEEP',output,'already exists. Use --force to publish edits.',flush=True)
            continue
        pending[output]=collect(stage)
    # Validate every requested room before replacing any file.
    for output,payload in pending.items():
        if a.force:
            temp=output.with_suffix('.csv.partial')
            with temp.open('x',encoding='utf-8',newline='') as f: f.write(payload)
            temp.replace(output)
        else:
            with output.open('x',encoding='utf-8',newline='') as f: f.write(payload)
