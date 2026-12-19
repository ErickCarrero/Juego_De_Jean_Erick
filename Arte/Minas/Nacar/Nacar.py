"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,bmesh,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau,exp,radians
from mathutils import Matrix
from mathutils import Vector as V,noise
D=Path(__file__).resolve().parent
if (D/'Nacar.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
if (D/'Nacar.blend').exists():
 import shutil,datetime
 respaldo=D.parents[2]/'Saved'/'RespaldoNacar'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
 respaldo.mkdir(parents=True,exist_ok=False)
 shutil.copy2(D/'Nacar.blend',respaldo/'Nacar.blend')
 assert (respaldo/'Nacar.blend').stat().st_size==(D/'Nacar.blend').stat().st_size
 print('Respaldo del editable:',respaldo)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag,parte=None):
 name='SM_M_NC'+(parte or tag);o.name=name
 m=o.data
 if tag=='Nido':pass
 elif 'M_NC_'+tag in bpy.data.materials:
  m.materials.clear();m.materials.append(bpy.data.materials['M_NC_'+tag])
 else:asignar(m,tag)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
def asignar(m,tag):
 mat=bpy.data.materials.new('M_NC_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_NC_'+tag+'_'+key)
  if not im:continue
  tex=nt.nodes.new('ShaderNodeTexImage');tex.image=im;tex.location=(-810,460-340*j)
  if key=='ORM':
   sep=nt.nodes.new('ShaderNodeSeparateColor');sep.location=(-420,-540);nt.links.new(tex.outputs[0],sep.inputs[0]);nt.links.new(sep.outputs[1],sh.inputs['Roughness']);nt.links.new(sep.outputs[2],sh.inputs['Metallic'])
  elif key=='Normal':
   nm=nt.nodes.new('ShaderNodeNormalMap');nm.location=(-420,-245);nt.links.new(tex.outputs[0],nm.inputs[1]);nt.links.new(nm.outputs[0],sh.inputs['Normal'])
  elif key=='Color':nt.links.new(tex.outputs[0],sh.inputs[0])
  else:
   if tag=='Velo':
    em=nt.nodes.new('ShaderNodeEmission');em.inputs[1].default_value=.41
    add=nt.nodes.new('ShaderNodeAddShader')
    tr=nt.nodes.new('ShaderNodeBsdfTransparent')
    nt.links.new(tex.outputs[0],em.inputs[0]);nt.links.new(tr.outputs[0],add.inputs[0])
    nt.links.new(em.outputs[0],add.inputs[1]);nt.links.new(add.outputs[0],nt.nodes.get('Material Output').inputs[0])
    continue
   nt.links.new(tex.outputs[0],sh.inputs['Emission Color']);sh.inputs['Emission Strength'].default_value=1.8
 m.materials.clear();m.materials.append(mat)
# Sectores compactos para que Unreal descarte las partes ocultas del equipo.
sectores={}
parteActual='Marfil'
def surf(rows,band=None,closed=True,soft=True):
 tag=parteActual;pts,pol,coords,smooth=sectores.setdefault(tag,([],[],[],[]))
 start=len(pts);w=len(rows[0]);h=len(rows)
 for row in rows:
  pts.extend((x,-y,z-700) for x,y,z in row)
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
 if parte=='Leviatan':
  esculpir(o)
  export(o,'Marfil',parte)
 else:export(o,tag,parte)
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
 if parteActual=='Leviatan':
  for idx in (0,-1):
   p=path[idx]
   ring=[p+(v-p)*.034 for v in rows[idx]]
   if idx:rows.append(ring)
   else:rows.insert(0,ring)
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

