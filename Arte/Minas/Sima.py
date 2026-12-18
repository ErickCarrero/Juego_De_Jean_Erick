"""Blender 5.3, run standalone alongside Minas.py. Coordinates UE cm."""
import bpy, math, random, json, os
from math import sin,cos,pi,sqrt
from mathutils import Vector as V,Matrix,noise
from pathlib import Path
D=Path(__file__).parent
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
random.seed(651)
U=random.uniform
solo_pozo=solo_gruta=False
mat=bpy.data.materials.new('M_Minas')
mat.use_nodes=True
nt=mat.node_tree
tex=nt.nodes.new('ShaderNodeTexImage')
tex.image=bpy.data.images.load(str(D/'T_Minas_Color.png'))
nt.links.new(tex.outputs[0],nt.nodes.get('Principled BSDF').inputs[0])
def util(filename,a,b):
 src=(D/filename).read_text(encoding='utf-8-sig')
 exec(src[src.index(a):src.index(b,src.index(a))],globals())
util('Minas.py','verts = [];','XFondo, XBajada')
util('Abandono.py','def oval','for u in [(-3370')
# Portón de cuarentena forzado hacia afuera. Abertura irregular transitable.
for s in (-1,1):
 for j in range(8):
  z=53+105*j
  gap=([183,219,158,179,99,53,0,0] if s<0 else [186,147,226,129,180,70,0,0])[j]
  length=829-gap
  box((2470,s*(gap+length/2),z),(52,length,102),4 if j in (3,4) else 5)
  box((2438,s*(gap+length/2),z-34),(15,length,12),2)
  for a in range(gap+48,790,120):
   box((2437,s*a,z+19),(21,16,16),2)
   if j in (3,4):
    with con(T((2437,s*a,z),roll=-32)):box((0,0,0),(26,52,111),3)
  if gap:
   with con(T((2450,gap*s,z),yaw=-s*U(48,87),roll=U(-14,14))):
    box((0,-s*54,0),(39,120,83),5)
    for h in (-27,0,31):
     rod((0,-s*88,h),(U(-22,22),-s*U(119,201),h+U(-12,12)),U(4,9),4,6)
  for k in range(3):
   box((2438,s*(690+k*24),z),(24,12,91),2)
 box((2395,s*775,430),(144,109,860),2)
 for z in (120,605,785):
  box((2319,s*775,z),(18,115,89),3)
  box((2307,s*775,z),(13,64,15),15)
box((2460,0,916),(128,1650,166),2)
for j in range(-5,6):box((2389,123*j,912),(17,101,18),15 if j%4 else 5)
save('Cierre')
for s in (-1,1):
 for j in range(15):
  with con(T((U(1780,2400),s*U(248,739),U(5,11)),U(-70,70))):
   box((0,0,0),(U(19,138),U(11,52),9),random.choice([2,4,5,3]))
 for j in range(4):
  p=V((2330,410*s+47*j,870))
  for k in range(6):
   q=p+V((U(-26,12),U(-30,28),U(-75,-48)))
   rod(p,q,5,2);p=q
  rod(p,p+V((0,0,-12)),4,14)
# Oficiales con insignia, galones y placas de mando.
for x,y,yaw,down,n in [(7450,-1760,92,False,3),(9150,-1555,147,True,2),(7890,-1020,-69,True,3)]:
 turno(x,y,3622,yaw,down,8)
 with con(T((x,y,3622),yaw)):
  with con(T((0,0,18 if down else 17),0,88 if down else 11)):
   for s in [-1,1]:
    oval((0,s*28,53),(15,14,8),13)
    for j in range(n):
     box((14,s*(21+5*j),54),(5,3,9),9)
   for j in range(n):box((19,-14,35+j*5),(4,12,2),9)
   box((20,14,41),(5,7,12),10)
  box((54,66,39),(18,32,5),9)
  with con(T((77,-54,4),yaw=18)):
   box((0,0,0),(33,22,5),2);box((0,0,3),(29,19,2),8)
   for j in range(n):box((0,-6+4*j,5),(18,2,1),10)
save('UltimaOrden',False)
# Nido. Dos galerías rodean un espolón y desembocan en una sola cámara.
box((4350,0,-112),(11500,4900,224),1)
box((4350,0,1720),(11500,4900,280),0)
box((3200,0,782),(3580,1380,1580),0)
for x in (-1320,10030):box((x,0,760),(180,4900,1700),0)
for s in (-1,1):box((4350,s*2350,750),(11600,220,1700),0)
def column(x,y,r):
 lathe((x,y,0),[(r*1.15,-110),(r,185),(r*.8,593),(r,1150),(r*1.48,1660)],random.choice([0,2,1]),8,.2)
