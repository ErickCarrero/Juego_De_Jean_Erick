"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,bmesh,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau
from mathutils import Vector as V,noise
D=Path(__file__).resolve().parent
if (D/'Faro.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
if (D/'Faro.blend').exists():
 import shutil,datetime
 respaldo=D.parents[2]/'Saved'/'RespaldoFaro'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
 respaldo.mkdir(parents=True,exist_ok=False)
 shutil.copy2(D/'Faro.blend',respaldo/'Faro.blend')
 assert (respaldo/'Faro.blend').stat().st_size==(D/'Faro.blend').stat().st_size
 print('Respaldo del editable:',respaldo)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag,parte=None):
 name='SM_M_FO'+(parte or tag);o.name=name
 m=o.data
 if 'M_FO_'+tag in bpy.data.materials:m.materials.append(bpy.data.materials['M_FO_'+tag])
 else:asignar(m,tag)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
def asignar(m,tag):
 mat=bpy.data.materials.new('M_FO_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_FO_'+tag+'_'+key)
  if not im:continue
  tex=nt.nodes.new('ShaderNodeTexImage');tex.image=im;tex.location=(-810,460-340*j)
  if key=='ORM':
   sep=nt.nodes.new('ShaderNodeSeparateColor');sep.location=(-420,-540);nt.links.new(tex.outputs[0],sep.inputs[0]);nt.links.new(sep.outputs[1],sh.inputs['Roughness']);nt.links.new(sep.outputs[2],sh.inputs['Metallic'])
  elif key=='Normal':
   nm=nt.nodes.new('ShaderNodeNormalMap');nm.location=(-420,-245);nt.links.new(tex.outputs[0],nm.inputs[1]);nt.links.new(nm.outputs[0],sh.inputs['Normal'])
  elif key=='Color':nt.links.new(tex.outputs[0],sh.inputs[0])
  else:
   nt.links.new(tex.outputs[0],sh.inputs['Emission Color']);sh.inputs['Emission Strength'].default_value=1.8
 m.materials.clear();m.materials.append(mat)
# Sectores compactos para que Unreal descarte las partes ocultas del equipo.
sectores={}
grupo='Mamparo'
def surf(rows,band=None,closed=True,soft=True):
 tag=grupo;pts,pol,coords,smooth=sectores.setdefault(tag,([],[],[],[]))
 start=len(pts);w=len(rows[0]);h=len(rows)
 for row in rows:
  pts.extend((x,-y,z) for x,y,z in row)
 for j in range(h-1):
  for i in range(w if closed else w-1):
   a=start+j*w+i;b=start+j*w+(i+1)%w
   pol.append((a,a+w,b+w,b));smooth.append(soft)
   for k,l in ((i,j),(i,j+1),(i+1,j+1),(i+1,j)):
    u=k/(w if closed else w-1);v=l/(h-1)
    coords.extend((u,v if band is None else (band+.055+.89*v)/8))
def finish(tag):
 for parte,(pts,pol,coords,smooth) in sectores.items():crear(tag,parte,pts,pol,coords,smooth)
def crear(tag,parte,pts,pol,coords,smooth):
 m=bpy.data.meshes.new(parte);m.from_pydata(pts,[],pol);m.update()
 uv=m.uv_layers.new();uv.data.foreach_set('uv',coords)
 m.polygons.foreach_set('use_smooth',smooth)
 o=bpy.data.objects.new(tag,m);sc.collection.objects.link(o)
 if tag=='Astillero':
  bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
  mod=o.modifiers.new('Normales','WEIGHTED_NORMAL')
  mod.keep_sharp=True
  bpy.ops.object.modifier_apply(modifier=mod.name)
 export(o,tag,parte)
 pts.clear();pol.clear();coords.clear();smooth.clear()
def tallo(path,radii,band,n=8,ir=.07,soft=True):
 path=list(map(V,path));rows=[];phase=U(0,tau)
 for i,(p,r) in enumerate(zip(path,radii)):
  w=(path[min(i+1,len(path)-1)]-path[max(i-1,0)]).normalized()
  u=w.orthogonal().normalized() if not i else (u-w*u.dot(w)).normalized()
  v=w.cross(u);row=[]
  for j in range(n):
   a=tau*j/n
   row.append(p+r*(u*cos(a)+v*sin(a))*(1+ir*(sin(3*a+phase)+.5*cos(5*a+i))))
  rows.append(row)
 surf(rows,band,soft=soft)

