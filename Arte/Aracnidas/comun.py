"""Base de las tres arañas de la Sima. Coordenadas del juego: +X al frente, +Y a un lado, Z arriba, en unidades de modelo.
Se esculpe al triple de tamaño con el taller de Bestias, que mira hacia -Y; aquí se convierte todo."""
import sys; from pathlib import Path; AQUI=Path(__file__).parent; sys.path[:0]=[str(AQUI),str(AQUI.parent/'Bestias')]
from taller import *
U=3.
def a3(p): return (p[1]*U,-p[0]*U,p[2]*U)
class Arte:
    """Talla en unidades de modelo: caja (x0,x1), semiancho y, (z0,z1)."""
    def __init__(s,x,y,z,vox=.6,masas=('placa','hueso','blando','saco','boca')): s.t=Talla(y*U,(-x[1]*U,-x[0]*U),(z[0]*U,z[1]*U),vox,masas)
    def T(s,pts,rad,k=1.2,m=None,**o): s.t.tubo([a3(p) for p in pts],np.array(rad if hasattr(rad,'__len__') else [rad]*len(pts),float)*U,k*U,m,**o)
    def E(s,c,r,cab=0,gira=0,ladea=0,k=1.2,m=None,**o):
        """cab: grados que sube el frente. ladea: grados que baja el costado."""
        s.t.elip(a3(c),(r[1]*U,r[0]*U,r[2]*U),(-cab,ladea,gira),k*U,m,**o)
class Pz(Piezas):
    def cu(s,pts,rad,mat,seg=7,n=4,ovalo=1.,eje=(0,0,1.),esp=False,tapa=False): s.cuerno([a3(p) for p in pts],np.array(rad,float)*U,mat,'P',seg,n,ovalo,(eje[1],-eje[0],eje[2]),esp,tapa)
    def cr(s,b,d,l,r,mat,seg=6,punta=.35,sem=0,esp=False): s.cristal(a3(b),(d[1],-d[0],d[2]),l*U,r*U,mat,'P',seg,punta,sem,esp)
    def oj(s,c,r,mat,esc=(1,1,1),esp=True): s.ojo(a3(c),r*U,mat,'P',(esc[1],esc[0],esc[2]),esp)
    def pelo(s,b,d,l,r,mat,cae=.35,esp=False):
        """Cerda fina que se vence en la punta."""
        b=np.array(b,float); d=np.array(d,float); d/=np.linalg.norm(d); s.cu([b,b+d*l*.55+[0,0,l*.08],b+d*l-[0,0,l*cae*.3]],[r,r*.6,0],mat,3,1,esp=esp)
def pata(L,r,caña=1.,collar=.35,punta=False,rodilla=1.,vox=.5,placa=.6,extra=None):
    """Un tramo sobre +X con largo L. r: radios. Empieza en rótula blanda y acaba en copa, o en uña si es el último."""
    m=max(r)*1.9+2; t=Arte((-m,L+m),m+3,(-m-4,m+5),vox); r=list(r)
    t.E((0,0,0),(r[0]*1.02,r[0]*1.02,r[0]*1.02),m='blando'); xs=np.linspace(0,L,len(r)); t.T([(x,0,0) for x in xs],r,1.)
    # Lámina superior y quilla.
    t.T([(L*.1,0,r[0]*placa*.7),(L*.35,0,max(r)*placa),(L*.7,0,r[-2]*placa),(L*.95,0,r[-1]*placa*.7)],[r[0]*.55,max(r)*.78,r[-2]*.72,r[-1]*.4],.35,'placa')
    if not punta:
        R=r[-1]*(1.28+collar)*rodilla; t.E((L-R*.35,0,0),(R*1.15,R,R),k=.5,m='placa'); t.E((L+R*.75,0,-R*.1),(R*1.05,R*.76,R*.76),k=.25,m='blando',resta=True); t.E((L-R*1.35,0,0),(R*.36,R*.98,R*.98),k=.25,m='hueso')
    if extra: extra(t)
    return t
def paso_axial(P,pts):
    """Proyección sobre una curva en unidades de modelo: recorrido s, ángulo y distancia al eje."""
    Q=np.column_stack([-P[:,1],P[:,0],P[:,2]])/U; C=curva(pts,10); d=np.full(len(Q),1e9); S=np.zeros(len(Q)); O=np.zeros((len(Q),3)); D=np.zeros((len(Q),3)); ac=0
    for a,b in zip(C[:-1],C[1:]):
        ab=b-a; l=np.linalg.norm(ab); q=np.clip((Q-a)@ab/l**2,0,1); o=a+q[:,None]*ab; dd=np.linalg.norm(Q-o,axis=1); m=dd<d; d=np.where(m,dd,d); S=np.where(m,ac+q*l,S); O[m]=o[m]; D[m]=ab/l; ac+=l
    up=np.cross(D,[0,1.,0]); w=Q-O; return S,np.arctan2(w[:,1],-(w*up).sum(1)),d,ac
