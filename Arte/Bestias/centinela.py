"""Centinela del taladro: coloso acorazado de brazos guadaña, cuerno barrena y núcleo de ámbar."""
import sys; from pathlib import Path; sys.path.insert(0, str(Path(__file__).parent))
from taller import *
NOMBRE='Centinela'
HUESOS=dict(Raiz=((0,0,0),(0,0,16),None),Cadera=((0,20,104),(0,40,96),'Raiz'),Pecho=((0,20,104),(0,-14,152),'Raiz'),Cuello=((0,-22,150),(0,-42,146),'Pecho'),Testa=((0,-42,146),(0,-78,132),'Cuello'),Mandibula=((0,-44,136),(0,-70,118),'Testa'))
for S,e in (('D',1),('I',-1)):
    HUESOS.update({f'Hombro{S}':((16*e,-14,150),(42*e,-14,152),'Pecho'),f'Brazo{S}':((42*e,-14,152),(66*e,8,106),f'Hombro{S}'),f'Ante{S}':((66*e,8,106),(60*e,-36,72),f'Brazo{S}'),f'Hoja{S}':((60*e,-36,72),(54*e,-62,2),f'Ante{S}'),
        f'Muslo{S}':((18*e,30,98),(29*e,4,64),'Cadera'),f'Tibia{S}':((29*e,4,64),(27*e,44,36),f'Muslo{S}'),f'Meta{S}':((27*e,44,36),(29*e,26,7),f'Tibia{S}'),f'Pie{S}':((29*e,26,7),(30*e,4,3),f'Meta{S}')})