from contextlib import contextmanager
from mathutils import Matrix
from math import radians
matriz=Matrix.Identity(4)
@contextmanager
def local(p=(0,0,0),yaw=0,roll=0,pitch=0):
 global matriz
 anterior=matriz
 matriz=matriz@Matrix.Translation(V(p))@Matrix.Rotation(radians(yaw),4,'Z')@Matrix.Rotation(radians(roll),4,'X')@Matrix.Rotation(radians(-pitch),4,'Y')
 try:yield
 finally:matriz=anterior
def cara(row,uv,g):
 pts,pol,co,soft=sectores.setdefault(g,([],[],[],[]))
 j=len(pts)
 for x,y,z in row:pts.append((x,-y,z))
 pol.append(tuple(range(j,j+len(row))));soft.append(False)
 for v in uv:co.extend(v)

# Acero pavonado, esmalte hueso, azafrán, titanio, goma, cobre, cian, ámbar.
AZ,BL,OC,TI,GO,CO,LU,AM=range(8)
X=(1,0,0);Y=(0,1,0);Z=(0,0,1)
def bloque(p,t,b,radio=0,eje=2,ch=0,curva=False):
 # Chaflanes y dos biseles físicos en cada canto. Caras tapadas con UV propias.
 i=(eje+1)%3;j=(eje+2)%3
 a=t[i]/2;c=t[j]/2;h=t[eje]/2
 r=min(radio or min(a,c)*.28,a*.92,c*.92)
 d=min(ch or 1.52,h*.49,r*.56)
 def fila(z,e):
  ring=[];uv=[]
  for k in range(4):
   ax=[1,-1,-1,1][k]*(a-r);ay=[1,1,-1,-1][k]*(c-r)
   div=4 if curva else 1
   for q in range(div+1):
    an=(k+q/div)*pi/2
    u=ax+(r-e)*cos(an);v=ay+(r-e)*sin(an)
    pt=V(p);pt[i]+=u;pt[j]+=v;pt[eje]+=z
    ring.append(matriz@pt)
    uv.append((.5+.48*u/a,(b+.5+.445*v/c)/8))
  return ring,uv
 filas=[fila(z,e) for z,e in [(-h,d),(-h+d,0),(h-d,0),(h,d)]]
 surf([row for row,uv in filas],b,soft=curva)
 cara(*filas[0],grupo)
 cara(filas[-1][0][::-1],filas[-1][1][::-1],grupo)
def tubo(path,r,b,n=8):
 tallo([matriz@V(p) for p in path],[r]*len(path),b,n,0)
def torno(p,eje,perfil,b,n=20,soft=True):
 a=V(eje).normalized();u=a.orthogonal().normalized();v=a.cross(u)
 anillo=[u*cos(j*tau/n)+v*sin(j*tau/n) for j in range(n)]
 surf([[matriz@(V(p)+a*x+w*r) for w in anillo] for x,r in perfil],b,soft=soft)
def aro(p,eje,r,h,b,n=20):
 t=min(h*.26,r*.067);d=h*.5
 torno(p,eje,[(-d,r*.81),(-d,r-t),(-d+t,r),(d-t,r),(d,r-t),(d,r*.81)],b,n)
def tapa(p,eje,r,h,b,n=16):
 d=h/2;t=min(h*.31,r*.11)
 torno(p,eje,[(-d,r*.025),(-d,r-t),(-d+t,r),(d-t,r),(d,r-t),(d,r*.025)],b,n)
def pasador(p,eje,r,b):
 torno(p,eje,[(-1,r),(1.7,r),(2.1,.76*r),(2.1,.14*r)],b,6,False)
def linea(a,b,r,m,n=6):tubo([a,b],r,m,n)
def cable(a,b,h,r,c,n=8):
 a,b=V(a),V(b)
 tubo([a.lerp(b,t/n)-V((0,0,h*4*(t/n)*(1-t/n))) for t in range(n+1)],r,c,7)
