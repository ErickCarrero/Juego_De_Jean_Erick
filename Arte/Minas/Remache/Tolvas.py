"""Bastidor normalizado. Dos tolvas de extracción y un almacén operativo."""
grupo='Tren'
bloque((0,0,65),(209,124,18),AC,12)
bloque((0,0,78),(193,125,11),OX,8)
for s in (-1,1):
 disco((s*71,0,36),Y,8,148,AC,10)
 for t in (-1,1):
  bloque((s*71,t*51,50),(38,18,34),AC,6,1)
  with local((s*71,t*70,36)):rueda(34,t)
 ballesta(s,0,47,63)
 bloque((s*114,0,64),(43,24,16),AC,4)
 disco((s*132,0,64),X,14,7,TI,10)
 disco((s*137,0,64),X,10,5,GO,10)
for grupo,b,sello in [('Deposito',AZ,LU),('Tolva',OX,FR),('Volquete',OC,FR)]:
 uso=grupo=='Deposito'
 bloque((0,0,86),(182,114,12),GO,9)
 if uso:
  for x in (-48,48):bloque((x,0,95),(87,100,8),AC,7)
  aro((0,0,99),Z,33,3,LU,20)
 chapa([(85,55,77,11),(91,59,82,11),(111,80,168,17),(111,80,173,17),(103,72,173,11),(103,72,167,11),(84,52,88,10)],b)
 chapa([(106.7,75.6,146,15),(109.4,78.6,156,16)],BL if uso else CU)
 chapa([(108,77,162,16),(115,82,166,17),(115,82,174,17),(113,81,177,17),(103,71,177,11),(101,70,173,11),(101,70,164,11)],TI if uso else AC)
 for s in (-1,1):
  with local(yaw=180 if s==-1 else 0):
   with local((0,70.7,126),roll=-13.6):
    for x in (-80,-39,39,80):
     bloque((x,.8,0),(11,8,95),AC,2,1)
     if abs(x)==80:
      bloque((x,5,1),(8,4,72),BL if uso else TI,2,1)
      for z in (-28,28):pasador((x,7,z),Y,3.25,AC)
    placa((0,2,0),54,38,VU if uso else VO)
    for x in (-60,60):
     bloque((x,1.5,-8),(25,3,12),sello,2,1)
  with local(yaw=90 if s==-1 else -90):
   with local((0,102.3,128),roll=-13.1):
    bloque((0,1.5,0),(86,7,50),AC,9,1)
    bloque((0,5,2),(72,5,35),BL if uso else TI,7,1)
    bloque((0,8,2),(64,3.5,23),GO,5,1)
    if uso:
     # Señal de almacén en el propio metal. Las flechas apuntan a la boca libre.
     bloque((0,10,1),(23,2.1,6),LU,1,1)
     for t in (-1,1):
      for z in (-4,4):
       with local((t*21,10.3,z+1),pitch=-32*t*(1 if z<0 else -1)):
        bloque((0,0,0),(14,3.2,5),LU,1.2,1)
    else:
     bloque((0,10,2),(55,2.4,15),sello,2,1)
    for x in (-49,49):
     bloque((x,0,0),(12,7,90),AC,1,1)
     pasador((x,4,28),Y,4,CO)
     pasador((x,4,-27),Y,4,TI)
   if uso:
    for x in (-57,57):
     disco((x,110,163),Y,9,13,AC,10)
     disco((x,117,163),Y,6,4,LU,10)
grupo='Cierre'
for s in (-1,1):
 with local((0,0,178.4+1.75*s),yaw=s*31):
  bloque((0,0,0),(249,15,3.4),FR,2.4)
  for x in (-117,117):pasador((x,0,1.9),Z,3.7,AC)
