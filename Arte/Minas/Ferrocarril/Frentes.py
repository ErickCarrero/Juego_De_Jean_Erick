"""Frentes de Veta-9. Se ejecuta en Ferrocarril.py con el atlas pintado de Minas."""
random.seed(93271)
def roca(p,r,c,aplast=1.,n=8,rings=5):
 filas=[]
 for j in range(rings+1):
  t=pi*(.09+.82*j/rings)
  ring=[]
  for i in range(n):
   a=2*pi*(i+.2*(j%2))/n
   d=r*sin(t)*random.uniform(.83,1.15)
   ring.append(V(p)+V((cos(a)*d,sin(a)*d*.91,-cos(t)*r*aplast)))
  filas.append(ring)
 face(filas[0][::-1],c);face(filas[-1],c)
 for lo,hi in zip(filas,filas[1:]):
  for j in range(n):
   face([lo[j-1],lo[j],hi[j]],c);face([lo[j-1],hi[j],hi[j-1]],c)

def cable(a,b,caida,r=3):
 a,b=V(a),V(b)
 def pt(t):return a.lerp(b,t)-V((0,0,4*t*(1-t)*caida))
 for i in range(9):rod(pt(i/9),pt((i+1)/9),r,0,6)

def veta(x,y,z,h,c):
 # Cristales con coronas quebradas y ganga oscura.
 for j in range(7):
  t=j*2.4
  alt=h*(1 if not j else random.uniform(.32,.78))
  r=alt*.135
  with con(T((x+cos(t)*j*6,y+sin(t)*j*6,z),deg(t),random.uniform(4,35))):
   lathe((0,0,0),[(r*1.3,-6),(r*1.14,alt*.31),(r,alt*.78),(r*.13,alt)],c,5,.19)
   lathe((0,0,0),[(r*1.6,-14),(r*1.4,alt*.23),(r*.98,alt*.4)],2,6,.17)
def tope():
 for y in (-70,70):
  beam((109,y,6),(36,y,81),19,20,4)
  box((37,y,46),(19,26,94),5)
  rod((8,y,73),(37,y,73),15,0)
  rod((3,y,73),(10,y,73),21,5,12)
 box((31,0,74),(16,198,28),9)
 for y in (-92,92):box((22,y,74),(4,9,18),15)
def polea(x,y,z,r):
 for off,w,d,c in [(0,32,.88,0),(-16,6,1,7),(16,6,1,7),(-21,8,.38,5),(21,8,.38,5)]:
  rod((x,y+off-w/2,z),(x,y+off+w/2,z),r*d,c,14)

def grua(s):
 # Cabrestante y cazo suspendido sobre el extremo del riel.
 with con(T((360,s*200,0),-s*90)):
  for r,z,h,c in [(100,15,30,5),(82,43,25,4),(89,60,10,9),(59,99,72,0),(72,136,14,3)]:
   disc((0,0,z),r,h,c)
  for side in (-1,1):
   beam((-65,side*35,148),(378,side*35,486),22,26,7)
   beam((-30,side*35,241),(378,side*35,510),16,18,3)
   for j in range(6):
    beam((-48+68*j,side*35,166+52*j),(32+68*j,side*35,279+45*j),10,10,4)
   rod((-68,side*57,131),(134,side*36,311),11,5)
   rod((-68,side*57,131),(30,side*47,218),18,4)
  box((-70,0,194),(142,134,106),4)
  for i in range(5):box((-144,0,160+i*16),(5,101,7),0)
  polea(6,0,265,47);polea(380,0,502,31)
  rod((4,0,311),(380,0,533),4,0)
  for y in (-14,14):rod((408,y,502),(408,y,279),4,0,6)
  polea(408,0,266,22)
  with con(T((408,0,84))):
   lathe((0,0,0),[(52,0),(67,23),(88,117),(86,136)],4,10)
   for h,r,c in [(21,70,5),(104,87,9),(132,93,5)]:disc((0,0,h),r,12,c,10)
   for j in range(6):
    a=j*pi/3
    rod((66*cos(a),66*sin(a),20),(88*cos(a),88*sin(a),130),6,5)
   for y in (-84,84):rod((0,y,126),(0,0,188),6,5)
   veta(0,0,130,76,11)
def molino():
 # Embudo de clasificación con descarga y volante oxidado.
 for x in (165,385):
  for y in (-95,95):
   box((x,y,167),(24,24,334),5)
   box((x,y,17),(46,46,34),4)
 for z,r,c in [(163,52,5),(317,155,7),(410,160,5)]:disc((275,0,z),r,18,c,8)
 lathe((275,0,0),[(51,160),(152,306),(152,412)],4,8)
 for j in range(8):
  a=j*pi/4
  rod((275+53*cos(a),53*sin(a),168),(275+154*cos(a),154*sin(a),312),7,5)
  roca((275+85*cos(a),85*sin(a),409),54,0,.76,6,3)
 veta(264,6,410,138,10)
 beam((275,0,161),(89,0,90),115,13,5)
 for y in (-56,56):beam((275,y,178),(89,y,107),8,40,7)
 polea(161,-111,220,49)
 for j in range(5):roca((109+j*27,0,111+j*10),21,1,.7,6,3)

