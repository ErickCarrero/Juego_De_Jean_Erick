"""Herramientas de modelado y pintura de Brasa. Centimetros, Z arriba, mira hacia -Y."""
import bpy, math, random
from math import sin, cos, pi, tau, exp, sqrt
from mathutils import Vector as V, Matrix, noise as mn
T=Matrix.Identity(4)
def mix(a,b,t): return a+(b-a)*t
def sat(t): return min(1,max(0,t))
def sm(t): t=sat(t); return t*t*(3-2*t)
def interp(l,t):
    u=sat(t)*(len(l)-1); i=min(len(l)-2,int(u)); v=u-i
    f=lambda k:l[min(len(l)-1,max(0,i+k))]
    return f(0)+(f(1)-f(-1))*(.5*v)+(f(-1)*2-f(0)*5+f(1)*4-f(2))*(.5*v*v)+((f(0)-f(1))*3+f(2)-f(-1))*(.5*v*v*v)
def rgb(h): return tuple((q/255)**2.2 for q in bytes.fromhex(h))
class NT:
    def __init__(s,m): s.nt=m.node_tree; s.nt.nodes.clear()
    def n(s,t,**k):
        q=s.nt.nodes.new('ShaderNode'+t)
        for a,b in k.items(): setattr(q,a,b)
        return q
    def l(s,a,b): s.nt.links.new(a,b)
    def math(s,op,a,b=None,c=None):
        q=s.n('Math',operation=op)
        for i,x in enumerate([a,b,c]):
            if x is None: continue
            if isinstance(x,(int,float)): q.inputs[i].default_value=x
            else: s.l(x,q.inputs[i])
        return q.outputs[0]
    def step(s,x,a,b,lo=0,hi=1):
        q=s.n('MapRange',interpolation_type='SMOOTHSTEP')
        s.l(x,q.inputs[0]); q.inputs[1].default_value=a;q.inputs[2].default_value=b;q.inputs[3].default_value=lo;q.inputs[4].default_value=hi
        return q.outputs[0]
    def mix(s,f,a,b,op='MIX'):
        q=s.n('MixRGB',blend_type=op)
        for i,x in enumerate([f,a,b]):
            if isinstance(x,(int,float)): q.inputs[i].default_value=x
            elif isinstance(x,tuple): q.inputs[i].default_value=tuple(x)[:3]+(1,)
            else: s.l(x,q.inputs[i])
        return q.outputs[0]
PASES={}   # un material por entrada
def finish(g,alb,masc,calor):
    """Guarda las tres salidas que se hornean: Color, Mascara y Calor."""
    s=g.n('Emission'); o=g.n('OutputMaterial'); g.l(s.outputs[0],o.inputs[0])
    d={}
    for name,x in (('Color',alb),('Mascara',masc),('Calor',calor)):
        if isinstance(x,tuple):
            q=g.n('RGB'); q.outputs[0].default_value=tuple(x)+(1,); x=q.outputs[0]
        d[name]=x
    PASES[len(PASES)]=(g,s,d)
def junta(g,r,gg,b):
    c=g.n('CombineColor')
    for i,x in enumerate((r,gg,b)):
        if isinstance(x,(int,float)): c.inputs[i].default_value=x
        else: g.l(x,c.inputs[i])
    return c.outputs[0]
