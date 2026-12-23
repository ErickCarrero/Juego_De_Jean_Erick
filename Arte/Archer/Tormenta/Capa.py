"""Huesos con física para la capa y las cintas del cuello de Archer.
blender -b Arte/Archer/Tormenta/Viento.blend -P Arte/Archer/Tormenta/Capa.py
Lee Viento.blend sin modificarlo y escribe Capa.blend y SKM_EclipseViento.fbx. Las cadenas las mueve ABP_Filo."""
import bpy
from pathlib import Path
from mathutils import Vector
D=Path(__file__).resolve().parent
o=bpy.data.objects['SKM_EclipseViento'];a=o.parent
sm=lambda t:(lambda q:q*q*(3-2*q))(max(0.,min(1.,t)))
kb=o.data.shape_keys.key_blocks
for k in kb:
 k.value=0
 if k.id_data.animation_data:k.id_data.animation_data_clear()
base=[Vector(d.co) for d in kb['Basis'].data]
dif={n:[kb[n].data[i].co-base[i] for i in range(len(base))] for n in ('Caida','Vuelo','Sesgo','Onda')}
mueve=[i for i in range(len(base)) if any(dif[n][i].length>1e-4 for n in dif)]
# Las cintas son las únicas piezas que bajan más de 5 cm con la forma Caida.
veci=[[] for _ in base]
for e in o.data.edges:
 i,j=e.vertices;veci[i].append(j);veci[j].append(i)
visto=set();cintas=[]
for i in mueve:
 if i in visto or dif['Caida'][i].z>-6:continue
 isla=set();pila=[i]
 while pila:
  q=pila.pop()
  if q in isla:continue
  isla.add(q);pila+=veci[q]
 visto|=isla;cintas.append(isla)
print('CINTAS',[(len(c),round(sum(base[i].z for i in c)/len(c),1)) for c in cintas])
assert 1<=len(cintas)<=4
decinta=set().union(*cintas)
Z=[137,111,84,57,30]
def centro(x,z,ancho,alto):
 q=[base[i] for i in mueve if i not in decinta and abs(base[i].x-x)<ancho and abs(base[i].z-z)<alto and base[i].y>6]
 return sum((p.y for p in q),0.)/len(q)
cadenas={}
for nombre,signo in (('manto_der',-1),('manto_medio',0),('manto_izq',1)):
 cadenas[nombre]=[Vector((signo*(15+3*k),centro(signo*(15+3*k),z,11,9),z)) for k,z in enumerate(Z)]
# Cada cinta se parte en cuatro tramos a lo largo de X, desde el nudo.
orden=sorted(cintas,key=lambda c:-sum(base[i].z for i in c)/len(c))
grupos=[orden[0],set().union(*orden[1:])] if len(orden)>1 else [orden[0]]
for n,c in zip(('lazo_a','lazo_b'),grupos):
 xs=[base[i].x for i in c];x0,x1=max(xs),min(xs);arts=[]
 for k in range(5):
  x=x0+(x1-x0)*k/4
  q=[base[i] for i in c if abs(base[i].x-x)<4] or [min((base[i] for i in c),key=lambda p:abs(p.x-x))]
  arts.append(sum(q,Vector())/len(q))
 cadenas[n]=arts
bpy.ops.object.select_all(action='DESELECT');a.hide_set(False);a.select_set(True);bpy.context.view_layer.objects.active=a
bpy.ops.object.mode_set(mode='EDIT')
for n,arts in cadenas.items():
 previo=a.data.edit_bones['spine_05']
 giro=(arts[-1]-arts[0]).normalized().cross(Vector((1,0,0)) if n[0]=='m' else Vector((0,0,1))).normalized()
 for k in range(4):
  b=a.data.edit_bones.new(f'{n}_{k+1:02d}');b.head=arts[k];b.tail=arts[k+1];b.align_roll(giro)
  b.parent=previo;b.use_connect=k>0;b.use_deform=True;previo=b
 print('CADENA',n,[tuple(round(q,1) for q in p) for p in arts])
bpy.ops.object.mode_set(mode='OBJECT')
g={x.name:x for x in o.vertex_groups}
for n in cadenas:
 for k in range(4):g[f'{n}_{k+1:02d}']=o.vertex_groups.new(name=f'{n}_{k+1:02d}')
nom={x.index:x.name for x in o.vertex_groups}
def tramos(s):
 """Pesos de los cuatro huesos para la posición s (0..4), mezclados cerca de cada articulación."""
 s=max(0.,min(3.999,s));k=int(s);f=s-k
 if f<.35 and k>0:w=.5+.5*sm(f/.35);return {k:w,k-1:1-w}
 if f>.65 and k<3:w=1-.5*sm((f-.65)/.35);return {k:w,k+1:1-w}
 return {k:1.}
listas=[f'{n}' for n in ('manto_der','manto_medio','manto_izq')]
cuenta=0
for i in mueve:
 p=base[i];nuevo={}
 if i in decinta:
  n='lazo_a' if i in grupos[0] else 'lazo_b';A=cadenas[n]
  s=4*(p.x-A[0].x)/(A[-1].x-A[0].x);w=sm(s/.5)
  for k,q in tramos(s).items():nuevo[f'{n}_{k+1:02d}']=q*w
 else:
  w=sm((139-p.z)/24)*sm((p.y-1)/15)
  if w<.01:continue
  s=next((k+(Z[k]-p.z)/(Z[k]-Z[k+1]) for k in range(4) if p.z>Z[k+1]),4.) if p.z<Z[0] else 0.
  c=max(0.,min(1.999,p.x/22+1));k0=int(c);f=sm(c-k0)
  for col,q in ((k0,1-f),(k0+1,f)):
   for k,r in tramos(s).items():
    if q*r*w>.01:nuevo[f'{listas[col]}_{k+1:02d}']=q*r*w
 resto=1-sum(nuevo.values())
 previos=[(x.group,x.weight) for x in o.data.vertices[i].groups]
 for q,r in previos:
  if r*resto<.01:o.vertex_groups[q].remove([i])
  else:o.vertex_groups[q].add([i],r*resto,'REPLACE')
 for n,r in nuevo.items():g[n].add([i],r,'REPLACE')
 cuenta+=1
# Las cintas dependen solo de la física; la capa conserva sus formas de viento por debajo.
for n in dif:
 for i in decinta:kb[n].data[i].co=base[i]
print('CAPA_PESOS',cuenta)
bpy.ops.object.select_all(action='DESELECT')
for x in (a,o):x.select_set(True)
bpy.context.view_layer.objects.active=a
bpy.ops.export_scene.fbx(filepath=str(D/'SKM_EclipseViento.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,bake_anim=False,use_armature_deform_only=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,path_mode='STRIP')
bpy.ops.wm.save_as_mainfile(filepath=str(D/'Capa.blend'),compress=True)
print('CAPA_OK')