def codo(p,r,c):
 puntos=[V(p[0])]
 for a,b,d in zip(p,p[1:],p[2:]):
  a,b,d=V(a),V(b),V(d)
  s=b.lerp(a,.23);t=b.lerp(d,.23)
  for j in range(5):
   f=j*.25;puntos.append(s.lerp(b,f).lerp(b.lerp(t,f),f))
 puntos.append(V(p[-1]));tubo(puntos,r,c,10)
def display(p,w,h,tipo,plano=False):
 # Cara de pantalla en el eje -Y. Coordenadas independientes de las piezas metálicas.
 a=tipo%4;c=tipo//4
 coords=[(.026,.026),(.974,.026),(.974,.974),(.026,.974)]
 cara([matriz@(V(p)+V((w*x,h*y if plano else 0,0 if plano else h*y))) for x,y in [(-.5,.5),(.5,.5),(.5,-.5),(-.5,-.5)]],[((a+x)/4,(c+y)/4) for x,y in coords[::-1]],'Senales')
def seta(p,eje,r,b):
 tapa(p,eje,r,6,GO,12)
 tapa(V(p)+V(eje)*4,eje,r*.76,5,b,12)

def escudo(y,w,h,r,metal):
 # Revestimiento perforado. El hueco se ajusta al rotor de la torre de Legado.
 with local((0,y,346)):
  a=w/2;c=h/2
  ang=[j*tau/48 for j in range(48)]
  u=[V((cos(t),0,sin(t))) for t in ang]
  dist=[min(a/max(abs(v.x),.001),c/max(abs(v.z),.001),(a+c-r)/(abs(v.x)+abs(v.z))) for v in u]
  filas=[]
  for offset,margen in [(12,3),(9,0),(-8,0),(-12,4),(-12,None),(-9,None),(10,None)]:
   radios=[d-margen for d in dist] if margen is not None else [156 if offset==-12 else 152]*48
   filas.append([matriz@(v*d+V((0,offset,0))) for v,d in zip(u,radios)])
  surf(filas,metal,soft=False)


def tramo(p,eje,r,a,b,h,material,n=18):
 v=V(eje);u=v.orthogonal().normalized();w=v.cross(u)
 tubo([V(p)+r*(cos(t)*u+sin(t)*w) for t in [radians(a+(b-a)*j/n) for j in range(n+1)]],h,material,7)

# Dos esclusas. Cada módulo se dibuja con la caverna en -Y y el interior en +Y.
def turbina():
 # Detrás de la fachada de Legado el orificio antes parecía ciego.
 with local((0,0,346)):
  tapa((0,76,0),Y,145,8,GO,32)
  aro((0,82,0),Y,150,16,TI,32)
  aro((0,89,0),Y,132,10,AZ,32)
  aro((0,89,0),Y,115,6,LU,32)
  for j in range(9):
   with local(pitch=40*j):
    with local((69,94,0),roll=-19,pitch=18):
     bloque((0,0,0),(83,8,39),TI,12,1)
  torno((0,93,0),Y,[(-9,33),(4,44),(15,34),(18,2)],OC)
  aro((0,112,0),Y,24,8,GO)
  tapa((0,116,0),Y,18,8,AM)
  for j in range(4):
   with local(pitch=90*j):
    linea((32,113,0),(139,98,0),4,CO)
    pasador((142,97,0),Y,6,BL)
    tramo((0,98,0),Y,142,10,55,3,LU if j%2 else OC,9)
  # Exterior. Mantener rotor original y reemplazar las paredes lisas por un carenado.
  aro((0,-26,0),Y,173,32,GO,32)
  aro((0,-41,0),Y,167,18,CO,32)
  aro((0,-47,0),Y,153,19,AZ,32)
  for j in range(6):
   with local(pitch=j*60):
    pasador((157,-60,0),(0,-1,0),6,BL)
    tramo((0,-58,0),Y,156,7,45,3,AM if j==0 else TI,8)

