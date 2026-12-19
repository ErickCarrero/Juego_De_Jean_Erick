"""Mamparos acoplados al casco octogonal, escotilla y pasos de servicio."""
grupo='Popa'
# Base del marco en X = -881. La puerta original mantiene la colisión.
with local((-883,0,0),90):
 bloque((0,-3,162),(307,25,323),TI,42,1)
 bloque((0,-17,158),(278,20,300),AZ,36,1)
 bloque((0,-26,154),(246,15,284),GO,35,1)
 for s in [-1,1]:
  bloque((58*s,-35,151),(111,14,265),BL,22,1,2,True)
  bloque((55*s,-44,148),(92,10,223),TI,22,1)
  bloque((s*131,-33,153),(27,44,233),CO,11,1)
  bloque((s*132,-57,153),(14,14,174),AZ,6,1)
  bloque((s*132,-65,147),(7,7,106),LU,3,1)
  for h in [51,254]:
   bloque((s*129,-53,h),(42,38,41),AZ,12,1)
   pasador((s*129,-73,h),(0,-1,0),7,TI)
  bloque((s*57,-47,246),(75,11,20),AZ,5,1)
  bloque((s*57,-55,246),(46,8,7),AM,2,1)
  display((s*55,-51,64),67,24,12)
 tapa((0,-47,152),Y,77,18,GO,40)
 aro((0,-55,152),Y,78,15,TI,40)
 aro((0,-62,152),Y,68,12,CO,40)
 tapa((0,-68,152),Y,58,9,AZ,32)
 for i in range(12):
  with local((0,-72,152),pitch=30*i):
   pasador((72,7,0),(0,-1,0),3,GO)
   bloque((52,0,0),(11,6,5),LU if i%3==0 else TI,2,1)
   if i%3==0:tramo((0,3,0),Y,62,8,67,2.7,LU,12)
 aro((0,-74,152),Y,42,13,TI,28)
 display((0,-75,152),67,67,4)
 bloque((0,-54,299),(185,28,34),AZ,13,1)
 bloque((0,-70,299),(151,12,11),LU,5,1)
 # El letrero de salida original ocupa X=-876. El respaldo queda detrás.
 bloque((0,2,345),(287,10,48),AZ,14,1)
 for s in [-1,1]:
  bloque((s*133,-5,345),(9,9,29),LU,4,1)
  # Depósitos de soporte vital y colector de presión.
  with local((s*263,-15,0)):
   bloque((0,0,158),(183,34,284),AZ,25,1)
   for a in (-1,1):
    x=a*37
    torno((x,-27,0),Z,[(43,9),(49,22),(65,30),(218,30),(233,23),(241,10)],BL if a*s>0 else TI,20)
    for h in [72,188,209]:
     aro((x,-27,h),Z,32,11,OC if h==188 else GO,16)
    tapa((x,-27,247),Z,11,23,CO)
    bloque((x,-57,129),(25,10,87),AZ,9,1)
    bloque((x,-65,135),(9,5,49),LU,3,1)
    codo([(x,-28,250),(x,-25,281),(x*.52,-22,290),(0,-24,290)],5,CO)
   tapa((0,-35,273),Y,23,31,TI)
   display((0,-52,273),33,33,5)
   for h in [33,165]:
    bloque((0,-64,h),(178,25,19),AZ,7,1)
    for i in (-1,1):pasador((74*i,-78,h),(0,-1,0),5,CO)

grupo='Costado'
def puerto(x,s):
 # Módulos de servicio cerrados sobre las antiguas caras violetas.
 with local((x,s*450,180),0 if s>0 else 180):
  bloque((0,-18,0),(169,22,151),AZ,25,1)
  bloque((0,-30,0),(161,15,142),TI,21,1)
  tapa((0,-39,0),Y,65,17,AZ,32)
  aro((0,-49,0),Y,62,8,CO,32)
  tapa((0,-54,0),Y,54,11,GO,28)
  for i in range(8):
   with local(pitch=i*45):
    pasador((58,-54,0),(0,-1,0),3.7,TI)
    with local((34,-58,0),pitch=12):
     bloque((0,0,0),(36,8,20),TI,4,1)
  aro((0,-61,0),Y,28,10,BL)
  tapa((0,-63,0),Y,22,11,GO)
  tapa((0,-70,0),Y,13,7,LU)
  for a in (-1,1):
   tramo((0,-55,0),Y,56,9+a*90,89+a*90,2.3,LU)
   bloque((a*68,-46,-46),(15,17,33),OC,6,1)
   bloque((a*63,-35,57),(23,14,9),AM,3,1)
