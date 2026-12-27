"""AC07 mating connector envelopes. All coordinates mm. Male shroud opens in +Y.
Two pitches are project inputs, not an exact manufacturer's locking geometry.
"""
from snap import *
from OCP.BRepOffsetAPI import BRepOffsetAPI_MakePipe
from OCP.gp import gp_Circ
from OCP.BRepExtrema import BRepExtrema_DistShapeShape as Dist
import rebuild as io
import json
out=Path(__file__).resolve().parent/'Rebuilt';io.out=out
if __name__=='__main__':
 (out/'STEP').mkdir(parents=True,exist_ok=True);os.chdir(out)
colors=['F9F6EB','D2E4DE','C8963A','AA402B','252E39','F39941','E9D188','7E67B9','007D6F','78959B','BFCACD','FE611F','3D5548','C7C0B2']
io.palette[:]=colors
def vec(a,b):return tuple(q-p for p,q in zip(a,b))
def plus(p,d,k=1.):return tuple(x+k*y for x,y in zip(p,d))
def unit(d):return tuple(x/hypot(*d) for x in d)
def cable(q,r):
 # Swept circular section along C1 line/arc centreline. Clip tangencies by adjacent leg.
 a=q[0];w=BRepBuilderAPI_MakeWire()
 for A,B,C in zip(q,q[1:],q[2:]):
  u=unit(vec(B,A));v=unit(vec(B,C));ang=acos(max(-1,min(1,sum(e*f for e,f in zip(u,v)))))
  if pi-ang<.001:continue
  d=.474*min(dist(A,B),dist(B,C));rr=d*tan(ang/2)
  assert rr>r,(q,B,rr)
  p=plus(B,u,d);t=plus(B,v,d);b=plus(B,unit(plus(u,v)),d*(1-sin(ang/2))/cos(ang/2))
  w.Add(line(a,p));w.Add(arc(p,b,t));a=t
 w.Add(line(a,q[-1]))
 ring=gp_Circ(gp_Ax2(P(*q[0]),gp_Dir(*vec(q[0],q[1]))),r)
 f=BRepBuilderAPI_MakeFace(BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(ring).Edge()).Wire()).Face()
 s=BRepOffsetAPI_MakePipe(w.Wire(),f).Shape()
 assert len(list(sub(s)))==1 and BRepCheck_Analyzer(s).IsValid()
 return s
def pads(n):return [(j-(n-1)/2)*(2. if n==4 else 2.54) for j in range(n)]
def housing(n,male=True,pop=None):
 pitch=2. if n==4 else 2.54;stripw=(n-1)*pitch
 w=stripw+(3.60 if n==4 else 4.40)
 h=3.66 if n==4 else 4.48
 def cen(y0,y1,w,h,z=0,x=0):return box(x-w/2,y0,z-h/2,w,y1-y0,h)
 xs=pads(n);parts=[]
 if pop is None:pop=list(range(n))
 if male:
  a=cen(-7.4,0,w+2.0,h+1.94)
  a=soften(a,.35,lambda b:b[4]-b[1]>7.39)
  a=cut(a,cen(-5.1,.3,w+.34,h+.34))
  a=cut(a,cen(-2.8,.3,w*.48,1.52,h/2+.75))
  a=add(a,cen(-6.7,-5.68,w+2.56,h+2.30))
  a=cut(a,*[cen(-7.5,-4.8,1.22,1.22,0,x) for x in xs])
  parts.append(('M / shroud',a,1))
  for i,x in enumerate(xs):
   t=cen(-7.4,-.55,.64,.64,0,x)
   t=soften(t,.13,lambda b:b[1]==b[4]==-.55,True)
   t=add(t,cen(-7.15,-5.29,1.11,1.11,0,x))
   parts.append(('M / pin '+str(i+1),t,2))
 else:
  a=cen(-4.5,4.25,w,h)
  a=soften(a,.22,lambda b:b[1]==b[4]==-4.5,True)
  a=add(a,cen(.22,1.03,w+1.04,h+.84),cen(.75,3.92,w*.42,.76,h/2+.32))
  a=add(a,cen(1.16,1.90,w*.42,.38,h/2+.85))
  a=cut(a,*[cen(-4.8,4.5,1.52,1.53,0,x) for x in xs])
  a=cut(a,*[cen(2.22,3.61,.92,2.9,1.98,x) for x in xs])
  parts.append(('F / keyed housing',a,0))
  for i,x in enumerate(xs):
   if i not in pop:continue
   t=cut(cen(-4.23,3.74,1.40,1.40,0,x),cen(-4.35,3.82,1.04,1.04,0,x))
   t=add(t,cen(3.65,4.25,1.38,1.38,0,x))
   parts.append(('F / sleeve '+str(i+1),t,2))
 return parts
def at(rows,xyz=(0,0,0),angle=0,prefix=''):
 return [(prefix+n,move(turn(s,(0,0,1),angle),*xyz),m) for n,s,m in rows]
def shape(rows):return compound([s for n,s,m in rows])
def bench(n,span,cutend=False,fun=False):
 name='A03' if n==4 else 'F02'
 plugs=[] if cutend else at(housing(n,False),(0,-span/2-4.25,0),prefix=name+' ')
 plugs+=at(housing(n),(0,span/2+7.4,0),prefix=name+' ')
 for j,x in enumerate(pads(n)):
  if cutend:plugs.append(('Exposed core '+str(j+1),move(turn(cyl(0,0,.26,0,3.1),(1,0,0),90),x,-span/2,0),2))
  pts=[(x,-span/2,0),(x,span/2,0)]
  if fun:pts=[(x,-span/2,0),(x,-span*.32,0),(x*.74,-span*.16,1.),(x*.75,span*.13,1.),(x,span*.32,0),(x,span/2,0)]
  plugs.append((name+' lead '+str(j+1),cable(pts,.5 if n==4 else .62),[3,4,4,3][j]))
 return plugs
def dump(name,rows):
 with open(name+'.bin','wb') as f:
  for i,(n,s,m) in enumerate(rows):
   for tri in io.triangles(s,.008,.13):
    f.write(struct.pack('<ii9f',i,m,*sum(tri,())))
def pairtest(rows,name):
 for i,(n,s,m) in enumerate(rows):
  assert BRepCheck_Analyzer(s).IsValid(),n
  for t,o,j in rows[i+1:]:
   b,d=bb(s),bb(o)
   if any(b[q+3]<=d[q]+.00001 or d[q+3]<=b[q]+.00001 for q in range(3)):continue
   v=abs(vol(common(s,o)))
   if v>1.e-5:print('CLASH',n,t,v)
   assert v<1.e-5,(n,t,v)
 print(name,len(rows),'ok')
if __name__=='__main__':
 for n,nm in [(4,'A03_4P_P200'),(2,'F02_2P_XH254')]:
  A=housing(n);B=housing(n,False)
  pairtest(A+B,nm)
  io.step(nm+'_Mated',A+B,nm+' / inline reference')
  io.step(nm+'_Extension',bench(n,150),nm+' / 150 mm between housings')
  dump(nm+'_M',A);dump(nm+'_F',B);dump(nm+'_Mated',A+B)
  dump(nm+'_Exploded',A+at(B,(0,10,0)))
  dump(nm+'_Cable',bench(n,34,fun=True))
  if n==2:dump('pigtail',bench(n,34,True,True))
