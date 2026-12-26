"""Fundidor: mole acorazada que carga un volcán en el lomo y escupe escoria."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *
NOMBRE='Fundidor'
HUESOS=dict(Raiz=((0,0,0),(0,0,12),None),Cadera=((0,28,60),(0,62,52),'Raiz'),Pecho=((0,28,60),(0,-34,66),'Raiz'),
    Testa=((0,-38,62),(0,-88,54),'Pecho'),Mandibula=((0,-46,50),(0,-88,36),'Testa'),Buche=((0,-36,46),(0,-58,34),'Pecho'),
    Cola1=((0,62,52),(0,92,34),'Cadera'),Cola2=((0,92,34),(0,124,18),'Cola1'))
for S,e in (('D',1),('I',-1)):
    HUESOS.update({f'Brazo{S}':((30*e,-28,64),(46*e,-14,42),'Pecho'),f'Ante{S}':((46*e,-14,42),(46*e,-36,14),f'Brazo{S}'),f'Mano{S}':((46*e,-36,14),(48*e,-56,4),f'Ante{S}'),
        f'Muslo{S}':((22*e,44,52),(36*e,30,32),'Cadera'),f'Tibia{S}':((36*e,30,32),(34*e,52,12),f'Muslo{S}'),f'Meta{S}':((34*e,52,12),(37*e,34,4),f'Tibia{S}')})
def esculpe(vox=.7):
    t=Talla(82,(-108,132),(-2,132),vox,('roca','lava','boca','vientre')); T,E=t.tubo,t.elip
    # Cuerpo bajo y ancho.
    E((0,-4,60),(32,46,26),(4,0,0),8); E((0,36,56),(26,34,22),(-8,0,0),8); E((0,-30,56),(30,24,24),(0,0,0),8)
    T([(0,-34,38),(0,0,36),(0,40,38)],[14,17,13],9,'vientre')
    T([(0,56,52),(0,92,35),(0,124,20)],[17,9.5,3.2],9)
    # Buche: bolsa de lava bajo la garganta.
    E((0,-46,40),(15,16,13),(-10,0,0),6,'lava'); 
    for i in range(5): T([(0,-60+i*6.5,29-i*.2),(11,-56+i*6.5,35),(16,-50+i*6.5,46)],[1.5,1.9,1.5],2.4,'vientre')
    # Brazos enormes.
    E((31,-28,66),(17,19,18),(0,-20,0),6); T([(30,-28,64),(41,-22,53),(46,-14,42)],[15,13.5,10],5); E((43,-26,56),(9,12,13),(0,-20,0),3.5)
    T([(46,-14,42),(48,-25,30),(46,-36,15)],[10,12.5,9.5],4); E((53,-24,32),(6.5,9,12),(-30,0,0),3); E((41,-28,30),(5.5,8,11),(-30,0,0),3)
    T([(46,-36,15),(47,-44,9)],[9.5,9],4)
    for a,b in ((-11,3),(-4,-4),(4.5,-4.5),(12,1)): T([(47+a*.5,-42,10),(47+a*.85,-51+b,9.5),(47+a,-57+b,5)],[5.6,5.,3.8],2.2)
    # Patas traseras cortas.
    E((25,44,50),(13,17,17),(10,0,0),6); T([(22,44,52),(33,36,40),(36,30,32)],[13,11,8.5],5); T([(36,30,32),(36,43,22),(34,52,13)],[8.5,8,5.8],3.5); T([(34,52,12),(36,42,7),(37,36,5)],[6,6,6],3)
    for a,b in ((-8,2),(0,-2),(8,2)): T([(36.5+a*.5,38,7),(36.5+a,30+b,5)],[4.6,3.4],2)
    # Pliegues gruesos en cuello, codos y flancos.
    for i in range(4): T([(0,-31-i*4.6,87-i*4),(17,-34-i*4,76-i*3.5),(24-i,-36-i*3,60-i*2)],[2.4,3.,2.2],3)
    for i in range(5): T([(28.5,4+i*8,66),(31-i*.8,6+i*8,54),(25-i*.6,4+i*8,42)],[1.2,2.3,1.4],3)
    for i in range(3): T([(52,-13+i*1.5,46-i*4),(55,-19,42-i*4),(50,-27,42-i*4)],[1,1.6,1],2)
    # Cabeza de yunque: ancha, plana, hundida entre los hombros.
    E((0,-54,64),(21,20,13),(-10,0,0),5); T([(0,-60,62),(0,-78,56),(0,-88,51)],[15,12,8.5],4,aplana=(0,1.35))
    T([(21,-50,68),(18.6,-63,66.6),(11.5,-75,62),(5,-82,59)],[5,6,5.4,3],2.2,'roca'); T([(18,-54,57),(20,-66,51.5),(13,-81,49)],[5,4.4,3.6],2.8)
    T([(0,-52,77),(0,-68,70),(0,-84,60)],[4.5,4,3.2],2.6,'roca')
    E((16.6,-67.5,60),(4.2,5,3.2),(20,0,-26),1.4,resta=True); E((5.4,-90.5,56),(2.2,3,1.7),(20,0,20),1.2,resta=True)
    # Boca abierta con resplandor dentro.
    T([(0,-44,50),(0,-66,46.5),(0,-92,42)],[8,8.5,6.5],2.4,'lava',resta=True,aplana=(0,1.75))
    T([(17,-46,51),(18.5,-58,42),(14,-76,36),(6,-87,34),(0,-89,34)],[6.4,6,5.2,4.6,4.8],3); T([(0,-56,38),(0,-80,33.5)],[8,6.4],4,'vientre',aplana=(0,1.5))
    T([(0,-52,42),(0,-68,40),(0,-79,39)],[5.5,4.8,3],1.4,'lava',aplana=(0,1.6))
    # Coraza de basalto: losas grandes solapadas con grietas de fuego entre ellas.
    z=np.random.default_rng(11)
    losas=[(0,-22,84,17,14),(0,3,88,19,15),(0,28,82,17,14),(0,51,70,13,13),(20,-10,81,13,14),(23,15,77,13,14),(19,38,70,11,13),(31,2,66,8,14),(29,28,62,8,13),(0,72,55,9,10),(0,90,42,7,8),(0,106,32,5,7)]
    for i,(x,y,h,a,b) in enumerate(losas):
        n=np.array([x/32,(y-8)/95,.85]); n/=np.linalg.norm(n); g=(-math.degrees(math.asin(n[1]))-10,math.degrees(math.atan2(n[0],n[2])),z.uniform(-12,12) if x else 0)
        E((x,y,h),(a*1.05,b*1.05,3.6),g,1.2,'lava',lado=x>0); E((x*1.03,y-1,h+3.2),(a*.93,b*.95,6.2),g,.5,'roca',lado=x>0)
    E((40,-26,73),(11,14,7),(0,38,8),.8,'roca'); E((55,-26,33),(4.4,9,12),(-28,0,0),.8,'roca'); E((50,-41,15),(6.5,7,5),(20,20,0),.8,'roca')
    # Chimeneas.
    for x,y,h,a,b,L in ((0,-6,92,2,-6,24),(12,14,88,14,20,20),(-0.,30,86,0,38,15),(24,-4,82,31,-2,15)):
        T([(x,y,h-6),((x+a)/2,(y+b)/2,h+L*.45),(a,b,h+L)],[10.5,7.8,5.4],1.6,'roca',n=5); E((a,b,h+L+2),(4.2,4.2,11),(0,0,0),1.1,'lava',resta=True,lado=x>0)
    return t
def detalle(P,N,m):
    r=m['roca']; b,i=celdas(P+3*np.column_stack([ruido(P,9,k) for k in (1,2,3)]),7.5,3); f=np.round(ruido(P,11,5)*5)/5
    piel=1-np.clip(r+m['lava']+m['boca'],0,1)
    d=r*(1.5*(i-.5)+1.3*f-1.3*(1-paso(0,.13,b)))+piel*(.7*ruido(P,8,2)+.3*(paso(0,.3,celdas(P,6,7)[0])-.6)*paso(-.1,.25,ruido(P,26,9)))
    return d+m['lava']*.7*ruido(P,4,6)
def materiales():
    p=Mat('Piel'); ro=p.rampa(p.attr('roca'),.35,.6); la=p.rampa(p.attr('lava'),.4,.75); vi=p.attr('vientre'); v=p.deforma(p.obj,8,3)
    gd=p.rampa(p.ruido(22),.42,.56); bor=p.mezcla(p.rampa(p.voro(2.,v=v),0,.16),p.rampa(p.voro(4.2,v=v),0,.14),gd); man=p.rampa(p.ruido(16,5,.6),.42,.6)
    c=p.mezcla('#43241F','#743A26',man); c=p.mezcla(c,'#2E1A18',p.op('MULTIPLY',p.rampa(p.ruido(6,4,.6),.5,.65),.7)); c=p.mezcla(c,'#B5825A',p.op('MULTIPLY',vi,.75)); c=p.mezcla(p.mezcla(c,'#1C0F0E',.45),c,bor)
    n=p.ruido(5,6,.7); rc=p.mezcla('#1B1B21','#474850',p.rampa(n,.35,.68)); rc=p.mezcla(rc,'#77706C',p.op('MULTIPLY',p.rampa(p.z(),.45,.95),p.rampa(p.ruido(3.5,5,.7),.45,.62)))
    c=p.mezcla(c,rc,ro)
    cav=p.rampa(p.canto(),.40,.5); c=p.mezcla(p.mezcla(c,'#090708',.75),c,cav); c=p.mezcla(c,p.mezcla(c,'#D9BFA4',.42),p.rampa(p.canto(),.535,.64))
    # Lava: costra oscura con venas incandescentes.
    ve=p.voro(5.5,v=p.deforma(p.obj,5,4)); ca=p.op('SUBTRACT',1.,p.rampa(ve,.02,.3)); cal=p.op('MAXIMUM',ca,p.rampa(p.ruido(7),.46,.66))
    c=p.mezcla(c,p.mezcla('#2A0E08','#E0480E',cal),la)
    lu=p.mezcla('#200300','#FF5A08',cal); lu=p.mezcla(lu,'#FFC24A',p.rampa(p.op('MULTIPLY',ca,p.rampa(p.ruido(9),.4,.6)),.45,1.)); lu=p.mezcla('#000000',lu,la)
    # Grietas finas encendidas en la roca.
    g=p.op('SUBTRACT',1.,p.rampa(p.voro(14,v=p.deforma(p.obj,6,6)),.0,.02)); g=p.op('MULTIPLY',p.op('MULTIPLY',g,ro),p.rampa(p.ruido(18),.5,.58)); lu=p.mezcla(lu,'#FF6A12',g)
    r=p.mezcla(p.op('ADD',.45,p.op('MULTIPLY',p.ruido(4),.25)),p.op('ADD',.6,p.op('MULTIPLY',n,.3)),ro)
    al=p.mezcla(p.op('MULTIPLY',bor,.2),p.op('MULTIPLY',n,1.1),ro); piel=p.cierra(c,r,luz=lu,altura=al)
    d=Mat('Diente'); t=d.attr('largo'); c=d.mezcla('#4A3428','#D9C6A0',d.rampa(t,.05,.6)); c=d.mezcla(c,'#8C6A48',d.rampa(d.ruido(2.4,4,.6,d.coord((1,1,.3))),.5,.7)); diente=d.cierra(c,.38,altura=d.op('MULTIPLY',d.ruido(1.2,3,.6,d.coord((1,1,.25))),.15))
    g=Mat('Garra'); t=g.attr('largo'); garra=g.cierra(g.mezcla('#17130F','#5C4A3C',g.rampa(t,.4,1.)),.4,altura=g.op('MULTIPLY',g.ruido(1.5),.2))
    k=Mat('Cristal'); t=k.attr('largo'); ve=k.ruido(5,3,.6); cristal=k.cierra(k.mezcla('#2C1450','#9A5BE8',k.rampa(k.op('ADD',t,k.op('MULTIPLY',ve,.4)),.35,1.25)),.14,luz=k.mezcla('#000000','#8A3CFF',k.op('MULTIPLY',k.rampa(t,.35,1.1),.45)))
    o=Mat('Ojo'); ojo=o.cierra('#FFC040',.1,luz='#FF9A18')
    return dict(piel=piel,diente=diente,garra=garra,cristal=cristal,ojo=ojo)
def piezas(m):
    p=Piezas(); z=np.random.default_rng(6)
    # Colmillos inferiores de jabalí y molares.
    p.cuerno([(13.5,-76,37),(18,-86,43),(17,-92,55),(14,-90,64)],[4.2,3.6,2.4,0],m['diente'],'Mandibula',9,5,espejo=True)
    p.cuerno([(17.6,-66,40),(22.5,-72,45),(22.5,-76,54)],[3,2.3,0],m['diente'],'Mandibula',8,4,espejo=True)
    for i,(x,y) in enumerate(((3,-90),(8,-86.5),(15.5,-71),(16.4,-61),(16.6,-55))): p.cuerno([(x,y,37),(x,y-.6,41.5),(x*.97,y,45+z.uniform(-1,1.5))],[2.3,2,.3],m['diente'],'Mandibula',7,3,espejo=True)
    for i,(x,y) in enumerate(((3.4,-91),(8.5,-87.5),(12.8,-80),(15.6,-71),(17,-62))): p.cuerno([(x,y,52-i*.2),(x,y-.5,47),(x*.98,y,43.5-z.uniform(-1,1.5))],[2.3,1.9,.3],m['diente'],'Testa',7,3,espejo=True)
    for a,b in ((-11,3),(-4,-4),(4.5,-4.5),(12,1)): q=np.array((47+a,-57+b,5)); p.cuerno([q+[0,2,1],q+[a*.06,-7,2.6],q+[a*.1,-14,-4.4]],[3.7,3.1,0],m['garra'],('ManoD','ManoI'),8,4,espejo=True)
    for a,b in ((-8,2),(0,-2),(8,2)): q=np.array((36.5+a,30+b,5)); p.cuerno([q+[0,2,0],q+[0,-4,1],q+[0,-9.5,-4.5]],[3,2.4,0],m['garra'],('MetaD','MetaI'),7,3,espejo=True)
    # Mineral violeta incrustado, lejos de la boca para no competir con el fuego.
    for i,(b,d,L,r,h) in enumerate((((13,46,72),(.35,.7,.8),25,4.6,'Cadera'),((19,49,66),(.7,.7,.55),18,3.7,'Cadera'),((8,53,70),(.1,.85,.6),17,3.4,'Cadera'),((22,42,68),(.9,.2,.6),13,3,'Cadera'),((44,-18,76),(.7,.3,.8),17,3.7,('BrazoD','BrazoI')),((48,-24,73),(.9,-.05,.55),12,2.9,('BrazoD','BrazoI')))): p.cristal(b,d,L,r,m['cristal'],h,6,.34,i,True)
    p.ojo((14.2,-67.6,59),2.7,m['ojo'],'Testa',(1,1,.8)); return p
VISTAS=((35,10),(90,5),(150,24),(24,4,.5,(0,-62,54)))
