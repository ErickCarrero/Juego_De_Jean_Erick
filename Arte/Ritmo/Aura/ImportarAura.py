import unreal as u
from pathlib import Path
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
root='/Game/Personajes/Eclipse'
u.SystemLibrary.execute_console_command(None,'Interchange.FeatureFlags.Import.FBX False')
mat=lib.load_asset(root+'/M_AuraCenit') if lib.does_asset_exist(root+'/M_AuraCenit') else tools.create_asset('M_AuraCenit',root,u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
mat.set_editor_property('two_sided',True)
col=mel.create_material_expression(mat,u.MaterialExpressionVertexColor,-700,0)
gain=mel.create_material_expression(mat,u.MaterialExpressionScalarParameter,-700,240)
gain.set_editor_property('parameter_name','Brillo')
gain.set_editor_property('default_value',.66)
mul=mel.create_material_expression(mat,u.MaterialExpressionMultiply,-320,100)
assert mel.connect_material_expressions(col,'',mul,'A')
assert mel.connect_material_expressions(gain,'',mul,'B')
assert mel.connect_material_property(mul,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mel.recompile_material(mat)
assert lib.save_loaded_asset(mat,False)
op=u.FbxImportUI()
for k,v in dict(import_mesh=True,import_as_skeletal=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_materials=False,import_textures=False,import_animations=False).items():op.set_editor_property(k,v)
opt=op.get_editor_property('static_mesh_import_data')
for k,v in dict(combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS).items():opt.set_editor_property(k,v)
task=u.AssetImportTask()
task.filename=str(Path(__file__).parent/'SM_AuraCenit.fbx')
task.destination_path=root
task.automated=True
task.replace_existing=True
task.replace_existing_settings=True
task.options=op
tools.import_asset_tasks([task])
mesh=lib.load_asset(root+'/SM_AuraCenit')
assert 70<mesh.get_bounds().box_extent.x<135
mesh.set_material(0,mat)

assert lib.save_loaded_asset(mesh,False)


u.log("AURA_IMPORT_OK")