def relieve(o,piso):
 m=o.data
 if piso:
  # Misma diagonal de cada losa que en Minas.blend. Una triangulación
  # distinta de un cuadrilátero alabeado desplaza su altura visible.
  m.calc_loop_triangles()
  puntos=[v.co.copy() for v in m.vertices]
  caras=[list(t.vertices) for t in m.loop_triangles]
  m=bpy.data.meshes.new('Laja')
  m.from_pydata(puntos,[],caras);m.uv_layers.new();m.update()
  o.data=m
 bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 if not piso:
  # Conservar las orillas, las repisas y el borde de la boca exactamente donde estaban.
  for lim in [970,556,375]:
   e=[e for e in bm.edges if e.calc_length()>lim and min(v.co.z for v in e.verts)>-390]
   bmesh.ops.subdivide_edges(bm,edges=e,cuts=1,use_grid_fill=True)
  interiores=[v for v in bm.verts if not v.is_boundary and abs(v.co.y)>2370 and v.co.z>23]
  bm.normal_update()
  for v in interiores:
   x,y,z=v.co
   q=V((x,y,z*2.6))
   v.co+=v.normal*(noise.noise(q*.00183)*86+noise.noise(q*.0058)*32)
  bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bm.normal_update()
 bmesh.ops.delete(bm,geom=[p for p in bm.faces if 2*p.calc_area()<.1*max(e.calc_length() for e in p.edges)],context='FACES')
 bm.normal_update()
 layer=bm.loops.layers.uv.active
 for e in bm.edges:e.smooth=e.calc_face_angle(3.14)<1.13
 for f in bm.faces:
  f.smooth=True
  ax=max(range(3),key=lambda i:abs(f.normal[i]))
  for l in f.loops:
   x,y,z=l.vert.co
   s,t=[(y,z),(x,z),(x,y)][ax]
   if piso:l[layer].uv=((s+t*.19)/737,(t-s*.19)/737)
   else:l[layer].uv=((s+.12*t)/1570,(t+.13*x-.07*y)/1450)
 bm.to_mesh(m);bm.free();m.update()
def roca():
 with bpy.data.libraries.load(str(D.parent/'Minas.blend')) as (a,b):b.objects=['SM_M_Gruta']
 m=b.objects[0].data
 # Identificar los bloques por los límites que escribe Gruta.py.
 # Detener la regeneración si el original cambia de topología.
 assert len(m.polygons)==22678
 uv=m.uv_layers.active.data
 for i,c in [(5816,4),(11167,4),(12538,3),(19858,1)]:
  u,v=uv[m.polygons[i].loop_start].uv
  assert int(u*8)%8+8*(int((1-v)*8)%2)==c
 for tag,rangos in [('Laja',[(0,1240)]),('Risco',[(1240,5816),(11145,11167),(12450,12538),(19858,19880),(20214,22678)]),('Nido',[(19880,20230)])]:
  o=pieza(m,{i for a,b in rangos for i in range(a,b)})
  if tag!='Nido':relieve(o,tag=='Laja')
  export(o,tag)
 # Reconstruir cada sombrero con su centro, su radio y su inclinación de origen.
 for i in range(12):
  inicio=12538+i*610
  def anillo(a,b):
   ids={v for p in list(m.polygons)[inicio+a:inicio+b] for v in p.vertices}
   return [V((m.vertices[v].co.x,-m.vertices[v].co.y,m.vertices[v].co.z+700)) for v in ids]
  def medio(pts):return sum(pts,V())/len(pts)
  base=medio(anillo(0,1));borde=anillo(102,103)
  punta=medio(anillo(159,160))
  centro=medio(borde)
  r=sum((v-centro).length for v in borde)/len(borde)
  normal=(punta-centro).normalized()
  assert 123<r<850 and normal.z>.87,(inicio,base,centro,punta,r)
  seta(base,centro,normal,r,i)

def arco(j):
 x0=5880+j*694;y0=-1370-47*j
 h=2210-j*157;reach=2620-j*137;thick=204-j*16
 def perfil(t):
  a=t*1.84
  p=V((x0+550*t+80*sin(4*t),y0+reach*(1-cos(a))*.8,-97+h*sin(a)))
  r=thick*(1-.84*t)*(1+.28*exp(-t*20))
  return p,r
 for t0,t1,div in [(0,1,32),(.184,.261,6),(.573,.636,6)]:
  rows=[]
  for i in range(div+1):
   t=t0+(t1-t0)*i/div
   p,r=perfil(t)
   u=(perfil(t+.001)[0]-perfil(t-.001)[0]).normalized()
   v=u.cross(V((1,0,0))).normalized();w=u.cross(v)
   if t0:r*=.86+.22*sin(pi*i/div)**.55
   elif i==div:r=2.5
   row=[]
   for k in range(18):
    a=tau*k/18
    f=1+.045*sin(5*a+5*t)+.026*cos(7*a+2*t+j)-.10*exp(-18*cos(a+.23)**2)
    row.append(p+(v*cos(a)+.755*w*sin(a))*r*f)
   rows.append(row)
  surf(rows,0 if not t0 or j%3!=0 else 1)
 # Pequeñas colonias en grietas, lejos del volumen transitable.
 for t in [.22+U(0,.09),.55+U(-.12,.15),.85+U(-.1,.06)]:
  p,r=perfil(t)
  if p.z>560:
   for n in range(2 if j%2 else 8):
    pt=p+V((r*U(-.78,.12),U(-.56,.56)*r,0))
    barba(pt, r*U(2.5,5.75),U(4,8),j+n)
