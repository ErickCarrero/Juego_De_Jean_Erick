"""Blender 5.3. Todas las coordenadas de diseño están en centímetros UE."""
import bpy,bmesh,random,sys,json
from pathlib import Path
from math import sin,cos,pi,tau
from mathutils import Vector as V,noise
D=Path(__file__).resolve().parent
if (D/'Estratos.blend').exists() and '--regenerar' not in sys.argv:raise RuntimeError('Respalda antes las ediciones. --regenerar sobrescribe el editable.')
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene;sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
exec((D/'Pintura.py').read_text(encoding='utf8'),{'bpy':bpy,'D':D})
random.seed(431)
U=random.uniform
assets={}
def export(o,tag):
 name='SM_M_E9'+tag;o.name=name
 m=o.data
 mat=bpy.data.materials.new('M_E9_'+tag);mat.use_nodes=True
 nt=mat.node_tree;sh=nt.nodes.get('Principled BSDF')
 for j,key in enumerate(['Color','Luz','Normal','ORM']):
  im=bpy.data.images.get('T_E9_'+tag+('_'+key if tag!='Hilo' else ''))
  if not im:continue
  tex=nt.nodes.new('ShaderNodeTexImage');tex.image=im;tex.location=(-810,460-340*j)
  if key=='ORM':
   sep=nt.nodes.new('ShaderNodeSeparateColor');sep.location=(-420,-540);nt.links.new(tex.outputs[0],sep.inputs[0]);nt.links.new(sep.outputs[1],sh.inputs['Roughness'])
  elif key=='Normal':
   nm=nt.nodes.new('ShaderNodeNormalMap');nm.location=(-420,-245);nt.links.new(tex.outputs[0],nm.inputs[1]);nt.links.new(nm.outputs[0],sh.inputs['Normal'])
  elif key=='Color' and tag!='Hilo':nt.links.new(tex.outputs[0],sh.inputs[0])
  else:
   nt.links.new(tex.outputs[0],sh.inputs['Emission Color']);sh.inputs['Emission Strength'].default_value=1.8
   if tag=='Hilo':nt.links.new(tex.outputs[0],sh.inputs['Alpha']);break
 m.materials.clear();m.materials.append(mat)
 m.calc_loop_triangles()
 print(name,len(m.loop_triangles),flush=True)
 assert len(m.uv_layers)>0 and len(m.loop_triangles)>0
 assets[name]=dict(tris=len(m.loop_triangles),tag=tag)
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 bpy.ops.export_scene.fbx(filepath=str(D/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP')
def risco():
 with bpy.data.libraries.load(str(D.parent/'Sima.blend')) as (a,b):b.objects=['SM_M_Sima']
 o=b.objects[0];sc.collection.objects.link(o)
 bpy.context.view_layer.objects.active=o;o.select_set(True)
 m=o.data
 # Quitar la losa entera antes de fusionar las costillas de roca.
 bm=bmesh.new();bm.from_mesh(m)
 low=[v for v in bm.verts if abs(v.co.z+224)<.001]
 assert len(low)==4,len(low)
 bmesh.ops.delete(bm,geom=list(set(low+[e.other_vert(v) for v in low for e in v.link_edges])),context='VERTS')
 bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
 bm.to_mesh(m);bm.free()
 m.remesh_voxel_size=36;m.remesh_voxel_adaptivity=0
 bpy.ops.object.voxel_remesh()
 m=o.data
 sm=o.modifiers.new('Erosion','SMOOTH');sm.factor=.84;sm.iterations=5
 bpy.ops.object.modifier_apply(modifier=sm.name)
 m=o.data
 normals=[v.normal.copy() for v in m.vertices]
 print('volumen',len(normals),flush=True)
 for v,norm in zip(m.vertices,normals):
  p=v.co.copy()
  q=V((p.x,p.y,p.z*2.7))
  d=noise.noise(q*.0038)*36+noise.noise(q*.012)*12+noise.noise(q*.019)*6
  v.co+=norm*d
 dec=o.modifiers.new('Ajustar','DECIMATE');dec.ratio=min(1.,37000/len(m.polygons))
 bpy.ops.object.modifier_apply(modifier=dec.name)
 m=o.data
 bm=bmesh.new();bm.from_mesh(m)
 bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.calc_center_median().z>1700 or max(v.co.z for v in f.verts)<-20],context='FACES')
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.35)
 bmesh.ops.dissolve_degenerate(bm,edges=list(bm.edges),dist=.12)
 bmesh.ops.triangulate(bm,faces=list(bm.faces))
 bmesh.ops.delete(bm,geom=[v for v in bm.verts if not v.link_faces],context='VERTS')
 bm.normal_update()
 for e in bm.edges:e.smooth=e.calc_face_angle(3.14)<1.1
 bm.to_mesh(m);bm.free();m.update()
 while m.uv_layers:m.uv_layers.remove(m.uv_layers[0])
 uv=m.uv_layers.new()
 m.polygons.foreach_set('use_smooth',[True]*len(m.polygons))
 for f in m.polygons:
  n=f.normal
  ax=max(range(3),key=lambda i:abs(n[i]))
  for j in f.loop_indices:
   x,y,z=m.vertices[m.loops[j].vertex_index].co
   u,v=[(y,z),(x,z),(x,y)][ax];uv.data[j].uv=(u/651,v/651)
 export(o,'Risco')
