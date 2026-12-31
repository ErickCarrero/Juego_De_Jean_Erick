"""UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=<ruta completa>/Arte/SaldoFinal/ImportarSonidos.py"""
from pathlib import Path
import unreal as u
lib, tools = u.EditorAssetLibrary, u.AssetToolsHelpers.get_asset_tools()
D = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Arte/Sonidos/Saldo'; n = 0
clase = lambda c: lib.load_asset('/Game/Audio/Pulido/SC_' + c)
for w in sorted(D.glob('*.wav')):
    dest, canal = ('/Game/Audio/Entornos', 'Ambiente') if w.stem.startswith('AMB_') else ('/Game/Audio/Musica', 'Musica') if w.stem.startswith('MUS_') else ('/Game/Audio/Pulido', 'Efectos')
    t = u.AssetImportTask(); t.filename = str(w); t.destination_path = dest; t.automated = True; t.replace_existing = True; t.save = False; tools.import_asset_tasks([t])
    s = lib.load_asset(dest + '/' + w.stem); assert s and clase(canal), w
    s.set_editor_property('sound_class_object', clase(canal)); s.set_editor_property('looping', canal != 'Efectos')
    if canal == 'Efectos': s.set_editor_property('priority', 9. if '_Aviso_' in w.stem else 1.)
    # Sin la ruta de la máquina donde se importó: el repositorio es público.
    d = s.get_editor_property('asset_import_data')
    if d: d.scripted_add_filename('Arte/Sonidos/Saldo/' + w.name, 0, '')
    lib.save_loaded_asset(s, False); n += 1
u.log(f'SALDO_SONIDOS_OK {n}')