def paint(name,base,dark,light,edge=None,metal=0,crack=0,stroke=(.32,.045),amt=(.40,.66),edgeamt=(.535,.575),burn=0):
    """Pintura a brochazos: tres tonos planos, cantos gastados y, en la ceramica, el campo de grietas."""
    m=bpy.data.materials.new(name); m.use_nodes=True; g=NT(m)
    uv=g.n('UVMap',uv_map='uv'); mp=g.n('Mapping'); g.l(uv.outputs[0],mp.inputs[0]); mp.inputs['Scale'].default_value=(stroke[0],stroke[1],1)
    nz=g.n('TexNoise'); g.l(mp.outputs[0],nz.inputs[0]); nz.inputs['Scale'].default_value=1; nz.inputs['Detail'].default_value=3.2; nz.inputs['Distortion'].default_value=.5
    f=nz.outputs[0]
    d=g.step(f,amt[0]-.012,amt[0]+.012); l=g.step(f,amt[1]-.05,amt[1]-.03)
    c=g.mix(d,rgb(dark),rgb(base)); c=g.mix(l,c,rgb(light))
    geo=g.n('NewGeometry'); at=g.n('Attribute',attribute_name='rest')
    pn=g.n('TexNoise'); g.l(at.outputs['Vector'],pn.inputs[0]); pn.inputs['Scale'].default_value=.11
    p=g.math('ADD',geo.outputs['Pointiness'],g.math('MULTIPLY',g.math('SUBTRACT',pn.outputs[0],.5),.10))
    if edge: c=g.mix(g.step(p,*edgeamt),c,rgb(edge))
    c=g.mix(g.step(p,.47,.42),c,tuple(x*.35 for x in rgb(dark)))
    luz=g.math('ADD',.5,g.math('MULTIPLY',g.math('SUBTRACT',f,.5),.55)); calor=(0.,0.,0.)
    if crack:
        w=g.n('TexNoise'); g.l(at.outputs['Vector'],w.inputs[0]); w.inputs['Scale'].default_value=.16; w.inputs['Detail'].default_value=2
        wv=g.n('VectorMath',operation='MULTIPLY_ADD'); g.l(w.outputs['Color'],wv.inputs[0]); wv.inputs[1].default_value=(7,7,7); g.l(at.outputs['Vector'],wv.inputs[2])
        vo=g.n('TexVoronoi',feature='DISTANCE_TO_EDGE'); g.l(wv.outputs[0],vo.inputs[0]); vo.inputs['Scale'].default_value=.058
        ma=g.n('TexNoise'); g.l(at.outputs['Vector'],ma.inputs[0]); ma.inputs['Scale'].default_value=.045; ma.inputs['Detail'].default_value=0
        calor=junta(g,g.math('SUBTRACT',1.,g.math('MULTIPLY',vo.outputs[0],4.)),ma.outputs[0],0.)
    if burn:
        u2=g.n('UVMap',uv_map='nrm'); sx=g.n('SeparateXYZ'); g.l(u2.outputs[0],sx.inputs[0])
        q=g.math('ADD',sx.outputs[1],g.math('MULTIPLY',g.math('SUBTRACT',f,.5),.9))
        c=g.mix(g.step(q,.70,.73),c,rgb('B5541E')); c=g.mix(g.step(q,.82,.85),c,rgb('EE9A32')); c=g.mix(g.step(q,.93,.96),c,rgb('FBDD7C'))
        calor=junta(g,0.,0.,g.step(q,.82,.97,0,.22))
    finish(g,c,junta(g,luz,1.,float(metal)),calor); return m
def glow(name,c0,c1,k,scale=.12):
    m=bpy.data.materials.new(name); m.use_nodes=True; g=NT(m)
    at=g.n('Attribute',attribute_name='rest'); nz=g.n('TexNoise'); g.l(at.outputs['Vector'],nz.inputs[0]); nz.inputs['Scale'].default_value=scale; nz.inputs['Detail'].default_value=3;nz.inputs['Distortion'].default_value=1.2
    finish(g,g.mix(g.step(nz.outputs[0],.36,.62),c0,c1),(.5,0.,0.),(0.,0.,float(k))); return m
W='root'; SALIDA=[]; Q=.5; FUEGO=None; TELA=None
def mesh(n,pts,faces,uvs,mat,th=0,nrm=None,smooth=True,be=0,size=(1,1)):
    pts=[V(p) for p in pts]; wp=[T@p for p in pts]
    vw=[W(p,n) if callable(W) else W for p in wp]
    SALIDA.append(dict(n=n,v=wp,rest=pts,f=faces,uv=uvs,nrm=nrm or uvs,mat=mat,th=th,w=[{q:1.} if isinstance(q,str) else q for q in vw],size=size,fuego=FUEGO,tela=TELA))
