"""Polilla de geoda: polilla espectral de velo, con el aguijón de cuarzo doblado hacia delante."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *
NOMBRE='Polilla'
HUESOS=dict(Raiz=((0,0,0),(0,0,12),None),Torax=((0,14,84),(0,-12,92),'Raiz'),Testa=((0,-16,96),(0,-38,93),'Torax'),
    Abd1=((0,12,80),(0,20,60),'Torax'),Abd2=((0,20,60),(0,14,38),'Abd1'),Abd3=((0,14,38),(0,-6,24),'Abd2'),Aguijon=((0,-6,24),(0,-40,28),'Abd3'))
for S,e in (('D',1),('I',-1)):
    HUESOS.update({f'Ala{S}':((8*e,8,98),(58*e,18,124),'Torax'),f'Punta{S}':((58*e,18,124),(116*e,28,154),f'Ala{S}'),f'Vela{S}':((8*e,11,88),(46*e,24,58),'Torax'),f'Cinta{S}':((46*e,24,58),(74*e,38,4),f'Vela{S}'),
        f'Brazo{S}':((9*e,-9,82),(23*e,-13,64),'Torax'),f'Ante{S}':((23*e,-13,64),(17*e,-38,57),f'Brazo{S}'),f'Pata{S}':((9*e,2,76),(19*e,6,50),'Torax'),f'Garra{S}':((19*e,6,50),(15*e,-2,22),f'Pata{S}'),f'Antena{S}':((4*e,-29,103),(24*e,-34,132),'Testa')})
def esculpe(vox=.45):
    t=Talla(32,(-52,40),(8,118),vox,('claro','boca','placa')); T,E=t.tubo,t.elip
    E((0,2,87),(13.5,17,14),(-14,0,0),4); E((0,8,97),(10,11,7),(-10,0,0),3,'placa'); E((8,3,92),(6,9,8),(0,0,0),3)
    T([(0,-10,93),(0,-20,96)],[6.5,5],4)
    # Cabeza estrecha de cráneo de insecto.
    E((0,-26,98),(8.6,8.6,8.2),(-12,0,0),2.4,'claro'); T([(0,-29,96),(0,-37,89),(0,-40,83)],[6.4,4.2,2.3],2.4,'claro'); T([(3,-24,106),(4.4,-33,102.5),(1.8,-39,94)],[2,1.6,1],1.2,'claro')
    T([(7,-27,91.5),(5,-34,87.5)],[2,1.5],1.5,'claro'); E((7,-31.2,98.4),(3.4,4.3,4.6),(10,-14,-24),.9,'boca',resta=True); E((1.5,-40,88.5),(.8,2,1.4),(0,0,0),.6,'boca',resta=True)
    T([(3.8,-33,86),(4.6,-37,80),(2.2,-41,76.5)],[2.1,1.5,.7],1,'claro'); T([(0,-32,87),(0,-34,81)],[2.6,1.4],1.4,'boca')
    # Abdomen anillado que se dobla bajo el cuerpo.
    A=curva([(0,10,82),(0,20,64),(0,18,44),(0,4,28),(0,-14,24),(0,-24,26)],6); n=len(A)
    for i in range(n-1):
        q=i/(n-1); r=np.interp(q,[0,.25,.6,1],[9,11.5,8.4,3.2]); T([A[i],A[i+1]],[r,r*.95],1.5)
    for i in range(1,n-2,3):
        q=i/(n-1); r=np.interp(q,[0,.25,.6,1],[9,11.5,8.4,3.2]); d=A[i+1]-A[i-1]; d/=np.linalg.norm(d); a=math.degrees(math.atan2(d[1],-d[2])); E(A[i]+[0,1.2*math.cos(math.radians(a)),0],(r*1.12,r*1.12,3.1),(a,0,0),.7,'placa')
    # Extremidades: brazos de presa y patas colgantes.
    T([(8,-9,83),(17,-10,75),(23,-13,64)],[4,3.6,2.4],2); E((16,-10,75),(3.4,4,6.5),(0,-50,0),1.5,'placa'); T([(23,-13,64),(21,-26,58.5),(17,-38,57)],[2.6,3.2,1.6],1.2,'placa')
    T([(8,2,77),(15,7,64),(19,6,50)],[3.2,2.5,1.8],2); T([(19,6,50),(18,3,36),(15,-2,23)],[2,1.7,1],1.,'placa')
    return t
def detalle(P,N,m):
    return m['placa']*(.18*np.sin(P[:,2]*2.2+3*ruido(P,6,1)))+.22*ruido(P,4,2)*(1-m['boca'])
def materiales():
    p=Mat('Piel'); cl=p.rampa(p.attr('claro'),.35,.65); pl=p.attr('placa'); bo=p.rampa(p.attr('boca'),.35,.6)
    c=p.mezcla('#2A2145','#4A3B70',p.rampa(p.ruido(6),.35,.65)); c=p.mezcla(c,p.mezcla('#151430','#2C3A66',p.ruido(3)),pl)
    hn=p.ruido(2.4,5,.65); h=p.mezcla('#A99FB4','#E6DFE4',p.rampa(hn,.35,.6)); c=p.mezcla(c,h,cl); c=p.mezcla(c,'#0A0916',bo)
    c=p.mezcla(p.mezcla(c,'#08070F',.78),c,p.rampa(p.canto(),.4,.5)); c=p.mezcla(c,p.mezcla(c,'#BFD6EA',.5),p.rampa(p.canto(),.53,.63))
    sup=p.op('MULTIPLY',p.op('SUBTRACT',1.,p.rampa(p.canto(),.38,.455)),p.op('MULTIPLY',p.op('SUBTRACT',1.,cl),p.op('SUBTRACT',1.,bo)))
    sep=p.n('ShaderNodeSeparateXYZ'); p.nt.links.new(p.obj,sep.inputs[0]); sup=p.op('MULTIPLY',sup,p.rampa(sep.outputs[2],76,58)); lu=p.mezcla('#000000','#1FD8FF',sup)
    piel=p.cierra(c,p.mezcla(p.mezcla(.55,.26,pl),.5,cl),luz=lu,altura=p.op('ADD',p.op('MULTIPLY',p.ruido(.9),.12),p.op('MULTIPLY',hn,.1)))
    a=Mat('Ala'); sx=a.n('ShaderNodeSeparateXYZ'); a.nt.links.new(a.deforma(a.obj,14,5),sx.inputs[0]); X=a.op('ABSOLUTE',sx.outputs[0]); Z=sx.outputs[2]
    dx=a.op('SUBTRACT',X,8.); dz=a.op('SUBTRACT',Z,93.); an=a.op('ARCTAN2',dz,dx); ra=a.op('SQRT',a.op('ADD',a.op('MULTIPLY',dx,dx),a.op('MULTIPLY',dz,dz))); t=a.attr('largo')
    ven=a.op('ABSOLUTE',a.op('SINE',a.op('MULTIPLY',an,11.))); vn=a.op('SUBTRACT',1.,a.rampa(ven,.0,a.op('ADD',.05,a.op('DIVIDE',3.2,a.op('ADD',ra,8.)))))
    red=a.op('SUBTRACT',1.,a.rampa(a.voro(8.5),0,.07)); red=a.op('MULTIPLY',red,.5); nerv=a.op('MAXIMUM',vn,red)
    c=a.mezcla('#3B2A63','#1C5B78',a.rampa(t,.1,.75)); c=a.mezcla(c,'#121630',a.rampa(a.op('ADD',t,a.op('MULTIPLY',a.ruido(9),.2)),.78,.9)); ban=a.rampa(a.op('ABSOLUTE',a.op('SUBTRACT',a.op('ADD',t,a.op('MULTIPLY',a.ruido(12),.16)),.79)),.045,.02); c=a.mezcla(c,'#CFC6DA',a.op('MULTIPLY',ban,.85))
    c=a.mezcla(c,a.mezcla(c,'#A99CC9',.55),a.op('MULTIPLY',a.rampa(a.ruido(2.2,5,.7,a.coord((1,1,.5))),.5,.72),.6)); c=a.mezcla(c,'#0B0A1A',a.op('MULTIPLY',nerv,.75))
    def ocelo(cx,cz,R):
        d=a.op('SQRT',a.op('ADD',a.op('POWER',a.op('SUBTRACT',X,cx),2.),a.op('POWER',a.op('MULTIPLY',a.op('SUBTRACT',Z,cz),1.15),2.))); return a.op('DIVIDE',d,R)
    luz=a.mezcla('#000000','#0C6F9E',a.op('MULTIPLY',vn,a.op('MULTIPLY',a.rampa(t,.85,.3),.55)))
    for cx,cz,R in ((70,128,17),(42,60,12)):
        d=ocelo(cx,cz,R); c=a.mezcla(c,'#0A0A1C',a.rampa(d,1.12,1.)); d=a.op('ADD',d,a.op('MULTIPLY',a.op('SUBTRACT',a.ruido(5,5,.65),.5),.3)); an_=a.op('MULTIPLY',a.op('MULTIPLY',a.rampa(d,.9,.62),a.rampa(d,.36,.6)),a.op('SUBTRACT',1.,a.op('MULTIPLY',nerv,.7))); c=a.mezcla(c,'#3FC4DE',an_); luz=a.mezcla(luz,'#000000',a.rampa(d,1.1,1.)); luz=a.mezcla(luz,'#0E8DBE',an_); pu=a.rampa(ocelo(cx-1.5,cz+1.5,R),.26,.14); c=a.mezcla(c,'#F4FBFF',pu); luz=a.mezcla(luz,'#A8F2FF',pu)
    ala=a.cierra(c,.55,luz=luz,altura=a.op('MULTIPLY',nerv,.5))
    f=Mat('Pelo'); t=f.attr('largo'); c=f.mezcla('#6B5C86','#E9E0E6',f.rampa(t,.0,.7)); c=f.mezcla(c,'#9A8DB4',f.rampa(f.ruido(5),.5,.65)); pelo=f.cierra(c,.8)
    q=Mat('Quitina'); t=q.attr('largo'); quit=q.cierra(q.mezcla('#191731','#3E4A7E',q.rampa(t,.3,1.)),.28)
    k=Mat('Cuarzo'); t=k.attr('largo'); cua=k.cierra(k.mezcla('#2A7FA6','#D8FBFF',k.rampa(t,.1,.9)),.12,luz=k.mezcla('#031C2A','#39DFFF',k.op('MULTIPLY',k.rampa(t,.1,1.),.7)))
    o=Mat('Ojo'); d=o.voro(.9,v=o.obj); ojo=o.cierra('#1E8FB5',.12,luz=o.mezcla('#0A5E7E','#4DEBFF',o.rampa(d,0,.12)))
    return dict(piel=piel,ala=ala,pelo=pelo,quit=quit,cuarzo=cua,ojo=ojo)
def piezas(m):
    p=Piezas(); z=np.random.default_rng(3)
    def ala(raiz,a0,a1,radio,NI,NJ,atras,h1,h2,corte):
        G=[]
        for i in range(NI):
            u=(i/(NI-1))**.9; f=[]
            for j in range(NJ):
                a=math.radians(a0+(a1-a0)*j/(NJ-1)); R=radio(j/(NJ-1)); x=u*R
                f.append((raiz[0]+x*math.cos(a),raiz[1]+atras*x+5*math.sin(u*math.pi)*math.sin(j/(NJ-1)*math.pi)-1.6*math.cos(j*2.1)*u,raiz[2]+x*math.sin(a)))
            G.append(f)
        G=np.array(G)
        def hu(i,j,e):
            S='D' if e>0 else 'I'; w=float(paso(corte-.22,corte+.22,i/(NI-1))); return {h1+S:1-w,h2+S:w}
        p.lamina(G,m['ala'],hu,.7); return G
    fr=lambda t: np.interp(t,[0,.1,.25,.45,.62,.75,.85,.93,1],[52,62,74,84,97,116,136,130,104])+3.2*math.cos(t*2*math.pi*6)
    tr=lambda t: np.interp(t,[0,.12,.2,.28,.36,.5,.7,.85,1],[40,62,112,108,76,66,66,60,48])+2.6*math.cos(t*2*math.pi*6)
    A=ala((6,8,97),-14,58,fr,13,25,.16,'Ala','Punta',.48); B=ala((6,12,90),-86,-6,tr,12,25,.3,'Vela','Cinta',.55)
    # Costillas que sostienen el velo.
    for G,js,h1,h2,g in ((A,(21,15,9,3),'Ala','Punta',1.7),(B,(22,12,5),'Vela','Cinta',1.2)):
        for j in js:
            L=G[:,j]; k=len(L)//2+1; r=g*(1 if j in(21,5) else .62)
            for a,b,h,ra in ((0,k,h1,[r*1.25,r*1.05,r*.9]),(k-1,len(L),h2,[r*.9,r*.6,0])): p.cuerno([L[a],L[(a+b)//2],L[b-1]+(0 if h==h1 else (L[-1]-L[-2])*.35)],ra,m['quit'],(h+'D',h+'I'),6,4,espejo=True,tapa=h==h1)
    # Gola de pelo: mechones por capas, más largos abajo.
    for c in range(5):
        for i in range(17):
            a=-math.pi*.5+2*math.pi*(i+.5*(c%2))/17+z.uniform(-.1,.1); y=-13+c*4.6; r=8.8+c*1.6; L=(10+c*1.1+4*max(0,-math.sin(a)))*z.uniform(.8,1.25); q=np.array((math.cos(a)*r,y,90+c*.4+math.sin(a)*r*.95)); d=np.array((math.cos(a),.95,math.sin(a)-.25)); d/=np.linalg.norm(d)
            p.cuerno([q-d*2,q+d*L*.5+[0,-.8,.8],q+d*L+[0,1.,-1.6]],[2.3,1.9,0],m['pelo'],'Torax',4,2,.5,d*[1,0,1]+[0,.01,0])
    # Antenas de pluma.
    ej=curva([(4,-29,104),(11,-34,116),(20,-35,126),(30,-31,131)],5)
    p.cuerno(ej[::3],[.95,.75,.6,.5,.35,.0],m['quit'],('AntenaD','AntenaI'),5,2,espejo=True)
    for i in range(2,len(ej)-1):
        d=ej[i+1]-ej[i-1]; d/=np.linalg.norm(d); w=np.cross(d,[0,1,0]); L=7.5*math.sin(math.pi*(i/(len(ej)))**.8)+1.5
        for s in (1,-1): p.cuerno([ej[i],ej[i]+w*s*L*.6+d*L*.25,ej[i]+w*s*L+d*L*.75],[.5,.4,0],m['pelo'],('AntenaD','AntenaI'),4,2,espejo=True)
    # Garras, púas del brazo de presa y aguijón de cuarzo.
    p.cuerno([(17.4,-36,57),(15,-46,52),(12,-50,42)],[1.7,1.3,0],m['quit'],('AnteD','AnteI'),6,4,espejo=True)
    for i in range(3): p.cuerno([(22.4-i*1.6,-19-i*6,58),(21-i*1.6,-21-i*6,53),(19.5-i*1.6,-24-i*6,51)],[1,.7,0],m['quit'],('AnteD','AnteI'),5,2,espejo=True)
    for a in (-1.6,0,1.6): p.cuerno([(15+a*.4,-2,24),(15+a*1.4,-5,17),(14+a*1.8,-4,10)],[1,.8,0],m['quit'],('GarraD','GarraI'),5,3,espejo=True)
    p.cristal((0,-18,25),(0,-1,.14),36,4.3,m['cuarzo'],'Aguijon',6,.62,1); p.cristal((2.6,-17,25.5),(.42,-1,.2),19,2.5,m['cuarzo'],'Aguijon',6,.55,2,True); p.cristal((0,-17,28),(0,-1,.55),16,2.4,m['cuarzo'],'Aguijon',6,.5,3)
    for i,(b,d,L,r) in enumerate((((0,18,103),(0,.75,.8),21,3.6),((4,15,103),(.5,.6,.8),15,2.8),((3,21,97),(.35,1,.4),14,2.6))): p.cristal(b,d,L,r,m['cuarzo'],'Torax',6,.4,i+5,b[0]>0)
    p.ojo((6.2,-30.4,98.2),3.7,m['ojo'],'Testa',(.75,1,1.12)); return p
VISTAS=((30,4),(90,2),(152,14),(26,2,.36,(0,-26,92)))
