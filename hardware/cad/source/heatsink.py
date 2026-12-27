"""Optional AC07 passive cooling, millimetres. Origin at the centre of the Pi PCB.
+Y faces GPIO. +Z faces the components. This is an envelope for fit studies.
The outline, pitch and bores follow the supplied drawing. The fin pattern, ear
section, thermal interface and bundled fastener dimensions are estimates.
"""
from design import *
import rebuild as io

MOUNTS = [(-29., -11.5), (29., -11.5), (29., 11.5), (-29., 11.5)]
PCB = 1.6
STANDOFF = 2.50
EAR = .90
# Illustrative kit dimensions, not measured fasteners. The host provides
# only 1.8 mm below the PCB. Include the male thread tip in the projection.
PROJECTION = 1.50
NUT_HEIGHT = 1.35
TOP_LENGTH = 2.7
HEAD = .72
SEAT = PCB / 2 + STANDOFF
COLORS = ['272F38','75B5ED','C3D3D2','E6C06C','B7C6CD']

def profile(points,z,height):
    wire = BRepBuilderAPI_MakePolygon()
    for x,y in points:
        wire.Add(P(x,y,z))
    wire.Close()
    return extrude(wire.Wire(),0,0,height)

def sink():
    edge, neck = 31.80, 31.80-5.48
    pts = [(-edge,-14),(-neck,-14),(-neck,-6.05),(-13.05,-6.05),
           (-12.40,-9.00),(neck,-9.00),(neck,-14),(edge,-14),
           (edge,14),(neck,14),(neck,6.25),(-neck,6.25),(-neck,14),(-edge,14)]
    s = profile(pts,SEAT,3.0)
    def along_z(b):
        return b[5]-b[2]>2.99 and b[3]-b[0]<1e-6 and b[4]-b[1]<1e-6
    s = soften(s,1.5,lambda b:along_z(b) and abs(b[1])>13.999)
    s = soften(s,2.3,lambda b:along_z(b) and abs(b[1]-6.25)<.001)
    s = soften(s,1.4,lambda b:along_z(b) and (abs(b[1]+6.05)<.001 or abs(b[1]+9)<.001))
    # Mill the grooves above the sheet. Keep the four fixing lands clear.
    z = SEAT+EAR
    tool = [box(-35,-16,z,70,7.6,3),box(-35,8.25,z,70,7.75,3)]
    s = cut(s,*tool)
    s = cut(s,*[box(-33,y-.54,z,66,1.08,3) for y in (-7.25,-4.3,-1.35,1.60,4.55,7.50)])
    s = cut(s,*[box(x-.77,-15,z,1.54,30,3) for x in (-26.2,-20,-13.4,-6.7,0,6.7,13.4,20,26.2)])
    s = cut(s,*[cyl(x,y,1.35,SEAT-.1,SEAT+3.1) for x,y in MOUNTS])
    assert len(list(sub(s))) == 1 and BRepCheck_Analyzer(s).IsValid()
    return next(sub(s))

def bolt(x,y):
    h = SEAT + EAR
    cap = rim(cyl(x,y,2.35,h,h+HEAD),h+HEAD,.15,True)
    cap = cut(cap,box(x-1.3,y-.23,h+HEAD-.3,2.6,.46,.42))
    cap = cut(cap,box(x-.23,y-1.3,h+HEAD-.3,.46,2.6,.42))
    return add(cap,rim(cyl(x,y,1.25,h-TOP_LENGTH,h+.05),h-TOP_LENGTH,.15,True))

def hexagon(x,y,z,H,flats):
    a = [(x+flats/sqrt(3)*cos(i*pi/3),y+flats/sqrt(3)*sin(i*pi/3)) for i in range(6)]
    s = profile(a,z,H)
    return soften(s,.10,lambda b:b[2]>z+H-.001 or b[5]<z+.001,True)

def post(x,y):
    z = -PCB/2-PROJECTION
    male = rim(cyl(x,y,1.25,z,PCB/2+.03),z,.10,True)
    body = hexagon(x,y,PCB/2,STANDOFF,4.5)
    return cut(add(body,male),cyl(x,y,1.25,PCB/2+.35,SEAT+.1))

def nut(x,y):
    z = -PCB/2-NUT_HEIGHT
    return cut(hexagon(x,y,z,NUT_HEIGHT,5.),cyl(x,y,1.25,z-.1,-PCB/2+.1))

def pieces():
    items = [('H01 | Black aluminium | 63.60 x 28 x 3',sink(),0)]
    # Compressed model gaps only. Select electrically insulating pads for the
    # measured local gaps and material compression, never by these values alone.
    for name,x,y,w,d,h in [('RP3A0',-5.5,-1,13,13,1.80),('RF shield',11,-1.5,11,11,2.4)]:
        items.append(('H01 | Interface | '+name,rr(w,d,.5,h,SEAT,x,y),1))
    for i,(x,y) in enumerate(MOUNTS,1):
        items.extend([('H01 | Supplied screw | %d'%i,bolt(x,y),2),
                      ('H01 | Brass standoff | %d'%i,post(x,y),3),
                      ('H01 | Supplied nut | %d'%i,nut(x,y),4)])
    assert abs(bb(items[0][1])[5]-SEAT-3)<1.e-4
    assert TOP_LENGTH < EAR+STANDOFF-.35 and PROJECTION>=NUT_HEIGHT
    for n,s,_ in items:
        assert BRepCheck_Analyzer(s).IsValid() and len(list(sub(s)))==1,n
    return items

def installed(s):
    return desk(tr(s,pose(0,-1,0,-60.80,1,0,0,-6.5204,0,0,1,7.10)))

if __name__=='__main__':
    io.palette[:]=COLORS
    (io.out/'STEP').mkdir(exist_ok=True,parents=True)
    p=pieces()
    io.step('H01_Zero_Heatsink',[(p[0][0],move(p[0][1],0,0,-SEAT),0)])
    io.step('H01_Kit',[(n,installed(s),m) for n,s,m in p],
            'AC07 | Add to original assembly at origin | supplied hardware reference')