def piel(p,c,k=1.,vetas=0.,metal=0.,extra=None):
    """Cutícula con placas, hueso, membrana y sacos de luz. c: paleta. k: escala del dibujo."""
    A=lambda n,a=.4,b=.6:p.rampa(p.attr(n),a,b); pl,hu,bl,sa,bo=A('placa'),A('hueso'),A('blando'),A('saco'),A('boca'); n=p.ruido(9*k,6,.62); f=p.ruido(2.2*k,5,.66)
    q=p.mezcla(c['piel'][0],c['piel'][1],p.rampa(n,.36,.64)); q=p.mezcla(q,c['hondo'],p.op('MULTIPLY',p.rampa(p.ruido(4*k,5,.6),.52,.68),.5))
    ve=p.op('SUBTRACT',1.,p.rampa(p.voro(19*k,v=p.deforma(p.obj,8*k,9*k)),0,.028)); z=p.mezcla(c['placa'][0],c['placa'][1],p.rampa(p.ruido(13*k,5,.6),.36,.64)); z=p.mezcla(z,c['placa'][2],p.op('MULTIPLY',p.rampa(f,.55,.72),.55))
    if extra: z=extra(p,z)
    q=p.mezcla(q,z,pl); h=p.mezcla(c['hueso'][0],c['hueso'][1],p.rampa(p.ruido(7*k,5,.55),.3,.62)); h=p.mezcla(h,c['hondo'],p.op('MULTIPLY',p.rampa(n,.58,.78),.28)); q=p.mezcla(q,h,hu); q=p.mezcla(q,p.mezcla(c['blando'],c['hondo'],p.rampa(f,.4,.65)),bl)
    red=p.op('MULTIPLY',p.op('SUBTRACT',1.,p.rampa(p.voro(17*k,v=p.deforma(p.obj,9*k,10*k)),0,.17)),.75); hv=p.op('MULTIPLY',p.rampa(p.ruido(24*k,3,.55),.3,.72),.62); s=p.mezcla(c['luz'][0],c['luz'][1],p.rampa(hv,.08,.62)); s=p.mezcla(s,c['luz'][2],p.op('MULTIPLY',red,.8)); q=p.mezcla(q,s,sa); q=p.mezcla(q,c['hondo'],bo)
    q=p.mezcla(p.mezcla(q,c['hondo'],.75),q,p.rampa(p.canto(),.4,.5)); q=p.mezcla(q,p.mezcla(q,c['canto'],.65),p.op('MULTIPLY',p.op('MULTIPLY',p.rampa(p.canto(),.53,.63),p.rampa(p.ruido(5*k),.33,.55)),p.op('SUBTRACT',1.,p.op('MAXIMUM',sa,bl))))
    l=p.mezcla('#000000',p.mezcla(p.mezcla(c['luz'][0],c['luz'][1],p.rampa(hv,.05,.6)),'#000000',p.op('MULTIPLY',red,.8)),sa)
    if vetas: l=p.mezcla(l,c['veta'],p.op('MULTIPLY',p.op('MULTIPLY',ve,pl),p.op('MULTIPLY',p.rampa(p.ruido(20*k),.48,.6),vetas))); q=p.mezcla(q,c['veta'],p.op('MULTIPLY',p.op('MULTIPLY',ve,pl),p.rampa(p.ruido(20*k),.48,.6)))
    r=p.mezcla(p.op('ADD',.46,p.op('MULTIPLY',f,.25)),p.op('ADD',c.get('rug',.24),p.op('MULTIPLY',f,.28)),pl); r=p.mezcla(r,p.op('ADD',.36,p.op('MULTIPLY',f,.3)),hu); r=p.mezcla(r,.2,sa)
    return p.cierra(q,r,p.op('MULTIPLY',pl,metal),luz=l,altura=p.mezcla(p.op('MULTIPLY',f,.5),p.op('MULTIPLY',f,.25),pl))
def cuerno_mat(n,a,b,pt,luz=None,k=1.,rug=.34,desde=.6):
    o=Mat(n); t=o.attr('largo'); w=o.op('ADD',t,o.op('MULTIPLY',o.op('SUBTRACT',o.ruido(4*k,4,.6),.5),.6)); c=o.mezcla(o.mezcla(a,b,o.rampa(w,.02,.6)),pt,o.rampa(w,desde,1.05))
    return o.cierra(c,o.op('ADD',rug,o.op('MULTIPLY',o.ruido(3*k),.2)),luz=o.mezcla('#000000',luz,o.op('MULTIPLY',o.rampa(w,desde,1.05),.7)) if luz else (0,0,0,1),altura=o.op('MULTIPLY',o.ruido(3*k,3,.6,o.coord((1,.3,1))),.5))
def ojo_mat(n,borde,luz,k=1.):
    j=Mat(n); d=j.voro(.8*k); w=j.rampa(j.ruido(3*k,2,.5),.3,.7); return j.cierra(borde,.06,luz=j.mezcla(borde,j.mezcla(luz,borde,j.op('MULTIPLY',w,.45)),j.rampa(d,0,.09)))
def cristal_mat(n,a,b,luz,f=.8):
    z=Mat(n); t=z.attr('largo'); w=z.ruido(6,3,.6); return z.cierra(z.mezcla(a,b,z.rampa(z.op('ADD',t,z.op('MULTIPLY',w,.25)),.2,1.1)),.1,luz=z.mezcla('#000000',luz,z.op('MULTIPLY',z.rampa(t,1.,0.),f)))
def det(P,N,m,placa=.22,fibra=.25,hueso=.3,k=1.):
    """Relieve común: fibras en la piel, poros en la placa y grietas en el hueso."""
    libre=1-np.clip(sum(m[x] for x in m),0,1)
    return libre*(fibra*np.sin(P[:,1]*.9/k+4*ruido(P,14*k,3))+.4*ruido(P,7*k,2))+m['placa']*(placa*np.sin(P[:,1]*.75/k+P[:,0]*.3/k+4*ruido(P,16*k,1))+.3*ruido(P,8*k,4)-.35*(1-paso(0,.05,celdas(P,19*k,7)[0])))+m['hueso']*(hueso*ruido(P,4*k,5))+m['saco']*.5*ruido(P,8*k,6)+m['blando']*.35*np.sin(P[:,1]*2.1+2*ruido(P,6,9))
