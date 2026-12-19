"""Traje de exposición: no arma ni personaje jugable. Cotas desde el disco de la vitrina."""
def traje(perfil,b,n=20,expo=.77):
 # Secciones elípticas con centro independiente, no esferoides a escala.
 def onda(x):return abs(x)**expo if x>0 else -abs(x)**expo
 rows=[]
 for z,x,y,w,h in perfil:
  rows.append([matriz@V((x+w*onda(cos(j*tau/n)),y+h*onda(sin(j*tau/n)),z)) for j in range(n)])
 surf(rows,b)
def escama(p,w,h,z,r,b):
 # Pectoral cóncavo con punta central.
 filas=[]
 for despl,alt in [(1,.16),(0,.22),(-r,.38),(-r-1,.89),(-r+.2,1.)]:
  fila=[]
  for j in range(15):
   t=2*j/14-1
   fila.append(matriz@(V(p)+V((t*w,despl+h*t*t,z*alt+abs(t)*z*.46))))
  filas.append(fila)
 surf(filas,b,False)
def traje_vacio():
 # Botas con talón marcado, sobrepantalón recogido en la rodilla y juntas textiles.
 for s in [-1,1]:
  with local((s*17,0,0),s*9):
   bloque((0,-4,2.5),(22,36,5),GO,7,2,1,True)
   traje([(4,0,-4,10.6,17),(7,0,-4,10.5,17),(10,0,-4,10,16),(12,0,-1,9,12),(20,0,0,8,10)],AZ,16)
   bloque((0,-13,9),(21,19,8),TI,5,2,1,True)
   bloque((0,-22,8),(12,2,2),CO,.7,1)
   for h in [15,19]:
    aro((0,0,h),Z,11,3.6,GO,12)
    bloque((0,-10,h),(13,3,3),CO,1,1)
   traje([(18,0,0,8,8),(22,0,0,9,10),(36,0,2,11,12),(44,0,1,12,12),(52,0,-1,10,11),(56,0,-1,9,10)],AZ,16)
   traje([(19,0,-6,6,6),(22,0,-7,8,6),(41,0,-7,11,7),(45,0,-7,10,7),(47,0,-7,8,5)],BL,16)
   bloque((s*6,-13,34),(2.5,2,16),CO,.6,1)
   bloque((s*6,-14,37),(1.6,1.8,7),LU,.6,1)
   for z in [49,53,57]:aro((0,-1,z),Z,12,3,GO,12)
   bloque((0,-12,54),(19,10,17),OC,6,1,1.6,True)
   bloque((0,-17,55),(14,3,10),CO,3,1)
   tapa((s*11,0,54),X,6,6,TI,12)
   tapa((s*14,0,54),X,3,4,GO,10)
   traje([(54,0,-1,9,10),(60,0,0,10,12),(65,-s,0,11,13),(80,-3*s,0,14,15),(94,-4*s,1,14,15),(100,-5*s,0,10,10)],GO,16)
   traje([(62,1*s,-5,8,7),(66,s,-6,11,8),(79,0,-7,12,9),(88,-s,-6,11,10),(91,-2*s,-5,9,9)],BL,16)
   with local((4*s,0,77),pitch=s*8):
    bloque((7*s,1,0),(6,24,26),TI,7,0)
    bloque((7*s,-12,1),(7,4,14),AZ,2,1)
   bloque((0,-14,68),(15,4,4),OC,1.2,1)
   for i in [-1,1]:pasador((i*4,-18,55),(0,-1,0),1.46,GO)
   bloque((s*4,-16,82),(6,3,10),AZ,1.4,1)
   bloque((s*4,-18,84),(4,1.4,2),AM,.5,1)
 # Cartuchera y cierres.
 traje([(86,0,0,12,9),(94,0,0,23,13),(100,0,2,25,16),(111,0,2,22,16),(130,0,2,25,17),(148,0,3,30,19),(157,0,4,30,17),(165,0,4,19,13)],GO)
 traje([(96,0,0,25,16),(98,0,0,28,18),(106,0,0,28,18),(108,0,0,23,15)],CO)
 bloque((0,-18,102),(22,8,13),TI,4,1)
 bloque((0,-22,102),(15,3,8),AZ,2,1)
 bloque((0,-24,102),(8,2,2),LU,.6,1)
 for s in (-1,1):
  bloque((s*24,-7,101),(12,19,21),AZ,4,1)
  bloque((s*24,-17,104),(11,4,11),CO,2,1)
  pasador((s*24,-19,104),(0,-1,0),1.9,GO)
 for z in [111,118,125,132]:
  w=21+(z-110)*.18
  traje([(z-3,0,-2,w-1,14),(z,0,-2,w,16),(z+2,0,-2,w,16),(z+4,0,-2,w-1,14)],AZ,16)
  escama((0,-17,z-4),w*.72,5,7,2,TI)
 # Coraza y mochila de presión.
 bloque((0,21,142),(49,24,59),AZ,7,1,2,True)
 for s in [-1,1]:
  tapa((s*19,25,144),Z,9,55,TI)
  for z in [124,164]:aro((s*19,25,z),Z,10,6,CO,12)
  codo([(s*20,28,169),(s*20,17,177),(s*18,4,164)],2.7,GO)
 traje([(127,0,0,21,16),(131,0,0,26,18),(141,0,0,30,20),(151,0,0,32,19),(155,0,0,31,18),(161,0,0,22,15),(163,0,0,16,13)],BL,24)
 escama((0,-20,127),24,14,13,5,CO)
 escama((0,-20,133),28,11,17,6,AZ)
 escama((0,-21,140),25,10,14,6,BL)
 tapa((0,-23,143),Y,10,7,GO,20)
 aro((0,-28,143),Y,8,3,CO,20)
 tapa((0,-30,143),Y,5,3,LU,20)
 for s in [-1,1]:
  for j in range(3):
   with local((s*(14+j*3.2),-23+j,148+j*1.5),pitch=28*s):
    bloque((0,0,0),(2,3,5),OC,.7,1)
  # Hombrera flotante sobre anillo de unión flexible y puños de acople.
  with local((s*35,0,150),pitch=s*10):
   traje([(-37,1,0,8,8),(-29,0,1,9,10),(-20,0,0,10,11),(-9,0,-1,11,12),(1,0,0,10,12)],GO,16)
   traje([(-15,0,0,13,14),(-12,0,0,15,16),(-2,0,0,16,17),(6,0,0,14,16),(11,0,0,10,12),(13,0,0,6,8),(13.5,0,0,.5,.5)],BL,20)
   traje([(-14,0,0,14,15),(-12,0,0,16,17),(-8,0,0,16.5,17.5),(-7,0,0,15,16)],OC)
   tapa((0,-16,-2),Y,6,3,AZ)
   tapa((0,-18,-2),Y,3.5,2,LU)
   for h in [-20,-24,-28]:aro((0,0,h),Z,11,3,TI,12)
  with local((s*42,0,117),roll=-17,pitch=-s*4):
   tapa((0,0,0),X,10,17,GO)
   tapa((s*9,0,0),X,7,6,CO,12)
   traje([(-28,0,0,6,6),(-24,0,0,8,8),(-9,0,0,11,12),(-4,0,0,11,11),(-3,0,0,8,9)],BL,16)
   bloque((0,-10,-13),(9,4,13),AZ,3,1)
   bloque((0,-12,-11),(5,2,5),LU,2,1)
   for z,b in [(-28,TI),(-24,OC)]:aro((0,0,z),Z,9,4,b,14)
   bloque((0,-1,-35),(12,13,15),GO,5,0,1.4,True)
   bloque((s*5,-2,-35),(5,12,10),TI,2,0)
   for i in range(4):
    y=-6+i*3.25
    tubo([(s*2,y,-38),(s*2,y,-44),(s*-1,y,-47+(1 if i==3 else 0)),(-3*s,y,-46)],1.52,GO,7)
   tubo([(-4*s,-4,-31),(-7*s,-7,-36),(-7*s,-8,-41)],2.36,GO)
   tapa((-7*s,-8,-41),Z,2.24,1.5,GO,8)
 # Casco redondo de exploración. La junta y el cristal tienen perfiles distintos.
 for z,r,b in [(161,21,GO),(164,22,CO),(167,19,TI),(169,18,LU)]:tapa((0,0,z),Z,r,3,b,24)
 traje([(169,0,0,13,12),(171,0,0,17,16),(181,0,0,20,19),(189,0,0,20,19),(198,0,1,18,18),(203,0,2,14,14),(206,0,2,8,9),(207,0,2,.45,.45)],BL,28,.96)
 traje([(171,0,-7,10,9),(176,0,-7,16,14),(187,0,-7,19.4,16),(194,0,-6,18,14),(198,0,-5,14,12)],AZ,28)
 traje([(176,0,-11,11,9),(180,0,-10,16,14),(187,0,-10,17.7,15),(193,0,-10,16,13),(196,0,-10,10,10)],GO,28)
 for h,r,b in [(188,1.4,LU),(192,.7,CO)]:
  tubo([(17*sin(t),-10-15.9*(1-abs(.96*sin(t))**2.59)**.385,h-2*sin(t)**2) for t in [-1.25+j*2.5/20 for j in range(21)]],r,b,8)
 bloque((0,-20,174),(17,6,9),TI,3,1)
 for i in range(-2,3):bloque((3*i,-23,174),(1.4,2,5),GO,.5,1)
 for s in [-1,1]:
  for x,r,b in [(19,10,CO),(22,8,AZ),(24,5,TI)]:tapa((s*x,0,185),X,r,4,b,14)
  codo([(s*13,-12,173),(s*19,-18,165),(s*21,-20,151)],1.9,GO)
grupo='Traje'
with local((-430,310,27)):
 traje_vacio()
