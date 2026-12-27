"""Nahra, matriarca de la Sima: montaña de basalto viva, corona de astas con una rota y la puesta brillando bajo el vientre."""
from comun import *
NOMBRE='Nahra'; E=4.45
PLANO=dict(largos=(31,19,39),cadera=(18,-11,14.5,27),cintura=(0,0,28),boca=(33,7,21.5),palpo=(30,12.5,22),alza=4,radio=50)
C0=np.array((-47.,0,13.)); R0=np.array((33.,28.,25.))
OJOS=(((42.,4.7,31.),2.1),((38.6,8.9,31.6),1.5),((33,11.2,32.4),1.15),((43.4,2.,27.4),.95),((41.4,7.6,27.),.95))
def cor(e): return ((-3,5.5*e,42),(-9,12*e,56),(-13,16*e,68))
def torax():
    t=Arte((-28,50),26,(6,80),.6); T,E=t.T,t.E
    T([(-20,0,28),(-6,0,30),(10,0,30),(26,0,28)],[7,11.5,11.5,9.5],2.2)
    for x in (18,7,-4,-15): E((x,12,27),(6,6.4,6),k=1.2); E((x+.5,13.4,31.6),(5.8,5.2,2.8),ladea=30,k=.3,m='placa'); T([(x+4,11.4,33.4),(x+1,14.6,34.2),(x-3,16.6,32.6)],[.9,1.4,.6],.3,'hueso')
    E((0,0,20),(18,9,4),k=.8,m='blando')
    # Escudo dorsal en losas quebradas y cresta de hueso.
    for x,y,z,r,a,l in ((-12,0,37.4,(8.5,8,5),-14,0),(0,0,39.6,(9.5,9,5.4),0,0),(13,0,38.4,(9.5,8.6,5),12,0),(-9,8,36.4,(8,6.2,4),-8,28),(4,8.8,37.2,(8.4,6.4,4),4,28),(16,8,35.6,(7.4,5.8,3.8),14,26)): E((x,y,z),r,cab=-a,ladea=l,k=.22,m='placa')
    T([(-16,0,41),(-4,0,45.4),(8,0,45),(20,0,41)],[.3,1.6,1.5,.2],.3,'hueso')
    # Zócalos de la corona.
    for y,x in ((0,-6),(5.4,-4),(10,0),(12.6,6)): E((x,y,42.4-y*.42),(3.2,3.,3),k=.7,m='hueso')
    # Cabeza: máscara de hueso con cejas de roca.
    E((30,0,29.5),(12,11,9),cab=-8,k=1.,m='placa'); E((36.4,4.7,29),(7.6,5.3,8),cab=-16,gira=10,k=.35,m='hueso'); T([(30,0,40),(38,0,37),(43,0,32),(44.4,0,26.4)],[.8,1.3,1.1,.4],.3,'placa'); T([(40.4,8.4,29),(43,5.4,25.4),(43,2.2,21.6)],[1.1,1.5,.5],.35,'hueso')
    T([(24,11.6,37),(32,11.4,36.6),(40,7.8,34.2),(45.6,2.4,29.6)],[1.8,3.4,3.4,1.],.25,'placa',aplana=(2,.5)); T([(23,12.4,28),(32,11.8,25),(40,9,23)],[.8,2.1,.6],.4,'placa')
    for c,r in OJOS: E(c,(r*1.42,)*3,k=.3,m='boca',resta=True)
    def P(p,m):
        for c,r in OJOS: p.oj((c[0]-.9,c[1]*.965,c[2]-.25),r*.74,m['ojo'])
        co=m['corona']
        p.cu([(-6,0,43),(-9,0,54),(-15,0,64),(-18,0,75)],[3.,2.5,1.6,0],co,10,6)
        p.cu([(-4,5.4,41),(-7,9.6,51),(-12.5,13.4,61),(-14,14.4,71)],[2.8,2.3,1.5,0],co,9,6)
        # Asta izquierda partida: muñón astillado con la brasa a la vista.
        p.cu([(-4,-5.4,41),(-6,-8.6,48),(-8.6,-10.8,53)],[2.8,2.5,2.1],co,9,4,tapa=True)
        for q,l in (((-9.8,-10.2,53),4.6),((-7.6,-12,53),3.),((-8.4,-9.6,52.6),2.4)): p.cu([q,(q[0]-.5,q[1]-.4,q[2]+l*.6),(q[0]-1.2,q[1]-.8,q[2]+l)],[.95,.55,0],co,5,2)
        p.cr((-8.4,-10.6,51.6),(-.35,-.3,1),3.6,1.25,m['brasa'],6,.5,3)
        p.cu([(0,10,38),(-1.5,17.4,45),(-6,23.6,53),(-6.6,25.4,62)],[2.5,2.1,1.4,0],co,9,6,esp=True); p.cu([(6,12.6,36.5),(6.6,20.4,40),(4.6,26.6,46),(6.4,29,53)],[2.1,1.7,1.1,0],co,8,6,esp=True)
        for y,l in ((1.2,3.4),(3.4,4.4),(5.6,4.6),(7.8,3.6)): p.cu([(42.4-y*.35,y,23.6),(43.2-y*.35,y,21.4),(41.6-y*.35,y*.9,23.4-l)],[1.,.75,0],m['uña'],6,3,esp=True)
        for i in range(9): p.pelo((20+i*2,11.6-i*.35,24-i*.25),(.4,.7,-.6),4.4,.2,m['pelo'],esp=True)
        for x in (18,7,-4,-15): p.cu([(x,17,32),(x-.6,20.6,35),(x-3,22.6,38.6)],[1.5,1.1,0],m['espina'],6,3,esp=True)
    return t,P,6800