for s in (-1,1):
 for x in range(-1000,10000,352):column(x,s*2240,U(218,394))
 for x in range(1510,5100,315):column(x,s*657,U(159,250))
 for x in (1290,5080):column(x,214*s,334)
for x in (-1190,9950):
 for y in range(-1940,2110,430):column(x,y,299)
for side in (-1,1):
 for x in (1480,4640):
  for y in (890,2080):
   with con(T((x,side*y,0))):
    for j in range(7):
     a=j*pi/14
     rod((0,0,90),(43*cos(j),(-1 if y>1000 else 1)*side*620*sin(a),760+390*sin(a)),58,2)
for j in range(90):
 x=U(-900,9420);y=U(-2180,2180)
 lathe((x,y,1600),[(6,-U(130,650)),(76,-164),(143,49)],2,6,.15)
save('Sima')
# Suelo pintado por estratos sobre el plano de colisión. Relieve de 1 a 4 cm.
estado=random.getstate()
random.seed(137)
def piedra(i,j):
 x,y=i*258+U(-79,79),j*246+U(-77,77)
 return V((x,y,U(.85,3.35)))
grid={(i,j):piedra(i,j) for i in range(-6,42) for j in range(-11,12)}
for i in range(-6,41):
 for j in range(-11,11):
  a,b,c,d=grid[i,j],grid[i+1,j],grid[i+1,j+1],grid[i,j+1]
  for tri in ([a,b,c],[a,c,d]):
   x,y,z=sum(tri,V())/3
   veta=cos(x*.0014+2*sin(y*.003))+sin(y*.006+x*.002)
   face(tri,2 if veta<-.31 else 0 if veta<1.42 else 1)
for s in (-1,1):
 for i in range(256):
  x=U(-760,9550);y=U(1430,1900)*s
  if i%3==0 and 1540<x<4740:y=s*U(811,1100)
  r=U(7,63)
  lathe((x,y,0),[(r,-6),(.86*r,r*.39),(.38*r,r*.72)],random.choice([0,1,2]),6,.25)
 for j in range(8):
  point=V((U(-400,8700),U(990,1450)*s,4.3))
  for i in range(12):
   q=point+V((U(49,169),U(-89,89),0))
   rod(point,q,2.3,11 if i in (2,3,8) else 8,4)
   point=q
# Hilos tensados en el suelo del nido con una espiral incompleta.
for j in range(15):
 a=2*pi*j/15
 v=V((cos(a),sin(a),0))
 w=V((cos(a+2*pi/15),sin(a+2*pi/15),0))
 o=V((7540,0,5))
 rod(o+v*320,o+v*U(1220,1630),2.4,13,4)
 for h in range(4,10):
  if U(0,1)<.16:continue
  d=h*169+j*8
  mid=o+(v+w)*d*.45
  rod(o+v*d,mid,1.6,13,4)
  rod(mid,o+w*(d+8),1.6,13,4)
for s in (-1,1):
 for i in range(22):
  with con(T((U(1080,1400),s*U(20,635),0),yaw=U(-30,30),pitch=-U(13,46))):
   h=U(125,629)
   lathe((0,0,0),[(74,-40),(47,.72*h),(2,h)],random.choice([0,2,8,8,11]),5)
 for x in (775,2490,3960,5800,7920):
  with con(T((x,s*1800,0),yaw=U(-35,34))):
   for i in range(6):
    oval((U(-125,125),U(-62,62),41),(39,40,U(56,94)),13)
    for j in range(3):
     oval((U(-110,110),U(-62,62),53),(8,8,17),11)
random.setstate(estado)
def seda(p,a,b):
 center=V(p);axes=[V(a),V(b)]
 def point(j,r):
  t=j*pi/6
  return center+(axes[0]*cos(t)+axes[1]*sin(t))*r+V((0,0,-33*r*(1-r)))
 for j in range(12):
  rod(center,point(j,1),2.3,13,4)
  for k in range(2,9):
   if U(0,1)<.11:continue
   v=point(j,k/9);w=point(j+1,k/9)
   m=v.lerp(w,.5)+V((0,0,-U(3,11)))
   rod(v,m,1.2,13,4);rod(m,w,1.2,13,4)
