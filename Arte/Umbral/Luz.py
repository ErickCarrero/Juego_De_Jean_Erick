import unreal as u
lib=u.EditorAssetLibrary
mel=u.MaterialEditingLibrary
dest='/Game/Personajes/Siro/M_FlechaUmbral'
m=lib.load_asset(dest) if lib.does_asset_exist(dest) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_FlechaUmbral','/Game/Personajes/Siro',u.Material,u.MaterialFactoryNew())
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',True)
mel.delete_all_material_expressions(m)
color=mel.create_material_expression(m,u.MaterialExpressionVectorParameter,-380,0)
color.set_editor_property('parameter_name','Color')
color.set_editor_property('default_value',u.LinearColor(2.8,.29,9,1))
mel.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
mel.recompile_material(m)
lib.save_loaded_asset(m,only_if_is_dirty=False)
u.log('LUZ_UMBRAL_OK')
