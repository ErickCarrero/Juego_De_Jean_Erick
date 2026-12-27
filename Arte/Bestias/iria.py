"""Iria, matriarca de la veta: reina de cuatro patas, brazos guadaña, corona de hueso y alas de vitral que despliega en la segunda fase."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *
NOMBRE='Iria'; TRIS=21000
HUESOS=dict(Raiz=((0,0,0),(0,0,14),None),Cadera=((0,14,88),(0,38,84),'Raiz'),Abd1=((0,38,84),(0,64,93),'Cadera'),Abd2=((0,64,93),(0,94,89),'Abd1'),Abd3=((0,94,89),(0,118,71),'Abd2'),Aguijon=((0,118,71),(0,138,30),'Abd3'),
    Pecho=((0,12,90),(0,-10,126),'Raiz'),Cuello=((0,-12,132),(0,-24,149),'Pecho'),Testa=((0,-24,149),(0,-46,143),'Cuello'))
for S,e in (('D',1),('I',-1)):
    HUESOS.update({f'Mand{S}':((5*e,-38,137),(4*e,-50,122),'Testa'),
        f'Brazo{S}':((18*e,-13,127),(47*e,2,104),'Pecho'),f'Ante{S}':((47*e,2,104),(43*e,-42,98),f'Brazo{S}'),f'Hoja{S}':((43*e,-42,98),(37*e,-62,26),f'Ante{S}'),
        f'MusloF{S}':((14*e,8,86),(47*e,-18,113),'Cadera'),f'TibiaF{S}':((47*e,-18,113),(59*e,-42,20),f'MusloF{S}'),f'PieF{S}':((59*e,-42,20),(62*e,-49,1),f'TibiaF{S}'),
        f'MusloT{S}':((14*e,32,84),(50*e,56,111),'Cadera'),f'TibiaT{S}':((50*e,56,111),(64*e,84,20),f'MusloT{S}'),f'PieT{S}':((64*e,84,20),(67*e,91,1),f'TibiaT{S}'),
        f'Ala{S}':((8*e,4,131),(74*e,16,166),'Pecho'),f'Punta{S}':((74*e,16,166),(140*e,30,201),f'Ala{S}'),f'Vela{S}':((8*e,9,124),(62*e,22,118),'Pecho'),f'Cinta{S}':((62*e,22,118),(116*e,34,112),f'Vela{S}'),
        f'Elitro{S}':((6*e,3,133),(13*e,62,118),'Pecho')})
ABD=curva([(0,36,84),(0,62,93),(0,92,90),(0,116,72),(0,127,52)],7); RAB=lambda q: np.interp(q,[0,.16,.42,.66,.88,1],[8,16.5,20,15,8.5,4.5])
def esculpe(vox=.6):
    t=Talla(74,(-76,148),(-2,196),vox,('placa','hueso','saco','boca')); T,E=t.tubo,t.elip; pl,hu='placa','hueso'
    # Torso erguido de cintura estrecha.
    E((0,-9,122),(17,13.5,17),(-16,0,0),6); T([(0,-5,112),(0,5,98),(0,17,88)],[10.5,7.4,10.5],5); E((0,23,84),(15,20,11.5),(4,0,0),5); T([(0,-10,133),(0,-19,143),(0,-27,149)],[7.6,5.2,5],4)
    for i in range(4): T([(0,-6+i*4.6,113-i*5.2),(6.5,-5+i*4.6,112-i*5.2),(9.6-i*.5,2+i*4.2,112-i*5.2)],[2.6,2.4,1.4],1.2,pl)
    # Hombreras y espaldar lacados.
    E((17,-9,130),(9.5,11.5,8),(-8,34,0),1.,pl); E((22,-9,126),(7.5,10,6.5),(-6,52,0),.8,pl); E((0,4,132),(11,9,9),(-28,0,0),1.2,pl); E((0,10,122),(12,8,10),(-24,0,0),.8,pl); E((0,13,110),(9.5,7,8),(-24,0,0),.8,pl)
    # Corazón: cuenca luminosa enmarcada por costillas de hueso.
    E((0,-24,121),(6.8,7.5,11),(-14,0,0),1.2,'saco',resta=True); E((0,-17.5,121),(6.4,5,10.5),(-14,0,0),1.2,'saco')
    for i,(h,w) in enumerate(((133,10.5),(126,12),(118.5,11),(111.5,8))): T([(13.5-i*.6,-15+i*1.6,h+3),(w*.86,-22.5+i*1.9,h+.5),(3.4,-25.6+i*2.4,h-5)],[2.5,2.3,.9],.7,hu)
    # Abdomen: vientre translúcido con crías y placas solapadas encima.
    n=len(ABD)
    for i in range(n-1): q=i/(n-1); T([ABD[i],ABD[i+1]],[RAB(q),RAB((i+1)/(n-1))],1.5,'saco')
    for i in range(2,n-1,3):
        q=i/(n-1); r=RAB(q); d=ABD[min(i+1,n-1)]-ABD[i-1]; d/=np.linalg.norm(d); a=math.degrees(math.atan2(d[2],d[1])); up=np.array((0,-d[2],d[1]))
        E(ABD[i]+up*r*.3+d*1.5,(r*1.08,7.6,r*.94),(a+13,0,0),.6,pl); E(ABD[i]+up*(r*1.13)+d*3,(2.6,6.4,2.2),(a+16,0,0),.8,hu)
    for i in range(4,n-4,3):
        q=i/(n-1); r=RAB(q); E(ABD[i]+[r*.62,1.5,-r*.42],(r*.36,r*.34,r*.36),(0,0,0),2.,'saco')
    # Patas largas arqueadas con espinilla de hueso.
    for a,b,c,d in (((14,8,86),(47,-18,113),(59,-42,20),(62,-49,1)),((14,32,84),(50,56,111),(64,84,20),(67,91,1))):
        a,b,c,d=map(np.array,(a,b,c,d)); m=(a+b)/2+[0,0,4]; k=(b*.6+c*.4)+[4,0,2]; s=np.sign(b[1]-a[1])
        E(a,(8.5,9,8.5),(0,0,0),3); T([a,m,b],[7.4,6.8,4],3); T([a*.72+b*.28+[1,0,5.5],m+[1,0,4.6],b+[0,0,2.4]],[2.6,4,2.6],.8,pl); E(b+[0,0,1.5],(5,5.4,5),(0,0,0),1.2,hu)
        T([b,k,c],[3.8,4.3,2.1],2.); T([b+[2.2,s*1.5,-4],k+[2,s*2.4,0],c+[.8,s*.6,8]],[2.3,3.3,1.2],.7,hu); T([c,(c+d)/2+[.6,0,0],d],[2.4,2.2,.7],1.,pl)
    # Brazos de mantis.
    E((19,-12,126),(8,8,8),(0,0,0),3); T([(18,-13,127),(35,-6,120),(47,2,104)],[6.6,6,4.2],3); T([(27,-9,128),(39,-3,120),(48,3,109)],[2.4,3.5,2],.8,pl); E((48,3.5,104),(4.6,5,5),(0,0,0),1.,hu)
    T([(47,2,104),(47,-20,104),(43,-42,98)],[4.4,6.6,4],2.4); T([(49,-3,107),(49.5,-20,109),(45,-40,102)],[2.6,4.2,2.4],.8,pl); E((43,-42,97.5),(4.6,5,4.8),(0,0,0),1.,hu)
    # Cabeza: máscara de hueso alargada, frente alta y mejillas afiladas.
    E((0,-29,152),(9.6,12,10),(-20,0,0),2.5,pl); E((0,-37,151),(8.2,8.4,10.5),(-28,0,0),1.4,hu); T([(0,-40,150),(0,-46,141),(0,-49.5,131),(0,-49,124)],[6.6,5.2,3.4,1.5],1.6,hu)
    T([(6.6,-34,157),(9.6,-38,151),(8,-43,143),(4,-47,134)],[2.6,2.7,2.2,1.2],1.,hu); T([(2.2,-41,160),(2.6,-46,150),(1.2,-49.4,140)],[1.6,1.5,.8],.8,hu); T([(8,-31,153),(12.5,-28,157),(17,-22,163)],[2.6,2,.6],1.,hu)
    E((5.9,-43.2,149),(3.1,3.8,5.2),(-16,-30,-26),.7,'boca',resta=True); E((3.6,-48,138.6),(1.4,2.2,3.),(-14,-20,-14),.6,'boca',resta=True); E((7.4,-37.6,158.5),(1.6,2.4,2.1),(0,-20,-20),.6,'boca',resta=True)
    T([(0,-38,140),(0,-42,133),(0,-44,127)],[5.4,3.8,2],1.6,'boca')
    return t
def detalle(P,N,m):
    fib=np.sin(P[:,2]*1.1+P[:,1]*.5+4*ruido(P,12,3)); bl=1-np.clip(m['placa']+m['hueso']+m['saco']+m['boca'],0,1)
    return bl*(.2*fib+.3*ruido(P,6,2))+m['placa']*(.16*np.sin(P[:,1]*1.5+P[:,2]*.6+3*ruido(P,9,1))+.14*ruido(P,5,4))+m['hueso']*(.2*ruido(P,3.4,5)-.3*(1-paso(0,.035,celdas(P*[1,1,.6],15,7)[0]))*paso(0,.3,ruido(P,16,8)))+m['saco']*.3*ruido(P,5,6)
def materiales(k=1.):
    """k: escala del dibujo (las crías lo llevan más pequeño)."""
    p=Mat('Piel'); pl=p.rampa(p.attr('placa'),.4,.6); hu=p.rampa(p.attr('hueso'),.4,.6); sa=p.rampa(p.attr('saco'),.4,.62); bo=p.rampa(p.attr('boca'),.4,.6); n=p.ruido(7*k,6,.62); f=p.ruido(2*k,5,.65)
    c=p.mezcla('#341521','#74303F',p.rampa(n,.36,.64)); c=p.mezcla(c,'#1E0D18',p.op('MULTIPLY',p.rampa(p.ruido(3.4*k,5,.6),.5,.66),.7))
    # Laca: casi negra, con reflejo violeta y vetas cobrizas finas.
    vet=p.op('SUBTRACT',1.,p.rampa(p.voro(17*k,v=p.deforma(p.obj,7*k,7*k)),0,.022)); q=p.mezcla('#1B1230','#4A2C68',p.rampa(p.ruido(15*k,4,.55),.36,.62)); q=p.mezcla(q,'#8C3A6E',p.op('MULTIPLY',p.rampa(f,.56,.72),.5)); q=p.mezcla(q,'#E0A070',p.op('MULTIPLY',vet,p.rampa(p.ruido(16*k),.45,.55))); c=p.mezcla(c,q,pl)
    h=p.mezcla('#B09A82','#EBDCC4',p.rampa(f,.34,.6)); h=p.mezcla(h,'#7C5560',p.op('MULTIPLY',p.rampa(n,.56,.7),.55)); c=p.mezcla(c,h,hu); c=p.mezcla(c,'#14060D',bo)
    red=p.op('SUBTRACT',1.,p.rampa(p.voro(5.5*k,v=p.deforma(p.obj,4*k,3*k)),0,.09)); hv=p.voro(9*k,'F1'); s=p.mezcla('#FF7FA6','#8E1244',p.rampa(hv,.1,.62)); s=p.mezcla(s,'#4A0A28',p.op('MULTIPLY',red,.8)); c=p.mezcla(c,s,sa)
    c=p.mezcla(p.mezcla(c,'#08040A',.8),c,p.rampa(p.canto(),.4,.5)); c=p.mezcla(c,p.mezcla(c,'#FFD2B4',.62),p.op('MULTIPLY',p.op('MULTIPLY',p.rampa(p.canto(),.53,.62),p.rampa(p.ruido(4*k),.35,.55)),p.op('SUBTRACT',1.,sa)))
    l=p.mezcla('#FF4F86','#6A0A34',p.rampa(hv,.08,.6)); l=p.mezcla(l,'#1C0310',p.op('MULTIPLY',red,.85)); lu=p.mezcla('#000000',l,sa); lu=p.mezcla(lu,'#B0204E',p.op('MULTIPLY',p.op('MULTIPLY',vet,pl),p.op('MULTIPLY',p.rampa(p.ruido(16*k),.5,.6),.55)))
    r=p.mezcla(.58,p.op('ADD',.17,p.op('MULTIPLY',f,.22)),pl); r=p.mezcla(r,p.op('ADD',.34,p.op('MULTIPLY',f,.25)),hu); r=p.mezcla(r,.2,sa)
    piel=p.cierra(c,r,p.op('MULTIPLY',pl,.18),luz=lu,altura=p.mezcla(p.op('MULTIPLY',f,.35),p.op('MULTIPLY',f,.12),pl))
    # Vitral: celdas de luz rosa entre nervios de plomo.
    a=Mat('Vitral'); sx=a.n('ShaderNodeSeparateXYZ'); a.nt.links.new(a.obj,sx.inputs[0]); X=a.op('ABSOLUTE',sx.outputs[0]); cb=a.n('ShaderNodeCombineXYZ'); a.nt.links.new(X,cb.inputs[0]); a.nt.links.new(sx.outputs[2],cb.inputs[2]); v=a.coord((.55,1,1),a.deforma(cb.outputs[0],16*k,5*k)); t=a.attr('largo')
    bo_=a.voro(9.5*k,v=v); ce=a.voro(9.5*k,'F1',v,'Color'); sc=a.n('ShaderNodeSeparateColor'); a.nt.links.new(ce,sc.inputs[0]); az=sc.outputs[0]; az2=sc.outputs[1]
    ner=a.op('SUBTRACT',1.,a.rampa(bo_,.018,.06)); fin=a.op('MULTIPLY',a.op('SUBTRACT',1.,a.rampa(a.voro(3*k,v=v),0,.05)),.45)
    g=a.mezcla('#C4235F','#4E1660',a.rampa(a.op('ADD',t,a.op('MULTIPLY',az,.35)),.2,.95)); g=a.mezcla(g,'#F08A4E',a.op('MULTIPLY',a.rampa(az2,.8,.86),.8)); g=a.mezcla(g,'#FF7FB0',a.op('MULTIPLY',a.rampa(az2,.2,.12),.6)); g=a.mezcla(g,'#3A1440',a.op('MULTIPLY',a.rampa(az,.66,.74),.8))
    g=a.mezcla(g,'#1A0A1E',a.rampa(a.op('ADD',t,a.op('MULTIPLY',a.ruido(8*k),.14)),.98,1.06)); c=a.mezcla(g,'#120912',a.op('MAXIMUM',ner,fin)); luz=a.mezcla('#000000',g,a.op('MULTIPLY',a.op('SUBTRACT',1.,a.op('MAXIMUM',ner,fin)),a.op('ADD',.1,a.op('MULTIPLY',a.rampa(t,1.,.1),.2))))
    vit=a.cierra(c,a.op('ADD',.22,a.op('MULTIPLY',ner,.3)),luz=luz,altura=a.op('MULTIPLY',ner,.6))
    o=Mat('Hueso'); t=o.attr('largo'); hue=o.cierra(o.mezcla(o.mezcla('#7A5A5C','#F2E4CE',o.rampa(o.op('ADD',t,o.op('MULTIPLY',o.ruido(3*k,4,.6,o.coord((1,1,.4))),.5)),.2,.75)),'#C23A66',o.rampa(t,.8,1.05)),.36,luz=o.mezcla('#000000','#C01E54',o.op('MULTIPLY',o.rampa(t,.84,1.02),.5)))
    q=Mat('Laca'); t=q.attr('largo'); w=q.ruido(2.6*k,4,.6,q.coord((1,.3,1))); lac=q.cierra(q.mezcla(q.mezcla('#160E26','#4C2A66',q.rampa(w,.38,.66)),'#D89A72',q.rampa(q.op('ABSOLUTE',q.op('SUBTRACT',t,.9)),.05,.025)),q.op('ADD',.16,q.op('MULTIPLY',w,.18)),.2,altura=q.op('MULTIPLY',w,.25))
    u=Mat('Filo'); t=u.attr('largo'); w=u.ruido(5*k,4,.55,u.coord((1,1,.5)),1.2); fil=u.cierra(u.mezcla(u.mezcla('#1A0E1E','#5B2348',u.rampa(w,.4,.68)),'#FFB7A0',u.rampa(u.canto(),.55,.66)),.15,.1,luz=u.mezcla('#000000','#FF2E6E',u.op('MULTIPLY',u.rampa(u.op('ADD',t,u.op('MULTIPLY',w,.25)),.55,1.15),.75)),altura=u.op('MULTIPLY',w,.3))
    z=Mat('Rubi'); t=z.attr('largo'); rub=z.cierra(z.mezcla('#7E1240','#FFB3C4',z.rampa(t,.1,1.)),.1,luz=z.mezcla('#30041A','#FF3E78',z.op('MULTIPLY',z.rampa(t,.0,1.),.8)))
    j=Mat('Ojo'); d=j.voro(.9*k); ojo=j.cierra('#7A0A30',.08,luz=j.mezcla('#5A0420','#FF1F55',j.rampa(d,0,.16)))
    return dict(piel=piel,vitral=vit,hueso=hue,laca=lac,filo=fil,rubi=rub,ojo=ojo)
def ala(p,mat,raiz,ang,L,cuerda,NI,NJ,h1,h2,corte,atras=.16,festón=.05,nervios=(),mn=None,g=1.4,delante=.24):
    """Ala alargada: borde de ataque casi recto y borde de salida festoneado. Devuelve la rejilla."""
    a=math.radians(ang); d=np.array((math.cos(a),0,math.sin(a))); c=np.array((-math.sin(a),0,math.cos(a))); G=[]
    for i in range(NI):
        u=(i/(NI-1))**.92; w=cuerda(u); f=[]
        for j in range(NJ):
            v=j/(NJ-1); o=delante*w-v*w*(1+festón*math.cos(u*2*math.pi*6)*v*v); x=u*L*(1-.05*abs(v-.35)*2)
            q=np.array(raiz,float)+d*x+c*(o-6*math.sin(u*math.pi)*.5); q[1]+=atras*x+math.sin(u*math.pi)*3*math.sin(v*math.pi)-1.1*math.cos(j*2.1)*u; f.append(q)
        G.append(f)
    G=np.array(G)
    def hu(i,j,e):
        S='D' if e>0 else 'I'; w=float(paso(corte-.2,corte+.2,i/(NI-1))); return {h1+S:1-w,h2+S:w}
    p.lamina(G,mat,hu,.7)
    for j,q in nervios:
        l=G[:,j]; k=len(l)//2+1; r=g*q
        for a_,b_,h,ra in ((0,k,h1,[r*1.4,r*1.1,r*.9]),(k-1,len(l),h2,[r*.9,r*.6,0])): p.cuerno([l[a_],l[(a_+b_)//2],l[b_-1]+(0 if h==h1 else (l[-1]-l[-2])*.5)],ra,mn,(h+'D',h+'I'),6,4,espejo=True,tapa=h==h1)
    return G
CUERDA=lambda m: (lambda u: m*np.interp(u,[0,.08,.3,.6,.82,.94,1],[.2,.42,.8,1.,.86,.55,.12]))
def corona(p,m,c,esc,hueso='Testa'):
    """Aureola de astas de hueso que se abre detrás del cráneo."""
    c=np.array(c,float); V_=lambda x,y,z:c+np.array((x,y,z))*esc
    p.cuerno([V_(0,0,0),V_(0,5,16),V_(0,14,31),V_(0,17,48)],np.array([3.4,2.8,1.8,0])*esc,m['hueso'],hueso,8,5)
    for x,y,z,s,r in ((9,5,41,1,3.1),(20,6,33,1,2.8),(29,8,20,1,2.4),(31,11,6,1,1.8)):
        p.cuerno([V_(x*.2,0,z*.06-1),V_(x*.62,y*.5,z*.36),V_(x*1.02,y+5,z*.7),V_(x*.94,y+10,z)],np.array([r,r*.82,r*.55,0])*esc,m['hueso'],hueso,8,5,espejo=True)
def piezas(m):
    p=Piezas(); z=np.random.default_rng(4); HO=('HojaD','HojaI')
    ala(p,m['vitral'],(8,4,131),28,150,CUERDA(45),23,13,'Ala','Punta',.48,nervios=((0,1.),(3,.7),(7,.45)),mn=m['laca']); ala(p,m['vitral'],(8,9,124),-6,112,CUERDA(47),20,13,'Vela','Cinta',.5,atras=.22,nervios=((0,.9),(4,.6),(8,.4)),mn=m['laca'])
    corona(p,m,(0,-24,157),1.)
    # Élitros: dos escudos lacados que cierran la espalda.
    G=[]
    for i in range(12):
        u=i/11; w=17*np.interp(u,[0,.15,.45,.8,1],[.45,.85,1,.62,.05]); G.append([(1.2+v*w,3+u*74,136-u*13+7*math.sin(u*math.pi)-(v**2)*w*.72) for v in np.linspace(0,1,8)])
    p.lamina(np.array(G),m['laca'],lambda i,j,e:{'Elitro'+('D' if e>0 else 'I'):1.},2.2)
    p.cuerno([(3,3,138),(8,28,145.5),(9.5,54,138.5),(3,80,124)],[2.,1.7,1.2,0],m['hueso'],('ElitroD','ElitroI'),6,5,espejo=True)
    # Guadañas de filo encendido.
    p.cuerno([(43,-38,101),(44,-60,92),(43,-74,68),(40,-73,44),(36,-60,22)],[7,11,9.6,6,0],m['filo'],HO,10,6,.2,(0,-1,.35),True)
    p.cuerno([(43,-40,95),(42,-47,76),(39,-46,56)],[4.4,4.2,0],m['filo'],HO,8,4,.28,(0,-1,.3),True)
    for i,(y,h,L) in enumerate(((-60,95,13),(-72,82,11),(-76,66,8))): p.cuerno([(43.6,y+4,h-2),(44,y-L*.5,h+L*.35),(44,y-L*.85,h+L)],[3.2,2.4,0],m['hueso'],HO,6,3,.4,(0,-1,.35),True)
    for i in range(4): p.cuerno([(47.5-i*.8,-14-i*7,99.5),(47-i*.8,-17-i*7,93),(46-i*.8,-21-i*7,89)],[1.5,1.1,0],m['hueso'],('AnteD','AnteI'),6,3,espejo=True)
    # Mandíbulas y colmillos.
    p.cuerno([(5.4,-38,138),(9,-46,130),(6.4,-53,121),(1.6,-54,115)],[2.3,2,1.3,0],m['filo'],('MandD','MandI'),8,5,espejo=True)
    p.cuerno([(3,-42,132),(4.4,-48,125),(2.6,-51,119)],[1.4,1.1,0],m['hueso'],('MandD','MandI'),6,4,espejo=True)
    p.ojo((5.7,-42.4,148.9),3.1,m['ojo'],'Testa',(.8,.95,1.45)); p.ojo((3.4,-47.2,138.6),1.25,m['ojo'],'Testa',(.8,.9,1.5)); p.ojo((7.2,-37.2,158.4),1.45,m['ojo'],'Testa')
    # Aguijón y cristales de la veta en la grupa.
    p.cuerno([(0,121,64),(0,131,50),(0,137,32),(0,134,10)],[5.6,4.6,2.6,0],m['rubi'],'Aguijon',8,5); p.cuerno([(3.4,120,64),(7,131,50),(5,139,38)],[2.4,1.8,0],m['hueso'],'Aguijon',6,4,espejo=True)
    for i,(b,d,L,r) in enumerate((((0,-29,121),(0,-1,.1),9,4.2),((2.4,-27,127),(.2,-1,.4),7,2.8),((-2.2,-27,114.5),(-.15,-1,-.3),7,3.))): p.cristal(b,d,L,r,m['rubi'],'Pecho',6,.45,i)
    n=len(ABD)
    for i in range(3,n-4,3):
        q=i/(n-1); r=RAB(q)
        for s in (.55,): p.cuerno([ABD[i]+[r*.78,2,r*.62],ABD[i]+[r*1.12,8,r*.98],ABD[i]+[r*1.16,17,r*1.12]],[2.4,1.8,0],m['hueso'],('Abd1D' if 0 else ('Abd1' if ABD[i][1]<64 else 'Abd2' if ABD[i][1]<94 else 'Abd3'),)*2,6,4,espejo=True)
    # Garras de los pies y espolones de rodilla.
    for S,(x,y),s in (('F',(62,-49),-1),('T',(67,91),1)):
        for a in (-1,1): p.cuerno([(x-1,y-s*3,8),(x+a*4,y+s*3,6),(x+a*6,y+s*9,.4)],[1.8,1.4,0],m['filo'],(f'Pie{S}D',f'Pie{S}I'),6,3,espejo=True)
    for S,(x,y,h),s in (('F',(47,-18,113),-1),('T',(50,56,111),1)): p.cuerno([(x,y,h+2),(x+4,y+s*1,h+11),(x+4,y+s*5,h+21)],[3.2,2.2,0],m['hueso'],(f'Tibia{S}D',f'Tibia{S}I'),7,4,espejo=True)
    return p
VISTAS=((32,5),(90,3),(150,16),(24,2,.3,(0,-34,146)))
