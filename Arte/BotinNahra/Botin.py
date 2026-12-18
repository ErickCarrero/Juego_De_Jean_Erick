"""Blender 5.3. Argumentos: repositorio y directorio de salida nuevo."""
import sys,math,json
from pathlib import Path
from math import sin,cos,tau,pi
import numpy as np
import bpy as b
from mathutils import Vector as V
root,D=map(Path,sys.argv[sys.argv.index('--')+1:])
D.mkdir(parents=True,exist_ok=False)
base=root/'Arte/Filo'
sys.argv=['blender','--',str(base/'SKM_Filo.fbx'),str(D)]
src=(base/'equipo.py').read_text(encoding='utf-8-sig')
exec(src[:src.index('# ---------------------------------------------------------------- PRUEBA: casco')])
s=scn
mat=b.data.materials.new('M_Fauna');mat.use_nodes=True
nt=mat.node_tree;bs=nt.nodes.get('Principled BSDF')
for k,p in [('Color','Base Color'),('Luz','Emission Color'),('Normal','Normal'),('ORM','Roughness')]:
 t=nt.nodes.new('ShaderNodeTexImage');t.image=b.data.images.load(str(root/'Arte/Enemigos'/('T_Fauna_'+k+'.png')))
 if k in ('Normal','ORM'):t.image.colorspace_settings.name='Non-Color'
 out=t.outputs[0]
 if k=='Normal':
  a=nt.nodes.new('ShaderNodeNormalMap');nt.links.new(out,a.inputs[1]);out=a.outputs[0]
 if k=='ORM':
  a=nt.nodes.new('ShaderNodeSeparateColor');nt.links.new(out,a.inputs[0]);out=a.outputs[1];nt.links.new(a.outputs[2],bs.inputs['Metallic'])
 nt.links.new(out,bs.inputs[p])
bs.inputs['Emission Strength'].default_value=1.6
fa=(root/'Arte/Enemigos/Fauna.py').read_text(encoding='utf-8-sig')
exec(fa[fa.index('verts=[];faces=[]'):fa.index('# Cazador')])
exec(fa[fa.index('def tendon'):fa.index('# Cuerpo continuo')])
bone='hand_r'
def point(d,y=0,z=0):
 return agarre*100+eje*d+u*y+v*z
u=eje.orthogonal().normalized();v=eje.cross(u)
ring([point(x) for x in [-14,-13,-11,17,19,21]],[1.4,2,1.5,1.6,3.9,3.5],6,8)
for j in range(8):pipe(point(-12+4*j),point(-11+4*j),1.7,1,6)
for i in (-1,1):
 tendon([point(17),point(19,i*6),point(26,i*8),point(35,i*5)],[3,2.5,1.6,.1],8,7)
L=(punta-agarre).length*100
for i,c,r in [(0,4,3.6),(-1,8,1.1),(1,5,.9)]:
 ring([point(21+(L-21)*j/18,6*(j/18)**3+i*2.5*(1-(j/18)**6)) for j in range(19)],[r*(1-.96*(j/18)**7) for j in range(19)],c,7,.25,u)
for j in range(6):spike(point(23+j*6,2),point(33+j*6,5),1.7,5)
finish('SKM_Colmillo',0)
bone='spine_03'
for k in range(4):
 for side in (-1,1):
  tendon([(0,17,140-k*6),(side*16,12,140-k*6),(side*21,-3,139-k*6),(side*13,-16,137-k*6),(0,-20,130-k*6)],[3,6,6,6,2],14 if k%2 else 4,9,.47,(0,0,1))
  tendon([(side*21,-3,136-k*6),(side*13,-17,134-k*6),(0,-20,128-k*6)],[.6,1,.2],8,6)
for side in (-1,1):
 for k in range(3):
  shell((side*8,14,118+k*8),(side*13,19,123+k*8),(side*17,22,135+k*8),5,5)
oval((0,-21,133),(4,2,6),11,9,7)
finish('SKM_Matriarca',0)
bone='spine_04'
oval((0,22,140),(7,5,9),3,12,9)
for side in (-1,1):
 for j in range(4):
  tendon([(0,20,144-j*3),(side*7,24,145-j*3),(side*4,27,141-j*3),(0,27,139-j*3)],[1,1.6,1,.2],8,6)
 tendon([(side*3,20,144),(side*12,15,149),(side*13,-4,151),(side*9,-18,142)],[1,2,2,1],1,7)
