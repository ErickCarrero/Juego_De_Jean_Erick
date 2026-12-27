"""Viuda de cobre: rechoncha, blindada con cobre viejo, y un vientre enjaulado lleno de veneno que brilla."""
from comun import *
NOMBRE='Viuda'; E=1.32
PLANO=dict(largos=(27,17.5,34),cadera=(17,-10.5,14,26),cintura=(1,0,28),boca=(29,6.2,20.5),palpo=(27,10.5,21),alza=2,radio=44)
C0=np.array((-41.,0,15.)); R0=np.array((29.,27.,27.))   # vientre respecto a la cintura
def torax():
    t=Arte((-24,44),24,(6,46),.55); T,E=t.T,t.E
    T([(-18,0,27),(-6,0,28),(10,0,28),(24,0,25.5)],[6,10.5,10.5,8],2.)
    for x in (17,6.5,-4,-14.5): E((x,11.4,26),(5.4,5.6,5.4),k=1.); E((x+.4,12.6,30),(5.2,5,2.6),ladea=34,k=.3,m='placa')
    # Caparazón en tres tejas que montan una sobre otra.
    for x,z,a,r in ((-9,33.4,-14,(9.5,11.4,5.4)),(1.5,34.8,2,(9.8,12.4,5.8)),(13,33.4,14,(9.6,11.4,5.4))): E((x,0,z),r,cab=-a,k=.25,m='placa')
    for x,z in ((-9,38.6),(1.5,40.4),(13,38.6)): T([(x-6,0,z-1),(x,0,z),(x+6.5,0,z-1.4)],[.6,1.3,.5],.3,'hueso')
    E((0,0,20.4),(16,9,4),k=.8,m='blando')
    # Yelmo bajo con visera.
    E((24.5,0,26.5),(10,10.4,8.6),cab=-10,k=.9,m='placa'); T([(17,10,31),(26,9.6,32.6),(34,5.6,30.8),(37.4,0,29.4)],[1.4,2.6,2.4,1.9],.25,'placa',aplana=(2,.5)); T([(18,10,24),(27,9.8,21),(33,7,18.8)],[2.,2.4,1.6],.5,'placa'); E((33.4,0,22.4),(3.6,5.4,3.4),k=.5,m='hueso')
    for c,r in OJOS: E(c,(r*1.25,)*3,k=.2,m='boca',resta=True)
    def P(p,m):
        for c,r in OJOS: p.oj((c[0]-.25,c[1]*.97,c[2]),r,m['ojo'])
        for x in (17,6.5,-4,-14.5): p.cu([(x,15.4,32),(x-1,18.6,35.4),(x-4,20,39)],[1.7,1.2,0],m['espina'],6,3,esp=True)
        for i in range(8): p.pelo((18+i*2,9.4-i*.25,20-i*.2),(.35,.7,-.6),3.6,.2,m['pelo'],esp=True)
        for i in range(7): p.pelo((-14+i*4,8.2,37.4),(-.3,.55,.8),4.2,.17,m['pelo'],esp=True)
    return t,P,4200
