"""Vagoneta del jugador. La caja, los ejes y el asiento respetan los pivotes de CarretillaJE."""
for s in (-1,1):
 grupo='RuedaI' if s<0 else 'RuedaD'
 rueda(21,s,True)
grupo='Carro'
# El borde del manillar permanece a 91 cm del pivote de la caja.
bloque((0,0,36),(150,99,15),AC,13,2,1.8,True)
bloque((0,0,43),(139,95,10),GO,11)
chapa([(63,43,33,10),(68,47,40,11),(77,57,78,13),(77,57,80,13),
 (72,52,80,11),(72,52,77,11),(63,43,44,9)],AZ,5)
chapa([(73.7,53.45,64,12),(76.1,55.8,72,13)],OC,5)
chapa([(75.1,55.4,74,13),(78,58,76,14),(79,59,81,14),(77.8,57.9,83,14),
 (71,51,83,9),(70,50,81,9),(70,50,78,9),(72,52,77,11)],TI,5)
# Alfombrilla en seis secciones. Espacio de embalaje sin separadores altos.
for x in (-46,0,46):
 for y in (-21.5,21.5):
  bloque((x,y,48.3),(41,40,2),AC,6,2,.52)
  bloque((x,y,49.4),(32,31,.8),GO,5,2,.22)
  bloque((x,y,49.92),(15,2,.6),OC,.6,2,.21)
for s in (-1,1):
 disco((50*s,0,21),Y,5.6,138,TI)
 for t in (-1,1):
  bloque((s*50,t*47,25),(24,11,23),AC,3,1)
  disco((s*50,t*51,21),Y,9,10,CO)
 with local((0,0,0),yaw=0 if s==1 else 180):
  ballesta(1,0,24,51)
  # Nervios inclinados, cartela blanca y cierres laterales.
  with local((0,52.4,59),roll=-14.3):
   for x in (-55,55):
    bloque((x,0,1),(13,7,44),AC,2,1)
    bloque((x,3.5,2),(8,2.3,34),BL,1.5,1,.5)
    for z in (-11,14):pasador((x,5,z),Y,2.5,CO)
   for x in (-36,36):
    bloque((x,1,-4),(16,3,17),TI,3,1)
    bloque((x,3,-3),(9,3,7),AC,2,1)
   placa((0,2,1),39,25,VU)
  # Marcador de posición a la altura de la caja.
  bloque((0,53.2,39),(44,6,8),GO,3,1)
  bloque((0,56.6,39),(32,2,3.4),LU,1.35,1,.45)
 # Manguitos de protección de los dos testeros.
 with local(yaw=90 if s<0 else -90):
  with local((0,73,59),roll=-13):
   bloque((0,1,0),(66,5,30),AC,7,1,1,True)
   bloque((0,4,1),(50,4,22),OC,5,1,1,True)
   bloque((0,6,1),(44,3,16),GO,4,1,.8,True)
   for j in [-1,1]:
    disco((j*12,7,1),Y,7.4,4,CO,12)
    disco((j*12,9,1),Y,5.4,2,AM if s<0 else LU,12)
   for j in [-1,1]:
    pasador((j*28,4,-7),Y,2,TI)
  for j in (-1,1):
   bloque((j*39,73,33),(17,13,15),GO,3,1)
   bloque((j*39,79,33),(12,4,10),FR,2,1)
# Tapizado del borde frontal sobre el que se sienta el pasajero.
bloque((67,0,81.2),(21,58,7),GO,6,2,1.2,True)
bloque((67,0,85),(23,59,5.5),CU,7,2,1.6,True)
for s in (-1,1):
 bloque((67,21*s,85.2),(23.5,4,6),OX,1)
 codo([(-63,43*s,54),(-78,43*s,75),(-91,43*s,93),(-91,33*s,93)],3.1,TI)
 with local((-72.5,s*43,68),pitch=-53):
  disco((0,0,0),X,5.7,12,AC)
  disco((0,0,0),X,6,6,OC)
disco((-91,0,93),Y,3.2,82,TI)
for s in (-1,1):
 disco((-91,24*s,93),Y,4.2,29,GO)
 for y in (10,38):disco((-91,s*y,93),Y,4.65,2.3,CO)
# La bocina H es una trompeta de pera, montada en la esquina y no en la zona de agarre.
with local((-73,-48,94),yaw=-17,pitch=13):
 disco((0,0,-8),Z,2.65,14,TI)
 torno((0,0,0),X,[(-13,.3),(-12,3),(-8,4),(-5,3.4),(-4,2)],GO,12)
 torno((0,0,0),X,[(-5,2),(-3,2.5),(3,1.55),(7,2.4),(12,6),(13,6.6),(14,6.6),(14,5.2),(9,2),(6,.4)],CO,16)
 disco((9.6,0,0),X,2.2,.55,GO,12)
