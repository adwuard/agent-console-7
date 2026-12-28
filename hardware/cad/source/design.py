"""Zero-DISP-7A desktop case. All lengths in mm. OCCT 8 Python bindings."""
from look import *
from math import *
from OCP.gp import gp_Trsf,gp_Dir,gp_Vec,gp_Ax1,gp_Ax2,gp_Pnt
from OCP.TopLoc import TopLoc_Location
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism,BRepPrimAPI_MakeCone
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Fuse,BRepAlgoAPI_Common
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeFace,BRepBuilderAPI_MakePolygon
from OCP.BRepFilletAPI import BRepFilletAPI_MakeFillet,BRepFilletAPI_MakeChamfer
from OCP.GC import GC_MakeArcOfCircle
from OCP.Geom import Geom_BezierCurve
from OCP.collections import Array1_gp_Pnt
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.TopoDS import TopoDS_Compound
from OCP.BRepMesh import BRepMesh_IncrementalMesh
from OCP.BRep import BRep_Tool
from OCP.TopAbs import TopAbs_REVERSED
import time,struct
from pathlib import Path
t0=time.time()
def log(*a): print(round(time.time()-t0,1),*a,flush=True)
def compound(shapes):
 b=BRep_Builder(); c=TopoDS_Compound(); b.MakeCompound(c)
 for s in shapes:b.Add(c,s)
 return c
def boolean(A,B,op):
 b=op(A,B)
 if not b.IsDone(): raise RuntimeError('boolean failed')
 return b.Shape()
def cut(a,*b):return boolean(a,b[0] if len(b)==1 else compound(b),BRepAlgoAPI_Cut)
def add(a,*b):return boolean(a,b[0] if len(b)==1 else compound(b),BRepAlgoAPI_Fuse)
def common(a,b):return boolean(a,b,BRepAlgoAPI_Common)
P=gp_Pnt
def box(x,y,z,l,d,h):return BRepPrimAPI_MakeBox(P(x,y,z),l,d,h).Shape()
def cyl(x,y,r,a,b):return BRepPrimAPI_MakeCylinder(gp_Ax2(P(x,y,a),gp_Dir(0,0,1)),r,b-a).Shape()
def cone(x,y,r1,r2,a,b):return BRepPrimAPI_MakeCone(gp_Ax2(P(x,y,a),gp_Dir(0,0,1)),r1,r2,b-a).Shape()
def pose(*p):
 t=gp_Trsf(); t.SetValues(*p);return t
def tr(s,t):return s.Moved(TopLoc_Location(t))
def move(s,x,y,z):
 t=gp_Trsf();t.SetTranslation(gp_Vec(x,y,z));return tr(s,t)
def turn(s,axis,deg):
 t=gp_Trsf();t.SetRotation(gp_Ax1(P(),gp_Dir(*axis)),radians(deg));return tr(s,t)
def edges(s):return (TopoDS.Edge(e) for e in sub(s,TopAbs_EDGE))
def soften(s,r,select,ch=False,one=False):
 b=(BRepFilletAPI_MakeChamfer if ch else BRepFilletAPI_MakeFillet)(s)
 count=0;seen=set()
 for e in edges(s):
  m=bb(e)
  if m in seen or not select(m):continue
  b.Add(r,e);count+=1;seen.add(m)
  if one:break
 assert count
 b.Build()
 if not b.IsDone():raise RuntimeError(('edge finish',r,count))
 return b.Shape()
def rim(s,z,r,ch=False):
 return soften(s,r,lambda b:abs(b[2]-z)<1e-4 and abs(b[5]-z)<1e-4,ch,True)
def line(a,b):return BRepBuilderAPI_MakeEdge(P(*a),P(*b)).Edge()
def arc(a,b,c):return BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(P(*a),P(*b),P(*c)).Value()).Edge()
def extrude(w,x,y,z):
 return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(w).Face(),gp_Vec(x,y,z)).Shape()
def rr(width,height,r,z0,z1,x=0,y=0):
 a,b=width/2-r,height/2-r
 assert min(a,b)>=-1e-6
 w=BRepBuilderAPI_MakeWire()
 for i,(u,v) in enumerate([(a,b),(-a,b),(-a,-b),(a,-b)]):
  def p(t):return (x+u+r*cos(t),y+v+r*sin(t),z0)
  t=i*pi/2
  if i==0:first=p(t)
  elif dist(last,p(t))>1e-6:w.Add(line(last,p(t)))
  last=p(t+pi/2);w.Add(arc(p(t),p(t+pi/4),last))
 if dist(last,first)>1e-6:w.Add(line(last,first))
 return extrude(w.Wire(),0,0,z1-z0)