for x,s in [(-785,-1),(-785,1),(60,-1),(470,1)]:puerto(x,s)
for s in (-1,1):
 # Arcos de transición, costillas y estaciones de aire.
 for x in [-647,225]:
  with local((x,s*397,0),0 if s>0 else 180):
   bloque((0,0,66),(78,99,112),AZ,18)
   bloque((0,-48,76),(62,34,77),TI,11,1)
   bloque((0,-67,78),(46,14,49),GO,7,1)
   display((0,-76,78),39,41,12)
   for a in [-1,1]:
    bloque((a*25,-32,183),(12,13,166),CO,5,1)
    bloque((a*25,-40,203),(7,7,77),LU,3,1)
    for h in [138,267]:pasador((a*24,-43,h),(0,-1,0),5,GO)
   for z in [132,239,268]:
    aro((0,-42,z),Z,17,10,TI if z==239 else AZ,12)
   bloque((0,-10,292),(82,82,56),TI,17,1)
   bloque((0,-57,288),(49,23,37),OC,10,1)
   bloque((0,-71,287),(28,9,9),AM,3,1)
   codo([(-32,-15,235),(-35,-37,313),(-35,-128,377),(-20,-235,391)],6,TI)
 for i,(x,w) in enumerate([(-779,167),(-527,136),(-320,237),(-99,185),(96,168),(376,196),(593,218)]):
  with local((x,s*369,339),roll=45*s):
   bloque((0,0,0),(w,18,202),TI if i%3 else AZ,18,1)
   bloque((0,-s*12,0),(w-18,15,177),AZ,16,1)
   # Ningún panel baja por delante de los carteles de carga y mejoras.
   with local((0,-s*20,20),0 if s>0 else 180):
    if i in [0,3,6]:display((0,-2,0),w-41,91,12)
    else:
     bloque((0,-4,0),(w-38,9,90),BL,14,1)
     for j in [-1,1]:
      bloque((j*(w*.5-36),-10,0),(8,8,51),TI,3)
    bloque((0,-8,66),(w-43,9,9),LU if i%3 else AM,3,1)
 for x,w in [(-786,116),(50,260),(575,475)]:
  if (s==1 and x==50) or (s==-1 and x==575):continue
  z=55 if x!=575 else 112
  with local((x,425*s,z),0 if s==1 else 180):
   bloque((0,0,0),(w,41,77 if x!=575 else 46),AZ,16,1)
   bloque((0,-18,0),(w-23,23,28),TI,8,1)
   bloque((0,-32,0),(w-46,9,7),LU,2,1)
grupo='Techo'
for k,(x,w) in enumerate([(-777,151),(-441,309),(3,319),(481,365)]):
 # Refuerzo de la quilla con difusores centrales y bandejas de cableado suspendidas.
 bloque((x,0,405),(w,545,21),AZ,30)
 bloque((x,0,392),(w-13,163,16),TI,28)
 bloque((x,0,381),(w-37,112,11),GO,28)
 for s in [-1,1]:
  bloque((x,s*32,374),(w-66,27,8),BL,10)
  bloque((x,s*32,369),(w-93,12,5),LU,5)
  bloque((x,s*181,393),(w-25,141,17),TI,16)
  display((x,175*s,383),w-49,95,13,True)
  for j,b in enumerate([OC,CO,GO]):
   y=s*(237+17*j)
   linea((x-.5*w-30,y,383),(x+.5*w+36,y,383),7,b,10)
  for a in [-1,1]:
   bloque((x+a*(.5*w-24),s*256,383),(18,70,33),AZ,5)
   pasador((x+a*(.5*w-24),s*256,366),(0,0,-1),5,BL)
for i,x in enumerate([-647,-211,225]):
 bloque((x,0,392),(83,505,51),AZ,12,0)
 for s in [-1,1]:
  bloque((x,s*213,374),(103,111,42),BL,13,0)
  bloque((x,s*213,349),(78,72,13),GO,6)
  bloque((x,s*213,341),(59,34,8),LU,4)
  bloque((x,s*112,365),(61,59,14),TI,5)
  bloque((x,s*112,356),(46,43,9),CO,4)
  aro((x,s*112,349),Z,17,9,TI,14)
 bloque((x,0,361),(61,132,22),TI,8)
 display((x,0,348),48,105,12,True)
