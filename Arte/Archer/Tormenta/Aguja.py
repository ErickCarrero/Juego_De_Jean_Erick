"""Blender 5.3. Punta en el origen y eje X positivo en Unreal."""
import bpy as b,sys
from math import sin,cos,tau
from pathlib import Path
b.ops.wm.read_factory_settings(use_empty=True)
d=Path(sys.argv[-1]);d.mkdir(exist_ok=False)
b.context.scene.unit_settings.scale_length=.01
v=[];f=[];slots=[]
def tira(fn,n,k):
 for j in range(n+1):
  x,a,r,w,h=fn(j/n)
  for dr,dt in ((w,0),(0,h),(-w,0),(0,-h)):
   v.append(((r+dr)*cos(a)-dt*sin(a),-x,(r+dr)*sin(a)+dt*cos(a)))
  p=len(v)-4
  if j:
   for l in range(4):
    q=(l+1)%4
    f.append((p+l-4,p+q-4,p+q,p+l));slots.append(k)
tira(lambda u:(-200+199.97*u,0,0,.04+2.4*sin(u*3.14159)**.5,.04+2.4*sin(u*3.14159)**.5),48,0)
for j in range(3):
 a=j*tau/3
 tira(lambda u:(-176+134*u,a+u*9,3+5*sin(u*3.14159),.02+1.5*sin(u*3.14159),.04+sin(u*3.14159)),48,1)
 tira(lambda u:(-97+96.98*u,a+u*.94,1+19*(1-u)**1.3, .02+6*sin(u*3.14159)**.9,.03+2*sin(u*3.14159)),30,1)
 tira(lambda u:(-74+73*u,a+u*.94,2+19*(1-u)**1.3, .02+1.1*sin(u*3.14159),.03+.85*sin(u*3.14159)),24,0)
 tira(lambda u:(-54+52*u,a+1.14,1+10*sin(u*3.14159)**.8,.03+2*sin(u*3.14159),.02+sin(u*3.14159)),20,0)
 tira(lambda u:(-198+37*u,a,2+7*(1-u),.1+2*sin(u*3.14159),.03+.9*sin(u*3.14159)),12,1)
m=b.data.meshes.new('SM_Aguja');m.from_pydata(v,[],f);m.update()
o=b.data.objects.new(m.name,m);b.context.scene.collection.objects.link(o)
for name,color in [('Nucleo',(.95,.81,1,1)),('Aletas',(.26,.03,.81,1))]:
 mat=b.data.materials.new(name);mat.diffuse_color=color;m.materials.append(mat)
for p,k in zip(m.polygons,slots):p.material_index=k
o.select_set(True);b.context.view_layer.objects.active=o
b.ops.object.mode_set(mode='EDIT');b.ops.mesh.select_all(action='SELECT');b.ops.mesh.normals_make_consistent(inside=False);b.ops.uv.smart_project();b.ops.object.mode_set(mode='OBJECT')
b.ops.export_scene.fbx(filepath=str(d/'SM_Aguja.fbx'),use_selection=True,mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z')
b.ops.wm.save_as_mainfile(filepath=str(d/'Aguja.blend'))
print('AGUJA_OK')