def barba(p,long,r,k):
 l=min(long,p.z-345)
 if l<18:return
 v=V((U(-.139,.139),U(-.127,.127),-1))
 path=[p+v*l*t+V((sin(k+7*t),sin(4*t),0))*l*.025 for t in (0,.29,.5,.72,.95,1)]
 tallo(path,[r*1.75,r,r*.74,r*.54,r*.4,r*.35],4 if k%4 else 3,5)
 p=path[-1];u=V((0,0,r))
 tallo([p+u*2,p-u*.15,p-u*1.25,p-u*2.9],[.76*r,1.34*r,1.1*r,.1*r],5 if k%5 else 7,6)
def seta(base,cen,normal,r,i):
 global parteActual
 parteActual='Sombreros'
 a=normal.orthogonal().normalized();b=normal.cross(a)
 lamparas.append((cen.copy(),r,i))
 h=cen.z-base.z
 perfil=[(-.02,.162),(.045,.145),(.21,.1),(.39,.067),(.52,.062),(.73,.083),(.86,.111),(.89,.167),(.93,.146),(.97,.214)]
 path=[base+(cen-base)*t+V((h*.039*sin(t*pi),h*.014*sin(t*tau),0)) for t,_ in perfil]
 tallo(path,[h*w for _,w in perfil],4,18,.099)
 for j in range(6):
  w=a*cos(tau*j/6)+b*sin(tau*j/6)
  tallo([path[4],path[3]+w*h*.061,path[2]+w*h*.081,base+w*h*.172,base+w*h*.24-V((0,0,29))],[h*.012,h*.024,h*.041,h*.052,h*.012],4,7)
 n=42
 def pos(k,t,z):
  th=tau*k/n
  return cen+r*((a*cos(th)+b*sin(th))*t*(1.+.033*sin(5*th+i)+.012*sin(11*th)) +normal*(z+t*(.029*cos(3*th)+.017*sin(7*th))))
 for band,profile in [(7 if i in [1,3,8,9] else 3,[(.15,-.38),(.38,-.247),(.55,-.142),(.78,-.078),(.93,-.051),(1,0)]),(2,[(1,0),(.997,.036),(.907,.142),(.791,.207),(.62,.314),(.4,.366),(.23,.382),(.12,.408),(.006,.413)])]:
  surf([[pos(k,t,z) for k in range(n)] for t,z in profile],band)
 for k in range(0,n,2):
  path=[pos(k,t,z) for t,z in [(.16,-.352),(.4,-.251),(.68,-.123),(.87,-.092),(.98,-.025)]]
  tallo(path,[r*.027,r*.029,r*.021,r*.013,r*.005],4,5)
  if k%4==0:barba(path[-2],r*U(.25,1.28),r*.012,k+i)
 for j in range(14):
  k=U(0,n);t=U(.28,.75)
  pt=pos(k,t,.42-.34*t*t)
  size=r*U(.012,.048)
  tallo([pt-normal*size,pt,pt+normal*size],[size*.7,size,.76],5 if j%3 else 7,6)

