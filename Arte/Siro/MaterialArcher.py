import unreal as u
lib=u.EditorAssetLibrary
dest='/Game/Personajes/Siro/M_Archer'
m=lib.load_asset(dest) if lib.does_asset_exist(dest) else lib.duplicate_asset('/Game/Distrito/Forja/M_Forja',dest)
m.set_editor_property('used_with_skeletal_mesh',True)
u.MaterialEditingLibrary.recompile_material(m)
lib.save_loaded_asset(m,only_if_is_dirty=False)
body=lib.load_asset('/Game/Personajes/Siro/SKM_Siro')
body.modify()
body.set_editor_property("materials",[u.SkeletalMaterial(material_interface=m,material_slot_name=r.get_editor_property("material_slot_name")) for r in body.get_editor_property("materials")])
lib.save_loaded_asset(body,only_if_is_dirty=False)
u.log('M_ARCHER_OK')