k=sqrt(.5)
H=91*k+9
# HW1.2 local axes in the source STEP: u=-X, v=1.02-Z, w=-Y. The front faces desk -Y.
world=pose(-1,0,0,0, 0,k,k,0, 0,k,-k,H)
ref2local=pose(-1,0,0,0, 0,0,-1,1.02, 0,-1,0,0)
def desk(s):return tr(s,world)
def local(s):return tr(s,world.Inverted())
M2_PILOT=1.80
M3_PILOT=2.85  # M3 x 0.35, directly threaded into the printed bosses
def m3_lead(x,y,z):
 # Hold the opening at Ø3.70 and the entry depth at 0.50 mm.
 # Continue the cutter another 0.10 mm beyond the face.
 r=M3_PILOT/2
 return cone(x,y,r,r+(1.85-r)*1.2,z,z+.60)
xs=[(x,y) for x in [-87,0,87] for y in [-58.7,58.7]]
mount=[(x,y) for x in [-35,35] for y in [-40,-12]]
# w extent of the cable openings. Round both ends, and open at the parting plane.
def panel_pose(s):
 # HW1.2. In the screen-local plane, rear view +X maps to the user's left.
 # Rotate the purchased module and its interface features as a rigid group.
 return turn(s,(0,0,1),180)
def outlets(a,rear=False):
 # Transform the tools only. The base screw pattern, vents and window stay put.
 # The capture channel opens along w at the parting line. Inside cheeks are
 # grown locally to avoid the 2.5 mm wall opening the groove into the cavity.
 if rear:
  a=add(a,panel_pose(rr(4.4,97.8,1.,20.25,26.05,99.65,3)))
  a=add(a,*[panel_pose(rr(4.4,5.4,1.,9,20.75,99.65,v)) for v in [-43.2,49.2]])
 side=pose(0,0,1,0,1,0,0,0,0,1,0,0)
 io=tr(rr(89,18.8,2.8,84,110,3,12),side)
 track=tr(rr(93.8,22.,1.6,99.,102.2,3,12),side)
 return cut(cut(a,panel_pose(io)),panel_pose(track))

def via_y(x,z,r,y1,y2):
 return tr(cyl(x,-z,r,y1,y2),pose(1,0,0,0,0,0,1,0,0,-1,0,0))
# A longitudinal cradle on a pair of cross-tunnels for 2.5 mm cable ties.
# Both tunnels are open across the sides. The moulded bridge above each
# tunnel has 2mm minimum section. Dressed ends of the groove relieve the jacket.
def saddle(stand=False):
 h=-1.8 if stand else -.15
 a=box(-2.9,-6.6,h,5.8,13.4,6.-h)
 a=cut(a,via_y(0,7.7,3.7,-8,8))
 a=soften(a,.5,lambda q:q[2]>3.9 and q[5]<5.6)
 for cy in (-3.05,3.05):
  opening=tr(rr(3.5,2,.38,-6,6,cy,1),pose(0,0,1,0,1,0,0,0,0,1,0,0))
  a=cut(a,opening)
 a=soften(a,.32,lambda q:abs(q[0])==2.9 and q[0]==q[3] and 1.29<abs(q[1])<4.81 and abs(q[4])<4.81 and q[2]>1.95 and q[5]<2.05)
 return a
def guide_saddle(s):
 return tr(s,pose(1,0,0,39.52,0,0,-1,16.82,0,1,0,-6.6))
def lid_saddle(s):
 return move(s,0,42.5,0)
def comb():
 # Continuous rectangular tongue along the back and ends. The front edge
 # remains segmented so all five preterminated leads load from the open seam.
 s=rr(93.1,21.3,1.25,0,2.6,3,12)
 for v,w,r in [(-32.45,10.2,3),(-17.15,9.1,3.25),(2.52,9.1,3.25),(21.95,11.2,4),(39.52,9.57,3.25)]:
  s=cut(s,rr(2*r,w+r+5,r,-1,4,v,(w+r-5)/2))
 s=soften(s,.25,lambda q:q[2]==q[5]==2.6,True)
 s=add(s,guide_saddle(saddle(True)))
 return s
def comb_local(s):
 return panel_pose(tr(s,pose(0,0,1,99.3,1,0,0,0,0,1,0,0)))
