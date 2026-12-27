from design import *
import design,inspect
from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections
def loop(style,z,off):
 # Parallel contours about the seam, mitered with short tangent arcs or full R15.
 sx,sy=104-off,63-off
 if style=='Star':
  r=4.2-off
  j=9.2+4.2*(sqrt(2)-1)
  cx,cy=sx-r,sy-r
  arcs=[(cx,63-j),(104-j,cy),(-104+j,cy),(-cx,63-j),(-cx,-63+j),(-104+j,-cy),(104-j,-cy),(cx,-63+j)]
 else:
  r=15-off;arcs=[(89,48),(-89,48),(-89,-48),(89,-48)]
 w=BRepBuilderAPI_MakeWire()
 for i,(x,y) in enumerate(arcs):
  def p(q):
   t=(q+i)*2*pi/len(arcs)
   return (x+r*cos(t),y+r*sin(t),z)
  if i==0:first=p(0)
  else:w.Add(line(last,p(0)))
  last=p(1);w.Add(arc(p(0),p(.5),last))
 w.Add(line(last,first))
 return w.Wire()
def skin(style,levels):
 body=BRepOffsetAPI_ThruSections(True,True,1.e-7)
 body.CheckCompatibility(False)
 for z,d in levels:body.AddWire(loop(style,z,d))
 body.Build();assert body.IsDone()
 return body.Shape()
sections={
 'Star':(
   [(-3.6,2.45),(-.45,0),(8.10,0),(9,.62)],
   [(9,.62),(9.90,0),(26.95,0),(28,.50)]),
 'Water':(
   [(-3.6,2.64),(-2.16,1.42),(-.95,.59),(.15,.13),(1.,0),(8.4,0),(9,.42)],
   [(9,.42),(9.6,0),(21.28,0),(21.9,.4),(22.26,.4),(22.88,0),(23.90,0),(24.52,.4),(24.88,.4),(25.50,0),(26.65,0),(27.25,.07),(28,.50)])}
def lip():
 tool=BRepOffsetAPI_ThruSections(True,True,1.e-7)
 tool.CheckCompatibility(False)
 for z,d in [(-4.,1.2),(-2.4,0)]:
  wire=loop('Water',z,0) if False else None
  # Outer wire of prolate rectangle made exactly parallel to inner opening.
  prof=rr(184+2*d,101.6+2*d,7.2+d,z,z+.1)
  from OCP.TopAbs import TopAbs_WIRE
  wire=next(TopoDS.Wire(w) for w in sub(prof,TopAbs_WIRE) if bb(w)[2]==bb(w)[5]==z)
  tool.AddWire(wire)
 tool.Build();assert tool.IsDone()
 return tool.Shape()
def make(style,front):
 old=bezel if front else cover
 code=inspect.getsource(old)
 text='def go():\n a=skin(style,levels)\n'+code[code.index(' a=cut(a,rr('):]
 if front:
  text=text[:text.index(' a=soften(a,.95')]+' a=cut(a,lip())\n'+text[text.index(' a=outlets(a)'):]
 env={**globals(),'style':style,'levels':sections[style][0 if front else 1]}
 exec(text,env);return env['go']()
def blank():
 # Flat sheet plus a face that fills the outer reveal up to 0.10mm from the side.
 tongue=rr(93.1,21.3,1.25,0,2.6,3,12)
 tongue=rim(tongue,0,.28,True)
 face=rr(88.30,18.10,2.45,2.40,4.60,3,12)
 face=rim(face,4.60,.18,True)
 return add(tongue,face)
if __name__=='__main__':
 for name,t in [('Blank',blank())]:
  check(name,t);BRepTools.Write_s(t,name+'.brep')
 for style in ('Star','Water'):
  for front in [True,False]:
   name=style+('Front' if front else 'Rear')
   t=make(style,front);check(name,t)
   BRepTools.Write_s(t,name+'.brep')
