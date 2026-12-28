# Some binary OCP 8 distributions expose nested modules under OCP.OCP.
import sys
try:
 import OCP.OCP as _ocp
except ImportError:
 pass
else:
 for _name, _module in list(sys.modules.items()):
  if _name.startswith('OCP.OCP.'):
   sys.modules.setdefault(_name.replace('OCP.OCP.','OCP.',1),_module)
from OCP.STEPControl import STEPControl_Reader
from OCP.BRepTools import BRepTools
from OCP.TopAbs import TopAbs_SOLID,TopAbs_COMPOUND,TopAbs_EDGE,TopAbs_FACE
from OCP.TopExp import TopExp_Explorer
from OCP.TopoDS import TopoDS,TopoDS_Iterator,TopoDS_Shape
from OCP.BRep import BRep_Builder
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
import os,sys
def read_step(fn):
 s=STEPControl_Reader()
 print(s.ReadFile(fn),flush=True)
 print(s.TransferRoots(),flush=True)
 return s.OneShape()
def read_brep(fn):
 s=TopoDS_Shape()
 assert BRepTools.Read_s(s,fn,BRep_Builder())
 return s
def ref():
 if not os.path.exists('ref.brep'):
  s=read_step(os.getenv('SRC'))
  BRepTools.Write_s(s,'ref.brep')
  return s
 return read_brep('ref.brep')
def children(s):
 it=TopoDS_Iterator(s)
 while it.More():
  yield it.Value()
  it.Next()
def sub(s,t=TopAbs_SOLID):
 ex=TopExp_Explorer(s,t)
 while ex.More():
  yield ex.Current()
  ex.Next()
def bb(s):
 b=Bnd_Box()
 BRepBndLib.AddOptimal_s(s,b,False,False)
 return tuple(0.0 if abs(x)<1e-5 else round(x,4) for x in (b.CornerMin().Coord()+b.CornerMax().Coord()))
def vol(s):
 p=GProp_GProps()
 BRepGProp.VolumeProperties_s(s,p)
 return p.Mass()
def tree(s,i='',d=0):
 cs=list(children(s))
 print(i,s.ShapeType().name[7:],len(cs),len(list(sub(s))),bb(s))
 if d<6 and len(cs)<25 and s.ShapeType()==TopAbs_COMPOUND:
  for n,c in enumerate(cs):tree(c,i+'.'+str(n),d+1)
if __name__=='__main__':
 s=ref()
 tree(s)
 with open('solids.txt','w') as f:
  for i,c in enumerate(sub(s)):
   b=bb(c)
   print(i,round(vol(c),3),*b,'  |',*(round(b[i+3]-b[i],3) for i in range(3)),file=f)