def bezel():
 a=rr(208,126,15,-3.6,9)
 a=rim(a,-3.6,2.1,True); a=rim(a,9,.55,True)
 a=cut(a,rr(194.1,111.9,8.45,-1.1,12))
 a=cut(a,rr(184,101.6,7.2,-6,5))
 a=soften(a,.95,lambda b: b[2]==b[5]==-3.6 and abs(b[0])<93 and abs(b[1])<52,True,True)
 a=outlets(a)
 a=cut(a,*[cyl(x,y,M2_PILOT/2,1.75,10) for x,y in xs])
 a=cut(a,*[cone(x,y,M2_PILOT/2,M2_PILOT/2+.50,8.60,9.1) for x,y in xs])
 return a
# Contact pads on the black border. The glass is isolated by separate soft tape.
lands=[(x,y,6.6,5.4) for x in [-89.8,89.8] for y in [-49.7,50.5]]
lands+=[(0,53.65,24,2.4),(0,-51.6,24,4.8),(-90,0,6,15)]
lands=[(-x,-y,w,h) for x,y,w,h in lands]  # follow glass + FPC
def vents(d1,d2,clear=0):
 out=[]
 for i in range(-9,10):
  for h,y in [(23,25),(15,-26)]:
   if clear and i==-6 and y<0:
    out.append(rr(3.60,h+.8,1.8,d1,d2,-42,y));continue
   out.append(rr(3.6+clear,h+clear,1.8+clear/2,d1,d2,7*i,y))
 return out
def through_window(low,high,margin=0):
 # Rounded lower corners. A shallow pointed roof supports the sloping shell.
 y=-14+0.0-margin
 a=15+margin
 tip=9.55+margin*sqrt(1+.72**2)
 h=tip-.72*a
 r=3+margin
 w=BRepBuilderAPI_MakeWire()
 def p(x,v):return (x,v,low)
 w.Add(line(p(-a+r,y),p(a-r,y)))
 w.Add(arc(p(a-r,y),p(a-r+r*k,y+r-r*k),p(a,y+r)))
 w.Add(line(p(a,y+r),p(a,h)))
 w.Add(line(p(a,h),p(0,tip)))
 w.Add(line(p(0,tip),p(-a,h)))
 w.Add(line(p(-a,h),p(-a,y+r)))
 w.Add(arc(p(-a,y+r),p(-a+r-r*k,y+r-r*k),p(-a+r,y)))
 cutout=extrude(w.Wire(),0,0,high-low)
 return soften(cutout,2.80+margin,lambda b:abs(b[0])>a-.01 and abs(b[1]-h)<.01 and b[5]-b[2]>high-low-.01)

def cover():
 a=rr(208,126,15,9,28)
 a=rim(a,28,2.9); a=rim(a,9,.55,True)
 a=cut(a,rr(203.0,121.0,12.5,7,25.8))
 a=outlets(a,True)
 a=add(a,*[rr(7.1,9.2,1.4,9,26.1,x,y/abs(y)*57.25) for x,y in xs])
 a=add(a,*[rr(w,h,min(1,h/2),.95,26.2,x,y) for x,y,w,h in lands])
 a=cut(a,*[cyl(x,y,1.25,8,30) for x,y in xs])
 a=cut(a,*[cyl(x,y,3.0,23.5,31) for x,y in xs])
 a=add(a,*[cyl(x,y,5.0,18.6,26.1) for x,y in mount])
 a=cut(a,*[cyl(x,y,M3_PILOT/2,20.1,29) for x,y in mount])
 a=cut(a,*[m3_lead(x,y,27.5) for x,y in mount])
 a=cut(a,*vents(24,29))
 a=cut(a,through_window(24,30))
 a=soften(a,.80,lambda b: b[2]==b[5]==25.8 and abs(b[0])<=15.01 and abs(b[1]+14)<.01 and b[3]-b[0]>20,one=True)
 return a
