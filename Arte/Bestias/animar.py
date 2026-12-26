"""Clips de las bestias: poses clave, patas con cinemática inversa y retardo en cola y púas. 30 fps.
blender -b Acechador.blend -P animar.py -- [hoja.png]   Exporta Acciones/AN_*.fbx y, si se pide, una hoja de poses."""
import sys; from pathlib import Path; AQUI=Path(__file__).parent; sys.path.insert(0,str(AQUI))
import bpy, math; from mathutils import Vector as V, Matrix as M, Quaternion as Q, Euler
from math import sin,cos,pi,radians as rd
import importlib
ar=bpy.data.objects['Armature']; NOM=next(o.name[4:] for o in bpy.data.objects if o.name.startswith('SKM_')); H=importlib.import_module(NOM.lower()).HUESOS
R={b.name:b.matrix_local.copy() for b in ar.data.bones}; CAB={n:V(h[0]) for n,h in H.items()}; COL={n:V(h[1]) for n,h in H.items()}; PAD={n:h[2] for n,h in H.items()}
ORD=list(H)
# pata: (muslo, tibia, pie, punto de apoyo, dedos o None)
def patas(*g): return {k+S:(a+S,b+S,c+S,d+S if d in('Pie',) else None) for k,a,b,c,d in g for S in 'DI'}
PATAS={'Acechador':patas(('F','Brazo','Ante','Mano',0),('T','Muslo','Tibia','Meta','Pie')),'Fundidor':patas(('F','Brazo','Ante','Mano',0),('T','Muslo','Tibia','Meta',0)),
       'Centinela':patas(('F','Brazo','Ante','Hoja',0),('T','Muslo','Tibia','Meta','Pie')),'Polilla':{}}[NOM]
s01=lambda x:max(0.,min(1.,x))
def suave(x): x=s01(x); return x*x*(3-2*x)
def rot(p,q): return M.Translation(p)@q.to_matrix().to_4x4()@M.Translation(-p)
def eul(a): return Euler([rd(x) for x in a]).to_quaternion()
def marco(a,b):
    x=a.normalized(); z=x.cross(b).normalized(); return M((x,z.cross(x),z)).transposed()
def pose(c):
    """c: canal -> (rx,ry,rz,x,y,z) para huesos; pata -> (x,y,z,cabeceo,suelta)."""
    D={}; g=lambda n:tuple(c.get(n,()))+(0,)*(6-len(c.get(n,())))
    hechos=set()
    for n in ORD:
        if n in hechos: continue
        P=D[PAD[n]] if PAD[n] else M.Identity(4); v=g(n)
        D[n]=P@M.Translation(V(v[3:6]))@rot(CAB[n],eul(v[:3]))
        for k,(a,b,f,d) in PATAS.items():
            if n!=a: continue
            t=g(k); P=D[PAD[a]]; ball=COL[f].copy(); an=CAB[f]; giro=eul((t[3],0,t[5])); sue=t[4]
            tob=ball+V(t[:3])+giro@(an-ball); q=giro
            if sue>0:
                lib=P@(ball+V(t[:3])+giro@(an-ball)); tob=tob.lerp(lib,sue); q=giro.slerp(P.to_quaternion()@giro,sue)
            h=P@CAB[a]; k0=CAB[b]-CAB[a]; k1=an-CAB[b]; l0,l1=k0.length,k1.length; e=tob-h; d_=max(abs(l0-l1)+1,min(e.length,(l0+l1)*.995)); u=e.normalized(); tob=h+u*d_
            polo=P.to_quaternion()@(k0-(an-CAB[a])*(k0.dot(an-CAB[a])/(an-CAB[a]).length_squared)); polo=polo-u*polo.dot(u); polo.normalize()
            x=(l0*l0-l1*l1+d_*d_)/(2*d_); rod=h+u*x+polo*math.sqrt(max(0,l0*l0-x*x))
            def hueso(A,B,A0,B0,polo0):
                m=(marco(B-A,polo)@marco(B0-A0,polo0).transposed()).to_4x4(); return M.Translation(A)@m@M.Translation(-A0)
            p0=k0-(an-CAB[a])*(k0.dot(an-CAB[a])/(an-CAB[a]).length_squared)
            D[a]=hueso(h,rod,CAB[a],CAB[b],p0); D[b]=hueso(rod,tob,CAB[b],an,p0); D[f]=M.Translation(tob)@q.to_matrix().to_4x4()@M.Translation(-an); hechos|={a,b,f}
            if d:
                w=D[f]@CAB[d]; pt=g(d)[0]; D[d]=M.Translation(w)@(Q().slerp(P.to_quaternion(),sue)@eul((pt,0,0))).to_matrix().to_4x4()@M.Translation(-CAB[d]); hechos.add(d)
    for b in ar.pose.bones:
        n=b.name; W=D[n]@R[n]; p=PAD[n]
        loc=(R[p].inverted()@R[n]).inverted()@((D[p]@R[p]).inverted()@W) if p else R[n].inverted()@W
        b.rotation_mode='QUATERNION'; b.matrix_basis=loc
