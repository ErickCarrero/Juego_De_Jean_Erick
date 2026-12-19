"""Loft del carguero. Origen en la panza, proa en X positivo."""
import bisect
def signo(t,p):return (1 if t>0 else -1)*pow(abs(t),p)
# Secciones del fuselaje en cm. La popa reserva un plano para la puerta.
secciones=[(-923,420,31,458,.59),(-906,453,20,477,.63),(-855,477,10,492,.63),
 (-568,483,4,498,.64),(-67,484,0,508,.65),(367,483,1,502,.66),
 (710,469,3,493,.68),(844,451,8,474,.69),(922,420,12,440,.72),
 (1035,361,19,373,.75),(1110,316,34,320,.77),(1161,247,64,276,.76),
 (1183,191,96,234,.76),(1190,96,133,215,.87)]
def capa(x,a,d=0):
 k=max(0,min(bisect.bisect_left([q[0] for q in secciones],x)-1,len(secciones)-2))
 lo=V(secciones[k][1:]);hi=V(secciones[k+1][1:])
 w,b,t,q=lo.lerp(hi,(x-secciones[k][0])/(secciones[k+1][0]-secciones[k][0]))
 ang=radians(a)
 return V((x,(w+d)*signo(cos(ang),q),(b+t)*.5+((t-b)*.5+d)*signo(sin(ang),q)))
def chapa(lo,hi,a,b,d,col,n=18,m=9):
 # Curvar el recorte frontal y plegar los cuatro labios del panel.
 def curva(x,t):return x(t) if callable(x) else x
 rows=[]
 for u in [0,.007]+[i/m for i in range(1,m)]+[.993,1]:
  row=[]
  for f in [0,.018]+[j/n for j in range(1,n)]+[.982,1]:
   s=curva(lo,f);e=curva(hi,f)
   h=d-4*(f in [0,1] or u in [0,1])
   row.append(capa(s+(e-s)*u,a+(b-a)*f,h))
  rows.append(row)
 surf(rows,col,False,True)
grupo='Fuselaje'
filas=[[capa(x,360*i/48) for i in range(48)] for x,*_ in secciones]
surf(filas,AZ,True)
for j in [0,-1]:
 ring=filas[j][::1 if j==0 else -1]
 cara(ring,[(.5+p.y/1010,(AZ+.5+.4*(p.z-250)/250)/8) for p in ring],grupo)
# Barriga protegida y sujeciones del chasis.
bloque((-24,0,22),(1782,518,55),GO,93,2,4,True)
for x in [-883,-603,-197,217,576,836]:
 bloque((x,0,4),(38,582,36),TI,10)
 for s in [-1,1]:
  pasador((x,s*207,-15),(0,0,-1),11,CO)
# Anillos estructurales con juntas empotradas.
for x,w,c in [(-897,37,TI),(-198,78,OC),(-96,19,CO),(326,39,TI),(541,22,AZ)]:
 surf([[capa(f,i*360/40,r) for i in range(40)] for f,r in [(x-w/2,0),(x-w*.43,15),(x+w*.43,15),(x+w/2,0)]],c)
# Aplacado de cerámica, perfil dorsal y paneles laterales de carga.
for x,y,c in [(-875,-623,BL),(-611,-254,BL),(-145,-117,OC),(-78,302,BL),(353,523,BL)]:
 chapa(x,y,15,165,11,c,24,4)
for x,y in [(-878,-626),(-610,-258),(-76,298),(359,699),(711,890)]:
 chapa(x,y,203,337,7,TI,18,4)
for s in [-1,1]:
 for x,y in [(-884,-658),(-645,-247),(-77,295),(347,533)]:
  a,b=((-17,13) if s==1 else (167,197))
  chapa(x,y,a,b,13,AZ,9,3)
  chapa(x,y,a+3,a+5,19,CO,4,3)
 for x,z,lon in [(121,235,306),(433,228,144)]:
  bloque((x,s*486,z),(lon,54,132),AZ,29,1,3,True)
  bloque((x,s*510,z),(lon-18,23,114),TI,26,1,2,True)
  iw=lon-38
  bloque((x,s*521,z),(iw,13,93),GO,24,1,2,True)
  for j in range(3 if x==121 else 1):
   u=x+(j-1)*85 if x==121 else x
   bloque((u,s*530,z+12),(66,7,48),LU,14,1)
   bloque((u,s*536,z+23),(48,5,9),BL,4,1)
   bloque((u,s*532,z-24),(46,9,9),CO,3,1)
  for j in [-1,1]:pasador((x+j*(lon*.5-21),s*523,z+33),(0,s,0),6,OC)
 codo([(-166,s*484,188),(-122,s*529,139),(398,s*519,141),(560,s*461,170)],11,TI)
 for x in [37,272,453]:
  bloque((x,496*s,340),(16,49,80),TI,6)
  bloque((x,503*s,364),(24,30,31),OC,6)
  pasador((x,519*s,365),(0,s,0),8,GO)
  codo([(x,374*s,445),(x,479*s,426),(x,508*s,337)],8,TI)
