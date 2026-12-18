"""Blender 5.3, unidades en cm. Ejecutar con blender -b -P CrearBotin.py."""
import bpy as b, math as m
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parent
b.ops.wm.read_factory_settings(use_empty=True)
scene=b.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
mats={}
for name,c in zip(('Grafito','Metal','Oro','FrascoAmbar','Lampara','Banda'),[(.026,.044,.08),(.18,.26,.35),(.74,.44,.14),(.92,.19,.014),(.58,.96,1),(.04,.8,.63)]):
 mat=b.data.materials.new(name);mat.diffuse_color=(*c,1);mat.metallic=.65;mat.roughness=.33;mats[name]=mat
parts=[]
def piece(p,dim,k,bevel=0,rot=0,n=0):
 if n:b.ops.mesh.primitive_cylinder_add(vertices=n,radius=.5,depth=1)
 else:b.ops.mesh.primitive_cube_add(size=1)
 o=b.context.object;o.scale=dim;b.ops.object.transform_apply(location=False,rotation=False,scale=True)
 if bevel:
  mod=o.modifiers.new('Chaflan','BEVEL');mod.width=bevel;mod.segments=2;mod.harden_normals=True
  b.ops.object.modifier_apply(modifier=mod.name)
 o.location=p;o.rotation_euler.z=rot;o.data.materials.append(list(mats.values())[k]);parts.append(o);return o
def finish(name,offset):
 b.ops.object.select_all(action='DESELECT')
 for o in parts:o.select_set(True)
 b.context.view_layer.objects.active=parts[0];b.ops.object.join()
 o=b.context.object;o.name='SM_Bio_'+name
 b.ops.object.transform_apply(location=True,rotation=True,scale=True)
 b.ops.export_scene.fbx(filepath=str(out/(o.name+'.fbx')),use_selection=True,object_types={'MESH'},apply_unit_scale=True,bake_anim=False,axis_forward='-Y',axis_up='Z',use_triangles=True)
 o.location=offset;parts.clear()
# Mina de presión con aro segmentado, garras y sensor.
def radial(i,n,r,z,size,k,bevel=0):
 a=2*m.pi*i/n
 return piece((r*m.cos(a),r*m.sin(a),z),size,k,bevel,a)
for z,w,h,k in [(4,78,8,0),(8,74,3,2),(11,68,5,1),(15,54,4,0),(17,38,4,3),(20,27,4,0),(23,18,5,3),(26,10,2,4)]:
 piece((0,0,z),(w,w,h),k,1,0,16)
for i in range(8):
 radial(i,8,35,8,(24,14,13),0,2)
 radial(i,8,33,15,(18,10,3),2,1)
 radial(i,8,37,17,(4,10,2),0)
 radial(i,8,24,18,(7,8,4),1,1)
 radial(i+.5,8,29,15,(6,12,3),3,1)
finish('Mina',(0,200,0))
# Anillo de peligro de radio unitario 100 cm
for i in range(40):radial(i,40,98,0,(4,13,1.6),3)
finish('Cerco',(260,200,0))
def crystal(p,v,r,k):
 axis=Vector(v)
 b.ops.mesh.primitive_cone_add(vertices=5,radius1=r,radius2=r*.67,depth=axis.length*.68,location=Vector(p)+axis*.34)
 def align():
  o=b.context.object;o.rotation_euler=axis.to_track_quat('Z','Y').to_euler();o.data.materials.append(list(mats.values())[k]);parts.append(o)
 align()
 b.ops.mesh.primitive_cone_add(vertices=5,radius1=r*.67,radius2=0,depth=axis.length*.32,location=Vector(p)+axis*.84)
 align()
# Caparazón dorsal y crestas minerales
for j in range(4):
 x=-52+j*23
 for s in [-1,1]:
  plate=piece((x,s*25,26),(31,57-j*4,14),0,5,s*.28)
  plate.rotation_euler.x=-s*.39
  piece((x-6,s*25,34),(5,55-j*4,4),2,1,s*.28).rotation_euler.x=-s*.39
  crystal((x,s*33,29),(-32,s*(28+5*j),35+j*12),12,5)
  crystal((x+5,s*40,24),(-12,s*32,12),6,4)
 crystal((x,0,29),(-18,0,28+j*8),10,2)
finish('Corona',(0,0,0))
for s in [-1,1]:
 crystal((0,s*24,4),(29,s*31,46),10,2)
 crystal((10,s*22,8),(22,s*16,31),6,5)
 piece((26,s*17,14),(17,36,11),0,3,s*.17).rotation_euler.x=s*.39
 piece((35,s*17,14),(4,29,5),5,1,s*.17).rotation_euler.x=s*.39
crystal((27,0,21),(24,0,34),10,5)
finish('Yelmo',(0,-170,0))
crystal((-26,0,0),(52,0,0),11,5)
crystal((-12,0,0),(44,0,0),6,4)
finish('Esquirla',(170,0,0))
b.ops.wm.save_as_mainfile(filepath=str(out/'Nido.blend'),compress=True)