def esculpe(vox=.85):
    t=Talla(92,(-92,82),(-2,206),vox,('placa','nucleo','boca')); T,E=t.tubo,t.elip
    # Tronco en V: pecho enorme, cintura corta.
    E((0,-8,140),(36,29,32),(18,0,0),8); E((0,8,118),(23,20,24),(10,0,0),10); E((0,30,100),(21,19,16),(-10,0,0),8); E((17,-26,142),(17,12,15),(0,0,-14),5); T([(0,-16,158),(0,-34,152),(0,-46,146)],[20,14,11],7)
    for i in range(3): T([(3.5,-23+i*7,117-i*9),(11,-21+i*7,116-i*9),(17,-12+i*7,118-i*9)],[4.2,4.6,3.4],3)
    E((30,8,140),(9,17,24),(0,-12,0),5)
    # Hombros y brazos.
    E((43,-13,151),(19,18,18),(0,0,0),6); T([(44,-13,150),(56,-3,128),(66,8,107)],[15,13.5,10],5); E((62,-3,126),(8,11,16),(-24,-22,0),4); E((52,6,128),(8,10,17),(-24,-22,0),4)
    T([(66,8,106),(65,-14,90),(60,-36,72)],[11,13.5,10],4); E((71,-10,93),(7,13,11),(35,0,0),3.5); E((58,-12,86),(6,13,9),(35,0,0),3.5); T([(60,-36,73),(60,-44,62)],[10.5,8.5],3)
    T([(66,10,108),(67,20,114)],[6.5,3],2.5,'placa')
    # Piernas digitígradas.
    E((21,28,90),(13,16,20),(22,0,0),6); T([(19,30,96),(26,14,78),(29,4,65)],[14,13,8.5],5); E((29,14,82),(6.5,11,16),(24,0,0),4)
    T([(29,4,65),(28.5,24,51),(27,44,37)],[8.6,9.4,5.4],3.5); E((28,27,57),(6,10,8),(35,0,0),3.5); T([(27,44,36),(28,36,20),(29,28,8)],[5.8,5.4,6.6],3); T([(27,45,38),(27,52,44)],[4.6,2.2],2,'placa')
    for a,b in ((-9,1),(0,-4),(9,1)): T([(29+a*.4,26,9),(29+a*.85,14+b*.5,8),(29+a,7+b,5)],[6,4.8,3.8],2)
    T([(29,30,8),(29,42,5)],[4.4,3],2)
    # Cabeza en cuña: escudo de una pieza sobre mandíbulas.
    pl='placa'
    E((0,-52,143),(15,18,12),(-22,0,0),4,pl); T([(0,-50,152),(0,-66,144),(0,-80,134)],[10,8,5.5],2,pl); T([(5,-46,155),(15,-40,160),(25,-28,168)],[5.5,5,1.8],2,pl); T([(13,-48,148),(13.5,-62,141),(7,-76,132.5)],[4.8,4.3,3],1.6,pl)
    E((10.6,-63.5,136.8),(4.6,5.6,1.9),(24,16,-26),1.,'boca',resta=True); E((12.8,-54.5,139.4),(3,4.6,1.5),(24,12,-14),1.,'boca',resta=True)
    T([(0,-46,133),(0,-62,127),(0,-72,124)],[9,6.5,4],2.2,'boca'); T([(11,-46,134),(12,-58,123),(7.5,-70,117),(2.6,-75,116)],[5.4,4.8,3.7,1.9],1.8,pl); T([(0,-50,126),(0,-62,120)],[6.4,4],3,'boca')
    # Placas por capas con el borde vivo.
    def losa(c,r,g,k=.7): t.losa(c,(r[0]*1.12,r[1]*1.12,r[2]*1.25),g,k,pl)
    for i in range(4): losa((0,-10+i*14,172-i*13-i*i*1.7),(19-i*2.2,14,6),(-24-i*13,0,0))
    losa((22,-2,170),(17,18,6.5),(-10,24,0)); losa((27,16,152),(14,16,6),(-48,30,0))
    losa((47,-13,167),(20,23,7),(4,16,0)); losa((61,-10,156),(17,22,6.5),(0,56,0)); losa((68,-5,138),(15,18,5.5),(-8,74,0)); losa((68,2,121),(11,13,4.5),(-20,72,0))
    losa((74,-12,96),(13,18,5),(35,78,0)); losa((67,-30,84),(11,12,5.5),(40,40,0)); losa((38.5,10,82),(18,14,5),(20,82,0)); losa((29.5,-6,66),(8.5,11,5),(72,0,0)); losa((29.5,31,20),(7,12,4),(62,0,0)) 
    losa((21,-39,150),(14,11,5),(68,14,-10)); losa((15,31,111),(12,16,6),(-30,28,0)); losa((30,34,98),(14,14,5),(0,72,0))
    # Núcleo: geoda abierta en el esternón.
    E((0,-35,136),(9.5,14,14.5),(0,0,0),1.6,'nucleo',resta=True); E((0,-26,136),(8,7,12),(0,0,0),2,'nucleo')
    for a in range(9):
        w=2*math.pi*a/9; T([(10.4*math.cos(w),-38.5+abs(math.cos(w))*2.5+2*math.sin(w),136+15*math.sin(w)),(13.5*math.cos(w),-35+abs(math.cos(w))*2+2*math.sin(w),136+19*math.sin(w))],[2.7,1.5],1.2,pl) if math.cos(w)>=-.01 else None
    return t
def detalle(P,N,m):
    p=m['placa']; b,i=celdas(P*[1,1,.8],27,5); piel=1-np.clip(p+m['nucleo']+m['boca'],0,1)
    fib=np.sin(P[:,2]*.75+P[:,0]*.5+4*ruido(P,14,3))
    return p*(.55*ruido(P,10,1)-1.1*(1-paso(0,.045,b))*paso(0,.25,ruido(P,22,4))+.35*np.round(ruido(P,15,7)*3)/3)+piel*(.42*fib+.6*ruido(P,8,6))+m['nucleo']*1.4*ruido(P,4,2)