def claves(t,K):
    """K: [(tiempo,{canal:tupla})]. Interpola suave; un canal ausente vale cero."""
    i=max(0,sum(1 for k in K if k[0]<=t)-1); j=min(i+1,len(K)-1); a,b=K[i],K[j]; f=suave((t-a[0])/(b[0]-a[0])) if b[0]>a[0] else 0; o={}
    for n in set(a[1])|set(b[1]):
        x=tuple(a[1].get(n,()))+(0,)*(6-len(a[1].get(n,()))); y=tuple(b[1].get(n,()))+(0,)*(6-len(b[1].get(n,()))); o[n]=tuple(p+(q-p)*f for p,q in zip(x,y))
    return o
def suma(*cs):
    o={}
    for c in cs:
        for n,v in c.items():
            a=o.get(n,(0,)*6); v=tuple(v)+(0,)*(6-len(v)); o[n]=tuple(x+y for x,y in zip(a,v))
    return o
def paso_pie(f,ap,A,alto,flex=35):
    """Fase 0-1. Apoyo: el pie viaja hacia atrás a velocidad constante; vuelo: vuelve por el aire."""
    f%=1
    if f<ap: return (0,-A+2*A*f/ap,0,0)
    u=(f-ap)/(1-ap); return (0,A-2*A*suave(u),alto*sin(pi*u)**.8,flex*sin(pi*min(1,u*1.25))*(1 if u<.8 else 1))
def ciclo(T,ap,A,alto,fases,cuerpo,flex=35):
    def f(t):
        w=t/T; c={k:paso_pie(w+q,ap,A if k[0]=='T' else A,alto,flex) for k,q in fases.items()}; return suma(c,cuerpo(2*pi*w))
    return T,f,True
