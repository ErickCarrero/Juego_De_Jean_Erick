"""Cubierta de cerámica, proyector, rampa, bahía de mejoras y puesto del piloto."""
grupo='Plancha'
def cubierta(x0,x1,y0,y1,z0,z1):
 # El material se repite a la misma escala en el piso y en la rampa.
 cara([(x0,y1,z0),(x1,y1,z1),(x1,y0,z1),(x0,y0,z0)],
      [(x/344,y/344) for x,y in [(x0,y1),(x1,y1),(x1,y0),(x0,y0)]],grupo)
cubierta(-900,340,-391,391,1.08,1.08)
cubierta(140,340,-159,159,1.14,81.14)
cubierta(340,880,-437,437,80.39,80.39)
grupo='Cubierta'
for s in [-1,1]:
 for i in range(9):
  x=-786+i*127
  bloque((x,221*s,1.15),(124,21,.95),AZ,5,2,.3)
  bloque((x,221*s,1.72),(67,5,.8),LU if i%3 else AM,1.9,2,.24)
  bloque((x,208*s,1.31),(121,4,.86),CO,1.5,2,.2)
 with local((240,157*s,41),pitch=21.8014):
  bloque((0,0,0),(213,13,4),TI,4)
  bloque((0,0,2),(178,4,2),LU,1)
 for j in range(2):
  y=s*(178+j*185)
  bloque((348,y,130),(13,13,102),AZ,5)
  bloque((348,y,160),(16,16,27),CO,5)
  bloque((340,y,156),(7,8,12),AM,3)
 bloque((348,270*s,178),(15,198,12),TI,5)
 bloque((341,270*s,178),(7,157,5),LU,2)
# Círculo de proyección, sin varilla en el volumen del planeta.
grupo='Compas'
with local((-150,0,0)):
 for r,h,b in [(106,1.5,AZ),(145,1,CO),(148,1,TI),(164,1,LU),(176,.8,CO)]:
  tramo((0,0,1.6),Z,r,0,360,h,b,88)
 for j in range(36):
  with local(yaw=10*j):
   bloque((159,0,1.9),(21 if j%3==0 else 9,3,1.25),AZ,1,2,.28)
   if j%3==0:
    bloque((185,0,2),(14,7,1.8),CO,2)
    bloque((177,0,2),(5,5,1.9),AM,1.5)
 for h,r,t,b in [(11,104,14,TI),(17,106,5,CO),(27,80,14,AZ),(60,62,11,CO),(79,71,12,TI),(88,80,8,GO),(97,77,9,CO),(101,71,5,LU)]:
  aro((0,0,h),Z,r,t,b,32)
 for j in range(8):
  with local(yaw=45*j):
   bloque((84,0,34),(37,44,31),AZ,6,0)
   bloque((103,0,35),(8,34,24),BL,5,0)
   bloque((107,0,35),(6,19,7),TI,2)
   bloque((111,0,35),(4,12,4),LU,1)
   with local((63,0,64),pitch=-18):
    bloque((0,0,0),(13,13,34),TI,3)
    bloque((7,0,1),(6,6,21),AM,2,0)
   pasador((77,0,88),Z,3,BL)

