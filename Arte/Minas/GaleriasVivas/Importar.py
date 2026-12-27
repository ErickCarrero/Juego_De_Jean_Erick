import unreal as u
from pathlib import Path

folder=Path(__file__).resolve().parent
target='/Game/Minas/GaleriasVivas'
lib=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()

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

mat=lib.load_asset('/Game/Minas/Legado/M_V9_Maquina')
assert mat
editor=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
import json
for name in json.loads((folder/'Mallas.json').read_text()):
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 mesh.set_material(0,mat)

 options=u.EditorScriptingMeshReductionOptions()
 options.auto_compute_lod_screen_size=False
 options.reduction_settings=[u.EditorScriptingMeshReductionSettings(percent_triangles=r,screen_size=s) for r,s in [(1.,1.),(.39,.35),(.16,.14)]]
 if name not in ('SM_GV_Arco','SM_GV_Esquirla'):
  editor.set_lods(mesh,options)
  assert editor.get_lod_count(mesh)==3
 u.log('GV_BOUNDS '+str(mesh.get_bounding_box()))
 save(mesh)
u.log('GV_IMPORT_OK')