# Each wave is a pair of tangent cubic Bezier segments. Also wave the corner radii.
def ripple():
 width,depth,r,cy=164,87,20,24.5
 a=width/2-r;b=depth/2-r
 w=BRepBuilderAPI_MakeWire();n=0
 def segment(N,func):
  nonlocal n
  for j in range(N*2):
   if N==20 and n-j==10 and 14<=j<26:
    if j==14:w.Add(line((18.6,68.76,0),(-18.6,68.76,0)))
    n+=1; continue
   pp=Array1_gp_Pnt(1,4)
   for i in range(2):
    amp=.76*(-1)**(n+i)
    if N==20 and 14<=j+i<=26 and n-j==10:amp=.76
    x,y,dx,dy=func((j+i)/(N*2),amp)
    pp.SetValue(1+3*i,P(x,cy+y,0));pp.SetValue(2+i,P(x+(1-2*i)*dx/(6*N),cy+y+(1-2*i)*dy/(6*N),0))
   w.Add(BRepBuilderAPI_MakeEdge(Geom_BezierCurve(pp)).Edge())
   n+=1
 for j in range(4):
  u,v=[(a,b),(-a,b),(-a,-b),(a,-b)][j]
  def quarter(t,d):
   ang=(j+t)*pi/2; rad=r+d
   return u+rad*cos(ang),v+rad*sin(ang),-pi/2*rad*sin(ang),pi/2*rad*cos(ang)
  segment(5,quarter)
  if j%2==0:segment(20,lambda t,d:(u*(1-2*t),copysign(b+r+d,v),-2*u,0))
  else:segment(8,lambda t,d:(copysign(a+r+d,u),v*(1-2*t),0,-2*v))
 return extrude(w.Wire(),0,0,130)
def roof(thick):
 a=H-(28+thick)*sqrt(2);b=142-thick*sqrt(2);peak=(b-a)/2
 ww=BRepBuilderAPI_MakePolygon()
 for y,z in [(-25,-3),(76,-3),(76,b-76),(peak,peak+a),(-25,-25+a)]:ww.Add(P(-100,y,z))
 ww.Close()
 s=extrude(ww.Wire(),200,0,0)
 if thick>0:return s  # two straight inner slopes meet at a sharp print ridge
 return soften(s,4.0-thick,lambda q: abs(q[1]-peak)<.001 and abs(q[4]-peak)<.001,one=True)
# Flat adhesive seats with a 53-degree V groove, no blind bridge beneath the pad.
feet=[(x,y) for y in (-9.,58.) for x in (-57.5,57.5)]
def seat(x,y):
 h=cyl(x,y,9.30,-3,5.6)
 return rim(h,5.6,.92,True)
def locator(x,y):
 from OCP.BRepPrimAPI import BRepPrimAPI_MakeRevol
 w=BRepBuilderAPI_MakePolygon()
 for r,z in [(6.25,-.2),(7,.8),(7.75,-.2)]:w.Add(P(x+r,y,z))
 w.Close()
 return BRepPrimAPI_MakeRevol(BRepBuilderAPI_MakeFace(w.Wire()).Face(),gp_Ax1(P(x,y,0),gp_Dir(0,0,1))).Shape()
def pad(x,y):
 return rim(cyl(x,y,6,-2.,0.),-2.,.32)
def exhaust(x,h):
 r=1.6;bottom=37-h/2+r; top=37+h/2
 w=BRepBuilderAPI_MakeWire()
 a=(x-r,bottom,-72); b=(x+r,bottom,-72)
 w.Add(arc(a,(x,bottom-r,-72),b))
 v=[b,(x+r,top-r,-72),(x,top,-72),(x-r,top-r,-72),a]
 for p,q in zip(v,v[1:]):w.Add(line(p,q))
 return tr(extrude(w.Wire(),0,0,11),pose(1,0,0,0,0,0,-1,0,0,1,0,0))
