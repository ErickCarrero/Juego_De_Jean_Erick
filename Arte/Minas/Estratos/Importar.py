import unreal as u
from pathlib import Path
import json
folder=Path(__file__).resolve().parent
target='/Game/Minas'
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
for name,d in json.loads((folder/'Mallas.json').read_text()).items():
 tag=d['tag']
 keymat='M_E9_'+tag
 mat=lib.load_asset(target+'/'+keymat) if lib.does_asset_exist(target+'/'+keymat) else tools.create_asset(keymat,target,u.Material,u.MaterialFactoryNew())
 mat.modify();mel.delete_all_material_expressions(mat)
 mat.set_editor_property('two_sided',True)
 if tag=='Hilo':
  mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
  mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 for i,(key,kind) in enumerate([('Color','COLOR'),('ORM','MASKS'),('Normal','NORMAL'),('Luz','COLOR')]):
  if tag=='Hilo' and i!=3:continue
  if i==3 and tag not in ['Colonia','Hilo']:continue
  tx=load('T_E9_'+tag+('' if tag=='Hilo' else '_'+key)+'.png')
  if i in (1,2):
   tx.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if i==1 else u.TextureCompressionSettings.TC_NORMALMAP)
   tx.set_editor_property('srgb',False)
  if i==2:tx.set_editor_property('flip_green_channel',True)
  save(tx)
  node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-640,i*290-480)
  node.set_editor_property('texture',tx);node.set_editor_property('sampler_type',getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
  if i==3:
   mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-280,385);mul.set_editor_property('const_b',1.35 if tag=='Hilo' else 2.05)
   assert mel.connect_material_expressions(node,'RGB',mul,'A')
   assert mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
  elif i==0 and tag=='Piso':
   polvo=load('T_E9_Polvo.png')
   save(polvo)
   fino=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-650,-805)
   fino.set_editor_property('texture',polvo)
   uv=mel.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-960,-805)
   uv.set_editor_property('u_tiling',23.0)
   uv.set_editor_property('v_tiling',9.8)
   assert mel.connect_material_expressions(uv,'',fino,'UVs')
   gain=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-365,-805)
   gain.set_editor_property('const_b',2.)
   assert mel.connect_material_expressions(fino,'RGB',gain,'A')
   mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-165,-550)
   assert mel.connect_material_expressions(node,'RGB',mul,'A')
   assert mel.connect_material_expressions(gain,'',mul,'B')
   assert mel.connect_material_property(mul,'',u.MaterialProperty.MP_BASE_COLOR)
  else:
   for ch,prop in [[('RGB','BASE_COLOR')],[('G','ROUGHNESS'),('B','METALLIC'),('R','AMBIENT_OCCLUSION')],[('RGB','NORMAL')]][i]:
    assert mel.connect_material_property(node,ch,getattr(u.MaterialProperty,'MP_'+prop))
 mel.recompile_material(mat);save(mat)
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 mesh.set_material(0,mat)
 save(mesh)
u.log('ESTRATOS_IMPORT_OK')