def esculpir(o):
 # Soldar las masas óseas antes de tallar las dos cuencas.
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bm=bmesh.new();bm.from_mesh(o.data)
 bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary])
 bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
 bm.to_mesh(o.data);bm.free()
 o.data.remesh_voxel_size=14
 bpy.ops.object.voxel_remesh()
 # Excavar en la dirección de cada cuenca sin cruzar las dos caras del hueso.
 rot=Matrix.Rotation(radians(49),3,'Z')@Matrix.Rotation(radians(-10),3,'Y')
 for s in (-1,1,-2,2):
  p=orbita[s];p=V((p.x,-p.y,p.z-700))
  ojo=abs(s)==1
  normal=rot@(V((-.8,s*.6,.0)) if ojo else V((-.8,0,.6)))
  normal.y*=-1
  u=normal.cross(V((0,0,1))).normalized();w=u.cross(normal)
  for v in o.data.vertices:
   q=v.co-p;z=q.dot(normal)
   if z< -306 or z>362:continue
   x=q.dot(u)/(321 if ojo else 90)
   y=q.dot(w)/(243 if ojo else 156)
   m=x*x+y*y
   if m>1:continue
   f=min(1,(1-m)*3.5)
   f=f*f*(3-2*f)
   profundo=(211 if ojo else 117)*(.51+.49*(1-m)**.5)
   if z>-profundo:
    v.co-=normal*(z+profundo)*.91*f
 o.data.update()
 o.data.remesh_voxel_size=15
 bpy.ops.object.voxel_remesh()
 bm=bmesh.new();bm.from_mesh(o.data)
 # Eliminar las migas que deja la intersección de las defensas.
 vs=set(bm.verts)
 while vs:
  pendientes=[vs.pop()];grupo=[]
  while pendientes:
   v=pendientes.pop();grupo.append(v)
   for e in v.link_edges:
    q=e.other_vert(v)
    if q in vs:vs.remove(q);pendientes.append(q)
  if len(grupo)<36:bmesh.ops.delete(bm,geom=grupo,context='VERTS')
 for _ in range(4):bmesh.ops.smooth_vert(bm,verts=list(bm.verts),factor=.56,use_axis_x=True,use_axis_y=True,use_axis_z=True)
 bm.normal_update()
 for v in bm.verts:
  q=v.co
  v.co+=v.normal*(noise.noise(q*.009)*12+noise.noise(q*.033)*4)
 bm.to_mesh(o.data);bm.free()
 mod=o.modifiers.new('Retopologia','DECIMATE');mod.ratio=min(1,24500/(2*len(o.data.polygons)))
 bpy.ops.object.modifier_apply(modifier=mod.name)
 m=o.data
 bm=bmesh.new();bm.from_mesh(m);bmesh.ops.triangulate(bm,faces=list(bm.faces));bm.normal_update()
 uv=bm.loops.layers.uv.verify()
 for f in bm.faces:
  f.smooth=True
  ax=max(range(3),key=lambda i:abs(f.normal[i]))
  for l in f.loops:
   x,y,z=l.vert.co
   a,b=[(y,z),(x,z),(x,y)][ax]
   l[uv].uv=(a/883,(b+.11*a)/883)
 bm.to_mesh(m);bm.free();m.update()
orbita={}