def materiales():
    p=Mat('Piel'); pl=p.rampa(p.attr('placa'),.4,.6); nu=p.rampa(p.attr('nucleo'),.4,.7); bo=p.rampa(p.attr('boca'),.4,.6)
    n=p.ruido(9,6,.62); c=p.mezcla('#332C39','#5E4E58',p.rampa(n,.38,.64)); c=p.mezcla(c,'#1C1722',p.op('MULTIPLY',p.rampa(p.ruido(4,5,.6),.5,.66),.75))
    vet=p.op('SUBTRACT',1.,p.rampa(p.voro(27,v=p.deforma(p.obj,8,9)),0,.02)); ray=p.ruido(2,5,.7,p.coord((1,.25,1)))
    pc=p.mezcla('#14131F','#2E2B45',p.rampa(n,.35,.66)); pc=p.mezcla(pc,'#6E6A84',p.op('MULTIPLY',p.rampa(ray,.56,.72),.55)); pc=p.mezcla(pc,'#B9833A',p.op('MULTIPLY',vet,p.rampa(p.ruido(24),.46,.56))); c=p.mezcla(c,pc,pl); c=p.mezcla(c,'#3A1D22',bo)
    c=p.mezcla(p.mezcla(c,'#060509',.8),c,p.rampa(p.canto(),.4,.5)); c=p.mezcla(c,p.mezcla(c,'#D8C49A',.72),p.op('MULTIPLY',p.rampa(p.canto(),.535,.62),p.rampa(p.ruido(5),.35,.55)))
    ca=p.voro(4.5,'F1',None,'Color'); c=p.mezcla(c,p.mezcla('#8A4A08','#FFC861',ca),nu)
    lu=p.mezcla('#000000',p.mezcla('#B04A00','#FFB52E',ca),nu); lu=p.mezcla(lu,'#E08A1C',p.op('MULTIPLY',p.op('MULTIPLY',vet,pl),p.op('MULTIPLY',p.rampa(p.ruido(24),.5,.58),.8)))
    r=p.mezcla(p.op('ADD',.48,p.op('MULTIPLY',n,.2)),p.op('ADD',.16,p.op('MULTIPLY',ray,.42)),pl); al=p.mezcla(p.op('ADD',p.op('MULTIPLY',p.rampa(p.voro(1.9,v=p.coord((1,1,.45))),0,.2),.1),p.op('MULTIPLY',p.ruido(2.2,5,.65,p.coord((1,1,.35))),.5)),p.op('MULTIPLY',ray,.35),pl)
    piel=p.cierra(c,r,p.op('MULTIPLY',pl,.25),luz=lu,altura=al)
    o=Mat('Obsidiana'); sz=o.n('ShaderNodeSeparateXYZ'); o.nt.links.new(o.obj,sz.inputs[0]); t=o.attr('largo'); w=o.ruido(7,4,.55,o.coord((1,1,.5)),1.5); con=o.op('ABSOLUTE',o.op('SINE',o.op('ADD',o.op('MULTIPLY',t,46.),o.op('MULTIPLY',w,9.)))); c=o.mezcla('#0B0A12','#352F52',o.rampa(w,.4,.7)); c=o.mezcla(c,'#8E86B0',o.op('MULTIPLY',o.rampa(o.canto(),.56,.66),.9))
    obs=o.cierra(c,.13,.1,luz=o.mezcla('#000000','#FF9A1E',o.op('MULTIPLY',o.rampa(o.op('ADD',sz.outputs[2],o.op('MULTIPLY',w,14)),66,86),.5)),altura=o.op('MULTIPLY',con,.35))
    k=Mat('Ambar'); t=k.attr('largo'); ve=k.ruido(6,4,.6); amb=k.cierra(k.mezcla('#6E3204','#FFC04A',k.rampa(k.op('ADD',t,k.op('MULTIPLY',ve,.5)),.3,1.3)),.12,luz=k.mezcla('#1A0800','#FF9A18',k.op('MULTIPLY',k.rampa(k.op('ADD',t,k.op('MULTIPLY',ve,.5)),.4,1.4),.75)))
    b=Mat('Barrena'); t=b.attr('largo'); bar=b.cierra(b.mezcla(b.mezcla('#2A2130','#A98F6A',b.rampa(t,.1,.8)),'#E9D3A0',b.rampa(t,.75,1.)),.3,.25,altura=b.op('MULTIPLY',b.ruido(1.6,4,.6),.3))
    d=Mat('Diente'); t=d.attr('largo'); dien=d.cierra(d.mezcla('#3B2B26','#D8C7A6',d.rampa(t,.1,.7)),.35)
    j=Mat('Ojo'); ojo=j.cierra('#FFD56A',.1,luz='#FFB020')
    return dict(piel=piel,obs=obs,ambar=amb,bar=bar,diente=dien,ojo=ojo)
