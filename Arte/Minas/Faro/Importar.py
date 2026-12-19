import unreal as u
from pathlib import Path
import json,os
folder=Path(__file__).resolve().parent
target='/Game/Minas/Faro'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def save(o):
 if not lib.save_loaded_asset(o,only_if_is_dirty=False):raise RuntimeError(str(o))
def load(f,op=None):
 task=u.AssetImportTask();task.filename=str(folder/f);task.destination_path=target
 task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=False
 if op:task.options=op
 tools.import_asset_tasks([task])
 paths=list(task.imported_object_paths)
 if not paths:raise RuntimeError(f)
 return u.load_asset(paths[0])
usados={}
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
lods=json.loads((folder/'Detalle.json').read_text())
for name,d in json.loads((folder/'Mallas.json').read_text()).items():
 tag=d['tag']
 if os.getenv('VETA_PIEZA') and tag not in os.environ['VETA_PIEZA'].split(','):continue
 if tag in usados:
  mat=usados[tag]
 else:
  keymat='M_FO_'+tag
  mat=lib.load_asset(target+'/'+keymat) if lib.does_asset_exist(target+'/'+keymat) else tools.create_asset(keymat,target,u.Material,u.MaterialFactoryNew())
  mat.modify();mel.delete_all_material_expressions(mat)
  mat.set_editor_property('two_sided',True)
  for i,(key,kind) in enumerate([('Color','COLOR'),('ORM','MASKS'),('Normal','NORMAL'),('Luz','COLOR')]):
   tx=load('T_FO_'+tag+'_'+key+'.png')
   if i in (1,2):
    tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if i==1 else u.TextureCompressionSettings.TC_NORMALMAP)
    tx.set_editor_property('srgb',False)
   if i==2:tx.set_editor_property('flip_green_channel',True)
   save(tx)
   node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-640,i*290-480)
   node.set_editor_property('texture',tx);node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
   if i==3:
    mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-280,385);mul.set_editor_property('const_b',1.12 if tag=='Astillero' else 1.62)
    assert mel.connect_material_expressions(node,'RGB',mul,'A')
    assert mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
   else:
    for ch,prop in [[('RGB','BASE_COLOR')],[('G','ROUGHNESS'),('B','METALLIC'),('R','AMBIENT_OCCLUSION')],[('RGB','NORMAL')]][i]:
     assert mel.connect_material_property(node,ch,getattr(u.MaterialProperty,'MP_'+prop))
  mel.recompile_material(mat);save(mat)
 usados[tag]=mat
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 if name in lods:
  assert editor.import_lod(mesh,1,str(folder/(name+'_LOD1.fbx')))==1,name
  n=editor.get_number_verts(mesh,1)
  assert 0<n<editor.get_number_verts(mesh,0),name
  u.log('FARO_LOD1 %s %d'%(name,n))
 mesh.set_material(0,mat)
 save(mesh)
u.log('FARO_IMPORT_OK')
