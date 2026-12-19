"""Cuna exterior para los cuatro volquetes de Colonia.py integrados en SM_M_V9Distrito.
Se conservan la caja de chapa de 260 x 170 y los ejes de 40 cm de radio."""
grupo='Cuna'
bloque((0,0,100),(263,166,22),AC,9)
chapa([(133,88,113,5),(138,91,117,6),(138,91,129,6),(134,88,132,5)],OX,2)
chapa([(133,91,222,5),(139,94,227,6),(139,94,239,6),(135,92,244,5),(115,70,244,4),(115,70,229,4)],AC,2)
for s in (-1,1):
 # El eje pasante y los dos cojinetes sostienen la caja sobre las cuatro ruedas.
 disco((s*85,0,55),Y,11,176,TI)
 for t in (-1,1):
  bloque((s*85,t*49,74),(44,20,60),AC,6,1)
  disco((s*85,t*49,55),Y,19,23,OX,10)
  bloque((s*85,t*57,83),(29,8,30),TI,3,1)
  eje=(0,t,0)
  torno((s*85,t*72,55),eje,[(-10,36),(-10,40),(-7,41),(7,41),(11,38),(11,30),(9,27)],AC,18)
  disco((s*85,t*82,55),eje,28,6,OX)
  disco((s*85,t*87,55),eje,17,6,TI)
  disco((s*85,t*91,55),eje,10,6,AC,8)
  for i in range(5):
   a=i*tau/5
   pasador((s*85+22*cos(a),t*86,55+22*sin(a)),eje,3.5,CO)
 with local(yaw=0 if s>0 else 180):
  ballesta(1,0,76,79)
  bloque((0,88.7,204),(252,5,16),FR,2,1)
  for x in (-116,-56,56,116):
   bloque((x,89,175),(16,10,121),TI,2,1)
   bloque((x,95,175),(9,4,93),AC,2,1)
   for z in (144,214):pasador((x,98,z),Y,3.8,CO)
  placa((0,91,174),71,47,VO)
  for x in (-87,87):
   with local((x,90,168),pitch=28 if x<0 else -28):
    bloque((0,0,0),(12,7,87),OX,2,1)
 with local(yaw=90 if s<0 else -90):
  bloque((0,134,185),(165,6,19),OC,2,1)
  bloque((0,135,178),(99,8,60),AC,8,1)
  placa((0,140,179),74,45,VO)
  for x in (-70,70):
   bloque((x,135,177),(15,10,110),TI,3,1)
   for z in (140,209):pasador((x,141,z),Y,4,AC)
