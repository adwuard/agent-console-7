from harness_s1 import *

import sys
def wiring():
 wire=[];plugs=[]
 ctr=-25.288
 sp=(-31,1.6,38.5)
 fn=(-25,-22.4,40)
 plugs+=at(housing(4,False),(ctr,43.24,10.40),prefix='A03 PCB / ')
 plugs+=at(housing(4),sp,90,'A03 inline / ')+at(housing(4,False,[0,1]),sp,90,'A01 lead / ')
 plugs+=at(housing(2),fn,90,'F02 inline / ')+at(housing(2,False),fn,90,'F01 / ')
 def w(n,pts,r,m):
  s=cable(pts,r);print(n,'mm',round(vol(s)/(pi*r*r),2))
  wire.append((n,s,m))
 for j,d in enumerate(pads(4)):
  x=ctr+d
  w('A03 core '+str(j+1),[(x,47.49,10.4),(x,53.5,10.4),(x,53.5,20.6),(x,44,20.6),(-15+.88*d,24,20.6),(-8.7+.80*d,8,20.6),(-8.7+.74*d,-2.1,20.6),(-8.7+.64*d,-2.1+.41*d,27),(-8.7,-1.4+.75*d,33),(-10,1.6+d,38.5),(-17,1.6+d,38.5),(-23.6,1.6+d,38.5)],.49,[3,4,4,3][j])
 for j,d in enumerate(pads(4)[:2]):
  a=P(52.15-1.7*j,32.6,47.15).Transformed(world.Inverted()).Coord()
  w('A01 lead core '+str(j+1),[a,(a[0],a[1]-3.4,a[2]-3.4),(-46,1.6+d,38.5),(-35.25,1.6+d,38.5)],.47,[3,4][j])
 for j,d in enumerate(pads(2)):
  w('F02 Type-A vicinity '+str(j+1),[(32.6,2.52+d,11.7),(28,2.52+d,15.4),(16,2.52+d,15.4),(7.1-d,1.5+d,15.4),(7.1-d,-6.7,15.4),(7.1-d,-6.7,26),(7.1-d,-8.6,32.1),(6.7-d,-22.4+d,39.8),(-6,-22.4+d,40),(-17.6,-22.4+d,40)],.61,[3,4][j])
  w('F01 fan lead '+str(j+1),[(-29.25,-22.4+d,40),(-36.4,-22.4+d,40),(-42.5,-22.4+d,40)],.61,[3,4][j])
 # USB-C cable overmould begins just outside the receptacle. No invented contacts.
 def along(s):return move(turn(s,(0,1,0),90),46.60,39.52,9.57)
 plugs+=[('E05 USB-C back shell',along(rr(5.8,10.65,2.4,0,14.3)),4),('E05 strain relief',along(cone(0,0,2.87,2.36,14.3,19)),9)]
 p=P(0,17.1,63.6).Transformed(world.Inverted()).Coord()
 w('E05 USB-C inside',[(65.60,39.52,9.57),(79,39.52,9.57),(79,17,13.8),(59,-4,16.0),(37,-3.0,19.6),(20,-2,21.4),(14,8.5,18.4),(5,10.7,14.6),(0,9.0,p[2]-9.0+p[1]),p],2.,4)
 return plugs,wire
if __name__=='__main__':
 (out/'STEP').mkdir(parents=True,exist_ok=True);os.chdir(out)
 A,B=wiring()
 io.step('Extension_routes',[(n,desk(s),m) for n,s,m in A+B],'AC07 / extension routes to cable saddle')
 print('sections',bb(shape(A+B)))
 for n,g in [('plugs',A),('wires',B)]:dump(n,g)
 pairtest(A+B,'full')