CL={}
def clip(n,T,K,extra=None): CL[n]=(T,(lambda t:suma(claves(t,K),extra(t) if extra else {})),False)
def bucle(n,T,f): CL[n]=(T,f,True)
def todas(**k): return k
if NOM=='Acechador':
    cola=lambda w,a=1:{'Cola1':(0,0,7*a*sin(w)),'Cola2':(0,0,11*a*sin(w-.8)),'Cola3':(0,0,15*a*sin(w-1.6))}
    AG={'Raiz':(0,0,0,0,0,-7),'Pecho':(5,0,0),'Cuello':(4,0,0),'Testa':(-9,0,0)}
    bucle('Reposo',3.2,lambda t:suma(AG,cola(2*pi*t/3.2),{'Pecho':(1.2*sin(2*pi*t/1.6),0,0,0,0,.7*sin(2*pi*t/1.6)),'Cuello':(2*sin(2*pi*t/1.6-.6),0,9*sin(2*pi*t/3.2)),'Testa':(0,6*sin(2*pi*t/3.2-.5),5*sin(2*pi*t/3.2)),'Mandibula':(2.5+2.5*sin(2*pi*t/1.6),)}))
    CL['Paso']=ciclo(.96,.62,25,9,dict(TD=0,FD=.25,TI=.5,FI=.75),lambda w:suma(AG,cola(w),{'Raiz':(0,0,0,0,0,-3+1.4*cos(2*w)),'Cadera':(0,3*sin(w),4*cos(w)),'Pecho':(0,-3*sin(w),-4*cos(w)),'Cuello':(2.5*cos(2*w),0,3*cos(w))}))
    CL['Marcha']=ciclo(.5,.36,42,17,dict(TD=0,TI=.13,FD=.5,FI=.63),lambda w:suma(cola(w,.4),{'Raiz':(3*sin(w+.4),0,0,0,0,-6+6*sin(w+2.2)),'Cadera':(-15*cos(w-.4),0,0),'Pecho':(8*cos(w-.4),0,0),'Cuello':(-8*cos(w-.7),0,0),'Testa':(-4-5*cos(w-1),0,0),'Mandibula':(5+3*sin(w),),'Cola1':(12+12*cos(w-1),0,0),'Cola2':(10*cos(w-1.8),0,0)}),52)
    # Mordida: se recoge sobre las ancas, abre la boca de lado y lanza el cuello.
    A1={'Raiz':(0,0,0,0,16,-14),'Pecho':(-10,0,0),'Cuello':(-20,0,14),'Testa':(14,-16,8),'Mandibula':(24,),'Cola1':(-16,0,0),'Cola2':(-14,0,0),'FD':(2,6,0,0),'FI':(-2,2,0,0)}
    A2={'Raiz':(4,0,0,0,-32,-13),'Pecho':(8,0,0),'Cuello':(20,0,-12),'Testa':(-16,14,-8),'Mandibula':(34,),'Cola1':(14,0,0),'Cola2':(16,0,0),'FD':(4,-36,0,0),'FI':(-4,-30,0,0)}
    A3={'Raiz':(4,0,0,0,-28,-15),'Pecho':(10,0,0),'Cuello':(10,0,-26),'Testa':(4,24,-12),'Mandibula':(-6,),'Cola1':(8,0,12),'FD':(4,-36,0,0),'FI':(-4,-30,0,0)}
    clip('Carga0',.5,[(0,AG),(.32,A1),(.4,A1),(.5,A2)]); clip('Ataque0',.6,[(0,A2),(.07,A3),(.2,A3),(.42,{'Raiz':(0,0,0,0,-6,-9),'Cuello':(0,0,8),'Mandibula':(8,),'FD':(0,-8,5,20)}),(.6,AG)])
    # Salto: se aplasta contra el suelo y despega estirado.
    B1={'Raiz':(0,0,0,0,24,-30),'Pecho':(5,0,0),'Cadera':(-8,0,0),'Cuello':(-6,0,0),'Testa':(-10,0,0),'Mandibula':(14,),'Cola1':(-6,0,0),'Cola2':(-2,0,0),'FD':(5,-6,0,0),'FI':(-5,-6,0,0)}
    B2={'Raiz':(-14,0,0,0,-16,8),'Cuello':(4,0,0),'Mandibula':(30,),'Cola1':(12,0,0),'FD':(4,-34,38,-40),'FI':(-4,-28,44,-40),'TD':(0,8,0,30),'TI':(0,8,0,30)}
    B3={'Raiz':(4,0,0,0,-12,30),'Pecho':(4,0,0),'Cadera':(16,0,0),'Cuello':(6,0,0),'Testa':(-10,0,0),'Mandibula':(36,),'Cola1':(-6,0,0),'FD':(6,-52,30,-46),'FI':(-6,-46,34,-46),'TD':(0,52,34,60),'TI':(0,46,38,60)}
    B4={'Raiz':(12,0,0,0,-10,-16),'Pecho':(8,0,0),'Cuello':(14,0,0),'Testa':(-6,0,0),'Mandibula':(-6,),'Cola1':(20,0,0),'Cola2':(14,0,0),'FD':(6,-34,0,0),'FI':(-6,-26,0,0),'TD':(0,-10,16,20),'TI':(0,-4,10,20)}
    clip('Carga1',.6,[(0,AG),(.3,B1),(.5,B1),(.6,B2)],lambda t:{'Raiz':(0,0,0,.8*sin(t*70)*suave((t-.25)/.1)*(t<.5),0,0)}); clip('Ataque1',1.16,[(0,B2),(.13,B3),(.24,B3),(.35,B4),(.5,{**B4,'Raiz':(8,0,0,0,-8,-24),'TD':(0,-6,0,0),'TI':(0,-2,0,0)}),(.8,{'Raiz':(0,0,0,0,-4,-14),'FD':(3,-14,0,0),'Cuello':(0,0,10)}),(1.16,AG)])
    clip('Golpe',.34,[(0,{}),(.05,{'Raiz':(-6,5,0,0,9,-7),'Cuello':(-16,10,18),'Testa':(-8,14,10),'Mandibula':(20,)}),(.34,AG)])
    bucle('Aturdido',2.,lambda t:suma({'Raiz':(4,0,0,0,4,-24),'Cuello':(24,0,0),'Testa':(-4,0,0),'Mandibula':(16,),'Cola1':(-7,0,0),'FD':(12,-4,0,0),'FI':(-12,4,0,0)},cola(pi*t),{'Raiz':(2*sin(2*pi*t),4*sin(pi*t),0,4*sin(pi*t),0,1.5*sin(2*pi*t)),'Cuello':(4*sin(2*pi*t),0,14*sin(pi*t-.5)),'Testa':(0,12*sin(pi*t-1),0)}))
    Z={'Raiz':(0,82,0,-66,0,7),'Pecho':(-6,0,0),'Cuello':(-14,8,0),'Testa':(-6,0,0),'Mandibula':(28,),'Cola1':(0,4,-7),'Cola2':(0,0,-4),'Cola3':(0,0,5),'FD':(-6,-16,6,-30,1),'FI':(4,2,4,-30,1),'TD':(-4,6,6,20,1),'TI':(4,-14,6,20,1)}
    clip('Muerte',1.1,[(0,{}),(.14,{'Raiz':(-14,-12,0,0,10,4),'Cuello':(-26,0,16),'Mandibula':(36,),'FD':(0,-10,24,-20,.2)}),(.42,{**Z,'Raiz':(0,60,0,-52,0,-4)}),(.52,Z),(.62,{**Z,'Raiz':(0,77,0,-64,0,9)}),(.74,Z),(1.1,Z)])
