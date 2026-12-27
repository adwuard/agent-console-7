from design import *
from OCP.XCAFDoc import XCAFDoc_DocumentTool as Doc,XCAFDoc_ColorType
from OCP.TDocStd import TDocStd_Document
from OCP.TCollection import TCollection_ExtendedString as Name
from OCP.TDataStd import TDataStd_Name
from OCP.STEPCAFControl import STEPCAFControl_Writer
from OCP.Quantity import Quantity_Color, Quantity_TOC_sRGB
from OCP.IFSelect import IFSelect_RetDone
from collections import Counter
out=Path(__file__).resolve().parent/"Rebuilt"
palette=['ebe5d9','e0d9cb','98715b','151b23','303b44','8f9ba3','116688','bcc1c4','222424','c59855','278475','444340','44413e']
def step(fn,items,assemblyname=None):
 d=TDocStd_Document(Name('MDTV-XCAF'));st=Doc.ShapeTool_s(d.Main());ct=Doc.ColorTool_s(d.Main())
 def tag(lab,n):TDataStd_Name.Set_s(lab,Name(n))
 if assemblyname:
  root=st.NewShape();tag(root,assemblyname)
 for n,s,m in items:
  l=st.AddShape(s,False);tag(l,n)
  ct.SetColor(l,Quantity_Color(*[v/255 for v in bytes.fromhex(palette[m])],Quantity_TOC_sRGB),XCAFDoc_ColorType.XCAFDoc_ColorGen)
  if assemblyname:tag(st.AddComponent(root,l,TopLoc_Location()),n)
 st.UpdateAssemblies()
 w=STEPCAFControl_Writer();w.SetColorMode(True);w.SetNameMode(True)
 assert w.Transfer(d)
 assert w.Write(str(out/'STEP'/(fn+'.step')))==IFSelect_RetDone
def triangles(s,tol=.022,ang=.14):
 m=BRepMesh_IncrementalMesh(s,tol,False,ang,True)
 assert m.IsDone()
 for ff in sub(s,TopAbs_FACE):
  f=TopoDS.Face(ff);l=TopLoc_Location()
  t=BRep_Tool.Triangulation_s(f,l)
  if t is None:continue
  T=l.Transformation();c=[None]+[t.Node(i).Transformed(T).Coord() for i in range(1,t.NbNodes()+1)]
  rev=f.Orientation()==TopAbs_REVERSED
  for i in range(1,t.NbTriangles()+1):
   a,b,d=t.Triangle(i).Get()
   yield (c[a],c[d],c[b]) if rev else (c[a],c[b],c[d])
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def stl(fn,s):
 fn=out/'STL'/(fn+'.stl')
 with fn.open('wb') as f:
  f.write(b'Zero-DISP-7A / print orientation / millimetres'.ljust(80));f.write(struct.pack('<I',0))
  count=0
  for a,b,c in triangles(s,.013,.1):
   a,b,c=(tuple(0 if abs(q)<1e-8 else q for q in pt) for pt in (a,b,c))
   va=[x-y for x,y in zip(b,a)];vb=[x-y for x,y in zip(c,a)];nc=cross(va,vb);r=hypot(*nc)
   if r<1e-10:continue
   f.write(struct.pack('<12fH',*[x/r for x in nc],*a,*b,*c,0));count+=1
  f.seek(80);f.write(struct.pack('<I',count))
 assert verify_stl(fn)
def verify_stl(fn):
 vs=set();es=Counter(); total=0.
 for *n,_ in struct.iter_unpack('<12fH',fn.read_bytes()[84:]):
  a,b,c=tuple(n[3:6]),tuple(n[6:9]),tuple(n[9:12])
  total+=sum(i*j for i,j in zip(a,cross(b,c)))/6
  vs.update([a,b,c]);es.update([(a,b),(b,c),(c,a)])
 problems=[(a,b) for a,b in es if (es[a,b]!=1 or es[b,a]!=1 or a==b)]
 log(fn.stem,len(vs),'points',es.total()//3,'triangles',len(problems),'edge errors',round(total,3),'mm3',problems[:2])
 return not problems and total>0

if __name__=='__main__':
 from snap import frame,back,coupon
 from rearports import stand
 os.chdir(Path(__file__).resolve().parent)
 for d in ['STL','STEP']:(out/d).mkdir(exist_ok=True,parents=True)
 def make(n,s,m):
  check(n,s);stl(n,s);step(n,[(n,s,m)])
 a,b=frame(),back()
 assert abs(vol(common(a,back(.10))))<1e-6
 make('01_SnapFrame',move(a,0,0,3.6),0)
 make('02_SnapRear_Stop',move(turn(b,(1,0,0),180),0,0,28),1)
 make('Test_Front',move(coupon(a),-62.25,-57.48,3.6),0)
 make('Test_Rear_Stop',turn(move(coupon(b),-62.25,-57.48,-28),(1,0,0),180),1)
 s=stand();make('03_RibBase',s,2)
 make('05_BottomLid',move(revised(),0,-24.5,lid_thick),12)
 part=common(s,box(-16,62,-.1,32,10,20))
 make('Test_Exit',move(part,0,-66.65,0),2)