for s in (-1,1):
 for i,x in enumerate([250,1900,3640,4920,6910,8580]):
  seda((x,s*1780,625),(522,0,-103),(0,s*189,625))
  for j in range(6):
   with con(T((x+U(-229,229),s*U(1690,1825),10),U(0,360),U(-24,24))):
    h=U(73,236)
    lathe((0,0,0),[(39,-60),(51,h*.66),(6,h)],11 if j==1 else 8,5)
 for x in (1420,4570):
  seda((x,s*1480,1240),(0,710,0),(140,0,425))
 for x in (5560,8870):
  for j in range(8):
   y=s*U(1350,1810)
   z=U(487,1110)
   v=x+U(-230,245)
   rod((v,y,z),(v,y,1610),3,13,5)
   oval((v,y,z),(48,55,99),13)
   for k in range(4):disc((v,y,z-41+22*k),56,6,2)
for x,y in [(-615,0),(9200,0)]:
 disc((x,y,4),210,6,5,24)
 for i in range(16):
  with con(T((x,y,0),i*22.5)):box((182,0,7),(20,49,6),10)
 for j in [-1,1]:
  rod((x,y+j*202,0),(x,y+j*202,343),17,5)
  rod((x,y+j*202,110),(x,y+j*202,311),18,10)
seda((980,0,515),(0,720,0),(-92,0,630))
save('Seda',False)
# La fractura descubre una garganta dentada en lugar de un disco blanco.
for i in range(64):
 with con(T(yaw=i*360/64)):
  z=U(-182,141)
  with con(T((3380,0,z),0,U(-57,-22))):
   h=U(560,1180)
   lathe((0,0,0),[(249,-292),(255,h*.47),(129,h*.76),(0,h)],random.choice([2,8,8,11]),5,.19)
  for k in range(4):
   lathe((U(2950,3270),U(-127,127),z-85),[(123,-330),(86,130),(1,U(202,382))],2,6,.26)
lathe((0,0,0),[(0,-3480),(1030,-3050),(2110,-1690),(2830,-610),(3490,-270)],0,48,.02)
save('Fauces',False)
# Especies articuladas, +X hacia la presa.
for name,c,eye in [('Huso',4,14),('Viuda',8,12),('Matriarca',2,11)]:
 oval((-16,0,31),(32,25,24),c)
 oval((14,0,24),(20,21,15),0)
 for i in range(5):
  x=-39+9*i
  for s in (-1,1):
   rod((x,s*18,39),(x+6,0,52),1.85,eye if i in (1,3) else 5,6)
 for s in (-1,1):
  for j in range(3):oval((31-j*3,s*(4+j*5),30-j),(3,3,3.8-j*.7),eye)
  rod((27,s*8,21),(39,s*11,15),4,c);rod((39,s*11,15),(35,s*7,5),2,13)
  if name!='Huso':
   for j in range(4):
    with con(T((-32+j*9,s*12,45),0,-14,j*s*8)):
     lathe((0,0,0),[(6,0),(5,11),(0,18+(j%2)*9)],eye,5)
  if name=='Matriarca':
   for j in range(4):
    with con(T((j*9-6,s*15,37),0,-44,s*-33)):
     lathe((0,0,0),[(7,0),(8,19),(0,46-j*6)],8,6)
 save(name,False)
rod((0,0,0),(22,0,20),4,0,7)
rod((22,0,20),(36,0,9),3,8,7)
rod((36,0,9),(48,0,-24),2.7,0,6)
rod((48,0,-24),(46,0,-27),1.3,13,6)
oval((22,0,20),(5,5,5),5)
save('Pata',False)
oval((0,0,0),(12,6,6),0)
for s in [-1,1]:lathe((6,4*s,2),[(4,0),(0,11)],4,5)
save('Murcielago',False)
for a,b in zip([(19,9,8),(8,35,11),(-1,28,7),(-10,22,5)],[ (8,35,11),(-1,28,7),(-10,22,5),(-13,8,0)]):
 face([(0,0,0),a,b],4);rod((0,0,0),a,1,0,5)
save('Ala',False)
(D/'Sima.json').write_text(json.dumps(assets,indent=2))
for i,o in enumerate(sc.objects):
 if i==4:o.location=(8425,-855,-4230)
 if i>4:o.location=(0,5000+i*180,0)
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Sima.blend'),compress=True)