pts=[];pol=[];coords=[];smooth=[]
def surf(rows,band=None,closed=True,soft=True):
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
 m=bpy.data.meshes.new(tag);m.from_pydata(pts,[],pol);m.update()
 uv=m.uv_layers.new();uv.data.foreach_set('uv',coords)
 m.polygons.foreach_set('use_smooth',smooth)
 o=bpy.data.objects.new(tag,m);sc.collection.objects.link(o)
 export(o,tag)
 pts.clear();pol.clear();coords.clear();smooth.clear()
risco()
surf([[(-1400+11500*i/184,-2450+4900*j/80,1.35+.57*sin(i*.36+j*.43)+.31*sin(j*.73-i*.51)) for i in range(185)] for j in range(81)],closed=False)
finish('Piso')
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
def piedra(p,r):
 x,y,z=p;t=U(0,tau)
 rows=[]
 for h,k in [(-.42,.7),(.08,1),(.49,.8),(.72,.42),(.77,.02)]:
  rows.append([(x+r*(k*cos(a)+.16*h),y+r*.78*k*sin(a),z+r*(h+.12*k*cos(a*3+t))) for a in [j*tau/7 for j in range(7)]])
 surf(rows,random.choice([0,5]))
def seta(p,h,tono):
 x,y,z=p
 a=U(0,tau);dx=cos(a)*h*.26;dy=sin(a)*h*.26
 tallo([(x+dx*t*t,y+dy*t,z+t*h) for t in (0,.16,.66,1)],[h*.13,h*.08,h*.044,h*.12],3,6)
 r=h*U(.31,.59)
 rows=[]
 for k,j in [(.03,-.09),(.87,-.07),(1,0),(.88,.14),(.47,.38),(.01,.48)]:
  row=[]
  for i in range(11):
   b=tau*i/11;d=r*k*(1+.11*cos(3*b+a)+.04*sin(5*b))
   row.append((x+dx+cos(b)*d,y+dy+sin(b)*d,z+h+r*j+.18*d*sin(b+a)))
  rows.append(row)
 surf(rows,tono)
def veta(p,l):
 x,y,z=p
 for j in range(5):
  a=j*2.4;h=l if j==0 else l*U(.29,.76);r=h*U(.095,.19)
  b=V((x+j*15*cos(a),y+j*15*sin(a),z-25))
  v=V((cos(a)*j*.14,sin(a)*j*.14,1))*h
  tallo([b,b+.24*v,b+.81*v,b+v],[1.24*r,r,.84*r,.06*r],1,6,.14,False)