def abdomen():
    t=Arte((-86,4),33,(-18,62),.75); T,E=t.T,t.E
    T([(-5,0,1),(-14,0,3),(-22,0,8)],[4.6,5.4,9],1.6,'blando'); E(C0,R0,k=2.); E(C0+[-20,0,-6],(14,14,13),k=4)
    # Puesta: racimos de huevos bajo una membrana, a cada costado y atrás.
    for x,y,z,r in ((-34,21,3,6.6),(-45,24,-1,7.4),(-57,22,1,6.8),(-67,16.5,4,5.8),(-39,15,-7,6.4),(-51,16,-9.4,7),(-63,12,-6,6.2),(-73,7.5,-1,5.4),(-46,6.4,-12.4,6),(-58,4.5,-11.6,5.6)): E((x,y,z),(r,r*.95,r),k=1.1,m='saco')
    T([(-26,18,9),(-40,26.6,8),(-56,26,10),(-72,18,12),(-80,6,13)],[.5,2.2,2.4,1.8,.6],.5,'hueso')
    for x,y in ((-32,21),(-43.5,25.4),(-55,25),(-66,19.6)): T([(x,y,9),(x-1,y*1.02,1),(x-2,y*.78,-8),(x-2.4,y*.42,-13.6)],[1.8,1.5,1.,.2],.4,'hueso')
    # Lomo de losas de basalto solapadas.
    for i,el in enumerate((156,130,104,78,52,28)):
        e=math.radians(el); c=C0+R0*.95*[math.cos(e),0,math.sin(e)]; w=(9,13,14.5,14.5,12.5,9)[i]; E(c,(9.6,w,4.6),cab=el-90,k=.22,m='placa')
        q=math.radians(42); n=np.array((math.cos(e)*math.cos(q),math.sin(q),math.sin(e)*math.cos(q))); E(C0+R0*.95*n,(9.2,9.4,4.2),cab=el-90,ladea=44,k=.22,m='placa')
        q=math.radians(68); n=np.array((math.cos(e)*math.cos(q),math.sin(q),math.sin(e)*math.cos(q))); 
        if 40<el<140: E(C0+R0*.95*n+[0,0,1],(9,7,3.4),cab=(el-90)*.5,ladea=70,k=.22,m='placa')
    E(C0+[-34,0,-6],(4.6,6,4.6),k=1.,m='placa'); T([C0+[-36,3,-8],C0+[-42,4,-12]],[2,.9],.4,'placa')
    def P(p,m):
        z=np.random.default_rng(8)
        # Estalagmitas de brasa que le han crecido encima.
        for i,(el,q,l) in enumerate(((140,0,13),(117,0,19),(92,0,23),(68,0,18),(43,0,12),(128,30,12),(103,32,16),(78,32,15),(54,30,11),(110,58,9),(84,60,10))):
            e=math.radians(el); q=math.radians(q); n=np.array((math.cos(e)*math.cos(q),math.sin(q),math.sin(e)*math.cos(q))); b=C0+R0*.99*n; d=n+[-.42,0,.25]
            p.cu([b-n*2,b+d*l*.45,b+d*l*.8+[-l*.12,0,0],b+d*l+[-l*.3,0,l*.05]],[2.9+l*.05,2.2+l*.02,1.2,0],m['espina'],8,4,esp=q>0)
            if i%2==1:
                for k in range(3): v=z.uniform(-.45,.45,3); p.cr(b+[-3+k*3,z.uniform(-1,1) if q>0 else 0,-.6],n+v*[1,1 if q>0 else .4,.4],z.uniform(4,7.5),1.5,m['brasa'],6,.4,i*7+k,q>0)
        for i in range(14):
            q=math.radians(z.uniform(20,75)); e=math.radians(z.uniform(20,160)); n=np.array((math.cos(e)*math.cos(q),math.sin(q),math.sin(e)*math.cos(q))); p.pelo(C0+R0*1.02*n,n+[-.5,0,-.1],7,.22,m['pelo'],esp=True)
    return t,P,7600
