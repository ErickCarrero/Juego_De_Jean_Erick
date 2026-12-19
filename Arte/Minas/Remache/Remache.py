"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau
from mathutils import Vector as V
D=Path(__file__).resolve().parent
if (D/'Remache.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
if (D/'Remache.blend').exists():
 import shutil,datetime
 respaldo=D.parents[2]/'Saved'/'RespaldoRemache'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
 respaldo.mkdir(parents=True,exist_ok=False)
 shutil.copy2(D/'Remache.blend',respaldo/'Remache.blend')
 assert (respaldo/'Remache.blend').stat().st_size==(D/'Remache.blend').stat().st_size
 print('Respaldo del editable:',respaldo)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag,parte=None):
 name='SM_D_RM'+(parte or tag);o.name=name
 m=o.data
 if 'M_RM_'+tag in bpy.data.materials:m.materials.append(bpy.data.materials['M_RM_'+tag])
 else:asignar(m,tag)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o

def asignar(m,tag):
 mat=bpy.data.materials.new('M_RM_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_RM_'+tag+'_'+key)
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
grupo='Nucleo'
def tile(b,u,v):return ((b%4+.046+.908*u)/4,(b//4+.046+.908*v)/4)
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
    coords.extend(tile(band,u,v))
def crear(tag,parte,pts,pol,coords,smooth):
 m=bpy.data.meshes.new(parte);m.from_pydata(pts,[],pol);m.update()
 uv=m.uv_layers.new();uv.data.foreach_set('uv',coords)
 m.polygons.foreach_set('use_smooth',smooth)
 o=bpy.data.objects.new(tag,m);sc.collection.objects.link(o)
 if tag=='Patina':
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
AZ,BL,OC,TI,GO,CO,LU,AM,OX,CU,AC,FR,RO,MI,VU,VO=range(16)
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
    uv.append(tile(b,.5+.49*u/a,.5+.49*v/c))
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
def sector(p,eje,perfil,a,b,tono,n=24):
 # Recorte de una pieza de revolución respecto al radio local Y.
 u=V(eje);v=V(Y) if eje==X else V(X);w=u.cross(v)
 arc=[v*cos(t)+w*sin(t) for t in [radians(a+(b-a)*i/n) for i in range(n+1)]]
 surf([[matriz@(V(p)+u*x+k*r) for k in arc] for x,r in perfil],tono,False)

# Secciones de la chapa embutida, sin caras sobrepuestas entre las dos paredes.
def chapa(secciones,b,n=3):
 filas=[]
 for w,h,z,r in secciones:
  ring=[]
  for i in range(4):
   a=[1,-1,-1,1][i]*(w-r);c=[1,1,-1,-1][i]*(h-r)
   for j in range(n+1):
    t=(i+j/n)*pi/2
    ring.append(matriz@V((a+r*cos(t),c+r*sin(t),z)))
  filas.append(ring)
 surf(filas,b,soft=True)
def placa(p,w,h,b):
 # Letrero pintado sobre placa con esquinas redondeadas. Eje Y positivo hacia el observador.
 bloque(p,(w+3,2.4,h+2.4),AC,2,1,.5)
 p=V(p)+V((0,1.24,0))
 uv=[(0,1),(1,1),(1,0),(0,0)]
 cara([matriz@(p+V(((u-.5)*w,0,(v-.5)*h))) for u,v in uv],[tile(b,u,v) for u,v in uv],grupo)
def disco(p,eje,r,h,b,n=12):
 torno(p,eje,[(-h*.5,r*.08),(-h*.5,r*.9),(-h*.25,r),(h*.5,r),(h*.5,r*.07)],b,n)
def rueda(r,s=1,movil=False):
 # +13 cm desde cada pivote de la animación hasta el centro real del carril.
 n=18 if movil else 14
 eje=(0,s,0);c=(0,s*13 if movil else 0,0)
 def perfil(q,b):torno(c,eje,[(x*r,y*r) for x,y in q],b,n)
 perfil([(-.45,.05),(-.45,1),(-.385,1.08),(-.29,1.08),(-.24,1)],AC)
 perfil([(-.24,1),(.18,1),(.255,.93),(.255,.809)],TI)
 perfil([(.255,.809),(.205,.755),(.15,.715),(.15,.425)],OC if movil else OX)
 perfil([(.15,.425),(.25,.43),(.31,.375),(.31,.065)],AC)
 disco(V(c)+V(eje)*(.349*r),eje,r*.239,.129*r,CO if movil else AC,8)
 for j in range(6 if movil else 4):
  with local(c,roll=0,pitch=j*(60 if movil else 90)):
   if movil:
    torno((r*.57,0,0),eje,[(r*.139,r*.105),(r*.195,r*.105),(r*.215,r*.087),(r*.215,r*.008)],CO,6,False)
   else:
    torno((r*.55,0,0),eje,[(r*.118,r*.1),(r*.212,r*.1),(r*.212,r*.01)],GO,6,False)
def ballesta(s,x,z,y):
 for j in range(3):
  with local((x,s*y,z+2.6*j)):
   chapa_curva=[]
   for k in range(7):
    t=k/3-1
    chapa_curva.append([matriz@V((t*(21+4*j),a,t*t*4+b)) for a,b in [(-3,-1),(3,-1),(3,1),(-3,1)]])
   surf(chapa_curva,TI if j==2 else AC,soft=False)
 bloque((x,s*y,z+3.4),(10,9,12),CO,1.2)
for pieza in ('Expedicion','Tolvas','Escombro','Colonia'):
 script=D/(pieza+'.py')
 exec(compile(script.read_text(encoding='utf8'),str(script),'exec'))
for parte,datos in sectores.items():crear('Patina',parte,*datos)
# El editable muestra las variantes ensambladas. Los FBX conservan su propio origen.
def montar(parte,p,clon=False):
 o=bpy.data.objects['SM_D_RM'+parte]
 if clon:
  o=o.copy();sc.collection.objects.link(o)
 o.location=V((p[0],-p[1],p[2]))
 return o
for s,n in [(-1,'RuedaI'),(1,'RuedaD')]:
 for x in (-50,50):montar(n,(x,s*57,21),x>0)
for i,n in enumerate(['Deposito','Tolva','Volquete']):
 montar(n,((i-1)*330,405,0))
 montar('Tren',((i-1)*330,405,0),i!=0)
 if i:montar('Piedra' if i==1 else 'Veta',((i-1)*330,405,0))
montar('Cuna',(395,5,-14))
montar('Cierre',(-330,405,0));bpy.data.objects['SM_D_RMCierre'].hide_set(True);bpy.data.objects['SM_D_RMCierre'].hide_render=True
(D/'Maestras.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Remache.blend'),compress=True)
print('REMACHE_OK',sum(a['tris'] for a in assets.values()))