def grid(n,fun,nx,ny,mat,cap=False,**kw):
    nx=max(6,round(nx*Q)) if nx>8 else nx; ny=max(3,round(ny*Q)) if ny>4 else ny
    P=[[V(fun(i/nx,j/ny)) for i in range(nx+1)] for j in range(ny+1)]
    mj=ny//2; mi=nx//2
    Lu=sum((P[mj][i+1]-P[mj][i]).length for i in range(nx)); Lv=sum((P[j+1][mi]-P[j][mi]).length for j in range(ny))
    off=random.random()*400
    pts=[p for r in P for p in r]; uv=[(off+i/nx*Lu,off+j/ny*Lv) for j in range(ny+1) for i in range(nx+1)]; nr=[(i/nx,j/ny) for j in range(ny+1) for i in range(nx+1)]
    fs=[(j*(nx+1)+i,j*(nx+1)+i+1,(j+1)*(nx+1)+i+1,(j+1)*(nx+1)+i) for j in range(ny) for i in range(nx)]
    if cap: fs+= [tuple(reversed(range(nx))),tuple(range(ny*(nx+1),ny*(nx+1)+nx))]
    return mesh(n,pts,fs,uv,mat,nrm=nr,size=(Lu,Lv),**kw)
def tube(n,ps,rs,mat,nn=12,steps=0,flat=1,ref=None,**kw):
    ps=[V(p) for p in ps]; steps=steps or max(len(ps)-1,1)*(1 if len(ps)==2 else 7)
    if type(rs) in (int,float): rs=[rs,rs]
    fr=[];p0=None
    for i in range(steps+1):
        t=i/steps;o=interp(ps,t);a=(interp(ps,min(1,t+.001))-interp(ps,max(0,t-.001))).normalized()
        v=V(ref) if ref else p0 if p0 is not None else a.orthogonal()
        w=a.cross(v).normalized();v=w.cross(a).normalized();p0=v;r=max(.02,interp(rs,t));fr.append((o,v*r,w*r*flat))
    def pt(u,t):
        o,x,y=fr[min(steps,round(t*steps))];return o+x*cos(u*tau)+y*sin(u*tau)
    return grid(n,pt,nn,steps,mat,cap=True,**kw)
def path(n,fn,r,mat,k=40,nn=8,**kw): return tube(n,[fn(i/k) for i in range(k+1)],r,mat,nn,k,**kw)
def orb(n,p,r,mat,nn=20,**kw):
    if type(r) in (int,float): r=(r,)*3
    def f(u,t):
        a=u*tau;b=(t-.5)*pi*.999;return V(p)+V((r[0]*cos(b)*sin(a),-r[1]*cos(b)*cos(a),r[2]*sin(b)))
    return grid(n,f,nn,nn//2,mat,**kw)
def lathe(n,prof,mat,nn=48,steps=0,fold=None,arc=(0,1),th=0,**kw):
    """prof: list of (radius_x, radius_y, z, yoff) around local Z."""
    prof=[V(p) for p in [tuple(q)+(0,)*(4-len(q)) for q in prof]]; steps=steps or (len(prof)-1)*6
    def f(u,t):
        q=interp(prof,t);a=tau*mix(arc[0],arc[1],u);k=fold(a,t) if fold else 0
        return V(((q[0]+k)*sin(a),q[3]-(q[1]+k)*cos(a),q[2]))
    return grid(n,f,nn,steps,mat,th=th,**kw)
def frame(o,z,front):
    z=V(z).normalized(); y=-(V(front)-z*V(front).dot(z)).normalized(); x=y.cross(z)
    m=Matrix((x,y,z)).transposed().to_4x4(); m.translation=V(o); return m
def use(m,peso=None):
    """Marco y huesos de lo que se modele a continuacion."""
    global T,W; T=m
    if peso is not None: W=peso
def ik(a,b,l1,l2,pole):
    a,b=V(a),V(b); d=b-a; L=min(d.length,(l1+l2)*.998); d=d.normalized(); b=a+d*L
    x=(l1*l1-l2*l2+L*L)/(2*L); h=sqrt(max(0,l1*l1-x*x)); p=V(pole); p=(p-d*p.dot(d)).normalized()
    return a+d*x+p*h,b