def colmillo(e):
    t=Arte((-9,18),11,(-17,10),.5); t.E((2,0,-1),(7,5.4,6.4),cab=-26,m='placa'); t.T([(-2,0,4),(5,0,4),(10.4,0,-1),(11,0,-6)],[.8,2.6,2.6,.8],.25,'placa'); t.E((-2.6,0,.4),(4.2,4.2,4.2),k=.6,m='blando'); t.E((8,0,-7.6),(3.2,3.6,3.),k=.4,m='hueso'); t.E((4,3.4,-3),(3,2.4,3.4),k=.3,m='placa')
    def P(p,m):
        p.cu([(7.6,0,-6.6),(13.6,e*.6,-11),(14.4,-e*1.4,-19),(8.6,-e*4.8,-26)],[3.3,3.,1.9,0],m['sable'],11,7,.7); 
        for i in range(4): p.cu([(4.6+i*.9,-e*3,-6.5-i*.9),(5.6+i*.9,-e*4.6,-9-i),(5.4+i,-e*5,-11.4-i)],[1.1,.8,0],m['uña'],5,2)
        for i in range(6): p.pelo((1+i*1.6,e*4.6,-2-i*.7),(.4,e*.8,-.5),4,.18,m['pelo'])
    return t,P,1300
def palpo():
    t=Arte((-5,28),7,(-19,10),.45); t.E((0,0,0),(2.9,2.7,2.7),m='blando'); t.T([(0,0,0),(7.5,0,3.6),(15,0,1.4)],[2.2,2.9,2.],.6,'placa'); t.T([(15,0,1.4),(19.4,0,-4),(20,0,-11)],[2.,2.5,1.4],.4,'placa'); t.E((15.2,0,1.4),(2.3,2.3,2.3),k=.3,m='hueso')
    def P(p,m):
        p.cu([(20,0,-10.4),(21,0,-14.6),(18.4,0,-18)],[1.4,1.1,0],m['uña'],7,3); p.cu([(14.4,0,3),(14.6,0,6.6),(11.6,0,9)],[1.3,.9,0],m['espina'],6,3)
        for i in range(6): p.pelo((16.5+i*.7,1.6,-1-i*1.8),(.6,.8,-.3),3.6,.18,m['pelo'],esp=True)
    return t,P,700
L=PLANO['largos']
def tramo1(r=(3.3,4.5,4.1,3.1,2.2),f=1.):
    def X(t):
        for x,z,q in ((6,2.4,3.4),(14,2.2,3.3),(22,1.4,2.7)): t.E((x,0,z*f),(5.4,q*f,2.5*f),cab=4,k=.22,m='placa')
        t.T([(4,0,-2.6),(14,0,-3.9*f),(25,0,-2.6)],[.7,1.1,.6],.3,'hueso')
    def P(p,m):
        for x,l in ((7,5),(14.5,7),(22,5)): p.cu([(x,0,4.6*f),(x-.6,0,4.6*f+l*.6),(x-3.6,0,4.6*f+l)],[1.5,1.,0],m['espina'],6,3)
        for i in range(8): p.pelo((4+i*3,2.8*f,-1.4),(.3,.8,-.5),4.2,.19,m['pelo'],esp=True)
    return pata(L[0],r,collar=.3,extra=X),P,1250
def tramo2(r=(2.5,3.3,3.,2.2)):
    def P(p,m):
        p.cu([(1.6,0,2.6),(0,0,7),(-5,0,10.6)],[2.2,1.5,0],m['espina'],8,4); p.cu([(9,0,2.8),(9.6,0,5.4),(7.4,0,7.4)],[1.2,.8,0],m['espina'],6,3)
        for i in range(4): p.pelo((4+i*3,2.4,-1),(.4,.8,-.5),4,.18,m['pelo'],esp=True)
    return pata(L[1],r,collar=.24),P,760
