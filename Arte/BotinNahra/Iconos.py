import bpy as b,sys
from pathlib import Path
from mathutils import Vector as V
s=b.context.scene
D=Path(sys.argv[sys.argv.index('--')+1])
D.mkdir(exist_ok=False)
s.render.film_transparent=True
s.render.resolution_x=s.render.resolution_y=256
s.render.image_settings.color_mode='RGBA'
s.cycles.samples=12
for name in ['Colmillo','Matriarca','Corazon']:
 o=b.data.objects['SM_'+name]
 for q in s.objects:
  if q.type=='MESH':q.hide_render=q!=o
 o.location=(0,0,0)
 if name=='Colmillo':o.rotation_euler.y=.76
 s.camera.data.ortho_scale={'Colmillo':64,'Matriarca':58,'Corazon':42}[name]
 s.render.filepath=str(D/('T_'+name+'.png'))
 b.ops.render.render(write_still=True)
print('ICONOS_NAHRA_OK')
