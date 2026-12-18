import bpy as b, math,sys
from pathlib import Path
from mathutils import Vector,Quaternion
a=b.data.objects['Armature']
s=b.context.scene
def cerrar(f,presion):
 # El eje transversal de la palma se obtiene de los nudillos del personaje.
 bones=a.pose.bones
 eje=(bones['index_01_r'].bone.head_local-bones['pinky_01_r'].bone.head_local).normalized()
 for dedo,angulos in [('index',(38,55,32)),('middle',(44,56,35)),('ring',(49,58,34)),('pinky',(54,61,37)),('thumb',(12,23,16))]:
  for i,ang in enumerate(angulos,1):
   p=bones[f'{dedo}_0{i}_r']
   local=p.bone.matrix_local.to_3x3().inverted()@(eje if dedo!='thumb' else Vector((0,1,0)))
   p.rotation_mode='QUATERNION'
   p.rotation_quaternion=Quaternion(local,math.radians(ang*presion))
   p.keyframe_insert('rotation_quaternion',frame=f)
out=Path(sys.argv[-1])
out.mkdir(parents=True,exist_ok=False)
b.ops.object.select_all(action='DESELECT')
a.select_set(True);b.context.view_layer.objects.active=a
for m in s.timeline_markers:
 fin=m.frame+{'Filo_Corte1':44,'Filo_Corte2':44,'Filo_Corte3':60,'Filo_CorteFuerte':68,'Filo_CirculoFinal':52,'Filo_Paso':44}.get(m.name,0)
 if fin!=m.frame:
  for f,w in [(m.frame,.78),(m.frame+6,.96),(m.frame+14,1),(fin-6,.89),(fin,.78)]:cerrar(f,w)
  cerrar(m.frame-1,0)
  cerrar(fin+1,0)
  s.frame_start=m.frame;s.frame_end=fin
  b.ops.export_scene.fbx(filepath=str(out/(m.name+'.fbx')),object_types={'ARMATURE'},use_selection=True,add_leaf_bones=False,bake_anim=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,bake_anim_simplify_factor=0)
s.frame_start=0;s.frame_end=5220
s.frame_set(14)
b.ops.wm.save_as_mainfile(filepath=str(out/'Filo.blend'),compress=True)
print('AGARRE_OK')
