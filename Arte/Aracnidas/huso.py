"""Huso: cazadora de patas de aguja. El abdomen es un huso de seda clara que deja ver el núcleo azul."""
from comun import *
NOMBRE='Huso'; E=1.32
PLANO=dict(largos=(33,19,41),cadera=(17,-10,11.5,27),cintura=(3,0,28),boca=(32,4.6,23.5),palpo=(30,7.4,24.5),alza=5,radio=50)
EJE=[(-17,0,1),(-25,0,3),(-38,0,8.5),(-55,0,18),(-72,0,30),(-86,0,42)]
def torax():
    t=Arte((-25,46),19,(12,46),.5); T,E=t.T,t.E
    T([(-19,0,28.5),(-8,0,30),(7,0,30),(19,0,29),(30,0,27)],[4,7.5,8.2,6.6,5],1.6)
    for x in (17,7,-3,-13): E((x,8.6,27),(4.3,5,4.2),k=1.); T([(x*.8,3,35),(x,8,32.5),(x*1.03,11,29.5)],[1.2,1.6,1.1],.35,'placa')
    E((1,0,34),(17,8.3,5.6),cab=3,k=.4,m='placa'); T([(-15,0,35.5),(-3,0,40),(11,0,40.2),(24,0,35.5),(36,0,30.5)],[.8,1.5,1.5,1.2,.7],.45,'placa'); E((0,0,21.5),(14,6.5,3.4),k=.8,m='blando')
    # Cabeza de punta de flecha con cejas en hoja.
    E((27,0,28.5),(11,6.4,5.6),cab=-8,k=1.,m='placa'); T([(13,3.6,36),(22,6.6,36.2),(31,6.6,34.4),(38,3.4,30.8),(41.5,.9,28)],[1.4,3.1,3.1,2.,.6],.2,'placa',aplana=(2,.42)); T([(20,7,27),(29,6.9,25.4),(35,4.9,23.8)],[1.2,1.5,.9],.4,'hueso'); T([(24,0,36),(33,0,32.6),(41,0,27.6),(42.5,0,24.6)],[1.2,1.6,1.3,.4],.4,'hueso')
    for c,r in (((34.6,4.1,29.6),1.75),((30.6,6.1,30.2),1.3),((26.6,6.7,30.6),1.),((37.9,2.3,27.4),.95)): E(c,(r*1.15,)*3,k=.2,m='boca',resta=True)
    def P(p,m):
        for c,r in (((34.4,3.9,29.5),1.5),((30.6,5.8,30.1),1.05),((26.6,6.4,30.5),.8),((37.6,2.2,27.3),.75)): p.oj(c,r,m['ojo'])
        for i,x in enumerate((-13,-6,2,10)): p.cu([(x,0,37.5+i*.6),(x-3,0,42+i),(x-7.5,0,45+i*1.2)],[1.2,.8,0],m['espina'],6,3)
        for x in (17,7,-3,-13): p.cu([(x,10.4,31),(x-1,13,34),(x-3,14.6,37.5)],[1.,.7,0],m['espina'],5,3,esp=True)
        for i in range(9): p.pelo((22+i*1.6,6.4-i*.3,25-i*.1),(.5,.8,-.5),3.6,.16,m['pelo'],esp=True)
    return t,P,4200
def abdomen():
    t=Arte((-100,6),19,(-16,60),.55); T,E=t.T,t.E
    T([(-10,0,1)]+EJE[:2],[2.3,2.1,3.6],.8,'blando'); T(EJE,[3,6.4,11.6,10.2,4.8,1.1],.8)
    # Anillos de quitina: la rueca que aprieta la seda.
    for x,z,a,R,g in ((-28,4,-20,8.9,1.5),(-46.5,13,-30,12.9,1.7),(-65,24.8,-35,8.6,1.4),(-78,35,-38,4.6,1.2)):
        E((x,0,z),(g,R,R),cab=a,k=.25,m='placa'); 
        for d in (-1,1): E((x+d*g*.9*math.cos(math.radians(a)),0,z+d*g*.9*math.sin(math.radians(a))),(g*.35,R*.985,R*.985),cab=a,k=.15,m='hueso')
    T([(-80,0,37),(-88,0,43.5),(-97,0,53)],[2.3,1.6,.3],.4,'placa')
    def P(p,m):
        for i,(x,z,R) in enumerate(((-46.5,13,12.9),(-65,24.8,8.6))):
            for b in (0,.8,1.6): c=math.cos(b); s=math.sin(b); p.cu([(x+c*R*.4,s*R*.92,z+c*R*.82),(x-1+c*R*.5,s*R*1.2,z+c*R*1.12),(x-7+c*R*.4,s*R*1.32,z+c*R*1.35)],[1.1,.8,0],m['espina'],5,3,esp=b>0)
        # Hebras sueltas.
        for i,(x,y,z,l) in enumerate(((-52,5,6,15),(-60,4,14,18),(-70,3,24,16),(-40,7,-1,11),(-34,3,-2,9))): p.cu([(x,y,z),(x-l*.4,y+1.5,z-l*.35),(x-l*.75,y+.6,z-l*1.05)],[.35,.28,0],m['hebra'],4,4,esp=i%2==0)
    return t,P,4600
