"""Common exchange rules for Dam 07. Blender 5.3 and Python 3.13+."""
from pathlib import Path
import sys, csv, math, argparse, re
from mathutils import Vector, Quaternion, Matrix

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
STAGES=ROOT/'Saved'/'Stages'
SCENES=HERE/'Scenes'
OUTPUT=ROOT/'Content'/'Undertow'/'Layouts'
STOCK=ROOT/'Art'/'Hardware'/'Stock.blend'
STATION=ROOT/'Art'/'Station'
# Track camera composition, independent from the running UE camera.
VIEWS={
'C1A':('配电室',(-1640,272,347),(430,0,265)),
'C1B':('断桥机房',(14,130,368),(162,2113,198)),
'C2A':('分洪站',(-1860,326,502),(635,0,241)),
'C2B':('消力池',(-831,1380,768),(3600,-263,180)),
'C3A':('泵站',(-1667,112,519),(650,0,120)),
'C3B':('联运仓库',(-1529,-192,402),(3240,149,411)),
'C4A':('双频闸门',(-1650,367,388),(473,0,178)),
'C4B':('调度室',(-3251,-1091,476),(791,-1133,202)),
'C5A':('涡轮井',(-2345,364,763),(505,0,112)),
'C5B':('机房上层',(-313,-993,1176),(3012,-7,638))
}
STOCK_IDS=('StockPanel','StockBarrel','StockDome','StockFlush')

def args():
    p=argparse.ArgumentParser()
    p.add_argument('--force',action='store_true',help='Replace existing target files, including manual edits.')
    p.add_argument('--stage',nargs='+',choices=VIEWS,default=list(VIEWS))
    a=p.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
    if len(set(a.stage))!=len(a.stage): p.error('Duplicate stage')
    return a

def read(row):
    if len(row)!=14: raise ValueError(f'Expected 14 fields, found {len(row)}: {row}')
    name=row[0]
    xyz=tuple(map(float,row[1:4]))
    quat=tuple(map(float,row[4:8]))
    scale=tuple(map(float,row[8:11]))
    rgb,glow,kind=int(row[11]),float(row[12]),int(row[13])
    if name not in STOCK_IDS and not re.fullmatch(r'Station[A-Za-z0-9_]+',name):
        raise ValueError(f'Unknown part: {name}')
    if kind not in (0,1,2) or not 0<=rgb<=0xffffff or glow<0:
        raise ValueError(f'Bad finish: {row[11:]}')
    if not all(math.isfinite(t) for t in (*xyz,*quat,*scale,glow)) or not any(quat):
        raise ValueError(f'Invalid transform: {row}')
    return name,Vector(xyz),Quaternion(quat).normalized(),Vector(scale),rgb,glow,kind

def components(rgb):
    def lin(i):
        c=(rgb>>i & 255)/255
        return c/12.92 if c<.04045 else ((c+.055)/1.055)**2.4
    return (lin(16),lin(8),lin(0),1.)

def view(scene,key):
    _,eye,target=VIEWS[key]
    for area in __import__('bpy').context.screen.areas:
        if area.type!='VIEW_3D': continue
        space=area.spaces.active
        space.shading.type='SOLID'
        space.shading.color_type='MATERIAL'
        space.shading.show_cavity=True
        space.shading.cavity_type='WORLD'
        space.overlay.show_floor=False
        space.overlay.show_ortho_grid=False
        space.overlay.show_axis_x=False
        space.overlay.show_axis_y=False
        space.overlay.show_extras=False
        space.clip_start=2; space.clip_end=89000
        space.lens=35
        rv=space.region_3d
        rv.view_perspective='PERSP'
        rv.view_rotation=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y')
        rv.view_distance=(Vector(eye)-Vector(target)).length
        rv.view_location=Vector(target)
