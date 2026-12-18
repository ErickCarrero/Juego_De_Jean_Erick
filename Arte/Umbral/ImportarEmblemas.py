import unreal as u
from pathlib import Path
for file in Path(__file__).parent.glob('T_Hab_U_*.png'):
 t=u.AssetImportTask();t.filename=str(file);t.destination_path='/Game/Personajes/Siro';t.automated=True;t.replace_existing=True;t.save=False
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
 tex=u.load_asset(t.imported_object_paths[0])
 tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
 tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
 tex.set_editor_property('never_stream',True)
 assert u.EditorAssetLibrary.save_loaded_asset(tex,only_if_is_dirty=False)
 u.log('HAB_OK '+file.stem)
u.log("UMBRAL_OK")