def geoda():
 global parteActual
 parteActual='Geoda'
 def aguja(p,axis,h,r,tono):
  a=axis.normalized();v=a.orthogonal().normalized();w=a.cross(v);giro=U(0,tau)
  filas=[]
  lados=6
  perfiles=[(-.19,.81),(0,.96),(.68,1),(.77,.93),(.94,.35),(1,.023)]
  for t,escala in perfiles:
   fila=[]
   for j in range(lados):
    th=tau*j/lados+giro
    q=t+(.062*sin(th) if t==.77 else 0)
    fila.append(p+h*q*a+escala*r*(v*cos(th)+w*sin(th))*(1+.076*cos(th*3))+v*(r*.27*t*t))
   filas.append(fila)
  surf(filas,tono,soft=False)
  if h>185:
   # Un filo pulido por pieza. Dejar en sombra el pie y las caras interiores.
   j=min(range(lados),key=lambda j:filas[2][j].x)
   tallo([f[j] for f in filas[1:]],[.35,3.1,3.7,1.45,.33],7 if tono==2 else 5,4)
 for s in (-1,1):
  for k in range(14 if s<0 else 10):
   q=(k%6)/5
   p=V((U(10820,11251),s*U(584,724),U(260,449)))
   aguja(p,V((U(-.19,.10),s*(q-.037),U(.72,1))),U(432,951)*(1 if s<0 else .79)*(1 if k<6 else .57),U(61,118),2 if k%4 else 7)
  for j in range(6):
   q=j/5
   p=V((10877+U(-24,52),s*(625+40*q),392))
   barba(p+V((0,0,181)),U(111,257),U(4,10),j)
  # Raíces que siguen las aristas de la repisa, sin ocupar el espacio de las losas.
  for k in range(6):
   base=V((10906+43*k,s*(442+43*k),491))
   pts=[base,base+V((-117,s*59,13)),base+V((-159+13*k,s*(99-11*k),-106)),base+V((-184,s*(95+16*k),-239)),base+V((-129,s*129,-417)),base+V((-151,s*158,-586))]
   tallo(pts,[46,38,26,21,16,8],4,8)
   if k%2==1:tallo([p+V((-14,s*8,0)) for p in pts],[3,6,7,5,3,2],3,5)
   for j in range(4):
    p=pts[2 if U(0,1)>.5 else 3]+V((3,U(-15,12),U(-27,76)))
    if abs(p.y)>525:aguja(p,V((-.59,s*U(.07,1.12),U(.23,1.1))),U(84,216),U(21,46),2 if j else 7)
  # Zócalo fracturado y erosión al pie de la veta.
  for k in range(9):
   x=10958+U(-132,127);y=s*(646+U(-18,191))
   alto=U(168,416);ancho=U(114,192)
   tallo([(x,y,-61),(x-27,y,47),(x-31,y,alto*.71),(x+22,y,alto),(x+29,y,alto+18)],[ancho,ancho*1.09,ancho*.83,ancho*.69,ancho*.06],4,8,.13)
  for k in range(13):
   p=V((U(10634,10836),s*U(627,784),-21))
   aguja(p,V((U(-.39,.13),U(-.23,.4),1)),U(46,206),U(23,54),2)
 # Grupos colgantes y fragmentos arrancados del techo. Evitar el paso libre sobre las plataformas.
 for x,y in [(5530,2460),(6790,-2420),(9270,-2760),(10900,-1940),(11250,2990),(5110,-2830)]:
  for i in range(10):
   p=V((x+U(-430,310),y+U(-388,349),3920))
   a=V((U(-.13,.13),U(-.16,.16),-1))
   aguja(p,a,U(1570,2400),U(74,222),4 if i%5 else 2)
 # Estrías orgánicas que recubren las raíces de las costillas.
 for j in range(8):
  base=V((5880+j*694,-1370-47*j,0))
  h=2210-j*157;r=204-j*16
  for k in range(4):
   filas=[]
   for i in range(13):
    t=i/29
    p=V((550*t+80*sin(4*t),(2620-j*137)*(1-cos(1.84*t))*.8,-97+h*sin(1.84*t)))+base
    a=(k-1.3)*.64+.31*sin(16*t+j)
    eje=V((0,1,-.18-1.12*t)).normalized()
    filas.append(p+r*(1-.84*t)*(.76*sin(a)*V((1,0,-.16))+1.015*cos(a)*eje))
   tallo(filas,[r*(.11-.007*i) for i in range(13)],4,6)
   if k==1 and j%2==0:
    tallo([p+V((0,r*.07,0)) for p in filas],[r*(.036-.0028*i) for i in range(13)],5,5)

# Un único plano por aureola y dos planos cruzados por grupo de esporas.
# El atlas negro se compone por suma, sin alterar profundidad ni recortar siluetas.
def neblina():
 def halo(p,ancho,alto,tipo,theta=0):
  t=V((cos(theta),sin(theta),0))*ancho
  v=V((0,0,alto));p=V(p)
  surf([[p-t-v,p+t-v],[p-t+v,p+t+v]],tipo,closed=False,soft=False)
 for p,radio,i in lamparas:
  ang=0 if p.y>0 else .12
  halo(p-V((0,0,radio*.28)),radio*1.65,radio*1.22,1 if i in [1,3,8,9] else 0,ang)
  for j in range(11):
   d=V((U(-.87,.87),U(-.78,.78),-U(.24,1.45)))
   q=p+radio*d
   r=U(12,28)
   halo(q,r,r,2,j)
   halo(q,r,r,2,j+pi/2)
 for j in range(8):
  p=V((6090+694*j,-880-47*j,640+161*sin(j)))
  halo(p,472,386,1 if j%3==1 else 0,.38)
 for s in (-1,1):
  p=orbita[s]
  halo(p+V((-153,-177,45)),284,218,0,-.71)
  halo((10611,678*s,582),487,552,1,pi/2)
 for j in range(3):
  x=5770+704*j;z=118*j-19
  halo((x-129,1785,z+80),458,211,3,pi/2)
  halo((x+75,1495,z+64),461,132,3,.06)
  for i in range(9):
   r=U(9,22)
   halo((x-U(118,206),U(1510,1930),z+U(18,148)),r,r,2,pi/2)
 # Luz difusa al fondo, alineada con el techo roto.
 for x,y,z in [(6060,1158,1630),(7490,1240,1310),(10430,690,1260)]:
  halo((x,y,z),689,2450,4,-.85)