def racimo(x,y,h):
 piedra((x,y,1),h*.65)
 for i in range(6):
  a=2.4*i
  seta((x+cos(a)*h*.76,y+sin(a)*h*.59,1),h*U(.35,1.23),7 if i%3 else 3)
def capullo(x,y,z,r):
 tallo([(x,y,1610),(x+6,y,z+1.3*r),(x,y,z)],[4,2.1,4],4,5)
 tallo([(x+.18*k*r,y,z+r*k) for k in (-1.65,-1.35,-.48,.2,1.08,1.48,1.9)],
       [r*a for a in (.03,.48,.87,.98,.72,.35,.025)],4,10,.13)
for s in (-1,1):
 for j in range(67):
  x=U(-880,9440);y=U(1685,1920)*s
  piedra((x,y,0),U(19,118))
 for j,x in enumerate([-535,150,1205,2060,2820,3650,4710,5540,6270,7890,8650,9330]):
  y=s*U(1625,1770);x+=U(-155,155)
  if j%3==1:veta((x,y,0),U(184,443))
  else:racimo(x,y,U(74,173))
  if j%2==0:
   for i in range(3):
    seta((x+U(-135,135),s*U(1540,1640),0),U(21,54),7)
 for x in (1550,2950,4650):
  racimo(x+U(-60,60),s*927,U(71,110))
 for i in range(7):
  x=U(5210,9280);y=s*U(1180,1830)
  capullo(x,y,U(513,1040),U(42,84))
 # Costillas sobre ambas galerías. El tercio inferior queda junto al muro.
 for j,x in enumerate([1210,2180,3250,4590,5300,6220,7400,8430,9070]):
  h=U(915,1410);reach=U(460,850) if x<5000 else U(710,1530)
  q=U(-198,198);r=U(62,105)
  path=[(x+q*t*t+42*sin(5*t),s*(1845-reach*t**2.35+74*sin(4*t)),h*(1-(1-t)**1.51)-38) for t in [k/10 for k in range(11)]]
  tallo(path,[r*k for k in [1.6,1.32,.86,.71,.69,.65,.56,.48,.34,.18,.018]],2,10,.09)
  if j%2:
   v=V(path[6]);w=V(path[9])
   tallo([v,v.lerp(w,.48)+V((80,0,98)),w+V((92,0,173))],[r*.36,r*.23,1],2,7)
 for j in range(5):
  capullo(1520+j*748+U(-200,200),s*U(1030,1640),U(625,937),U(31,59))
# Agrupación de cuarzo que identifica las dos bifurcaciones.
for x in (955,5470):
 for s in (-1,1):
  veta((x,s*U(130,320),0),U(315,550))
  racimo(x+(-125 if x<3000 else 98),s*420,U(91,147))
for i in range(12):
 a=tau*i/12
 x=7540+cos(a)*1580;y=sin(a)*1580
 if abs(y)>970:
  for k in range(4):
   seta((x+U(-76,76),y+U(-79,79),0),U(38,120),6)
# Aros de salida: huella y altura de los dos dispositivos existentes.
for x in [-615,9200]:
 def anillo(r,w,z,band):
  surf([[(x+rr*cos(j*tau/56),rr*sin(j*tau/56),zz) for j in range(56)] for rr,zz in [(r+w,0),(r+w,z*.84),(r,z),(r-w,z),(r-w,0)]],band)
 anillo(165,45,5,5);anillo(184,10,6.4,7)
 if x>0:
  for s in (-1,1):
   tallo([(x,s*y,z) for y,z in [(202,302),(204,338),(190,390),(154,448),(73,486),(24,493)]],[22,20,16,14,11,5],7,10)
 for s in [-1,1]:
  tallo([(x,s*202,h) for h in (-4,40,65,304,322,343,345)],[25,25,16,16,23,23,1],3,12)
  tallo([(x,s*202,h) for h in (78,81,298,312)],[19,22,22,1],7,12)
