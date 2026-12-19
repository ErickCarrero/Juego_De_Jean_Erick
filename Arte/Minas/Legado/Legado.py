"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,bmesh,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau
from mathutils import Vector as V,noise
D=Path(__file__).resolve().parent
if (D/'Legado.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
if (D/'Legado.blend').exists():
 import shutil,datetime
 respaldo=D.parents[2]/'Saved'/'RespaldoLegado'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
 respaldo.mkdir(parents=True,exist_ok=False)
 shutil.copy2(D/'Legado.blend',respaldo/'Legado.blend')
 assert (respaldo/'Legado.blend').stat().st_size==(D/'Legado.blend').stat().st_size
 print('Respaldo del editable:',respaldo)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag,parte=None):
 name='SM_M_V9'+(parte or tag);o.name=name
 m=o.data
 if tag=='Maquina' and 'M_V9_Maquina' in bpy.data.materials:
  m.materials.append(bpy.data.materials['M_V9_Maquina'])
 else:
  asignar(m,tag)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
def asignar(m,tag):
 mat=bpy.data.materials.new('M_V9_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_V9_'+tag+'_'+key)
  if not im:continue
  tex=nt.nodes.new('ShaderNodeTexImage');tex.image=im;tex.location=(-810,460-340*j)
  if key=='ORM':
   sep=nt.nodes.new('ShaderNodeSeparateColor');sep.location=(-420,-540);nt.links.new(tex.outputs[0],sep.inputs[0]);nt.links.new(sep.outputs[1],sh.inputs['Roughness']);nt.links.new(sep.outputs[2],sh.inputs['Metallic'])
  elif key=='Normal':
   nm=nt.nodes.new('ShaderNodeNormalMap');nm.location=(-420,-245);nt.links.new(tex.outputs[0],nm.inputs[1]);nt.links.new(nm.outputs[0],sh.inputs['Normal'])
  elif key=='Color':nt.links.new(tex.outputs[0],sh.inputs[0])
  else:
   nt.links.new(tex.outputs[0],sh.inputs['Emission Color']);sh.inputs['Emission Strength'].default_value=1.8
 if tag not in ('Distrito','Torre'):
  m.materials.clear();m.materials.append(mat)
# Sectores compactos para que Unreal descarte las partes ocultas del equipo.
sectores={}
def sector(p):
 x,y,z=p
 if x<3140:return 'Maquina' if y<2150 else 'Casetas'
 if y<-5400:
  return 'Bomba' if x<8800 else ('Reserva' if x<12450 else 'Ventilacion')
 if x>12950 and abs(y)<1130:return 'Retorno'
 if 5760<x<10300 and -2200<y<2610 and z>-1700:return 'Motor'
 if z<-3140:return 'Fondo'
 return 'Norte' if y>0 else 'Sur'
