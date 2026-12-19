"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau
from mathutils import Vector as V
D=Path(__file__).resolve().parent
if (D/'Brujula.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
if (D/'Brujula.blend').exists():
 import shutil,datetime
 respaldo=D.parents[1]/'Saved'/'RespaldoBrujula'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f')
 respaldo.mkdir(parents=True,exist_ok=False)
 shutil.copy2(D/'Brujula.blend',respaldo/'Brujula.blend')
 assert (respaldo/'Brujula.blend').stat().st_size==(D/'Brujula.blend').stat().st_size
 print('Respaldo del editable:',respaldo)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag,parte=None):
 name='SM_D_BJ'+(parte or tag);o.name=name
 m=o.data
 if 'M_BJ_'+tag in bpy.data.materials:m.materials.append(bpy.data.materials['M_BJ_'+tag])
 else:asignar(m,tag)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
def asignar(m,tag):
 mat=bpy.data.materials.new('M_BJ_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_BJ_'+tag+'_'+key)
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
def crear(tag,parte,pts,pol,coords,smooth):
 m=bpy.data.meshes.new(parte);m.from_pydata(pts,[],pol);m.update()
 uv=m.uv_layers.new();uv.data.foreach_set('uv',coords)
 m.polygons.foreach_set('use_smooth',smooth)
 o=bpy.data.objects.new(tag,m);sc.collection.objects.link(o)
 if tag=='Calafate':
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

def tramo(p,eje,r,a,b,h,material,n=18):
 v=V(eje);u=v.orthogonal().normalized();w=v.cross(u)
 tubo([V(p)+r*(cos(t)*u+sin(t)*w) for t in [radians(a+(b-a)*j/n) for j in range(n+1)]],h,material,7)


for pieza in ('Traje','Armeria','Casco','Gobierno'):
 script=D/(pieza+'.py')
 exec(compile(script.read_text(encoding='utf8'),str(script),'exec'))

for parte,datos in sectores.items():
 tag={'Senales':'Bitacora','Plancha':'Ceramica'}.get(parte,'Calafate')
 crear(tag,parte,*datos)
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Brujula.blend'),compress=True)
print('BRUJULA_OK',sum(a['tris'] for a in assets.values()))