oval((0,27,140),(2,1,3),11,6,5)
finish('SKM_Corazon',0)
oval((0,0,0),(10,9,15),9,10,7,3)
for i in range(5):
 a=i*tau/5
 tendon([(0,0,-14),(10*cos(a),10*sin(a),-3),(8*cos(a),8*sin(a),10),(2,3,18)],[.4,1.4,1,.2],11,5)
finish('SM_Glandula',0)
oval((0,0,0),(13,12,18),8,12,9)
for j in range(6):
 a=tau*j/6
 shell((0,0,-17),(13*cos(a),13*sin(a),-6),(13*cos(a+.18),13*sin(a+.18),7+j%2*6),6,14,(-sin(a),cos(a),0),.38,6)
 oval((11*cos(a),10*sin(a),9),(2,2,3),5,5,4)
finish('SM_Huevo',0)
for o in list(s.objects):
 if o.type=='MESH' and o not in creatures:b.data.objects.remove(o,do_unlink=True)
nuevas=creatures[:3]
for o in nuevas:
 for vert in o.data.vertices:vert.co*=.01
 o.parent=A;o.modifiers.new('Armadura','ARMATURE').object=A
assert len(A.data.bones)==106
exec(src[src.index('scn.unit_settings.system = "METRIC"; scn.unit_settings.scale_length = 0.01'):])
cat={}
for j,o in enumerate(creatures):
 o.data.calc_loop_triangles();cat[o.name]=[len(o.data.loop_triangles),list(o.dimensions)]
 if j<3:
  assert all(g.name in A.data.bones for g in o.vertex_groups)
  assert all(abs(1-sum(g.weight for g in w.groups))<.001 for w in o.data.vertices)
  q=o.copy();q.data=o.data.copy();s.collection.objects.link(q);q.parent=None;q.modifiers.clear()
  q.matrix_world=o.matrix_world.copy();sel([q],q);b.ops.object.transform_apply(location=True,rotation=True,scale=True)
  ctr=sum([V(w) for w in q.bound_box],V())/8
  for w in q.data.vertices:w.co-=ctr
  q.name=o.name.replace('SKM','SM')
  if j==0:
   q.rotation_euler=eje.rotation_difference(V((0,0,1))).to_euler();sel([q],q);b.ops.object.transform_apply(location=False,rotation=True,scale=False)
  o.hide_render=True
 else:q=o
 sel([q],q)
 for lod in (0,1):
  if lod:
   m=q.modifiers.new('LOD','DECIMATE');m.ratio=.55
  b.ops.export_scene.fbx(filepath=str(D/(q.name+('_LOD1' if lod else '')+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
  if lod:q.modifiers.remove(m)
 q.location=((j-2)*57,0,0)
 if j==0:q.scale=(.63,)*3;q.rotation_euler.y=.46
 if j==2:q.rotation_euler.z=pi
(D/'Mallas.json').write_text(json.dumps(cat,indent=2))
s.world=b.data.worlds.new('Nido');s.world.color=(.023,.016,.04)
s.render.engine='CYCLES';s.cycles.samples=5;s.cycles.use_denoising=True
for loc,power,col in [((-100,-160,180),720000,(1,.77,.6)),((120,-100,50),280000,(.49,.77,1)),((0,90,60),500000,(.7,.5,1))]:
 b.ops.object.light_add(type='AREA',location=loc)
 l=b.context.object;l.data.energy=power;l.data.color=col;l.data.size=130;l.rotation_euler=(-V(loc)).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add(location=(0,-540,125));cam=b.context.object;cam.rotation_euler=(-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=290;s.camera=cam
s.render.resolution_x=1520;s.render.resolution_y=540;s.render.filepath=str(D/'Botin.png')
b.ops.file.pack_all();b.ops.wm.save_as_mainfile(filepath=str(D/'Botin.blend'),compress=True)
b.ops.render.render(write_still=True)
print('BOTIN_OK',cat)
