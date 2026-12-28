"""Importa exclusivamente el emblema nuevo. Nunca sobreescribe un recurso compartido."""
import unreal as u
from pathlib import Path
file=Path(__file__).with_name("T_Hab_U_Carcaj.png")
path='/Game/Personajes/Siro'
if u.EditorAssetLibrary.does_asset_exist(path+'/'+file.stem):
    raise FileExistsError(file.stem)
task=u.AssetImportTask()
task.filename=str(file)
task.destination_path=path
task.automated=True
task.replace_existing=False
task.save=False
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
tex=u.load_asset(task.imported_object_paths[0])
tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
tex.set_editor_property('never_stream',True)
if not u.EditorAssetLibrary.save_loaded_asset(tex,only_if_is_dirty=False):
    raise RuntimeError(file.stem)
u.log("CARCAJ_OK")