for s in [-1,1]:
 grupo='Portico' if s<0 else 'Retorno'
 with local((1300*s,0,0),90*s):
  for a in [-1,1]:
   x=a*273
   # Costillas de fijación a nivel del portal y zócalo de la compuerta.
   bloque((x,1,264),(62,146,528),AZ,23,1)
   for h,t in [(78,139),(433,206)]:
    bloque((x,-63,h),(78,87,t),TI if h>100 else OC,22,1)
    bloque((x,65,h),(67,47,t),BL,19,1)
   bloque((x,-77,238),(52,31,204),GO,16,1)
   bloque((x,-97,238),(19,10,158),LU,7,1)
   bloque((x,82,238),(16,9,123),LU,5,1)
   for y in [-119,102]:
    for h in [61,419]:
     pasador((x,y,h),(0,-1 if y<0 else 1,0),11,CO)
   with local((a*526+6*s,0,0)):
    for y,mat in [(-33,AZ),(36,TI)]:
     if y<0:
      escudo(-29,477,471,66,mat)
      escudo(-46,425,391,77,BL)
      bloque((0,-33,88),(460,27,118),mat,23,1)
     else:
      bloque((0,y,291),(477,24,549),mat,69,1)
      bloque((0,y*1.34,347),(425,12,391),AZ,78,1)
     bloque((0,y*1.78,83),(363,26,112),GO,27,1)
     for i in [-1,1]:
      bloque((i*196,y*1.62,287),(35,25,399),TI,16,1)
     for h in [48,70,92,114]:
      bloque((0,y*2.16,h),(331,12,11),TI if h!=114 else CO,4,1)
    turbina()
    codo([(-a*158,-73,487),(-a*158,-93,555),(a*217,-93,555),(a*250,-90,500),(a*250,-90,142),(a*221,-74,112)],11,OC)
    cable((-a*173,85,118),(a*173,85,118),59,5,GO)
   with local((a*796,0,0)):
    bloque((0,0,301),(83,134,602),AZ,31)
    for h in (77,486):bloque((0,0,h),(101,163,100),OC,27)
    bloque((0,-79,300),(36,28,289),TI,16,1)
    bloque((0,-95,343),(15,8,107),AM,5,1)
  for y in [-51,52]:
   bloque((0,y,552),(685,97,135),AZ,45,1)
   bloque((0,y*1.74,544),(524,53,97),OC,32,1)
   bloque((0,y*2.18,548),(345,14,83),GO,23,1)
   for i in [-1,1]:
    bloque((i*103,y*2.36,547),(102,12,13),AM,6,1)
    with local((i*235,y,475),pitch=42*i):
     bloque((0,0,0),(151,92,41),TI,17,1)
   with local((0,y*2.45,547),180 if y>0 else 0):
    display((0,-1,0),77,77,8)
  bloque((0,-65,2.8),(419,72,2),GO,17,2,.4)
  for a in (-1,1):
   display((a*135,-64,4),127,36,9,True)
# Parque de iluminación. Luminarias UE y tuberías existentes pasan por escotaduras independientes.
grupo='Techo'
for i in range(-3,3):
 x=215+430*i
 for j,y in enumerate([-584,-5,618]):
  bloque((x,y,581),(367,337 if j!=1 else 732,34),AZ,55)
  bloque((x,y,560),(328,274 if j!=1 else 647,20),TI,45)
  if j==1:
   bloque((x,y,547),(242,543,21),GO,40)
   for k in [-1,1]:
    bloque((x+138*k,y,542),(23,481,19),CO,9)
    bloque((x+141*k,y,531),(7,298,6),LU,2)
    display((x,y+k*120,535),217,199,12,True)
  else:
   bloque((x,y,549),(231,122,18),GO,32)
   bloque((x,y,538),(199,26,9),BL,9)
for i in range(-3,4):
 for a in (-1,1):
  bloque((430*i+a*25,-160,543),(19,475,29),TI,6)
  bloque((430*i,-160+a*233,537),(77,37,38),OC,9)
  # Canal de cierre del ventanal, dejar libre toda la vista al pozo.
  bloque((430*i,796,57),(63,68,105),AZ,18,1)
  bloque((430*i,761,64),(32,9,52),CO,7,1)
  bloque((430*i,754,64),(13,7,28),LU,4,1)

# Carriles de la cubierta. Altura máxima 4 cm y ningún bloqueo físico.
grupo='Piso'
for a in [-1,1]:
 for i in range(-3,3):
  with local((215+i*430,a*140,0)):
   bloque((0,0,1.27),(416,27,1.9),AZ,9,2,.5)
   bloque((0,-6*a,2.16),(372,6,1),CO,2)
   for x in [-166,166]:
    bloque((x,a*6,2.14),(41,7,1),AM,2)
 for i in range(3):
  with local((a*(215+i*430),0,0)):
   bloque((0,0,.79),(403,223,1.36),AZ,15,2,.41)
   display((0,0,1.93),374,197,13+i,True)
 for y in [264,506,727]:
  bloque((a*229,y,2),(14,202,2),CO,6)