def surf(rows,band=None,closed=True,soft=True):
 tag=sector(rows[len(rows)//2][0]);pts,pol,coords,smooth=sectores.setdefault(tag,([],[],[],[]))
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

# Cortar por acabado del atlas de Minas.blend. Una cara original tiene un único destino.
from math import hypot
def pieza(m,ids):
 o=bpy.data.objects.new('Tramo',m.copy());sc.collection.objects.link(o)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bm=bmesh.new();bm.from_mesh(o.data)
 bmesh.ops.delete(bm,geom=[p for p in bm.faces if p.index not in ids],context='FACES')
 bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
 bm.to_mesh(o.data);bm.free()
 return o
def preparar(o,tag):
 m=o.data;bm=bmesh.new();bm.from_mesh(m)
 # Fijar el contorno junto a túneles, a la playa y a la vía del socavón.
 piedra=tag!='Cubierta'
 if piedra:
  def cerca(e):return tag=='Estria' or all(-11300<v.co.x<5100 and abs(v.co.y)<6550 for v in e.verts)
  grandes=[edge for edge in bm.edges if edge.calc_length()>390 and cerca(edge)]
  bmesh.ops.subdivide_edges(bm,edges=grandes,cuts=2,use_grid_fill=True)
  bmesh.ops.triangulate(bm,faces=list(bm.faces))
  bmesh.ops.subdivide_edges(bm,edges=[e for e in bm.edges if e.calc_length()>348 and cerca(e)],cuts=1,use_grid_fill=True)
  interiores=[v for v in bm.verts if not v.is_boundary and ((v.co.z>125 and abs(v.co.y)<6750 and -11500<v.co.x<5450) or tag=='Estria')]
  for _ in range(2):bmesh.ops.smooth_vert(bm,verts=interiores,factor=.29,use_axis_x=True,use_axis_y=True,use_axis_z=True)
  bm.normal_update()
  for v in interiores:
   x,y,z=v.co
   q=V((x,y,z*2.48))
   alt=noise.noise(.00145*q)*103+noise.noise(q*.0057)*36+noise.noise(q*.0117)*16
   distancia=hypot(x-8450,y)
   if tag=='Estria' and distancia<5340:alt*=.14
   if tag=='Cantera' and z<600:alt*=.24
   v.co+=v.normal*alt
  bmesh.ops.triangulate(bm,faces=list(bm.faces))
  bm.normal_update()
  finas=[p for p in bm.faces if 2*p.calc_area()<.10*max(e.calc_length() for e in p.edges)]
  bmesh.ops.delete(bm,geom=finas,context='FACES')
  print(tag,'submilimétricas',len(finas))
  for f in bm.faces:f.smooth=True
  for e in bm.edges:e.smooth=e.calc_face_angle(3.14)<1.17
 layer=bm.loops.layers.uv.active
 for f in bm.faces:
  ax=max(range(3),key=lambda i:abs(f.normal[i]))
  for l in f.loops:
   x,y,z=l.vert.co
   s,t=[(y,z),(x,z),(x,y)][ax]
   if piedra:
    # Las vetas conservan su altura en las esquinas y se quiebran por fallas grandes.
    w=noise.noise(V((x,y,z))*.00048)
    l[layer].uv=((s+185*w)/1860,(t+204*w+.063*x-.074*y)/1530)
   else:l[layer].uv=(s/246,t/246)
 bm.to_mesh(m);bm.free();m.update()
 if piedra:
  # Un borde cóncavo puede cancelar la tangente suavizada entre dos planos de proyección.
  m.calc_tangents()
  fallos=[p for p in m.polygons if any(m.loops[j].tangent.length<.98 for j in p.loop_indices)]
  m.free_tangents()
  for p in fallos:p.use_smooth=False
  m.update()
 return m
def conservar(o):
 # Los cortes del antiguo túnel y algunos reflejos del cielo comparten UV en aristas verticales.
 m=o.data;bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bm.normal_update()
 # El recorte del socavón dejó triángulos de menos de un milímetro de altura.
 finas=[p for p in bm.faces if 2*p.calc_area()<.10*max(e.calc_length() for e in p.edges)]
 bmesh.ops.delete(bm,geom=finas,context='FACES')
 print('Esquirlas submilimétricas',len(finas))
 uv=bm.loops.layers.uv.active
 n=0
 for p in bm.faces:
  a,b,c=(l[uv].uv for l in p.loops)
  if abs((b-a).cross(c-a))>1e-7:continue
  centro=(a+b+c)/3
  ax=max(range(3),key=lambda i:abs(p.normal[i]))
  for l in p.loops:
   x,y,z=(l.vert.co-p.calc_center_median())
   s,t=[(y,z),(x,z),(x,y)][ax]
   l[uv].uv=centro+V((s,t))*(.004/max(1,max(e.calc_length() for e in p.edges)))
  n+=1
 print('UV corregidas',n)
 bm.to_mesh(m);bm.free();m.update();return o
def reparto():
 with bpy.data.libraries.load(str(D.parent/'Minas.blend')) as (a,b):b.objects=['SM_M_Pozo','SM_M_Colonia','SM_M_Explanada']
 ref=json.loads((D.parent/'Mallas.json').read_text())
 for base in b.objects:
  m=base.data;m.calc_loop_triangles()
  assert len(m.loop_triangles)==ref[base.name]['tris']
  if base.name.endswith('Explanada'):
   patio=pieza(m,set(range(len(m.polygons))));export(patio,'Patio')
   continue
  pozo=base.name.endswith('Pozo')
  layer=m.uv_layers.active.data
  roca=set();acero=set();resto=set()
  for p in m.polygons:
   u,v=layer[p.loop_start].uv
   c=int(u*8)%8+8*(int((1-v)*8)%2)
   x,y,z=p.center
   if pozo:
    radio=hypot(x-8450,y)
    if (c in (0,1,12,14,15) and (radio>5080 or z>4670) and p.area>120000 and not (radio>6200 and z<1000 and z>-3450 and p.area<4800000)) or (c==2 and z>5600):
     roca.add(p.index)
    elif c in (5,2,4,6) and p.area>33000 and abs(p.normal.z)>.82 and z>-8600:acero.add(p.index)
    else:resto.add(p.index)
   elif (c in (0,12,13,14) and p.area>34000) or (x>1400 and z>3600 and c==0):
    roca.add(p.index)
   else:resto.add(p.index)
  assert len(roca)+len(acero)+len(resto)==len(m.polygons)
  export(conservar(pieza(m,resto)),'Torre' if pozo else 'Distrito')
  if acero:
   o=pieza(m,acero);preparar(o,'Cubierta');export(o,'Cubierta')
  tag='Estria' if pozo else 'Cantera'
  o=pieza(m,roca);preparar(o,tag);export(o,tag)
reparto()

# Las bases locales permiten inclinar la pieza completa sin estirar su sección circular.
from contextlib import contextmanager
from mathutils import Matrix
matriz=Matrix.Identity(4)
@contextmanager
def local(p,giro=0,esc=(1,1,1)):
 global matriz
 anterior=matriz
 matriz=matriz@Matrix.Translation(V(p))@Matrix.Rotation(giro,4,'Z')@Matrix.Diagonal((*esc,1))
 try:yield
 finally:matriz=anterior
def tubo(camino,r,metal,n=9,soft=True):
 tallo([matriz@V(p) for p in camino],[r*matriz.to_scale().y]*len(camino),metal,n,0,soft)
def torno(p,eje,perfil,banda,n=20,soft=True):
 a=V(eje).normalized();u=a.orthogonal().normalized();v=a.cross(u)
 anillo=[u*cos(j*tau/n)+v*sin(j*tau/n) for j in range(n)]
 surf([[matriz@(V(p)+a*x+w*r) for w in anillo] for x,r in perfil],banda,soft=soft)
def aro(p,eje,r,h,banda,n=20):
 if n<=16:
  torno(p,eje,[(-h*.5,.79*r),(-h*.32,r),(h*.32,r),(h*.5,.79*r)],banda,min(9,n));return
 t=min(h*.24,r*.071);d=h*.5
 torno(p,eje,[(-d,r*.758),(-d,r-t),(-d+t,r),(d-t,r),(d,r-t),(d,r*.758)],banda,n)
def tapa(p,eje,r,h,banda,n=16):
 d=h/2;t=min(h*.32,r*.12)
 torno(p,eje,[(-d,r*.009),(-d,r-t),(-d+t,r),(d-t,r),(d,r-t),(d,r*.009)],banda,n)
def cable(a,b,h,r,c,n=8):
 a,b=V(a),V(b)
 tubo([a.lerp(b,t/n)-V((0,0,h*4*(t/n)*(1-t/n))) for t in range(n+1)],r,c,6)
def manguera(p,r,c):
 puntos=[V(p[0])]
 for a,b,d in zip(p,p[1:],p[2:]):
  a,b,d=V(a),V(b),V(d)
  s=b.lerp(a,.32);t=b.lerp(d,.32)
  for j in range(5):
   f=j*.25;puntos.append(s.lerp(b,f).lerp(b.lerp(t,f),f))
 puntos.append(V(p[-1]));tubo(puntos,r,c,12)
def ventilador(p,radio,tono,aspas=9):
 # El frente mira a -X. Álabes combados, llanta, aro luminoso hundido y buje cautivo.
 with local(p,0,(radio,)*3):
  torno((0,0,0),(1,0,0),[(.78,1),(.22,1.08),(.04,1.08),(-.03,1.01),(-.04,.91),(.04,.86),(.24,.83),(.26,.002)],0,40)
  aro((0,0,0),(1,0,0),1.032,.095,1,40)
  aro((-.05,0,0),(1,0,0),.95,.064,3,40)
  aro((-.072,0,0),(1,0,0),.785,.025,tono,40)
  for j in range(aspas):
   filas=[]
   for k in range(6):
    t=k/5;r=.171+.627*t
    fila=[]
    for i in (0,.06,.5,.95,1):
     a=tau*(j+.89*i)/aspas+.64*t**1.8-.16*t
     x=.058+.091*i-.08*sin(i*pi)+.024*t
     fila.append(matriz@V((x,r*cos(a),r*sin(a))))
    filas.append(fila)
   surf(filas,3,False)
  torno((0,0,0),(1,0,0),[(-.23,.002),(-.22,.091),(-.185,.17),(-.13,.21),(.21,.22)],2,20)
  aro((-.132,0,0),(1,0,0),.229,.065,0)
  for j in range(8):
   a=j*pi*.25
   tubo([(-.125,.22*sin(a),.22*cos(a)),(-.102,.808*sin(a),.808*cos(a))],.012,0,5)
   tapa((-.11,.962*sin(a),.962*cos(a)),(1,0,0),.041,.092,3,6)
def veta(p,h):
 with local(p,U(0,tau)):
  for j in range(5):
   a=j*tau/7;r=U(.083,.149)*h;z=h*U(.34,.78) if j else h
   punto=V((.16*h*cos(a),.16*h*sin(a),0)) if j else V((0,0,0))
   eje=V((.63*cos(a),.63*sin(a),1)) if j else V((.05,.15,1))
   torno(punto,eje,[(-.22*h,r*.82),(.15*z,r),(.79*z,r*.75),(z,.54)],6,5,False)
def rotulo(p,radio):
 # Insignia de la concesión, en esmalte. Dos estratos de roca cruzan el nueve.
 with local(p,0,(radio,)*3):
  torno((0,0,0),(1,0,0),[(.38,.006),(.39,.89),(.29,1),(.05,1),(-.04,.90),(-.04,.01)],0,32)
  aro((-.057,0,0),(1,0,0),.996,.124,2,32)
  aro((-.119,0,0),(1,0,0),.844,.036,1,32)
  tubo([(-.17,.025+.342*cos(j*tau/26),.224+.342*sin(j*tau/26)) for j in range(27)],.076,4)
  tubo([(-.175,.358,.231),(-.175,.321,-.009),(-.175,.13,-.345),(-.175,-.127,-.601)],.076,4)
  for s in [-1,1]:
   for j in range(3):tubo([(.228,s*.86,.218-j*.22),(.228,s*(1.95-.22*j),.218-j*.22)],.052,2 if j else 4)

# Portón y alojamientos. Reservar paso y visibilidad desde la rampa.
rotulo((1410,0,1512),246)
for s in (-1,1):
 ventilador((1800,1540*s,612),350,4)
 for j in range(2):
  y=(1190+112*j)*s
  manguera([(1860,y,0),(1772,y,1204),(1654,y,1394+j*153),(1550,y*.66,1444+j*153),(1550,0,1444+j*153)],46 if j==0 else 29,3 if j==0 else 1)
  for h in (127,578,1000):aro((1860-.073*h,y,h),(0,0,1),56 if not j else 39,48,2,12)
  manguera([(1780,s*(2045+145*j),-19),(1780,s*(2045+145*j),1150),(1700,s*(2012+125*j),1320),(1688,s*1390,1320),(1940,s*1390,1320)],64 if not j else 44,0 if j else 3)
  for h in (124,302,901,1107):aro((1780,s*(2045+145*j),h),(0,0,1),78 if not j else 54,44,1,16)
  cable((1444,s*1472,1831),(1357,s*192,1690),104+99*j,10,0)
 for h in (88,365,741):
  aro((1543,995*s,h),(1,0,0),48,31,0,10)
  tapa((1530,995*s,h),(1,0,0),31,32,3,6)
 cable((1693,1900*s,1900),(1693,1050*s,1880),144,10,0)
 # Conductos del túnel de entrada y sus abrazaderas.
 for x0,z0 in [(2200,0),(13320,-3000)]:
  for j in range(2):
   y=s*(669-126*j);z=z0+702+83*j
   tubo([(x0,y,z),(x0+1380,y,z)],44-j*16,3-j,12)
   for x in [x0,x0+1380]:tapa((x,y,z),(1,0,0),49-j*16,32,0,12)
   for x in range(85,1360,394):
    aro((x0+x,y,z),(1,0,0),52-j*14,46,0,12)
    tubo([(x0+x,y,z+17),(x0+x,y,z0+991)],11,0,6)
   for x in range(200,1300,394):aro((x0+x,y,z),(1,0,0),46-j*16,11,4,12)
  for x in range(70,1380,395):
   aro((x0+x,s*770,z0+356),(0,1,0),71,50,1,18)
   tapa((x0+x,s*741,z0+356),(0,1,0),48,32,4,18)
def cabina(p,yaw,j):
 with local(p,yaw):
  manguera([(-502,-289,67),(-499,-289,450),(-442,-285,515),(448,-285,515),(491,-281,435),(491,-281,98)],21,3 if j%2 else 1)
  for i in range(2):cable((-474,-303,468),(474,-303,481),44+28*i,5,0)
  # Extractores de servicio con rejillas y desagüe.
  with local((244,-102,573),pi/2):
   ventilador((0,0,0),63,5 if j%3 else 4,6)
  tubo([(-341,41,536),(-341,41,755+48*(j%3))],38,0)
  for h in (537,716+48*(j%3)):aro((-341,41,h),(0,0,1),45,38,1,10)
  if j%3!=1:
   # Toldo con lona tensionada, dobladillo y festones desiguales.
   x0=-371 if j%2 else -55
   for k in range(5):
    rows=[]
    for t in [0,.23,.65,1,1.04,1.061]:
     row=[]
     for i in range(6):
      x=x0+79*(k+i/5)
      z=432-65*t-8*sin(t*3.14)+6*sin(i*.62)-max(0,t-1)*318
      row.append(matriz@V((x,-257-165*min(t,1),z)))
     rows.append(row)
    surf(rows,7 if k%2 else (1 if j%3 else 2),False)
   for x in (x0,x0+393):tubo([(x,-254,426),(x,-421,359),(x,-254,292)],6,0,6)
for i in range(6):
 x=-3910+i*1030
 cabina((x,3550,810+i*154),-.75049,i)
 if i>1:cabina((x,3860,1740+i*151),-.59341,i+2)
 if i:cable((x-1030,3491,1270+(i-1)*154),(x,3491,1270+i*154),181,7,0)
for i in range(4):
 cabina((2290,-1380+i*1000,2020),-pi/2,i)
 if i>0:cabina((2830,-1230+i*1000,2790),-pi/2,i+3)
# Cables de alimentación recogidos en la aguja de la excavadora.
with local((540,-1740,0),-27*pi/180):
 for side in (-1,1):
  for k in range(-2,3):
   a=(side*537,k*230,160)
   aro(a,(1,0,0),94,23,0,12);tapa((side*548,k*230,160),(1,0,0),44,41,2,8)
  manguera([(side*478,-602,387),(side*510,-568,891),(side*520,556,891),(side*488,602,416)],34,3)
  for y in (-420,-306,313,433):
   aro((side*520,y,891),(0,1,0),43,57,2,12)
# Afloramientos en los márgenes de la colonia, sin interceptar el corredor de vuelo.
for i in range(13):
 x=-8000+i*736
 for s in [-1,1]:
  if i%4==1 or (x<-5900 and s<0):continue
  veta((x,s*4345,108),U(185,496))

def radio(k,r,z):
 a=k*pi/12
 return V((8450-r*cos(a),-r*sin(a),z))
# Verificar alturas frente a las vías 1740, 3620 y los tres anillos profundos.
for k,h,r in [(4.9,2610,622),(8.55,905,515),(13.5,2380,485),(16.76,478,731),(20.14,-1514,706),(5.15,-3020,457),(11.83,-5130,489),(19.3,-6520,506)]:
 with local(radio(k,5385,h),pi+k*pi/12):
  ventilador((0,0,0),r,5 if h<0 else 4,11 if r>570 else 8)
  for s in (-1,1):
   manguera([(881,s*r*.41,-r*1.4),(84,s*r*.86,-r*1.54),(61,s*r*1.14,-r),(60,s*r*1.14,r),(120,s*r*.91,r*1.37),(912,s*r*.57,r*1.5)],.102*r,1)
   for i in [-1,0,1]:aro((60,s*r*1.14,r*i*.73),(0,0,1),r*.136,r*.14,2,12)
for k in (3.43,6.46,9.24,11.1,13.64,15.85,18.91,21.2):
 with local(radio(k,5300,0),pi+k*pi/12):
  for j in range(3):
   y=184*j-184
   r=[61,89,44][j]
   manguera([(1184,y,-9050),(0,y,-8650),(0,y,4940),(410,y,5600),(1242,y,5830)],r,[3,1,0][j])
   for h in range(-7900,5050,881):
    aro((0,y,h),(0,0,1),r+12,57,0,10)
    aro((0,y,h+43),(0,0,1),r+5,22,2 if h>0 else 3,10)
    if j==1:
     tubo([(50,y,h),(880,y,h)],55,0,6)
     aro((0,y,h+86),(0,0,1),r+5,26,5 if h<0 else 4,14)
# Correas combadas en las ménsulas, con espacio libre en los descansos.
for z in (1740,3620):
 for i in range(3,19):
  for j in range(2):
   cable(radio(i,4684,z-112-j*45),radio(i+1,4684,z-112-j*45),U(137,243),12-j*3,0 if j else 1)
  for t in (.06,.94):
   tubo([radio(i+t,4638,z-120),radio(i+t+.054,4638,z-120)],16,4,7)
 for i in range(9):
  y=-4500+i*1000
  for x in (10471,10729):
   cable((x,y,z-140),(x,y+1000,z-140),204,16,1)
  for s in (-1,1):
   if z==3620 and i==3 and s<0:continue
   for dy in range(0,1000,200):
    if abs(y+dy+100)>4190:continue
    aro((10600+s*137,y+dy,z+48),(0,0,1),11,41,1,8)
    if not dy%400:aro((10600+s*137,y+dy,z+74),(0,0,1),10,9,4,8)
for k in (3.1,4.4,6.8,8.6,10.2,11.4,12.9,14,15.7,17.3,19.1,20.9):
 for z in (4800,-4830,-6850):
  with local(radio(k,5560,z+U(-384,350)),k*pi/12):
   veta((0,0,0),U(365,921))
   for j in [-1,1]:veta((0,j*351,-15),U(232,445))
# El biomineral coloniza los labios del segundo y tercer ramal.
for i in (5,8,10):
 z=-300*(i-1)
 with local(radio(i+.035*12/pi,5270,z),pi+i*pi/12+.035):
  for s in [-1,1]:
   tubo([(-68,s*342,13),(-68,s*342,470),(-68,s*266,578),(-68,0,578)],29,3,10)
   for h in (50,389):
    aro((-68,342*s,h),(0,0,1),39,63,0,10)
    aro((-68,342*s,h+42),(0,0,1),32,16,2,10)
   veta((-55,s*397,0),222 if i==5 else 389)
   for j in range(3):
    cable((0,s*198,473),(1170,s*198,470),50+j*19,7,0 if j else 3)
  for j in range([5,8,10].index(i)+1):
   y=88*(j-[5,8,10].index(i)*.5)
   tapa((-95,y,584),(1,0,0),33,31,0,10)
   tapa((-114,y,584),(1,0,0),24,14,4 if i==5 else 5,10)

  # Sala de bombeo, separador y ventilación comparten el circuito de refrigeración.
  with local((660,0,0),0,(.45,.8,.8)) if i==10 else local((0,0,0)):
   ventilador((4050,0,965),321,5 if i==8 else 4)
   for s in (-1,1):
    manguera([(4129,0,1280),(4060,827*s,1280),(4020,956*s,1160),(4020,956*s,600),(4030,761*s,520)],46,3)
    for x in (1340,2025,2710,3395,4080):
     for h in (871,998):
      aro((x,s*995,h),(1,0,0),69,67,2,12)
     if x>1500:
      for j in range(2):cable((x-685,971*s,797-j*62),(x,971*s,797-j*62),123+56*j,13,0)
    if i==5:
     for h in (122,309,394,552,973):aro((2650,224*s,h),(0,0,1),142 if h<414 else 72,28,0)
     aro((2650,224*s,335),(0,0,1),141,16,5)
     for j in range(8):
      a=tau*j/8
      tubo([(2650+138*cos(a),224*s+138*sin(a),92),(2650+138*cos(a),224*s+138*sin(a),422)],9,2,7)
     tapa((2502,224*s,241),(1,0,0),78,49,0)
     tapa((2473,224*s,241),(1,0,0),61,24,7)
     tubo([(2458,224*s,241),(2458,224*s+35*s,266)],7,1,8)
     manguera([(2650,224*s,766),(2650,768*s,766),(2650,777*s,1215),(2650,1123*s,1260)],40,1)
    elif i==8:
     for j in range(3):veta((3110-270*j,1044*s,20),U(243,378))
    else:veta((4094,771*s,541),419)

# Cárter fijo del cabrestante. La barrena móvil mantiene su pivote y su animación.
with local((8860,1230,-1290)):
 matriz=matriz@Matrix.Rotation(13*pi/180,4,'Y')@Matrix.Rotation(-11*pi/180,4,'X')
 for z,r,mat in [(55,972,0),(528,992,1),(680,941,3),(932,941,3),(1078,964,0),(1688,967,0),(2320,840,1),(2450,844,3),(2510,746,0),(3240,734,1),(3420,712,0),(3601,721,2)]:
  aro((0,0,z),(0,0,1),r,68,mat,48)
 for z,r in [(55,977),(1678,973),(2435,852),(3420,719)]:
  aro((0,0,z),(0,0,1),r,14,4,48)
 # Cabeza del motor con volantes concéntricos, pernos y patines radiales.
 for r,h,tono in [(642,3650,0),(525,3654,3),(401,3666,2),(314,3695,0),(259,3712,3),(188,3736,5),(158,3755,0)]:
  tapa((0,0,h),(0,0,1),r,82,tono,32)
 for j in range(16):
  with local((0,0,0),j*pi/8):
   tapa((582,0,3700),(0,0,1),32,24,2,6)
   manguera([(192,0,3741),(405,0,3802),(768,0,3730),(785,0,3440),(712,0,3240)],27,3 if j%2 else 1)
   if j%4!=0:
    manguera([(718,0,3178),(784,0,2912),(794,0,2690),(894,0,2268),(851,0,1784)],46,0 if j%2 else 3)
    for h in (2784,2873,2982):aro((788,0,h),(0,0,1),59,43,2,10)
    for h in (210,1582,2528):
     tapa((1000 if h<500 else 967 if h<2400 else 720,0,h),(1,0,0),44,62,3,8)
   else:
    for s in (-1,1):
     tapa((1052,s*193,1460),(0,1,0),108,41,2,12)
     tapa((1052,s*218,1460),(0,1,0),61,32,0,8)
# Circuitos de fuerza a lo largo del techo y cierre mecánico del pulsador.
with local((8330,-1250,3620)):
 for lado in (-1,1):
  for z in (94,420):
   tubo([(lado*1224,-785,z),(lado*1080,-785,z)],26,1)
  for y in (-436,451):
   tubo([(0,y,534),(lado*1274,y,534)],24,0,12)
   for i in range(3):
    x=lado*(132+430*i)
    aro((x,y,534),(1,0,0),31,38,3,10)
  for i in range(3):
   x=lado*(215+i*430)
   cable((x-205,428,534),(x+205,428,534),48,8,1)
   cable((x-205,-445,534),(x+205,-445,534),28,6,0)
  manguera([(lado*385,-627,24),(lado*385,-626,531),(lado*334,-602,560),(0,-602,560)],18,3)
  for h in (192,471):aro((lado*385,-626,h),(0,0,1),23,26,2,9)
  for y in [-256,256]:
   for z in (70,398):aro((lado*1274,y,z),(0,0,1),26,28,0,12)
  for y in [-520,532]:
   with local((lado*1326,y,346),pi if lado>0 else 0):
    ventilador((0,0,0),144,5,6)
 for z,r,b in [(93,118,0),(108,104,2),(119,92,3),(124,89,5)]:
  aro((0,-467,z),(0,0,1),r,13,b,32)
 for a in range(12):
  t=a*pi/6
  tapa((101*cos(t),-467+101*sin(t),119),(0,0,1),5,9,0,6)

# Vegetación de secano. Hojas acanaladas y espigas enrolladas hacia la luz.
def penacho(p,h,frio):
 with local(p,U(0,tau)):
  for j in range(12):
   a=j*2.39996
   lado=V((-sin(a),cos(a),0));u=V((cos(a),sin(a),0));v=V((0,0,1))
   r=U(.44,.95)*h;alto=h*U(.7,1.42);curva=j*.077
   filas=[]
   for t in (0,.26,.54,.77,.91,1):
    centro=u*(r*t*(.19+curva))+v*(alto*(t-.79*curva*t*t*t)) + lado*(.133*r*t*t)
    ancho=(.012+.141*sin(t*pi)**.65)*r
    fila=[]
    for k in (-1,0,1):
     fila.append(matriz@(centro+lado*k*ancho+v*.51*ancho*abs(k)))
    filas.append(fila)
   surf(filas,5 if frio and j<3 else 6 if frio else 2 if j%4==2 else 1 if j%4==0 else 3,False)
  for j in range(3):
   a=j*2.4;u=V((cos(a),sin(a),0))
   alto=h*U(.86,1.33)
   punta=u*.27*h+V((0,0,alto))
   tubo([V((0,0,0)),V((0,0,alto*.55)),punta],h*.021,0,5)
   torno(punta,u*.21+V((0,0,1)),[(0,.03*h),(.1*h,.084*h),(.22*h,.067*h),(.31*h,.007*h)],5 if frio else 4,7)
for x,y,h in [(-3620,-730,76),(-1740,1820,105),(-2650,-1380,112),(-6650,1990,95),(-4890,1600,85),(-5420,3100,92),(-3880,-2000,99),(1210,1630,128),(-7930,-1850,88),(-1900,1430,72),(1420,-951,90),(-730,-2170,132),(-733,2690,122)]:
 for i in range(3):penacho((x+135*i-115,y+U(-73,73),-17),h*U(.67,1.19),False)
for x,y,z in [(3444,-705,3),(3440,771,3),(12625,885,-3000),(13055,734,-3000),(14129,-806,-3000)]:
 penacho((x,y,z-8),120,True)
# Arneses de roca y respiraderos de las casetas levantadas sobre pilotes.
for x in [-3920,-2830,-1740,-685,392,1364]:
 h=718+(x+3920)*.151
 for j in range(2):
  tubo([(x+124*j,2880,-41),(x+124*j,2880,h-140),(x+124*j,3050,h+75)],31 if j else 44,3 if j else 1,10)
  for f in (.19,.57,.84):
   aro((x+124*j,2880,(h-140)*f),(0,0,1),38 if j else 54,29,2,10)
 if x<1200:
  for j in range(2):cable((x+83,2880,h-182),(x+1102,2880,h-26),158+j*81,11,0)
 penacho((x,2762,-6),127,False)
finish('Maquina')
bpy.data.orphans_purge(do_recursive=True)
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Legado.blend'),compress=True)
print('LEGADO_OK',sum(a['tris'] for a in assets.values()))