# Piedra suelta, brotes e incrustaciones junto al borde del camino.
def brote(x,y,h,tono):
 for i in range(5):
  a=i*2.4+x;v=V((cos(a),sin(a),0));u=V((-sin(a),cos(a),0))
  alt=h*U(.48,1.24)
  rows=[]
  for t,w in [(0,.02),(.48,.13),(.74,.105),(1,.006)]:
   p=V((x,y,.35))+alt*(v*t*t*.71+V((0,0,t)))
   rows.append([p+u*w*alt,p+v*w*alt*.57,p-u*w*alt])
  surf(rows,tono,False)
def grava(x,y,r):
 a=U(0,tau)
 rows=[]
 for h,w in [(-.4,.76),(.12,1),(.39,.33)]:
  rows.append([(x+cos(a+j*tau/5)*w*r+h*r*.5,y+sin(a+j*tau/5)*w*r*.74,1.7+r*(h+.08*cos(j))) for j in range(5)])
 surf(rows,5)
 # tapa
 surf([[rows[2][j] for j in (0,1,2)],[rows[2][4],(x+.16*r,y,1.7+.45*r),rows[2][3]]],5,False)
for s in (-1,1):
 for i in range(52):
  x=U(-920,9250);y=s*(U(840,1010) if 1300<x<4900 and i%2 else U(1560,1840))
  if i%2==0:brote(x,y,U(32,84),3 if x<5100 else 6)
  for k in range(4):
   grava(x+U(-91,91),y+U(-79,79),U(6,31))
 for x,y in [(162,1365),(1500,965),(2180,1710),(3190,945),(5290,875),(9030,675)]:
  for j in range(9):
   grava(x+U(-98,122),s*y+U(-151,153),U(5,19))
 # Dientes de la corona de salida enmarcan los pilares funcionales.
 for j in range(5):
  x=9220+j*87;y=(355+j*156)*s;h=U(491,730)+j*102
  path=[(x+118*t*t,y*(1-.83*t*t),h*(1.49*t-.49*t*t)-25) for t in (0,.21,.43,.6,.79,.93,1)]
  tallo(path,[121,111,83,78,55,32,2],2,13,.15)
  if j in [0,2,4]:
   racimo(x-105,y,132)
   veta((x-36,y,1),251)
 for j in range(4):
  # Cristales en escalera bajo la seda del umbral
  x=961+j*47;y=s*(105+j*86)
  h=([406,718,532,247] if s==1 else [553,338,251,393])[j]
  w=([-48,122,244,76] if s==1 else [83,155,130,271])[j]*s
  tallo([(x,y,-8),(x-24,y+w*.22,h*.22),(x-97,y+w*.77,h*.77),(x-119-32*j,y+w,h)],[81,70,42,1],1,6,.13,False)
# Acentos alrededor del mineral, fuera de las rutas.
for x in (855,5480):
 for k in range(26):
  a=tau*k/26
  brote(x+U(-104,102),480*sin(a),U(20,83),7 if k%4==0 else 3)
  grava(x+U(-153,112),492*sin(a),U(15,38))
finish('Colonia')
def tela(o,a,b):
 rows=[]
 for i in range(11):
  v=i/5-1;row=[]
  for j in range(11):
   u=j/5-1;row.append(V(o)+V(a)*u+V(b)*v+V((28*sin(3*v),23*cos(4*u),-104*(1-u*u)*(1-v*v))))
  rows.append(row)
 surf(rows,closed=False)
for s in (-1,1):
 for x in [230,1740,3110,4510,6040,7720,8970]:
  tela((x,s*1660,U(526,818)),(U(550,810),s*U(-200,200),U(-160,180)),(103,s*185,665))
 for x in (1130,2770,4560,6290,8350):
  tela((x,1320*s,1040),(128,s*702,24),(U(-235,243),0,631))
tela((820,0,664),(0,819,-131),(130,0,688))
tela((5390,0,727),(0,972,153),(-117,0,740))
finish('Hilo')
(D/'Mallas.json').write_text(json.dumps(assets,indent=2))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Estratos.blend'),compress=True)
print('ESTRATOS_OK',sum(a['tris'] for a in assets.values()))
