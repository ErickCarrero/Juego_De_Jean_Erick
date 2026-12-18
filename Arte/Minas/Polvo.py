"""Ejecutar con Unreal Python para regenerar la penumbra de Veta-9."""
import unreal as u

lib = u.EditorAssetLibrary
mel = u.MaterialEditingLibrary
path = '/Game/Minas/M_Polvo'
mat = lib.load_asset(path) if lib.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Polvo','/Game/Minas',u.Material,u.MaterialFactoryNew())
mat.modify()
mel.delete_all_material_expressions(mat)
mat.set_editor_property('material_domain', u.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property('blendable_priority', 40)
scene = mel.create_material_expression(mat,u.MaterialExpressionSceneTexture,-800,0)
scene.set_editor_property('scene_texture_id',u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
depth = mel.create_material_expression(mat,u.MaterialExpressionScalarParameter,-800,260)
depth.set_editor_property('parameter_name','Descenso')
depth.set_editor_property('default_value',0.0)
node = mel.create_material_expression(mat,u.MaterialExpressionCustom,-380,0)
node.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
node.set_editor_property('code',"""
float2 uv = GetDefaultSceneTextureUV(Parameters,14);
float z = SceneTextureLookup(uv,1,false).r;
float3 c = SceneTextureLookup(uv,14,false).rgb;
float d = max(0.,z-385.);
float l = smoothstep(.65,1.,max(c.r,max(c.g,c.b)));
float density = Descenso * (1.-.39*l);
float3 transmission = exp2(-density*float3(1.34,1.12,.92)*(.19+d*.00155));
return c*transmission + float3(.009,.023,.05)*(1.-transmission);
""")
inputs = []
for name in ('Dummy','Descenso'):
    i = u.CustomInput()
    i.set_editor_property('input_name',name)
    inputs.append(i)
node.set_editor_property('inputs',inputs)
assert mel.connect_material_expressions(scene,'Color',node,'Dummy')
assert mel.connect_material_expressions(depth,'',node,'Descenso')
assert mel.connect_material_property(node,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(mat)
assert lib.save_loaded_asset(mat,False)