lamparas=[]

def repisas():
 # Las colonias se adhieren al cantil por la normal del corte.
 from mathutils.bvhtree import BVHTree
 global parteActual
 parteActual='Sombreros'
 pared=bpy.data.objects['SM_M_NCRisco'].data
 tree=BVHTree.FromPolygons([v.co for v in pared.vertices],[p.vertices[:] for p in pared.polygons])
 def oreja(x,z,r,tono):
  punto,_,_,_=tree.ray_cast((x,-690,z-700),(0,-1,0),1120)
  if not punto:return
  p=V((x,-punto.y+19,z))
  phi=U(-.25,.25)
  def arco(t,h):
   row=[]
   for j in range(17):
    a=pi*(j/16-.50)*1.17
    q=r*t*(1+.061*cos(6*a+phi)+.032*cos(11*a+2*phi))
    row.append(p+V((q*sin(a),-q*cos(a)*.79,h*r+(.11*cos(4*a+phi)+phi*sin(a))*q)))
   return row
  surf([arco(t,h) for t,h in [(.11,-.35),(.45,-.24),(.92,-.04),(1,.004)]],tono,False)
  surf([arco(t,h) for t,h in [(1,.004),(.94,.057),(.66,.108),(.17,.16)]],2,False)
  for j in range(2):
   punta=arco(.8,-.076)[random.randint(4,11)]
   if punta.z>314:barba(punta,r*.91,3,j)
 for x,z,r in [(8310,386,107),(8492,353,117),(8436,291,118),(8396,197,60),(8563,295,110),(8645,310,65),(8380,252,88),(8504,242,108),(8745,387,97),(8720,258,77),(9097,166,72),(9033,141,44),(6660,112,92),(6850,102,79),(7410,283,78),(7324,232,65)]:
  oreja(x,z,r,3 if x<8555 else 7)