def perforadora():
 # Trineo oruga, pistones, portabrocas y manguera destensada.
 for y in (-72,72):
  box((0,y,48),(230,40,70),0)
  for x in range(-100,101,50):
   rod((x,y-24,48),(x,y+24,48),30,5,10)
   rod((x,y-26,48),(x,y+26,48),15,4)
  for j in range(-5,6):
   for z in (9,86):box((j*22,y,z),(17,52,11),2)
 box((0,0,111),(254,153,43),7)
 box((-65,0,161),(108,138,72),4)
 for j in range(6):box((-107+j*16,0,199),(9,109,7),0)
 with con(T((8,0,163),pitch=24)):
  for y in (-56,56):
   rod((0,y,0),(245,y,0),8,5)
   rod((0,y,0),(107,y,0),15,3)
  for a,b,r,c in [(-22,92,45,8),(89,112,48,5),(112,167,31,4),(167,357,12,5),(347,399,32,0)]:
   rod((a,0,0),(b,0,0),r,c,12)
  for i in range(6):rod((175+i*27,0,0),(185+i*27,0,0),21,4,8)
  cable((-22,40,20),(138,46,20),121,6)
 for y in (-49,49):box((-122,y,168),(8,26,16),14)
def baliza(x,y,h):
 box((x,y,h*.5),(13,13,h),5)
 for z,r,c in [(h,24,4),(h+11,17,14),(h+24,21,2)]:disc((x,y,z),r,13,c,8)

def frente(k,z,tipo):
 s=1 if k==3 else -1
 with con(T(polar(k,4860,z),k*15+s*90)):
  tope()
  if k==3:
   box((99,-281,-44),(202,550,84),5)
   for y in (-223,-395):beam((52,y,-79),(52,1010,-430),31,38,4)
 with con(T(polar(k,4860,z),k*15+s*90) @ T((-157,-710,0) if k==3 else (0,0,0))):
  # Andén volado: un solo borde de apoyo, sin solapar la vía.
  box((325,s*150,-39),(650,680,78),2)
  for i in range(5):box((65+i*130,s*150,-5),(126,675,11),5)
  for x in (45,318,600):
   beam((x,-s*184,-66),(x,s*1010,-66),34,51,4)
   beam((x,-s*154,-75),(x,s*795,-609),29,32,7)
   box((x,-s*175,59),(18,17,122),4)
  for z1 in (54,109):box((324,-s*175,z1),(572,13,12),3)
  for y in (-91,140,393):
   roca((707,s*y,41),206,2,1.48,8,5)
  for j in range(12):roca((random.uniform(83,585),s*random.uniform(398,500),48),random.uniform(52,128),random.choice([0,2]),1.2,6,4)
  veta(504,s*296,55,289,11 if tipo%2 else 10)
  veta(577,-s*37,80,181,10 if tipo%2 else 11)
  for x in (76,476):
   box((x,s*360,224),(28,28,448),4)
   box((x,s*360,388),(45,45,25),7)
   baliza(x,s*360,451)
  cable((76,s*360,396),(476,s*360,396),86)
  baliza(44,-s*175,142)
  if tipo==0:grua(s)
  if tipo==1:
   with con(T((264,s*59,0),s*17)):perforadora()
  if tipo==2:molino()
  if tipo==3:
   wagon((268,0,-8),12,'mena')
   with con(T((370,s*217,24),38,0,s*25)):wagon((0,0,0),0,'vacio')
   for j in range(16):
    roca((random.uniform(125,443),s*random.uniform(-157,-96),15),random.uniform(14,34),1,.84,6,3)
  for j in range(7):
   roca((random.uniform(91,441),s*random.uniform(307,364),24),random.uniform(26,49),0,.8,6,3)
for k,z,tipo in [(3,1740,2),(19,1740,1),(3,3620,0),(19,3620,3)]:frente(k,z,tipo)

# En los vanos de salto, apartaderos laterales anclados en la pared.
for n in (0,2):
 for k in (3,5):
  z=-3980-n*1880+300*sin(k*pi/4+n)
  with con(T(polar(k,4580-110*n,z),k*15+90)):
   box((0,477,-43),(456,449,86),5)
   for x in (-196,196):
    beam((x,260,-64),(x,1720,-64),28,48,4)
    beam((x,265,-60),(x,1360,-644),33,34,7)
    baliza(x,291,139)
   for x in (-165,64,178):roca((x,828,20),205,2,1.56,7,4)
   veta(-105,655,64,217,11 if n else 10)
   if (k==3)==(n==0):wagon((0,434,-8),-9,'roca' if n else 'mena')
   else:
    with con(T((-37,445,0),36)):perforadora()
   cable((-196,291,139),(196,291,139),85,4)
save('Frentes')
