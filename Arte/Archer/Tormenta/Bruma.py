import bpy as b,sys
from pathlib import Path
from mathutils import noise,Vector
b.ops.wm.read_factory_settings(use_empty=True)
b.context.scene.unit_settings.scale_length=.01
d=Path(sys.argv[-1]);d.mkdir(exist_ok=False)
b.ops.mesh.primitive_ico_sphere_add(subdivisions=3,radius=1)
o=b.context.object;o.name='SM_Bruma'
for v in o.data.vertices:
 n=v.co.copy()
 v.co=n*(48+12*noise.noise(n*2.2)+5*noise.noise(n*5.2))
 v.co.z*=.83
for p in o.data.polygons:p.use_smooth=True
b.ops.export_scene.fbx(filepath=str(d/'SM_Bruma.fbx'),use_selection=True,mesh_smooth_type='FACE')
b.ops.wm.save_as_mainfile(filepath=str(d/'Bruma.blend'))
