"""UnrealEditor-Cmd JeanErick.uproject -run=pythonscript -script=Tools/ImportarPulido.py"""
from pathlib import Path
import unreal as ue

directorio = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))/'Arte'/'Sonidos'
destino = '/Game/Audio/Pulido'
lib = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
clases={'Efectos':lib.load_asset(destino+'/SC_Efectos')}
tareas=[]
solo='-SoloBocina' in ue.SystemLibrary.get_command_line()
for grupo in ('Via',):
    for wav in sorted((directorio/grupo).glob(grupo+'_*.wav')):
        if solo and not wav.stem.startswith('Via_Bocina_'): continue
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
    sonido.set_editor_property('sound_class_object',clases['Efectos'])
    sonido.set_editor_property('priority',.55)
    assert lib.save_loaded_asset(sonido,False)
assert len(tareas)==(3 if solo else 12)
ue.log('VIA_AUDIO_OK')