# Cubierta superior con quilla de navegación y baliza asimétrica.
grupo='Radar'
bloque((-361,0,518),(961,211,74),AZ,71,2,6,True)
bloque((-420,0,557),(682,153,42),TI,54,2,5,True)
def aleta(s):
 with local((-426,s*51,543)):
  filas=[]
  for z,cx,rx,w in [(0,0,309,26),(32,-48,260,27),(93,-133,175,20),(132,-211,92,16),(140,-212,84,11)]:
   filas.append([V((cx+rx*signo(cos(i*tau/18),.79),w*signo(sin(i*tau/18),.66),z)) for i in range(18)])
  surf([[matriz@p for p in row] for row in filas],BL,True)
  with local((-168,19*s,88),pitch=-19):bloque((0,0,0),(236,14,34),OC,13,1)
  bloque((-204,0,138),(177,30,14),AZ,6)
  bloque((-225,0,146),(118,20,9),LU,4)
for s in [-1,1]:
 aleta(s)
 for j in range(6):
  with local((-330+j*68,s*209,494),roll=-s*11):
   bloque((0,0,0),(56,131,27),GO,9)
   bloque((-7,0,13),(29,120,21),TI,7)
for z,r,h,c in [(533,79,65,AZ),(565,66,27,CO),(585,50,14,BL),(601,35,29,GO),(619,30,16,AM)]:
 tapa((12,0,z),Z,r,h,c,20)
linea((92,-22,549),(128,-22,685),6,TI)
tapa((128,-22,686),Z,11,9,LU,10)
grupo='Puente'
# Parabrisas ahumado continuo, con nervios de presión y reflejo del horizonte.
def inicio(f):return 563+81*sin(f*pi)
def fin(f):return 976+134*sin(f*pi)
chapa(547,1113,-12,192,11,TI,36,12)
grupo='Visor'
chapa(inicio,fin,-7,187,19,None,48,18)
grupo='Puente'
for f in [0,.225,.5,.775,1]:
 ang=-7+194*f
 tubo([capa(inicio(f)+(fin(f)-inicio(f))*u/16,ang,24) for u in range(17)],9,AZ,8)
for c,d,e in [(inicio,24,CO),(fin,23,TI)]:
 tubo([capa(c(f/48),-7+194*f/48,d) for f in range(49)],11,e,10)
for j in [1,2]:
 chapa(lambda f:inicio(f)+27*j,lambda f:inicio(f)+27*j+10,-6,186,22,TI,34,3)
for s in [-1,1]:
 a,b=((-9,28) if s>0 else (152,189))
 chapa(624,827,a,b,23,AZ,9,5)
 chapa(632,804,a+8,a+11,29,LU,4,3)
 chapa(844,884,a,b,27,OC,6,4)
 chapa(891,903,a,b,26,CO,6,3)
 codo([(519,s*473,187),(704,s*482,164),(990,s*413,145),(1155,s*333,184)],18,BL)
 with local((1080,s*303,190),yaw=27*s):
  bloque((0,0,0),(233,91,130),BL,34,1,4,True)
  bloque((73,0,0),(94,108,109),OC,28,0,4,True)
  tapa((120,0,1),X,49,20,AZ,16)
  aro((128,0,1),X,42,14,TI,18)
  tapa((135,0,1),X,32,9,LU,18)
  for a in [-1,1]:pasador((129,39*a,39),X,6,GO)
bloque((1156,0,153),(103,422,170),AZ,62,0,7,True)
bloque((1193,0,177),(47,369,81),GO,31,0,4,True)
for s in [-1,1]:
 bloque((1220,s*102,175),(18,133,38),LU,18,0,3,True)
 bloque((1228,s*100,185),(9,106,11),BL,4,0)
bloque((1170,0,85),(101,420,41),CO,20,0)
tapa((1221,0,176),X,32,21,TI)
tapa((1232,0,176),X,23,11,AM)
# Emblema de navegación embutido en el dorso e intercambiadores en la cubierta.
with local((309,0,522)):
 tapa((0,0,0),Z,122,33,AZ,32)
 aro((0,0,19),Z,110,13,CO,32)
 tapa((0,0,23),Z,89,13,GO,28)
 for j in range(4):
  with local(yaw=90*j):
   bloque((69,0,31),(46 if j%2 else 72,16,8),OC,7)
   bloque((69,0,37),(29,7,5),LU,3)
 with local(yaw=45):bloque((0,0,35),(44,44,17),CO,7)
for s in [-1,1]:
 with local((-528,s*277,478),roll=-s*17):
  bloque((0,0,-15),(248,85,49),AZ,22,2)
  for i in range(7):
   with local(((i-3)*31,0,12),pitch=15):
    bloque((0,0,0),(24,69,16),TI,4)
