"""Exporta copias independientes. No guarda cambios en el archivo maestro."""
import bpy as b,sys,json
from pathlib import Path
out=Path(sys.argv[sys.argv.index('--')+1])
out.mkdir(parents=True,exist_ok=False)
tests={}
for o in b.context.scene.objects:
 if o.type=='ARMATURE':o.name='Base_'+o.name
for name in ('Acechador','Fundidor','Polilla','Escoria','Aguja','Aturdimiento','Savia','Chispas','Polvo'):
 o=b.data.objects[name]
 a=o.find_armature()
 if a:
  a.hide_set(False)
  a.location=(0,0,0)
  a.name='Armature'
 else:o.location=(0,0,0)
 b.ops.object.select_all(action='DESELECT')
 b.context.view_layer.objects.active=o
 o.select_set(True)
 if a:a.select_set(True)
 for level in (0,1):
  if level:
   mod=o.modifiers.new('Reduccion','DECIMATE')
   mod.ratio=.52 if a else (.85 if name in ('Polvo','Chispas') else .64)
   b.ops.object.modifier_move_to_index(modifier=mod.name,index=0)
   b.ops.object.modifier_apply(modifier=mod.name)
  b.context.view_layer.update()
  key=('SKM_' if a else 'SM_')+name+('_LOD1' if level else '')
  o.data.calc_loop_triangles()
  tests[key]=(len(o.data.loop_triangles),list(o.dimensions),len(a.data.bones) if a else 0)
  b.ops.export_scene.fbx(filepath=str(out/(key+'.fbx')),use_selection=True,object_types={'ARMATURE','MESH'},global_scale=1,apply_unit_scale=True,add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',use_mesh_modifiers=False,path_mode='STRIP')
 if a:a.name='Rig_'+name
for key,(tris,dims,bones) in tests.items():
 b.ops.wm.read_factory_settings(use_empty=True)
 b.context.scene.unit_settings.scale_length=.01
 b.ops.import_scene.fbx(filepath=str(out/(key+'.fbx')))
 o,=[o for o in b.context.scene.objects if o.type=='MESH']
 o.data.calc_loop_triangles()
 assert len(o.data.loop_triangles)==tris and o.data.uv_layers.active,key
 assert max(abs(i-j) for i,j in zip(o.dimensions,dims))<.05,(key,o.dimensions,dims)
 if bones:
  assert len(o.find_armature().data.bones)==bones
  assert all(abs(1-sum(g.weight for g in v.groups))<.001 for v in o.data.vertices),key
 assert not b.data.actions
 if key.endswith('_LOD1'):assert tris<tests[key[:-5]][0],key
(out/'Control.json').write_text(json.dumps(tests,indent=2)+'\n')
print('FBX_FAUNA_OK',len(tests))