def craneo():
 global parteActual
 parteActual='Leviatan'
 rot=Matrix.Rotation(radians(49),3,'Z')@Matrix.Rotation(radians(-10),3,'Y')
 def local(x,y,z):return V((9390,2460,806))+rot@V((x,y,z))
 def tubo(pts,tams,band=0,n=12,err=.052):tallo([local(*p) for p in pts],tams,band,n,err)
 def placa(a,b,c,rx,ry,rz,band=0):
  rows=[]
  for i in range(13):
   t=pi*((i+.04)/12.08-.5)
   row=[]
   for j in range(24):
    th=tau*j/24
    q=cos(t)*(1+.027*sin(7*th+t*2)+.032*cos(5*th+t))
    row.append(local(a+rx*q*cos(th),b+ry*q*sin(th),c+rz*sin(t)))
   rows.append(row)
  surf(rows,band)
 placa(483,0,316,543,543,465)
 placa(99,0,584,471,575,283)
 placa(-625,0,245,423,301,173)
 placa(-360,0,378,291,285,300,1)
 # Puente nasal, cresta central y cola vertebral.
 tubo([(-1100,0,97),(-962,0,260),(-714,0,387),(-465,0,544),(-306,0,685),(-92,0,811),(231,0,796),(528,0,632)],[31,92,107,97,103,111,129,124],0,18)
 for k in range(6):
  q=1.-.084*k
  placa(913+151*k,0,240,193*q,238*q,280*q,1 if k%2 else 0)
  x=291+151*k
  tubo([(x,0,512),(x+48,0,694),(x+159,0,878-22*k),(x+265,0,984-33*k)],[102,81,39,2],0)
 for s in [-1,1]:
  orbita[s*2]=local(-1010,s*106,254)
  # Mandíbula inferior y dientes separados en curva, nunca una cuña maciza.
  tubo([(313,451*s,370),(144,531*s,66),(-109,481*s,-47),(-481,397*s,-159),(-826,249*s,-244),(-1074,107*s,-264),(-1120,0,-231)],[167,136,107,77,64,62,49],1,16)
  tubo([(-1179,-42*s,91),(-1150,s*141,129),(-972,s*245,173),(-684,s*343,219),(-450,s*448,284),(-211,s*532,228),(188,s*555,191),(443,s*461,338)],[38,77,97,128,151,91,112,153],0,18)
  for k in range(9):
   x=-1118+94*k;y=(176+34*k)*s;z=134+k*16
   h=U(168,245) if k not in (1,4) else 332
   r=U(27,42) if h<220 else 57
   tubo([(x,y,z),(x-13,y,z-92),(x-14,y,z-.69*h-47),(x+28,y-s*7,z-h-55)],[r*.89,r,r*.63,2],0,9)
   if k%2:
    z=-252+14*k
    tubo([(x-53,y-s*60,z),(x-58,y-s*60,z+75),(x-16,y-s*73,z+159)],[31,24,1.5])
  # Órbita oblicua en profundidad. Anillos incompletos de nácar incrustados en la cavidad.
  orbita[s]=local(-396,s*429,483)
  def ojo(t,d=0):
   return local(-396-170*cos(t)-d*.81,s*(429-179*cos(t)+d*.58),483+187*sin(t)-33*cos(t))
  # Fondo profundo y costra azul dentro de la cavidad.
  parteActual='Orquideas'
  surf([[ojo(tau*k/32,d)+(local(-396,s*429,483)-ojo(tau*k/32,0))*(1-u)
         for k in range(32)] for u,d in [(1.26,-37),(.88,-95),(.65,-145),(.28,-169),(.02,-181)]],6)
  for j in range(3):
   t=.12+j*1.83
   tallo([ojo(t+k*.139,-84) for k in range(9)],[3,9,11,9,8,13,9,6,2],5,7)
  parteActual='Leviatan'
  # Arco superciliar y defensa serrada hacia atrás.
  tubo([(-621,s*233,363),(-489,s*315,547),(-316,s*459,708),(-11,s*567,771),(261,s*636,850),(583,s*745,1032),(713,s*773,1179)],[74,118,142,137,98,41,2],0,20)
  tubo([(-43,s*534,297),(151,s*623,306),(347,s*659,442),(634,s*774,645),(812,s*910,867)],[101,133,111,53,3],0,16)
  tubo([(-1139,s*93,128),(-1030,s*139,209),(-854,s*176,289),(-682,s*205,367)],[26,64,54,21],6,12)
  parteActual='Orquideas'
  tubo([(-1116,96*s,131),(-1020,102*s,164),(-942,100*s,226),(-882,104*s,300)],[2,41,49,2],6,18)
  # Incisivos escalonados; los de la izquierda están rotos.
  for n in range(3):
   y=(53+86*n)*s
   x=-1150+n*37
   l=[113,154 if s<0 else 95,148][n]
   tubo([(x,y,102),(x-9,y,54),(x-10,y,11),(x-7,y,-l*.51),(x+21,y*.98,-l)],[34,43,39,28,3],0,9)
  tubo([(-908,303*s,188),(-977,325*s,104),(-1045,347*s,18),(-1067,367*s,-49),(-1052,379*s,-178),(-970,410*s,-317)],[42,83,74,58,31,3],0,15)
  for k in range(17):
   p=ojo(.36+k*.139,-8)+V((0,0,145))
   barba(p,U(208,500),U(4,10),k)
  for k in range(8):
   p=local(73+46*k,s*(561+11*k),755+24*k)
   barba(p,U(153,511),U(3,8),k)
  parteActual="Leviatan"

roca()
craneo()
parteActual='Costillas'
for j in range(8):arco(j)
geoda()
repisas()
finish('Fosil')
sectores.clear()
parteActual='Velo'
neblina()
finish('Velo')
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Nacar.blend'),compress=True)
print('NACAR_OK',sum(a['tris'] for a in assets.values()))