OJOS=(((34.2,3.,27.),1.8),((31.8,7.,26.8),1.3),((28,9.2,27.6),1.),((35.6,1.6,23.9),.95))
def abdomen():
    t=Arte((-78,4),32,(-20,50),.7,('placa','hueso','blando','saco','boca')); T,E=t.T,t.E
    T([(-6,0,1),(-15,0,4),(-22,0,9)],[4,4.6,8],1.5,'blando'); E(C0,R0,k=2.,m='saco'); E(C0+[-22,0,-9],(9,9,8),k=3,m='saco')
    # Costillas de cobre: meridianos que abrazan el veneno y un lomo de tejas.
    for az in (28,62,98):
        q=math.radians(az); pts=[]
        for el in (80,55,28,0,-26,-46): e=math.radians(el); pts.append(C0+R0*1.03*[math.cos(e)*math.cos(q)*1.,math.cos(e)*math.sin(q),math.sin(e)])
        T(pts,[2.4,2.9,2.7,2.4,1.9,.7],.35,'placa')
    q=math.radians(142); T([C0+R0*1.03*[math.cos(e)*math.cos(q),math.cos(e)*math.sin(q),math.sin(e)] for e in np.radians((80,55,28,0,-26,-44))],[2.4,2.9,2.7,2.4,1.9,.7],.35,'placa')
    for i,el in enumerate((158,132,106,80,54,30)):
        e=math.radians(el); c=C0+R0*.96*[math.cos(e),0,math.sin(e)]; w=(9.5,12.5,14,14,12,8.5)[i]; E(c,(8.4,w,3.4),cab=(el-90),k=.25,m='placa'); T([C0+R0*1.07*[math.cos(e+d),0,math.sin(e+d)] for d in (.2,0,-.2)],[.3,1.5,.4],.3,'hueso')
    # Hileras y emblema de reloj de arena al dorso bajo.
    E(C0+[-29,0,-13],(4,5,4),k=1.,m='placa'); T([C0+[-31,2.4,-14],C0+[-36,3.2,-17]],[1.7,.8],.4,'placa'); T([C0+[-31,0,-16],C0+[-35,0,-21]],[1.6,.7],.4,'placa')
    def P(p,m):
        for i,(el,l) in enumerate(((146,8),(119,11),(93,13),(67,11),(42,8))):
            e=math.radians(el); n=np.array((math.cos(e),0,math.sin(e))); b=C0+R0*1.02*n; p.cu([b,b+n*l*.55+[-1.4,0,0],b+n*l*.9+[-l*.5,0,0]],[2.5,1.7,0],m['espina'],7,4)
            for s_ in (1,): n2=np.array((math.cos(e)*.88,.47,math.sin(e)*.88)); b=C0+R0*1.0*n2; p.cu([b,b+n2*l*.45+[-1,0,0],b+n2*l*.7+[-l*.35,0,0]],[1.8,1.2,0],m['espina'],6,3,esp=True)
        z=np.random.default_rng(5)
        for i in range(12):
            q=math.radians(z.uniform(40,150)); e=math.radians(z.uniform(-45,40)); n=np.array((math.cos(e)*math.cos(q),math.cos(e)*math.sin(q),math.sin(e))); p.pelo(C0+R0*1.0*n,n+[-.4,0,-.2],5.,.18,m['pelo'],esp=True)
    return t,P,5000
def colmillo(e):
    t=Arte((-7,14),9,(-13,8),.45); t.E((1.4,0,-1),(5.6,4.4,5),cab=-24,m='placa'); t.T([(-1,0,3),(4,0,3),(8,0,-1.5)],[1.6,2.4,1.4],.3,'placa'); t.E((-2,0,.4),(3.4,3.4,3.4),k=.6,m='blando'); t.E((5.6,0,-6),(2.9,3.2,2.8),k=.4,m='hueso')
    def P(p,m): p.cu([(5.2,0,-5),(9.6,e*.4,-9.4),(9.8,-e*1.2,-15),(5.6,-e*3.4,-19.6)],[2.7,2.4,1.5,0],m['uña'],9,5,.8); p.cu([(2.6,0,-6),(4.4,-e*.6,-9.4),(3.6,-e*1.6,-12)],[1.2,.8,0],m['espina'],5,3)
    return t,P,760
def palpo():
    t=Arte((-4,20),6,(-14,8),.45); t.E((0,0,0),(2.4,2.2,2.2),m='blando'); t.T([(0,0,0),(5.5,0,2.4),(11,0,1)],[1.9,2.4,1.7],.6,'placa'); t.T([(11,0,1),(14.5,0,-3),(15,0,-8)],[1.7,2.1,1.2],.4,'placa'); t.E((11.2,0,1),(1.9,1.9,1.9),k=.3,m='hueso')
    return t,lambda p,m:[p.cu([(15,0,-7.4),(15.4,0,-10),(13.6,0,-12.4)],[1.1,.8,0],m['uña'],5,3)]+[p.pelo((12+i*.8,1.2,-i*1.8),(.6,.8,-.3),2.8,.16,m['pelo'],esp=True) for i in range(4)],440
L=PLANO['largos']
def aros(xs,r):
    def f(t):
        for x,q in zip(xs,r): t.E((x,0,0),(1.5,q,q),k=.2,m='placa')
    return f
