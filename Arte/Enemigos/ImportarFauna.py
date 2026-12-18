import unreal as u
from pathlib import Path
import json
folder=Path(globals().get('directorio_fuente', Path(__file__).resolve().parent))
target='/Game/Fauna'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
mel=u.MaterialEditingLibrary
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
def save(o):
 if not lib.save_loaded_asset(o,only_if_is_dirty=False):raise RuntimeError(str(o))
def load(f,op=None):
 task=u.AssetImportTask();task.filename=str(folder/f);task.destination_path=target
 task.automated=True;task.replace_existing=True;task.replace_existing_settings=True;task.save=True
 if op:task.options=op
 tools.import_asset_tasks([task])
 paths=list(task.imported_object_paths)
 if not paths:raise RuntimeError(f)
 return u.load_asset(paths[0])
dest='/Game/Fauna/M_Fauna'
target='/Game/Fauna'
mat=lib.load_asset(dest) if lib.does_asset_exist(dest) else tools.create_asset('M_Fauna',target,u.Material,u.MaterialFactoryNew())
mat.set_editor_property('used_with_skeletal_mesh',True)
mat.set_editor_property('used_with_instanced_static_meshes',True)
mat.set_editor_property('two_sided',True)
mel.delete_all_material_expressions(mat)
for j,k in enumerate(['Color','Luz','Normal','ORM']):
 tex=load('T_Fauna_'+k+'.png')
 if k=='Normal':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP);tex.set_editor_property("flip_green_channel",True)
 if k=='ORM':tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 tex.set_editor_property('srgb',k in ('Color','Luz'));save(tex)
 node=mel.create_material_expression(mat,u.MaterialExpressionTextureSample,-730,j*280)
 node.set_editor_property('texture',tex)
 node.set_editor_property('sampler_type',{'Normal':u.MaterialSamplerType.SAMPLERTYPE_NORMAL,'ORM':u.MaterialSamplerType.SAMPLERTYPE_MASKS}.get(k,u.MaterialSamplerType.SAMPLERTYPE_COLOR))
 if k=='ORM':
  mel.connect_material_property(node,'R',u.MaterialProperty.MP_AMBIENT_OCCLUSION);mel.connect_material_property(node,'G',u.MaterialProperty.MP_ROUGHNESS);mel.connect_material_property(node,'B',u.MaterialProperty.MP_METALLIC)
 elif k=='Luz':
  mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-320,280);mul.set_editor_property('const_b',2.0)
  mel.connect_material_expressions(node,'RGB',mul,'A');mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 else:mel.connect_material_property(node,'RGB',u.MaterialProperty.MP_NORMAL if k=='Normal' else u.MaterialProperty.MP_BASE_COLOR)
mel.recompile_material(mat);save(mat)

for f in sorted((folder/'FBX').glob('*.fbx')):
 if '_LOD' in f.stem:continue
 sk=f.name.startswith('SKM')
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=sk,import_animations=False,import_materials=False,import_textures=False,create_physics_asset=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH).items():op.set_editor_property(k,v)
 if not sk:
  opt=op.get_editor_property('static_mesh_import_data')
  opt.set_editor_property('auto_generate_collision',False)
  opt.set_editor_property('generate_lightmap_u_vs',False)
  opt.set_editor_property('combine_meshes',True)
 if sk and lib.does_asset_exist(target+'/'+f.stem+'_Skeleton'):
  op.set_editor_property('skeleton',u.load_asset(target+'/'+f.stem+'_Skeleton'))
 load(f,op)
 mesh=u.load_asset(target+'/'+f.stem)
 if sk:
  mesh.set_editor_property('materials',[u.SkeletalMaterial(material_interface=mat,material_slot_name=r.get_editor_property('material_slot_name')) for r in mesh.get_editor_property('materials')])
  skeleton=mesh.get_editor_property('skeleton')
  save(skeleton)
 else:mesh.set_material(0,mat)
 save(mesh)
 u.log('FAUNA_MEDIDA '+f.stem+' '+str(mesh.get_bounds() if sk else mesh.get_bounding_box()))
 lod=str(f.with_name(f.stem+'_LOD1.fbx'))
 sub=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem if sk else u.StaticMeshEditorSubsystem)
 if not sub:sub=u.EditorStaticMeshLibrary
 if sub.import_lod(mesh,1,lod)!=1:raise RuntimeError(lod)
 save(mesh)
 if not sk:continue
 clips=sorted((folder/'Acciones').glob('AN_'+f.stem[4:]+'_*.fbx'))
 assert len(clips)==7
 for file in clips:
  op=u.FbxImportUI()
  for k,v in dict(import_mesh=False,import_as_skeletal=True,import_animations=True,import_materials=False,import_textures=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_ANIMATION,original_import_type=u.FBXImportType.FBXIT_SKELETAL_MESH,skeleton=skeleton).items():op.set_editor_property(k,v)
  ad=op.get_editor_property('anim_sequence_import_data')
  ad.set_editor_property('animation_length',u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
  ad.set_editor_property('remove_redundant_keys',False);ad.set_editor_property('import_custom_attribute',False)
  ad.set_editor_property('use_default_sample_rate',False);ad.set_editor_property('custom_sample_rate',60)
  seq=u.load_asset(target+"/"+file.stem) if lib.does_asset_exist(target+"/"+file.stem) else load(file,op)
  assert isinstance(seq,u.AnimSequence) and seq.get_play_length()>.2
  save(seq)
u.log('FAUNA_IMPORT_OK')
