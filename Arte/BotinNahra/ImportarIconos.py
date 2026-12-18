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
for n in ('Colmillo','Matriarca','Corazon'):
 tex=load('Iconos/T_'+n+'.png')
 tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_EDITOR_ICON)
 tex.set_editor_property('lod_group',u.TextureGroup.TEXTUREGROUP_UI)
 tex.set_editor_property('srgb',True)
 save(tex)
u.log('ICONOS_BOTIN_OK')