def colmillo(e):
    t=Arte((-6,14),7,(-10,7),.4); t.E((1,0,-.5),(4.6,2.7,3.2),cab=-20,m='placa'); t.T([(1,0,1),(5,0,-1.5),(7.4,0,-4.6)],[2,2.4,1.9],.6,'placa'); t.E((-1,0,.4),(3,2.4,2.4),k=.6,m='blando'); t.E((7.4,0,-4.8),(1.9,2.1,2.),k=.3,m='hueso')
    def P(p,m): p.cu([(6.6,0,-4),(12,e*.4,-8.5),(12.5,-e*.8,-15.5),(8,-e*2.4,-22.5)],[1.7,1.5,1.,0],m['aguja'],8,5,.62); p.cu([(5,0,-4.6),(7.5,-e*.5,-8),(7,-e*1.2,-11.5)],[.9,.6,0],m['espina'],5,3)
    return t,P,700
def palpo():
    t=Arte((-4,24),5,(-17,8),.4); t.E((0,0,0),(2,1.7,1.7),m='blando'); t.T([(0,0,0),(6,0,3),(12.5,0,1.6)],[1.4,1.6,1.1],.6,'placa'); t.T([(12.5,0,1.6),(16.5,0,-3),(17.6,0,-9.5)],[1.2,1.2,.6],.4); t.E((12.7,0,1.7),(1.5,1.5,1.5),k=.3,m='hueso')
    return t,lambda p,m:[p.cu([(17.4,0,-9),(18,0,-12),(16.6,0,-14.6)],[.7,.5,0],m['aguja'],5,3)]+[p.pelo((14+i*.8,.5,-i*2),(.6,.8,-.3),2.6,.13,m['pelo'],esp=True) for i in range(4)],420
L=PLANO['largos']
def tramo1():
    def P(p,m):
        for i,x in enumerate((9,16,23)): p.cu([(x,0,2.6-i*.3),(x+1.6,0,5.2-i*.3),(x+4.6,0,7-i*.4)],[.7,.5,0],m['espina'],5,2)
        for i in range(6): p.pelo((6+i*4,1.6,-1),(.4,.7,-.6),2.8,.14,m['pelo'],esp=True)
    return pata(L[0],(1.9,2.4,1.9,1.4,1.05),collar=.25),P,560
def tramo2(): return pata(L[1],(1.1,1.45,1.25,.95),collar=.2),lambda p,m:p.cu([(1,0,1.4),(-.5,0,4.6),(-4.5,0,7.6)],[1.1,.8,0],m['espina'],6,3),380
def tramo3():
    def X(t): t.T([(4,0,-.6),(14,0,-1.3),(26,0,-.8)],[.4,.9,.3],.3,'hueso')
    def P(p,m):
        p.cu([(L[2]*.66,0,0),(L[2]*.84,0,.25),(L[2],0,0)],[.95,.62,0],m['aguja'],7,3)
        for i in range(8): p.pelo((6+i*3,.8,-.6),(.75,.55,-.5),3.-i*.15,.13,m['pelo'],esp=True)
    return pata(L[2],(1.,1.3,1.,.7,.4,.12),punta=True,extra=X),P,460
