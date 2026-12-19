"""Ejecutar en Blender con Nacar.blend. No guardar los modificadores en el original."""
import bpy,json
from pathlib import Path
D=Path(__file__).resolve().parent
assets=json.loads((D/'Mallas.json').read_text())
assert Path(bpy.data.filepath).resolve()==D/'Nacar.blend'
out={}
for name,meta in assets.items():
 if name.endswith(('Nido','Laja','Velo')):continue
 o=bpy.data.objects[name]
 m=o.data
 m.calc_loop_triangles()
 assert len(m.loop_triangles)==meta['tris']
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 mod=o.modifiers.new('LOD1','DECIMATE')
 mod.ratio=.58 if name.endswith('Geoda') else .49
 mod.use_collapse_triangulate=True
 try:
  lod=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
  lod.calc_loop_triangles()
  count=len(lod.loop_triangles)
  assert .40*meta['tris']<count<.70*meta['tris']
  print(name,count)
  bpy.ops.export_scene.fbx(filepath=str(D/(name+'_LOD1.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP',use_mesh_modifiers=True)
  out[name]=count
 finally:o.modifiers.remove(mod)
(D/'Detalle.json').write_text(json.dumps(out,indent=2))
print('NACAR_LOD_OK',sum(out.values()))
