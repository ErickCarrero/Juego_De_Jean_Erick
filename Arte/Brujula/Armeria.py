"""Recintos de proa y popa. Armas de muestra sin colisión, vitrina y seis casilleros."""
grupo='Vitrina'
# Mismo volumen que el cristal cilíndrico de NaveBase.
with local((-430,310,0)):
 for z,r,h,b in [(9,96,15,AZ),(17,94,6,CO),(22,89,5,TI),(274,85,6,LU),(281,95,13,AZ),(289,92,6,CO),(294,83,7,TI)]:
  aro((0,0,z),Z,r,h,b,36)
 for j in range(8):
  with local(yaw=j*45):
   bloque((88,0,13),(21,25,21),TI,5,0)
   bloque((97,0,13),(6,14,6),LU,2,0)
   bloque((89,0,283),(13,21,19),BL,5,0)
 for s in [-1,1]:
  with local((s*86,12,0)):
   bloque((0,0,151),(12,17,266),AZ,5)
   linea((-s*4,-8,34),(-s*4,-8,263),2,LU)
   for z in (60,231):aro((0,0,z),Z,14,12,CO,10)
  bloque((s*135,84,147),(44,33,278),AZ,16,1)
  bloque((s*135,67,156),(34,16,187),BL,12,1)
  bloque((s*135,54,147),(24,14,119),TI,8,1)
  bloque((s*135,46,157),(7,6,65),LU,3)
  for z in [34,267]:pasador((s*136,64,z),(0,-1,0),6,CO)
  codo([(s*72,43,281),(s*118,57,281),(s*125,60,219)],6,OC)
  codo([(s*86,12,28),(s*124,31,28),(s*135,62,91)],5,TI)
  cable((s*83,42,244),(s*127,56,203),47,4,GO)
 # Respaldo del rótulo de la vitrina.
 bloque((0,-46,322),(193,14,42),AZ,12,1)
 for s in (-1,1):
  bloque((s*82,-56,322),(8,8,21),LU,3,1)
  bloque((s*65,-45,301),(9,12,26),CO,4,1)
# Exhibición de tres armas con siluetas y monturas diferentes. Las hojas se curvan de talón a punta.
grupo='Armero'
def hoja(a,b,z,ancho,curva,tono):
 rows=[]
 for i in range(25):
  t=i/24; k=(1-t**13)*.96+.04; w=ancho*k
  x=a*(1-t)+b*t;h=z+t*t*curva
  rows.append([matriz@V((x,y*k,h+u*w)) for y,u in [(1.8,0),(.6,.59),(-.6,.59),(-1.8,0),(0,-.49)]])
 surf(rows,tono,True,False)
 tubo([(a+(b-a)*t/24,0,z+curva*(t/24)**2-ancho*.49*(1-(t/24)**13)) for t in range(25)],.71,LU,6)
def empunadura(x,w,z,b):
 tapa((x,0,z),X,4.4,w,b,12)
 for i in range(8):
  with local((x+(i-3.5)*w*.103,0,z),pitch=18):
   aro((0,0,0),X,4.94,2.1,TI if i%3 else CO,10)
 for a in [-1,1]:tapa((x+a*w*.5,0,z),X,5.6,5,CO,12)
with local((-20,377,0)):
 bloque((0,26,169),(323,27,233),AZ,23,1)
 bloque((0,13,166),(298,15,188),TI,18,1)
 for s in [-1,1]:
  bloque((s*153,0,167),(19,26,227),BL,8,1)
  bloque((s*153,-16,179),(8,8,112),LU,3,1)
  bloque((s*76,-18,33),(147,23,42),AZ,10,1)
  display((s*76,-31,33),113,31,12)
 for i,z in enumerate([106,164,220]):
  bloque((0,1,z),(276,12,48),GO,13,1)
  for s in [-1,1]:
   bloque((s*68,-5,z-7),(10,20,26),TI,3,1)
   bloque((s*68,-15,z-7),(6,4,8),AM,2,1)
  bloque((0,-8,z-24),(269,14,5),CO,2,1)
 bloque((0,-12,276),(326,21,17),BL,7,1)
 bloque((0,-25,276),(279,7,5),LU,2)
 bloque((0,-16,310),(166,14,40),AZ,10,1)
 for s in [-1,1]:bloque((s*70,-26,310),(8,7,20),LU,3,1)
 with local((0,-17,102)):
  empunadura(-95,51,0,GO)
  hoja(-65,119,0,11,17,BL)
  tapa((-68,0,0),X,14,5,CO,12)
  bloque((-58,0,0),(21,8,15),TI,3,1)
 with local((0,-18,160)):
  # Herramienta de impulso de doble cañón, bobinas y culata calada.
  bloque((-23,0,5),(79,18,24),BL,7,1)
  bloque((-23,-9,6),(52,5,14),AZ,5,1)
  bloque((-19,-13,6),(29,4,4),LU,1,1)
  for h in [0,11]:
   tapa((55,0,h),X,4.4,88,TI,10)
   for j in range(5):aro((27+8*j,0,h),X,6.5,4,OC,10)
  bloque((99,0,6),(13,15,22),AZ,4,1)
  bloque((106,0,6),(5,12,18),CO,2,1)
  codo([(-52,0,12),(-109,0,15),(-112,0,-9),(-48,0,-1)],4,TI)
  bloque((-106,0,3),(11,16,30),GO,4,1)
  for x in [-50,-7]:
   with local((x,0,-9),pitch=-19):bloque((0,0,0),(12,14,19),AZ,4,1)
  tapa((-19,0,19),X,4.5,34,AZ,12)
  tapa((-3,0,19),X,5.3,4,AM,10)
 with local((0,-18,219)):
  empunadura(-78,47,0,AZ)
  tapa((-53,0,0),X,12,4,CO,12)
  bloque((-17,0,0),(72,11,13),OC,3,1)
  bloque((-18,-7,0),(41,4,5),GO,1.6,1)
  for s in [-1,1]:
   hoja(8,110,4*s,10,s*12,TI)
   codo([(2,0,s*4),(39,0,s*16),(70,0,s*11)],2.7,CO)

grupo='Bodega'
with local((-400,-450,0),180):
 # Los objetos se insertan por la cara -Y de esta referencia.
 for a in [-1,1]:
  bloque((a*189,-76,133),(18,62,248),TI,7,1)
  bloque((a*190,-111,146),(16,13,171),AZ,6,1)
  bloque((a*190,-119,162),(6,7,76),LU,2,1)
  codo([(a*197,-36,268),(a*207,-77,232),(a*209,-77,63),(a*199,-57,29)],5,CO)
 for i in range(3):
  x=(i-1)*125
  bloque((x,-94,20),(122,29,37),AZ,8,1)
  display((x,-110,20),89,25,12)
  for j in range(2):
   z=92+100*j
   bloque((x,-42,z),(113,6,88),AZ,14,1)
   bloque((x,-45,z),(103,6,79),TI,12,1)
   bloque((x,-49,z),(87,5,66),GO,12,1)
   display((x,-52,z),68,56,8+(3*j+i)%4)
   for a in [-1,1]:
    bloque((x+a*49,-55,z),(5,9,69),LU,2,1)
    bloque((x+a*56,-93,z),(7,18,91),BL,3,1)
   bloque((x,-103,z-49),(119,13,8),CO,3,1)
   bloque((x,-109,z-48),(38,5,8),LU,2,1)
 for s in [-1,1]:
  bloque((s*181,-102,280),(23,22,43),OC,7,1)
  pasador((s*181,-115,280),(0,-1,0),6,GO)