grupo='Mando'
# Armadura alrededor de la pantalla viva. No tapar el texto en X = 657.
with local((640,0,80),90):
 bloque((0,-50,157),(291,34,142),AZ,16,1)
 bloque((0,-31,157),(289,25,136),TI,14,1)
 bloque((0,-41,250),(318,14,43),AZ,10,1)
 for s in (-1,1):
  bloque((143*s,-37,250),(7,11,22),LU,3,1)
  bloque((s*144,-11,153),(26,54,159),BL,10,1)
  bloque((s*144,18,160),(19,11,97),GO,5,1)
  bloque((s*144,25,160),(7,8,74),LU,2,1)
  for z in [111,216]:pasador((s*144,18,z),Y,6,CO)
  bloque((s*74,55,49),(126,16,75),AZ,14,1)
  with local((s*74,65,49),180):
   display((0,0,0),93,42,12)
  bloque((s*59,64,86),(106,15,9),CO,3)
  bloque((s*59,72,86),(91,6,4),LU,1)
  codo([(s*128,-9,200),(s*161,11,159),(s*161,48,111),(s*132,49,97)],6,TI)
  bloque((s*155,5,90),(15,89,24),OC,6,0)
 bloque((0,-15,215),(241,17,16),AZ,5,1)
 bloque((0,-6,215),(117,6,6),LU,2,1)
 # Carcasa y asiento sobre el equipo Timón.
 tapa((0,130,6),Z,46,10,TI,24)
 aro((0,130,10),Z,44,5,CO,24)
 for z in [18,26,34,42]:aro((0,130,z),Z,17,7,GO,16)
 bloque((0,130,57),(77,83,18),AZ,9,2,1.5,True)
 bloque((0,130,66),(61,62,13),GO,6,2,1.5,True)
 bloque((0,163,100),(77,25,92),TI,11,1,2,True)
 bloque((0,178,102),(66,17,85),BL,11,1,2,True)
 bloque((0,151,100),(66,22,67),GO,11,1,2,True)
 bloque((0,161,148),(56,29,26),AZ,11,1,1,True)
 bloque((0,146,149),(46,17,23),OC,9,1,1,True)
 codo([(-28,178,131),(-28,202,148),(28,202,148),(28,178,131)],3,CO)
 tapa((0,190,100),Y,27,16,AZ,24)
 aro((0,199,100),Y,26,7,CO,24)
 with local((0,203,100),180):display((0,-1,0),36,36,4)
 for s in [-1,1]:
  bloque((s*34,133,74),(13,69,19),TI,5,0)
  bloque((s*34,131,84),(15,58,9),BL,4,0)
  tapa((s*38,161,74),X,12,14,CO)
  tapa((s*44,161,74),X,7,8,AZ)
  bloque((s*31,185,113),(7,8,30),LU,2)
grupo='Proa'
# Puestos auxiliares bajo el umbral del ventanal. Límites de cubierta en Z=80 y cristal en Z=200.
for s in [-1,1]:
 with local((856,s*222,0),-90):
  bloque((0,12,138),(249,45,116),AZ,16,1)
  bloque((0,-11,144),(226,24,86),TI,13,1)
  bloque((0,-28,151),(183,14,78),GO,10,1)
  for j in [-1,1]:
   display((46*j,-37,151),81,66,int((1+s)+(.5*j+.5)))
   bloque((99*j,-25,151),(7,9,52),LU,3,1)
  bloque((0,-20,197),(237,52,11),CO,4)
  bloque((0,-48,197),(171,8,7),LU,2)
 # Seguir la inclinación existente del cristal. Interrupciones separadas del área útil.
 for t in (.13,.83):
  z=200+220*t
  with local((873-180*t,170*s,z),pitch=39.289):
   bloque((0,0,0),(24,25,53),TI,7)
   bloque((-13,0,0),(9,20,22),CO,3,0)
   bloque((-17,0,0),(5,9,12),LU,2,0)
 for j in range(2 if s>0 else 0):
  x=737+111*j
  bloque((x,421*s,177),(99,43,159),TI,13,1)
  bloque((x,392*s,183),(82,19,133),AZ,13,1)
  for i in range(6):bloque((x,377*s,138+14*i),(61,11,6),CO if i==4 else TI,2,1)
 # Respaldo de la cabecera de los módulos.
 bloque((593+163*s,-370,284),(13,36,44),TI,5)
for i in range(6):
 x=388+82*i
 bloque((x,-378,98),(77,51,28),AZ,7,1)
 bloque((x,-351,102),(45,8,9),CO,3)
 bloque((x,-347,102),(31,5,4),LU,1.5)