if NOM=='Fundidor':
    cola=lambda w,a=1:{'Cola1':(0,0,8*a*sin(w)),'Cola2':(0,0,13*a*sin(w-.9))}
    resp=lambda w:{'Pecho':(1.3*sin(w),0,0,0,0,.9*sin(w)),'Buche':(0,0,0,0,-1.5*sin(w),-1.5*sin(w)),'Testa':(-1.5*sin(w-.5),0,0),'Mandibula':(3+3*sin(w-.4),)}
    bucle('Reposo',3.6,lambda t:suma(resp(2*pi*t/1.8),cola(2*pi*t/3.6),{'Testa':(0,4*sin(2*pi*t/3.6),10*sin(2*pi*t/3.6-.4))}))
    CL['Paso']=ciclo(1.1,.64,20,8,dict(TD=0,FD=.25,TI=.5,FI=.75),lambda w:suma(cola(w),{'Raiz':(0,2.5*sin(w),0,2.5*sin(w),0,-1+1.6*cos(2*w)),'Cadera':(0,0,5*cos(w)),'Pecho':(0,0,-5*cos(w)),'Testa':(2*cos(2*w),0,5*cos(w)),'Mandibula':(3,)}),25)
    CL['Marcha']=ciclo(.68,.5,40,13,dict(TD=0,FI=.06,TI=.5,FD=.56),lambda w:suma(cola(w,.9),{'Raiz':(0,4*sin(w),0,4*sin(w),0,-2+4*cos(2*w-.6)),'Cadera':(0,0,9*cos(w)),'Pecho':(2*sin(2*w),0,-9*cos(w)),'Testa':(4*cos(2*w),0,9*cos(w)),'Mandibula':(6+4*sin(2*w),)}),32)
    # Escupitajo: hunde la grupa, infla el buche con la cabeza atrás y descarga todo el peso.
    A1={'Raiz':(-9,0,0,0,16,-4),'Cadera':(4,0,0),'Pecho':(-9,0,0),'Buche':(-6,0,0,0,-7,-3),'Testa':(-24,0,0,0,7,3),'Mandibula':(-3,),'Cola1':(14,0,0),'FD':(6,0,0,0),'FI':(-6,0,0,0)}
    A2={'Raiz':(5,0,0,0,-12,-7),'Pecho':(8,0,0),'Testa':(-14,0,0,0,-7,0),'Mandibula':(30,),'Buche':(0,0,0,0,4,4),'Cola1':(-14,0,0),'FD':(6,0,0,0),'FI':(-6,0,0,0)}
    clip('Carga0',.62,[(0,{}),(.4,A1),(.54,A1),(.62,A2)],lambda t:{'Raiz':(0,0,0,.7*sin(t*66)*suave((t-.25)/.2)*(t<.55),0,0),'Buche':(0,0,0,0,-2.5*suave((t-.3)/.2)*(t<.56),0)})
    clip('Ataque0',.7,[(0,A2),(.09,{**A2,'Raiz':(-7,0,0,0,10,0),'Testa':(-12,0,0),'Mandibula':(30,)}),(.3,{'Raiz':(1,0,0,0,2,-4),'Mandibula':(14,),'Testa':(4,0,0),'FD':(6,0,0,0),'FI':(-6,0,0,0)}),(.7,{})])
    clip('Golpe',.34,[(0,{}),(.06,{'Raiz':(-3,4,0,0,6,-4),'Testa':(-10,8,14),'Mandibula':(18,)}),(.34,{})])
    bucle('Aturdido',2.,lambda t:suma({'Raiz':(5,0,0,0,0,-13),'Testa':(2,0,0),'Mandibula':(14,),'FD':(10,-6,0,0),'FI':(-10,-2,0,0)},cola(pi*t,.7),{'Raiz':(1.5*sin(2*pi*t),4*sin(pi*t),0,5*sin(pi*t),0,sin(2*pi*t)),'Testa':(3*sin(2*pi*t),10*sin(pi*t-.8),14*sin(pi*t-.4))}))
    Z={'Raiz':(1,7,0,0,0,-24),'Pecho':(3,0,0),'Testa':(-4,-14,12,0,0,6),'Mandibula':(16,),'Cola1':(-14,0,14),'Cola2':(4,0,20),'FD':(26,-22,2,0,.15,-30),'FI':(-24,-10,2,0,.15,30),'TD':(16,10,0,0,.1),'TI':(-16,4,0,0,.1)}
    clip('Muerte',1.1,[(0,{}),(.2,{'Raiz':(-12,0,0,0,10,6),'Testa':(-28,0,0),'Mandibula':(36,)}),(.48,{**Z,'Raiz':(4,7,0,0,-4,-27)}),(.6,{**Z,'Raiz':(0,6,0,0,0,-20)}),(.74,Z),(1.1,Z)])