def frente3():
    """Las dos patas de delante acaban en agujas largas: con ellas caza."""
    def X(t): t.T([(3,0,-1),(13,0,-2.2),(25,0,-1.4)],[.6,1.3,.5],.3,'hueso')
    def P(p,m):
        p.cu([(L[2]*.45,0,-.2),(L[2]*.75,0,.9),(L[2]*1.0,0,0)],[1.6,1.15,0],m['aguja'],8,5,.55)
        for i in range(5): p.cu([(7+i*3.4,0,-1.8),(9+i*3.4,0,-4.4),(12+i*3.4,0,-5.6)],[.6,.4,0],m['espina'],4,2)
    return pata(L[2],(1.35,2.,1.7,1.1,.6,.12),punta=True,extra=X),P,620
PIEZAS=dict(Torax=torax,Abdomen=abdomen,ColmilloI=lambda:colmillo(1),ColmilloD=lambda:colmillo(-1),Palpo=palpo,Tramo1=tramo1,Tramo2=tramo2,Tramo3=tramo3,Frente3=frente3)
def detalle(n,P,N,m):
    d=det(P,N,m,.1,.12 if 'Tramo' in n or 'Frente' in n else .2); 
    if n!='Abdomen': return d,{}
    s,an,_,_=paso_axial(P,EJE); w=an/(2*math.pi); seda=np.clip(1-sum(m.values()),0,1)*paso(4,9,s)
    # Dos capas de hilo cruzadas. Donde ninguna tapa asoma el núcleo.
    v1=s/13+w*2; v2=s/13-w*2; ab=lambda v:np.abs((v%1)-.5)*2
    c1=paso(.34,.5,ab(v1)+.1*ruido(P,20,3)); c2=paso(.34,.5,ab(v2)+.1*ruido(P,20,5)); h=lambda v:np.abs(np.sin(math.pi*v*9))
    hilo=np.maximum(c1*(.75+.5*h(v1)),c2*(.35+.5*h(v2))); hueco=(1-np.maximum(c1,c2))
    return d*(1-seda)+seda*(2.0*hilo-1.4*hueco+.2*ruido(P,5,8)),dict(seda=seda,hueco=seda*hueco,hebras=np.clip(hilo/1.25,0,1))
def materiales():
    c=dict(piel=('#10152B','#263659'),hondo='#04060E',placa=('#0B1024','#1B2B52','#3A5E8C'),hueso=('#8791AC','#DDE4F0'),blando='#0E1326',luz=('#8CF6FF','#0E9AD0','#06304E'),canto='#B9DCF5',veta='#36D8FF',rug=.2)
    p=Mat('Piel'); m=piel(p,c,1.,.7,.12)
    # Seda: marfil frío con sombra entre hebras y el núcleo encendido detrás.
    q=p.sal; se=p.rampa(p.attr('seda'),.35,.6); hu=p.attr('hueco'); he=p.attr('hebras'); s=p.mezcla('#46527A','#CBD3E6',p.rampa(p.op('ADD',he,p.op('MULTIPLY',p.ruido(10,4,.6),.35)),.35,1.05)); s=p.mezcla(s,'#0A6E9C',p.rampa(hu,.3,.8))
    n=p.mezcla('#0A5F8F','#7DF3FF',p.rampa(p.ruido(9,4,.6),.35,.65)); q['color']=p.mezcla(q['color'],s,se); q['rug']=p.mezcla(q['rug'],.55,se); q['metal']=p.op('MULTIPLY',q['metal'],p.op('SUBTRACT',1.,se)); q['luz']=p.mezcla(q['luz'],p.mezcla('#000000',n,p.op('MULTIPLY',p.rampa(hu,.35,.9),.8)),se)
    m=p.cierra(q['color'],q['rug'],q['metal'],luz=q['luz'],altura=p.op('MULTIPLY',p.ruido(2,4,.65),.35))
    return dict(piel=m,ojo=ojo_mat('Ojo','#0B5E86','#9DF8FF'),espina=cuerno_mat('Espina','#1A2750','#9FB4D8','#F2F7FF'),aguja=cuerno_mat('Aguja','#26365F','#B9C6DE','#7DF0FF','#2FD6FF',desde=.72),pelo=cuerno_mat('Pelo','#1C2746','#8FA3C8','#DCE8FA'),hebra=cuerno_mat('Hebra','#BFC8DC','#E8EDF6','#9DEBFF'))
VISTAS=((35,8),(90,6),(150,20),(24,4,.42,(0,-95,105)))
