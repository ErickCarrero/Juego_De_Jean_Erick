"""Acechador: cazador de cuatro patas, cráneo desnudo y melena de púas de obsidiana."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *
NOMBRE = 'Acechador'
HUESOS = dict(
    Raiz=((0,0,0),(0,0,12),None), Cadera=((0,30,88),(0,58,86),'Raiz'), Pecho=((0,30,88),(0,-40,92),'Raiz'),
    Cuello=((0,-40,97),(0,-72,101),'Pecho'), Testa=((0,-72,101),(0,-122,90),'Cuello'), Mandibula=((0,-77,94),(0,-118,75),'Testa'),
    Cola1=((0,58,86),(0,96,78),'Cadera'), Cola2=((0,96,78),(0,134,66),'Cola1'), Cola3=((0,134,66),(0,186,64),'Cola2'))
for S, e in (('D',1),('I',-1)):
    HUESOS.update({f'Brazo{S}':((15*e,-40,86),(21*e,-20,56),'Pecho'), f'Ante{S}':((21*e,-20,56),(20*e,-37,22),f'Brazo{S}'), f'Mano{S}':((20*e,-37,22),(21*e,-54,2),f'Ante{S}'),
        f'Muslo{S}':((12*e,50,84),(19*e,27,52),'Cadera'), f'Tibia{S}':((19*e,27,52),(17*e,62,31),f'Muslo{S}'), f'Meta{S}':((17*e,62,31),(18*e,49,6),f'Tibia{S}'), f'Pie{S}':((18*e,49,6),(19*e,32,2),f'Meta{S}')})

def esculpe(vox=.7):
    t = Talla(46, (-132, 194), (-2, 128), vox, ('hueso','cuenca','vientre','boca','dedo'))
    T, E = t.tubo, t.elip
    # Tronco: caja torácica honda, cintura estrecha, pelvis marcada.
    E((0,-20,86),(17,36,22),(8,0,0),6); E((0,-33,78),(13,20,20),(18,0,0),6,'vientre',peso=.6)
    T([(0,10,90),(0,34,91),(0,56,86)],[14,9.6,12],8); T([(0,-5,72),(0,20,80),(0,42,80)],[10,6,8],8,'vientre',peso=.7)
    E((9,50,87),(8,15,12),(10,0,8),6)
    # Cola.
    T([(0,60,86),(0,96,78),(0,134,66),(0,165,62),(0,186,65)],[9.5,6,3.8,2.3,1.1],7)
    # Cuello: trapecio y cuerdas laterales.
    T([(0,-32,99),(0,-52,101),(0,-74,101)],[14,10.5,9],8); T([(9,-40,88),(7.5,-58,92),(6.5,-76,96)],[5,4,3],3.5)
    T([(0,-44,82),(0,-60,89),(0,-76,93)],[8,5.5,4],5,'vientre',peso=.6)
    # Omóplato y brazo.
    E((13.5,-34,102),(6.5,13,19),(-24,0,-8),4); E((18,-41,86),(8.8,11,16),(-18,0,0),3.4)
    T([(15,-40,86),(20,-28,68),(21,-20,56)],[9,8.6,5.6],3.6); E((21,-20,69),(6.4,9.5,14),(-26,0,0),3)
    T([(21,-20,57),(21.5,-29,40),(20,-37,22)],[6.2,5.8,3.7],3); E((24.2,-24,46),(4.6,6.6,12.5),(-26,0,0),2.2); E((18,-28,44),(3.8,5.6,11.5),(-26,0,0),2.5)
    E((21.5,-17,56),(3,3.4,4),(0,0,0),2,'dedo',peso=.6)
    T([(20,-37,23),(20.5,-41,12),(21,-45,6.5)],[3.8,4.2,5.],3)
    for a,b in ((-6.5,-3),(-2,-5.5),(2.8,-5.5),(7,-2.5)): T([(21+a*.45,-44,7.5),(21+a*.8,-49+b*.45,7.8),(21+a,-54+b,4)],[2.9,2.5,1.9],1.6,'dedo')
    T([(18,-39,13),(15.5,-44,8.5)],[2.2,1.4],1.5,'dedo')
    # Pata trasera.
    E((14,45,74),(8,13,18),(24,0,0),5); T([(13,50,83),(18,36,64),(19,27,52)],[10,8.5,5.2],5); E((16.5,54,66),(5.5,8,15),(-20,0,0),4)
    E((19.5,26,53),(4.2,4.5,5),(0,0,0),2.5); T([(19,28,52),(18.5,44,42),(17,62,31)],[5.4,5.2,2.8],3); E((18.3,45,46),(4.2,9,5),(30,0,0),3)
    T([(17,61,30),(17,65,35)],[2.7,1.8],2,'dedo',peso=.6); T([(17,62,31),(17.5,56,18),(18,49,7)],[3.2,2.9,3.6],2.5)
    for a,b in ((-5.5,1),(-1,-2.5),(3.5,-2),(7,2)): T([(18+a*.4,48,7),(18+a*.8,42+b*.4,7),(18+a,36+b,3.8)],[2.7,2.3,1.8],1.6,'dedo')
    # Costillas, vértebras, ingles y tendones: la lectura de animal hambriento.
    for i in range(7):
        y=-38+i*8.2; q=1-abs(i-2.5)*.075
        T([(3,y+5,105-i*1.6),(15.6*q,y+1.5,95-i),(17*q,y-3,80),(9*q,y-10,66+i*1.6)],[1.1,1.7,1.7,1.],2.6)
    for i in range(17):
        y=-52+i*8; z=np.interp(y,[-52,-32,0,34,58,96],[111,113,109,103,96,84]); T([(0,y,z-2),(0,y+3,z+1.6)],[2.7,1.5],2)
    for i in range(6):
        y=-15+i*8.4; T([(10.2-i*.6,y,72+i*2.4),(9.2-i*.6,y+2.5,81+i*1.6)],[2.4,1.2],2.5,'vientre',peso=.4)
    # Cráneo desnudo: placas de hueso con cuencas, pómulos y hocico largo.
    h='hueso'
    E((0,-84,104),(11,15,9.5),(-8,0,0),3,h); T([(0,-90,102),(0,-106,97),(0,-121,90)],[9,7,5.2],3,h,aplana=(0,.92))
    T([(11.6,-84,109),(9.4,-94,106.2),(5.2,-104,101)],[2.6,3.,1.6],1.3,h); T([(3.4,-82,112),(3,-100,104)],[2.6,1.2],1.5,h); T([(0,-80,113),(0,-98,107),(0,-116,96)],[2.4,1.5,1.4],1.8,h)
    T([(10,-77,101),(12.3,-88,95.5),(8,-102,92.5)],[3.2,2.7,2.],1.6,h); T([(6,-70,108),(8.5,-62,110.5)],[4,2.2],3,h)
    T([(5.4,-98,92.5),(4.8,-110,88.5),(2.5,-122,86.5),(0,-124,86.3)],[2.8,2.6,2.3,2.2],1.8,h)
    for c,r,g in (((8.8,-93,100.6),(3.6,4.9,2.7),(26,0,-18)),((6.6,-101.5,99),(2.,2.5,1.7),(20,0,-18))): E(c,r,g,1.1,'cuenca',True)
    E((2.6,-121.5,92.5),(1.3,2.8,1.7),(25,0,14),.8,'cuenca',True); E((9.5,-83,106.5),(2.2,5.5,2.4),(0,0,0),1.4,h,True)
    # Paladar y garganta.
    T([(0,-80,92),(0,-100,89),(0,-117,84.5)],[5.6,4.1,2.6],1.6,'boca',resta=True)
    T([(0,-76,93),(0,-84,91)],[4,3.6],2,'boca')
    # Mandíbula abierta.
    T([(9.5,-76,96),(9.2,-82,87),(6.6,-98,80),(3.8,-112,74.5),(0,-118,74)],[3.2,3.3,2.7,2.4,2.6],1.4,h)
    T([(7,-84,83),(4,-100,76.5),(0,-114,72)],[1.8,1.9,1.6],1.5,h); T([(0,-114,72.5),(0,-119,73)],[2.4,1.9],1.2,h)
    T([(0,-80,86),(0,-96,79.5),(0,-110,75)],[4.6,3.4,2.2],2,'boca'); T([(0,-84,88.5),(0,-97,83.6),(0,-107,80.5)],[2.9,2.4,1.2],.7,'boca',aplana=(0,1.35))
    T([(9.8,-76,99),(10.6,-79,93),(9.6,-83,87)],[2.8,2.5,2.],2)   # masetero
    return t

def detalle(P,N,m):
    piel=1-np.clip(m['hueso']+m['boca']+m['cuenca'],0,1)
    d=piel*.45*ruido(P,9,1)+m['hueso']*(.35*ruido(P,5,3)-.5*(1-paso(0,.09,celdas(P*[1,.6,1],13,4)[0]))*paso(-.1,.3,ruido(P,14,8)))
    pl=np.sin(P[:,1]*1.05+3*ruido(P,12,5))*np.exp(-((P[:,2]-88)/9)**2)*np.exp(-((P[:,1]+58)/12)**2)
    arr=np.sin((P[:,1]-P[:,2]*.45)*1.25+2.4*ruido(P,10,6))*np.exp(-((P[:,1]-38)/9)**2)*np.exp(-((P[:,2]-70)/10)**2)
    return d+piel*(.38*pl+.3*arr)

def materiales():
    # Piel: carbón azulado con vientre pálido, manchas y poro de reptil.
    p=Mat('Piel'); v=p.deforma(p.obj,9,3.5); hu=p.attr('hueso'); vi=p.attr('vientre'); bo=p.attr('boca'); de=p.attr('dedo')
    esc=p.voro(1.75,v=v); borde=p.rampa(esc,.0,.16); celd=p.voro(1.75,'F1',v,'Color'); fino=p.voro(.62)
    man=p.rampa(p.ruido(15,5,.6),.44,.6); man2=p.rampa(p.ruido(5,4,.6,dist=.8),.5,.62)
    sep=p.n('ShaderNodeSeparateXYZ'); p.nt.links.new(p.obj,sep.inputs[0]); alto=p.rampa(p.op('ADD',sep.outputs[2],p.op('MULTIPLY',p.ruido(14),26)),70,112); c=p.mezcla(p.mezcla('#4A2C38','#6E4046',man),p.mezcla('#1D2836','#33465A',man),alto)
    fr=p.op('SINE',p.op('ADD',p.op('MULTIPLY',sep.outputs[1],.36),p.op('MULTIPLY',p.ruido(11),9))); c=p.mezcla(c,'#0D1119',p.op('MULTIPLY',p.rampa(fr,.1,.6),p.op('MULTIPLY',p.rampa(sep.outputs[2],52,88),.8))); c=p.mezcla(c,'#171B26',p.op('MULTIPLY',man2,.75)); c=p.mezcla(c,'#8E7A74',p.op('MULTIPLY',vi,p.rampa(p.ruido(6),.3,.62)))
    c=p.mezcla(c,'#10131B',p.op('MULTIPLY',p.op('SUBTRACT',1.,borde),.22)); c=p.mezcla(c,'#151820',p.op('MULTIPLY',de,.7))
    # Hueso: marfil sucio, grietas y sangre vieja junto a la boca.
    hv=p.deforma(p.obj,7,4); gr=p.op('ADD',p.rampa(p.voro(13,v=hv),.0,.012),p.rampa(p.ruido(16),.42,.5)); hn=p.ruido(4,6,.65,p.coord((1,.35,1)))
    hc=p.mezcla('#B7A483','#E4D9BF',p.rampa(hn,.35,.62)); hc=p.mezcla(hc,'#6B4E37',p.op('MULTIPLY',p.rampa(p.ruido(8,5,.65),.5,.68),.75)); hc=p.mezcla('#3A2A20',hc,gr); s2=p.n('ShaderNodeSeparateXYZ'); p.nt.links.new(p.obj,s2.inputs[0]); hc=p.mezcla(hc,'#4A2F27',p.op('MULTIPLY',p.rampa(p.op('ADD',s2.outputs[1],p.op('MULTIPLY',p.ruido(5,6,.7),22)),-84,-66),.8))
    c=p.mezcla(c,hc,p.rampa(hu,.35,.6)); c=p.mezcla(c,'#1A0F0C',p.rampa(p.attr('cuenca'),.25,.8)); c=p.mezcla(c,p.mezcla('#5A1A22','#A2434A',p.ruido(2.5)),p.rampa(bo,.35,.6))
    cav=p.rampa(p.canto(),.40,.5); c=p.mezcla(p.mezcla(c,'#0A0A10',.72),c,cav); c=p.mezcla(c,p.mezcla(c,'#CFC8C4',.5),p.rampa(p.canto(),.53,.64))
    r=p.op('ADD',p.op('MULTIPLY',p.ruido(3),.28),.38); r=p.mezcla(r,.62,hu); r=p.mezcla(r,.2,bo)
    al=p.op('ADD',p.op('MULTIPLY',borde,.1),p.op('MULTIPLY',p.rampa(fino,0,.2),.05)); al=p.mezcla(al,p.op('ADD',p.op('MULTIPLY',gr,.22),p.op('MULTIPLY',hn,.25)),p.rampa(hu,.35,.6)); al=p.mezcla(al,p.op('MULTIPLY',p.ruido(1.2),.2),bo)
    piel=p.cierra(c,r,altura=al)
    d=Mat('Diente'); t=d.attr('largo'); c=d.mezcla('#6E5136','#E9DFC6',d.rampa(t,.0,.45)); c=d.mezcla(c,'#C9B58F',d.rampa(d.ruido(1.2,4,.6,d.coord((1,1,.3))),.5,.7)); diente=d.cierra(c,.3)
    g=Mat('Garra'); t=g.attr('largo'); c=g.mezcla('#1A1719','#6D5C50',g.rampa(t,.55,1.)); garra=g.cierra(c,g.op('ADD',.25,g.op('MULTIPLY',g.ruido(1.5),.3)),altura=g.op('MULTIPLY',g.ruido(1.,3,.6,g.coord((1,1,.25))),.12))
    u=Mat('Pua'); t=u.attr('largo'); ve=u.ruido(2.2,4,.6,u.coord((1,1,1)),1.2); c=u.mezcla('#0E0C14','#2B2140',u.rampa(ve,.4,.7)); c=u.mezcla(c,'#8D5BD6',u.rampa(t,.55,1.)); 
    pua=u.cierra(c,.2,.0,luz=u.mezcla('#000000','#7A35E0',u.op('MULTIPLY',u.rampa(t,.6,1.),.55)),altura=u.op('MULTIPLY',ve,.2))
    o=Mat('Ojo'); ojo=o.cierra('#FFB02E',.1,luz='#FF8A12')
    return dict(piel=piel,diente=diente,garra=garra,pua=pua,ojo=ojo)

def piezas(m):
    p=Piezas(); z=np.random.default_rng(4)
    # Dientes: colmillos delante, hilera irregular detrás.
    ar=curva([(6.3,-90,91.8),(5.9,-101,88.8),(4.4,-113,85.6),(2.2,-122.5,84.6)],5); ab=curva([(6.7,-92,84.6),(5.8,-101,81.2),(3.9,-111.5,77),(1.5,-117.5,76.4)],5)
    for A,s,h,n in ((ar,-1,'Testa',9),(ab,1,'Mandibula',8)):
        for i in range(n):
            q=A[int(i*(len(A)-1)/(n-1))]; L=(3.1+2.2*i/(n-1)+z.uniform(-.5,.9))*(2.1 if i==n-2 else 1.35 if i==n-4 else 1)
            p.cuerno([q-[0,0,s*1.3],q+[.35,-.5,s*L*.55],q+[-.1,.7 if s<0 else .4,s*L]],[1.05+.3*(i==n-2),.8,0],m['diente'],h,6,3,espejo=True)
    ma=('ManoD','ManoI'); pi=('PieD','PieI')
    for a,b in ((-6.5,-3),(-2,-5.5),(2.8,-5.5),(7,-2.5)): q=np.array((21+a,-54+b,4.2)); p.cuerno([q+[0,1.5,.3],q+[a*.1,-4.5,1.1],q+[a*.15,-9.5,-4]],[1.75,1.35,0],m['garra'],ma,7,4,espejo=True)
    for a,b in ((-5.5,1),(-1,-2.5),(3.5,-2),(7,2)): q=np.array((18+a,36+b,4)); p.cuerno([q+[0,1.5,.3],q+[a*.1,-3.5,.8],q+[a*.12,-7.5,-3.7]],[1.6,1.2,0],m['garra'],pi,7,4,espejo=True)
    # Melena de púas: tamaño grande en la cruz, cae hacia la grupa.
    for i in range(15):
        y=-60+i*9.2; zt=np.interp(y,[-60,-32,0,34,58,96],[108,113,109,103,96,84]); L=np.interp(i,[0,3,6,14],[16,37,33,9])*z.uniform(.86,1.12)
        h='Cuello' if y<-44 else 'Pecho' if y<30 else 'Cadera' if y<58 else 'Cola1'
        p.cuerno([(0,y,zt-3),(z.uniform(-1,1),y+L*.42,zt+L*.55),(z.uniform(-2,2),y+L*1.05,zt+L*.72)],[L*.11+.9,L*.085+.5,0],m['pua'],h,6,4,.5,(1,0,0))
        if 0<i<10:
            K=L*z.uniform(.55,.78); x=5.6+z.uniform(-1,1.2)
            p.cuerno([(x*.8,y+3,zt-6),(x+K*.24,y+3+K*.45,zt-3+K*.42),(x+K*.36,y+3+K*1.05,zt-3+K*.5)],[K*.085+.6,K*.06+.4,0],m['pua'],h,6,4,.62,(1,0,0),True)
    for s,(y,zz,L) in enumerate(((150,64,9),(160,62.5,12),(171,63,14),(181,64.5,16))): p.cuerno([(0,y,zz),(2,y+L*.5,zz+L*.35),(3.5,y+L*1.1,zz+L*.35)],[1.3,.9,0],m['pua'],'Cola3',5,3,espejo=True)
    p.ojo((7.5,-93.2,100.4),2.0,m['ojo'],'Testa'); p.ojo((6.2,-101.4,98.8),1.0,m['ojo'],'Testa')
    return p

VISTAS=((35,8),(90,4),(150,18),(28,0,.42,(0,-90,93)))