for r,b in [(302,TI),(273,GO),(257,OC)]:
 tramo((0,-467,2.6),Z,r,10,170,1.23,b,42)

# Silueta de telecomunicación y cortavientos que enmarcan el ventanal, sin cerrarlo.
grupo='Baliza'
for s in [-1,1]:
 bloque((s*1379,130,638),(85,2082,106),AZ,36,0)
 for j in range(5):
  bloque((s*1414,-640+j*389,639),(45,356,57),TI if j%2 else OC,21,0)
  bloque((s*1438,-640+j*389,636),(13,125,14),LU,6,0)
 with local((s*1254,862,283),roll=-27):
  bloque((0,57,0),(110,89,666),AZ,32,1)
  bloque((0,92,0),(84,39,509),TI,19,1)
  for z in [-185,167]:
   bloque((0,66,z),(122,143,81),OC,17,1)
   bloque((0,141,z),(64,21,19),AM,7,1)
 for z in [623,682]:
  bloque((s*680,1193,z),(1360,53,51),AZ if z>660 else TI,16)
 for i in range(3):
  x=s*(211+430*i)
  bloque((x,1212,651),(405,46,56),OC if i==0 else AZ,19,1)
  bloque((x,1239,647),(157,11,15),LU,6,1)
  bloque((x,843,-44),(401,42,109),TI,16,1)
  bloque((x,871,-40),(350,22,76),GO,11,1)
  for j in range(4):bloque((x,889,-68+17*j),(309,18,9),CO if j==0 else AZ,4,1)
with local((-880,604,684),44):
 tapa((0,0,32),Z,176,61,AZ,32)
 aro((0,0,53),Z,184,16,TI,32)
 aro((0,0,72),Z,137,24,OC,32)
 tapa((0,0,111),Z,69,96,AZ,16)
 for a in [-1,1]:
  bloque((a*87,0,139),(41,83,146),OC,19,0)
  tapa((a*113,0,181),X,39,27,TI)
 with local((0,0,204),roll=26):
  # Reflector de seguimiento en el marco de la esclusa.
  torno((0,0,0),Y,[(-45,1),(-40,57),(-25,113),(0,164),(31,206),(43,208)],AZ,40)
  torno((0,0,0),Y,[(43,208),(43,191),(19,151),(-4,99),(-21,37),(-21,1)],BL,40)
  aro((0,37,0),Y,211,13,TI,40)
  for i in range(4):
   with local(pitch=i*90+35):
    linea((189,39,0),(0,131,0),4,GO)
    bloque((209,37,0),(21,45,42),OC,6,0)
  tapa((0,135,0),Y,33,55,OC)
  tapa((0,167,0),Y,18,14,LU)
for i in range(2):
 x=-1194+178*i;h=1051+126*i
 tapa((x,100,728),Z,56,100,GO)
 linea((x,100,775),(x,100,h),8,TI)
 for j in range(i+2):
  z=h-66-j*59
  tapa((x,100,z),Z,19,36,OC)
  linea((x-70,100,z),(x+70,100,z),6,TI)
 tapa((x,100,h),Z,19,36,AM)
cable((-1194,100,983),(-1016,100,1110),119,4,GO)
# Barandillas de aproximación al puesto. Dejar libres ascensor, pulsador y calzada.
grupo='Pasarela'
def pasarela(largo,n):
 for s in [-1,1]:
  y=s*195
  for j in range(n+1):
   with local((j*largo/n,y,0)):
    bloque((0,0,47),(23,24,91),AZ,8,1)
    bloque((0,0,24),(31,33,42),OC,8)
    if j%2==0:
     aro((0,0,103),Z,19,9,TI,10)
     tapa((0,0,129),Z,17,11,AZ,10)
     for a in [-1,1]:
      linea((11*a,0,102),(11*a,0,128),2,CO,6)
    else:bloque((0,0,103),(35,26,21),CO,7,1)
   if j<n:
    with local(((j+.5)*largo/n,y,0)):
     cable((-largo/(2*n),17*s,71),(largo/(2*n),17*s,71),39,3,GO)
     bloque((0,0,53),(85,17,25),AZ,7,1)
     bloque((0,-s*11,54),(55,7,6),LU,2,1)