# Traced from the official mark at 3670 x 3700 px. Camera at +Y, right is -X.
# The tool retracts at 45 degrees to form printable shoulders above the glyph.
def emblem():
 scale=24.2/3670.
 def pt(a,b):return ((1835-a)*scale,68.76+.14,37+(1850-b)*scale+.18232558)
 def trace(start,segs):
  prev=pt(*start);w=BRepBuilderAPI_MakeWire()
  for s in segs:
   end=pt(*s[-2:])
   if len(s)==2:e=line(prev,end)
   elif len(s)==4:e=arc(prev,pt(*s[:2]),end)
   else:
    c=Array1_gp_Pnt(1,4)
    for j,p in enumerate([prev,pt(*s[:2]),pt(*s[2:4]),end]):c.SetValue(j+1,P(*p))
    e=BRepBuilderAPI_MakeEdge(Geom_BezierCurve(c)).Edge()
   w.Add(e);prev=end
  return extrude(w.Wire(),0,-.86,-1.12)
 body=trace((0,1340),[
  (0,1083,136,874,438,700),(1476,100),(1710,-34,1960,-34,2194,100),
  (3232,700),(3534,874,3670,1083,3670,1340),(3670,2670),
  (3670,2957,3521,3159,3274,3300),(2582,3700),(2582,3457,2499,3280,2327,3090),
  (2710,3045,3035,2790,3066,2400),(3092,1994,2896,1591,2628,1300),
  (2340,1011,1690,1012,1459,1086),
  (1537,990,1546,882,1447,869),(1344,849,1206,987,1224,1137),
  (1080,999,879,1005,851,1148),(831,1250,926,1302,1036,1291),
  (788,1504,581,2029,604,2400),(632,2783,963,3045,1343,3090),
  (1171,3280,1088,3457,1088,3700),(396,3300),
  (149,3159,0,2957,0,2670),(0,1340)])
 # Rounded radio arcs, slightly separated for the extrusion width.
 waves=[]
 for r in (128,308):
  # ~110 degree arc through top right quadrant
  a,b=radians(112),radians(-22);t=50
  def pos(u,rr):return (2738+rr*cos(u),1203-rr*sin(u))
  def cap(u,q):
   x,y=pos(u,r);return x-q*t*sin(u),y-q*t*cos(u)
  st=pos(a,r+t)
  waves.append(trace(st,[pos((a+b)*.5,r+t)+pos(b,r+t),cap(b,-1)+pos(b,r-t),pos((a+b)*.5,r-t)+pos(a,r-t),cap(a,1)+st]))
 return cut(body,*waves)
fan_x,fan_v,fan_w=-57.5,-28.8,36.50
fan_holes=[(fan_x+i,fan_v+j) for i in (-12,12) for j in (-12,12)]
def fan_pad():
 return desk(box(fan_x-16.5,-76,30.,34.35,76+fan_v+16.5,fan_w-30.))
def power_exit():
 # Insertion from below, 16 x 10 mm clear. The shoulders rise at 45 degrees.
 w=BRepBuilderAPI_MakeWire()
 def p(x,z):return (x,60,z)
 r=2.;u=8-r+r*k; v=10+r*k
 def at(x,z,a):return p(x+r*cos(radians(a)),z+r*sin(radians(a)))
 def ln(a,b): w.Add(line(a,b))
 def ar(x,z,a,b):w.Add(arc(at(x,z,a),at(x,z,(a+b)/2),at(x,z,b)))
 ln(p(-10+2*k,1.2),p(-10+2*k-4.2,-3))
 ln(p(-10+2*k-4.2,-3),p(10-2*k+4.2,-3))
 ln(p(10-2*k+4.2,-3),p(10-2*k,1.2))
 ar(10,1.2+2*k,225,180)
 ln(p(8,1.2+2*k),p(8,10))
 ar(6,10,0,45)
 ln(p(u,v),p(0,u+v));ln(p(0,u+v),p(-u,v))
 ar(-6,10,135,180)
 ln(p(-8,10),p(-8,1.2+2*k))
 ar(-10,1.2+2*k,0,-45)
 return extrude(w.Wire(),0,13,0)
def eased(s):
 def select(q):
  return abs(q[4]-q[1])<.0001 and (abs(q[1]-68.76)<.0001 or abs(q[1]-64.55)<.0001) and abs(abs(q[0])-8)<.0001 and q[0]==q[3] and abs(q[5]-10)<.0001
 return soften(s,1.,select)
bx,by=0.,-7.8
lid_thick=1.8
def strip(x,wide,pts):
 w=BRepBuilderAPI_MakePolygon()
 for y,z in pts:w.Add(P(x-wide/2,y,z))
 w.Close()
 return extrude(w.Wire(),wide,0,0)
def tab(x):
 return strip(x,46.,[(57.5,-.2),(61,-.2),(61,2.25),(64.15,5.4),(64.15,7.1),(58.2,7.1),(57.5,6.4)])
def seat_ramp(x):
 return strip(x,17.5,[(61.55,-2),(66.2,-2),(66.2,5.75),(65.,5.75),(61.55,2.30)])
def post():
 return rr(19.8,21,8.4,-2,13.4,bx,-8.05)
def bore(a):
 a=cut(a,cyl(bx,by,7.05,-2,4.45))
 a=cut(a,cone(bx,by,7.05,6.1,4.45,5.4))
 a=cut(a,cyl(bx,by,M3_PILOT/2,5.38,10.9))
 return a
