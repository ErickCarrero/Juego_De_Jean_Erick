"""Blender 5.3 -b -P Corona.py -- destino_nuevo"""
import bpy as b,sys
from math import sin,cos,pi
from pathlib import Path
b.ops.wm.read_factory_settings(use_empty=True)
d=Path(sys.argv[-1]);d.mkdir(exist_ok=False)
s=b.context.scene;s.unit_settings.scale_length=.01
verts=[];faces=[]
for j in range(3):
 for i in range(41):
  u=i/40
  a=2*pi*j/3+u*1.82
  w=sin(pi*u)**.75*(1+u*4)
  rad=87+13*u
  for dr,z in [(w,0),(0,w*.55),(-w,0),(0,-w*.55)]:
   verts.append(((rad+dr)*cos(a),(rad+dr)*sin(a),z+6*sin(3*a)))
  k=len(verts)-4
  if i:
   for q in range(4):
    h=(q+1)%4
    faces.append((k+q-4,k+h-4,k+h,k+q))
for i in range(26):
 a=i*2.4
 k=len(verts)
 for rad,da,z in [(103,-.009,0),(103,.009,0),(103,0,1.7),(111+24*(sin(i*75)**6),.036,4)]:
  verts.append((rad*cos(a+da),rad*sin(a+da),z))
 faces.extend([(k,k+1,k+2),(k,k+3,k+1),(k+1,k+3,k+2),(k+2,k+3,k)])
m=b.data.meshes.new('SM_Orla');m.from_pydata(verts,[],faces);m.update()
o=b.data.objects.new(m.name,m);s.collection.objects.link(o)
o.select_set(True);b.context.view_layer.objects.active=o
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.uv.smart_project();b.ops.object.mode_set(mode='OBJECT')
b.ops.export_scene.fbx(filepath=str(d/'SM_Orla.fbx'),use_selection=True,mesh_smooth_type='FACE')
b.ops.wm.save_as_mainfile(filepath=str(d/'Corona.blend'))
print('ORLA_OK')