def tramo3():
    def X(t):
        t.T([(4,0,1.8),(13,0,2.4),(24,0,1.5)],[1.3,1.9,.8],.25,'placa')
        for x,q in ((7.5,3.2),(16,2.7)): t.E((x,0,0),(1.3,q,q),k=.2,m='hueso')
    def P(p,m):
        p.cu([(L[2]*.66,0,0),(L[2]*.85,0,.8),(L[2],0,0)],[1.9,1.4,0],m['sable'],9,4)
        for a in (-1,1): p.cu([(L[2]*.82,a*.7,0),(L[2]*.92,a*3.2,.8),(L[2]*.985,a*4.4,-.2)],[1.1,.8,0],m['uña'],6,3)
        for i in range(10): p.pelo((5+i*2.3,1.9,-.8),(.6,.7,-.4),4.4,.18,m['pelo'],esp=True)
    return pata(L[2],(2.3,3.1,2.6,1.9,1.3,.4),punta=True,extra=X),P,1050
def frente1(): return tramo1((3.7,5.4,5.,3.8,2.6),1.18)
def frente2(): return tramo2((3.,3.9,3.5,2.6))
def frente3():
    """Guadañas: con ellas hace la Corona rota y la Avalancha."""
    def X(t):
        t.T([(3,0,2),(13,0,3),(25,0,2)],[1.7,2.5,1.],.25,'placa'); t.T([(4,0,-2.4),(14,0,-3.4),(24,0,-2.2)],[1.2,1.8,.8],.3,'hueso')
        for x,q in ((7.5,3.9),(17,3.4)): t.E((x,0,0),(1.4,q,q),k=.2,m='hueso')
    def P(p,m):
        p.cu([(L[2]*.42,0,-.8),(L[2]*.66,0,-3.6),(L[2]*.88,0,-2.6),(L[2],0,0)],[2.6,3.7,2.1,0],m['sable'],11,6,.32)
        for i in range(6): p.cu([(6+i*3.2,0,-2.6),(8.4+i*3.2,0,-6.4),(12.4+i*3.2,0,-8.2)],[1.2,.8,0],m['uña'],6,3)
        for i in range(7): p.pelo((5+i*2.3,2.2,1),(.5,.8,.2),4.2,.18,m['pelo'],esp=True)
    return pata(L[2],(2.7,3.8,3.2,2.3,1.4,.4),punta=True,extra=X),P,1300
PIEZAS=dict(Torax=torax,Abdomen=abdomen,ColmilloI=lambda:colmillo(1),ColmilloD=lambda:colmillo(-1),Palpo=palpo,Tramo1=tramo1,Tramo2=tramo2,Tramo3=tramo3,Frente1=frente1,Frente2=frente2,Frente3=frente3)
def detalle(n,P,N,m):
    # Basalto: facetas partidas con grietas profundas.
    g,az=celdas(P+3*ruido(P,18,2)[:,None],15,13); pl=m['placa']; return det(P,N,m,.1,.22,.45)+pl*((az-.5)*1.5*paso(.02,.16,g)-.9*(1-paso(0,.09,g)))
def materiales():
    c=dict(piel=('#1D1114','#432229'),hondo='#090506',placa=('#1B181C','#3B3437','#6B5C56'),hueso=('#A08A72','#EFE0C6'),blando='#2A0E14',luz=('#BEEE3C','#4C9412','#1B3A08'),canto='#D8C2A8',veta='#FF5A1C',rug=.42)
    m=piel(Mat('Piel'),c,1.15,1.,.05)
    return dict(piel=m,ojo=ojo_mat('Ojo','#7A0C02','#FF5E16'),espina=cuerno_mat('Espina','#2A2224','#8E7A68','#EBDCC2',k=1.4),corona=cuerno_mat('Corona','#5A4238','#D9C4A2','#FFF3DC',k=1.6,desde=.75),sable=cuerno_mat('Sable','#1C1214','#5A3A34','#D4FF6A','#8AE82A',k=1.5,desde=.78),brasa=cristal_mat('Brasa','#8E1E06','#FF9A3C','#FF4A12'),pelo=cuerno_mat('Pelo','#231619','#6E4A40','#B08E70'),**{'uña':cuerno_mat('Una','#4A342C','#CDB594','#FFF0D6')})
VISTAS=((35,8),(90,6),(150,20),(22,3,.42,(0,-110,115)))