if NOM=='Centinela':
    FR={'Raiz':(0,0,0,0,0,-5),'Cuello':(-3,0,0)}
    bucle('Reposo',3.6,lambda t:suma(FR,{'Pecho':(1.6*sin(2*pi*t/1.8),0,0,0,0,1.1*sin(2*pi*t/1.8)),'HombroD':(0,-2.5*sin(2*pi*t/1.8-.3),0),'HombroI':(0,2.5*sin(2*pi*t/1.8-.3),0),'Cuello':(-2*sin(2*pi*t/1.8-.6),0,9*sin(2*pi*t/3.6)),'Testa':(0,6*sin(2*pi*t/3.6-.5),7*sin(2*pi*t/3.6)),'Mandibula':(3+4*sin(2*pi*t/1.8),)}))
    CL['Paso']=ciclo(1.16,.62,34,15,dict(TD=0,FD=.27,TI=.5,FI=.77),lambda w:suma(FR,{'Raiz':(0,2.5*sin(w),0,4*sin(w),0,2.4*cos(2*w)),'Cadera':(0,0,6*cos(w)),'Pecho':(0,0,-9*cos(w)),'Cuello':(3*cos(2*w),0,6*cos(w)),'Mandibula':(3,)}),28)
    CL['Marcha']=ciclo(.62,.42,54,30,dict(TD=0,TI=.12,FD=.5,FI=.62),lambda w:{'Raiz':(5+6*sin(w+.4),0,0,0,0,-10+8*sin(w+2.2)),'Cadera':(-12*cos(w-.4),0,0),'Pecho':(8+9*cos(w-.4),0,0),'Cuello':(-12-8*cos(w-.7),0,0),'Testa':(-4,0,0),'Mandibula':(8+5*sin(w),)},45)
    # Tijera: abre los brazos en cruz y cierra las dos guadañas por delante.
    A1={'Raiz':(-10,0,0,0,10,-2),'Pecho':(-16,0,0),'Cuello':(12,0,0),'Mandibula':(20,),'HombroD':(0,-18,-14),'HombroI':(0,18,14),'FD':(52,34,132,-64,0,58),'FI':(-52,34,132,-64,0,-58)}
    A2={'Raiz':(8,0,0,0,-24,-12),'Pecho':(16,0,0),'Cuello':(-16,0,0),'Mandibula':(28,),'HombroD':(0,4,16),'HombroI':(0,-4,-16),'FD':(-34,-58,74,-66,0,-34),'FI':(34,-58,84,-66,0,34)}
    A3={'Raiz':(10,0,0,0,-24,-16),'Pecho':(20,0,0),'Cuello':(-18,0,0),'Mandibula':(6,),'HombroD':(0,8,24),'HombroI':(0,-8,-24),'FD':(-92,-30,48,-50,0,-62),'FI':(92,-30,60,-50,0,62)}
    clip('Carga0',.5,[(0,FR),(.3,A1),(.4,A1),(.5,A2)]); clip('Ataque0',.62,[(0,A2),(.08,A3),(.2,A3),(.42,{'Raiz':(2,0,0,0,-8,-8),'FD':(0,-14,16,-10),'FI':(0,-10,10,-10)}),(.62,FR)])
    # Carga con la barrena: baja el cuerno, escarba y embiste.
    B1={'Raiz':(6,0,0,0,30,-22),'Pecho':(20,0,0),'Cuello':(14,0,0),'Testa':(8,0,0),'Mandibula':(4,),'FD':(8,-8,0,0),'FI':(-8,6,0,0),'TD':(4,10,0,0)}
    B2={'Raiz':(10,0,0,0,-24,-14),'Pecho':(18,0,0),'Cuello':(2,0,0),'Testa':(-4,0,0),'Mandibula':(14,),'FD':(14,24,44,40),'FI':(-14,14,34,40),'TD':(0,34,0,30),'TI':(0,-14,8,10)}
    B3={'Raiz':(-6,0,0,0,-16,-4),'Pecho':(2,0,0),'Cuello':(-26,0,0),'Testa':(-18,0,0),'Mandibula':(26,),'FD':(16,-24,10,0),'FI':(-16,-30,20,0),'TD':(0,-6,0,0),'TI':(0,24,0,20)}
    clip('Carga1',.72,[(0,FR),(.32,B1),(.6,B1),(.72,B2)],lambda t:{'FD':(0,10*sin(t*24)*suave((t-.28)/.08)*(t<.6),4*abs(sin(t*24))*(.28<t<.6),0),'Raiz':(0,0,0,.9*sin(t*60)*(.3<t<.6),0,0)})
    clip('Ataque1',1.,[(0,B2),(.1,{**B2,'Raiz':(8,0,0,0,-18,-2),'TD':(0,10,18,20),'TI':(0,30,0,30)}),(.32,B3),(.46,B3),(.7,{'Raiz':(4,0,0,0,-6,-14),'FD':(6,-14,0,0),'FI':(-6,-8,0,0)}),(1.,FR)])
    # Salva: se yergue, abre el pecho y dispara el núcleo.
    C1={'Raiz':(-14,0,0,0,18,2),'Pecho':(-22,0,0),'Cuello':(-14,0,0),'Testa':(-10,0,0),'Mandibula':(30,),'HombroD':(0,-14,-20),'HombroI':(0,14,20),'FD':(34,46,74,-20,0,40),'FI':(-34,46,74,-20,0,-40)}
    C2={'Raiz':(4,0,0,0,-14,-8),'Pecho':(6,0,0),'Cuello':(-8,0,0),'Mandibula':(38,),'HombroD':(0,-10,-26),'HombroI':(0,10,26),'FD':(34,30,24,10,0,30),'FI':(-34,30,24,10,0,-30)}
    clip('Carga2',.92,[(0,FR),(.5,C1),(.82,C1),(.92,C2)],lambda t:{'Pecho':(0,0,0,.9*sin(t*62)*suave((t-.4)/.3)*(t<.84),0,0)}); clip('Ataque2',.75,[(0,C2),(.1,{**C2,'Raiz':(-8,0,0,0,10,-2),'Pecho':(-10,0,0)}),(.4,{'Raiz':(0,0,0,0,0,-8),'FD':(8,0,6,0),'FI':(-8,0,6,0)}),(.75,FR)])
    # Pulso: levanta las dos guadañas por encima de la cabeza y las clava.
    E1={'Raiz':(-16,0,0,0,18,8),'Pecho':(-24,0,0),'Cuello':(10,0,0),'Mandibula':(24,),'HombroD':(0,-24,0),'HombroI':(0,24,0),'FD':(-14,-18,214,-118),'FI':(14,-18,214,-118)}
    E2={'Raiz':(16,0,0,0,-12,-26),'Pecho':(22,0,0),'Cuello':(-20,0,0),'Mandibula':(34,),'FD':(-8,-34,-12,4),'FI':(8,-34,-12,4)}
    clip('Carga3',1.23,[(0,FR),(.62,E1),(1.09,E1),(1.23,E2)],lambda t:{'Raiz':(0,0,0,1.1*sin(t*56)*suave((t-.5)/.4)*(t<1.1),0,0)}); clip('Ataque3',.8,[(0,E2),(.06,{**E2,'Raiz':(18,0,0,0,-12,-31)}),(.34,E2),(.8,FR)])
    clip('Golpe',.34,[(0,{}),(.05,{'Raiz':(-3,3,0,0,5,-4),'Pecho':(-6,5,8),'Cuello':(-10,0,14),'Mandibula':(18,)}),(.34,FR)])
    bucle('Aturdido',2.,lambda t:suma({'Raiz':(8,0,0,0,-4,-24),'Pecho':(14,0,0),'Cuello':(20,0,0),'Mandibula':(20,),'FD':(12,-6,0,0),'FI':(-12,4,0,0)},{'Raiz':(1.5*sin(2*pi*t),3*sin(pi*t),0,5*sin(pi*t),0,1.4*sin(2*pi*t)),'Cuello':(4*sin(2*pi*t),0,14*sin(pi*t-.5)),'Testa':(0,12*sin(pi*t-.9),0)}))
    Z={'Raiz':(32,0,6,0,34,-61),'Pecho':(30,0,0),'Cuello':(-14,0,20),'Testa':(-8,20,14),'Mandibula':(24,),'FD':(44,-20,8,66,0,40),'FI':(-50,-4,8,66,0,-40),'TD':(10,30,0,30),'TI':(-10,18,0,30)}
    clip('Muerte',1.5,[(0,{}),(.22,{'Raiz':(-14,0,0,0,16,2),'Pecho':(-20,0,0),'Cuello':(-22,0,0),'Mandibula':(38,),'FD':(30,20,40,0),'FI':(-30,20,30,0)}),(.62,{'Raiz':(12,0,0,0,-6,-44),'Pecho':(12,0,0),'Cuello':(16,0,0),'FD':(20,-10,0,0),'FI':(-20,0,0,0),'TD':(4,14,0,14),'TI':(-4,8,0,14)}),(.98,Z),(1.08,{**Z,'Raiz':(30,0,6,0,32,-55)}),(1.18,Z),(1.5,Z)])