def tramo1():
    def P(p,m):
        p.cu([(12,0,4.4),(12.6,0,8),(9.4,0,11)],[1.6,1.1,0],m['espina'],6,3)
        for i in range(6): p.pelo((5+i*3.4,2.6,-1),(.3,.8,-.5),3.2,.17,m['pelo'],esp=True)
    return pata(L[0],(3.,4.1,3.8,2.9,2.1),collar=.3,extra=aros((7,18),(4.4,3.7))),P,560
def tramo2(): return pata(L[1],(2.3,3.,2.7,2.),collar=.22),lambda p,m:p.cu([(1.6,0,2.4),(.4,0,6),(-3.6,0,8.6)],[1.8,1.2,0],m['espina'],6,3),380
def tramo3():
    def P(p,m):
        p.cu([(L[2]*.7,0,0),(L[2]*.86,0,.5),(L[2],0,0)],[1.7,1.2,0],m['uña'],8,3)
        for a in (-1,1): p.cu([(L[2]*.86,a*.6,0),(L[2]*.93,a*2.6,.6),(L[2]*.985,a*3.4,-.2)],[.9,.6,0],m['uña'],5,3)
        for i in range(7): p.pelo((5+i*2.8,1.6,-.6),(.6,.7,-.4),3.2,.16,m['pelo'],esp=True)
    return pata(L[2],(2.1,2.9,2.4,1.8,1.2,.4),punta=True,extra=aros((6,15),(3.1,2.7))),P,460
PIEZAS=dict(Torax=torax,Abdomen=abdomen,ColmilloI=lambda:colmillo(1),ColmilloD=lambda:colmillo(-1),Palpo=palpo,Tramo1=tramo1,Tramo2=tramo2,Tramo3=tramo3)
def detalle(n,P,N,m):
    # Cobre martillado: golpes redondos y bordes comidos.
    g=celdas(P,5.5,11)[0]; pl=m['placa']; d=det(P,N,m,.05,.15); d=d+pl*(.32*paso(.0,.5,g)-.16)-pl*.5*paso(.25,.5,ruido(P,13,21))
    return d,dict(patina=np.clip(paso(.12,.6,ruido(P,22,31)+.35*(1-paso(0,.3,g))-.25*N[:,2]),0,1))
def materiales():
    c=dict(piel=('#1C0F0C','#40251C'),hondo='#0A0504',placa=('#6E3216','#B4642E','#E39A5C'),hueso=('#A07840','#F0D49A'),blando='#1B0E10',luz=('#C2F53E','#3F8E10','#123A06'),canto='#FFCB92',veta='#9CFF2E',rug=.27)
    p=Mat('Piel'); m=piel(p,c,1.,0,.72,lambda p,z:p.mezcla(z,p.mezcla('#1F5A4E','#6FC2A2',p.rampa(p.ruido(4,5,.65),.35,.65)),p.op('MULTIPLY',p.rampa(p.op('ADD',p.attr('patina'),p.op('MULTIPLY',p.op('SUBTRACT',p.ruido(3,5,.65),.5),.7)),.52,.75),.85)))
    q=p.sal; pa=p.rampa(p.attr('patina'),.5,.8); q['metal']=p.op('MULTIPLY',q['metal'],p.op('SUBTRACT',1.,p.op('MULTIPLY',pa,.8))); q['rug']=p.op('ADD',q['rug'],p.op('MULTIPLY',p.op('MULTIPLY',pa,p.attr('placa')),.3)); p.pon(p.p.inputs['Roughness'],q['rug']); p.pon(p.p.inputs['Metallic'],q['metal'])
    return dict(piel=m,ojo=ojo_mat('Ojo','#2C5A08','#CBFF4A'),espina=cuerno_mat('Espina','#7A3F1C','#D9A860','#FFF0C8'),**{'uña':cuerno_mat('Una','#2A120C','#7A4526','#D8FF70','#8CF02A',desde=.74)},pelo=cuerno_mat('Pelo','#2E1A12','#8A5A38','#E0B078'))
VISTAS=((35,8),(90,6),(150,20),(24,4,.42,(0,-95,95)))
