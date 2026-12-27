"""UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=Tools/ImportarPulido.py"""
from pathlib import Path
import unreal as ue

directorio = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))/'Arte'/'Sonidos'
destino = '/Game/Audio/Pulido'
lib = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
clases = {}
for canal in ('Musica','Efectos','Interfaz','Ambiente'):
    nombre = 'SC_'+canal
    ruta = destino+'/'+nombre
    clase = lib.load_asset(ruta) if lib.does_asset_exist(ruta) else tools.create_asset(
        nombre,destino,ue.SoundClass,ue.SoundClassFactory())
    assert clase, canal
    lib.save_loaded_asset(clase)
    clases[canal] = clase

tareas = []
import os
for grupo in (('Acechador','Fundidor','Polilla','Centinela','Huso','Viuda','Nahra') if os.getenv('JE_SOLO_BESTIAS') else ('Mina','Nido') if os.getenv('JE_SOLO_NIDO') else ('Cocina','Cliente') if os.getenv('JE_SOLO_COCINA') else ('Cocina','Cliente','Mina','Nido','Fondo','Filo','Archer','Jugador','Mercado','Cabina','UI','Acechador','Polilla','Fundidor','Pies','Objetos','Centinela','Huso','Viuda','Nahra')):
    for wav in sorted((directorio/grupo).glob(grupo+'_*.wav')):
        # Las tomas que ya estaban no se reescriben al traer solo las nuevas.
        if os.getenv('JE_SOLO_BESTIAS') and lib.does_asset_exist(destino+'/'+wav.stem) and not os.getenv('JE_REHACER'):
            continue
        tarea = ue.AssetImportTask()
        tarea.filename = str(wav)
        tarea.destination_path = destino
        tarea.automated = True
        tarea.replace_existing = True
        tarea.save = False
        tareas.append(tarea)
tools.import_asset_tasks(tareas)
for tarea in tareas:
    archivo = Path(tarea.filename)
    sonido = lib.load_asset(destino+'/'+archivo.stem)
    assert sonido, archivo
    sonido.set_editor_property('sound_class_object',clases['Ambiente' if archivo.stem.startswith('Fondo_') else 'Interfaz' if archivo.stem.startswith('UI_') else 'Efectos'])
    sonido.set_editor_property('priority', 9.0 if '_Aviso_' in archivo.stem else .35 if archivo.stem.startswith('Pies_') else 1.0)
    lib.save_loaded_asset(sonido,False)
ue.log(f'PULIDO_IMPORT {len(tareas)} WAV y {len(clases)} clases')
