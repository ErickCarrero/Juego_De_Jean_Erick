"""Reimporta solo el atlas pintado de Remache. Usar tras cambiar Pintura.py sin tocar las mallas.
UnrealEditor-Cmd JeanErick.uproject -ExecutePythonScript=<ruta absoluta> -RenderOffscreen -dx11 -unattended
El atlas se repinta con: blender -b --python-exit-code 1 -P ImportarPintura.py"""
from pathlib import Path
D = Path(__file__).resolve().parent
try:
    import unreal as u
except ImportError:
    import bpy
    exec(compile((D / 'Pintura.py').read_text(encoding='utf8'), 'Pintura.py', 'exec'))
else:
    tools = u.AssetToolsHelpers.get_asset_tools()
    for i, k in enumerate(('Color', 'ORM', 'Normal', 'Luz')):
        t = u.AssetImportTask()
        for a, v in dict(filename=str(D / ('T_RM_Patina_%s.png' % k)), destination_path='/Game/Distrito', automated=True, replace_existing=True, replace_existing_settings=True, save=False).items():
            t.set_editor_property(a, v)
        tools.import_asset_tasks([t])
        tx = u.load_asset(t.get_editor_property('imported_object_paths')[0])
        if i in (1, 2):
            tx.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_MASKS if i == 1 else u.TextureCompressionSettings.TC_NORMALMAP)
            tx.set_editor_property('srgb', False)
        if i == 2:
            tx.set_editor_property('flip_green_channel', True)
        if not u.EditorAssetLibrary.save_loaded_asset(tx, only_if_is_dirty=False):
            raise RuntimeError(k)
    u.log('PINTURA_IMPORT_OK')
