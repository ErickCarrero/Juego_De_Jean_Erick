"""Escotilla de servicio. La bisagra pertenece a ANaveExterior."""
grupo='Esclusa'
# Plano local +Y mirando hacia la colonia, +X a babor.
with local((-923,0,0),yaw=90):
 bloque((0,-10,235),(836,57,445),AZ,129,1,5,True)
 bloque((0,-20,263),(542,64,469),TI,71,1,5,True)
 bloque((0,-6,262),(486,51,461),BL,63,1,4,True)
 # Hoja hundida detrás del borde de la rampa. Abierta, deja ver el sello circular.
 bloque((0,20,225),(388,18,434),GO,45,1,2,True)
 for s in [-1,1]:
  bloque((s*90,33,224),(173,21,383),AZ,33,1,2,True)
  for h in [88,365]:
   bloque((s*85,46,h),(138,16,64),TI,16,1)
   for i in range(3):bloque((s*85,55,h+(i-1)*14),(106,7,7),GO,3,1)
  bloque((s*217,44,229),(58,44,378),OC,20,1,4,True)
  bloque((s*217,65,229),(38,17,323),AZ,13,1)
  bloque((s*217,77,229),(12,9,253),LU,5,1)
  for h in (65,397):
   bloque((s*223,50,h),(79,57,79),TI,18,1)
   tapa((s*223,81,h),Y,28,13,GO,12)
   tapa((s*223,90,h),Y,17,11,CO,8)
  for h in (113,338):
   bloque((s*340,9,h),(127,49,43),TI,16,1)
   bloque((s*340,38,h),(95,11,15),AM,6,1)
  bloque((s*338,16,224),(134,39,148),GO,39,1,3,True)
  for i in range(5):
   with local((s*338,38,224+(i-2)*23),roll=23):
    bloque((0,0,0),(98,20,13),TI,6,1)
  codo([(s*297,-114,445),(s*297,52,407),(s*291,52,347),(s*291,52,89),(s*253,20,65)],10,CO)
  cable((s*377,10,282),(s*397,2,145),39,6,GO)
 bloque((0,31,459),(365,52,90),AZ,32,1,4,True)
 bloque((0,62,471),(280,14,24),LU,10,1)
 for i in range(7):bloque((0+(i-3)*33,62,443),(25,12,9),CO,3,1)
 for rad,dis,m in [(121,43,GO),(111,51,TI),(99,56,CO),(88,63,GO),(80,67,AZ),(68,71,TI),(53,74,LU),(46,78,GO)]:
  tapa((0,dis,229),Y,rad,10,m,36)
 for i in range(12):
  with local((0,0,229),pitch=i*30):
   pasador((101,64,0),Y,7,TI)
   if i%3==0:bloque((71,81,0),(52,10,14),CO,5,1)
   elif i%2:bloque((68,80,0),(17,7,6),LU,2,1)
 with local((0,86,229),pitch=45):bloque((0,0,0),(37,11,37),AM,4,1)
# Umbral hasta la bisagra y montantes que alojan el portalón plegado.
bloque((-987,0,-11),(121,513,20),TI,9,2)
for s in (-1,1):
 bloque((-986,258*s,211),(136,66,427),AZ,29,1,4,True)
 bloque((-1040,256*s,218),(40,55,292),TI,24,0)
 bloque((-1060,256*s,217),(12,24,213),LU,9,0)
 for z in [42,406]:
  tapa((-1043,260*s,z),X,36,48,GO,14)
  tapa((-1070,260*s,z),X,23,15,CO,12)
  pasador((-1079,260*s,z),(-1,0,0),10,TI)
 for z in (139,311):
  linea((-1002,284*s,z),(-955,380*s,z),11,CO)
# La geometría de acceso ocupa x [-500,0] y gira con la colisión existente.
grupo='Portalon'
bloque((-250,0,-10),(500,378,20),AZ,21,2,2)
bloque((-248,0,-18),(471,331,17),TI,22,2)
for s in [-1,1]:
 bloque((-250,s*178,0),(492,23,34),TI,8,1)
 bloque((-250,s*178,18),(432,10,6),LU,3,2)
 for x in (-72,-288,-430):
  bloque((x,s*179,3),(62,27,41),OC,9,1)
  pasador((x,s*194,4),(0,s,0),7,GO)
 for x in (-87,-247,-407):
  bloque((x,s*77,-26),(146,137,10),AZ,13,2)
  bloque((x,s*77,-31),(117,113,7),TI,11,2)
  for i in [-1,1]:bloque((x+i*41,s*77,-37),(9,91,6),OC,4)
 bloque((-245,s*143,1),(461,33,4),GO,7,2)
 for i in range(8):
  with local((-41-57*i,s*144,3),yaw=32*s):
   bloque((0,0,0),(21,33,2),OC if i%2 else BL,4)
for i in range(7):
 x=-37-70*i
 bloque((x,0,-1),(63,242,5),TI,11,2)
 for q in [-1,1]:
  bloque((x+q*15,0,1.7),(9,213,2),GO,4,2)
  with local((x-9,62*q,3),yaw=-13*q):
   bloque((0,0,0),(9,81,1.9),AM if i%2==0 else BL,4)
bloque((-448,0,-34),(31,313,11),GO,6)
bloque((-448,0,-41),(12,269,8),LU,4)
