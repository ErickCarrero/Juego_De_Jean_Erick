import bpy as b, sys
from pathlib import Path
from mathutils import Vector
from math import isfinite
D=Path(sys.argv[-1])
for g,frames in [('Filo',[8,14,22,216,424,2608]),('Archer',[11,38,204,414]),('Fauna',[1,8,14])]:
 b.ops.wm.open_mainfile(filepath=str(D/g/('Acciones.blend' if g=='Fauna' else g+'.blend')))
 s=b.context.scene
 s.render.engine='BLENDER_WORKBENCH'
 s.render.resolution_x=440;s.render.resolution_y=350;s.render.resolution_percentage=100
 s.render.image_settings.file_format='PNG'
 sh=s.display.shading
 sh.light='STUDIO';sh.color_type='SINGLE';sh.single_color=(.73,.67,.54);sh.show_cavity=True;sh.show_shadows=True
 sh.show_specular_highlight=True
 s.render.film_transparent=False
 cam=b.data.cameras.new('Prueba');o=b.data.objects.new('Vista',cam);s.collection.objects.link(o);s.camera=o
 cam.type='ORTHO';cam.clip_end=5000;cam.ortho_scale=344
 if g=='Fauna':
  for n in ['Acechador','Polilla','Fundidor']:
   a=b.data.objects[n].find_armature()
   a.animation_data_create();a.animation_data.action=b.data.actions['AN_'+n+'_Ataque']
  cam.ortho_scale=940
 else:
  a=b.data.objects['Armature']
  for m in s.timeline_markers:
   s.frame_set(m.frame)
   for bone in a.pose.bones:
    assert all(isfinite(v) for v in bone.head),m.name
   print('CHECK',m.name,round(a.pose.bones['head'].head.z,1))
 for f in frames:
  s.frame_set(f)
  center=Vector((0,0,95)) if g=='Fauna' else a.pose.bones['root'].head+Vector((0,0,94))
  o.location=center+Vector((-362,-605,120))
  o.rotation_euler=(center-o.location).to_track_quat('-Z','Y').to_euler()
  s.render.filepath=str(D/(g+str(f)+'.png'))
  b.ops.render.render(write_still=True)
print('VISTAS_OK')
