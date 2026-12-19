"""Versiones de juego a partir del editable. No se guarda sobre las mallas maestras."""
import bpy,json
from pathlib import Path
D=Path(__file__).resolve().parent
assets=json.loads((D/'Maestras.json').read_text())
assert Path(bpy.data.filepath).resolve()==D/'Remache.blend'
mallas={};lods={}
for name,meta in assets.items():
 o=bpy.data.objects[name];o.hide_set(False);o.hide_render=False
 original=o.matrix_world.copy()
 o.matrix_world.identity()
 o.data.calc_loop_triangles()
 n=len(o.data.loop_triangles)
 assert n==meta['tris']
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
 tope=784 if 'Rueda' in name else 2980
 base=min(n,tope)
 for nivel,destino in enumerate((base,int(base*.46))):
  mod=o.modifiers.new('LOD'+str(nivel),'DECIMATE')
  mod.ratio=destino/n;mod.use_collapse_triangulate=True
  try:
   m=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
   m.calc_loop_triangles();cuenta=len(m.loop_triangles)
   assert destino*.87<cuenta<destino*1.12,(name,nivel,cuenta)
   suf='_LOD1' if nivel else ''
   bpy.ops.export_scene.fbx(filepath=str(D/(name+suf+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE',path_mode='STRIP',use_mesh_modifiers=True)
   if nivel:lods[name]=cuenta
   else:mallas[name]=dict(tris=cuenta,tag=meta['tag'])
  finally:o.modifiers.remove(mod)
 o.matrix_world=original
 print(name,mallas[name]['tris'],lods[name])
(D/'Detalle.json').write_text(json.dumps(lods,indent=2))
(D/'Mallas.json').write_text(json.dumps(mallas,indent=2))
print('REMACHE_LOD_OK',sum(q['tris'] for q in mallas.values()),sum(lods.values()))
