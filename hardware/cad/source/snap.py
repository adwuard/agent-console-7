"""Edge buttons. Local Z runs from the glass towards the rear shell, in mm."""
from trim import *
centres=(-55.,55.)
width=14.
keepers=(-78.,-22.,22.,78.)
def both(items):
 q=list(items)
 return q+[turn(s,(0,0,1),180) for s in q]
def keeper_cut(x):
 # Interior-facing catch. A 45 degree shoulder leaves the exterior intact.
 # Minimum outer web 1.25 mm, clearance at tooth tip 0.45 mm when seated.
 # Leave side cheeks to limit excess inward motion.
 a=strip(x,15.2,[(56.70,2.25),(61.75,2.25),(61.75,5.41),(60.55,6.61),(60.55,8.55),(61.0,9.),(61.0,10.),(56.70,10.)])
 return add(a,box(x-5,54.,2.25,10.,4.3,7.75))
def guide(x):
 # Open ledge riding against the inner wall, no matching socket.
 return rim(rr(10.4,3.60,1.12,8.70,11.40,x,58.35),11.40,.86,True)
PRELOAD=.10   # Per clip in Y. Compliant overtravel, not tool compensation.
def spring(x,seat=0.):
 # 2 mm flexible wall. Print at seat=0, display the seated state with the
 # full offset on the tooth and a taper to zero displacement at its root.

 w=BRepBuilderAPI_MakeWire()
 def p(y,z):return (x-width/2,y,z)
 def link(a,b):w.Add(line(p(*a),p(*b)))
 def lines(path):
  for a,b in zip(path,path[1:]):link(a,b)
 lines([(58.62,26.02),(62.98,26.02),(62.98,25.80)])
 w.Add(arc(p(62.98,25.80),p(62.98-.86*k,24.94+.86*k),p(62.12,24.94)))
 q=[(62.12,24.94),(62.12,16.85),(63.12,15.73)]
 for c in (14.,12.2,10.4):
  q.extend([(63.12,c+.62),(63.56,c+.15),(63.56,c-.15),(63.12,c-.62)])
 q.extend([(63.12,9.71),(62.89,9.48),(60.15,9.48),(60.15,7.11),
 (61.40,5.86),(61.40,5.46),(60.,3.04),(58.5,3.04),(58.15,3.39),
 (58.15,13.90),(60.12,16.85),(60.12,24.30)])
 if seat:
  def offset(z):
   return seat if z<=7.11 else seat*max(0,(24.30-z)/(24.30-7.11))**1.45
  q=[(y-offset(z),z) for y,z in q]
 lines(q)
 w.Add(arc(p(60.12,24.30),p(58.62+1.50*k,24.30+1.50*k),p(58.62,25.8)))
 link((58.62,25.8),(58.62,26.02))
 a=extrude(w.Wire(),width,0,0)
 a=soften(a,.18,lambda q:q[3]-q[0]>width-.01 and (q[2] in (5.86,5.46,7.11) or q[1]>63.4))
 a=soften(a,.24,lambda q:q[3]-q[0]>width-.01 and q[2] in (16.85,13.90,15.73,9.48))
 return a
def backstock():
 a=skin('Water',sections['Water'][1])
 a=outlets(cut(a,rr(203.0,121.0,12.5,7,25.8)),True)
 # The reference glass is 0.175 lower under the mid-side pad.
 a=add(a,*[rr(w,h,min(1,h/2),.90 if y==0 else 1.075,26.2,x,y) for x,y,w,h in lands])
 a=add(a,*[cyl(x,y,5.0,18.6,26.1) for x,y in mount])
 a=cut(a,*[cyl(x,y,M3_PILOT/2,20.1,29) for x,y in mount])
 a=cut(a,*[cone(x,y,M3_PILOT/2,M3_PILOT/2+.60,27.5,28.1) for x,y in mount])
 a=cut(a,*vents(24,29))
 a=cut(a,through_window(24,30))
 a=soften(a,.80,lambda b:b[2]==b[5]==25.8 and abs(b[0])<=15.01 and abs(b[1]+14)<.01 and b[3]-b[0]>20,one=True)
 # The 0.70 mm daylight on each side passes all the way through the rear wall.
 return cut(a,*both([box(x-7.70,58.9,8.55,15.4,6,17.25) for x in centres]))
def frame():
 a=skin('Water',sections['Water'][0])
 a=cut(a,rr(194.1,111.9,8.45,-1.15,12))
 a=cut(a,rr(184,101.6,7.2,-6,5))
 a=outlets(cut(a,lip()))
 a=cut(a,*both([keeper_cut(x) for x in centres]))
 return add(a,*both([guide(x) for x in keepers]))
# A pair of inside gussets returns the force to the rear skin. The pad faces
# the existing grip at Z=12.2. This clearance is from the FREE spring, not
# the preloaded one. Increasing STOP_GAP delays contact.
STOP_GAP=.71
STOP_SLOPE=.078
STOP_WIDTH=12.4
def stopface(z):
 return 58.15-STOP_GAP+STOP_SLOPE*(z-12.20)
def stopper(x):
 # Print from Z=28 downwards. The last few layers recede into the nose.
 w=STOP_WIDTH
 a=strip(x,w,[(stopface(10.1),10.1),(stopface(13.35),13.35),
   (57.28,14.9),(57.28,26.02),(53.75,26.02),(53.75,17.4),
   (54.5,10.1)])
 a=soften(a,.5,lambda b:b[3]-b[0]>w-.01 and b[2]==10.1)
 a=soften(a,.85,lambda b:b[3]-b[0]>w-.01 and b[2] in (13.35,14.90,17.4))
 # Two 2 mm stiffeners. The cut-down test piece contains the full root.
 ribs=[strip(x+d,2.,[(54.4,12.6),(54.95,12.6),(54.95,26.02),
              (51.65,26.02),(51.65,24.7)]) for d in (-4.55,4.55)]
 return add(a,*ribs)
def stops():
 return both([stopper(x) for x in centres])
def back(seat=0.):
 return add(backstock(),*both([spring(x,seat) for x in centres]),*stops())
def coupon(s):
 return common(s,box(40.,51.4,-4.,44.5,14.,34.))
if __name__=='__main__':
 a=frame();b=back();seated=back(PRELOAD)
 for name,s in [('SeatedRear',seated),('SnapFront',a),('SnapRear',b),('TryFront',coupon(a)),('TryRear',coupon(b))]:
  check(name,s);BRepTools.Write_s(s,name+'.brep')
 loose=common(a,b)
 print('free-state interference at clips',[(bb(i),vol(i)) for i in sub(loose)])
 assert len(list(sub(loose)))==4 and vol(loose)>0
 c=common(a,seated);print('seated overlap',vol(c));assert abs(vol(c))<1e-6