def lid():
 a=rr(161.6,84.6,18.8,-lid_thick,0,0,24.5)
 a=rim(a,-lid_thick,.5,True)
 # short, captured socket head sits above the underside datum
 a=add(a,rim(cyl(bx,by,6.6,-.2,5.4),5.4,.95,True),tab(-35),tab(35))
 a=cut(a,cyl(bx,by,4.4,-3,3.4))
 a=cut(a,cyl(bx,by,1.8,3.3,6))
 a=cut(a,cone(bx,by,4.85,4.4,-1.8,-1.35))
 # Reinforcing ribs run inward of the fan and both screw access axes.
 for side in (-1,1):
  a=add(a,rr(1.8,65,.85,-.2,1.8,side*21.5,24.5))
  a=add(a,rr(1.8,64,.85,-.2,1.8,side*51,24.5))
 a=cut(a,*[move(locator(*p),0,0,-lid_thick) for p in feet])
 return a
# All mounts follow the external solid in Speaker_5W_8Ohm_100mm_45mm_2.stp.
def centerbox(x,y,z,w,d,h):
 return box(x-w/2,y-d/2,z,w,d,h)
def bridge(x):
 return cut(rr(34.6,11,2.8,59.75,63.35,x*46.7,51.5),cyl(x*59.1,51.5,1.8,59,64))
def revised():
 s=add(lid(),lid_saddle(saddle()))
 for side in [-1,1]:
  upright=rr(9.8,11.4,2.7,-.1,59.75,side*59.1,51.5)
  # open-top cable relief. A 1.5 mm horizontal gap to the post.
  spine=centerbox(52.95*side,48.25,-.1,4.1,24.5,45.)
  upright=add(upright,spine)
  upright=add(upright,centerbox(45.25*side,36.5,-.1,19.5,2.4,45.))
  upright=add(upright,centerbox(52.95*side,61.85,6.94,4.1,3.7,37.96))
  upright=add(upright,centerbox(50.65*side,62.5,6.94,8.7,2.4,37.96))
  upright=add(upright,rr(24.,11.,1.6,-.1,12.25,side*41.8,51.5))
  upright=cut(upright,cyl(side*59.1,51.5,M3_PILOT/2,51.55,60.1))
  upright=cut(upright,m3_lead(side*59.1,51.5,59.25))
  s=add(s,upright)
 return s

def spines():
 # Retain the original 3.6 mm thickness under both screw rows
 return [desk(box(x-5.6,-76,29,11.2,71,2.60)) for x in (-35,35)]

def base():
 s=common(ripple(),roof(0)); log('flutes cut')
 cavity=common(rr(158.8,81.8,17.4,-2,130,0,24.5),roof(2.4))
 cavity=cut(cavity,fan_pad())
 cavity=cut(cavity,*spines())
 cavity=cut(cavity,post(),*[seat_ramp(x) for x in [-49.25,-20.75,20.75,49.25]])
 s=cut(s,cavity); log('cavity')
 s=bore(s); log('boss')
 s=cut(s,*[desk(cyl(x,y,1.8,26,34)) for x,y in mount])
 s=cut(s,*[desk(i) for i in vents(26,38,.8)])
 s=cut(s,desk(through_window(26,34,.45)))
 s=cut(s,*[desk(cyl(x,y,M3_PILOT/2,29.2,37)) for x,y in fan_holes])
 log('roof vents + fan holes')
 # Breathing slots at the back, nested in the valleys.
 vents2=[]
 for i in range(-9,11):
  x=(i-.5)*6.2; h=42-10*(abs(x)/59)**2
  if abs(x)>13:vents2.append(exhaust(x,h))
 s=cut(s,*vents2);log('back vents')
 s=eased(cut(s,power_exit()))
 a=emblem();check('symbol',a)
 s=cut(s,a);log('logo')
 return s
def check(name,s):
 log(name,bb(s),round(vol(s),2),'solids',len(list(sub(s))),'faces',len(list(sub(s,TopAbs_FACE))))
 assert len(list(sub(s)))==1
 good=BRepCheck_Analyzer(s).IsValid()
 log(name,'BRep valid',good)
 assert good
def load(name):return read_brep(name+'.brep')
if __name__=='__main__':
 for name,f in [('lid',revised),('bezel',bezel),('cover',cover),('base',base),('comb',comb)]:
  if len(sys.argv)>1 and name not in sys.argv:continue
  s=f();BRepTools.Write_s(s,name+'.brep');check(name,s)
