import unreal as u
from pathlib import Path
import json
folder=Path(globals().get('directorio_fuente', Path(__file__).resolve().parent))
target='/Game/BotinNahra'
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
mat=u.load_asset('/Game/Fauna/M_Fauna')
assert mat
for f in sorted(folder.glob('*.fbx')):
 if '_LOD' in f.stem:continue
 sk=f.name.startswith('SKM')
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=sk,import_animations=False,import_materials=False,import_textures=False,create_physics_asset=False,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH).items():op.set_editor_property(k,v)
 if not sk:
  opt=op.get_editor_property('static_mesh_import_data')
  opt.set_editor_property('auto_generate_collision',False)
  opt.set_editor_property('generate_lightmap_u_vs',False)
  opt.set_editor_property('combine_meshes',True)
 if sk:op.set_editor_property('skeleton',u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin'))
 load(f,op)
 mesh=u.load_asset(target+'/'+f.stem)
 if sk:
  mesh.set_editor_property('materials',[u.SkeletalMaterial(material_interface=mat,material_slot_name=r.get_editor_property('material_slot_name')) for r in mesh.get_editor_property('materials')])
  skeleton=mesh.get_editor_property('skeleton')
  assert skeleton==u.load_asset('/Game/Characters/Mannequins/Meshes/SK_Mannequin')
 else:mesh.set_material(0,mat)
 save(mesh)
 u.log('FAUNA_MEDIDA '+f.stem+' '+str(mesh.get_bounds() if sk else mesh.get_bounding_box()))
 if sk:continue
 lod=str(f.with_name(f.stem+'_LOD1.fbx'))
 sub=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem if sk else u.StaticMeshEditorSubsystem)
 if not sub:sub=u.EditorStaticMeshLibrary
 if sub.import_lod(mesh,1,lod)!=1:raise RuntimeError(lod)
 save(mesh)
 if not sk:continue
u.log('BOTIN_IMPORT_OK')