def piezas(m):
    p=Piezas(); z=np.random.default_rng(8); HO=('HojaD','HojaI')
    # Guadañas de obsidiana, con filo y lomo dentado.
    p.cuerno([(60,-34,75),(61,-54,58),(59,-68,34),(55,-66,12),(53,-56,1)],[10,14.5,12.5,7.5,0],m['obs'],HO,10,6,.24,(0,-1,.35),True)
    p.cuerno([(60,-38,66),(57,-46,44),(54,-42,28)],[6.5,6.5,0],m['obs'],HO,8,4,.3,(0,-1,.3),True)
    for i,(y,h,L) in enumerate(((-56,62,15),(-68,50,13),(-74,37,10))): p.cuerno([(60.5,y+4,h-2),(61,y-L*.5,h+L*.3),(61,y-L*.9,h+L*.95)],[4.4,3.2,0],m['obs'],HO,6,3,.35,(0,-1,.35),True)
    # Barrena frontal con hélice.
    eje=curva([(0,-72,139),(0,-88,143),(0,-104,151),(0,-116,162)],10); R=np.linspace(6.6,.4,len(eje)); p.cuerno(eje[::3],list(R[::3][:-1])+[0],m['bar'],'Testa',10,3)
    for f in (0,math.pi):
        H=[]
        for i in range(0,len(eje)-2): d=eje[i+1]-eje[i]; d/=np.linalg.norm(d); a=np.array([1.,0,0]); b=np.cross(d,a); w=f+i*.62; H.append(eje[i]+(a*math.cos(w)+b*math.sin(w))*R[i]*.98)
        p.cuerno(H,[1.9,1.7,1.4,1.,0],m['bar'],'Testa',5,1)
    # Mandíbulas y dientes.
    p.cuerno([(9,-68,118),(10,-80,114),(4,-90,112)],[3.2,2.5,0],m['diente'],'Mandibula',7,4,espejo=True)
    for i,(x,y,h) in enumerate(((11.4,-58,127),(9.6,-65,122.5),(6,-71,121))): p.cuerno([(x,y,h-2),(x,y-1,h+2.4),(x*.95,y,h+6)],[1.8,1.4,0],m['diente'],'Mandibula',6,2,espejo=True)
    for i,(x,y,h) in enumerate(((10.8,-62,133),(8.6,-69,130),(4.4,-76,128))): p.cuerno([(x,y,h+1.5),(x,y-1,h-3),(x*.95,y,h-7)],[1.9,1.5,0],m['diente'],'Testa',6,2,espejo=True)
    p.ojo((10.4,-62.9,136.6),2.5,m['ojo'],'Testa',(1.25,1.4,.62)); p.ojo((12.6,-54.2,139.3),1.7,m['ojo'],'Testa',(1.2,1.5,.6))
    # Corona de ámbar en la joroba: triángulo claro a contraluz.
    for i,(b,d,L,r) in enumerate((((0,10,166),(0,.42,1),52,8.4),((8,4,168),(.32,.2,1),41,6.8),((-9,8,166),(-.36,.36,1),37,6.4),((15,14,160),(.62,.5,.9),31,5.6),((-16,12,161),(-.7,.45,.9),34,5.8),((5,22,156),(.16,.95,.75),35,6.2),((-6,24,154),(-.24,1,.6),27,5.2),((2,-6,172),(.05,-.12,1),25,5),((-3,33,143),(0,1,.35),20,4.4))): p.cristal(b,d,L,r,m['ambar'],'Pecho',6,.36,i)
    for i,(b,d,L,r) in enumerate((((55,-10,166),(.45,.2,1),27,5.2),((63,-4,161),(.85,.3,.75),21,4.3),((50,0,166),(.2,.7,.9),18,3.9))): p.cristal(b,d,L,r,m['ambar'],('BrazoD','BrazoI'),6,.36,i+20,True)
    for i in range(7): a=i*.9; p.cristal((5.5*math.cos(a),-31,136+8.5*math.sin(a)),(.25*math.cos(a),-1,.25*math.sin(a)),11+z.uniform(-3,3),2.7,m['ambar'],'Pecho',6,.4,i+40)
    for a,b in ((-9,1),(0,-4),(9,1)): p.cuerno([(29+a,9+b,6),(29+a*1.05,1+b,7),(29+a*1.1,-8+b,.6)],[4,3.2,0],m['obs'],('PieD','PieI'),7,4,espejo=True)
    return p
VISTAS=((35,6),(90,4),(150,14),(24,0,.4,(0,-50,140)))
