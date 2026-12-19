from pathlib import Path
import unreal as ue

lib=ue.EditorAssetLibrary
ruta='/Game/Audio/Entornos'
canal=lib.load_asset('/Game/Audio/Pulido/SC_Ambiente')
assert canal
archivos=sorted((Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))/'Arte/Sonidos/Entornos').glob('AMB_*.wav'))
assert len(archivos)==5
for wav in archivos:
    tarea=ue.AssetImportTask()
    tarea.filename=str(wav)
    tarea.destination_path=ruta
    tarea.automated=True
    tarea.replace_existing=True
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tarea])
    pista=lib.load_asset(ruta+'/'+wav.stem)
    pista.set_editor_property('looping',True)
    pista.set_editor_property('sound_class_object',canal)
    assert lib.save_loaded_asset(pista,only_if_is_dirty=False)
ue.log('ENTORNOS_OK')
