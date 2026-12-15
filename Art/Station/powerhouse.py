"""Dam 07 | prefabricated powerhouse modules.
Blender -b --factory-startup -P Art/Station/powerhouse.py
Coordinates in centimetres. Each direct collection is an independent assembly.
The staging offset on the collection is the local origin used in-game.
"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from station_kit import *

# Intake cell: the collar drops away with the ceramic relay when activated.
module("Relay",(-385,-670,175))
ring(steel,(0,0,0),140,24,51,80,b=3)
ring(rubber,(-28,0,0),134,18,8)
ring(edge,(-31,0,0),125,4,6)
ring(steel,(-34,0,0),117,9,7)
ring(paint,(-35,0,0),136,7,9)
for i in range(16):
    r=rx(i*22.5)
    p=r@Y*138
    box(steel,p,(62,16,25),3,r)
    box(edge,p-X*32,(4,14,20),1,r)
    bolt(p-X*35,3,r)
    if i%4==0:
        box(saffron,p+Y*0-X*36,(3,19,43),1,r)
    a=i*22.5+6
    ring(rust,(-32,0,0),130,4.5,4,6,arc=11,phase=a)
for s in sides:
    box(steel,(0,68*s,-128),(53,21,68),5,rx(s*18))
    pipe(rust,[(0,s*99,-86),(33,s*97,-128),(33,s*66,-144),(33,s*64,-155)],4,12,18)
    for i in range(4):
        box(edge,(-32,s*(34+8*i),-144),(15,4,26),1)
box(rubber,(-26,0,-141),(19,67,27),3)
label(chalk,(-36,0,-140),"R / 07",17)
ring(steel,(0,0,-163),148,15,22,48,ry(-90))
for j in range(12):
    r=rz(j*30)
    box(paint,r@X*144-Z*164,(23,21,19),2,r)
    bolt(r@X*144-Z*154,3,ry(90))
finish()

module("Gate",(0,0,0))
# Watertight lintel with pressure locks. Opening 396 x 410 cm.
for s in sides:
    box(steel,(0,s*241,214),(124,83,430),11)
    box(paint,(-63,s*242,214),(31,77,427),6)
    box(rubber,(-80,s*240,216),(11,56,338),3)
    box(edge,(-85,240*s,220),(14,24,301),3)
    for i in range(3):
        box(steel,(-91,s*240,91+i*123),(19,52,37),5)
        box(rust,(-101,s*240,91+i*123),(8,45,15),2)
        for t in sides: bolt((-106,s*240+t*13,91+i*123),3)
    for j in range(4):
        box(saffron,(-80,s*242,9+j*12),(4,38,6),.6,rx(s*14))
    pipe(edge,[(-21,s*285,6),(-21,s*285,406),(-21,s*185,471),(-21,s*109,471)],6,14,21)
    for i in range(7):
        box(steel,(-20,s*282,28+i*59),(20,24,11),3)
    box(steel,(-51,184*s,418),(81,174,49),5)
    disc(rubber,(-84,s*236,417),37,29)
    disc(edge,(-99,s*236,417),29,14)
    disc(steel,(-108,s*236,417),22,10)
    for j in range(6):
        bolt(V((-114,s*236,417))+rx(60*j)@Y*15,2)
box(steel,(6,0,469),(118,561,112),12)
box(rubber,(-57,0,466),(10,461,89),3)
label(chalk,(-63,0,477),"DAM    /    07",48)
for s in sides:
    for i in range(8):
        box(saffron,(-64,s*(153+i*8),477),(4,5,27),.45,rx(21))
    box(edge,(-68,s*120,434),(32,228,16),3)
    box(light,(-85,s*120,431),(4,200,7),1)
finish()

module("Gauge",(0,1100,0))
# Freestanding switchboard with a cast meter, pointer, service handle and cable tails.
box(rubber,(0,0,10),(107,180,20),2)
box(steel,(0,0,139),(99,171,253),7)
box(chalk,(-48,0,142),(17,162,238),6)
box(steel,(-58,0,174),(8,142,154),3)
box(paint,(-63,0,179),(6,135,130),2)
disc(rubber,(-71,0,186),55,21)
ring(edge,(-84,0,186),53,8,17)
disc(bulb,(-80,0,186),46,5)
for j in range(31):
    r=rx(11+j*5.25)
    box(rubber,V((-84,0,186))+r@Y*38,(1,9 if j%5==0 else 4,1.45),0,r)
pipe(caution,[(-85,-26,214),(-85,6,177)],1.4)
disc(steel,(-86,0,186),5,5,12)
label(rubber,(-84,0,166),"kPa",14)
label(chalk,(-67,0,119),"PRESSURE    /    P . 7",10)
for s in sides:
    for i in range(8):
        box(steel,(-58,s*37,36+i*6),(6,56,2.8),.62)
    pipe(edge,[(-58,s*73,93),(-75,s*73,93),(-75,s*73,132),(-58,s*73,132)],2.2,10,8)
    for z in (34,154,231):
        box(edge,(-43,s*83,z),(12,8,19),1.9)
        bolt((-49,s*83,z),2)
    pipe(rubber,[(0,s*53,260),(0,s*53,287),(31,s*53,290),(66,s*53,253),(66,s*53,26)],5,12,21)
    disc(edge,(0,s*53,268),11,18,18,.8,ry(90))
for i in range(7):
    disc(rubber,(-60,-48+16*i,91),6,8,12)
    disc([bulb,paint,caution][i%3],(-65,-48+16*i,91),4,4,12)
chips(steel,(-57,0,28),134,4,18)
finish()

# High flow: segmented generator casing, separate skewed Kaplan rotor.
module("Stator",(1900,-1620,630))
o=V((0,0,0))
disc(rubber,(142,0,0),733,179,96,12)
ring(steel,(44,0,0),748,155,170,96,b=15)
ring(edge,(-58,0,0),609,26,63,96,b=6)
ring(rust,(-54,0,0),631,16,32,96,b=5)
ring(steel,(-100,0,0),600,23,49,96,b=5)
ring(rubber,(-26,0,0),585,17,77,96,b=4)
for i in range(24):
    deg=i*15
    r=rx(deg)
    ring(paint if i%4 else deck,(-60,0,0),735,86,62,7,b=7,arc=14.45,phase=deg-7.22)
    ring(rubber,(-95,0,0),704,32,21,6,b=3,arc=11.5,phase=deg-5.75)
    ring(edge if i%4 else bulb,(-109,0,0),695,10,10,6,b=2,arc=9.5,phase=deg-4.75)
    bolt(r@Y*651-X*92,8,r)
    bolt(r@Y*724-X*92,8,r)
    if i%3==0:
        # Preloaded retaining clamps and radial oil returns.
        p=r@Y*754-X*39
        box(steel,p,(163,58,116),9,r)
        box(edge,p-X*84,(14,38,66),3,r)
        bolt(p-X*92,11,r)
        box(rust,p+r@Y*28,(83,11,76),3,r)
        pipe(rust,[p+X*84,p+r@V((138,10,0)),p+r@V((138,49,0)),p+r@V((244,49,0))],12,12,20)
    if i%6==0:
        # Open braces clear of the impeller, covered in pale inspection paint.
        p=r@Y*369-X*174
        rr=r@rx(12)
        box(steel,p,(62,534,53),8,rr)
        box(edge,p-X*32,(10,483,33),3,rr)
        for side in sides:
            q=p+rr@Y*(side*192)
            box(rubber,q-X*39,(15,56,54),4,rr)
            bolt(q-X*47,9,rr)
        pipe(rust,[p+rr@V((-20,-208,33)),p+rr@V((-43,-101,39)),p+rr@V((-43,172,39)),p+rr@V((0,251,15))],7,10,47)
disc(steel,(-181,0,0),187,133,64,13)
ring(edge,(-249,0,0),157,42,34,64,b=6)
disc(rubber,(-249,0,0),113,24,48,4)
disc(paint,(-263,0,0),101,24,48,5)
label(chalk,(-277,0,9),"07",102)
label(chalk,(-277,0,-43),"EAST    BANK",20)
for j in range(16):
    bolt(rx(22.5*j)@Y*136-X*267,8)
finish()

module("Impeller",(1900,320,630))
disc(steel,(0,0,0),179,258,64,11)
ring(rust,(-103,0,0),195,42,27,64,b=5)
for i in range(21):
    def sail(t,z):
        r=144+425*t
        a=i*tau/21+.044*t+.19*t*t+z*(.24-.038*t)
        x=-37+.12*(r-145)+z*(101-77*t)+89*t*(t-1)+18*z*(z-1)
        return V((x,r*cos(a),r*sin(a)))
    # Lofted hydrofoil with a rolled leading edge, rounded trailing edge and
    # two-sided closed cross-section. Do not assume real-world aerodynamics.
    chord=[0,.08,.24,.48,.73,.93,1]
    rows=[]
    for k in range(10):
        t=k/9
        first=[sail(t,z)-X*(5+sin(pi*z)*9) for z in chord]
        last=[sail(t,z)+X*(5+sin(pi*z)*6) for z in reversed(chord)]
        rows.append(last+first)
    skin(deck if i%3 else paint,rows,True,True)
    pipe(edge,[sail(t/9,0) for t in range(10)],6,8)
finish()

# Two maintenance floor variants share a slip-resistant access strip.
for title,dye in [('Deck',hue),('Quartz',stone)]:
    module(title,(-930,-440 if title=='Deck' else 0,0))
    box(steel,(0,0,-8.25),(306,292,6),1.6)
    box(dye,(0,0,-3.5),(307,292,7),1.45)
    for s in sides:
        for t in sides:
            p=V((s*140,t*132,.08))
            disc(steel,p,3.35,.38,8,0,ry(90))
            disc(edge,p+Z*.14,1.85,.43,6,0,ry(90))
            box(steel,(s*97,140*t,.12),(12,1.35,.19))
        box(steel,(s*140,0,.02),(7,38,.28),.12)
        box(edge,(s*140,0,.18),(2.8,25,.25),.1)
        if title=='Deck':
            for j in range(13):
                box(steel if j%4 else edge,(s*132,j*7-42,.11),(5,1.2,.18),0,rz(-19))
    finish()

module("Bridge",(-910,876,0))
# B-P12: one of the articulated bridge treads. Pivot at centre of mass.
box(steel,(0,0,0),(159,894,69),5)
for i in range(-2,3):
    box(rubber,(0,167*i,28),(161,156,13),2)
    box(deck,(0,167*i,33),(146,148,8),2)
    for s in sides:
        for t in sides:
            disc(rubber,(s*60,167*i+t*62,37),5,1,8,0,ry(90))
            disc(edge,(s*60,167*i+t*62,37),3,2,6,0,ry(90))
    for j in range(-5,6):
        box(steel,(j*11,167*i,37),(3,113,1.4),.45)
for s in sides:
    box(steel,(0,s*430,9),(167,30,78),4)
    box(saffron,(0,s*441,12),(142,12,45),4)
    for j in range(6):
        box(rubber,(-51+j*20,s*447,12),(9,4,37),1,ry(30))
    box(paint,(0,s*331,-41),(109,116,27),5)
    for t in sides:
        disc(edge,(s*81,t*352,-9),21,11,18,1.8)
        disc(rubber,(s*85,t*352,-9),14,7,14,1)
finish()

module("Steam",(0,1800,0))
# Vapor accumulator with feed, manometer, perforated pressure jacket.
vertical=ry(-90)
disc(steel,(0,0,128),80,258,40,7,vertical)
for z in [13,233]:
    disc(rubber,(0,0,z),87,20,40,3,vertical)
    disc(edge,(0,0,z+4),90,9,40,2,vertical)
    for j in range(12):
        bolt(rz(30*j)@X*84+Z*(z+10),3,ry(90))
for z in [78,134,192]:
    ring(saffron,(0,0,z),84,7,8,40,vertical)
ring(rust,(0,0,245),78,37,14,40,vertical)
disc(steel,(0,0,260),44,34,32,3,vertical)
disc(edge,(0,0,282),34,16,32,2,vertical)
for z in [54,111,168,225]:
    disc(steel,(-95,0,z),20,81,24,3)
    disc(edge,(-118,0,z),25,8,24,1.5)
    ring(saffron,(-132,0,z),24,11,12,24,b=2)
    disc(rubber,(-138,0,z),13,4,18,1)
for s in sides:
    pipe(rust,[(0,0,277),(0,0,304),(0,s*90,304),(0,s*90,7),(0,s*12,7)],6,12,26)
    for z in (81,195):
        disc(edge,(0,s*90,z),11,19,12,2,vertical)
        box(rubber,(0,s*85,z),(27,27,6),2)
    box(rubber,(0,s*81,121),(56,9,116),3)
    for j in range(7):
        box(saffron,(0,s*86,82+j*14),(38,3,7),.5,ry(-27))
finish()

module("Transformer",(0,2400,0))
# DC switchyard. Header bars, cable gland pairs and ribbed ceramic supports.
box(rubber,(0,0,11),(192,305,25),5)
box(steel,(0,0,162),(173,262,286),8)
box(paint,(-80,0,164),(35,182,266),6)
box(edge,(0,0,309),(191,272,19),4)
for side in sides:
    for i in range(9):
        box(deck,(-80+i*20,side*139,174),(8,109,221),2)
    for z in (65,267):
        pipe(rust,[(-91,side*111,z),(-122,side*111,z),(-122,side*161,z),(99,side*161,z)],6,12,14)
        for i in (0,1,2):
            disc(edge,(-93+i*92,side*161,z),10,9,16,1)
for j in range(3):
    y=83*(j-1)
    disc(rubber,(7,y,321),31,18,18,3,vertical)
    disc(chalk,(7,y,370),13,104,20,2,vertical)
    for i in range(7):
        disc(chalk,(7,y,334+i*12),21,7,18,1,vertical)
    disc(rust,(7,y,425),19,13,16,1,vertical)
    pipe(rubber,[(7,y,422),(7,y,469),(110,y,469),(115,y,167),(63,y,167)],7,10,31)
box(steel,(-103,0,160),(11,150,145),3)
box(rubber,(-109,0,160),(6,132,129),2)
box(saffron,(-113,0,171),(3,107,64),2)
label(rubber,(-116,0,171),"T / 7",44)
label(chalk,(-115,0,125),"400  V",18)
chips(steel,(-115,0,145),98,6,24)
for s in sides:
    for t in sides: bolt((-110,69*s,160+65*t),2)
finish()

module("Fan",(0,-2110,0))
# Motorized return air louver mounted on cast-in concrete wings.
box(steel,(0,0,0),(78,410,471),12)
box(rubber,(-38,0,0),(21,382,446),6)
for j in range(2):
    p=Z*(j*219-108)-X*54
    disc(steel,p,103,21,32,3)
    ring(edge,p-X*14,107,13,14,40,b=2)
    disc(rubber,p-X*13,94,7,36,1)
    for i in range(9):
        r=rx(i*40)
        box(paint,p-X*18+r@Y*57,(12,66,27),2.5,r@ry(-16)@rx(15))
    disc(edge,p-X*21,31,12,20,1)
    disc(steel,p-X*27,26,13,18,2)
    for k in range(4):
        ring(steel,p-X*39,28+k*19,2.2,4,32,b=.25)
    for i in range(8):
        r=rx(i*45)
        box(edge,p-X*38+r@Y*56,(7,89,3),.7,r)
for s in sides:
    for j in range(17):
        box(deck,(-64,s*146,-188+23*j),(63,54,9),1.5,ry(-21))
    box(steel,(-49,s*170,218),(46,37,19),4)
    box(light,(-72,s*170,218),(5,19,6),1.5)
finish()

module("Freight",(0,-2780,0))
# Iso reefer chassis: pressed flutes, rails, keeper bars, leaves, corner castings.
box(hue,(0,0,0),(810,432,283),6)
for s in sides:
    for t in sides:
        box(steel,(0,s*216,t*138),(819,19,24),3)
        box(steel,(s*402,0,t*138),(18,428,24),2)
        box(steel,(s*406,t*216,0),(29,24,282),3)
        for q in sides:
            box(edge,(s*408,t*214,q*135),(24,24,27),4)
            box(rubber,(s*419,t*214,q*135),(4,14,14),1)
    for j in range(-11,12):
        box(hue,(j*32,s*217,0),(17,17,251),4)
        box(hue,(j*32,0,141),(16,411,11),3)
    for j in range(-2,3):
        box(saffron,(-229+j*35,s*218,136),(14,18,22),1,ry(24))
    for t in sides:
        box(steel,(s*405,t*103,0),(11,201,259),4)
        box(hue,(s*411,t*103,0),(11,189,248),2)
        for j in range(7):
            box(hue,(s*416,t*103,-101+j*31),(8,161,15),2)
        for k in [49,159]:
            pipe(edge,[(s*425,t*k,-125),(s*425,t*k,125)],4,8)
            box(edge,(s*429,t*(k+16),-43),(8,36,6),1)
            for z in (-113,-23,113):
                box(steel,(s*427,t*k,z),(8,15,12),1)
    box(chalk,(223,s*228,48),(233,5,71),1.4)
    label(rubber,(223,s*232,55),"EAST / YARD",34,rz(-s*90))
    a=rz(-s*90)
    for i in range(13):
        box(rubber,(191+i*5,s*231,31),(1+i%3,2,8))
    box(steel,(s*424,103,58),(5,91,47),1)
    label(chalk,(s*427,103,58),"07 R",25,rz(180 if s>0 else 0))
finish()

module("Penstock",(-1230,-1520,1023))
# Saddle brackets, rolled elbows, twin ribbed collars and parallel pilot lines.
for s in sides:
    y=s*74
    pipe(paint if s==1 else rust,[(148,y,-661),(0,y,-645),(0,y,623),(153,y,623)],55,24,114)
    for z in (-402,278):
        disc(rubber,(0,y,z),65,26,24,1,vertical)
        for t in sides:
            disc(edge,(0,y,z+t*10),68,8,24,1,vertical)
            for j in range(8):
                disc(steel,V((0,y,z+t*15))+rz(45*j)@X*61,4,8,6,0,vertical)
        disc(chalk,(0,y,z+52),56,8,24,.5,vertical)
    for z in (-237,15,478):
        ring(steel,(0,y,z),61,8,20,24,vertical)
        box(steel,(88,y,z),(106,45,23),3)
        box(edge,(-57,y,z),(8,27,32),1.5)
        bolt((-63,y,z),4)
    pipe(edge,[(-50,y,-490),(-63,y,-476),(-63,y,-105),(-51,y,-92)],5,10,19)
    for z in (-460,-425,-147,-135):
        disc(steel,(-63,y,z),10,13,12,1,vertical)
    box(steel,(-56,y,98),(9,65,67),4)
    label(chalk,(-61,y,106),"P . 7",20)
    for j in range(5):
        box(saffron,(-61,y-21+10*j,83),(2,5,11),.5,rx(25))
for i in range(3):
    pipe(rust,[(156,-13+i*13,-578),(-79,-13+i*13,-510),(-79,-13+i*13,154),(48,-13+i*13,202),(48,-13+i*13,585)],4,10,47)
for j in range(7):
    box(steel,(-79,0,-473+j*93),(14,53,9),1)
finish()

module("Truss",(3020,1680,1420))
# Overhead cable bridge, slotted web with loop brackets and safety luminaires.
for s in sides:
    for q in sides:
        box(deck,(s*55,0,q*74),(32,940,9),1.3)
        box(steel,(s*55,0,q*68),(8,940,10),1.35)
    for i in range(8):
        r=rx(48 if i%2 else -48)
        box(deck,(s*55,i*116-406,0),(12,168,11),1.5,r)
        box(steel,(s*55,i*116-406,0),(8,162,16),.8,r)
    for i in range(9):
        z=56 if i%2==0 else -56
        box(steel,(s*55,i*116-464,z),(23,29,32),3)
        bolt((s*68,i*116-464,z),4,rz(s*90+90))
for i in range(6):
    pipe(steel if i%2 else rust,[(-37+i*14,-470,-53),(-37+i*14,470,-53)],6,8)
for i in range(8):
    box(steel,(0,i*116-406,-65),(125,12,16),1)
for s in sides:
    box(rubber,(0,s*213,-93),(88,262,28),4)
    box(light,(0,s*213,-107),(66,233,9),1.4)
    box(light,(-43,s*213,-99),(7,223,9),1.2)
    for j in range(6):
        box(deck,(0,s*213+j*39-97,-110),(79,4,7),1)
finish()

module("Inspection",(0,-670,305))
# Brass perimeter gaskets sit outside the breakable window area.
for s in sides:
    box(steel,(-59,s*339,0),(52,22,523),5)
    box(edge,(-84,s*337,0),(9,17,498),2)
    for j in range(5):
        bolt((-91,s*337,-197+j*99),3)
    pipe(rust,[(-39,s*198,-271),(-104,s*301,-271),(-104,s*360,-204),(-104,s*360,206),(-104,s*308,257),(-39,s*215,257)],7,12,43)
    for j in range(4):
        box(steel,(-100,s*356,-163+j*109),(30,35,18),1)
        bolt((-116,s*356,-163+j*109),4)
    box(steel,(-59,s*201,256),(30,149,46),6)
    box(rubber,(-75,s*201,256),(6,131,31),2)
    for j in range(9):
        box(saffron,(-79,s*201-49+j*12,256),(3,6,23),.3,rx(20))
    box(steel,(-61,0,s*219),(18,627,11),1)
    for j in range(14):
        box(edge,(-70,-274+j*42,s*219),(5,19,7))
box(steel,(-35,0,316),(84,558,68),5)
box(rubber,(-75,0,316),(12,498,54),2)
label(chalk,(-83,0,316),"INTAKE   /   07",43)
for s in sides:
    box(edge,(-80,202*s,316),(7,55,9),.7)
finish()

module("Pier",(2700,-2200,5))
# One 15 degree segment. Radial expansion channel, tyre stops, drain slots.
flat=ry(-90)
for radius,width in [(558,391),(982,417),(1306,317)]:
    ring(deck,(0,0,-3),radius,width,6,7,flat,.8,14.85,-7.42)
for d in (562,986,1309):
    ring(steel,(0,0,.11),d,5,1,6,flat,.17,14.85,-7.42)
for j in range(2):
    for k in range(5):
        a=rz(90+5.3*(-1)**j)
        box(steel,a@X*(1019+k*14)+Z*.28,(7,42,1),.33,a)
    a=rz(90+6.5*(-1)**j)
    for d in (524,593,945,1117,1276):
        disc(rubber,a@X*d,6,1.2,8,.25,vertical)
        disc(edge,a@X*d+Z*.5,3.5,1.7,6,.4,vertical)
for i in range(7):
    a=rz(90-4+i*1.34)
    box(steel,a@X*1180+Z*.4,(72,16,1),.3,a)
    box(rubber,a@X*1180+Z*.94,(67,9,.5),.1,a)
finish()

module("Headworks",(900,2240,330))
# Reinforced outer jacket and inspection stairs around the two pump heads.
disc(steel,(0,0,-260),756,570,80,12,vertical)
ring(paint,(0,0,0),787,108,50,96,vertical,8)
ring(rubber,(0,0,-70),808,74,48,96,vertical,5)
ring(rust,(0,0,-88),815,67,9,96,vertical,3)
disc(steel,(0,0,11),733,66,80,11,vertical)
for i in range(32):
    a=rz(11.25*i)
    box(deck,a@X*762-Z*255,(114,117,223),7,a)
    box(steel,a@X*820-Z*248,(12,69,122),4,a)
    box(edge,a@X*827-Z*241,(8,33,12),2,a)
    for s in sides: bolt(a@X*817+a@Y*(42*s)-Z*324,6,a@rz(180))
    bolt(a@X*749+Z*31,11,ry(90))
    if i%2:
        box(saffron,a@X*781+Z*30,(29,83,6),1,a)
    if i%4==0:
        p=a@X*836
        pipe(rust,[a@X*570+Z*36,a@X*633+Z*75,p+Z*75,p-Z*468,a@X*729-Z*510],19,12,72)
        disc(edge,p-Z*366,30,14,16,1,vertical)
finish()

# Scout carrier. Longitudinal sections of the porcelain fairing are lofted
# around a recessed pressure capsule. The duct impellers spin independently.
module('Scout',(-1180,1664,211))
def oval(m,sections):
    rows=[]
    for x,y,z,d in sections:
        row=[]
        for j in range(36):
            a=tau*j/36
            u,v=cos(a),sin(a)
            row.append((x,y*math.copysign(abs(u)**.74,u),d+z*math.copysign(abs(v)**.74,v)))
        rows.append(row)
    skin(m,rows,True,True)
oval(steel,[(-70,30,14,1),(-54,47,25,0),(-23,53,31,0),(40,43,29,4),(73,25,15,6)])
oval(chalk,[(-74,22,5,13),(-63,34,9,17),(-27,48,15,21),(18,45,15,24),(46,39,13,21),(77,22,7,13)])
oval(rubber,[(-76,26,9,5),(-60,43,14,4),(-24,55,12,6),(39,47,11,4),(79,24,9,4)])
disc(steel,(0,0,-27),41,23,40,3,vertical)
disc(rubber,(0,0,-39),37,13,40,2,vertical)
disc(signal,(0,0,-46),36,5,40,1,vertical)
ring(edge,(0,0,-50),33,7,6,40,vertical,1)
disc(steel,(0,0,-51),27,8,40,1,vertical)
disc(signal,(0,0,-56),21,6,40,1,vertical)
disc(chalk,(0,0,-59),14,4,32,1,vertical)
for j in range(12):
    r=rz(30*j)
    box(paint,-Z*37+r@X*38,(9,16,13),1.6,r)
    bolt(-Z*43+r@X*38,2,ry(-90))
for s in sides:
    p=V((0,106*s,4))
    box(steel,(0,s*59,0),(58,54,14),4)
    for t in sides:
        pipe(rust,[(t*23,s*35,13),(t*23,s*53,9),(t*21,s*69,2)],2.7,10,12)
        pipe(edge,[(t*38,s*29,-9),(t*45,s*38,-28),(t*31,s*38,-48)],2.8,10,13)
    pipe(steel,[(-52,s*38,-48),(48,s*38,-48)],3.3)
    ring(steel,p,49,10,29,48,vertical,3)
    ring(chalk,p+Z*8,50,8,9,48,vertical,1.5)
    ring(signal,p-Z*12,50,8,6,48,vertical,.9)
    ring(rubber,p-Z*16,44,6,3,44,vertical,.8)
    for j in range(4):
        r=rz(90*j)
        box(steel,p+r@Y*23-Z*11,(6,42,5),1.5,r)
        box(paint,p+r@Y*47,(15,12,35),3,r)
        bolt(p+r@Y*47-Z*18,2,vertical)
    disc(edge,p-Z*3,14,22,18,2,vertical)
    disc(steel,p+Z*8,10,9,16,1,vertical)
    box(steel,(-72,s*22,4),(17,22,17),4)
    box(signal,(-81,s*22,4),(7,16,9),2)
    box(saffron,(0,s*32,35),(31,9,4),1,rx(-s*13))
    pipe(rubber,[(38,s*18,31),(56,s*18,51),(63,s*18,72)],2.5,10,13)
    disc(signal,(63,s*18,72),3,6,12,.5,vertical)
for j in range(9):
    box(steel,(23+j*4,0,39-j*.83),(2.4,32,4),.8,ry(14))
finish()

module('Rotor',(-1180,1770,215))
for j in range(8):
    r=rz(j*45)
    box(deck,r@Y*23,(9,31,2),.82,r@rx(9)@ry(22)@rz(13))
    box(saffron,r@Y*35+Z*2-r@X*3,(8,3,2),.5,r@ry(22))
finish()

# Pump shutter: move a single ceramic vane radially on each of twelve tracks.
module('Vane',(-1180,1900,209))
box(steel,(1,0,0),(24,54,24),4)
box(edge,(11,0,0),(11,50,23),3)
box(rubber,(17,0,0),(6,40,16),2)
for s in sides:
    bolt((19,21*s,0),2.8,rz(180))
    box(rust,(5,0,s*12),(7,36,3),1)
    pipe(edge,[(-3,-18,s*8),(-4,-46,s*8),(-17,-58,s*8)],3,8,8)
finish()

module('Iris',(-1180,2100,210))
revolve(steel,(0,0,0),[(-78,21),(-61,48),(-34,67),(-9,65),(8,56),(18,49)],48,cap=True)
for x,r,n in [(-61,49,4),(-49,59,8),(-38,66,8),(-25,69,8),(-11,68,6),(3,62,8)]:
    ring(rust if x==-38 else rubber,(x,0,0),r,8,n,48)
ring(signal,(-33,0,0),68,5,4,48)
ring(edge,(11,0,0),59,17,13)
ring(steel,(21,0,0),60,11,19)
ring(signal,(28,0,0),50,9,7)
disc(rubber,(27,0,0),42,15)
for j in range(12):
    r=rx(j*30)
    box(chalk if j%3 else paint,r@Y*60,(54,17,23),4,r@rx(12))
    box(rubber,r@Y*60+X*27,(5,11,17),1,r@rx(12))
    box(signal,r@Y*60+X*30,(4,6,12),1,r@rx(12))
    bolt(r@Y*55+X*29,2,rz(180))
    pipe(rust,[r@V((12,66,0)),r@V((-6,74,8)),r@V((-34,70,8)),r@V((-55,43,0))],2,8,11)
finish()

for a in bpy.context.screen.areas:
    if a.type=='VIEW_3D':
        space=a.spaces.active
        space.overlay.show_overlays=False
        space.shading.color_type='MATERIAL'
        space.shading.show_cavity=True
        space.clip_end=100000
        space.region_3d.view_distance=5800
        space.region_3d.view_location=(500,0,120)
        space.region_3d.view_rotation=(V((1,.34,-.4))).to_track_quat('-Z','Y')
bpy.ops.wm.save_as_mainfile(filepath=str(Path(__file__).with_name('Dam07.blend')),compress=True)