if NOM=='Polilla':
    def aleteo(w,a=1.,ab=0.):
        c={}
        for S,e in (('D',1),('I',-1)):
            f=sin(w); g=sin(w-.75); c['Ala'+S]=(6*a*cos(w),-e*9*a*cos(w),e*(34*a*f+ab)); c['Punta'+S]=(0,0,e*(24*a*g+ab*.3)); c['Vela'+S]=(0,e*6*a*cos(w-.5),e*(27*a*sin(w-.5)+ab*.8)); c['Cinta'+S]=(0,0,e*22*a*sin(w-1.4))
        return c
    cuelga=lambda w,a=1:{'Abd1':(3*a*sin(w-.4),0,2*a*sin(w/2)),'Abd2':(4*a*sin(w-1),0,0),'Abd3':(5*a*sin(w-1.6),0,0),'PataD':(5*a*sin(w-1),0,0),'PataI':(5*a*sin(w-1.3),0,0),'GarraD':(9*a*sin(w-1.8),0,0),'GarraI':(9*a*sin(w-2.1),0,0),'AntenaD':(4*sin(w-.8),3*sin(w/2),0),'AntenaI':(4*sin(w-.8),-3*sin(w/2),0),'BrazoD':(3*sin(w-.7),0,0),'BrazoI':(3*sin(w-.9),0,0)}
    vuelo=lambda w,z=4:{'Raiz':(0,0,0,0,0,-z*cos(w-.3))}
    bucle('Reposo',1.6,lambda t:suma(aleteo(4*pi*t/.8,.9),cuelga(4*pi*t/1.6),vuelo(4*pi*t/.8,2.6),{'Testa':(3*sin(2*pi*t/1.6),6*sin(2*pi*t/1.6),0)}))
    bucle('Marcha',.6,lambda t:suma(aleteo(4*pi*t/.6,1.1,8),cuelga(2*pi*t/.6),vuelo(4*pi*t/.6,2.4),{'Torax':(20,0,0),'Testa':(-16,0,0),'Abd1':(16,0,0),'Abd2':(14,0,0),'Abd3':(8,0,0),'PataD':(26,0,0),'PataI':(26,0,0)}))
    # Aguja: abre los ojos de las alas, recoge el abdomen y lo dispara hacia delante.
    A1={'Raiz':(0,0,0,0,12,9),'Torax':(-14,0,0),'Testa':(12,0,0),'Abd1':(16,0,0),'Abd2':(20,0,0),'Abd3':(8,0,0),'Aguijon':(-16,0,0),'BrazoD':(-26,0,24),'BrazoI':(-26,0,-24),'AlaD':(0,-10,26),'AlaI':(0,10,-26),'PuntaD':(0,0,18),'PuntaI':(0,0,-18),'VelaD':(0,0,22),'VelaI':(0,0,-22)}
    A2={'Raiz':(0,0,0,0,-8,-2),'Torax':(-22,0,0),'Testa':(20,0,0),'Abd1':(-16,0,0),'Abd2':(-12,0,0),'Abd3':(4,0,0),'Aguijon':(32,0,0),'BrazoD':(20,0,10),'BrazoI':(20,0,-10),'AlaD':(0,0,-34),'AlaI':(0,0,34),'PuntaD':(0,0,-26),'PuntaI':(0,0,26),'VelaD':(0,0,-26),'VelaI':(0,0,26)}
    clip('Carga0',.45,[(0,{}),(.26,A1),(.37,A1),(.45,A2)],lambda t:{k+S:(0,0,e*2.2*sin(t*95)) for k in ('Ala','Vela') for S,e in (('D',1),('I',-1))})
    clip('Ataque0',.6,[(0,A2),(.08,{**A2,'Raiz':(0,0,0,0,14,6)}),(.28,{'Raiz':(0,0,0,0,6,2),'Torax':(-4,0,0)}),(.6,{})],lambda t:aleteo(4*pi*t/.6*1.,.9*suave((t-.1)/.2)))
    clip('Golpe',.34,[(0,{}),(.05,{'Raiz':(-14,8,0,0,12,-4),'Testa':(-16,0,14),'AlaD':(0,-16,30),'AlaI':(0,16,-24),'Abd1':(-18,0,0),'Abd2':(-14,0,0)}),(.34,{})],lambda t:aleteo(4*pi*t/.34,.6))
    bucle('Aturdido',2.,lambda t:suma(aleteo(2*pi*t*4,.35,-14),{'Raiz':(10+3*sin(2*pi*t),9*sin(pi*t),0,4*sin(pi*t),0,-3),'Testa':(18,14*sin(pi*t-.6),12*sin(pi*t)),'Abd1':(8+6*sin(2*pi*t-.5),0,0),'AlaD':(0,14,0),'AlaI':(0,-14,0),'AntenaD':(20,0,0),'AntenaI':(20,0,0)}))
    Z={'Raiz':(-6,0,0),'Testa':(-16,14,0),'AlaD':(0,36,-22),'AlaI':(0,-30,16),'PuntaD':(0,12,-18),'PuntaI':(0,-12,18),'VelaD':(0,-20,-30),'VelaI':(0,20,30),'Abd1':(-14,0,0),'Abd2':(-26,0,0),'Abd3':(-30,0,0),'PataD':(-20,0,-16),'PataI':(-26,0,16),'GarraD':(-46,0,0),'GarraI':(-40,0,0),'BrazoD':(-20,0,-20),'BrazoI':(-14,0,20)}
    clip('Muerte',.9,[(0,{}),(.1,{'Raiz':(-20,0,0,0,10,6),'AlaD':(0,-20,34),'AlaI':(0,20,-34),'Testa':(-24,0,0)}),(.5,Z),(.9,Z)],lambda t:{k+S:(0,0,e*7*sin(t*50)*(1-s01(t/.8))) for k in ('Ala','Punta') for S,e in (('D',1),('I',-1))})