with local((-2180,207,0),90):pasarela(2593,9)
with local((-1973,0,0)):pasarela(653,3)
with local((1320,0,0)):pasarela(810,3)


def puesto(clase):
 # Tubo de un osciloscopio con junta esmerilada, cristal y módulo de teclas.
 bloque((0,32,162),(180,69,133),AZ,18,1,curva=True)
 bloque((0,4,162),(176,35,127),TI,15,1,curva=True)
 bloque((0,-12,162),(163,14,108),GO,13,1,curva=True)
 display((0,-20,163),147,91,clase)
 for i in [-1,1]:
  bloque((i*72,-10,225),(21,47,13),CO,5)
  pasador((i*79,-15,218),(0,-1,0),3.8,BL)
 bloque((0,-47,111),(173,68,13),AZ,14)
 for i in range(6):
  x=i*24-63
  for k in range(2):
   bloque((x,-39-19*k,119),(18,14,8),[TI,LU,OC,BL,TI,AM][(k*3+i+clase)%6],3)
 seta((73,-49,118),Z,11,AM if clase in [0,2,4] else TI)

def butaca():
 # Butaca de suspensión. Asa de rescate curvada, raíl lumbar y fuelle negro.
 aro((0,0,18),Z,69,14,TI)
 aro((0,0,26),Z,55,9,CO)
 for z in [34,43,52]:aro((0,0,z),Z,29,9,GO,12)
 bloque((0,0,63),(138,127,32),AZ,19,2,curva=True)
 bloque((0,0,80),(120,111,24),GO,16,2,curva=True)
 bloque((0,-47,126),(134,45,125),TI,27,1,curva=True)
 bloque((0,-57,135),(110,42,105),OC,28,1,curva=True)
 bloque((0,-78,138),(85,15,86),AZ,19,1,curva=True)
 display((0,-86,138),62,62,8)
 bloque((0,-46,189),(96,53,41),GO,18,1,curva=True)
 bloque((0,-26,193),(78,27,38),BL,16,1,curva=True)
 codo([(-49,-70,162),(-49,-85,192),(49,-85,192),(49,-70,162)],5,CO)
 for i in [-1,1]:
  bloque((i*58,-10,98),(17,116,34),OC,8)
  tapa((i*68,-39,95),X,17,14,GO,12)
  tapa((i*74,-39,95),X,11,11,TI,12)
  bloque((i*54,-18,134),(26,33,87),GO,12,1,curva=True)
  bloque((i*56,-71,133),(12,14,74),BL,5)
  bloque((i*55,-81,151),(7,8,24),LU,3)
  bloque((0,-18,113+37*(i+1)//2),(84,36,34),GO,13,1,curva=True)
  linea((i*34,-56,54),(i*34,-56,79),6,TI)

for s in [-1,1]:
 grupo='Eco' if s<0 else 'Sismica'
 with local((s*819,547,0),s*9):
  bloque((0,-11,95),(589,160,25),TI,21)
  bloque((0,-93,95),(537,13,13),CO,4)
  bloque((0,-101,96),(298,6,6),LU,2)
  for i in [-1,0,1]:
   with local((i*181,0,0)):
    puesto(([0,6,2] if s<0 else [3,4,7])[i+1])
    bloque((0,-64,51),(155,26,69),AZ,15,1)
    display((0,-78,51),123,49,12)
  for a in [-1,1]:
   bloque((a*276,0,57),(34,141,99),BL,16,0)
   with local((a*151,-198,0)):butaca()
   cable((a*253,-63,87),(a*193,-62,85),46,5,GO)
   codo([(a*278,-26,92),(a*296,-34,132),(a*296,15,185),(a*259,41,185)],6,OC)

# Servidores de control de presión. Rejillas y conexiones que dejan ver las luces existentes.
grupo='Bastidores'
for s in [-1,1]:
 with local((s*860,-697,0),180):
  for a in [-1,1]:
   bloque((a*169,-57,173),(32,124,341),AZ,15,1)
   bloque((a*171,-116,177),(17,20,261),TI,7,1)
   bloque((a*169,-127,258),(11,8,69),LU,4,1)
   bloque((a*168,-76,323),(49,132,49),OC,14)
   for z in [48,291]:pasador((a*169,-128,z),(0,-1,0),6,CO)
   codo([(a*78,0,329),(a*110,0,388),(a*211,0,399),(a*212,-18,220),(a*178,-28,210)],10,OC)
   for h in [98,164]:cable((a*156,-102,h),(a*201,-45,h+31),77,5,GO)
  for j in range(5):
   z=43+59*j
   bloque((0,-108,z-24),(312,18,10),GO,4,1)
   bloque((-6,-104,z),(78,15,37),AZ,7,1)
   display((-6,-113,z),71,30,12)
   for i in [-1,1]:bloque((i*144,-105,z),(8,20,23),TI,3,1)
  bloque((0,-16,349),(355,150,42),AZ,18,1)
  for a in [-1,1]:
   bloque((a*83,32,420),(158,46,110),AZ,16,1)
   bloque((a*83,5,420),(151,16,101),TI,12,1)
   display((a*83,-5,420),133,84,1 if a*s<0 else 5)
  for h in [22,267]:
   bloque((-s*289,81,h+35),(169,50,97),AZ,22,1)
   for j in range(3):
    bloque((-s*289,51,h+13+22*j),(121,12,9),OC if j==2 else TI,3,1)
  codo([(-s*205,11,451),(-s*302,11,457),(-s*304,11,198),(-s*180,11,178)],14,CO)
  cable((-s*211,19,412),(-s*355,21,412),125,7,GO)


grupo='Resonancia'
# Dos columnas de inducción. No invadir la cámara del taladro ni el contador.
for s in [-1,1]:
 with local((s*462,-549,0)):
  torno((0,0,0),Z,[(2,125),(10,136),(31,136),(48,128),(94,84),(99,77)],AZ,24)
  for h,r,b in [(21,138,TI),(42,135,OC),(71,110,CO),(91,92,LU),(478,106,OC),(500,96,AZ)]:
   aro((0,0,h),Z,r,11 if h!=500 else 31,b,24)
  for j in range(7):
   h=134+46*j
   aro((0,0,h+11),Z,107,9,CO,18)
   aro((0,0,h-14),Z,99,11,TI,18)
   tramo((0,0,h),Z,108,36+j*15,166+j*15,5,LU if j%3 else AM,16)
  for j in range(3):
   with local(yaw=120*j):
    for h in [60,462]:
     tapa((127,0,h),Z,19,45,GO,12)
     aro((127,0,h),Z,21,13,OC,12)
    linea((136,0,89),(136,0,438),6,CO)
    linea((143,0,271),(143,0,430),3.2,LU)
  tramo((0,0,118),Z,119,10,123,7,GO,16)
  cable((119,29,465),(47,126,465),98,5,AZ)
  cable((-117,24,460),(-34,126,460),69,4,OC)
  aro((0,0,537),Z,48,20,CO)
  aro((0,0,546),Z,44,11,LU)
 bloque((s*346,-618,329),(41,66,440),TI,17,1)
 bloque((s*341,-578,329),(24,24,367),AZ,8,1)
 for z in (201,458):
  bloque((s*339,-564,z),(13,10,71),LU,6,1)
 for z in (127,530):
  bloque((s*312,-590,z),(83,61,24),OC,9)
  pasador((s*324,-558,z),Y,8,BL)
 codo([(s*319,-600,95),(s*330,-575,40),(s*375,-529,13),(s*420,-502,11)],11,CO)
bloque((0,-622,536),(665,118,42),AZ,18,1)
bloque((0,-557,536),(456,24,22),TI,8,1)
bloque((0,-542,537),(212,9,11),LU,5,1)
bloque((0,-620,106),(694,56,39),AZ,14,1)
# Corona del botón de perforación. El pistón y el semáforo siguen siendo interactivos de Unreal.
with local((0,-467,0)):
 torno((0,0,0),Z,[(2,135),(9,147),(26,147),(37,127),(46,115),(79,101),(87,116)],AZ,32)
 for h,r,b in [(15,149,TI),(29,145,OC),(49,118,CO),(71,111,LU),(85,119,GO),(111,117,TI),(123,63,CO)]:
  aro((0,0,h),Z,r,8,b,32)
 for j in range(9):
  with local(yaw=40*j):
   with local((114,0,58),pitch=22):
    bloque((0,0,0),(19,22,54),TI,7,0)
    pasador((12,0,0),X,6,GO)
 for s in [-1,1]:
  bloque((s*151,0,110),(156,85,29),AZ,14)
  bloque((s*161,40,113),(126,17,19),OC,6,1)
  bloque((s*152,52,113),(79,7,7),AM,2)
  for j in range(5):
   x=s*(93+j*30)
   if j<3:
    bloque((x,-3,126),(24,39,8),TI,5)
    bloque((x,1,132),(18,24,7),BL if j==1 else AZ,3)
   else:
    seta((x,0,127),Z,14,AM if j==4 else BL)
  codo([(s*94,9,55),(s*153,22,46),(s*187,22,94)],9,GO)

# El ayudante de turno. Cabeza con visor abombado, casco reforzado y pinza saludando.
grupo='Vigia'
with local((272,-491,145)):
 torno((0,0,0),Z,[(-143,38),(-139,44),(-129,44),(-124,30),(-104,24),(-100,34),(-56,44),(-43,34),(-36,19)],AZ,24)
 aro((0,0,-131),Z,45,8,OC)
 for h in [-116,-107,-48]:aro((0,0,h),Z,31,7,CO)
 bloque((0,27,-77),(59,35,52),BL,18,1,curva=True)
 with local((0,46,-77),180):
  bloque((0,0,0),(48,8,39),AZ,12,1,curva=True)
  display((0,-5,0),32,32,11)
 torno((0,0,0),Z,[(-47,26),(-39,43),(-22,56),(11,58),(31,56),(47,41)],BL,32)
 aro((0,0,-24),Z,56,8,TI)
 bloque((0,41,2),(105,52,50),AZ,23,1,4,True)
 bloque((0,60,3),(96,23,44),GO,19,1,4,True)
 for s in [-1,0,1]:
  bloque((s*30,72,6 if s else 1),(11 if s else 14,8,23 if s else 7),LU,4,1,2,True)
 for s in [-1,1]:
  tapa((s*55,0,1),X,21,18,TI)
  tapa((s*65,0,1),X,15,13,OC)
  tapa((s*72,0,1),X,8,6,GO)
  bloque((s*32,72,-9),(11,6,3),AM,1,1)
 # Brim, carcasa y linterna.
 torno((0,0,0),Z,[(23,48),(24,75),(27,80),(32,79),(38,64),(48,59),(64,51),(74,39),(79,24),(80,.6)],OC,32)
 aro((0,0,26),Z,81,6,AZ,32)
 aro((0,0,44),Z,63,8,CO,32)
 aro((0,0,48),Z,61,4,BL,32)
 codo([(0,-52,47),(0,-30,79),(0,22,84),(0,52,61)],7,OC)
 tapa((0,59,57),Y,21,26,AZ)
 aro((0,73,57),Y,20,7,TI)
 tapa((0,77,57),Y,14,9,AM)
 codo([(50,-9,5),(82,-9,5),(92,-6,76),(97,-4,109)],3,GO)
 tapa((97,-4,108),Z,6,14,LU)
 for a,b,c in [((39,5,-66),(85,44,-79),(102,50,-24)),((-32,-4,-65),(-42,49,-75),(-73,71,-53))]:
  for p in [a,b,c]:
   tapa(p,Y,14,24,GO,14)
   tapa(V(p)+V((0,13,0)),Y,10,9,OC,12)
  for p,q in [(a,b),(b,c)]:
   eje=V(q)-V(p)
   tapa((V(p)+V(q))*.5,eje,9,eje.length,TI,12)
   aro((V(p)+V(q))*.5,eje,11,eje.length*.44,CO,12)
  with local(c,pitch=21 if a[0]>0 else 57):
   for s in [-1,1]:
    codo([(0,0,6),(16*s,0,21),(11*s,0,33)],5,BL)

for parte,datos in sectores.items():
 crear('Lectura' if parte=='Senales' else 'Astillero',parte,*datos)

(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Faro.blend'),compress=True)
print('FARO_OK',sum(a['tris'] for a in assets.values()))
