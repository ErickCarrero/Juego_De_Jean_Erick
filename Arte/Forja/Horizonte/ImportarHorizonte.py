import unreal as u
from pathlib import Path
import json
folder=Path(__file__).resolve().parent
target='/Game/Distrito/Forja'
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
mat=lib.load_asset(target+'/M_Forja')
sky=lib.load_asset(target+'/M_Horizonte') if lib.does_asset_exist(target+'/M_Horizonte') else tools.create_asset('M_Horizonte',target,u.Material,u.MaterialFactoryNew())
sky.modify();mel.delete_all_material_expressions(sky)
sky.set_editor_property('used_with_instanced_static_meshes',True)
sky.set_editor_property('two_sided',True)
sky.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
view=mel.create_material_expression(sky,u.MaterialExpressionCameraVectorWS,-610,0)
code=mel.create_material_expression(sky,u.MaterialExpressionCustom,-345,0)
code.set_editor_property('code',(folder/'Boveda.ush').read_text(encoding='utf8'))
code.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
v=u.CustomInput();v.set_editor_property('input_name','Vista')
code.set_editor_property('inputs',[v])
assert mel.connect_material_expressions(view,'',code,'Vista')
assert mel.connect_material_property(code,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(sky);save(sky)
for name,(tris,size) in json.loads((folder/'Mallas.json').read_text()).items():
 op=u.FbxImportUI()
 for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
 opt=op.get_editor_property('static_mesh_import_data')
 for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
 mesh=load(name+'.fbx',op)
 mesh.set_material(0,sky if name.endswith('Firmamento') else mat)
 b=mesh.get_bounds()
 u.log('DISTRITO '+name+' '+str(b.origin)+' '+str(b.box_extent))
 assert all(abs(a*2-d)<1.5 for a,d in zip([b.box_extent.x,b.box_extent.y,b.box_extent.z],size)),name
 save(mesh)
u.log('HORIZONTE_IMPORT_OK')