FPS=30; esc=bpy.context.scene; esc.render.fps=FPS
def hornea(n):
    T,f,_=CL[n]; N=max(4,round(T*FPS)); ar.animation_data_clear(); ar.animation_data_create(); act=bpy.data.actions.new(f'AN_{NOM}_{n}'); act.use_fake_user=True; ar.animation_data.action=act
    ant={}
    for i in range(N+1):
        pose(f(T*i/N))
        for b in ar.pose.bones:
            if b.name in ant and ant[b.name].dot(b.rotation_quaternion)<0: b.rotation_quaternion.negate()
            ant[b.name]=b.rotation_quaternion.copy()
            for ch in ('location','rotation_quaternion'): b.keyframe_insert(ch,frame=i+1)
    esc.frame_start,esc.frame_end=1,N+1; return N
if __name__=='__main__':
    a=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    if a:
        from taller import *
        s=bpy.context.scene; s.render.engine='CYCLES'; p=bpy.context.preferences.addons['cycles'].preferences; p.compute_device_type='OPTIX'; p.get_devices()
        for d in p.devices: d.use=d.type!='CPU'
        s.cycles.device='GPU'; s.view_settings.look='AgX - Medium High Contrast'; o=bpy.data.objects['SKM_'+NOM]; sal=[]
        V_=[]
        for x in a[1:]: n,q=x.split(':'); V_.append((n,float(q)))
        bb=[V(c) for c in o.bound_box]; ce=sum(bb,V())/8
        for i,(n,q) in enumerate(V_):
            pose(CL[n][1](CL[n][0]*q)); bpy.context.view_layer.update(); r=f'{a[0]}_{i}'; estudio([o],r,((52,8),),dist=1.18,ancho=440,alto=360,muestras=16,centro=ce); sal.append(r+'.png')
        pega(sal,a[0]+'.png',5)
    else:
        out=AQUI/'Acciones'; out.mkdir(exist_ok=True)
        for n in CL:
            hornea(n); bpy.ops.object.select_all(action='DESELECT'); ar.select_set(True); bpy.context.view_layer.objects.active=ar
            bpy.ops.export_scene.fbx(filepath=str(out/f'AN_{NOM}_{n}.fbx'),object_types={'ARMATURE'},use_selection=True,add_leaf_bones=False,bake_anim=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0)
        ar.animation_data_clear(); [setattr(b,'matrix_basis',M.Identity(4)) for b in ar.pose.bones]
        bpy.ops.wm.save_mainfile(compress=True); print('ANIMAR_OK',NOM,len(CL))
