from design import *
import design,inspect
def passage():
 # Lower shoulders are open for assembly. 5.0 mm clear, R2.40 shoulders and 45 degree crown.
 w=BRepBuilderAPI_MakeWire()
 def p(x,z):return (x,60,z)
 a=2.5;h=2.50;r=2.40;u=a-r+r*k;v=h+r*k
 r=.55
 b=a+r;z0=.18+r*k;q=b-r*k
 def at(x,z,ang):return p(x+r*cos(radians(ang)),z+r*sin(radians(ang)))
 def ln(a,b): w.Add(line(a,b))
 def ar(x,z,a,b):w.Add(arc(at(x,z,a),at(x,z,(a+b)/2),at(x,z,b)))
 ln(p(-q,.18),p(-q-3.18,-3));ln(p(-q-3.18,-3),p(q+3.18,-3));ln(p(q+3.18,-3),p(q,.18))
 ar(b,z0,225,180);ln(p(a,z0),p(a,h));r=2.40;ar(a-r,h,0,45)
 ln(p(u,v),p(0,u+v));ln(p(0,u+v),p(-u,v))
 ar(r-a,h,135,180);ln(p(-a,h),p(-a,z0));r=.55;ar(-b,z0,0 , -45)
 return extrude(w.Wire(),0,13,0)
def roundoff(s):
 def select(q):
  return abs(q[4]-q[1])<.0001 and (abs(q[1]-68.76)<.0001 or abs(q[1]-65.40)<.0001) and abs(abs(q[0])-2.5)<.0001 and q[0]==q[3] and abs(q[5]-2.5)<.0001
 return soften(s,.38,select)
def stand():
 # Same vertical flutes and full-height exhaust tooling as the first Guard.
 env=dict(vars(design),power_exit=passage,eased=roundoff)
 exec(inspect.getsource(base),env)
 return env['base']()
if __name__=='__main__':
 s=stand();check('RibBase',s);BRepTools.Write_s(s,'RibBase.brep')
