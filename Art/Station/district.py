"""District hospital. The lowered street surface is at -112 cm.
Powered with Blender 5.3.1: blender -b --factory-startup -P Art/Station/district.py
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from station_kit import *

glass=enamel('Polarised glass',0x183341,.13,.48)
red=enamel('Retroreflective vermilion',0xEC4930,.35,.2,.29)
lobby=enamel('Reception lights',0x7AB5BC,.29,.31,.28)
white=enamel('LED letter',0xFEF5DA,.24,.09,2.5)
lacquer=enamel('Rescue Ivory',0xF3F0DF,.32,.32)
boltblue=enamel('Rescue Blue',0x006993,.36,.06,.36)
v=ry(-90)
module('Ambulance',(0,0,0))
# Integrated cab with wraparound windshield below the blue/red beacon.
def pan(m,z,x0,x1,w,b):
    row=[(x0,-w+b),(x0+b,-w),(x1-b,-w),(x1,-w+b),
         (x1,w-b),(x1-b,w),(x0+b,w),(x0,w-b)]
    return [(x,y,z) for x,y in row]
def loft(m,rows):
    skin(m,[pan(m,*q) for q in rows],True,True)
loft(lacquer,[(-49,-280,275,106,21),(-32,-285,276,117,15),
              (46,-283,276,117,19),(69,-255,276,116,22),(82,-224,276,116,23)])
loft(glass,[(74,-241,-22,113,12),(152,-178,-26,109,15),(173,-162,-28,103,16)])
loft(lacquer,[(153,-186,268,114,17),(177,-171,268,117,17),(188,-133,263,116,17),(196,-108,255,109,15)])
box(lacquer,(117,0,127),(319,237,135),12)
box(rubber,(0,0,-42),(551,229,26),7)
box(rubber,(-285,0,8),(15,128,68),8)
for j in range(7): box(steel,(-295,0,-16+j*8),(6,118,4),1)
box(lacquer,(-298,0,11),(4,37,14),2)
box(rubber,(-283,0,-34),(22,224,21),6)
box(red,(-288,0,-28),(16,221,7),2)
box(chalk,(-297,0,-32),(4,49,15),1)
label(rubber,(-300,0,-32),'R - 07',10)
for s in sides:
    box(glass,(-281,s*89,29),(13,50,33),7)
    box(white,(-290,s*86,33),(8,32,12),3)
    box(red,(-290,s*94,20),(5,18,6),1)
    box(red,(-194,s*112,30),(151,10,32),4)
    box(red,(64,s*117,30),(391,6,32),2)
    box(red,(260,s*112,30),(30,12,32),2)
    box(lacquer,(-72,s*114,113),(11,8,76),1)
    box(lacquer,(-31,s*114,113),(9,10,83),1)
    pipe(lacquer,[(-235,s*112,72),(-177,s*107,155),(-116,s*105,166)],6,10,15)
    pipe(steel,[(-204,s*113,75),(-189,s*138,84),(-189,s*138,117)],4,10,6)
    box(rubber,(-186,s*141,108),(13,18,38),5)
    box(edge,(-40,s*119,67),(31,6,6),2)
    box(glass,(186,s*119,116),(121,7,61),6)
    box(red,(115,s*119,168),(292,5,15),2)
    box(steel,(113,s*119,112),(4,6,82),1)
    box(steel,(113,s*119,29),(4,6,72),1)
    box(rubber,(94,s*122,75),(19,4,6),1)
    for j in range(3):
        box(white,(42,s*122,114),(22,4,67),1,ry(60*j))
    label(lacquer,(60,s*121,30),'MEDICAL    /    07',22,rz(-90*s))
    for q in sides:
        p=V((184*q,108*s,-61))
        a=rz(-90*s)
        disc(rubber,p,51,37,36,6,a)
        disc(edge,p+Y*(s*18),31,8,24,2,a)
        disc(steel,p+Y*(s*23),22,6,20,2,a)
        disc(lacquer,p+Y*(s*26),11,4,16,1,a)
        for j in range(8): disc(edge,p+Y*(s*27)+ry(45*j)@Z*17,2.5,4,6,0,a)
        ring(rubber,p+Y*(s*7),56,7,14,24,a,.9,180,0)
    pipe(rubber,[(-236,-70*s,82),(-231,16*s,82),(-220,62*s,103)],2)
    box(steel,(276,s*56,70),(7,107,203),3)
    box(lacquer,(281,s*56,70),(6,99,197),3)
    box(red,(284,s*56,26),(5,99,32),1)
    box(glass,(285,s*56,119),(5,74,52),2)
    box(red,(274,s*108,89),(12,13,88),3)
box(steel,(-91,0,204),(66,163,19),4)
box(rubber,(-91,0,212),(73,169,8),3)
box(white,(-91,0,222),(48,19,16),2)
box(lacquer,(146,0,201),(146,132,19),6)
for j in range(7): box(steel,(101+j*15,0,210),(8,81,3),.8)
finish()

module('StreetLamp',(0,760,0))
disc(steel,(0,0,-64),21,96,18,3,v)
disc(edge,(0,0,-11),21,14,18,2,v)
revolve(deck,(0,0,0),[(-11,14),(112,13),(137,9),(490,6),(516,6)],16,v,True)
pipe(deck,[(0,0,442),(0,0,504),(0,-39,536),(0,-210,552)],7,12,34)
pipe(edge,[(0,0,463),(0,-78,530),(0,-156,546)],3,8,17)
for z in (116,422,501): disc(edge,(0,0,z),13,8,14,.8,v)
box(steel,(0,-223,551),(62,136,19),7)
box(rubber,(0,-233,542),(54,109,12),4)
for i in range(4): box(bulb,(0,-267+22*i,534),(46,18,8),2)
for i in range(5): box(deck,(0,-233+12*i,562),(37,4,6),.9)
finish()

module('Emergency',(0,-920,0))
# Two-sided illuminated pylon and drive-through canopy. Main camera faces -Y.
front=rz(-90)
box(steel,(0,0,244),(1713,965,71),11)
box(red,(0,0,296),(1717,963,117),9)
box(lacquer,(0,0,357),(1713,967,12),3)
box(glass,(0,0,369),(1691,944,13),3)
label(white,(0,483,297),'E M E R G E N C Y',95,front)
label(white,(-863,0,297),'24  /  7',108)
for s in sides:
    box(white,(s*666,483,296),(257,5,10),1)
    box(bulb,(s*431,436,208),(800,29,12),2)
    for i in range(7):
        box(steel,(s*439,-271+i*100,194),(808,19,23),2)
        box(white,(s*453,-271+i*100,181),(272,15,7),2)
    for y in (366,-173):
        p=V((742*s,y,0))
        disc(enclosure,p+Z*55,32,334,24,3,v)
        disc(steel,p+Z*197,45,31,24,3,v)
        disc(steel,p-Z*76,44,71,24,4,v)
        for z in (22,64,106):
            ring(red,p+Z*z,34,6,19,24,v)
    for j in range(4):
        p=V((s*(121+j*194),-160,41))
        box(steel,p,(184,32,307),6)
        box(lobby,p+Y*17,(171,13,277),3)
        box(red,p+Y*25,(171,6,17),1)
        box(white,p+Y*28+Z*15,(168,5,6),1)
        box(edge,p+Y*34+Z*2,(8,12,74),2)
    for j in range(3):
        p=V((s*(293+j*124),424,-60))
        disc(edge,p,13,108,16,2,v)
        disc(bulb,p+Z*46,14,9,16,1,v)
tower=V((-120,-146,829))
box(steel,tower,(565,406,946),14)
for j in range(5):
    box(enclosure,tower+Z*(186*j-371),(591,434,181),8)
for r in (front,M.Identity(3)):
    w=1 if r==front else 0
    p=tower-r@X*(221 if w else 298)
    box(glass,p,(21,497 if w else 376,542),8,r)
    box(steel,p-r@X*13,(16,461 if w else 347,511),6,r)
    box(red,p-r@X*22+Z*4,(8,208,206),3,r)
    for j in (0,1):
        box(white,p-r@X*(29+2*j)+Z*4,(10,48 if j else 156,156 if j else 48),2,r)
    label(white,p-r@X*28-Z*174,"CHILDREN'S",47,r)
    label(white,p-r@X*28-Z*221,"H O S P I T A L",29,r)
    for j in range(4):
        box(edge,p-r@X*26+Z*(149+23*j),(5,280,8),1,r)
for s in sides:
    for t in sides:
        box(lacquer,tower+V((s*284,t*206,0)),(35,33,937),5)
box(steel,tower+Z*481,(629,468,27),4)
box(white,tower+Z*471,(611,459,7),2)
finish()

module('Bay',(1300,-1450,0))
# Exterior mullions and projecting concrete drip ledges. +Y faces the street.
for s in sides:
    box(steel,(s*106,1,0),(13,46,201),2)
    box(edge,(s*106,22,0),(6,7,196),.5)
    box(enclosure,(0,19,s*103),(221,73,15),1.5)
    box(steel,(0,49,s*103),(219,17,7),.7)
    box(edge,(0,27,26*s),(213,7,5),.6)
box(rubber,(0,27,0),(9,23,193),1)
box(edge,(0,38,0),(6,5,193))
for j in range(4):
    box(enclosure,(0,32,91-j*8),(201,46,4),.8,rx(-14))
finish()

for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        space=a.spaces.active
        space.overlay.show_overlays=False
        space.shading.color_type='MATERIAL'
        space.shading.show_cavity=True
        space.clip_end=100000
        space.region_3d.view_distance=2800
        space.region_3d.view_location=(0,-800,240)
        space.region_3d.view_rotation=(V((1,-1,-.4))).to_track_quat('-Z','Y')
bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('District.blend')),compress=True)

