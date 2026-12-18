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
piece((0,0,31),(138,82,58),0,7)
for z in (9,56):piece((0,0,z),(144,87,9),1,3)
for s in (-1,1):
 for x in (-55,55):
  piece((x,s*41,33),(17,7,54),1,3)
  piece((x,s*45,32),(10,3,36),2,1)
  for z in (20,44):piece((x,s*47,z),(5,5,3),0,0,0,8).rotation_euler.x=m.pi/2
 piece((0,s*42,33),(82,4,33),1,3)
 piece((0,s*45,33),(67,3,22),0,2)
 for x in (-22,22):
  for z in (28,33,38):piece((x,s*47,z),(19,2,2),5,.4)
 piece((0,s*48,40),(19,7,28),2,2)
 piece((0,s*52,40),(10,2,16),0,1)
 piece((0,s*54,41),(4,2,10),5,.5)
 for y in (-28,28):piece((s*54,y,4),(23,24,8),0,2)
finish('Cofre',(0,0,0))
piece((0,0,13),(143,87,26),1,8)
piece((0,0,1),(141,86,4),5,1)
for x in (-55,55):
 piece((x,0,14),(17,90,29),2,4)
 piece((x,0,28),(10,65,3),0,1)
piece((0,0,26),(62,39,4),0,2)
for i in range(-1,2):piece((15*i,0,29),(8,23,3),5,1,-.4)
finish('Tapa',(0,0,61))
for z,r,k in ((1,250,0),(3,238,1),(5,193,0),(7,96,1),(9,68,3),(11,40,0)):
 piece((0,0,z),(r,r,3),k,1,0,32)
for i in range(16):
 a=i*m.pi/8
 def radial(r,z,d,k,ang=0):return piece((r*m.cos(a),r*m.sin(a),z),d,k,.7,a+ang)
 radial(108,6,(15,33,4),3 if i%2 else 2)
 radial(72,7,(41,10,4),1,.35)
 radial(48,9,(6,11,4),3)
 if not i%2:radial(109,9,(7,7,4),0)
for i in range(3):piece((0,(i-1)*9,13),(19,4,2),3,.5)
finish('Trampa',(0,204,0))
for i in range(8):
 a=i*m.pi/4;piece((0,10*m.cos(a),15+10*m.sin(a)),(6,5,9),5,1,0).rotation_euler.x=a
piece((0,0,-4),(5,6,24),2,1)
for z,l in ((-13,13),(-6,9)):piece((0,4,z),(6,l,5),5,.7)
finish('Llave',(118,0,33))
# Trayectoria de la pieza en el espacio del personaje, suave al tocar y al asentarse.
b.ops.object.empty_add(type='PLAIN_AXES');ctrl=b.context.object;ctrl.name='Recogida'
for f,v in ((1,(0,0,0)),(5,(0,0,-9)),(10,(.46,5,-4)),(16,(1,2,2)),(20,(1,0,0))):
 ctrl.location=v;ctrl.keyframe_insert(data_path='location',frame=f)
scene.frame_end=20;scene.render.fps=48
lines=['#pragma once','// Blender: Recogida. X = avance, Y = arco vertical, Z = ajuste de las manos.','static constexpr float CurvaBotin[][3]={']
for f in range(1,21):
 scene.frame_set(f);lines.append('    {'+', '.join('%.5ff'%v for v in ctrl.location)+'},')
(out/'CurvaBotin.h').write_text('\n'.join(lines+['};','']),encoding='utf8')
scene.frame_set(1)
b.ops.wm.save_as_mainfile(filepath=str(out/'Botin.blend'),compress=True)
